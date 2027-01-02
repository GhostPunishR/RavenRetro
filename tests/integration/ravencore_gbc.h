/* SPDX-License-Identifier: AGPL-3.0-only */
#pragma once

#include <array>
#include <corvusretro/core.h>

extern "C" const cr_core* ravencore_gbc(void);
std::array<uint8_t, 32768> gbc_fixture();
