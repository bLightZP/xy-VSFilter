#pragma once

#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>

namespace NativeCacheLimit {
    inline int AutomaticMiB(uint64_t physicalBytes, uint64_t virtualBytes, uint64_t availableVirtualBytes)
    {
        uint64_t usableBytes = physicalBytes < virtualBytes ? physicalBytes : virtualBytes;
        if (sizeof(size_t) == 4 && availableVirtualBytes < usableBytes)
            usableBytes = availableVirtualBytes;
        const uint64_t quarterOfMemoryMiB = usableBytes >> 22;
        // The existing automatic limit reserves most of the Win32 address space for the host.
        const uint64_t ceilingMiB = sizeof(size_t) == 4 ? SIZE_MAX >> 23 : INT_MAX;
        return static_cast<int>(quarterOfMemoryMiB < ceilingMiB ? quarterOfMemoryMiB : ceilingMiB);
    }

    inline int AutomaticMiB()
    {
        MEMORYSTATUSEX memory = {};
        memory.dwLength = sizeof(memory);
        return GlobalMemoryStatusEx(&memory)
            ? AutomaticMiB(memory.ullTotalPhys, memory.ullTotalVirtual, memory.ullAvailVirtual)
            : 128;
    }

    inline size_t EffectiveBytes(int requestedMiB, int automaticMiB)
    {
        int mib = requestedMiB < 0 ? automaticMiB : requestedMiB;
        // Both architectures share a profile. Limit only the effective Win32 budget.
        if (sizeof(size_t) == 4 && mib > automaticMiB)
            mib = automaticMiB;
        return static_cast<size_t>(mib) << 20;
    }
}
