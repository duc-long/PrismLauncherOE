// SPDX-License-Identifier: GPL-3.0-only
#include "CpuScheduler.h"

#if defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <vector>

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

#ifndef CPU_SET_INFORMATION_TYPE
typedef enum _CPU_SET_INFORMATION_TYPE {
    CpuSetInformation
} CPU_SET_INFORMATION_TYPE;
#endif

#pragma pack(push, 8)
typedef struct _SYSTEM_CPU_SET_INFORMATION {
    DWORD Size;
    CPU_SET_INFORMATION_TYPE Type;
    union {
        struct {
            DWORD Id;
            WORD Group;
            BYTE LogicalProcessorIndex;
            BYTE CoreIndex;
            BYTE LastLevelCacheIndex;
            BYTE NumaNodeIndex;
            BYTE EfficiencyClass;
            BYTE AllFlags;
            DWORD Reserved;
            DWORD64 AllocationTag;
        } CpuSet;
    };
} SYSTEM_CPU_SET_INFORMATION, *PSYSTEM_CPU_SET_INFORMATION;
#pragma pack(pop)

typedef BOOL (WINAPI *pfnGetSystemCpuSetInformation)(
    PSYSTEM_CPU_SET_INFORMATION Information,
    ULONG BufferLength,
    PULONG ReturnedLength,
    HANDLE Process,
    ULONG Flags
);

typedef BOOL (WINAPI *pfnSetProcessDefaultCpuSets)(
    HANDLE Process,
    const ULONG *CpuSetIds,
    ULONG CpuSetIdCount
);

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

CpuTopology CpuScheduler::detectCpuTopology()
{
    CpuTopology topology;
#if defined(Q_OS_WIN)
    HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
    auto pfnGetCpuSets = hKernel ? reinterpret_cast<pfnGetSystemCpuSetInformation>(GetProcAddress(hKernel, "GetSystemCpuSetInformation")) : nullptr;

    if (pfnGetCpuSets) {
        ULONG returnedLen = 0;
        pfnGetCpuSets(nullptr, 0, &returnedLen, GetCurrentProcess(), 0);
        if (returnedLen > 0) {
            std::vector<BYTE> buffer(returnedLen);
            if (pfnGetCpuSets(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), returnedLen, &returnedLen, GetCurrentProcess(), 0)) {
                ULONG offset = 0;
                while (offset < returnedLen) {
                    auto* info = reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data() + offset);
                    if (info->Type == CpuSetInformation) {
                        if (info->CpuSet.EfficiencyClass > 0) {
                            topology.pCoreCount++;
                        } else {
                            topology.eCoreCount++;
                        }
                    }
                    offset += info->Size;
                }
                topology.isHybrid = (topology.pCoreCount > 0 && topology.eCoreCount > 0);
            }
        }
    }
#endif
    return topology;
}

QString CpuScheduler::onGameStarting(qint64 gamePid)
{
    QString result = "Applied CPU Scheduling: Minecraft priority set to Above Normal.";
#if defined(Q_OS_WIN)
    HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
    auto pfnGetCpuSets = hKernel ? reinterpret_cast<pfnGetSystemCpuSetInformation>(GetProcAddress(hKernel, "GetSystemCpuSetInformation")) : nullptr;
    auto pfnSetDefaultCpuSets = hKernel ? reinterpret_cast<pfnSetProcessDefaultCpuSets>(GetProcAddress(hKernel, "SetProcessDefaultCpuSets")) : nullptr;

    std::vector<ULONG> pCoreSetIds;
    std::vector<ULONG> eCoreSetIds;

    if (pfnGetCpuSets) {
        ULONG returnedLen = 0;
        pfnGetCpuSets(nullptr, 0, &returnedLen, GetCurrentProcess(), 0);
        if (returnedLen > 0) {
            std::vector<BYTE> buffer(returnedLen);
            if (pfnGetCpuSets(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), returnedLen, &returnedLen, GetCurrentProcess(), 0)) {
                ULONG offset = 0;
                while (offset < returnedLen) {
                    auto* info = reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data() + offset);
                    if (info->Type == CpuSetInformation) {
                        if (info->CpuSet.EfficiencyClass > 0) {
                            pCoreSetIds.push_back(info->CpuSet.Id);
                        } else {
                            eCoreSetIds.push_back(info->CpuSet.Id);
                        }
                    }
                    offset += info->Size;
                }
            }
        }
    }

    // 1. Boost Minecraft process
    if (gamePid > 0) {
        HANDLE hGame = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(gamePid));
        if (hGame) {
            // Above normal priority prevents background micro-stutters
            SetPriorityClass(hGame, ABOVE_NORMAL_PRIORITY_CLASS);
            // Disable EcoQoS for Minecraft (keep on P-Cores with full speed)
            setEcoQoS(hGame, false);
            // Clear any CPU set restrictions on the game process so Windows Thread Director can utilize P-cores freely
            if (pfnSetDefaultCpuSets) {
                pfnSetDefaultCpuSets(hGame, nullptr, 0);
            }
            CloseHandle(hGame);
        }
    }

    // 2. Demote Launcher process while game runs (yields CPU & power budget to Minecraft & Iris Xe)
    HANDLE hLauncher = GetCurrentProcess();
    SetPriorityClass(hLauncher, BELOW_NORMAL_PRIORITY_CLASS);
    // Enable EcoQoS on Launcher so Windows schedules it onto E-cores
    setEcoQoS(hLauncher, true);

    // If hybrid architecture (Alder Lake / Raptor Lake) detected, pin Launcher strictly to E-Cores!
    if (pfnSetDefaultCpuSets && !pCoreSetIds.empty() && !eCoreSetIds.empty()) {
        pfnSetDefaultCpuSets(hLauncher, eCoreSetIds.data(), static_cast<ULONG>(eCoreSetIds.size()));
        result = QString("Applied Hybrid CPU Scheduling: %1 P-Cores, %2 E-Cores detected. "
                         "Minecraft boosted (Above Normal & EcoQoS off); Launcher restricted to E-Cores (EcoQoS on).")
                     .arg(pCoreSetIds.size())
                     .arg(eCoreSetIds.size());
    } else {
        result = "Applied Process Priority: Minecraft boosted (Above Normal), Launcher demoted to Below Normal.";
    }

    // Trim working set once to free RAM for shared VRAM
    SetProcessWorkingSetSize(hLauncher, static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
#else
    Q_UNUSED(gamePid);
#endif
    return result;
}

void CpuScheduler::onGameExited()
{
#if defined(Q_OS_WIN)
    HANDLE hLauncher = GetCurrentProcess();
    SetPriorityClass(hLauncher, NORMAL_PRIORITY_CLASS);
    setEcoQoS(hLauncher, false);

    HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
    auto pfnSetDefaultCpuSets = hKernel ? reinterpret_cast<pfnSetProcessDefaultCpuSets>(GetProcAddress(hKernel, "SetProcessDefaultCpuSets")) : nullptr;
    if (pfnSetDefaultCpuSets) {
        pfnSetDefaultCpuSets(hLauncher, nullptr, 0);
    }
#endif
}

} // namespace Performance
