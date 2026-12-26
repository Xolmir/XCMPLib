// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * a16.hpp
 *   Internal A16 interface for filtered pixel buffers.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#pragma once
#include <cstdint>
#include <vector>

namespace xcmp {
using Bytes = std::vector<uint8_t>;
Bytes a16_encode(const Bytes &pixels);
Bytes a16_decode(const Bytes &payload);
}
