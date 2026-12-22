#pragma once

#include "CoreMinimal.h"

class APlayerController;
struct FWatchBenchRun;

// One object on the local controller. The benchmark driver stages Phase(),
// then signals bReady while the scene is available. No actor spawning here.
struct FWatchPerformance
{
    bool Active() const;
    int32 Phase() const { return Current; }
    bool Update(APlayerController* PC, float DeltaSeconds, const TCHAR* Scenario, bool bReady = true);

private:
    TSharedPtr<FWatchBenchRun> Run;
    int32 Current = 0;
    bool bFinished = false;
};
