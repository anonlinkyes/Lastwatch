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
        float Swing, Lag, Drop; // amplitude, elbow lag in radians, transition depth
    };

    inline constexpr Carry carry(int Id)
    {
        // A short two-handed grip stays under the eye. A long barrel has
        // to cross the chest, with less movement at each foot plant.
        switch (Id)
        {
        case 1: return {14.2f,-1.1f,3.95f, -3.15f,-42.f,-22.f,.72f,.82f,1.12f};
        case 2: return {13.4f,-1.6f,4.55f, -4.2f,-38.f,-20.f,.81f,.74f,1.f};
        case 3: case 4: return {5.8f,-3.f,6.4f, -9.2f,-25.f,-8.f,.55f,.39f,.55f};
        case 5: return {7.4f,-2.7f,6.1f, -7.6f,-28.f,-11.f,.59f,.48f,.66f};
        case 6: case 7: case 8: return {15.8f,-.8f,3.1f, -4.4f,-43.5f,-18.5f,.69f,.88f,1.18f};
        case 9: case 10: case 11: return {10.7f,-2.1f,4.3f, -5.5f,-34.f,-15.f,.84f,.55f,.8f};
        // A two-handed shaft lifts the upper wrist above the grip centre.
        // Lower the assembly as a unit so the winding hand and the head of
        // the tool clear the sightline through a full stride.
        case 12: case 14: case 15:
            return {13.f,-1.f,-4.f, -3.f,-37.f,-21.f,.86f,.61f,.76f};
        case 13:
            return {13.f,-.4f,-1.3f, -5.f,-37.f,-14.f,.79f,.61f,.76f};
        default: return {14.5f,-.9f,5.24f, -2.25f,-40.f,-26.f,1.f,.68f,1.f};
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

    // The support hand and mechanism already move relative to the receiver.
    // Transfer their load through the firing wrist before solving the arms.
    // Peaks match the visible contacts and the timed sounds in WatchAudio.
    inline void reloadWeight(int Id,float R,bool bEmpty,FVector& Shift,FRotator& Turn)
    {
        if (!(R>0.f && R<1.f) || !Arsenal::valid(Id) || Arsenal::melee(Id)) return;
        auto Beat=[R](float Start,float Peak,float End)
        {
            return ease(Start,Peak,R)*(1.f-ease(Peak,End,R));
        };
        if (Id==0)
        {
            // Preserve the side cassette's seating pressure and lever stroke.
            const float Seat=Beat(.566f,.618f,.69f);
            const float Lever=ease(.65f,.725f,R)*(1.f-ease(.733f,.806f,R));
            Shift+=FVector(-.75f*Lever,.43f*Seat,.54f*Seat-.38f*Lever);
            Turn.Pitch-=2.f*Lever;
            Turn.Roll-=1.28f*Seat;
            return;
        }

        const float Seat=Beat(.55f,.59f,.655f);
        if (GunCycle::retained(Id))
        {
            // Shells go forward into the open breech. No slide rack here.
            const float Open=Beat(.085f,.172f,.25f);
            const float Close=Beat(.735f,.838f,.906f)-.25f*Beat(.838f,.906f,.97f);
            Shift.X+=.43f*Seat;
            if (Id==5) // Cylinder swings left, then snaps back across the grip.
            {
                Shift.Y+=.66f*(Close-Open);
                Turn.Roll+=2.5f*Open-3.1f*Close;
                Turn.Yaw+=1.2f*Close-.76f*Seat;
            }
            else
            {
                // Follow the hinged barrels down and catch their weight at lock.
                const float Weight=Id==6 ? 1.f : Id==7 ? .8f : 1.12f;
                Shift.Z+=Weight*(.73f*Close-.48f*Open);
                Turn.Pitch+=Weight*(2.1f*Close-1.6f*Open-.72f*Seat);
            }
            return;
        }

        const bool Pistol=Id==3 || Id==4;
        const bool LockedBack=bEmpty && (Pistol || Id==1);
        const float Pull=LockedBack ? 0.f : Beat(.684f,.742f,.817f);
        const float Lock=Beat(.775f,.817f,.89f)-.21f*Beat(.817f,.89f,.955f);
        const float Stroke=Id==1 ? 1.2f : Pistol ? .68f : Id==2 ? .93f : .76f;
        Shift.X+=Stroke*(.56f*Lock-.93f*Pull);
        Shift.Z+=(Pistol ? .78f : .57f)*Seat-.29f*Pull;
        Turn.Pitch+=(Pistol ? 1.28f : .63f)*Seat-Stroke*(1.54f*Pull+.73f*Lock);
        Turn.Roll-=1.35f*Seat+.82f*Pull;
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
