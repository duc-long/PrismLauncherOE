// SPDX-License-Identifier: GPL-3.0-only
#include "JvmOptimizer.h"
#include "MemoryManager.h"
#include <QThread>

namespace Performance {

QStringList JvmOptimizer::getOptimizedJvmArgs(const QStringList& userExtraArgs, uint64_t minMemMiB, uint64_t maxMemMiB, const JavaVersion& javaVersion)
{
    Q_UNUSED(minMemMiB);
    Q_UNUSED(maxMemMiB);

    QStringList args;
    QString extraJoined = userExtraArgs.join(' ');

    // 1. TDP Protection & Concurrency Capping
    // Only cap processor count if:
    // a) Machine uses an integrated GPU sharing the 28W TDP package, AND
    // b) Total logical core count > 8, AND
    // c) Java version supports -XX:ActiveProcessorCount (Java 8u191+ or Java 9+).
    // Older legacy Java 8 (e.g. 1.8.0_51 bundled with vanilla Minecraft) does not recognize this flag and will fail.
    bool supportsActiveProcessorCount = javaVersion.isModular() ||
                                        (javaVersion.major() == 8 && javaVersion.security() >= 191) ||
                                        (javaVersion.major() > 8);

    if (supportsActiveProcessorCount && MemoryManager::isIntegratedGpu() && QThread::idealThreadCount() > 8 && !extraJoined.contains("-XX:ActiveProcessorCount")) {
        args << "-XX:ActiveProcessorCount=8";
    }

    // 2. JIT Compiler Stutter Smoothing
    // Restrict background C1/C2 compilation threads to 2 to eliminate frame drops when chunks load.
    if (!extraJoined.contains("-XX:CICompilerCount")) {
        args << "-XX:CICompilerCount=2";
    }
    if (!extraJoined.contains("-XX:+TieredCompilation") && !extraJoined.contains("-XX:-TieredCompilation")) {
        args << "-XX:+TieredCompilation";
    }

    // 3. Garbage Collection & Memory Bus Bandwidth Preservation
    // Only apply balanced GC flags if the user has not configured custom GC flags
    if (!extraJoined.contains("-XX:+Use") && !extraJoined.contains("-XX:MaxGCPauseMillis")) {
        if (javaVersion.major() >= 21 && extraJoined.contains("ZGC")) {
            // Generational ZGC for Java 21+ with sub-millisecond pauses
            args << "-XX:+UnlockExperimentalVMOptions";
            args << "-XX:+UseZGC";
            args << "-XX:+ZGenerational";
        } else {
            // Balanced G1GC settings tailored for Minecraft client
            args << "-XX:+UnlockExperimentalVMOptions";
            args << "-XX:+UseG1GC";
            args << "-XX:G1NewSizePercent=20";
            args << "-XX:G1ReservePercent=15";
            args << "-XX:SurvivorRatio=32";
            // 100ms pause target prevents G1GC from firing continuous mark cycles that choke the Iris Xe UMA memory bus
            args << "-XX:MaxGCPauseMillis=100";
            // Parallel reference processing cleans WeakReferences in parallel
            args << "-XX:+ParallelRefProcEnabled";
            // Disable string deduplication CPU overhead
            args << "-XX:-UseStringDeduplication";
            // Prevent mods or libraries from calling freeze-inducing System.gc()
            args << "-XX:+DisableExplicitGC";
        }
    }

    // 4. Low-Latency Network & Storage I/O Optimization
    // Direct IPv4 stack bypasses dual-stack DNS lookup delays, reducing multiplayer ping jitter
    if (!extraJoined.contains("java.net.preferIPv4Stack")) {
        args << "-Djava.net.preferIPv4Stack=true";
    }
    // Prevent random 50-250ms freeze spikes from JVM writing hsperfdata to %TEMP%
    if (!extraJoined.contains("-XX:+PerfDisableSharedMem") && !extraJoined.contains("-XX:-PerfDisableSharedMem")) {
        args << "-XX:+PerfDisableSharedMem";
    }
    // Pre-touch all heap pages during game loading to eliminate page-fault micro-stutters during gameplay
    if (MemoryManager::getTotalMemoryMiB() >= 4096 && !extraJoined.contains("-XX:+AlwaysPreTouch") && !extraJoined.contains("-XX:-AlwaysPreTouch")) {
        args << "-XX:+AlwaysPreTouch";
    }
    // Keep thread allocations bound to local memory channels, reducing memory bus contention for Iris Xe VRAM
    if (!extraJoined.contains("-XX:+UseNUMA") && !extraJoined.contains("-XX:-UseNUMA")) {
        args << "-XX:+UseNUMA";
    }

    return args;
}

} // namespace Performance
