#include "abi_probe.h"

#include <cstddef>
#include <type_traits>

static_assert(std::is_standard_layout_v<CorvusRetroProbe>);
static_assert(std::is_trivially_copyable_v<CorvusRetroProbe>);
static_assert(sizeof(CorvusRetroProbe) == 16 && alignof(CorvusRetroProbe) == 8);
static_assert(offsetof(CorvusRetroProbe, size) == 0);
static_assert(offsetof(CorvusRetroProbe, version) == 4);
static_assert(offsetof(CorvusRetroProbe, challenge) == 8);

extern "C" {
static std::uint64_t invert(std::uint64_t challenge) noexcept { return ~challenge; }
}

int abi_probe() noexcept {
    constexpr CorvusRetroProbe probe{sizeof(CorvusRetroProbe), 1, 0xFEDCBA9876543210ULL};
    return corvusretro_validate_probe(probe, invert);
}
