#pragma once

#include "CoreMinimal.h"
#include "Arsenal.h"

namespace Watch::BoreSmoke
{
    // Presentation time starts at the first rendered shot, independently
    // from the server tick and the frame on which the trigger arrived.
    inline constexpr float Lifetime=.344f, Fire=.032f, Light=.082f;
    inline float age(float Old,float Dt,bool Fresh)
    {
        return Fresh ? 0.f : FMath::Clamp(Old+FMath::Max(0.f,Dt),0.f,Lifetime);
    }

    inline float size(int Model,int Caliber,int Barrel)
    {
        using Family=Arsenal::Family;
        const auto Kind=Arsenal::get(Model).family;
        if(Kind==Family::Melee) return 0.f;
        const float Power=Kind==Family::Shotgun ? 1.32f :
            Kind==Family::Rifle ? (Caliber ? .91f : 1.f) : Kind==Family::SMG ? .71f : .64f;
        return Power*(Barrel==1 ? .84f : Barrel==2 ? 1.18f : 1.f);
    }
    struct FSample
    {
        FVector Centre=FVector::ZeroVector;
        FVector HalfSpan=FVector::ZeroVector;
        float Luminance=0;
        bool Visible=false;
    };

    // Radii and travel are in cm. Detached vapour slows, rises and drifts
    // downwind. Never pull the puff back onto a moving camera or muzzle.
    inline FSample sample(FVector Source,FVector Axis,float Range,float Weight,float Wind,float Age)
    {
        FSample Out;
        if(Age>=Lifetime || Weight<=0 || Range<1.f) return Out;
        const float T=FMath::Clamp(Age/Lifetime,0.f,1.f);
        const float Drift=FMath::Square(T);
        const float Travel=1.f-FMath::Exp(-7.4f*T);
        const float Side=(9.5f+8.f*T)*Weight;
        // A wall traps a thin layer of gas until it dissipates.
        const float Rear=FMath::Min(Range*.68f,Weight*(1.1f+11.f*Travel));
        const float Length=FMath::Min(FMath::Max(0.f,Range-Rear),Weight*(34.f+16.f*Travel));
        if(Length<.5f) return Out;
        const FVector Air(9.*Wind*Drift,16.*Wind*Drift,26.*Drift+8.*T);
        // Constrain even the drift component parallel to the bore, so the
        // advancing gas cannot reappear on the far side of struck cover.
        const double Forward=FMath::Clamp(Air|Axis,-double(Rear),FMath::Max(0.,double(Range-Rear-Length)));
        Out.Centre=Source+Axis*(Rear+Length*.5+Forward)+Air-Axis*(Air|Axis);
        Out.HalfSpan=FVector(Length*.5f,Side,Side*1.05);
        Out.Luminance=3.35f*Weight*FMath::Square(1.f-FMath::Clamp(Age/Light,0.f,1.f));
        Out.Visible=true;
        return Out;
    }
}
