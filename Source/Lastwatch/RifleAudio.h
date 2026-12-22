#pragma once

#include "CoreMinimal.h"

// Interleaved signed 16-bit stereo. Both the in-game mixer and the unattended
// waveform checks use these same recordings, without touching an audio device.
namespace WatchRifleAudio
{
    constexpr int32 Rate = 48000;
    constexpr int32 Channels = 2;
    constexpr int32 Variations = 3;
    constexpr float ReloadTimes[] = {.10f, .54f, .75f};
    constexpr float ShotLevel = .68f;
    constexpr float ReloadLevel = .49f;

    // The three gestures can overlap. Stop queued contacts with a short
    // ramp so interrupting a loud latch doesn't introduce a click.
    template<class WeakVoice>
    inline void FadeReload(WeakVoice* Stages)
    {
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(ReloadTimes)); ++I)
            if (auto* Voice=Stages[I].Get(); Voice && Voice->IsPlaying())
                Voice->FadeOut(.008f,0.f);
    }

    // Unequal runs prevent a repeating triplet from emerging during a
    // sustained burst. Consecutive shots never use the same pressure trace.
    constexpr int32 TakeIndex(uint32 Event)
    {
        constexpr uint8 Order[]={0,1,2,1,0,2,0,2,1,0,1,2,0,2,1,2,0,1};
        return int32(Order[Event%UE_ARRAY_COUNT(Order)]);
    }

    const TArray<int16>& Report(int32 Caliber, int32 Barrel, int32 Variation);
    const TArray<int16>& Mechanism(int32 Caliber, int32 Stage);
    int32 Crossings(float Previous, float Current);
    void Distant(const TArray<int16>& Input, float DistanceMeters, float Pan, TArray<int16>& Output);
    void FullReload(int32 Caliber, float Duration, TArray<int16>& Output);
}
