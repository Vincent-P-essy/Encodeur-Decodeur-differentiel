#include "dif.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Image* image_create(uint16_t width, uint16_t height, uint8_t layer) {
    Image *img = (Image*)malloc(sizeof(Image));
    if (!img) return NULL;

    img->width = width;
    img->height = height;
    img->layer = layer;

    size_t size = (size_t)width * height * layer;
    img->data = (uint8_t*)malloc(size);
    if (!img->data) {
        free(img);
        return NULL;
    }

    return img;
}

void image_free(Image *img) {
    if (img) {
        if (img->data) free(img->data);
        free(img);
    }
}

Image* image_read_pnm(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        return NULL;
    }

    char magic[3];
    int width, height, maxval;

    /* Lecture de l'en-tête PNM */
    if (fscanf(fp, "%2s", magic) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Ignorer les commentaires */
    int c;
    while ((c = fgetc(fp)) != EOF && (c == ' ' || c == '\n' || c == '\t'));
    if (c == '#') {
        while ((c = fgetc(fp)) != EOF && c != '\n');
    } else {
        ungetc(c, fp);
    }

    if (fscanf(fp, "%d %d %d", &width, &height, &maxval) != 3) {
        fclose(fp);
        return NULL;
    }
    fgetc(fp); /* Consommer le dernier whitespace */

    uint8_t layer = 0;
    if (strcmp(magic, "P5") == 0) {
        layer = 1; /* PGM - niveaux de gris */
    } else if (strcmp(magic, "P6") == 0) {
        layer = 3; /* PPM - RGB */
    } else {
        fprintf(stderr, "Erreur: format PNM non supporté (%s)\n", magic);
        fclose(fp);
        return NULL;
    }

    Image *img = image_create(width, height, layer);
    if (!img) {
        fclose(fp);
        return NULL;
    }

    size_t size = (size_t)width * height * layer;
    if (fread(img->data, 1, size, fp) != size) {
        fprintf(stderr, "Erreur: lecture incomplete des données\n");
        image_free(img);
        fclose(fp);
        return NULL;
    }

    fclose(fp);
    return img;
}

int image_write_pnm(const Image *img, const char *filename) {
    if (!img || !filename) return -1;

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Erreur: impossible de créer %s\n", filename);
        return -1;
    }

    /* Écriture de l'en-tête */
    if (img->layer == 1) {
        fprintf(fp, "P5\n%d %d\n255\n", img->width, img->height);
    } else if (img->layer == 3) {
        fprintf(fp, "P6\n%d %d\n255\n", img->width, img->height);
    } else {
        fclose(fp);
        return -1;
    }

    /* Écriture des données */
    size_t size = (size_t)img->width * img->height * img->layer;
    if (fwrite(img->data, 1, size, fp) != size) {
        fprintf(stderr, "Erreur: écriture incomplete des données\n");
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return 0;
}
