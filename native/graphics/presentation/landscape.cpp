#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace {
using Color = std::uint32_t;
constexpr int width = 320;
constexpr int height = 180;
constexpr int shore = 114;
constexpr int sun = 169;

// Couleurs RGB de la scène, conversion en RGBA au dernier moment.
Color rgba(Color rgb) noexcept {
    return 0xff000000u | ((rgb & 255) << 16) | (rgb & 0xff00) | (rgb >> 16);
}

Color blend(Color a, Color b, int t, int scale) noexcept {
    Color result = 0;
    for (int shift : {0, 8, 16}) {
        int start = (a >> shift) & 255;
        int end = (b >> shift) & 255;
        result |= static_cast<Color>(start + (end - start) * t / scale) << shift;
    }
    return result;
}

unsigned noise(unsigned x, unsigned y) noexcept {
    unsigned v = x * 393241u + y * 716389u;
    v = (v ^ (v >> 11)) * 162217u;
    return v ^ (v >> 13);
}

Color sky(int x, int y) noexcept {
    const int dx = x - sun;
    const int distance = dx * dx + (y - 79) * (y - 79);
    if (distance <= 30 * 30 && (y < 79 || y % 6 > (y - 79) / 9)) {
        return blend(0xfff9cd, 0xff9166, y - 49, 60);
    }
    if (y < 53 && noise(x, y) % 141 == 1)
        return 0xffe6ed;
    const int band = y / 3 * 3;
    Color base =
        y < 54 ? blend(0x17143f, 0x934da5, band, 54) : blend(0x934da5, 0xff9776, band - 54, 60);
    if (y > 40 && noise((x + y * 11) / 27, y / 2) % 17 == 0) {
        base = blend(base, 0xff9aa9, 1, 3);
    }
    return blend(base, 0xffb467, std::max(0, 86 * 86 - distance), 86 * 86);
}

int ridge(int x, const int (&points)[17]) noexcept {
    const int i = x / 20;
    return points[i] + (points[i + 1] - points[i]) * (x % 20) / 20 +
           static_cast<int>(noise(x / 3, 0) % 3);
}

Color mountain(int x, int y) noexcept {
    constexpr int far[] = {81, 65, 73, 52, 74, 69, 84, 94, 89, 98, 79, 82, 59, 68, 51, 65, 77};
    constexpr int near[] = {60,  75, 92,  83, 95, 92, 104, 102, 110,
                            108, 99, 101, 90, 92, 79, 69,  55};
    const int edge = ridge(x, near);
    if (y >= edge)
        return blend(0x35205e, 0x593376, y - edge, 64);
    const int peak = ridge(x, far);
    if (y < peak)
        return sky(x, y);
    const int light = (x < sun ? 1 : -1) * (far[x / 20 + 1] - far[x / 20]);
    if (light > 0 && y - peak < light - (x % 5))
        return 0xde739b;
    return blend(0x643580, 0xb75287, y - peak, 67);
}

Color lake(int x, int y, unsigned frame) noexcept {
    const int depth = y - shore;
    const unsigned ripple = noise((x + y * 19) / 7, y + frame);
    const int dx = std::abs(x - sun + static_cast<int>(ripple % 23) - 11);
    if (dx < 29 - depth / 3 && ripple % 7 < 4) {
        return blend(0xffe39c, 0xf0769f, depth, height - shore);
    }
    const Color reflection = mountain(x, shore - depth + static_cast<int>(ripple % 5));
    const Color base = blend(0xa252a8, 0x201c53, depth, height - shore);
    return blend(base, reflection, ripple % 4, 5);
}
} // namespace

// Surface de contrôle fixe, indépendante de la taille et du pas de ligne de la fenêtre.
void draw_landscape(std::uint32_t* pixels, int stride, unsigned frame) noexcept {
    for (int x = 0; x < width; ++x) {
        const int edge = std::min(x, width - x - 1);
        const int coast = 136 - edge / 4 + static_cast<int>(noise(x / 4, 5) % 4);
        for (int y = 0; y < height; ++y) {
            Color color = y < shore ? mountain(x, y) : lake(x, y, frame);
            if (edge < 92 && std::abs(y - shore) < coast - shore)
                color = 0x201338;
            if (edge < 50 && y > 150 + edge / 2)
                color = 0x110e2a;
            pixels[y * stride + x] = rgba(color);
        }
    }

    // Silhouettes des sapins, avec deux plans au bord du lac.
    for (int side : {0, 1}) {
        for (int i = 0; i < 21; ++i) {
            const int edge = 2 + i * 4;
            const int x = side ? width - 1 - edge : edge;
            const int base = 125 - edge / 8;
            const int size = 5 + static_cast<int>(noise(i, side) % (48 - i * 2));
            for (int p = 0; p < size; ++p) {
                const int radius = (p + p % 6) / 6;
                for (int dx = -radius; dx <= radius; ++dx) {
                    if (x + dx >= 0 && x + dx < width) {
                        pixels[(base - size + p) * stride + x + dx] = rgba(0x201338);
                    }
                }
            }
        }
    }
}

#ifdef __ANDROID__
#include <android/native_window.h>

int present(ANativeWindow* window, unsigned frame) noexcept {
    if (ANativeWindow_setBuffersGeometry(window, width, height, WINDOW_FORMAT_RGBA_8888) != 0) {
        return -2;
    }
    ANativeWindow_Buffer buffer{};
    if (ANativeWindow_lock(window, &buffer, nullptr) != 0)
        return -2;
    const bool usable = buffer.bits && buffer.width == width && buffer.height == height &&
                        buffer.stride >= width && buffer.stride <= INT32_MAX / height &&
                        buffer.format == WINDOW_FORMAT_RGBA_8888;
    if (usable) {
        draw_landscape(static_cast<Color*>(buffer.bits), buffer.stride, frame);
    }
    return ANativeWindow_unlockAndPost(window) == 0 && usable ? 0 : -3;
}
#endif
