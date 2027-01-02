#pragma once

#include <cstdint>

// Contrat privé avec rust/validation. Le message est transmis par valeur.
// Rust appelle le rappel une fois à la validation, sans le conserver.
struct CorvusRetroProbe {
    std::uint32_t size;
    std::uint32_t version;
    std::uint64_t challenge;
};

extern "C" {
using CorvusRetroReply = std::uint64_t(std::uint64_t) noexcept;
std::int32_t corvusretro_validate_probe(CorvusRetroProbe probe, CorvusRetroReply* reply) noexcept;
}

// 0 succès, -1 taille, -2 version, -3 rappel absent, -4 réponse incorrecte.
int abi_probe() noexcept;
