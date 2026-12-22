#pragma once

#include "CoreMinimal.h"

// Shared by the editor importer and runtime sampling. The source takes can
// have different frame counts. Gameplay consumes normalized phase.
namespace Watch::Cast
{
    inline constexpr const TCHAR* Names[]={
        TEXT("Mira"),TEXT("Cooper"),TEXT("Linesman"),TEXT("Fisher"),TEXT("Ranger"),
        TEXT("Ada"),TEXT("Jo"),TEXT("Bram"),TEXT("Runner"),TEXT("Drowned"),TEXT("Warden"),TEXT("Pip")};
    inline constexpr const TCHAR* HumanClips[]={
        TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Work"),TEXT("Talk"),TEXT("Greet"),
        TEXT("Rifle"),TEXT("Aim"),TEXT("Fire"),TEXT("Reload"),TEXT("Jump"),TEXT("Crouch"),
        TEXT("CrouchWalk")};
    inline constexpr const TCHAR* FoeClips[]={
        TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Swing"),TEXT("SwingR"),TEXT("Stagger"),
        TEXT("Limp"),TEXT("Rise"),TEXT("Fall")};
    inline constexpr const TCHAR* CompanionClips[]={
        TEXT("Idle"),TEXT("Walk"),TEXT("Trot"),TEXT("Run"),TEXT("Guard"),TEXT("Sniff"),
        TEXT("Sit"),TEXT("Lie"),TEXT("Attend"),TEXT("Bond"),TEXT("Pant"),TEXT("TurnLeft"),
        TEXT("TurnRight"),TEXT("LookLeft"),TEXT("LookRight")};
    inline constexpr const TCHAR* Hands[]={
        TEXT("Rest"),TEXT("Reload"),TEXT("Fire"),TEXT("Sprint"),TEXT("Aim"),TEXT("Inspect"),TEXT("Cast"),TEXT("Draw")};
    inline constexpr int32 Humans=8,Actors=UE_ARRAY_COUNT(Names),HandCount=UE_ARRAY_COUNT(Hands);
    inline constexpr int32 Pip=Actors-1,Stride=UE_ARRAY_COUNT(CompanionClips);
    static_assert(Stride>=UE_ARRAY_COUNT(HumanClips) && Stride>=UE_ARRAY_COUNT(FoeClips));
    inline int32 clips(int32 Actor)
    {
        return Actor<Humans ? UE_ARRAY_COUNT(HumanClips) : Actor==Pip ? Stride : UE_ARRAY_COUNT(FoeClips);
    }
    inline const TCHAR* clip(int32 Actor,int32 Clip)
    {
        return Actor<Humans ? HumanClips[Clip] : Actor==Pip ? CompanionClips[Clip]:FoeClips[Clip];
    }
}
