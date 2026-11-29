// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QStringList>
#include <cstdint>
#include "java/JavaVersion.h"

namespace Performance {

class JvmOptimizer {
public:
    /**
     * @brief Generates optimal JVM GC, memory, and concurrency arguments tailored for Minecraft
     * on modern Intel hybrid CPUs (P/E-Cores) and integrated GPUs like Intel Iris Xe.
     *
     * Algorithms applied:
     * 1. Concurrency Capping (TDP Protection): Limits ActiveProcessorCount to 8 on high-core CPUs,
     *    preventing CPU threads from starving the shared 28W TDP package and causing Iris Xe GPU throttle.
     *    Strictly version-checked: Only applied if Java supports ActiveProcessorCount (Java 8u191+ / Java 9+).
     * 2. JIT Burst Control: Limits CICompilerCount to 2 and enables TieredCompilation to eliminate
     *    compilation stutter spikes during chunk generation.
     * 3. GC Pause Pacing: Uses balanced G1GC (100ms pause target, ParallelRefProcEnabled) or Generational
     *    ZGC (Java 21+) to prevent memory bus saturation and micro-stutters.
     * 4. Memory Preservation: Disables AlwaysPreTouch and fixed 32M region size, preserving physical
     *    RAM for Iris Xe shared VRAM.
     * 5. DisableExplicitGC: Prevents mods from triggering full stop-the-world System.gc().
     */
    static QStringList getOptimizedJvmArgs(const QStringList& userExtraArgs, uint64_t minMemMiB, uint64_t maxMemMiB, const JavaVersion& javaVersion);
};

} // namespace Performance
