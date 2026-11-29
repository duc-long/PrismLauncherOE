// SPDX-License-Identifier: GPL-3.0-only
#include "MemoryManager.h"
#include "HardwareInfo.h"
#include <algorithm>

namespace Performance {

bool MemoryManager::isIntegratedGpu()
{
    const QStringList gpus = HardwareInfo::gpuInfo();
    for (const QString& gpu : gpus) {
        QString lower = gpu.toLower();
        if (lower.contains("iris") || lower.contains("uhd") || lower.contains("intel") ||
            lower.contains("radeon graphics") || lower.contains("vega")) {
            return true;
        }
    }
    return false;
}

uint64_t MemoryManager::getAvailableMemoryMiB()
{
    return HardwareInfo::availableRamMiB();
}

uint64_t MemoryManager::getTotalMemoryMiB()
{
    return HardwareInfo::totalRamMiB();
}

uint64_t MemoryManager::calculateOptimalHeap(uint64_t configuredMaxMiB)
{
    uint64_t total = getTotalMemoryMiB();
    bool igpu = isIntegratedGpu();

    if (total <= 3072) {
        return std::min<uint64_t>(configuredMaxMiB, 1024);
    }
    if (igpu && total <= 16384) {
        // Iris Xe needs at least 2 GB reserved for shared VRAM and Windows needs 2.5 GB.
        // Capping at 4096 MiB ensures VRAM and system never page to SSD.
        return std::min<uint64_t>(configuredMaxMiB, 4096);
    }
    return configuredMaxMiB;
}

MemoryStatus MemoryManager::checkMemory(uint64_t configuredMinMiB, uint64_t configuredMaxMiB)
{
    MemoryStatus status;
    status.totalRamMiB = getTotalMemoryMiB();
    status.availableRamMiB = getAvailableMemoryMiB();
    status.isIntegratedGpu = isIntegratedGpu();

    // Recommend optimal heap based on total RAM and GPU architecture
    if (status.totalRamMiB <= 3072) {
        status.recommendedMinHeapMiB = 512;
        status.recommendedMaxHeapMiB = 1024;
    } else if (status.totalRamMiB <= 4096) {
        status.recommendedMinHeapMiB = 512;
        status.recommendedMaxHeapMiB = status.isIntegratedGpu ? 1536 : 2048;
    } else if (status.totalRamMiB <= 8192) {
        status.recommendedMinHeapMiB = 1024;
        status.recommendedMaxHeapMiB = status.isIntegratedGpu ? 3072 : 3584;
    } else if (status.totalRamMiB <= 16384) {
        status.recommendedMinHeapMiB = 1024;
        status.recommendedMaxHeapMiB = status.isIntegratedGpu ? 4096 : 6144;
    } else {
        status.recommendedMinHeapMiB = 1024;
        status.recommendedMaxHeapMiB = 6144;
    }

    uint64_t maxMem = std::max(configuredMinMiB, configuredMaxMiB);

    if (status.totalRamMiB <= 3072) {
        status.isLowMemory = true;
        status.adviceMessage = QString(
            "Low system RAM detected (%1 MiB). Windows and background services leave very little memory. "
            "Allocating more than %2 MiB may cause severe paging or crash. Recommend older Minecraft versions (<=1.12.2).")
            .arg(status.totalRamMiB)
            .arg(status.recommendedMaxHeapMiB);
    } else if (status.isIntegratedGpu && maxMem > 5120 && status.totalRamMiB <= 16384) {
        status.isLowMemory = true;
        status.adviceMessage = QString(
            "Integrated GPU detected (shared UMA memory). Allocating %1 MiB leaves limited memory for Iris Xe VRAM and may cause stuttering. Recommended max heap: %2 MiB.")
            .arg(maxMem)
            .arg(status.recommendedMaxHeapMiB);
    } else if (status.availableRamMiB > 0 && static_cast<double>(maxMem) * 0.7 > static_cast<double>(status.availableRamMiB)) {
        status.isLowMemory = true;
        status.adviceMessage = QString(
            "Current free RAM (%1 MiB) is lower than requested heap (%2 MiB). Recommended max heap: %3 MiB.")
            .arg(status.availableRamMiB)
            .arg(maxMem)
            .arg(status.recommendedMaxHeapMiB);
    }

    return status;
}

} // namespace Performance
