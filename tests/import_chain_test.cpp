#include "import_chain.h"
#include <cassert>

namespace {
void LocalFunction() {}
const int readOnlyData = 1;
int writableData = 1;
}

int main()
{
    using ew::CheckImportChain;
    using ew::ImportChain;
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    assert(kernel);
    const auto* expected = reinterpret_cast<const void*>(GetProcAddress(kernel, "GetTickCount"));
    const auto* other = reinterpret_cast<const void*>(GetProcAddress(kernel, "GetCurrentProcessId"));
    assert(expected && other && expected != other);
    HMODULE module = nullptr;

    assert(CheckImportChain(expected, expected, &module) == ImportChain::Direct);
    assert(!module);

    // A function in the test executable.
    assert(CheckImportChain(expected, reinterpret_cast<const void*>(&LocalFunction), &module) == ImportChain::Chained);
    assert(module == GetModuleHandleW(nullptr));

    // A function in a different module.
    assert(CheckImportChain(expected, other, &module) == ImportChain::Chained);
    assert(module && module != GetModuleHandleW(nullptr));
    assert(CheckImportChain(expected, other) == ImportChain::Chained);

    assert(CheckImportChain(expected, nullptr, &module) == ImportChain::Rejected);
    assert(!module);
    assert(CheckImportChain(nullptr, nullptr) == ImportChain::Rejected);

    void* heap = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 64);
    assert(heap);
    assert(CheckImportChain(expected, heap, &module) == ImportChain::Rejected);
    HeapFree(GetProcessHeap(), 0, heap);

    // Data in a module is not executable.
    assert(CheckImportChain(expected, &readOnlyData, &module) == ImportChain::Rejected);
    assert(CheckImportChain(expected, &writableData, &module) == ImportChain::Rejected);

    // Executable private memory is not part of a module.
    void* code = VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    assert(code);
    assert(CheckImportChain(expected, code, &module) == ImportChain::Rejected);
    assert(!module);
    VirtualFree(code, 0, MEM_RELEASE);
    return 0;
}
