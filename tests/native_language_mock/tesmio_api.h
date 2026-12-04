#pragma once
#include <cstddef>
// Test double only. Not a real Tesmio ABI header and never in plugin include paths.
struct TsmHost {
    void* exeModule;
    unsigned char* exeBase;
    std::size_t exeSize;
    void** (*findIatSlot)(void*, const char*, const char*);
    void (*log)(const char*, ...);
    int (*patchIat)(void*, const char*, const char*, void*, void**, const char*);
};
