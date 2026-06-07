#include "dif.h"
#include <stdio.h>

/* Initialise le quantificateur avec les valeurs du projet */
void quantizer_init(Quantizer *q) {
    if (!q) return;

    q->nlevels = QUANT_LEVELS;

    /* Définition des intervalles et paramètres selon les spécifications */
    /* Intervalle [0,2[ : 1 bit, préfixe 0 (1 bit) */
    q->nbits[0] = 1;
    q->binf[0] = 0;
    q->bsup[0] = 2;
    q->prefix_len[0] = 1;
    q->prefix_val[0] = 0b0;

    /* Intervalle [2,6[ : 2 bits, préfixe 10 (2 bits) */
    q->nbits[1] = 2;
    q->binf[1] = 2;
    q->bsup[1] = 6;
    q->prefix_len[1] = 2;
    q->prefix_val[1] = 0b10;

    /* Intervalle [6,22[ : 4 bits, préfixe 110 (3 bits) */
    q->nbits[2] = 4;
    q->binf[2] = 6;
    q->bsup[2] = 22;
    q->prefix_len[2] = 3;
    q->prefix_val[2] = 0b110;

    /* Intervalle [22,256[ : 8 bits, préfixe 111 (3 bits) */
    q->nbits[3] = 8;
    q->binf[3] = 22;
    q->bsup[3] = 256;
    q->prefix_len[3] = 3;
    q->prefix_val[3] = 0b111;
}

/* Encode une valeur différentielle
 * Retourne l'index de l'intervalle, ou -1 en cas d'erreur
 */
int quantizer_encode_value(const Quantizer *q, uint8_t value,
                          uint8_t *prefix, uint8_t *prefix_len,
                          uint8_t *data, uint8_t *data_len) {
    if (!q || !prefix || !prefix_len || !data || !data_len) return -1;

    /* Trouver l'intervalle approprié */
    int k;
    for (k = 0; k < q->nlevels; k++) {
        if (value >= q->binf[k] && value < q->bsup[k]) {
            break;
        }
    }

    if (k >= q->nlevels) {
        fprintf(stderr, "Erreur: valeur %d hors des intervalles du quantificateur\n", value);
        return -1;
    }

    /* Extraire les paramètres de l'intervalle */
    *prefix = q->prefix_val[k];
    *prefix_len = q->prefix_len[k];
    *data_len = q->nbits[k];

    /* Calculer la valeur translatée */
    *data = value - q->binf[k];

    return k;
}

/* Décode une valeur à partir du préfixe et des données
 * Le préfixe permet d'identifier l'intervalle
 */
uint8_t quantizer_decode_value(const Quantizer *q, uint8_t prefix, uint8_t data) {
    if (!q) return 0;

    /* Trouver l'intervalle correspondant au préfixe
     * On cherche en fonction de la longueur et de la valeur du préfixe
     * Le code de Huffman est préfixé, donc on doit vérifier bit par bit
     */

    /* Pour ce quantificateur spécifique :
     * - Si le premier bit est 0 : intervalle 0
     * - Si les deux premiers bits sont 10 : intervalle 1
     * - Si les trois premiers bits sont 110 : intervalle 2
     * - Si les trois premiers bits sont 111 : intervalle 3
     */

    /* On suppose que prefix contient déjà le bon préfixe extrait */
    int k = -1;

    if (prefix == 0b0) k = 0;
    else if (prefix == 0b10) k = 1;
    else if (prefix == 0b110) k = 2;
    else if (prefix == 0b111) k = 3;

    if (k < 0 || k >= q->nlevels) {
        fprintf(stderr, "Erreur: préfixe invalide 0x%x\n", prefix);
        return 0;
    }

    /* Reconstruction de la valeur : offset + data */
    uint16_t value = q->binf[k] + data;

    /* Clamping pour sécurité */
    if (value > 255) value = 255;

    return (uint8_t)value;
}
