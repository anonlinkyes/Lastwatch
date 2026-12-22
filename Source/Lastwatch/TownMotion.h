#pragma once
#include "CoreMinimal.h"
#include "TownWorks.h"

namespace Watch::TownMotion
{
    enum Group { Rotor, Pump, Count };

    // All pieces of each moving assembly share a single local pivot. The
    // two transforms below are the only work required on a rendered frame.
    inline void art(Brush& B,int GroupId)
    {
        using namespace SurvivorArt::Salvage;
        if (GroupId==Rotor)
        {
            // Curved working silhouette from a mix of petrol tins and
            // salvaged gutter. A pair of red tips mark each revolution.
            for (int I=0;I<10;++I)
            {
                const float A=36.f*I;
                const float S=std::sin(A*Radians), C=std::cos(A*Radians);
                B.box(0,S*.397f,C*.397f,.062f,.065f,.741f,Iron,0,0,A);
                B.box(.038f,S*.942f,C*.942f,.072f,.349f,.706f,
                    I%3 ? Tin : Canvas,0,0,A-7);
                B.box(.088f,S*1.226f-C*.035f,C*1.226f+S*.035f,.074f,.354f,.124f,
                    I%5 ? Petrol : Rust,0,0,A-7);
            }
            B.tube(0,0,0,.418f,.418f,.244f,Iron,0,90);
            B.tube(.158f,0,0,.286f,.286f,.125f,Rust,0,90);
            B.tube(-.151f,0,0,.506f,.506f,.089f,Iron,0,90);
            B.tube(-.293f,0,TownWorks::Crank,.099f,.099f,.278f,Rust,0,90);
        }
        else if (GroupId==Pump)
        {
            for (float S : {-1.f,1.f})
            {
                B.box(0,0,S*.083f,.086f,.589f,.057f,Iron);
                B.box(0,S*.266f,0,.079f,.066f,.212f,Iron);
            }
            B.tube(0,0,-.794f,.074f,.074f,1.432f,Zinc);
        }
    }

    inline FTransform pose(int GroupId,float Clock)
    {
        // Integrate two periodic gusts analytically. Even when the apparent
        // speed varies, the crank pin must stay inside its horizontal slot.
        const double Seconds=Clock;
        const double Degrees=49.*Seconds+24.*FMath::Sin(.914*Seconds)+5.*FMath::Sin(1.818*Seconds);
        const FQuat Roll=FRotator(0,0,FMath::Fmod(Degrees,360.)).Quaternion();
        const FQuat Yaw=FRotator(0,TownWorks::Bearing,0).Quaternion();
        const FVector Origin(TownWorks::TankX,TownWorks::TankY,TownWorks::HeadHeight);
        const FVector Axis(TownWorks::Shaft,0,0);
        const FVector World=Origin+Yaw.RotateVector(Axis);
        if (GroupId==Rotor) return FTransform(Yaw*Roll,World*100.);
        const double Z=Roll.RotateVector(FVector(0,0,TownWorks::Crank)).Z;
        return FTransform(Yaw,(World+Yaw.RotateVector(FVector(-.31,0,Z)))*100.);
    }
}
