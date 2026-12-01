#pragma once

#include <cstdint>
#if defined(__linux__)
#include <dirent.h>
#endif

// ----------------------------------------------------------------------------
// Directory scanning structures
//
// These layouts are used by RVGL's VFS directory scanner. DirScan_Next returns
// a pointer to a DirEntry and receives a DirScanState allocated by its caller.
// OSDirHandle is intentionally opaque here; the DLL only stores its pointer in
// DirScanState and never accesses the handle fields directly.
// ----------------------------------------------------------------------------
struct OSDirHandle;

#pragma pack(push, 1)

struct DirScanState {
    char         path[256];       // +0x000
    int32_t      vfsMountIndex;   // +0x100
    uint8_t      _pad_104[4];     // +0x104
    OSDirHandle* pDirHandle;      // +0x108
};
static_assert(sizeof(DirScanState) == 0x110, "DirScanState size mismatch");

#if defined(_WIN32)
struct DirEntry {
    uint8_t _unused[6];           // +0x000
    uint16_t nameLen;             // +0x006
    char name[256];               // +0x008
};
static_assert(sizeof(DirEntry) == 0x108, "DirEntry size mismatch");

inline const char* GetDirEntryName(const DirEntry& entry) {
    return entry.name;
}
#elif defined(__linux__)
// Linux RVGL returns the pointer it received from readdir.
using DirEntry = dirent;

inline const char* GetDirEntryName(const DirEntry& entry) {
    return entry.d_name;
}
#endif

#pragma pack(pop)
