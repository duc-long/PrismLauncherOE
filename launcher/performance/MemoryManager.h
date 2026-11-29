// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdint>
#include <QString>

namespace Performance {

struct MemoryStatus {
    uint64_t totalRamMiB = 0;
    uint64_t availableRamMiB = 0;
    uint64_t recommendedMinHeapMiB = 1024;
    uint64_t recommendedMaxHeapMiB = 4096;
    bool isLowMemory = false;
    bool isIntegratedGpu = false;
    QString adviceMessage;
};

class MemoryManager {
public:
    static MemoryStatus checkMemory(uint64_t configuredMinMiB, uint64_t configuredMaxMiB);
    static bool isIntegratedGpu();
    static uint64_t getAvailableMemoryMiB();
    static uint64_t getTotalMemoryMiB();
};

} // namespace Performance
