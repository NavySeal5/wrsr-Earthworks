// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace ew::optional_debug {
// No argument evaluation, native reads, or C++ exception propagation when off.
template<class Fn> void Run(bool enabled,Fn&& fn) noexcept {
    if(!enabled)return;
    try {fn();} catch (...) {} // diagnostic only; no productive state is passed
}
}
#define EW_DEBUG_LOG(...) do { ::ew::optional_debug::Run(::ew::BoundaryDebugEnabled(),[&](){host->log(__VA_ARGS__);}); } while(false)
