#pragma once

#include "CoreMinimal.h"
#include "GunCycle.h"

// Camera-local centimetres and degrees. This describes the weight carried
// in the hands, independently of the view, aim ray and rate of fire.
namespace Watch::FirearmMotion
{
    struct Carry
    {
        float Forward,Side,Up;
        float Pitch,Yaw,Roll;
        float Swing;
    };

    inline constexpr Carry carry(int Id)
    {
        // A short two-handed grip stays under the eye. A long barrel has
        // to cross the chest, with less movement at each foot plant.
        switch (Id)
        {
        case 1: return {14.2f,-1.1f,3.95f, -2.15f,-42.f,-22.f,.72f};
        case 2: return {13.4f,-1.6f,4.55f, -3.2f,-38.f,-20.f,.81f};
        case 3: case 4: return {5.8f,-3.f,6.4f, -8.2f,-25.f,-8.f,.55f};
        case 5: return {7.4f,-2.7f,6.1f, -6.6f,-28.f,-11.f,.59f};
        case 6: case 7: case 8: return {15.8f,-.8f,3.1f, -3.4f,-43.5f,-18.5f,.69f};
        case 9: case 10: case 11: return {10.7f,-2.1f,4.3f, -4.5f,-34.f,-15.f,.84f};
        default: return {14.5f,-.9f,5.24f, -1.25f,-40.f,-26.f,1.f};
        }
    }

    struct Impulse
    {
        float Thrust, Rise, Rest;   // times to peak and full recovery
        float Travel, Pitch, Roll;  // response to a unit impulse
        float Counter;             // wrist correction during recovery
    };

    inline constexpr Impulse profile(int Id)
    {
        switch (Id)
        {
        case 1: return {.022f,.034f,.310f, 3.6f,3.6f,1.36f,.13f};
        case 2: return {.016f,.029f,.230f, 3.1f,3.9f,1.68f,.15f};
        case 3: case 4: return {.013f,.026f,.178f, 2.4f,7.7f,2.3f,.21f};
        case 5: return {.018f,.032f,.261f, 2.75f,6.65f,2.56f,.19f};
        case 6: case 7: case 8: return {.027f,.044f,.340f, 3.55f,4.1f,1.08f,.16f};
        case 9: case 10: case 11: return {.011f,.021f,.143f, 2.75f,4.5f,1.91f,.113f};
        default: return {.029f,.029f,.212f, 3.25f,4.05f,1.85f,.135f};
        }
    }

    inline float ease(float A,float B,float Time)
    {
        const float T=FMath::Clamp((Time-A)/(B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    }

    inline float pulse(float Time,float Peak)
    {
        if (Time<=0.f) return 0.f;
        const float T=Time/Peak;
        return T*FMath::Exp(1.f-T);
    }

    // An SMG can cycle again before the shooter's shoulder settles. Keep
    // the last two tails, including a shot merged into a co-op snapshot.
    // The current action, brass and muzzle always follow the newest shot.
    struct History
    {
        int Model=INDEX_NONE;
        float Previous=1.f, Older=1.f;

        void tick(int Id,int Last,int Shots,float Age,float Dt)
        {
            const bool bSame=Id==Model;
            Model=Id;
            if (Arsenal::get(Id).family!=Arsenal::Family::SMG || !bSame || Last<0 || Shots<Last)
            {
                Previous=Older=1.f;
                return;
            }
            Previous=FMath::Min(1.f,Previous+Dt);
            Older=FMath::Min(1.f,Older+Dt);
            if (Shots==Last) return;
            const int Count=Shots-Last;
            const float Gap=Arsenal::get(Id).delay;
            const float First=GunCycle::firstFrame(Dt);
            // Two snapshots can arrive on consecutive frames after a
            // network stall. Never stack full peaks into a single frame.
            const float Since=FMath::Min(1.f,Age+Dt);
            const float Earlier=Count>2 ? 2.f*Gap+First : Count==2 ? Since:Previous;
            Previous=Count>1 ? Gap+First:FMath::Max(Since,First+.72f*Gap);
            Older=FMath::Min(1.f,FMath::Max(Earlier,Previous+.72f*Gap));
        }
    };

    struct Response
    {
        float Push=0,Climb=0,Turn=0;

        void add(const Impulse& P,float Age,int Serial,float Strength)
        {
            if (Age<0.f || Age>=P.Rest || Serial<1) return;
            // A small deterministic torque variation avoids a pendulum on
            // automatic fire. It affects only the model in the player's hand.
            constexpr float Twist[]={-.73f,.42f,.81f,-.09f,-.59f,.21f,-.37f,.68f,.05f};
            const float Tail=1.f-ease(.66f*P.Rest,P.Rest,Age);
            const float Catch=P.Counter*ease(1.6f*P.Rise,3.48f*P.Rise,Age);
            const float Back=pulse(Age,P.Thrust);
            const float Lift=pulse(Age,P.Rise);
            Push+=Strength*Tail*(Back-.58f*Catch);
            Climb+=Strength*Tail*(Lift-Catch);
            Turn+=Strength*Tail*Twist[(Serial-1)%9]*(.76f*Lift+.24f*Back);
        }
    };

    inline Response reaction(const History& State,int Shots,float Age)
    {
        const Impulse P=profile(State.Model);
        Response Motion;
        Motion.add(P,Age,Shots,1.f);
        Motion.add(P,State.Previous,Shots-1,.82f);
        Motion.add(P,State.Older,Shots-2,.65f);
        return Motion;
    }

    inline FTransform recoil(int Id,const Response& Motion,float Scale,float Aim)
    {
        const Impulse P=profile(Id);
        const float Back=Scale*(1.f-.32f*Aim);
        const float Lift=Scale*(1.f-.53f*Aim);
        // Pistols pitch about the wrist. A shouldered weapon bears against
        // the stock. Translation leads the angular response in both cases.
        const FVector Pivot=Id>=3 && Id<=5 ? FVector(37.6,16,-22.3):FVector(19,16,-14);
        const FRotator Turn(Lift*P.Pitch*Motion.Climb,.86f*Lift*Motion.Turn,-P.Roll*Lift*Motion.Turn);
        const FVector Travel(-Back*P.Travel*Motion.Push,.24f*Lift*Motion.Turn,.38f*Lift*Motion.Climb);
        return FTransform(Turn,Pivot-Turn.RotateVector(Pivot)+Travel);
    }
}
