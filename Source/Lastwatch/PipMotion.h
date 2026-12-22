#pragma once

#include "CoreMinimal.h"
#include "Fox.h"

// Local poses in centimetres. Root travel is supplied by the visible fox,
// with no simulation, collision or companion rewards tied to the animation.
namespace PipMotion
{
namespace Rig = Watch::Pip;

struct FState
{
    float Cycle=0, Speed=0, Effort=0, Idle=0, Turning=0;
    float Sit=0, Lie=0, Sniff=0, Guard=0, Bond=0, Look=0, Pant=0, Trail=0, Attend=0;
};

inline float Ease(float A,float B,float Value)
{
    const float T=FMath::Clamp((Value-A)/(B-A),0.f,1.f);
    return T*T*(3.f-2.f*T);
}

inline FTransform Pivot(FVector Origin,FRotator Angles,FVector Shift=FVector::ZeroVector)
{
    const FQuat Turn=Angles.Quaternion();
    return FTransform(Turn,Origin-Turn.RotateVector(Origin)+Shift);
}

inline FTransform Link(FVector Start,FVector End,float RestLength)
{
    const FVector Line=End-Start;
    const FQuat Turn=FQuat::FindBetweenNormals(FVector(0,0,-1),Line.GetSafeNormal());
    return FTransform(Turn,Start,FVector(1,1,Line.Size()/RestLength));
}

// Lengths correspond to the -Z sockets in Fox.h. A front elbow bends
// backwards, a rear stifle forwards, then the hock folds back to the foot.
inline void Plant(FTransform* Bones,int I,FVector Sole,float Fold,float Lift)
{
    const bool bFront=I<2;
    const FVector Hip=Bones[Rig::Body].TransformPosition(FVector(bFront?18.:-18.,I%2?8.1:-8.1,34));
    Bones[Rig::PawFL+I]=FTransform(Sole);
    const FVector Ankle=Sole+FVector(0,0,3.7);
    FVector Target=Ankle;
    if (!bFront)
    {
        Target+=FVector(-4.7-2.*Fold-2.*Lift,0,7.8-3.7*Fold);
        Bones[Rig::HockLeft+I-2]=Link(Target,Ankle,9.f);
    }
    const FVector Axis=Target-Hip;
    const double Length=bFront ? 15.9 : 14.2;
    const double Bend=FMath::Sqrt(FMath::Max(.16,Length*Length-.25*Axis.SizeSquared()));
    const FVector Side=FVector(-Axis.Z,0,Axis.X).GetSafeNormal();
    FVector Knee=(Hip+Target)*.5+Side*(bFront ? -Bend : Bend);
    Knee.Z=FMath::Max(4.3,Knee.Z);
    Bones[Rig::FrontLeft+I]=Link(Hip,Knee,bFront?16.f:14.f);
    Bones[Rig::ShinFL+I]=Link(Knee,Target,bFront?16.f:14.f);
}

inline void Update(FState& S,float DeltaSeconds,float Time,float Travel,bool bNight,bool bBonded,
                   float FocusYaw,bool bNearby,FTransform (&Bones)[Rig::Count],float DeltaYaw=0.f,bool bTrail=false)
{
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,.075f);
    const float Arc=FMath::DegreesToRadians(DeltaYaw)*20.f;
    const float Distance=Travel+FMath::Abs(Arc);
    const float Speed=Dt>0.f ? FMath::Clamp(Distance/Dt,0.f,760.f) : 0.f;
    auto Blend=[Dt](float& Value,float Goal,float Rate)
    {
        Value+=(Goal-Value)*(1.f-FMath::Exp(-Dt*Rate));
    };
    Blend(S.Speed,Speed,11.f);
    if (Distance>.001f) Blend(S.Turning,Arc/Distance,18.f);
    Blend(S.Effort,Ease(3.f,68.f,S.Speed),14.f);
    Blend(S.Pant,Ease(122.f,486.f,S.Speed),S.Speed>122.f ? 7.f : 1.85f);
    Blend(S.Guard,bNight ? 1.f : 0.f,6.f);
    Blend(S.Bond,bBonded ? 1.f : 0.f,5.f);
    Blend(S.Look,FMath::Clamp(FocusYaw,-46.f,46.f),7.f);
    Blend(S.Attend,bNearby && !bNight && !bTrail ? 1.f : 0.f,5.5f);
    // A close visitor keeps the fox on his feet but does not interrupt
    // a scent check. Actual travel or a night watch takes precedence.
    const bool bScent=bTrail && !bNight && Speed<=3.f && S.Speed<12.f;
    S.Trail=bScent ? FMath::Fmod(S.Trail+Dt,3.85f) : 0.f;
    const bool bWake=Speed>3.f || bNight || bNearby || bTrail;
    S.Idle=bWake ? 0.f : S.Idle+Dt;
    const float Visit=FMath::Fmod(S.Idle,20.f);
    const float Lie=Ease(9.f,11.f,Visit)*(1.f-Ease(16.f,17.8f,Visit));
    const float Sit=Ease(4.4f,5.6f,Visit)*(1.f-Ease(18.f,19.5f,Visit));
    const float Smell=bScent ? Ease(.14f,.68f,S.Trail)*(1.f-Ease(1.56f,2.28f,S.Trail)) :
        Ease(1.1f,1.8f,Visit)*(1.f-Ease(2.7f,3.7f,Visit));
    Blend(S.Lie,Lie,bWake ? 11.f : 5.f);
    Blend(S.Sit,Sit*(1.f-Lie),bWake ? 11.f : 5.f);
    Blend(S.Sniff,Smell,bWake ? 11.f : 7.f);

