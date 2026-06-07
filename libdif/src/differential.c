#include "dif.h"
#include <stdlib.h>

/* Conversion valeur centrée [-127,+127] vers valeur repliée [0,255] */
uint8_t fold_differential(int8_t x) {
    if (x < 0) {
        return (uint8_t)(-2 * x - 1);
    } else {
        return (uint8_t)(2 * x);
    }
}

/* Conversion valeur repliée [0,255] vers valeur centrée [-127,+127] */
int8_t unfold_differential(uint8_t y) {
    if (y % 2 == 1) {
        return -(int8_t)((y + 1) / 2);
    } else {
        return (int8_t)(y / 2);
    }
}

/* Transformation image -> image différentielle
 * Les pixels sont d'abord réduits (divisés par 2) puis on calcule les différences
 * Les différences sont ensuite repliées pour devenir unsigned
 */
void image_to_differential(const Image *src, Image *dst) {
    if (!src || !dst) return;
    if (src->width != dst->width || src->height != dst->height || src->layer != dst->layer) {
        return;
    }

    size_t total = (size_t)src->width * src->height * src->layer;

    /* Pour chaque plan de couleur */
    for (uint8_t layer = 0; layer < src->layer; layer++) {
        size_t plane_size = (size_t)src->width * src->height;
        size_t offset = layer * plane_size;

        /* Le premier pixel de chaque plan : réduction simple (division par 2) */
        dst->data[offset] = src->data[offset] / 2;

        /* Les pixels suivants : différence avec le précédent */
        for (size_t i = 1; i < plane_size; i++) {
            /* Réduction (division par 2) pour avoir des valeurs dans [0,127] */
            uint8_t current = src->data[offset + i] / 2;
            uint8_t previous = src->data[offset + i - 1] / 2;

            /* Calcul de la différence (dans [-127,+127]) */
            int8_t diff = (int8_t)current - (int8_t)previous;

            /* Repliement pour obtenir une valeur unsigned [0,255] */
            dst->data[offset + i] = fold_differential(diff);
        }
    }
}

/* Transformation image différentielle -> image normale
 * On déplie d'abord les valeurs, puis on reconstruit les pixels par accumulation
 * Enfin on multiplie par 2 pour retrouver l'échelle d'origine
 */
void differential_to_image(const Image *src, Image *dst) {
    if (!src || !dst) return;
    if (src->width != dst->width || src->height != dst->height || src->layer != dst->layer) {
        return;
    }

    /* Pour chaque plan de couleur */
    for (uint8_t layer = 0; layer < src->layer; layer++) {
        size_t plane_size = (size_t)src->width * src->height;
        size_t offset = layer * plane_size;

        /* Le premier pixel : multiplication par 2 directe */
        dst->data[offset] = src->data[offset] * 2;

        /* Reconstruction des pixels suivants */
        for (size_t i = 1; i < plane_size; i++) {
            /* Dépliement de la valeur différentielle */
            int8_t diff = unfold_differential(src->data[offset + i]);

            /* Reconstruction : pixel précédent (avant multiplication) + différence */
            uint8_t previous = dst->data[offset + i - 1] / 2;
            int16_t current = (int16_t)previous + (int16_t)diff;

            /* Clamping dans [0,127] */
            if (current < 0) current = 0;
            if (current > 127) current = 127;

            /* Multiplication par 2 pour retrouver l'échelle [0,254] */
            dst->data[offset + i] = (uint8_t)current * 2;
        }
    }
}
