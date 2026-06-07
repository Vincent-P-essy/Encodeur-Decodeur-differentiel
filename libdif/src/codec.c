#include "dif.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Encode une image en format DIF */
int encode_dif(const Image *img, const char *filename) {
    if (!img || !filename) return -1;

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Erreur: impossible de créer %s\n", filename);
        return -1;
    }

    /* Initialisation du quantificateur */
    Quantizer quant;
    quantizer_init(&quant);

    /* Écriture de l'en-tête */
    uint16_t magic = (img->layer == 1) ? DIF_MAGIC_GRAY : DIF_MAGIC_RGB;
    fwrite(&magic, sizeof(uint16_t), 1, fp);
    fwrite(&img->width, sizeof(uint16_t), 1, fp);
    fwrite(&img->height, sizeof(uint16_t), 1, fp);

    /* Écriture des paramètres du quantificateur */
    fwrite(&quant.nlevels, sizeof(uint8_t), 1, fp);
    for (int i = 0; i < quant.nlevels; i++) {
        fwrite(&quant.nbits[i], sizeof(uint8_t), 1, fp);
    }

    /* Création de l'image différentielle */
    Image *diff = image_create(img->width, img->height, img->layer);
    if (!diff) {
        fclose(fp);
        return -1;
    }
    image_to_differential(img, diff);

    /* Écriture du/des premier(s) pixel(s) (valeur brute, sans quantification) */
    for (uint8_t layer = 0; layer < img->layer; layer++) {
        size_t plane_size = (size_t)img->width * img->height;
        size_t offset = layer * plane_size;
        fwrite(&diff->data[offset], sizeof(uint8_t), 1, fp);
    }

    /* Création du buffer de bits (taille pire cas) */
    size_t N = (size_t)img->width * img->height * img->layer;
    size_t buffer_size = (size_t)(BUFFER_FACTOR * N) + 1;
    BitBuffer *bb = bitbuffer_create(buffer_size);
    if (!bb) {
        image_free(diff);
        fclose(fp);
        return -1;
    }

    /* Encodage des valeurs différentielles */
    for (uint8_t layer = 0; layer < img->layer; layer++) {
        size_t plane_size = (size_t)img->width * img->height;
        size_t offset = layer * plane_size;

        /* On commence au second pixel (le premier est déjà écrit) */
        for (size_t i = 1; i < plane_size; i++) {
            uint8_t value = diff->data[offset + i];
            uint8_t prefix, prefix_len, data, data_len;

            if (quantizer_encode_value(&quant, value, &prefix, &prefix_len, &data, &data_len) < 0) {
                bitbuffer_free(bb);
                image_free(diff);
                fclose(fp);
                return -1;
            }

            /* Pousser le préfixe puis les données */
            if (bitbuffer_push(bb, prefix, prefix_len) < 0) {
                fprintf(stderr, "Erreur: débordement du buffer (préfixe)\n");
                bitbuffer_free(bb);
                image_free(diff);
                fclose(fp);
                return -1;
            }

            if (bitbuffer_push(bb, data, data_len) < 0) {
                fprintf(stderr, "Erreur: débordement du buffer (data)\n");
                bitbuffer_free(bb);
                image_free(diff);
                fclose(fp);
                return -1;
            }
        }
    }

    /* Calcul de la taille effective du buffer à écrire */
    size_t buffer_write_size = bb->pos;
    if (bb->bitpos > 0) {
        buffer_write_size++; /* Inclure l'octet partiellement rempli */
    }

    /* Écriture du buffer compressé */
    fwrite(bb->data, 1, buffer_write_size, fp);

    bitbuffer_free(bb);
    image_free(diff);
    fclose(fp);

    return 0;
}

