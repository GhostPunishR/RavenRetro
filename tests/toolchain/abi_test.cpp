#include "abi_probe.h"

#include <cstdio>

namespace {
int calls = 0;

extern "C" std::uint64_t echo(std::uint64_t challenge) noexcept {
    ++calls;
    return challenge;
}
} // namespace

int main() {
    constexpr CorvusRetroProbe valid{sizeof(CorvusRetroProbe), 1, 0};
    if (abi_probe() != 0) {
        std::puts("Échec du trajet C++ / Rust / C++");
        return 1;
    }
    if (corvusretro_validate_probe({15, 1, 0}, echo) != -1 ||
        corvusretro_validate_probe({16, 2, 0}, echo) != -2 ||
        corvusretro_validate_probe(valid, nullptr) != -3 || calls != 0) {
        std::puts("En-tête invalide ou rappel absent mal traité");
        return 1;
    }
    if (corvusretro_validate_probe(valid, echo) != -4 || calls != 1) {
        std::puts("Réponse incorrecte ou nombre de rappels inattendu");
        return 1;
    }
    return 0;
}
