// SPDX-License-Identifier: AGPL-3.0-only
#include "registry/corvuscore.h"
#include "session/core_session.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace {
using Rom = std::array<uint8_t, 32768>;

// Programme de contrôle original, généré sans BIOS ni données externes.
// Les 220 premières tuiles dessinent un paysage de 160 x 88 pixels.
void artwork(Rom& rom) {
    auto pixel = [&](int tile, int x, int y, int color) {
        for (int bit = 0; bit < 2; ++bit)
            if (color & (1 << bit))
                rom[0x1000 + tile * 16 + y * 2 + bit] |= 128 >> x;
    };
    constexpr uint8_t title[6][7] = {{14, 17, 16, 16, 16, 17, 14}, // C
                                     {14, 17, 17, 17, 17, 17, 14}, // O
                                     {30, 17, 17, 30, 20, 18, 17}, // R
                                     {17, 17, 17, 17, 17, 10, 4},  // V
                                     {17, 17, 17, 17, 17, 17, 14}, // U
                                     {15, 16, 16, 14, 1, 1, 30}};  // S
    for (int y = 0; y < 88; ++y) {
        for (int x = 0; x < 160; ++x) {
            const int dx = x - 80, dy = y - 59;
            int color = (x * 89 + y * 43 + x * y) % 367 == 7 ? 2 : 0;
            if (y >= 10 && y < 31 && x >= 17 && x < 143) {
                const int col = (x - 17) / 3;
                if (col % 7 < 5 && (title[col / 7][(y - 10) / 3] & (16 >> (col % 7))))
                    color = 3;
            }
            if (dx * dx + dy * dy < 21 * 21)
                color = y > 52 && y % 4 == 0 ? 0 : 2;
            if (y > 60 - std::abs(dx) / 4 + std::abs(x % 38 - 19) / 2)
                color = 1;
            if (y > 68 - std::abs(dx) / 5 + std::abs(x % 27 - 13) / 2)
                color = 0;
            if (y >= 74)
                color = y % 3 == 2 && std::abs(dx + y % 7 - 3) < 88 - y
                            ? 2
                            : ((x + 13 * y) % 51 < 11 ? 1 : 0);
            const int tile = (y / 8) * 20 + x / 8;
            rom[0x2800 + y / 8 * 32 + x / 8] = tile;
            pixel(tile, x % 8, y % 8, color);
        }
    }

    // Droite, gauche, haut, bas, A, B, Select et Start. Fond clair à l'appui.
    constexpr uint8_t icons[8][5] = {{4, 2, 31, 2, 4},  {4, 8, 31, 8, 4},     {4, 14, 21, 4, 4},
                                     {4, 4, 21, 14, 4}, {14, 17, 31, 17, 17}, {30, 17, 30, 17, 30},
                                     {0, 0, 31, 0, 0},  {8, 12, 14, 12, 8}};
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            for (int i = 0; i < 8; ++i) {
                const bool ink =
                    x >= 1 && x <= 5 && y >= 1 && y <= 5 && (icons[i][y - 1] & (32 >> x));
                pixel(220 + i * 2, x, y, ink ? 3 : 1);
                pixel(221 + i * 2, x, y, ink ? 0 : 2);
            }
            if (y == 3 || y == 4) {
                pixel(236, x, y, 1);
                pixel(237, x, y, 2);
            }
        }
    }
    for (int x = 1; x < 19; ++x)
        rom[0x2800 + 12 * 32 + x] = 236;
}

