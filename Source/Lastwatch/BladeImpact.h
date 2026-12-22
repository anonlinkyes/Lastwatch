#pragma once

#include "CoreMinimal.h"
#include "WatchCollision.h"

// Geometry for presentation only. A hit must first be reported by the match.
// Never attach another keeper's burst to an enemy merely because it is near.
namespace Watch::BladeImpact
{
    struct FContact
    {
        FVector Point=FVector::ZeroVector,Normal=FVector::ZeroVector;
        Collision::Material Surface=Collision::Material::None;
        bool bValid=false;
    };

    inline FContact enemy(const Match& World,const Player& Keeper,int32 PreviousKind,FVector PreviousOrigin)
    {
        if(!Keeper.melee() || Keeper.impact!=2 || Keeper.bladeTarget<0 || Keeper.bladeTarget>=EnemyCount)
            return {};
        const auto& Foe=World.enemies[Keeper.bladeTarget];
        const int32 Kind=Foe.alive?Foe.kind:PreviousKind;
        if(Kind<0 || Kind>2) return {};
        FVector Target=Foe.alive?FVector(Foe.x*100.,Foe.y*100.,0.):PreviousOrigin;
        const FVector Start(Keeper.x*100.,Keeper.y*100.,0.);
        const double Distance=FVector::Dist2D(Start,Target);
        if(FMath::Abs(Distance-Keeper.aimDistance*100.)>59.) return {};
        const FVector In=(Target-Start).GetSafeNormal2D();
        Target-=In*FMath::Min(Kind==2 ? 28.:17.,Distance*.28);
        const double Base=Keeper.weapon==14 ? 121. : Keeper.weapon==15 ? 112. : 103.;
        Target.Z+=Base+(Kind==2?17.:Kind==0?-3.:4.)-Keeper.crouch*24.;
        return {Target,-In,Collision::Material::None,true};
    }

    inline FContact obstacle(const Match& World,int32 Slot)
    {
        if(Slot<0 || Slot>=PlayerCount) return {};
        const auto& P=World.players[Slot];
        if(!P.active || !P.melee() || P.impact!=1 || !World.seed) return {};
        if(World.yard(Slot))
            return {FVector(Oilskin::X*100.,Oilskin::Y*100.+20,108),FVector::RightVector,Collision::Material::Cloth,true};
        const float Range=P.gear().range;
        const FVector Ray=FRotator(0,P.yaw,0).Vector();
        const FVector Across(Ray.X*Range,Ray.Y*Range,-P.z);
        const auto Surface=Collision::sweep(World,P.x,P.y,P.feet()+.775f,
            float(Across.X),float(Across.Y),float(Across.Z),.035f);
        if(!Surface.hit() || FMath::Abs(Surface.fraction*Range-P.aimDistance)>.22f) return {};
        const FVector Up(Surface.nx,Surface.ny,Surface.nz);
        const FVector From(P.x,P.y,P.feet()+.775f);
        return {(From+Across*Surface.fraction)*100.-Up*3.2,Up,Surface.material,true};
    }
}
