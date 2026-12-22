#pragma once
#include "CoreMinimal.h"
#include "TownWorks.h"

namespace Watch::TownMotion
{
    enum Group { Rotor, Pump, Count };

    // Individual hems pivot around the actual inclined wire segment.
    // The cloth still shares a handful of material draw batches.
    enum { PerSpan=20, Signs=3*PerSpan, Fans=Signs+6, MarketCount=Fans+4 };
    inline int segment(int Id)
    {
        const int N=Id%PerSpan;
        return N+N/3;
    }
    inline void market(Brush& B,int Id)
    {
        using namespace SurvivorArt::Salvage;
        if(Id<Signs)
        {
            const int Style=(Id*7+Id/PerSpan)%5;
            const unsigned Cloth=Style==1 ? Petrol:Style==2 ? Rust:Style==4 ? Ochre:Canvas;
            const unsigned Trim=Cloth==Canvas ? Rust:Canvas;
            const float Length=.304f+.019f*(Id%6);
            B.box(0,0,-Length*.5f,.014f,.353f,Length,Cloth);
            B.box(0,0,-.033f,.026f,.381f,.053f,Beam);
            for(float Side:{-1.f,1.f})
            {
                B.box(0,Side*.143f,-.021f,.04f,.042f,.078f,Brass);
                B.box(0,Side*.096f,-Length-.019f,.014f,.155f,.079f,Cloth,0,0,Side*9.f);
            }
            if(Style!=3)B.box(0,0,-.78f*Length,.019f,.354f,.026f,Trim);
            if(Style==1 || Style==4)B.box(0,0,-.45f*Length,.022f,.093f,.093f,Trim,0,0,45);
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
            // Pitch rotates a local +Z towards -X in UE. Construct every
            // radial piece from one transformed basis, including its fasteners.
            // The two banks are mirror installations. Both have their sheet
            // metal and hub nut on the street side of the bearing.
            const float face=Id%2 ? 1.f : -1.f;
            for(int Blade=0;Blade<8;++Blade)
            {
                const float A=float(Blade)*45.f;
                const float S=std::sin(A*Radians),C=std::cos(A*Radians);
                const float SS=std::sin((A+45.f)*Radians),CC=std::cos((A+45.f)*Radians);
                const auto board=[&](float R,float T,float Depth,float W,float D,float L,unsigned color)
                {
                    B.box(S*R+C*T,Depth*face,C*R-S*T,W,D,L,color,0,-A);
                };
                board(.676f,0,0,.078f,.114f,1.15f,Blade%2 ? Oak:Beam);
                board(.303f,0,0,.135f,.141f,.142f,Iron);
                board(.893f,.042f,.070f,.262f,.056f,.521f,Blade%4 ? Zinc:Rust);
                board(1.116f,.051f,.071f,.313f,.058f,.289f,Blade%4 ? Tin:Petrol);
                board(1.211f,.051f,.102f,.32f,.019f,.063f,Canvas);
                board(.956f,-.071f,.102f,.025f,.028f,.589f,Iron);
                // A bolted octagonal tension hoop ties neighbouring spokes.
                strut(B,S*.601f,0,C*.601f,SS*.601f,0,CC*.601f,.041f,Iron);
                for(float R:{.32f,.663f,1.193f})
                    B.tube(S*R,face*(R<.4f?.075f:.104f),C*R,.05f,.05f,.045f,Brass,0,0,90);
            }
            B.tube(0,0,0,.465f,.465f,.34f,Iron,0,0,90);
            B.tube(0,.177f*face,0,.381f,.381f,.066f,Rust,0,0,90);
            B.tube(0,.214f*face,0,.238f,.238f,.065f,Brass,0,0,90);
            B.tube(0,.248f*face,0,.126f,.126f,.049f,Iron,0,0,90);
        }
    }

    inline FTransform marketPose(int Id,float Seconds)
    {
        const double Wind=std::sin(Seconds*1.59+Id*.42)+.31*std::sin(Seconds*3.61-Id*1.21);
        if(Id<Signs)
        {
            const double Angle=(Id%3==1?12.:7.)+Wind*10.+4.*std::sin(4.3*Seconds+Id*2.55);
            const double Y=-11.7+.9*segment(Id);
            const double A=SurvivorArt::wire(Y),B=SurvivorArt::wire(Y+.9);
            const FQuat Slope=FRotator(0,0,-FMath::RadiansToDegrees(std::atan2(B-A,.9))).Quaternion();
            const FVector Anchor(100*SurvivorArt::Crossings[Id/PerSpan],100.*(Y+.45),50.*(A+B));
            return FTransform(Slope*FRotator(Angle,0,0).Quaternion(),Anchor);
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
