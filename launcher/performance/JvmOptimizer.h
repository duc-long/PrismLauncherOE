// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QStringList>
#include <cstdint>

namespace Performance {

class JvmOptimizer {
public:
    /**
     * @brief Generates optimal JVM GC and memory arguments tailored for modern Minecraft
     * and integrated GPUs like Intel Iris Xe.
     *
     * Adheres to user-guided priorities:
     * - UseG1GC: Keep
     * - MaxGCPauseMillis: 100ms (balanced to avoid CPU starvation of Iris Xe)
     * - ParallelRefProcEnabled: Keep
     * - AlwaysPreTouch: Removed (avoid early physical RAM commitment)
     * - G1HeapRegionSize: Removed (let JVM calculate dynamic region size)
     * - UseStringDeduplication: Off by default (avoid CPU overhead)
     */
    static QStringList getOptimizedJvmArgs(const QStringList& userExtraArgs, uint64_t minMemMiB, uint64_t maxMemMiB);
};

} // namespace Performance
