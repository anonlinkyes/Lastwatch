#pragma once
#include "CoreMinimal.h"
#include "TownWorks.h"

namespace Watch::TownMotion
{
    enum Group { Rotor, Pump, Count };

    // Group the pennants into three interleaved wind phases per line.
    // One scene transform moves an entire strip without rebuilding it.
    enum { Signs=9, Fans=15, MarketCount=19 };
    inline void market(Brush& B,int Id)
    {
        using namespace SurvivorArt::Salvage;
        if(Id<Signs)
        {
            for(int I=Id%3;I<26;I+=3)
            {
                const float Y=-11.28f+.9f*I;
                if((I+int(-SurvivorArt::Crossings[Id/3]))%4==0) continue;
                const float Z=Y*Y*.00485f;
                const unsigned Cloth=I%3==0 ? Rust : Canvas;
                B.box(0,Y,Z-.18f,.026f,.38f,.36f,Cloth);
                B.box(.012f,Y,Z-.38f,.023f,.24f,.07f,Cloth);
            }
        }
        else if(Id<Fans)
        {
            for(float Y : {-.31f,.31f}) B.box(0,Y,-.156f,.034f,.04f,.31f,Iron);
            B.box(0,0,-.52f,.106f,.94f,.544f,Beam);
            B.box(0,0,-.52f,.123f,.837f,.448f,Id%2?Petrol:Rust);
            // Crossed tools, a field cross and a grain sheaf.
            const int Type=(Id-Signs)/2;
            for(float S : {-1.f,1.f})
                B.box(0,S*(Type==2?.12f:0.f),-.52f,.15f,.063f,.356f,Canvas,0,0,
                    Type==1 ? (S>0 ? 0.f:90.f):S*(Type==2 ? 23.f:46.f));
            if(Type==2) B.box(0,0,-.52f,.15f,.059f,.402f,Canvas);
        }
        else
        {
            for(int Blade=0;Blade<8;++Blade)
            {
                const float A=float(Blade)*45.f,S=std::sin(A*Radians),C=std::cos(A*Radians);
                B.box(S*.59f,0,C*.59f,.089f,.121f,1.24f,Beam,0,A);
                B.box(S*.97f,.05f,C*.97f,.304f,.10f,.55f,Blade%4 ? Zinc:Rust,0,A-9.f);
                B.box(S*1.19f,.05f,C*1.19f,.313f,.121f,.085f,Canvas,0,A-9.f);
            }
            B.tube(0,0,0,.46f,.46f,.44f,Iron,0,0,90);
            B.tube(0,0,0,.24f,.24f,.52f,Brass,0,0,90);
        }
    }

    inline FTransform marketPose(int Id,float Seconds)
    {
        const double Wind=std::sin(Seconds*1.59+Id*.42)+.31*std::sin(Seconds*3.61-Id*1.21);
        if(Id<Signs)
        {
            const double Angle=(Id%3==1?12.:7.)+Wind*10.+4.*std::sin(4.3*Seconds+Id*2.55);
            return FTransform(FRotator(Angle,0,0),FVector(100*SurvivorArt::Crossings[Id/3],0,372));
        }
        if(Id<Fans)
            return FTransform(FRotator(Wind*5.,Wind*2.,0),
                FVector(100*SurvivorArt::Crossings[(Id-Signs)/2],(Id-Signs)%2?1055:-1055,304));
        const double Spin=std::fmod(Seconds*(46.+(Id-Fans)*9.)+19.*std::sin(Seconds*.86+Id),360.);
        return FTransform(FRotator(Id%2?Spin:-Spin,0,0),FVector(Id<Fans+2?-1610:-755,Id%2?-1159:1159,398));
    }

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
