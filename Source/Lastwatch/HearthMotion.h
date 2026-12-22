#pragma once

#include "CoreMinimal.h"
#include "SurvivorArt.h"
#include "Valley.h"

// The supports go into the static village. Each moving brush is drawn once
// and posed relative to the village origin. All travel uses the match clock.
namespace Watch::HearthMotion
{
inline constexpr int Count = 12;

namespace Laundry
{
using namespace SurvivorArt::Salvage;

// From the front corner timbers of shacks 5 and 3 to a pair of short
// clothes props. Both lines stay behind the yard fence and clear the lamps.
inline FVector cord(int Row, float U)
{
    const FVector Eave = Row ? FVector(14.36,-13.89,2.56) : FVector(5.37,14.38,2.54);
    const FVector Prop = Row ? FVector(17.66,-12.37,2.43) : FVector(8.26,12.27,2.47);
    return Eave + (Prop-Eave)*U - FVector(0,0,.66*U*(1-U));
}

inline float peg(int Slot)
{
    return Slot == 0 ? .07f : Slot == 1 ? .382f : .755f;
}

// Offset a travelling gust by position, so the kitchen smoke lifts first
// and a moment later the same gust reaches the washing across the road.
inline float gust(float Time, const FVector& At)
{
    const float T = Time - float(.047*At.X + .126*At.Y);
    return .54f + .25f*FMath::Sin(1.45f*T) + .14f*FMath::Sin(2.04f*T+.8f)
           + .07f*FMath::Sin(4.57f*T);
}

inline void cloth(Brush& B, int Row, int Slot)
{
    // The top hem is the local X pivot. Folds and repairs are visible on
    // both faces, with a split, trailing pair of ties closest to the eave.
    if (Slot == 0)
    {
        const unsigned Tie = Row ? Ochre : 0xb23b2e;
        B.box(0,0,-.016f,.119f,.078f,.085f,Tie);
        B.box(-.038f,0,-.265f,.079f,.024f,.491f,Tie,0,-6);
        B.box(-.06f,.019f,-.623f,.077f,.022f,.244f,Tie,0,3,-9);
        B.box(.066f,.027f,-.311f,.065f,.023f,.56f,Rust,0,9,-5);
        B.box(-.063f,.032f,-.706f,.08f,.027f,.035f,Canvas,0,3,-9);
        return;
    }
    const unsigned Dye = Row ? Petrol : Rust;
    if (Slot == 1)
    {
        B.box(0,0,-.334f,.51f,.037f,.673f,Dye);
        B.box(0,0,-.032f,.209f,.044f,.071f,Beam);
        B.box(-.009f,0,-.336f,.027f,.054f,.644f,Canvas);
        B.box(.131f,0,-.226f,.129f,.051f,.144f,Row ? Olive : Ochre,0,-4);
        for (float S : {-1.f,1.f})
        {
            B.box(.322f*S,0,-.159f,.204f,.034f,.287f,Dye,0,-27*S);
            B.box(.376f*S,0,-.267f,.209f,.04f,.043f,Canvas,0,-27*S);
            B.box(.207f*S,0,-.439f,.034f,.049f,.463f,Dye,0,3*S);
        }
        return;
    }
    const float Drop = Row ? .548f : .763f;
    for (int I=0; I<4; ++I)
        B.box((I-1.5f)*.162f,.013f*(I%2),-.5f*Drop,.166f,.034f,
              Drop+.018f*(I%3),I==1 ? Sap : Canvas);
    B.box(0,.007f,.026f-Drop,.653f,.055f,.048f,Dye);
    B.box(0,.007f,.092f-Drop,.653f,.055f,.019f,Dye);
    B.box(-.206f,.006f,-.186f,.154f,.056f,.132f,Olive,0,-8);
}

inline FTransform hanging(int Index,float Time)
{
    const int Row=Index/3, Slot=Index%3;
    const float U=peg(Slot);
    const FVector Pin=cord(Row,U);
    FRotator Tilt=(cord(Row,U+.01f)-cord(Row,U-.01f)).Rotation();
    const float Wind=gust(Time,Pin);
    const float Phase=Time*.93f-Index*.61f;
    // Positive roll moves a hanging hem toward local -Y. Both cords run
    // east, so a negative roll carries all the hems downwind toward +Y.
    Tilt.Roll=-(Slot==0 ? 7.f+33.f*Wind : 3.f+19.f*Wind)
              + (Slot==0 ? 7.f : 2.8f)*FMath::Sin(5.1f*Phase+.6f*Wind);
    return FTransform(Tilt,Pin*100.);
}

inline FTransform drift(const FVector& Start, float Time, int Index, bool Spark)
{
    const bool High=Index==6 || Index==7;
    const float Seed=float(Index-6);
    const float Life=FMath::Frac(Time*(High ? .348f : Spark ? .86f+.047f*Seed : .81f)
                                 +.453f*Seed);
    // Taper at both ends of each flight so the reset stays invisible.
    const float Bloom=FMath::Max(.006f,FMath::Sin(UE_PI*Life));
    const float Wind=gust(Time,Start);
    const float Travel=(High ? 1.55f : .342f)*Life*Life*(.53f+Wind);
    const float Curl=FMath::Sin(7.f*Life+4.7f*Seed);
    const float Height=(High ? 2.11f : Spark ? .85f-.047f*Seed : .48f)*Life;
    const FVector At=Start+FVector(.38f*Travel+Curl*Bloom*(High?.128f:.042f),Travel,Height);
    const float Width=Bloom*(High ? 1.1f : Spark ? 1.f : .43f);
    const FRotator Turn(-9.f*Curl,0,12.f+(Spark?34.f:27.f)*Life*Wind);
    return FTransform(Turn,At*100.,FVector(Width,Width,Width));
}
} // namespace Laundry

inline void supports(Brush& B)
{
    using namespace SurvivorArt::Salvage;
    for (int Row=0; Row<2; ++Row)
    {
        const FVector A=Laundry::cord(Row,0), P=Laundry::cord(Row,1);
        B.ball(float(A.X),float(A.Y),float(A.Z),.115f,.132f,.119f,Beam);
        const float X=float(P.X), Y=float(P.Y), Z=float(P.Z);
        B.box(X,Y,.5f*Z+.066f,.103f,.103f,Z+.132f,Fir);
        B.tube(X,Y,Z,.149f,.149f,.069f,Beam);
        B.tube(X,Y,.21f,.153f,.153f,.42f,Iron);
        for (int I=0; I<10; ++I)
        {
            const FVector L=Laundry::cord(Row,.1f*I), R=Laundry::cord(Row,.1f*(I+1));
            strut(B,float(L.X),float(L.Y),float(L.Z),float(R.X),float(R.Y),float(R.Z),.021f,Beam);
        }
        for (int Slot=1; Slot<=2; ++Slot)
        {
            for (float S : {-1.f,1.f})
            {
                const FVector Peg=Laundry::cord(Row,Laundry::peg(Slot)+S*.058f);
                B.box(float(Peg.X),float(Peg.Y),float(Peg.Z),.039f,.055f,.119f,Sap,0,7*S);
            }
        }
    }
}

inline void art(Brush& B,int Index)
{
    if (Index<6) Laundry::cloth(B,Index/3,Index%3);
    else if (Index<9)
    {
        // Short, broken curls of steam rather than solid plumes.
        const unsigned Tint=Index==8 ? 0xcdc4ad : 0x89969c;
        B.cone(-.009f,-.012f,-.086f,.033f,.036f,.206f,Tint,0,1,-9);
        B.cone(.006f,.014f,.055f,.041f,.038f,.174f,Tint,0,-8,19);
        B.cone(.023f,.031f,.167f,.023f,.024f,.113f,Tint,0,-4,-8);
    }
    else
    {
        B.box(0,0,0,.014f,.014f,.033f,Index==10 ? 0xff751a : 0xffbd54,0,0,0,true);
    }
}

inline FTransform pose(int Index,float Time,Wild::Point Camp,float CampYaw)
{
    if (Index<6) return Laundry::hanging(Index,Time);
    if (Index<8)
        return Laundry::drift(FVector(4.474,-16.218,4.45),Time,Index,false);
    // Same local fire centre as SurvivorArt::camp. The cooking pot vents
    // from the top, while sparks slip around the sides of the iron bowl.
    const float Angle=CampYaw*SurvivorArt::Salvage::Radians;
    const float C=FMath::Cos(Angle), S=FMath::Sin(Angle);
    FVector Fire(Camp.x+.694f*C+.271f*S,Camp.y+.694f*S-.271f*C,.54);
    if (Index==8) return Laundry::drift(Fire,Time,Index,false);
    const float Arc=2.0943951f*(Index-9)+.27f;
    Fire+=FVector(.222*FMath::Cos(Arc),.222*FMath::Sin(Arc),-.411);
    return Laundry::drift(Fire,Time,Index,true);
}

inline FTransform pose(int Index,float Time,Wild::Point Camp)
{
    return pose(Index,Time,Camp,Camp.y>0 ? -90.f : 90.f);
}
}
