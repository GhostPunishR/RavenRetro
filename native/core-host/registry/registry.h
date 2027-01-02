// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <corvusretro/core.h>

#include <array>
#include <cstdint>
#include <string_view>

namespace corvusretro {

inline int validate_core(const cr_core* core, std::uint32_t required = 0) noexcept {
    if (!core)
        return CR_INVALID;
    // L'en-tête fixe doit être compatible avant toute lecture de la table.
    if (core->abi_version != CR_ABI_VERSION || core->struct_size != sizeof(cr_core))
        return CR_INCOMPATIBLE;
    if ((core->capabilities & ~CR_CAP_OBSERVATION) || (required & ~core->capabilities))
        return CR_UNSUPPORTED;
    if (!core->id || !*core->id || !core->system || !*core->system || !core->create ||
        !core->destroy || !core->load || !core->step)
        return CR_INVALID;
    if (bool(core->capabilities & CR_CAP_OBSERVATION) != bool(core->read))
        return CR_INVALID;
    return CR_OK;
}

// L'assemblage enregistre les tables statiques liées au build avant toute lecture concurrente.
class Registry {
  public:
    int add(const cr_core* core) noexcept {
        if (const int result = validate_core(core); result != CR_OK)
            return result;
        if (find(core->id))
            return CR_INVALID;
        if (count_ == cores_.size())
            return CR_BUFFER;
        cores_[count_++] = core;
        return CR_OK;
    }

    const cr_core* find(std::string_view id) const noexcept {
        for (std::size_t i = 0; i < count_; ++i) {
            if (id == cores_[i]->id)
                return cores_[i];
        }
        return nullptr;
    }

    std::size_t size() const noexcept { return count_; }

  private:
    std::array<const cr_core*, 16> cores_{};
    std::size_t count_ = 0;
};

} // namespace corvusretro
