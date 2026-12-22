#pragma once

#include "CoreMinimal.h"
#include "WatchScore.h"

class AActor;
class UAudioComponent;
struct FWatchScoreStream;
namespace Watch { struct Match; }

// One instance on the local controller. Destroying the controller stops its
// component. The audio callback has its own lifetime and never reads the game.
struct FWatchMusic
{
    void Update(AActor* Owner, const Watch::Match* MatchPtr, int32 Slot, float DeltaSeconds,
                bool bTitleMenu, float MusicVolume01, bool bOnRoad = false, float PrologueSeconds = -1.f);

    using Cue = Watch::Score::Cue;
    Cue Current() const { return Director.current(); }
    const TCHAR* Label() const { return Label(Current()); }
    const TCHAR* Source() const;
    FString SourceFile() const;
    static const TCHAR* Label(Cue Scene);
    static const TCHAR* Filename(Cue Scene);

    // Synchronous, device-free test only. Resolves user files and staged
    // content in exactly the same order as the async runtime loader.
    static bool Probe(Cue Scene, FString& Report);

private:
    Watch::Score::Director Director;
    TWeakObjectPtr<UAudioComponent> Voice;
    TSharedPtr<FWatchScoreStream, ESPMode::ThreadSafe> Stream;
    int32 LastLog = -1;
    float Retry = 0;
};