    // Walk, diagonal trot and a faster staggered bound. The planted part of
    // each stride moves backwards by exactly the distance travelled.
    const float Walk=1.f-Ease(72.f,190.f,S.Speed);
    const float Run=Ease(288.f,596.f,S.Speed);
    const float Stride=43.f+88.f*Ease(65.f,650.f,S.Speed);
    const float Duty=.49f+.12f*Walk-.247f*Run;
    S.Cycle=FMath::Frac(S.Cycle+Distance/Stride);
    const float Phase=2.f*UE_PI*S.Cycle;
    const float Breath=FMath::Sin(Time*2.41f);
    const float Quiet=1.f-S.Effort;
    const float Wave=FMath::Sin(2.f*Phase);
    const float Bounce=S.Effort*((1.f-Run)*(.4f+1.16f*Wave)+Run*(1.f-2.2f*FMath::Cos(Phase)));
    const float Pitch=17.f*S.Sit-8.f*S.Sniff+S.Effort*(1.2f*Wave+4.3f*Run*FMath::Sin(Phase));
    const float Height=Bounce+.34f*Breath*Quiet-10.4f*S.Sit-19.1f*S.Lie-4.5f*S.Sniff-1.7f*S.Guard;
    Bones[Rig::Body]=Pivot(FVector(0,0,34),FRotator(Pitch,0,0),FVector(-2.8*S.Sit,0,Height));
    for (int I=0; I<4; ++I)
    {
        const bool bFront=I<2;
        const float Side=(I%2 ? 1.f : -1.f);
        const float Delay=(I%2 ? .5f-.347f*Run : 0.f)+(bFront ? 0.f : .5f-.218f*Walk);
        const float T=FMath::Frac(S.Cycle+Delay);
        const float Flight=FMath::Max(0.f,(T-Duty)/(1.f-Duty));
        const float Lift=FMath::Square(FMath::Sin(UE_PI*Flight))*S.Effort;
        const float Reach=Stride*(.5f*Duty-T+Ease(0.f,1.f,Flight))*S.Effort;
        const float X=bFront ? 18.5f+19.f*S.Lie+1.2f*S.Sniff : -23.4f+9.f*S.Sit+12.f*S.Lie;
        // A fox turning in place steps around an arc rather than sliding
        // flat paws sideways. Limit the arc before opposing paws cross.
        const float Angle=FMath::Clamp(.05f*Reach*S.Turning,-.263f,.263f);
        const float C=FMath::Cos(Angle), D=FMath::Sin(Angle);
        const float Ahead=Reach*(1.f-FMath::Abs(S.Turning));
        Plant(Bones,I,FVector(X*C-8.1f*Side*D+Ahead,X*D+8.1f*Side*C,Lift*(5.4f+3.3f*Run)),
              S.Sit+S.Lie,Lift);
    }

