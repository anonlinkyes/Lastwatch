#include "WatchScene.h"
#include "PipMotion.h"
#include "WatchGame.h"
#include "LastBoot.h"

namespace
{
    // Match the flat paths, oval yard and slightly raised stone plaza.
    float PipFloorHeight(const FVector& Feet)
    {
        const float X=float(Feet.X), Y=float(Feet.Y);
        const float Plaza=1.f-PipMotion::Ease(309.f,339.f,float(Feet.Size2D()));
        const float Yard=1.f-PipMotion::Ease(.91f,1.05f,
            FMath::Square((X-134.f)/702.f)+FMath::Square(Y/910.f));
        const float Lane=FMath::Min(FMath::Abs(Y),FMath::Abs(FMath::Abs(Y)-600.f));
        const float Road=PipMotion::Ease(340.f,460.f,X)*(1.f-PipMotion::Ease(159.f,193.f,Lane));
        return FMath::Max(2.3f*Plaza,FMath::Max(1.15f*Yard,1.55f*Road));
    }
}

void AWatchScene::PosePip(const Watch::Match& State, float DeltaSeconds)
{
    namespace Rig = Watch::Pip;
    const FVector Home(430, -300, 3);
    const int32 Slot = State.fox.owner;
    const bool bBonded = Slot >= 0 && Slot < Watch::PlayerCount && State.players[Slot].active;
    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, .075f);
    const float Time = State.clock;

    // A small berth around the lamp, Mira and the crop bed. The fox shares
    // the visible world bounds but never participates in hits or collision.
    auto ClearSpot = [&State](FVector P)
    {
        auto Outside = [&](const FVector& Centre, double Radius)
        {
            const FVector Offset = P-Centre;
            if (Offset.SizeSquared() < Radius*Radius)
                P = Centre + (Offset.IsNearlyZero() ? FVector::RightVector : Offset.GetSafeNormal())*Radius;
        };
        Outside(FVector(0,0,3), 139.);
        Outside(FVector(300,-400,3), 76.);
        Outside(FVector(300,400,3), 151.);
        if (State.seed)
        {
            float X=float(P.X)*.01f, Y=float(P.Y)*.01f;
            Watch::Wild::pushOut(State.map,X,Y,.37f);
            P.X=X*100.; P.Y=Y*100.;
        }
        const bool Market=State.map.market();
        P.X=FMath::Clamp(P.X,Market?100.*State.map.west+38.:-551.,3044.);
        P.Y=FMath::Clamp(P.Y,Market?-100.*State.map.sides()+38.:-1056.,Market?100.*State.map.sides()-38.:1056.);
        return P;
    };
    if (bBonded)
    {
        const Watch::Player& Partner = State.players[Slot];
        const FVector Feet(Partner.x*100., Partner.y*100., 3);
        // Turning to admire Pip should not cause the fox to orbit the camera.
        if (PipPartner != Slot || (Feet-PipAnchor).SizeSquared() > 16.*16.)
        {
            PipAnchor = Feet;
            PipGoal=ClearSpot(Feet+FRotator(0,Partner.yaw,0).RotateVector(FVector(158,-128,0)));
            if(State.map.market() && Watch::Market::obstructed({Partner.x,Partner.y},
                {float(PipGoal.X)*.01f,float(PipGoal.Y)*.01f},.15f))
            {
                // A shoulder offset can be on the far side of a shop
                // partition. Choose the same room as the player instead.
                const FVector Side=(PipPosition-Feet).GetSafeNormal2D();
                PipGoal=ClearSpot(Feet+Side*63.);
                if(Watch::Market::obstructed({Partner.x,Partner.y},
                    {float(PipGoal.X)*.01f,float(PipGoal.Y)*.01f},.1f))PipGoal=ClearSpot(Feet);
            }
        }
        for (int32 Lane=0; Lane<3; ++Lane)
        {
            if (State.gates[Lane] <= 0 || FMath::Abs(PipGoal.Y-(Lane-1)*600.) > 265.) continue;
            if ((PipGoal.X-1000.)*(Feet.X-1000.) <= 0 || FMath::Abs(PipGoal.X-1000.) < 85.)
                PipGoal.X = Feet.X < 1000. ? 915. : 1085.;
        }
    }
    else
    {
        PipGoal = Home;
        if (PipPartner != INDEX_NONE)
        {
            PipPosition = Home;
            PipGait = {};
        }
    }
    PipPartner = bBonded ? Slot : INDEX_NONE;
    const double Warp=State.map.market() && PipPartner!=INDEX_NONE ? 3400.:900.;
    if ((PipGoal-PipPosition).SizeSquared() > Warp*Warp)
    {
        PipPosition = PipGoal;
        PipGait = {};
        PipTrail={};
    }

    // Choose a gap between barricades if the owner crossed to the far side.
    FVector Waypoint = PipGoal;
    for (int32 Lane=0; Lane<3; ++Lane)
    {
        if (State.gates[Lane] <= 0 || (PipGoal.X-1000.)*(PipPosition.X-1000.) >= 0) continue;
        const double Centre = (Lane-1)*600.;
        const double AtGate = FMath::Lerp(PipPosition.Y,PipGoal.Y,
            (1000.-PipPosition.X)/(PipGoal.X-PipPosition.X));
        if (FMath::Abs(AtGate-Centre) >= 262.) continue;
        Waypoint = FVector(1000., Centre+(AtGate<Centre ? -296. : 296.), 3);
        break;
    }

    if(State.map.market() && bBonded)
    {
        const auto Via=Watch::Market::Route::guide(PipTrail,
            {float(.01*PipPosition.X),float(.01*PipPosition.Y)},
            {float(.01*Waypoint.X),float(.01*Waypoint.Y)},Dt);
        Waypoint=FVector(100.*Via.x,100.*Via.y,3.);
    }

    // During daylight glance at a nearby visitor. At night keep watch
    // down the approaches and track the nearest moving threat.
    const bool bGuard=State.phase==Watch::Phase::Night;
    FVector Focus=bBonded ? PipAnchor : PipPosition+FVector(-230,135,0);
    bool bNearby=false;
    if (bGuard)
    {
        Focus=PipPosition+FVector(1000,0,0);
        double Closest=2200.*2200.;
        for (const Watch::Enemy& Foe : State.enemies)
        {
            if (!Foe.alive) continue;
            const FVector Target(Foe.x*100.,Foe.y*100.,3);
            const double Range=(Target-PipPosition).SizeSquared();
            if (Range>=Closest) continue;
            Focus=Target;
            Closest=Range;
        }
    }
    else
    {
        double Closest=bBonded ? 145.*145. : 500.*500.;
        for (const Watch::Player& Visitor : State.players)
        {
            if (!Visitor.active || Visitor.down>0) continue;
            const FVector Target(Visitor.x*100.,Visitor.y*100.,3);
            const double Range=(Target-PipPosition).SizeSquared();
            if (Range>=Closest) continue;
            Focus=Target;
            bNearby=Range<145.*145.;
            Closest=Range;
        }
    }

    bool bTrail=false;
    if(!bGuard && bBonded && Watch::LastBoot::trained(State) &&
       Watch::LastBoot::local(State,State.players[Slot]))
    {
        const int Journal=State.players[Slot].boot;
        for(int Id : {Watch::LastBoot::RackSite,Watch::LastBoot::BeamSite})
        {
            const int Found=Id==Watch::LastBoot::RackSite ? Watch::LastBoot::Patterns:Watch::LastBoot::Beam;
            if(Watch::LastBoot::seen(Journal,Found)) continue;
            const auto& Hint=State.map.decor[Id];
            const FVector To(Hint.x*100.,Hint.y*100.,3.);
            if((To-PipPosition).SizeSquared2D()>315.*315.) continue;
            // The visitor keeps control of the trail. Only head, ears and
            // muzzle investigate the scent, never the path or objective.
            Focus=To;
            bTrail=true;
            break;
        }
    }
    const FVector Before=PipPosition;
    const FVector Offset=Waypoint-Before;
    const float Gap=float(Offset.Size());
    const float Facing=float((Focus-PipPosition).Rotation().Yaw);
    const float Heading=Gap>9.f ? float(Offset.Rotation().Yaw) : Facing;
    const float Difference=FMath::FindDeltaAngleDegrees(PipYaw,Heading);
    const bool bTurn=Gap>9.f || FMath::Abs(Difference)>48.f;
    const float OldYaw=PipYaw;
    if (bTurn)
        PipYaw=FMath::FixedTurn(PipYaw,Heading,
            Dt*(Gap>9.f ? 475.f : 139.f)*(1.f-.93f*(PipGait.Sit+PipGait.Lie)));
    if (Gap>.45f)
    {
        // Stand and turn before committing to the first stride. Coasting
        // slows a close approach without making the final step overshoot.
        const float Ready=1.f-.93f*(PipGait.Sit+PipGait.Lie);
        const float Forward=Gap>9.f ? 1.f-.94f*PipMotion::Ease(30.f,103.f,FMath::Abs(Difference)) : 1.f;
        const float Speed=FMath::Min3(672.f,Gap*6.f,PipGait.Speed+142.f)*Ready*Forward;
        const FVector Stride=Offset.GetSafeNormal()*FMath::Min(Gap,Speed*Dt);
        const int32 Steps=FMath::Max(1,FMath::CeilToInt(Stride.Size()*.07143));
        for(int32 I=0;I<Steps;++I)PipPosition=ClearSpot(PipPosition+Stride/double(Steps));
    }
    const float Travel=float((PipPosition-Before).Size());
    const float Look=FMath::FindDeltaAngleDegrees(PipYaw,Gap>9.f ? Heading : Facing);
    FTransform Bones[Rig::Count];
    PipMotion::Update(PipGait,Dt,Time,Travel,bGuard,bBonded,Look,bNearby || Gap>9.f || bTurn,Bones,
                      FMath::FindDeltaAngleDegrees(OldYaw,PipYaw),bTrail);
    const auto Ground=State.map.market()?Watch::Market::support(float(.01*PipPosition.X),float(.01*PipPosition.Y)).ground:0.f;
    const auto FloorZ=FMath::Max(Ground*100.f,PipFloorHeight(PipPosition));
    const FTransform Floor(FRotator(0,PipYaw,0),FVector(PipPosition.X,PipPosition.Y,FloorZ));
    if(AnimateFox(Floor,Time,Travel,FMath::FindDeltaAngleDegrees(OldYaw,PipYaw),bBonded,State.fox.bell))return;
    for (FTransform& Bone : Bones) Bone=Bone*Floor;
    for (const FBodyPart& Part : PipParts)
        if (Part.Joint != Rig::Bell || State.fox.bell)
            Poses[Part.Slot].Add(Part.Rest*Bones[Part.Joint]);
}
