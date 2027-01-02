// SPDX-License-Identifier: AGPL-3.0-only
#include "ravencore_gbc.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <ravenemu/bridge.h>

namespace {
static_assert(RAVENEMU_API_VERSION == 0);
constexpr uint32_t buttons = 0xff;
constexpr uint32_t sample_limit = 4096;
// Carte GBC de RavenCore, y compris les banques supplémentaires de RAM de cartouche.
constexpr uint32_t memory_limit = 0x34000;

void* create() noexcept { return ravenemu_create(RAVENEMU_GBC); }

void destroy(void* instance) noexcept {
    if (instance)
        ravenemu_destroy(static_cast<ravenemu_bridge*>(instance));
}

int32_t load(void* instance, const uint8_t* data, uint32_t size, cr_format* format) noexcept {
    if (!instance || !data || !size || !format)
        return CR_INVALID;
    auto* core = static_cast<ravenemu_bridge*>(instance);
    if (!ravenemu_load(core, data, size, nullptr, 0))
        return CR_LOAD_FAILED;
    const auto fps = ravenemu_video_fps(core);
    const auto rate = ravenemu_audio_rate(core);
    if (ravenemu_video_width(core) != 160 || ravenemu_video_height(core) != 144 ||
        !std::isfinite(fps) || fps <= 0 || rate <= 0 || 2 * std::ceil(rate / fps) > sample_limit) {
        return CR_INCOMPATIBLE;
    }
    *format = {160, 144, fps, static_cast<uint32_t>(rate), sample_limit, memory_limit};
    return CR_OK;
}

int32_t step(void* instance, uint32_t pressed, cr_frame* frame) noexcept {
    if (!instance || !frame || !frame->pixels || !frame->samples)
        return CR_INVALID;
    frame->sample_count = 0;
    if (pressed & ~buttons)
        return CR_UNSUPPORTED;
    if (frame->pixel_capacity < 160 * 144 || frame->sample_capacity < sample_limit)
        return CR_BUFFER;

    auto* core = static_cast<ravenemu_bridge*>(instance);
    for (int button = RAVENEMU_UP; button <= RAVENEMU_SELECT; ++button) {
        if (!ravenemu_set_button(core, button, (pressed >> button) & 1u))
            return CR_CORE_FAILED;
    }
    if (!ravenemu_run_frame(core, frame->pixels, frame->pixel_capacity))
        return CR_CORE_FAILED;
    const auto count = ravenemu_read_audio(core, frame->samples, sample_limit);
    if (count > sample_limit || count % 2 != 0)
        return CR_CORE_FAILED;
    frame->sample_count = static_cast<uint32_t>(count);
    return CR_OK;
}

uint32_t observe(const void* instance, uint32_t address, uint8_t* output, uint32_t size) noexcept {
    if (!instance || !output || !size || address >= memory_limit || size > memory_limit - address) {
        return 0;
    }
    const auto* core = static_cast<const ravenemu_bridge*>(instance);
    const auto count = ravenemu_read_achievement_memory(core, address, output, size);
    return count <= size ? static_cast<uint32_t>(count) : 0;
}
} // namespace

extern "C" const cr_core* ravencore_gbc(void) {
    if (ravenemu_api_version() != RAVENEMU_API_VERSION)
        return nullptr;
    const auto* version = ravenemu_version();
    if (!version || std::strcmp(version, "0.19.0") != 0)
        return nullptr;
    static constexpr cr_core adapter{
        CR_ABI_VERSION, sizeof(cr_core), "ravencore-gbc", "gbc", CR_CAP_OBSERVATION,
        buttons,        create,          destroy,         load,  step,
        observe,
    };
    return &adapter;
}

std::array<uint8_t, 32768> gbc_fixture() {
    // Cartouche synthétique sans logo, contrôleur de banque ni RAM externe.
    std::array<uint8_t, 32768> rom{};
    rom[0x100] = 0xc3; // JP $0150
    rom[0x101] = 0x50;
    rom[0x102] = 0x01;
    rom[0x143] = 0xc0; // CGB uniquement
    for (size_t i = 0x134; i <= 0x14c; ++i) {
        rom[0x14d] = static_cast<uint8_t>(rom[0x14d] - rom[i] - 1);
    }
    constexpr uint8_t code[]{
        0xf3,             // DI
        0x3e, 0x5a,       // LD A,$5A
        0xea, 0x23, 0xc1, // LD ($C123),A
        0x3e, 0x10,       // Sélection des boutons d'action
        0xe0, 0x00,       // LDH ($FF00),A
        0xf0, 0x00,       // Boucle : lire le registre JOYP
        0xe6, 0x01,       // Isoler la touche A, active à zéro
        0xea, 0x24, 0xc1, // LD ($C124),A
        0x18, 0xf7,       // JR -9
    };
    std::copy_n(code, sizeof(code), rom.begin() + 0x150);
    uint32_t sum = 0;
    for (const auto byte : rom)
        sum += byte;
    rom[0x14e] = static_cast<uint8_t>(sum >> 8);
    rom[0x14f] = static_cast<uint8_t>(sum);
    return rom;
}
