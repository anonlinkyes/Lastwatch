#pragma once

#include "FoeMotion.h"

// The cast samples a blend of Blender's Walk, Run and Limp at one cycle.
// That cycle differs from the fallback rig's distance clock. Use the
// final blended feet for both the visible support and the positional cue.
namespace Watch::HunterFeet
{
    struct FTrack
    {
        FoeMotion::FFootContact Boots[2];
        float LimpAtPlant[2]={};
        bool bTracking=false, bAtRest=true;
    };

    inline constexpr float RestEffort=.05f;

    // On the first frame out of idle the supporting foot is below the hip.
    // Align that foot to mid-stance before counting the distance travelled.
    // Starting at an arbitrary phase would force a catch step just as the
    // opposite foot lifts. Keep the actor's original lead side.
    inline float start(const FTrack& Track,const FoeMotion::FState& Gait,int32 Kind,float Phase)
    {
        if(!Track.bTracking || !Track.bAtRest || Gait.Effort<RestEffort)return Phase;
        const int32 Side=Phase<.5f ? 0:1;
        return .5f*(Side+FoeMotion::StanceEnd(Kind,Side,0.f));
    }

    // A planted outside hoof travels a longer arc than the root. Drive
    // the take by that distance, shortening just the inside step. This
    // avoids an extra catch step halfway through a wide creature's turn.
    inline float curve(int32 Kind,const FoeMotion::FState& Gait)
    {
        const float HalfWidth=float(FoeMotion::Landmarks(Kind,1).Boot.Y);
        const float Speed=FMath::Max(30.f,Gait.Travel*FoeMotion::TravelScale);
        const float OutsideSpeed=Gait.Turning*float(FoeMotion::TurnScale)*HalfWidth;
        return Gait.Effort*FMath::Clamp(OutsideSpeed/Speed,-.5f,.5f);
    }

    // FootL starts its stance at 0, FootR at .5. These are the same
    // contact intervals used by Tools/Foundry/FoeMotion.py. Let a hurt
    // Runner's trailing toe bear weight until the healthy foot arrives.
    inline float swing(int32 Kind,int32 Side,float Phase,float Limp)
    {
        const float Local=FMath::Frac(Phase+Side*.5f);
        const float Stance=FMath::Max(.5f,FoeMotion::StanceEnd(Kind,Side,Limp));
        return FMath::Max(0.f,(Local-Stance)/(1.f-Stance));
    }

    // Enter with the three sampled, rest-relative component transforms
    // (pelvis and both feet). Only the leg chains and the current foot cue
    // are outputs. The body, the attack event and the fallback contacts
    // still belong to their original clocks.
    inline void settle(FTrack& Track,FoeMotion::FState& Gait,int32 Kind,float Phase,float Curve,
                       const FTransform& Root,float Dt,FTransform* Bones)
    {
        using namespace FoeMotion;
        Gait.StepSide=INDEX_NONE;
        Gait.StepPoint=FVector::ZeroVector;
        if(Dt>.14f) Track={};
        Track.bAtRest=Gait.Effort<RestEffort;
        const bool Stopping=Gait.Still>CoastSeconds;
        for(int32 I=0;I<2;++I)
        {
            const auto Rig=Landmarks(Kind,I);
            const double Sign=I ? 1.:-1.;
            const float Swing=Track.bAtRest ? 0.f : swing(Kind,I,Phase,Gait.Limp);
            auto& Foot=Bones[FootL+I];
            FVector At=Foot.TransformPosition(Rig.Boot);
            const double Centre=Rig.Boot.X-Rig.Ankle.X;
            if(Curve*Sign>0.)
                At.X=Centre+(At.X-Centre)*(1.-Curve*Sign)/(1.+Curve*Sign);
            FQuat Turn=Foot.GetRotation();
            if(Swing>0.f)
            {
                // Interpolating the local knee rotations can put the
                // blended sole below the road even with two clean takes.
                // Retain authored toe roll and lift, with a low clearance
                // arc during the swing. Keep the dragging foot close.
                const float Power=I ? 1.f-.6f*Gait.Limp:Kind==1 ? .58f:1.f;
                double Lift=2.6*(Gait.Effort*Power)*FMath::Sin(UE_PI*Swing);
                if(Stopping)
                {
                    // Distance no longer advances the take. Use the active
                    // idle blend for a last arc back under the hip. Estimate
                    // the original reach before that blend shortens it.
                    const double T=(Gait.Effort-RestEffort)/(1.-RestEffort);
                    const double Reach=FMath::Abs(At.X-Centre)/Gait.Effort;
                    const double Rise=FMath::Min(5.5*Power,.16*Reach);
                    Lift=FMath::Max(Lift,Rise*FMath::Square(4.*T*(1.-T)));
                }
                const double Sole=RestHeight(Kind,Sign,Rig.SoleHeight,Turn);
                if(Swing<.12f)
                {
                    const float Roll=Smooth(Swing/.12f);
                    Turn=FQuat::Slerp(FQuat::Identity,Turn,Roll);
                    At.Z=RestHeight(Kind,Sign,Rig.SoleHeight,Turn)+FMath::Max(Lift,(At.Z-Sole)*Roll);
                }
                else At.Z=FMath::Max(At.Z,Sole+Lift);
            }
            else
            {
                Turn=FQuat::Identity;
                At.Z=Rig.SoleHeight;
            }
            auto& Contact=Track.Boots[I];
            const bool WasDown=Contact.bDown;
            const auto& Other=Track.Boots[1-I];
            // A leg hit can shorten a running stride in mid-stance. Let
            // that particular foot finish bearing the original stride.
            const bool Shortening=Gait.Limp-Track.LimpAtPlant[I]>.02f;
            const bool Hold=Stopping ? !Other.bDown:Shortening || Other.Step>0.f || Gait.Effort>.5f;
            const double Radius=Track.bAtRest ? At.Size2D():0.;
            Brace(Contact,Root,Kind,I,Dt,Swing,Gait.Effort,Hold,At,Turn,Radius,Stopping || Shortening);
            if(Gait.Apron.Z>0.)
                At.Z+=ApronLift(Gait.Apron,Root.TransformPosition(At));
            if(!WasDown && Contact.bDown)
            {
                Track.LimpAtPlant[I]=Gait.Limp;
                if(Track.bTracking)
                {
                    Gait.StepSide=I;
                    Gait.StepPoint=Root.TransformPosition(At);
                    Gait.StepPoint.Z-=Rig.SoleHeight;
                }
            }
            Foot=Pivot(Rig.Boot,At,Turn);
            constexpr double Pole[]={.09,.20,.27};
            SolveLeg(Rig,I,Bones,FVector(1.,Sign*Pole[Kind],0.));
        }
        Track.bTracking=true;
    }
}
