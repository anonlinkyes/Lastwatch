#pragma once

#include "CoreMinimal.h"
#include "Arsenal.h"
#include "GunCycle.h"

namespace Watch { struct Match; namespace Collision { enum class Material : int; } }

// Cosmetic debris in world centimetres. Fixed integration quanta from
// release keep impact timing independent of the rendering frame rate.
namespace Watch::CaseMotion
{
    constexpr float Gravity=980.665f, Floor=2.5f;
    constexpr float Release=GunCycle::timing(0).eject, OpenAction=GunCycle::OpenAction, Lifetime=4.2f;
    constexpr int MaxLive=72;
    using GunCycle::retained;

    struct Rack
    {
        int shells[Arsenal::Count]={};
        int model=-1;
        float last=0.f;
        // Conventional receivers release during extraction. Open actions
        // retain only spent cases, never the unfired part of a magazine.
        int fired(int id,int count)
        {
            if(!Arsenal::valid(id) || Arsenal::melee(id) || count<=0) return 0;
            const int capacity=Arsenal::get(id).magazine;
            count=FMath::Min(capacity,count);
            if(!retained(id)) return count;
            shells[id]=FMath::Min(capacity,shells[id]+count);
            return 0;
        }
        // A dawn refill, respawn or new loadout can replace spent cases
        // without opening the action. Never restore a case already ejected
        // if the player cancels a reload before seating the new rounds.
        void reconcile(int id,int ammo)
        {
            if(!retained(id)) return;
            const int capacity=Arsenal::get(id).magazine;
            shells[id]=FMath::Min(shells[id],capacity-FMath::Clamp(ammo,0,capacity));
        }
        int opened(int id,float phase)
        {
            if(model!=id) { model=id; last=0.f; }
            const bool opening=last<OpenAction && phase>=OpenAction;
            last=phase;
            if(!opening || !retained(id)) return 0;
            const int count=shells[id];
            shells[id]=0;
            return count;
        }
    };

    struct Sample
    {
        FVector location=FVector::ZeroVector;
        FQuat rotation=FQuat::Identity;
        int bounces=0;
        bool settled=false;
    };

    struct Impact
    {
        FVector location=FVector::ZeroVector;
        Collision::Material material{};
        float gain=0.f, scrape=0.f;
        double time=0.;
    };

    struct Motion
    {
        static constexpr int32 Hz=120;
        Sample pose, previous;
        FVector velocity=FVector::ZeroVector, omega=FVector::ZeroVector;
        double lastSound=-1.;
        int32 ticks=-1, taps=0, supportMask=0, quiet=0;
        bool sliding=false;
        Collision::Material support{};

        // Give displays above 120 Hz two bracketing poses. An impact or
        // support change must be seen immediately, without a second solve.
        Sample display(double elapsed) const
        {
            if(ticks<1 || pose.settled || previous.settled || previous.bounces!=pose.bounces)
                return pose;
            const double alpha=FMath::Clamp(elapsed*Hz-ticks,0.,1.);
            Sample sample=pose;
            sample.location=FMath::Lerp(previous.location,pose.location,alpha);
            sample.rotation=FQuat::Slerp(previous.rotation,pose.rotation,alpha).GetNormalized();
            return sample;
        }
    };

    struct Case
    {
        int32 id=0, chamber=0;
        FVector port=FVector::ZeroVector, speed=FVector::ZeroVector;
        FQuat start=FQuat::Identity;
        float age=0.f, spin=0, yaw=0, radius=.53f, length=4.2f;
        bool landed=false, attached=true;
        Motion motion;

        void clearRelease(const Match& world,const FVector& eye);
        const Sample& advance(const Match& world,double elapsed,Impact& sound);

        // Use the rig's initial shot age. A single replicated frame can
        // carry several completed automatic cycles; space the older cases
        // by cadence rather than ejecting the whole batch in a single clump.
        void synchronize(float frameDelta,int32 newer,float interval)
        {
            if(retained(id)) attached=false;
            else age+=GunCycle::firstFrame(frameDelta)+FMath::Max(0,newer)*interval;
        }

        void tickAge(float dt)
        {
            age+=attached ? GunCycle::frameStep(dt) : FMath::Max(0.f,dt);
        }