/* Décode un fichier DIF en image */
Image* decode_dif(const char *filename) {
    if (!filename) return NULL;

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        return NULL;
    }

    /* Lecture de l'en-tête */
    uint16_t magic, width, height;
    if (fread(&magic, sizeof(uint16_t), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Vérification du magic number */
    uint8_t layer;
    if (magic == DIF_MAGIC_GRAY) {
        layer = 1;
    } else if (magic == DIF_MAGIC_RGB) {
        layer = 3;
    } else {
        fprintf(stderr, "Erreur: magic number invalide 0x%04X\n", magic);
        fclose(fp);
        return NULL;
    }

    if (fread(&width, sizeof(uint16_t), 1, fp) != 1 ||
        fread(&height, sizeof(uint16_t), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Lecture des paramètres du quantificateur */
    uint8_t nlevels;
    if (fread(&nlevels, sizeof(uint8_t), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    Quantizer quant;
    quant.nlevels = nlevels;

    for (int i = 0; i < nlevels; i++) {
        if (fread(&quant.nbits[i], sizeof(uint8_t), 1, fp) != 1) {
            fclose(fp);
            return NULL;
        }
    }

    /* Reconstruction des intervalles et préfixes à partir des nbits */
    /* Ceci suppose le format standard du projet */
    uint16_t offset = 0;
    for (int i = 0; i < nlevels; i++) {
        quant.binf[i] = offset;
        quant.bsup[i] = offset + (1 << quant.nbits[i]);
        offset = quant.bsup[i];

        /* Construction du préfixe selon le code de Huffman optimal */
        if (i == 0) {
            quant.prefix_len[i] = 1;
            quant.prefix_val[i] = 0b0;
        } else if (i == 1) {
            quant.prefix_len[i] = 2;
            quant.prefix_val[i] = 0b10;
        } else {
            quant.prefix_len[i] = i + 1;
            quant.prefix_val[i] = (1 << (i + 1)) - 1; /* Tous les bits à 1 sauf le dernier */
            if (i == 2) quant.prefix_val[i] = 0b110;
            if (i == 3) quant.prefix_val[i] = 0b111;
        }
    }

    /* Création de l'image différentielle */
    Image *diff = image_create(width, height, layer);
    if (!diff) {
        fclose(fp);
        return NULL;
    }

    /* Lecture du/des premier(s) pixel(s) */
    for (uint8_t l = 0; l < layer; l++) {
        size_t plane_size = (size_t)width * height;
        size_t offset_plane = l * plane_size;
        if (fread(&diff->data[offset_plane], sizeof(uint8_t), 1, fp) != 1) {
            image_free(diff);
            fclose(fp);
            return NULL;
        }
    }

    /* Lecture du buffer compressé */
    size_t N = (size_t)width * height * layer;
    size_t buffer_size = (size_t)(BUFFER_FACTOR * N) + 1;
    BitBuffer *bb = bitbuffer_create(buffer_size);
    if (!bb) {
        image_free(diff);
        fclose(fp);
        return NULL;
    }

    size_t bytes_read = fread(bb->data, 1, buffer_size, fp);
    fclose(fp);

    /* Décodage des valeurs différentielles */
    for (uint8_t l = 0; l < layer; l++) {
        size_t plane_size = (size_t)width * height;
        size_t offset_plane = l * plane_size;

        for (size_t i = 1; i < plane_size; i++) {
            /* Extraction du préfixe (on lit bit par bit jusqu'à trouver un préfixe valide) */
            uint8_t prefix = 0;
            uint8_t prefix_len = 0;
            int k = -1;

            /* Le code est préfixé, on lit progressivement */
            for (int len = 1; len <= 3 && k < 0; len++) {
                uint8_t bit;
                if (bitbuffer_pull(bb, &bit, 1) < 0) {
                    fprintf(stderr, "Erreur: buffer insuffisant\n");
                    bitbuffer_free(bb);
                    image_free(diff);
                    return NULL;
                }

                prefix = (prefix << 1) | bit;
                prefix_len = len;

                /* Vérifier si on a un préfixe valide */
                for (int j = 0; j < nlevels; j++) {
                    if (quant.prefix_len[j] == prefix_len && quant.prefix_val[j] == prefix) {
                        k = j;
                        break;
                    }
                }
            }

            if (k < 0) {
                fprintf(stderr, "Erreur: préfixe invalide\n");
                bitbuffer_free(bb);
                image_free(diff);
                return NULL;
            }

            /* Extraction des données */
            uint8_t data;
            if (bitbuffer_pull(bb, &data, quant.nbits[k]) < 0) {
                fprintf(stderr, "Erreur: extraction des données échouée\n");
                bitbuffer_free(bb);
                image_free(diff);
                return NULL;
            }

            /* Reconstruction de la valeur */
            diff->data[offset_plane + i] = quantizer_decode_value(&quant, quant.prefix_val[k], data);
        }
    }

    bitbuffer_free(bb);

    /* Reconstruction de l'image finale */
    Image *result = image_create(width, height, layer);
    if (!result) {
        image_free(diff);
        return NULL;
    }

    differential_to_image(diff, result);
    image_free(diff);

    return result;
}

/* Fonction principale d'encodage PNM -> DIF */
int pnmtodif(const char* pnminput, const char* difoutput) {
    if (!pnminput || !difoutput) return 1;

    /* Lecture de l'image PNM */
    Image *img = image_read_pnm(pnminput);
    if (!img) {
        fprintf(stderr, "Erreur: impossible de lire %s\n", pnminput);
        return 2;
    }

    /* Encodage en DIF */
    int result = encode_dif(img, difoutput);
    image_free(img);

    return (result == 0) ? 0 : 3;
}

/* Fonction principale de décodage DIF -> PNM */
int diftopnm(const char* difinput, const char* pnmoutput) {
    if (!difinput || !pnmoutput) return 1;

    /* Décodage du DIF */
    Image *img = decode_dif(difinput);
    if (!img) {
        fprintf(stderr, "Erreur: impossible de décoder %s\n", difinput);
        return 2;
    }

    /* Écriture en PNM */
    int result = image_write_pnm(img, pnmoutput);
    image_free(img);

    return (result == 0) ? 0 : 3;
}
