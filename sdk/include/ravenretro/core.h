/* SPDX-License-Identifier: AGPL-3.0-only */
#ifndef RAVENRETRO_CORE_H
#define RAVENRETRO_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RR_ABI_VERSION 1u
#define RR_CAP_OBSERVATION 1u

enum rr_result {
    RR_OK = 0,
    RR_INVALID = -1,
    RR_INCOMPATIBLE = -2,
    RR_UNSUPPORTED = -3,
    RR_BAD_STATE = -4,
    RR_LOAD_FAILED = -5,
    RR_CORE_FAILED = -6,
    RR_BUFFER = -7
};

/* Une surface ARGB8888 compacte, son PCM16 stéréo entrelacé. */
typedef struct rr_format {
    uint32_t width, height;
    double fps;
    uint32_t audio_hz;
    uint32_t max_samples; /* valeurs int16_t par trame, canaux compris */
    uint32_t memory_size; /* espace logique [0, taille), ou zéro */
} rr_format;

/* Capacités en éléments. Les deux buffers appartiennent à l'hôte. */
typedef struct rr_frame {
    uint32_t* pixels;
    uint32_t pixel_capacity;
    int16_t* samples;
    uint32_t sample_capacity;
    uint32_t sample_count;
} rr_frame;

/* Table statique immuable, publiée par une fonction C propre à chaque fournisseur.
 * Appels synchrones et sérialisés. Aucun pointeur de tampon ne survit à un appel. */
typedef struct rr_core {
    uint32_t abi_version, struct_size;
    const char* id;
    const char* system;
    uint32_t capabilities;
    uint32_t button_mask;
    void* (*create)(void);
    void (*destroy)(void* instance);
    int32_t (*load)(void* instance, const uint8_t* data, uint32_t size, rr_format* format);
    int32_t (*step)(void* instance, uint32_t buttons, rr_frame* frame);
    /* Facultatif. Retourne le nombre d'octets réellement lus, sans avancer le cœur. */
    uint32_t (*read)(const void* instance, uint32_t address, uint8_t* output, uint32_t size);
} rr_core;

#ifdef __cplusplus
}
#endif
#endif
