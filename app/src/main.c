#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "dif.h"

/* Options du programme */
typedef struct {
    int verbose;
    int show_time;
    int help;
    char *viewer;
    char *input_file;
    char *output_file;
} Options;

/* Affiche l'aide */
void print_help(const char *prog_name) {
    printf("Usage: %s [OPTIONS] <fichier_entree> [fichier_sortie]\n\n", prog_name);
    printf("Encodeur/Décodeur DIF - Compression d'images numériques\n\n");
    printf("OPTIONS:\n");
    printf("  -h           Affiche cette aide\n");
    printf("  -v           Mode verbeux (affiche des informations détaillées)\n");
    printf("  -t           Affiche le temps d'exécution\n");
    printf("  -w <viewer>  Spécifie un visualiseur pour les fichiers décodés\n");
    printf("               (ex: feh, eog, display, xdg-open)\n\n");
    printf("FONCTIONNEMENT:\n");
    printf("  - Si l'entrée est un fichier PNM (PGM/PPM), il sera compressé en DIF\n");
    printf("  - Si l'entrée est un fichier DIF, il sera décodé en PNM\n");
    printf("  - Si aucun fichier de sortie n'est spécifié, il sera généré automatiquement\n\n");
    printf("EXEMPLES:\n");
    printf("  %s image.pgm                    # Compresse en image.dif\n", prog_name);
    printf("  %s image.dif                    # Décompresse en image.pnm\n", prog_name);
    printf("  %s -v -t image.ppm output.dif   # Compresse avec infos et temps\n", prog_name);
    printf("  %s -w feh image.dif             # Décompresse et affiche avec feh\n", prog_name);
}

/* Détecte le type de fichier */
int detect_file_type(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) return -1;

    uint8_t magic[2];
    if (fread(magic, 1, 2, fp) != 2) {
        fclose(fp);
        return -1;
    }
    fclose(fp);

    /* Vérifier si c'est un fichier PNM (ASCII) */
    if (magic[0] == 'P' && (magic[1] == '5' || magic[1] == '6')) {
        return 0; /* PNM */
    }

    /* Vérifier si c'est un fichier DIF (binaire)
     * On lit comme des bytes et on reconstruit le uint16_t */
    uint16_t magic16 = magic[0] | (magic[1] << 8);
    if (magic16 == DIF_MAGIC_GRAY || magic16 == DIF_MAGIC_RGB) {
        return 1; /* DIF */
    }

    return -1; /* Type inconnu */
}

/* Obtient la taille d'un fichier */
long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0) {
        return st.st_size;
    }
    return -1;
}

/* Obtient le temps en microsecondes */
long get_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000L + tv.tv_usec;
}

/* Génère un nom de fichier de sortie automatique */
char* generate_output_name(const char *input, int is_dif) {
    char *output = malloc(strlen(input) + 10);
    if (!output) return NULL;

    strcpy(output, input);

    /* Trouver l'extension */
    char *dot = strrchr(output, '.');
    if (dot) {
        *dot = '\0';
    }

    /* Ajouter la nouvelle extension */
    if (is_dif) {
        strcat(output, ".pnm");
    } else {
        strcat(output, ".dif");
    }

    return output;
}

int main(int argc, char *argv[]) {
    Options opts = {0};
    int opt;

    /* Parse des options */
    while ((opt = getopt(argc, argv, "hvtw:")) != -1) {
        switch (opt) {
            case 'h':
                opts.help = 1;
                break;
            case 'v':
                opts.verbose = 1;
                break;
            case 't':
                opts.show_time = 1;
                break;
            case 'w':
                opts.viewer = optarg;
                break;
            default:
                print_help(argv[0]);
                return 1;
        }
    }

    if (opts.help) {
        print_help(argv[0]);
        return 0;
    }

    /* Vérifier qu'on a au moins un fichier d'entrée */
    if (optind >= argc) {
        fprintf(stderr, "Erreur: aucun fichier d'entrée spécifié\n");
        print_help(argv[0]);
        return 1;
    }

    opts.input_file = argv[optind];

    /* Fichier de sortie optionnel */
    if (optind + 1 < argc) {
        opts.output_file = argv[optind + 1];
    }

    /* Détection du type de fichier */
    int file_type = detect_file_type(opts.input_file);
    if (file_type < 0) {
        fprintf(stderr, "Erreur: impossible de déterminer le type de fichier %s\n", opts.input_file);
        return 1;
    }

    int is_dif = (file_type == 1);
    long input_size = get_file_size(opts.input_file);

    if (opts.verbose) {
        printf("Fichier d'entrée: %s\n", opts.input_file);
        printf("Type: %s\n", is_dif ? "DIF" : "PNM");
        printf("Taille: %ld octets\n", input_size);
    }

    /* Générer le nom de sortie si non spécifié */
    if (!opts.output_file) {
        opts.output_file = generate_output_name(opts.input_file, is_dif);
        if (!opts.output_file) {
            fprintf(stderr, "Erreur: allocation mémoire\n");
            return 1;
        }
        if (opts.verbose) {
            printf("Fichier de sortie: %s\n", opts.output_file);
        }
    }

    long start_time = 0, end_time = 0;
    int result = 0;

    if (is_dif) {
        /* Décodage DIF -> PNM */
        if (opts.verbose) printf("\nDécodage en cours...\n");

        if (opts.show_time) start_time = get_time_us();
        result = diftopnm(opts.input_file, opts.output_file);
        if (opts.show_time) end_time = get_time_us();

        if (result == 0) {
            long output_size = get_file_size(opts.output_file);
            printf("Décodage réussi: %s\n", opts.output_file);

            if (opts.verbose) {
                printf("Taille décodée: %ld octets\n", output_size);
            }

            if (opts.show_time) {
                double elapsed = (end_time - start_time) / 1000.0;
                printf("Temps d'exécution: %.2f ms\n", elapsed);
            }

            /* Affichage avec un viewer si demandé */
            if (opts.viewer) {
                char cmd[1024];
                snprintf(cmd, sizeof(cmd), "%s %s &", opts.viewer, opts.output_file);
                if (opts.verbose) printf("Lancement de: %s\n", cmd);
                system(cmd);
            }
        } else {
            fprintf(stderr, "Erreur lors du décodage (code: %d)\n", result);
        }
    } else {
        /* Encodage PNM -> DIF */
        if (opts.verbose) printf("\nEncodage en cours...\n");

        if (opts.show_time) start_time = get_time_us();
        result = pnmtodif(opts.input_file, opts.output_file);
        if (opts.show_time) end_time = get_time_us();

        if (result == 0) {
            long output_size = get_file_size(opts.output_file);
            double ratio = (input_size > 0) ? (100.0 * output_size / input_size) : 0;

            printf("Encodage réussi: %s\n", opts.output_file);
            printf("Taille originale: %ld octets\n", input_size);
            printf("Taille compressée: %ld octets\n", output_size);
            printf("Taux de compression: %.2f%%\n", ratio);

            if (opts.show_time) {
                double elapsed = (end_time - start_time) / 1000.0;
                printf("Temps d'exécution: %.2f ms\n", elapsed);
            }
        } else {
            fprintf(stderr, "Erreur lors de l'encodage (code: %d)\n", result);
        }
    }

    /* Libération si allocation automatique */
    if (optind + 1 >= argc && opts.output_file) {
        free(opts.output_file);
    }

    return result;
}
