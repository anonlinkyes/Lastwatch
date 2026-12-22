#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"

// Pure presentation of server gate HP. No collision or physics actors.
// All transforms below include the lane anchor, in Unreal centimetres.
namespace Watch::GateMotion
{
    enum Joint
    {
        FootL, FootR, MiddleL, MiddleR, CopingL, CopingR,
        OuterL, InnerL, InnerR, OuterR, BraceL, BraceR, CrownL, CrownR, Count
    };

    inline constexpr float Duration=2.04f;
    inline constexpr float RecoilTime=.44f;

    struct State
    {
        float age=Duration;
        void advance(int Hp,float Dt,bool InBattle);
        bool recoil() const { return previous>0 && age<RecoilTime; }
        bool debris() const { return wood<Duration || iron<Duration; }
        bool visible(int Index) const;
        FTransform standing(int Lane) const;

    private:
        int previous=-1;
        bool watching=false;
        float wood=Duration,iron=Duration;
        double deflection=0.,velocity=0.;
        friend bool pose(FTransform (&Bones)[Count],int Lane,const State& S);
    };

    // Prepare once per lane. Submit only visible joints as Rest * Bones[I].
    void make(Brush (&Parts)[Count],int Lane);
    bool pose(FTransform (&Bones)[Count],int Lane,const State& S);
}
