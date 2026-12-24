#pragma once

#include "CoreMinimal.h"
#include "WatchGame.h"
#include "Footwork.h"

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
        float Height=0, Vertical=0, Landing=0;
        Footwork::Delta Velocity{};

        static FPose Read(const Player& P,Footwork::Delta Speed={})
        {
            return {FVector(P.x*100.,P.y*100.,P.feet()*100.),P.crouch,P.active && P.hp>0,
                    P.z,P.vertical,P.landing,Speed};
        }
        bool Continuous(const FPose& Next) const
        {
            return bAlive && Next.bAlive && FVector::DistSquared(Position,Next.Position)<120.*120.;
        }
        FPose Blend(const FPose& Next,float Alpha) const
        {
            if(!Continuous(Next)) return Next;
            Alpha=FMath::Clamp(Alpha,0.f,1.f);
            FPose Out;
            Out.bAlive=true;
            Out.Position=FMath::Lerp(Position,Next.Position,Alpha);
            Out.Crouch=FMath::Lerp(Crouch,Next.Crouch,Alpha);
            Out.Height=FMath::Lerp(Height,Next.Height,Alpha);
            Out.Vertical=FMath::Lerp(Vertical,Next.Vertical,Alpha);
            // Don't compress the arms when a landing packet arrives while
            // the buffered camera is still in the air.
            Out.Landing=Out.Height<=.022f ? FMath::Lerp(Landing,Next.Landing,Alpha) : 0.f;
            return Out;
        }

        FPose BetweenTicks(const FPose& Next,float Alpha) const
        {
            if(!Continuous(Next)) return Next;
            Alpha=FMath::Clamp(Alpha,0.f,1.f);
            FPose Out=Blend(Next,Alpha);
            // Match the simulation's velocity at each end of the step. A
            // collision may shorten either axis. Limit both Hermite slopes
            // to keep the view inside the accepted range, even at reversals.
            const auto Axis=[T=double(Alpha)](double A,double B,float V0,float V1)
            {
                const double D=B-A;
                if(FMath::Abs(D)<.0001) return A+T*D;
                const double Scale=100.*Step/D;
                const double Start=FMath::Clamp(V0*Scale,0.,2.);
                const double End=FMath::Clamp(V1*Scale,0.,2.);
                return A+D*T*(T*(3.-2.*T)+(1.-T)*((1.-T)*Start-T*End));
            };
            Out.Position.X=Axis(Position.X,Next.Position.X,Velocity.x,Next.Velocity.x);
            Out.Position.Y=Axis(Position.Y,Next.Position.Y,Velocity.y,Next.Velocity.y);
            return Out;
        }
    };

    // Time the local peer's translation against the server's sample spacing.
    // Hold at the newest position on packet loss instead of drifting through
    // cover. A short history absorbs the uneven arrival of 30 Hz snapshots.
    struct FPeer
    {
        struct FPoint { FPose Pose; float Time; };
        TArray<FPoint,TInlineAllocator<6>> Points;
        static constexpr double Normal=.042;
        double Cursor=0, Reserve=Normal;
        FPose Sample(FPose Next,float Clock,float Delta)
        {
            if(Points.IsEmpty() || Clock<Points.Last().Time || Clock-Points.Last().Time>.18f ||
               !Points.Last().Pose.Continuous(Next))
            {
                Points.Reset();
                Points.Add({Next,Clock});
                Cursor=Clock;
                Reserve=Normal;
                return Next;
            }
            if(Clock>Points.Last().Time)
            {
                if(Points.Num()==1)
                    Cursor=FMath::Min(Cursor,double(Clock)-Normal-double(Delta));
                // Allow more slack after gaps, then shed 50 ms of excess
                // per second of regular packets. Don't retain a permanent
                // input-to-view delay after one dropped snapshot.
                const double Gap=double(Clock)-Points.Last().Time;
                Reserve=FMath::Max(Reserve-.05*Gap,FMath::Clamp(Gap+.008,Normal,.070));
                if(Points.Num()==6) Points.RemoveAt(0,1,EAllowShrinking::No);
                Points.Add({Next,Clock});
                // Keep a safety limit for long stalls. A single lost 20 Hz
                // update still has room to recover without a position snap.
                Cursor=FMath::Max(Cursor,double(Clock)-.130);
            }
            if(Points.Num()<2) return Next;
            const double Dt=FMath::Clamp(double(Delta),0.,.1);
            const double Room=double(Clock)-Cursor;
            // Use real time during normal play. Ease through the last 8-19 ms
            // of history on starvation. When late updates arrive, drain
            // excess history at up to 1.2x without predicting past cover.
            const double Tail=.008+.4*(Reserve-Normal);
            const double Free=FMath::Max(0.,Room-Tail);
            if(Dt>Free)
            {
                const double Left=(Room-Free)*FMath::Exp(-(Dt-Free)/Tail);
                Cursor=double(Clock)-(Left<.00001 ? 0. : Left);
            }
            else Cursor+=Dt+FMath::Clamp(Room-Dt-Reserve,0.,.2*Dt);
            while(Points.Num()>2 && Points[1].Time<=Cursor)
                Points.RemoveAt(0,1,EAllowShrinking::No);
            const auto& A=Points[0];
            const auto& B=Points[1];
            return A.Pose.Blend(B.Pose,float((Cursor-A.Time)/(B.Time-A.Time)));
        }
    };
}
