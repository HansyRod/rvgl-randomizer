#pragma once

#include <cstdint>

#if defined(__linux__)
#include "Addresses_Linux64.h"
#else
#define RVGL_RANDOMIZER_USE_PLATFORM_ADDRESS_RESOLVER
#include "Addresses.h"
#undef RVGL_RANDOMIZER_USE_PLATFORM_ADDRESS_RESOLVER
#endif

namespace RVGL {

uintptr_t ModuleBase();
uintptr_t AbsFromRva(uint32_t rva);
uint8_t* GetTrackProgressCache();

// Windows RVGL accesses several globals through MinGW .refptr.* pointer slots,
// while Linux RVGL (non-PIE ELF) stores those globals directly at the RVA.
template <typename T>
inline T* ResolveGlobalPtr(uint32_t rva) {
#if defined(__linux__)
    return reinterpret_cast<T*>(AbsFromRva(rva));
#else
    return *reinterpret_cast<T**>(AbsFromRva(rva));
#endif
}

} // namespace RVGL

inline uintptr_t AbsFromRva(uint32_t rva) {
    return RVGL::AbsFromRva(rva);
}
