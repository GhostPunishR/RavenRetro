#pragma once

#include <cstdint>

// Contrat privé avec rust/validation. Le message est transmis par valeur.
// Rust appelle le rappel une fois à la validation, sans le conserver.
struct RavenProbe {
    std::uint32_t size;
    std::uint32_t version;
    std::uint64_t challenge;
};

extern "C" {
using RavenReply = std::uint64_t(std::uint64_t) noexcept;
std::int32_t raven_validate_probe(RavenProbe probe, RavenReply* reply) noexcept;
}

// 0 succès, -1 taille, -2 version, -3 rappel absent, -4 réponse incorrecte.
int abi_probe() noexcept;