    // Aim the neck before the muzzle. A double dip of the nose follows
    // the crouch, whilst the ear nearest an approaching sound turns first.
    const float Still=Quiet*(1.f-S.Sniff)*(1.f-S.Lie);
    const float Scan=FMath::Sin(Time*1.29f);
    const float Yaw=S.Look+Quiet*Scan*(4.f+7.f*S.Guard);
    const float Prick=Ease(.72f,1.f,FMath::Sin(Time*1.61f))*Still*(1.f-S.Guard);
    // Turn the muzzle up toward a close visitor's face. Near a scent
    // it remains low, even if the visitor is watching from above.
    const float Raise=(6.f+(8.f*S.Bond)*(1.f-S.Attend)+16.f*S.Attend+2.f*S.Sit)*Still*(1.f-S.Guard);
    Bones[Rig::Neck]=Pivot(FVector(17,0,37),
        FRotator(-10*S.Sit-37*S.Sniff-17*S.Lie+1.4f*Breath,.32f*Yaw,0))*Bones[Rig::Body];
    Bones[Rig::Head]=Pivot(FVector(22,0,51),
        FRotator(Raise-6*S.Sit-19*S.Lie-(24+3*FMath::Sin(Time*12.3f))*S.Sniff-Bounce,
                 .68f*Yaw+S.Sniff*9*Scan,11.f*Prick+3.5f*S.Lie))*Bones[Rig::Neck];
    const float Blink=Ease(.988f,1.f,FMath::Sin(1.87f*Time+.41f*Scan));
    const float Lid=1.f-.93f*FMath::Max(Blink,.86f*S.Lie);
    Bones[Rig::Eyes]=FTransform(FQuat::Identity,FVector(0,0,61.3*(1.f-Lid)),
                                FVector(1,1,Lid))*Bones[Rig::Head];
    // Eyes lead a turn by a few millimetres. Both reflections follow
    // the lids, and the lower jaw opens naturally after a long bound.
    const float Glance=FMath::Clamp((FocusYaw-S.Look)*.025f+.16f*Scan,-.28f,.28f);
    const float Nose=FMath::Sin(Time*17.2f)+.33f*FMath::Sin(Time*26.f);
    const float Inhale=Quiet*.04f*Breath+S.Sniff*.13f*Nose;
    Bones[Rig::Pupil]=FTransform(FVector(0,Glance*(1-S.Lie),.065*Scan-.15*S.Sniff))*Bones[Rig::Eyes];
    Bones[Rig::Muzzle]=Pivot(FVector(39,0,54),
        FRotator(Inhale*4.8f,Inhale*1.8f,0),FVector(Inhale,0,0))*Bones[Rig::Head];
    Bones[Rig::Jaw]=Pivot(FVector(35,0,51),FRotator(
        -S.Pant*(10.5f+2.4f*FMath::Sin(Time*11.f))-.6f*(1+Breath)*Quiet-.9f*S.Guard,0,0))*Bones[Rig::Head];
    Bones[Rig::ChestTuft]=Pivot(FVector(25.6,0,40),
        FRotator(2.7f*Breath+S.Effort*Wave*4,0,-.06f*Yaw))*Bones[Rig::Neck];
    for (int I=0; I<2; ++I)
    {
        const float Side=I ? 1.f : -1.f;
        const float Flick=Ease(.935f,1.f,FMath::Sin(Time*2.78f+I*2.48f));
        Bones[Rig::LeftEar+I]=Pivot(FVector(26,10*Side,66),
            FRotator(16*Flick+21*S.Effort+15*S.Lie-7*S.Guard,
                     .16f*Yaw+Side*Flick*13,Side*(15*Flick+12*S.Lie-8*S.Guard)))*Bones[Rig::Head];
    }
    // Anchor the tail at the pelvis but compensate spinal tilt so the
    // white tip curls around the paws when Pip sits or lies down.
    const FVector Socket(-23,0,39);
    const float Curl=S.Sit+S.Lie;
    const float Wag=(1.f-S.Guard*.76f)*(1.f-Curl*.8f)
                    *(9.f*FMath::Sin(Time*2.19f)+13.f*S.Bond*FMath::Sin(Time*4.74f));
    Bones[Rig::Tail]=Pivot(Socket,FRotator(-4.f-7.f*Curl-4.f*S.Effort,-6+Wag+80*Curl,0),
        Bones[Rig::Body].TransformPosition(Socket)-Socket);
    Bones[Rig::Tip]=Pivot(FVector(-47,-8,27),
        FRotator((1-Curl)*Breath*6,61*Curl+(8-5*Curl)*FMath::Sin(Time*3.f-.9f),0))*Bones[Rig::Tail];
    Bones[Rig::Bell]=Pivot(FVector(37,0,40),FRotator(16*S.Effort*Wave+21*S.Sniff,0,
        5*Breath+6*S.Effort*FMath::Sin(Phase)))*Bones[Rig::Neck];
}
}
