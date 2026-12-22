#pragma once

#include "CoreMinimal.h"

namespace Watch { struct Match; }

struct FWatchDawnInfo
{
    bool bAvailable=false;
    bool bBackup=false;
    bool bBlocked=false;
    bool bFinishedMercy=false;
    bool bEpilogue=false;
    int32 WorldDay=0;
    uint32 Seed=0;
    uint32 HomeSeed=0;
    FString Message;
};

// Callers check standalone authority. The file layer additionally isolates
// unattended processes, commandlets and the explicit two-launch study.
struct FWatchDawnFile
{
    static bool Enabled();
    static FWatchDawnInfo Inspect();
    static bool Save(const Watch::Match& Game,FString& Message);
    static bool Load(Watch::Match& Game,FString& Message);

#if WITH_DEV_AUTOMATION_TESTS
    static bool IsProbe();
    static bool CheckIsolatedSlots(FString& Error);
#endif
};
