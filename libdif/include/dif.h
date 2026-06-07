#ifndef DIF_H
#define DIF_H

#include <stdint.h>
#include <stddef.h>

/* Magic numbers pour identification du format DIF */
#define DIF_MAGIC_GRAY  0xD1FF
#define DIF_MAGIC_RGB   0xD3FF

/* Nombre de niveaux du quantificateur */
#define QUANT_LEVELS 4

/* Facteur de sécurité pour la taille du buffer (pire cas) */
#define BUFFER_FACTOR 1.375

/* Structure représentant une image */
typedef struct {
    uint16_t width;
    uint16_t height;
    uint8_t layer;      /* 1 pour niveaux de gris, 3 pour RGB */
    uint8_t *data;      /* Données pixels */
} Image;

/* Structure du quantificateur */
typedef struct {
    uint8_t nlevels;                    /* Nombre de niveaux (4) */
    uint8_t nbits[QUANT_LEVELS];        /* Nombre de bits par niveau */
    uint16_t binf[QUANT_LEVELS];        /* Borne inférieure de chaque intervalle */
    uint16_t bsup[QUANT_LEVELS];        /* Borne supérieure de chaque intervalle */
    uint8_t prefix_len[QUANT_LEVELS];   /* Longueur du préfixe (en bits) */
    uint8_t prefix_val[QUANT_LEVELS];   /* Valeur du préfixe */
} Quantizer;

/* Structure du buffer de bits */
typedef struct {
    uint8_t *data;      /* Données du buffer */
    size_t size;        /* Taille totale allouée */
    size_t pos;         /* Position courante en octets */
    uint8_t bitpos;     /* Position du bit courant (0-7) */
} BitBuffer;

/* API principale du CoDec */
int pnmtodif(const char* pnminput, const char* difoutput);
int diftopnm(const char* difinput, const char* pnmoutput);

/* Fonctions utilitaires pour les images */
Image* image_create(uint16_t width, uint16_t height, uint8_t layer);
void image_free(Image *img);
Image* image_read_pnm(const char *filename);
int image_write_pnm(const Image *img, const char *filename);

/* Fonctions de transformation différentielle */
void image_to_differential(const Image *src, Image *dst);
void differential_to_image(const Image *src, Image *dst);

/* Fonctions de calibration (division/2 et repliement pair/impair) */
uint8_t fold_differential(int8_t x);
int8_t unfold_differential(uint8_t y);

/* Fonctions du quantificateur */
void quantizer_init(Quantizer *q);
int quantizer_encode_value(const Quantizer *q, uint8_t value, uint8_t *prefix, uint8_t *prefix_len, uint8_t *data, uint8_t *data_len);
uint8_t quantizer_decode_value(const Quantizer *q, uint8_t prefix, uint8_t data);

/* Fonctions de gestion du buffer de bits */
BitBuffer* bitbuffer_create(size_t size);
void bitbuffer_free(BitBuffer *bb);
int bitbuffer_push(BitBuffer *bb, uint8_t value, uint8_t nbits);
int bitbuffer_pull(BitBuffer *bb, uint8_t *value, uint8_t nbits);
void bitbuffer_reset(BitBuffer *bb);

/* Fonctions d'encodage/décodage DIF */
int encode_dif(const Image *img, const char *filename);
Image* decode_dif(const char *filename);

#endif /* DIF_H */
