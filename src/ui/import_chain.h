// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>

namespace ew {

enum class ImportChain { Direct, Chained, Rejected };

// Examines the current value of an import slot. Another plugin can replace the engine
// export with its own function. A call to that function is safe only if it is
// executable code in a loaded module. For Chained, *module receives that module.
inline ImportChain CheckImportChain(const void* expected, const void* current, HMODULE* module = nullptr)
{
    if (module) *module = nullptr;
    if (!current) return ImportChain::Rejected;
    if (current == expected) return ImportChain::Direct;
    MEMORY_BASIC_INFORMATION memory{};
    if (!VirtualQuery(current, &memory, sizeof(memory)) || memory.State != MEM_COMMIT) return ImportChain::Rejected;
    constexpr DWORD executable = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if (!(memory.Protect & executable) || (memory.Protect & PAGE_GUARD)) return ImportChain::Rejected;
    HMODULE owner = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            static_cast<LPCWSTR>(current), &owner)) return ImportChain::Rejected;
    if (module) *module = owner;
    return ImportChain::Chained;
}

} // namespace ew
