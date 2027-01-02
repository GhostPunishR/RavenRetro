// SPDX-License-Identifier: AGPL-3.0-only
#include "hybride.h"

#include <new>
#include <ravenhybride/cgb.h>

namespace {
static_assert(RAVEN_CGB_ABI_VERSION == 1);
constexpr uint32_t buttons = RAVEN_CGB_RIGHT | RAVEN_CGB_LEFT | RAVEN_CGB_UP | RAVEN_CGB_DOWN |
                             RAVEN_CGB_A | RAVEN_CGB_B | RAVEN_CGB_SELECT | RAVEN_CGB_START;
constexpr uint32_t sample_limit = 4096;
constexpr double fps = 4194304.0 / (456 * 154);

struct Context {
    raven_cgb_handle* handle = nullptr;
    uint16_t rgb[RAVEN_CGB_PIXELS];
    ~Context() { raven_cgb_destroy(handle); }
};

void* create() noexcept { return new (std::nothrow) Context; }

void destroy(void* ptr) noexcept { delete static_cast<Context*>(ptr); }

int32_t load(void* ptr, const uint8_t* data, uint32_t size, rr_format* format) noexcept {
    auto* context = static_cast<Context*>(ptr);
    if (!context || !data || !format || !size)
        return RR_INVALID;
    if (context->handle)
        return RR_BAD_STATE;
    const auto status = raven_cgb_create(data, size, &context->handle);
    if (status != RAVEN_CGB_OK)
        return status == RAVEN_CGB_INVALID_DATA ? RR_LOAD_FAILED : RR_CORE_FAILED;
    *format = {RAVEN_CGB_WIDTH, RAVEN_CGB_HEIGHT, fps, RAVEN_CGB_AUDIO_RATE, sample_limit, 0};
    return RR_OK;
}

// Répliquer les trois bits de poids fort pour couvrir toute la plage [0,255].
constexpr uint32_t channel(uint16_t rgb, unsigned shift) {
    const auto value = (rgb >> shift) & 31u;
    return (value << 3) | (value >> 2);
}

int32_t step(void* ptr, uint32_t pressed, rr_frame* out) noexcept {
    auto* context = static_cast<Context*>(ptr);
    if (!context || !out || !out->pixels || !out->samples)
        return RR_INVALID;
    out->sample_count = 0;
    if (!context->handle)
        return RR_BAD_STATE;
    if (pressed & ~buttons)
        return RR_UNSUPPORTED;
    if (out->pixel_capacity < RAVEN_CGB_PIXELS || out->sample_capacity < sample_limit)
        return RR_BUFFER;

    auto* handle = context->handle;
    if (raven_cgb_set_buttons(handle, static_cast<uint8_t>(pressed)) != RAVEN_CGB_OK)
        return RR_CORE_FAILED;
    uint32_t steps = 0;
    // L'ABI rr_core v1 ne sait pas signaler de pas sans trame. Ne jamais présenter
    // une image partielle ni tenter indéfiniment de sortir d'un STOP ou d'un LCD éteint.
    const auto status = raven_cgb_run_frame(handle, RAVEN_CGB_MAX_STEPS, &steps);
    if (status == RAVEN_CGB_STOPPED || status == RAVEN_CGB_LIMIT_REACHED)
        return RR_UNSUPPORTED;
    if (status != RAVEN_CGB_OK || !steps ||
        raven_cgb_copy_video(handle, context->rgb, RAVEN_CGB_PIXELS) != RAVEN_CGB_OK)
        return RR_CORE_FAILED;

    uint32_t pairs = 0;
    if (raven_cgb_read_audio(handle, out->samples, sample_limit / 2, &pairs) != RAVEN_CGB_OK ||
        pairs > sample_limit / 2)
        return RR_CORE_FAILED;
    out->sample_count = pairs * 2;
    for (unsigned i = 0; i < RAVEN_CGB_PIXELS; ++i) {
        const auto color = context->rgb[i];
        out->pixels[i] =
            0xff000000u | (channel(color, 0) << 16) | (channel(color, 5) << 8) | channel(color, 10);
    }
    return RR_OK;
}
} // namespace

const rr_core* raven::hybride() noexcept {
    static const rr_core table{RR_ABI_VERSION,
                               sizeof(rr_core),
                               "ravenhybride-cgb",
                               "gbc",
                               0,
                               buttons,
                               create,
                               destroy,
                               load,
                               step,
                               nullptr};
    return raven_cgb_abi_version() == RAVEN_CGB_ABI_VERSION ? &table : nullptr;
}
