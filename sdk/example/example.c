/* SPDX-License-Identifier: AGPL-3.0-only */
#include "example.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bytes[4]; /* graine, trame modulo 256, commandes, signature */
} machine;

static void* create(void) { return calloc(1, sizeof(machine)); }

static int32_t load(void* context, const uint8_t* data, uint32_t size, rr_format* format) {
    if (!context || !data || !format || size != 3 || data[0] != 'R' || data[1] != 'R')
        return RR_LOAD_FAILED;
    machine* m = context;
    *m = (machine){{data[2], 0, 0, 0xA5}};
    *format = (rr_format){2, 2, 60.0, 48000, 1600, 4};
    return RR_OK;
}

static int32_t load_basic(void* context, const uint8_t* data, uint32_t size, rr_format* format) {
    int32_t result = load(context, data, size, format);
    if (result == RR_OK)
        format->memory_size = 0;
    return result;
}

static int32_t step(void* context, uint32_t buttons, rr_frame* out) {
    if (!context || !out || buttons > 1)
        return RR_INVALID;
    if (!out->pixels || !out->samples || out->pixel_capacity < 4 || out->sample_capacity < 1600)
        return RR_BUFFER;
    machine* m = context;
    ++m->bytes[1];
    m->bytes[2] = (uint8_t)buttons;
    for (unsigned i = 0; i < 4; ++i)
        out->pixels[i] = 0xFF000000u | ((uint32_t)m->bytes[0] << 16) |
                         ((uint32_t)m->bytes[1] << 8) | (i ^ buttons);
    memset(out->samples, 0, 1600 * sizeof(int16_t));
    out->sample_count = 1600;
    return RR_OK;
}

static uint32_t read_bytes(const void* context, uint32_t address, uint8_t* out, uint32_t size) {
    const machine* m = context;
    if (!m || !out || address >= sizeof(m->bytes) || size > sizeof(m->bytes) - address)
        return 0;
    memcpy(out, m->bytes + address, size);
    return size;
}

const rr_core* rr_example(void) {
    static const rr_core core = {RR_ABI_VERSION,
                                 sizeof(rr_core),
                                 "example",
                                 "synthetic",
                                 RR_CAP_OBSERVATION,
                                 1,
                                 create,
                                 free,
                                 load,
                                 step,
                                 read_bytes};
    return &core;
}

const rr_core* rr_example_basic(void) {
    static const rr_core core = {RR_ABI_VERSION,
                                 sizeof(rr_core),
                                 "example-basic",
                                 "synthetic",
                                 0,
                                 1,
                                 create,
                                 free,
                                 load_basic,
                                 step,
                                 NULL};
    return &core;
}
