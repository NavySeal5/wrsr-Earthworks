// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string_view>
namespace ew {
// WRSR 1.2.0.9, EXE RVA 0x351c60: a stored name beginning with
// the exact case-sensitive nine UTF-16 characters "Building " is treated
// as the native default, independently of building ID or slot. The native
// title builder at RVA 0x351688 calls that predicate. Match it only for
// recognized Earthworks assets. Empty names also use the existing fallback.
inline bool IsGeneratedBuildingName(std::string_view name) noexcept {
    constexpr std::string_view prefix="Building ";
    return name.empty() || name.substr(0,prefix.size())==prefix;
}
}
