#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"
#include "Resonance.h"

namespace Watch::SpellPractice { struct Record; }

namespace Watch::MagicArt
{
// Forearm and hand brushes are local to their joints. Poses are relative
// to the active camera. All spell functions take world points in cm.
enum Joint
{
    Forearm, Palm, Thumb, ThumbTip, Pointer, Middle, Ring, Little,
    PointerTip, MiddleTip, RingTip, LittleTip, JointCount
};
inline constexpr float HandTime=.63f, SpellTime=.94f, HitTime=.39f, ChainTime=.41f;

void hand(Brush (&Parts)[JointCount]);
FVector pose(FTransform (&Bones)[JointCount],int Id,float Age);

struct FSwatch { int kind; unsigned rgb; bool glow; };
inline constexpr FSwatch Swatches[]={
    {0,0xffcd72,true}, {0,0xff7526,true}, {0,0x6ce4fe,true}, {0,0xc69afa,true},
    {0,0xe32243,true}, {0,0xfff0c3,true}, {0,0x6ee6cf,true}, {1,0x93e8ff,true},
    {1,0xff923e,true}, {2,0xffbd54,true}, {2,0xe3faff,true}, {2,0xff5262,true}
};
inline constexpr int SwatchCount=int(sizeof(Swatches)/sizeof(Swatches[0]));

// Submit into the same centred unit-mesh batches as the combat particles.
// Emit's first argument indexes Swatches. Timings start at the cast or hit.
using FEmit=TFunctionRef<void(int32,const FTransform&)>;
void insignia(FEmit Emit,int Id,float Age,const FTransform& Hand,const SpellPractice::Record& Practice);
// A reaction belongs only to that hit. Reject stale or mismatched codes
// before choosing geometry, light or the reach of a secondary arc.
constexpr int reaction(int Element,int Combo)
{
    if(Element==1 && Combo==Resonance::Steam) return Combo;
    if(Element==2 && Combo==Resonance::Fracture) return Combo;
    if(Element==3 && (Combo==Resonance::Flashover || Combo==Resonance::Conduction)) return Combo;
    return Resonance::None;
}
constexpr float contactDelay(int Element)
{
    return Element==4 ? .105f : Element==3 ? .126f : .194f;
}
void spell(FEmit Emit,int Id,float Age,FVector Origin,FVector Impact,bool bHit=true,
           int Combo=Resonance::None,int Seed=0);
void ward(FEmit Emit,int Id,float Remaining,float RadiusM,FVector Feet);
void roundHit(FEmit Emit,int Element,float Age,FVector Hit,FVector Source=FVector::ZeroVector,
              int Combo=Resonance::None,int Seed=0);
void gift(FEmit Emit,int School,float Age,FVector Weapon,FVector Contact);
void affliction(FEmit Emit,int Kind,int Seed,float Clock,float Heat,float Frost,
                const FTransform& Chest,const FTransform& Left,const FTransform& Right,
                FVector Eye=FVector::ZeroVector);
void chain(FEmit Emit,int Id,float Age,FVector From,FVector To);
void mend(FEmit Emit,float Age,FVector From,FVector To);
}
