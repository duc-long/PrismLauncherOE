// SPDX-License-Identifier: GPL-3.0-only
#include "CpuScheduler.h"

#if defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifndef PROCESS_POWER_THROTTLING_CURRENT_VERSION
typedef struct _PROCESS_POWER_THROTTLING_STATE {
    ULONG Version;
    ULONG ControlMask;
    ULONG StateMask;
} PROCESS_POWER_THROTTLING_STATE, *PPROCESS_POWER_THROTTLING_STATE;
#define PROCESS_POWER_THROTTLING_CURRENT_VERSION 1
#define PROCESS_POWER_THROTTLING_EXECUTION_SPEED 0x1
#endif

#ifndef ProcessPowerThrottling
#define ProcessPowerThrottling ((PROCESS_INFORMATION_CLASS)4)
#endif

namespace {

void setEcoQoS(HANDLE hProcess, bool enable)
{
    PROCESS_POWER_THROTTLING_STATE powerThrottling;
    RtlZeroMemory(&powerThrottling, sizeof(powerThrottling));
    powerThrottling.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    powerThrottling.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    powerThrottling.StateMask = enable ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;
    SetProcessInformation(hProcess, ProcessPowerThrottling, &powerThrottling, sizeof(powerThrottling));
}

} // namespace
#endif

namespace Performance {

void CpuScheduler::onGameStarting(qint64 gamePid)
{
#if defined(Q_OS_WIN)
    // 1. Boost Minecraft process
    if (gamePid > 0) {
        HANDLE hGame = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(gamePid));
        if (hGame) {
            // Above normal priority prevents background micro-stutters
            SetPriorityClass(hGame, ABOVE_NORMAL_PRIORITY_CLASS);
            // Disable EcoQoS for Minecraft (keep on P-Cores with full speed)
            setEcoQoS(hGame, false);
            CloseHandle(hGame);
        }
    }

    // 2. Demote Launcher process while game runs (yields CPU & power budget to Minecraft & Iris Xe)
    HANDLE hLauncher = GetCurrentProcess();
    SetPriorityClass(hLauncher, BELOW_NORMAL_PRIORITY_CLASS);
    // Enable EcoQoS on Launcher so Windows schedules it onto E-cores
    setEcoQoS(hLauncher, true);
    // Trim working set once to free RAM for shared VRAM
    SetProcessWorkingSetSize(hLauncher, static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
#else
    Q_UNUSED(gamePid);
#endif
}

void CpuScheduler::onGameExited()
{
#if defined(Q_OS_WIN)
    // Restore Launcher process priority and normal QoS
    HANDLE hLauncher = GetCurrentProcess();
    SetPriorityClass(hLauncher, NORMAL_PRIORITY_CLASS);
    setEcoQoS(hLauncher, false);
#endif
}

} // namespace Performance
