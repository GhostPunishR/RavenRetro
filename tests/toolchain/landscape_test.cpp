#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

void draw_landscape(std::uint32_t* pixels, int stride, unsigned frame) noexcept;

int main(int argc, char**) {
    constexpr int width = 320;
    constexpr int stride = width + 9;
    constexpr int height = 180;
    std::array<std::uint32_t, stride * height> first{}, second{};
    draw_landscape(first.data(), stride, 1);
    draw_landscape(second.data(), stride, 2);
    if (first == second)
        return 1;
    for (int y = 0; y < height; ++y) {
        const auto row = first.begin() + y * stride;
        if (!std::all_of(row, row + width, [](auto pixel) { return pixel >> 24 == 255; }))
            return 2;
        if (!std::all_of(row + width, row + stride, [](auto pixel) { return pixel == 0; }))
            return 3;
        // Export RGBA sur hôte little-endian pour l'aperçu de l'accueil.
        if (argc == 2 && std::fwrite(&*row, sizeof(*row), width, stdout) != width)
            return 4;
    }
    return 0;
}
