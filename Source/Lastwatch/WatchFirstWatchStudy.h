#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"
class AWatchController;

// A full first playthrough using the same key and pointer events as a player.
// No write access to simulation, travel coordinates, clocks or progression.
struct FWatchFirstWatchStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStage : uint8
    {
        Title, NewWorld, Film, Road, Locker, Practice, Load, Swap, Return,
        Walk, Interact, Dusk, Fight, Victory, Finish, Arrival
    };
    enum class EStop : uint8
    {
        Pass, Mira, Slate, Grove, Letter, Ask, Radio, Brass, Notes,
        Relic, Well, Gate, Stand, Resupply, Briefing, Wagon, Relay
    };
    struct FLeg
    {
        float X,Y;
        EStop Stop;
        int32 Id;
    };
    void Plan(const AWatchController& Controller,int32 Day);
    EStage Stage=EStage::Title;
    TArray<FLeg> Route;
    TArray<FKey> Held;
    TArray<FString> Captures;
    FString Directory;
    FDateTime Started;
    uint32 Seed=0;
    float Elapsed=0;
    int32 Frames=0,At=0,Night=0,BeforeKills=0;
    bool bDone=false,bEntered=false,bAimed=false,bSpent=false;
    // Opt-in second act. Retain a read-only baseline to compare against
    // the new watch, never a copy that could be used to restore gameplay.
    uint32 OutpostSeed=0;
    int32 Composed=0,HomeKills=0,HomeRank=0,HomePower=0,HomeCharges=0,HomeMarks=0;
    bool bContinue=false,bBell=false,bCombatShot=false;
};
#endif