        static Case launch(int32 weapon,int32 chamberNo,uint32 serial,int32 heavy,
                           const FTransform& socket,const FVector& carry)
        {
            Case result;
            result.id=weapon;
            result.chamber=chamberNo;
            const bool hull=weapon>=6 && weapon<=8;
            const bool small=weapon>=3 && !hull;
            result.length=hull?5.7f:small?2.12f:heavy?5.08f:4.25f;
            result.radius=hull?.96f:small?.47f:heavy?.61f:.53f;
            // Local sequence only. Do not draw from the world's seeded RNG.
            FRandomStream rng(int32(serial*7459u+uint32(weapon)*83u+uint32(chamberNo)*1229u));
            const bool tip=retained(weapon);
            const FVector eject=tip ?
                FVector(rng.FRandRange(-96.f,-70.f),rng.FRandRange(-39.f,49.f),rng.FRandRange(-72.f,-23.f)) :
                FVector(rng.FRandRange(-58.f,-34.f),rng.FRandRange(169.f,224.f),rng.FRandRange(82.f,119.f));
            result.port=socket.GetLocation();
            result.speed=socket.TransformVectorNoScale(eject)+carry.GetClampedToMaxSize(770.);
            result.start=socket.GetRotation();
            result.spin=rng.FRandRange(12.f,25.f)*(tip ? -.61f:1.f);
            result.yaw=rng.FRandRange(-180.f,180.f);
            result.age=-GunCycle::timing(weapon).eject;
            return result;
        }

#if WITH_DEV_AUTOMATION_TESTS
        // Closed-form flat-floor benchmark for the contact solver.
        double touchdown() const
        {
            const double h=FMath::Max(0.,port.Z-Floor-radius);
            return (speed.Z+FMath::Sqrt(speed.Z*speed.Z+2.*Gravity*h))/Gravity;
        }
        double restitution() const { return id>=6 && id<=8 ? .21 : .31; }
        double bounceDuration() const
        {
            return 2.*(Gravity*touchdown()-speed.Z)*restitution()/Gravity;
        }
        Sample pose(double t) const
        {
            t=FMath::Max(0.,t);
            const double a=touchdown();
            const double b=bounceDuration(),c=b*restitution();
            const double dt=t-a;
            const double roll=FMath::Max(0.,dt-b-c);
            Sample out;
            out.bounces=dt<0 ? 0 : dt<b ? 1 : dt<b+c ? 2 : 3;
            out.settled=out.bounces==3 && roll>=.42;
            const double horizontal=FMath::Min(t,a)+.55*FMath::Clamp(dt,0.,b)+
                .26*FMath::Clamp(dt-b,0.,c)+.11*.08*(1.-FMath::Exp(-FMath::Min(.42,roll)/.08));
            out.location=port+horizontal*FVector(speed.X,speed.Y,0.);
            const double top=Floor+radius;
            if(t<a) out.location.Z=port.Z+speed.Z*t-.5*Gravity*t*t;
            else if(dt<b) out.location.Z=top+.5*Gravity*dt*(b-dt);
            else if(dt<b+c) out.location.Z=top+.5*Gravity*(dt-b)*(b+c-dt);
            else out.location.Z=top;
            const FQuat airborne=start*FQuat(FVector::RightVector,spin*t)*
                FQuat(FVector::UpVector,spin*t*.43);
            const double blend=FMath::SmoothStep(-.05,FMath::Max(.02,b+c),dt);
            const FQuat flat=FRotator(0,yaw,0).Quaternion()*FQuat(FVector::ForwardVector,
                (1.-FMath::Exp(-9.*FMath::Min(roll,.42)))*.8);
            out.rotation=FQuat::Slerp(airborne,flat,blend);
            // Bound the *end* of a tumbling cylinder at contact, not only its centre.
            const double vertical=FMath::Abs(out.rotation.GetAxisX().Z);
            out.location.Z=FMath::Max(out.location.Z,Floor+.5*length*vertical+
                radius*FMath::Sqrt(FMath::Max(0.,1.-vertical*vertical)));
            return out;
        }
#endif
    };
}
