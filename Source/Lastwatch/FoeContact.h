#pragma once

#include "FoeMotion.h"
#include "WatchCollision.h"

namespace FoeMotion
{
// The attack timer, engagement flag and facing already travel to every
// player. Resolve a visual target only, without re-running AI or damage.
inline FAim Focus(const Watch::Match& World,const Watch::Enemy& E,const FTransform& Root)
{
    FAim Out;
    if (!E.alive) return Out;
    using Watch::Collision::sweep;
    const float Gap=FMath::Abs(E.x-10.f);
    const int32 Lane=FMath::Clamp(FMath::RoundToInt(E.y/6.f)+1,0,2);
    const float Middle=(Lane-1)*6.f;
    const float Across=FMath::Abs(E.y-Middle);
    if (Gap<1.65f && Across<3.f)
    {
        // Outside of the upright posts lies a permanent stone sill, even
        // where boards have not been built or have just splintered away.
        const auto Floor=sweep(World,10.36f,Middle,.21f,0,0,-.25f);
        if (Floor.hit() && Floor.material==Watch::Collision::Material::Stone)
            Out.Apron=FVector(1000.,Middle*100.,21.-25.*Floor.fraction);
    }
    if (World.seed && !E.engaged) return Out;
    const FVector Forward=FRotator(0,E.yaw,0).Vector();
    const bool bGate=Gap<=1.23f && Across<2.54f && World.gates[Lane]>0 &&
        (!World.seed || (10.f-E.x)*Forward.X>Gap*.95);
    const Watch::Player* Target=nullptr;
    double Best=E.kind==2 ? 2.72 : 1.57;
    for (const auto& P : World.players)
    {
        if (!P.active || P.hp<=0) continue;
        const FVector To(P.x-E.x,P.y-E.y,0);
        const double Reach=To.Size2D();
        if (Reach>Best || (World.seed && FVector::DotProduct(Forward,To)<.94*Reach)) continue;
        if (bGate && (!World.seed || (P.x-10.f)*(E.x-10.f)<=0.f)) continue;
        // Facing a keeper on the same side of the gate takes priority.
        Best=Reach;
        Target=&P;
    }
    if (Target)
    {
        const FVector At(Target->x*100.,Target->y*100.,Target->feet()*100.);
        const FVector In=(At-Root.GetLocation()).GetSafeNormal2D();
        Out.Point=At-In*FMath::Min(25.,Best*42.)+
            FVector(0,0,100.*(Target->eyeZ()-Target->feet())*.72);
        Out.bTarget=true;
        return Out;
    }
    if (bGate)
    {
        const float Y=FMath::Clamp(E.y,Middle-2.22f,Middle+2.22f);
        // The cap lies on the inner face. Continue past the centreline
        // so the ray still reaches it between the projecting timber studs.
        const float Run=(10.f-E.x)+(E.x>10.f ? -.4f : .4f);
        const auto Hit=sweep(World,E.x,Y,.772f,Run,0,0);
        if (Hit.hit())
        {
            Out.Point=FVector(100.*(E.x+Run*Hit.fraction),100.*Y,77.2);
            Out.Material=int32(Hit.material);
            Out.bTarget=true;
        }
    }
    else if (E.x*E.x+E.y*E.y<1.54f*1.54f)
    {
        const float Height=E.kind==2 ? 1.78f : 1.24f;
        const auto Hit=sweep(World,E.x,E.y,Height,-E.x,-E.y,0);
        if (Hit.hit())
        {
            Out.Point=FVector(E.x*100.,E.y*100.,0)*(1.-Hit.fraction)+FVector(0,0,100.*Height);
            Out.Material=int32(Hit.material);
            Out.bTarget=true;
        }
    }
    return Out;
}
}
