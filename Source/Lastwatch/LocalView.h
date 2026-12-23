#pragma once

#include "CoreMinimal.h"
#include "WatchGame.h"

namespace Watch::View
{
    // The local pawn is a camera rig only. Leave yaw, pitch and all combat
    // decisions at their latest values. Never feed this pose back to Match.
    constexpr float Step=1.f/60.f;

    // Only advance a live timer within its current tick. Completion, the
    // hidden swap and permission to fire still belong to the simulation.
    inline float Remaining(float Left,float Ahead)
    {
        return Left>0 ? FMath::Max(.0001f,Left-Ahead) : 0.f;
    }

    struct FPose
    {
        FVector Position=FVector::ZeroVector;
        float Crouch=0;
        bool bAlive=false;

        static FPose Read(const Player& P)
        {
            return {FVector(P.x*100.,P.y*100.,P.feet()*100.),P.crouch,P.active && P.hp>0};
        }
        bool Continuous(const FPose& Next) const
        {
            return bAlive && Next.bAlive && FVector::DistSquared(Position,Next.Position)<120.*120.;
        }
        FPose Blend(const FPose& Next,float Alpha) const
        {
            if(!Continuous(Next)) return Next;
            Alpha=FMath::Clamp(Alpha,0.f,1.f);
            return {FMath::Lerp(Position,Next.Position,Alpha),FMath::Lerp(Crouch,Next.Crouch,Alpha),true};
        }
    };

    // Time the local peer's translation against the server's sample spacing.
    // Hold at the newest position on packet loss instead of drifting through
    // cover. A short history absorbs the uneven arrival of 30 Hz snapshots.
    struct FPeer
    {
        struct FPoint { FPose Pose; float Time; };
        TArray<FPoint,TInlineAllocator<6>> Points;
        double Cursor=0;
        FPose Sample(FPose Next,float Clock,float Delta)
        {
            if(Points.IsEmpty() || Clock<Points.Last().Time || Clock-Points.Last().Time>.18f ||
               !Points.Last().Pose.Continuous(Next))
            {
                Points.Reset();
                Points.Add({Next,Clock});
                Cursor=Clock;
                return Next;
            }
            if(Clock>Points.Last().Time)
            {
                if(Points.Num()==1)
                    Cursor=FMath::Min(Cursor,double(Clock)-.042-double(Delta));
                if(Points.Num()==6) Points.RemoveAt(0,1,EAllowShrinking::No);
                Points.Add({Next,Clock});
                // Catch up after a delayed packet, but never run backwards.
                Cursor=FMath::Max(Cursor,double(Clock)-.080);
            }
            if(Points.Num()<2) return Next;
            Cursor=FMath::Min(double(Clock),Cursor+FMath::Clamp(Delta,0.f,.1f));
            while(Points.Num()>2 && Points[1].Time<=Cursor)
                Points.RemoveAt(0,1,EAllowShrinking::No);
            const auto& A=Points[0];
            const auto& B=Points[1];
            return A.Pose.Blend(B.Pose,float((Cursor-A.Time)/(B.Time-A.Time)));
        }
    };
}
