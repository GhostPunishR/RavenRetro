// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <ravenretro/core.h>

#include <array>
#include <cstdint>
#include <string_view>

namespace raven {

inline int validate_core(const rr_core* core, std::uint32_t required = 0) noexcept {
    if (!core)
        return RR_INVALID;
    // L'en-tête fixe doit être compatible avant toute lecture de la table.
    if (core->abi_version != RR_ABI_VERSION || core->struct_size != sizeof(rr_core))
        return RR_INCOMPATIBLE;
    if ((core->capabilities & ~RR_CAP_OBSERVATION) || (required & ~core->capabilities))
        return RR_UNSUPPORTED;
    if (!core->id || !*core->id || !core->system || !*core->system || !core->create ||
        !core->destroy || !core->load || !core->step)
        return RR_INVALID;
    if (bool(core->capabilities & RR_CAP_OBSERVATION) != bool(core->read))
        return RR_INVALID;
    return RR_OK;
}

// L'assemblage enregistre les tables statiques liées au build avant toute lecture concurrente.
class Registry {
  public:
    int add(const rr_core* core) noexcept {
        if (const int result = validate_core(core); result != RR_OK)
            return result;
        if (find(core->id))
            return RR_INVALID;
        if (count_ == cores_.size())
            return RR_BUFFER;
        cores_[count_++] = core;
        return RR_OK;
    }

    const rr_core* find(std::string_view id) const noexcept {
        for (std::size_t i = 0; i < count_; ++i) {
            if (id == cores_[i]->id)
                return cores_[i];
        }
        return nullptr;
    }

    std::size_t size() const noexcept { return count_; }

  private:
    std::array<const rr_core*, 16> cores_{};
    std::size_t count_ = 0;
};

} // namespace raven
