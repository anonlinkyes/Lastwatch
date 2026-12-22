#pragma once

#include "CoreMinimal.h"

namespace Watch::Weather
{
// One deterministic sample drives particles, lighting and audio. Time is
// match time in seconds. Night may be blended to follow the sky at dusk.
struct FState
{
    unsigned Seed=0;
    int Biome=0;
    float Time=0, Night=0;
    float Rain=0, Snow=0, Dust=0, Wind=0, Storm=0, Clear=1;
    float Leaves=0, Fireflies=0, Spray=0;
    double WindSeconds=0.; // integrated wind for continuous downwind motion
    float Thunder=0, Flash=0;
    float FogScale=1, SunScale=1, SkyScale=1;
    FLinearColor Tint=FLinearColor::White;
    const TCHAR* Name=TEXT("Clear");
};

FState sample(unsigned Seed,float Time,int Biome,float Night=0.f);

// Shared one-metre, centred unit meshes; locations in world centimetres.
struct FSwatch { int kind; unsigned rgb; bool glow; };
inline constexpr FSwatch Swatches[]={
    {0,0x7798ae,true}, {0,0xb7d3d9,true}, {0,0xe6f7ff,true},
    {0,0xb58958,true}, {0,0xe0b776,true},
    {0,0xca652a,false}, {0,0xeeb545,false}, {0,0x975334,false},
    {2,0xffdc73,true}, {0,0xc1eeea,true}
};
inline constexpr int SwatchCount=int(sizeof(Swatches)/sizeof(Swatches[0]));
using FEmit=TFunctionRef<void(int32,const FTransform&)>;
void weather(FEmit Emit,const FState& W,FVector Eye,FRotator Look);
}
