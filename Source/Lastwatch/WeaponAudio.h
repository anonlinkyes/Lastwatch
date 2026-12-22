#pragma once

#include "CoreMinimal.h"

namespace WatchWeaponAudio
{
    constexpr float CastLevel = .59f;

    // Stereo 48 kHz. Dry attacks and spells are cached, charged attacks mix
    // their actual spent element into caller-owned memory for this trigger.
    const TArray<int16>& Take(int32 Id, int32 Caliber, int32 Barrel, int32 Element, int32 Variation,
                              TArray<int16>& Scratch);
    const TArray<int16>& Spell(int32 Id, int32 Variation);
    // Remote hand and confirmed impact use different propagation paths.
    // All positions are world centimetres. CastAge is the visual age in seconds.
    void SpatialCast(int32 Id,int32 Variation,const FVector& Origin,const FVector& Target,bool bHit,
                     const FVector& Listener,float ViewYaw,float CastAge,TArray<int16>& Output);
    // Per-rig release, insertion, and lock. Melee tools have no mechanism.
    const TArray<int16>& Reload(int32 Id,int32 Caliber,int32 Barrel,int32 Stage);
    // Synthesize one gesture in real seconds. Current is the normalized
    // progress at the receiving frame, so a late packet can enter mid-gesture.
    void Motion(int32 Id,int32 Caliber,int32 Barrel,int32 Stage,float Duration,
                bool bEmpty,uint32 Variation,float Current,TArray<int16>& Output);
    void Remote(const TArray<int16>& Input,int32 Id,int32 Caliber,int32 Barrel,
                float DistanceMeters,float Pan,TArray<int16>& Output);
}
