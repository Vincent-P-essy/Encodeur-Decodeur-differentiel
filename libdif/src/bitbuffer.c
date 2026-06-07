#include "dif.h"
#include <stdlib.h>
#include <string.h>

BitBuffer* bitbuffer_create(size_t size) {
    BitBuffer *bb = (BitBuffer*)malloc(sizeof(BitBuffer));
    if (!bb) return NULL;

    bb->data = (uint8_t*)calloc(size, 1);
    if (!bb->data) {
        free(bb);
        return NULL;
    }

    bb->size = size;
    bb->pos = 0;
    bb->bitpos = 0;

    return bb;
}

void bitbuffer_free(BitBuffer *bb) {
    if (bb) {
        if (bb->data) free(bb->data);
        free(bb);
    }
}

void bitbuffer_reset(BitBuffer *bb) {
    if (bb) {
        memset(bb->data, 0, bb->size);
        bb->pos = 0;
        bb->bitpos = 0;
    }
}

/* Pousse nbits de value dans le buffer
 * Retourne 0 en cas de succès, -1 en cas d'erreur (débordement)
 */
int bitbuffer_push(BitBuffer *bb, uint8_t value, uint8_t nbits) {
    if (!bb || nbits > 8 || nbits == 0) return -1;

    /* Masque pour extraire seulement les nbits utiles */
    uint8_t mask = (nbits == 8) ? 0xFF : ((1 << nbits) - 1);
    value &= mask;

    /* Pousser les bits un par un */
    for (int i = nbits - 1; i >= 0; i--) {
        /* Vérifier qu'on ne déborde pas */
        if (bb->pos >= bb->size) {
            return -1;
        }

        /* Extraire le bit à la position i */
        uint8_t bit = (value >> i) & 1;

        /* Placer le bit dans le buffer à la position courante */
        if (bit) {
            bb->data[bb->pos] |= (1 << (7 - bb->bitpos));
        }

        /* Avancer la position */
        bb->bitpos++;
        if (bb->bitpos == 8) {
            bb->bitpos = 0;
            bb->pos++;
        }
    }

    return 0;
}

/* Extrait nbits du buffer et les place dans value
 * Retourne 0 en cas de succès, -1 en cas d'erreur
 */
int bitbuffer_pull(BitBuffer *bb, uint8_t *value, uint8_t nbits) {
    if (!bb || !value || nbits > 8 || nbits == 0) return -1;

    *value = 0;

    /* Extraire les bits un par un */
    for (int i = 0; i < nbits; i++) {
        /* Vérifier qu'on ne dépasse pas la taille */
        if (bb->pos >= bb->size) {
            return -1;
        }

        /* Extraire le bit à la position courante */
        uint8_t bit = (bb->data[bb->pos] >> (7 - bb->bitpos)) & 1;

        /* Placer le bit dans value */
        *value = (*value << 1) | bit;

        /* Avancer la position */
        bb->bitpos++;
        if (bb->bitpos == 8) {
            bb->bitpos = 0;
            bb->pos++;
        }
    }

    return 0;
}