Rom fixture() {
    Rom rom{};
    artwork(rom);
    rom[0x100] = 0xc3; // JP $0150
    rom[0x101] = 0x50;
    rom[0x102] = 0x01;
    rom[0x143] = 0xc0;
    for (int i = 0x134; i <= 0x14c; ++i)
        rom[0x14d] -= rom[i] + 1;

    size_t cursor = 0x150;
    auto emit = [&](std::initializer_list<uint8_t> bytes) {
        for (auto byte : bytes)
            rom.at(cursor++) = byte;
    };
    auto io = [&](uint8_t reg, uint8_t value) { emit({0x3e, value, 0xe0, reg}); };
    emit({0xf3}); // DI
    io(0x40, 0);
    io(0x68, 0x80);
    for (uint16_t color : {0x2042, 0x450c, 0x23bf, 0x7ffe}) {
        io(0x69, color & 255);
        io(0x69, color >> 8);
    }
    // Copier les tuiles et la carte depuis $1000 vers $8000 avec le LCD éteint.
    emit({0x21, 0x00, 0x10, 0x11, 0x00, 0x80, 0x01, 0x40, 0x1a});
    emit({0x2a, 0x12, 0x13, 0x0b, 0x78, 0xb1, 0x20, 0xf8});
    io(0x26, 0x80);
    io(0x24, 0x55);
    io(0x25, 0x22);
    io(0x16, 0x80);
    io(0x17, 0x71);
    io(0x18, 0x40);
    auto click = [&]() { io(0x19, 0x87); };
    click();
    io(0x40, 0x91);
    emit({0x16, 0, 0x0e, 0}); // D = boutons précédents, C = compteur.
    const auto loop = cursor;
    emit({0xf0, 0x44, 0xfe, 144, 0x38, 0xfa}); // Attendre VBlank.
    io(0, 0x10);
    emit({0xf0, 0, 0x2f, 0xe6, 15, 0xcb, 0x37, 0x47}); // JOYP, actions dans B.
    io(0, 0x20);
    emit({0xf0, 0, 0x2f, 0xe6, 15, 0xb0, 0x47}); // Ajouter les directions.
    emit({0xaa, 0xa0, 0x28, 4});                 // (A XOR D) AND B, bip sur front montant.
    click();
    emit({0x50}); // LD D,B
    for (int i = 0; i < 8; ++i) {
        // Choisir la tuile claire selon la retenue de SRL B.
        emit({0xcb, 0x38, 0x3e, static_cast<uint8_t>(220 + 2 * i), 0xce, 0, 0xea,
              static_cast<uint8_t>(0xe2 + 2 * i), 0x99});
    }
    // Marqueur de progression sur la ligne 12, un déplacement toutes les quatre trames.
    emit({0x0c, 0x79, 0xfe, 72, 0x38, 2, 0x0e, 0});
    for (int i = 0; i < 18; ++i)
        emit({0x79, 0xe6, 0xfc, 0xfe, static_cast<uint8_t>(4 * i), 0x3e, 236, 0x20, 1, 0x3c, 0xea,
              static_cast<uint8_t>(0x81 + i), 0x99});
    emit({0xf0, 0x44, 0xfe, 144, 0x30, 0xfa}); // Attendre le retour en zone visible.
    emit({0xc3, static_cast<uint8_t>(loop), static_cast<uint8_t>(loop >> 8)});
    assert(cursor < 0x1000);
    uint16_t sum = 0;
    for (auto byte : rom)
        sum += byte;
    rom[0x14e] = sum >> 8;
    rom[0x14f] = sum & 255;
    return rom;
}
} // namespace

int main(int argc, char** argv) {
    using namespace corvusretro;
    Registry registry;
    assert(registry.add(corvuscore_cgb()) == CR_OK);
    const auto* core = registry.find("corvuscore-cgb");
    CoreSession session;
    assert(session.begin(core, CR_CAP_OBSERVATION) == CR_UNSUPPORTED);
    assert(session.begin(core) == CR_OK);
    const auto data = fixture();
    assert(session.load(std::span(data).first(42), "short") == CR_LOAD_FAILED);
    assert(session.close() == CR_OK);
    assert(session.begin(core) == CR_OK);
    assert(session.load(data, "controle") == CR_OK);
    const auto format = session.format();
    assert(format.width == 160 && format.height == 144 && format.audio_hz == 48000);
    std::vector<uint32_t> pixels(160 * 144);
    std::vector<int16_t> audio(format.max_samples);
    assert(session.start() == CR_OK);
    uint32_t count = 0;
    auto step = [&](uint32_t buttons) {
        assert(session.step(buttons, pixels, audio, count) == CR_OK);
        assert(count > 0 && count % 2 == 0);
    };
    step(0);
    step(0);
    auto idle = pixels;
    assert(idle[0] == 0xff101042 && idle[59 * 160 + 80] == 0xffffef42);
    for (unsigned i = 0; i < 8; ++i) {
        const auto mask = (1u << i) | (1u << ((i + 4) % 8));
        step(mask);
        assert(std::any_of(audio.begin(), audio.begin() + count, [](auto x) { return x != 0; }));
        for (unsigned j = 0; j < 8; ++j) {
            const auto pos = 120 * 160 + 16 + j * 16;
            assert((pixels[pos] != idle[pos]) == bool(mask & (1u << j)));
        }
        step(0);
        assert(std::equal(pixels.begin() + 120 * 160, pixels.end(), idle.begin() + 120 * 160));
    }
    assert(session.pause() == CR_OK);
    assert(session.step(0, pixels, audio, count) == CR_BAD_STATE);
    assert(session.start() == CR_OK);
    step(0);
    assert(session.close() == CR_OK);
    if (argc == 2) {
        std::ofstream file(argv[1], std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        file.close();
        assert(file);
    }
    std::puts("CGB 160x144, PCM16 48000 Hz, 8 boutons par paires, pause et reprise OK");
}
