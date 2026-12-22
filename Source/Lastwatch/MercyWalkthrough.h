#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "MarketStreet.h"
#include "WatchWeather.h"
#include "JoSong.h"

// Drive normal first-person movement from the public side of the counters.
// These views must stay separate from the portrait cameras behind the fence.
namespace Watch::Walkthrough
{
    constexpr int32 Hatch=800, Door=810, WeatherDoor=840;
    constexpr Market::Trade RainShops[]={Market::Mail,Market::Gunsmith,Market::Bakery,
        Market::Chapel,Market::School,Market::Inn,Market::Relics};

    inline bool includes(int32 Id)
    {
        return (Id>=Hatch && Id<Hatch+6) || (Id>=Door && Id<Door+Market::Count)
            || (Id>=WeatherDoor && Id<WeatherDoor+int32(UE_ARRAY_COUNT(RainShops)));
    }

    inline int32 shop(int32 Id)
    {
        return Id<WeatherDoor ? Id-Door:int32(RainShops[Id-WeatherDoor]);
    }

    inline void start(Match& M,int32 Id,float& Yaw,float& Pitch)
    {
        auto& P=M.players[0];
        const bool Rain=Id>=WeatherDoor || (Id<Door && Id>=Hatch+3);
        for(int32 S=0;S<300;++S)
        {
            const auto A=Weather::sample(M.seed,float(S),0);
            const auto B=Weather::sample(M.seed,float(S)+3.f,0);
            if(Rain ? A.Rain>.66f && B.Rain>.66f && !A.Storm && !B.Storm : A.Clear>.96f && B.Clear>.96f)
            {
                M.clock=float(S);
                break;
            }
        }
        if(Id<Door)
        {
            constexpr float Lanes[]={2.65f,3.25f,3.92f};
            P.x=Lanes[(Id-Hatch)%3];
            P.y=-8.2f;
            Yaw=-90.f;
            Pitch=-3.f;
        }
        else
        {
            const int32 Trade=shop(Id);
            const auto At=Market::frame(Trade).world(3.64f,Market::DoorY);
            P.x=At.x;
            P.y=At.y;
            Yaw=Market::place(Trade).Yaw+180.f;
            Pitch=-6.f;
        }
        M.move(0,0,0);
    }

    inline void walk(Match& M,int32 Id,int32 Frame)
    {
        if(Frame<2) return;
        M.clock+=1.f/60.f;
        const float Stride=M.pace(0,false,false,false,false)/60.f;
        if(Frame<26) return;
        if(Id<Door)
        {
            if(Frame<66) M.move(0,0,-Stride);
            return;
        }
        const auto& F=Market::frame(shop(Id));
        auto& P=M.players[0];
        const auto At=F.local(P.x,P.y);
        // From the porch, follow the jamb, then face the actual worktop.
        // Retrace the same route out. A clip through a partition fails below.
        const auto Goal=Frame<69 ? Market::XY{-.17f,Market::DoorY} :
            Frame<99 ? Market::XY{-.17f,0.f} :
            Frame<117 ? Market::XY{-.17f,Market::DoorY} : Market::XY{3.64f,Market::DoorY};
        const float Dx=(Goal.x-At.x)*F.scale, Dy=(Goal.y-At.y)*F.scale;
        const float Length=FMath::Sqrt(Dx*Dx+Dy*Dy);
        if(Length>.0001f)
        {
            const float Step=FMath::Min(1.f,Stride/Length);
            M.move(0,(Dx*F.c-Dy*F.s)*Step,(Dy*F.c+Dx*F.s)*Step);
        }
    }

    inline bool passed(const Match& M,int32 Id,int32 Frame)
    {
        const auto& P=M.players[0];
        const auto Sky=Weather::sample(M.seed,M.clock,0);
        if(Id<Door)
        {
            if(Frame!=76) return true;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH HATCH id=%d eyeXY=%.3f,%.3f weather=%s"),Id,P.x,P.y,Sky.Name);
            return JoSong::hatch(M,P) && P.y<-10.85f && P.y>=-11.11f &&
                (Id>=Hatch+3 ? Sky.Rain>.66f:Sky.Clear>.96f);
        }
        const int32 Trade=shop(Id);
        const auto& F=Market::frame(Trade);
        const auto At=F.local(P.x,P.y);
        // Test every approach and return frame crossing the jambs, not
        // just the endpoints. Allow for the two eased porch risers.
        if(At.x>=Market::InnerX-.2f && At.x<=Market::OuterX+.3f)
        {
            const auto Support=Market::support(P.x,P.y);
            if(FMath::Abs(At.y-Market::DoorY)+Market::Radius/F.scale>Market::DoorHalf ||
               FMath::Abs(P.floorZ-Support.ground)>.003f || Support.headroom<1.78f)return false;
        }
        if(Frame==94)
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH COUNTER id=%d desk=%d local=%.2f,%.2f ground=%.3f weather=%s"),Id,Trade,At.x,At.y,P.floorZ,Sky.Name);
            return FMath::Abs(At.y)<.1f && Market::counter(P.x,P.y)==Trade &&
                FMath::Abs(P.floorZ-Market::Floor*F.scale)<.003f &&
                Market::underRoof(P.x,P.y,P.floorZ+1.57f) &&
                (Id>=WeatherDoor ? Sky.Rain>.66f:Sky.Clear>.96f);
        }
        if(Frame==170) return At.x>3.18f && P.floorZ<.01f && !Market::underRoof(P.x,P.y,1.57f);
        return true;
    }
}
#endif
