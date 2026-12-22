#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"

// Bracken Ferry. Build one set of instanced meshes under a translated scene
// root. Eye, Pose and light locations are centimetres relative to that root.
// Sample is independent of frame rate and can seek directly to any instant.
namespace FallOfHome
{
    inline constexpr float Duration = 28.f;
    inline constexpr int32 LightCount = 6;

    enum EPart : int32
    {
        Yard, Boat, Lamp, Bell, GateL, GateR, Lintel, RoofL, RoofR, RaftersL, RaftersR, Chimney,
        Shard0, Shard1, Shard2, Shard3, Shard4, Shard5,
        Flame0, Flame1, Flame2, Flame3, Flame4, Flame5, Flame6, Flame7,
        Smoke0, Smoke1, Cinders0, Cinders1, Cinders2,
        TearL, TearR, DriftL, DriftR, ScoutA, ScoutB,
        Keeper, CoatL, CoatR, BootL, BootR, SleeveL, SleeveR,
        KitFace, KitEyes, KitTail, ElbowL, ElbowR, Stop, Grip,
        Chain0, Chain1, Chain2, Chain3, Chain4, Chain5, Chain6,
        Body, Mask, Jaw, Iris, Blades, LidTop, LidBottom, FrillL, FrillR,
        ThighL, ThighR, ShinL, ShinR, FootL, FootR,
        ShoulderL, ShoulderR, ArmL, ArmR, WristL, WristR, ClawL, ClawR, TalonL, TalonR,
        Palm, Fingers, Brace, Splinters, Count
    };

    struct FLight
    {
        FVector Position = FVector::ZeroVector;
        uint32 Rgb = 0;
        float Radius = 0, Intensity = 0;
    };

    struct FFrame
    {
        FTransform Pose[Count];
        FLight Lights[LightCount];
        FVector Eye = FVector::ZeroVector;
        FRotator View = FRotator::ZeroRotator;
        float Fov = 75, Night = 1;
        uint32 FogRgb = 0;
        float FogDensity = 0, Flash = 0, Black = 0;
        const TCHAR* Subtitle = TEXT("");
    };

    void Build(Watch::Brush* Art);
    void Sample(float Seconds, FFrame& Frame);
}
