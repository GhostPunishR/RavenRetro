/* SPDX-License-Identifier: AGPL-3.0-only */
#pragma once

#include <array>
#include <ravenretro/core.h>

extern "C" const rr_core* raven_gbc(void);
std::array<uint8_t, 32768> gbc_fixture();
