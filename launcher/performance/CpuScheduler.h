// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QString>
#include <QtGlobal>

namespace Performance {

struct CpuTopology {
    int pCoreCount = 0;
    int eCoreCount = 0;
    bool isHybrid = false;
};

class CpuScheduler {
public:
    /**
     * @brief Detects system CPU topology (P-Cores vs E-Cores).
     */
    static CpuTopology detectCpuTopology();

    /**
     * @brief Called when Minecraft starts.
     * - Discovers P-Cores vs E-Cores via GetSystemCpuSetInformation on Windows.
     * - Pins Launcher to E-Cores via SetProcessDefaultCpuSets, freeing P-Cores for Minecraft.
     * - Elevates Minecraft priority to ABOVE_NORMAL_PRIORITY_CLASS.
     * - Disables Windows EcoQoS on Minecraft so it runs at full speed on P-cores.
     * - Enables Windows EcoQoS on Launcher and lowers its priority to BELOW_NORMAL.
     * - Trims Launcher memory working set to release physical RAM for GPU shared memory.
     * @return Summary string of applied actions for launcher logging.
     */
    static QString onGameStarting(qint64 gamePid);

    /**
     * @brief Called when Minecraft exits.
     * - Restores Launcher priority to NORMAL_PRIORITY_CLASS.
     * - Disables EcoQoS on Launcher.
     * - Clears default CPU Sets for Launcher so it can use all cores again.
     */
    static void onGameExited();
};

} // namespace Performance
