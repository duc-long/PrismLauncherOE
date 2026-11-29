// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QtGlobal>

namespace Performance {

class CpuScheduler {
public:
    /**
     * @brief Called when Minecraft starts.
     * - Elevates Minecraft priority to ABOVE_NORMAL_PRIORITY_CLASS to prevent background micro-stutters.
     * - Disables Windows EcoQoS (Power Throttling) on Minecraft so it runs at full speed on P-cores.
     * - Enables Windows EcoQoS on the Launcher and lowers its priority to BELOW_NORMAL to yield CPU/power to the game.
     * - Trims Launcher memory working set once to release RAM for GPU shared memory.
     */
    static void onGameStarting(qint64 gamePid);

    /**
     * @brief Called when Minecraft exits.
     * - Restores Launcher priority to NORMAL_PRIORITY_CLASS.
     * - Disables EcoQoS on the Launcher.
     */
    static void onGameExited();
};

} // namespace Performance
