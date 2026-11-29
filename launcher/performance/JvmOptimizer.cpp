// SPDX-License-Identifier: GPL-3.0-only
#include "JvmOptimizer.h"

namespace Performance {

QStringList JvmOptimizer::getOptimizedJvmArgs(const QStringList& userExtraArgs, uint64_t minMemMiB, uint64_t maxMemMiB)
{
    Q_UNUSED(minMemMiB);
    Q_UNUSED(maxMemMiB);

    QStringList args;
    QString extraJoined = userExtraArgs.join(' ');

    // Only apply balanced GC flags if the user has not explicitly configured custom GC flags
    if (!extraJoined.contains("-XX:+Use") && !extraJoined.contains("-XX:MaxGCPauseMillis")) {
        // Balanced G1GC settings for smooth frame times without CPU overload
        args << "-XX:+UnlockExperimentalVMOptions";
        args << "-XX:+UseG1GC";
        args << "-XX:MaxGCPauseMillis=100";
        args << "-XX:+ParallelRefProcEnabled";
    }

    return args;
}

} // namespace Performance
