#include "abi_probe.h"

#include <cstddef>
#include <type_traits>

static_assert(std::is_standard_layout_v<RavenProbe>);
static_assert(std::is_trivially_copyable_v<RavenProbe>);
static_assert(sizeof(RavenProbe) == 16 && alignof(RavenProbe) == 8);
static_assert(offsetof(RavenProbe, size) == 0);
static_assert(offsetof(RavenProbe, version) == 4);
static_assert(offsetof(RavenProbe, challenge) == 8);

extern "C" {
static std::uint64_t invert(std::uint64_t challenge) noexcept { return ~challenge; }
}

int abi_probe() noexcept {
    constexpr RavenProbe probe{sizeof(RavenProbe), 1, 0xFEDCBA9876543210ULL};
    return raven_validate_probe(probe, invert);
}
