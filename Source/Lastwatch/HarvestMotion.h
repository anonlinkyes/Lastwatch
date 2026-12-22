#pragma once
#include "CoreMinimal.h"
#include "HarvestArt.h"
#include "Reclamation.h"

// One motion per site revision. The server supplies the revision, not a
// stream of positions for individual leaves, splinters and lid panels.
namespace Watch::HarvestMotion
{
    constexpr int Chips=9;
    constexpr float TreeFall=.98f, TreeEnd=2.04f, LidTurn=.44f;

    inline FTransform around(const FVector& Pivot,FRotator Angles)
    {
        const FQuat Q=Angles.Quaternion();
        return FTransform(Q,Pivot-Q.RotateVector(Pivot));
    }
    inline FTransform lid(int Revision,float Time)
    {
        if(!Revision || Time>=LidTurn) return FTransform::Identity;
        const float T=FMath::Clamp(Time/LidTurn,0.f,1.f);
        const float Ease=FMath::SmoothStep(0.f,1.f,T);
        const float Swing=Revision==1 ? 32.f:67.f;
        const float Shake=3.1f*FMath::Sin(UE_PI*T*3)*T*(1.f-T);
        using Hinge=HarvestArt::Detail::Lid;
        return around(FVector(Hinge::PinX*100,0,Hinge::PinZ*100),FRotator(Swing*(Ease-1.f)+Shake,0,0));
    }
    inline FTransform timber(int Revision,float Time,float Bank)
    {
        if(Revision==1 && Time<.46f)
        {
            const float Tilt=3.9f*FMath::Sin(Time*31.f)*FMath::Exp(-Time*9.f);
            return around(FVector(0,0,53),FRotator(Tilt,0,.4f*Tilt));
        }
        if(Revision!=2 || Time>=TreeEnd) return FTransform::Identity;
        const float T=FMath::Clamp(Time/TreeFall,0.f,1.f);
        const float Contact=FMath::Max(Time-TreeFall,0.f);
        const float Bounce=FMath::Abs(FMath::Sin(Contact*17.f))*FMath::Exp(-8.f*Contact)*10.f;
        const float Angle=(8.f*T+72.f*T*T)-Bounce;
        // Angle the crown downhill, parallel to the fence and away from
        // the track. The last cut stays planted through the first impact.
        const FQuat Q(FVector(0.f,-1.f,0.f).RotateAngleAxis(Bank*57.f,FVector::UpVector),
                      FMath::DegreesToRadians(Angle));
        const FVector Pivot(0,0,67);
        const float Settle=FMath::SmoothStep(1.29f,TreeEnd,Time);
        const float Scale=1.f-.94f*Settle;
        return FTransform(Q,Pivot-Q.RotateVector(Pivot)*Scale-FVector(0,0,Settle*107.f),FVector(Scale));
    }
    inline FTransform chip(bool Ore,int Id,float Time)
    {
        const float Start=Ore?61.f:74.f;
        const float Vz=69.f+((Id*59)%167);
        const float First=(Vz+FMath::Sqrt(Vz*Vz+1960.f*(Start-2.f)))/980.f;
        const float T=FMath::Max(0.f,Time);
        const float After=T-First;
        const float Z=After<0 ? Start+Vz*T-490.f*T*T :
            2.f+FMath::Max(0.f,(980.f*First-Vz)*(Ore?.27f:.18f)*After-490.f*After*After);
        const float Travel=FMath::Min(T,First)+.36f*FMath::Clamp(After,0.f,.2f);
        const float A=FMath::DegreesToRadians(-75.f+19.f*Id);
        const float R=(28.f+float((Id*37)%79))*Travel;
        const float StartX=Ore?32.f:17.f;
        const float Fade=1.f-FMath::SmoothStep(.75f,1.f,T);
        return FTransform(FRotator(602.f*Travel,A*54.f,Id*139.f+Travel*879.f),
            FVector(StartX+R*FMath::Cos(A),R*FMath::Sin(A),Z),FVector(Fade));
    }
}
