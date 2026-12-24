#pragma once

#include "WatchCollision.h"
#include "CoreMinimal.h"

// Draw the gun in against the body alongside close cover. The front and
// rear sights stay collinear during ADS. This is exclusively a pose change.
namespace Watch
{
struct FStockClearance
{
    float pull=0, velocity=0;

    static float obstruction(const Match& state,const Player& holder,const FRotator& look,const FVector& muzzle)
    {
        return obstruction(state,holder,look,muzzle,FVector(holder.x,holder.y,holder.eyeZ())*100.);
    }

    static float obstruction(const Match& state,const Player& holder,const FRotator& look,const FVector& muzzle,
                             const FVector& eyeCm)
    {
        if(!holder.armed() || holder.melee() || holder.hp<=0) return 0;
        // Test a corridor one hand past the muzzle so that a slow approach
        // already settles into the pocket before contact. Account for a
        // lower muzzle at the hip and the extra length of a long barrel.
        const FVector Probe=look.RotateVector(muzzle+FVector(17,0,0))*.01;
        const auto Hit=Collision::sweep(state,float(eyeCm.X*.01),float(eyeCm.Y*.01),float(eyeCm.Z*.01),
            float(Probe.X),float(Probe.Y),float(Probe.Z),.054f);
        if(!Hit.hit()) return 0;
        const float Excess=float(Probe.Size())*(1.f-Hit.fraction);
        return FMath::SmoothStep(0.f,.45f,Excess);
    }

    float advance(float dt,float amount)
    {
        const float rate=amount>pull?38.f:20.f;
        dt=FMath::Clamp(dt,0.f,.15f);
        const float x=pull-amount, v=velocity+rate*x;
        const float decay=FMath::Exp(-rate*dt);
        pull=FMath::Clamp(amount+(x+dt*v)*decay,0.f,1.f);
        velocity=(velocity-dt*rate*v)*decay;
        if(pull<.0001f && amount<=0.f) pull=velocity=0.f;
        return pull;
    }

    FTransform offset(float aim,float tilt) const
    {
        const float roll=pull*(1.f-aim)*tilt;
        const FRotator Turn(1.75f*roll,-44*roll,-15*roll);
        const FVector Pivot(20,12,-16);
        // Keep the entire rig in the same rigid frame. This preserves the
        // hand-to-receiver fit when coming out from cover during a reload.
        const FVector Shift(-pull*FMath::Lerp(7.f,5.f,aim),roll*6.8f,roll*4.5f);
        return FTransform(Turn,Pivot-Turn.RotateVector(Pivot)+Shift);
    }
};
}
