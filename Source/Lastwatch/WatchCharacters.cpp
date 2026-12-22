#include "WatchScene.h"
#include "SixTicketStory.h"
#include "SixTicket.h"
#include "WatchGame.h"
#include "WatchTeamKit.h"
#include "TownLife.h"

void AWatchScene::PosePeople(const Watch::Match& State,float DeltaSeconds)
{
    Watch::Portrait::Cue Cue;
    const auto& Keeper=State.players[Viewer];
    const auto Line=bTitle ? Watch::Speech{} : Watch::dialogue(Keeper,State.day);
    Cue.LookPitch=float((Viewpoint-FVector(300,-400,163.2)).Rotation().Pitch);
    if(Line.actor!=Watch::Speaker::Nobody)
    {
        switch(Line.actor)
        {
        case Watch::Speaker::Ada: Cue.Speaker=Watch::TownLife::Ada; break;
        case Watch::Speaker::Jo: Cue.Speaker=Watch::TownLife::Jo; break;
        case Watch::Speaker::Bram: Cue.Speaker=Watch::TownLife::Bram; break;
        default: Cue.Speaker=-1;
        }
        switch(Line.tone)
        {
        case Watch::Delivery::Warm: Cue.Tone=Watch::Portrait::Mood::Warm; break;
        case Watch::Delivery::Worried: Cue.Tone=Watch::Portrait::Mood::Worried; break;
        case Watch::Delivery::Resolve: Cue.Tone=Watch::Portrait::Mood::Resolve; break;
        default: break;
        }
        const float Age=Line.seconds-Keeper.noticeTime;
        Cue.Speech=FMath::SmoothStep(.05f,.32f,Age)*FMath::SmoothStep(.6f,1.7f,Keeper.noticeTime);
    }
    if(Viewpoint.X<6200.)
    {
        Watch::TownLife::Frame Work;
        const auto Camp=RegionSeed==State.seed ? State.map.camp : Watch::Wild::layout(RegionSeed).camp;
        Watch::TownLife::sample(Work,Camp,RegionSeed!=0,State.choice,bTitle ? 0.f : State.night(),
                                bTitle ? TitleSeconds : State.clock,Viewpoint,Cue);
        namespace Shop=Watch::TownLife;
        bool Skin[Shop::Workers]={};
        for(int32 I=0;I<Shop::Workers;++I)
        {
            const int32 Anchor=Shop::first(I)+Shop::Legs;
            if(!Work.Show[Anchor] || !CastMeshes.IsValidIndex(5+I) || !CastMeshes[5+I])continue;
            KeepWork(I,5+I,Work.Poses[Anchor],bTitle ? TitleSeconds:State.clock,Cue.Speaker==I?Cue.Speech:0.f);
            Skin[I]=true;
        }
        for(const auto& Part:Townspeople)
        {
            if(!Work.Show[Part.Joint])continue;
            if(Part.Joint<Shop::FishSign && Skin[Part.Joint/Shop::Bones])continue;
            if((Part.Joint==Shop::WillowThigh || Part.Joint==Shop::WillowShank) && Skin[Shop::Bram])continue;
            Poses[Part.Slot].Add(Part.Rest*Work.Poses[Part.Joint]);
        }
    }
    namespace Rig = Watch::Villager;
    for(int32 I=0; I<=Watch::PlayerCount; ++I)
    {
        const bool bArmed=I<Watch::PlayerCount;
        const auto& P=State.players[bArmed ? I : Viewer];
        auto& Avatar=Defenders[I];
        if(bArmed && (Viewer==I || !P.active || P.hp<=0 || bTitle))
        {
            Avatar.bSeen=false;
            Avatar.Charm.release();
            continue;
        }
        const FVector Goal=bArmed ? FVector(100*P.x,100*P.y,100*P.feet()) : FVector(300,-400,0);
        const FVector Old=Avatar.Position;
        const bool bSnap=!Avatar.bSeen || FVector::DistSquared(Old,Goal)>150.*150.;
        const float Yaw=bArmed ? P.yaw : 121.f;
        if(bSnap)
        {
            Avatar.Gait={};
            Avatar.Charm.release();
            Avatar.Position=Goal;
            Avatar.Yaw=Yaw;
            Avatar.bSeen=true;
        }
        else
        {
            Avatar.Position=FMath::VInterpTo(Old,Goal,DeltaSeconds,23.f);
            Avatar.Yaw+=FMath::FindDeltaAngleDegrees(Avatar.Yaw,Yaw)*(1.f-FMath::Exp(-27.f*DeltaSeconds));
        }
        const FVector Moved=bSnap ? FVector::ZeroVector : Avatar.Position-Old;
        const float Travel=float(Moved.Size2D());
        const float Direction=Travel>.001f ? FMath::FindDeltaAngleDegrees(Avatar.Yaw,float(Moved.Rotation().Yaw)) :
            Avatar.Gait.TravelYaw;
        const FVector ToWatcher=Viewpoint-Goal;
        const float Look=FMath::FindDeltaAngleDegrees(Avatar.Yaw,float(ToWatcher.Rotation().Yaw));
        const float Loading=bArmed && P.reload>0.f ? 1.f-P.reload/P.reloadSeconds() : -1.f;
        const int32 Variant=bArmed ? I%Rig::AppearanceCount : 0;
        FTransform Joints[Rig::Count];
        Rig::Update(Avatar.Gait,bArmed,DeltaSeconds,bTitle ? TitleSeconds : State.clock,Travel,
            bArmed ? P.crouch : 0.f,bArmed && P.z>.01f,Direction,bArmed ? P.pitch : 0.f,
            bArmed ? P.shots : 0,Loading,!bTitle && !bArmed && ToWatcher.SizeSquared2D()<440.*440.,
            Look,Joints,bArmed && P.aiming,bArmed && P.sprinting,bArmed ? P.hurt : 0.f,Variant,Cue);
        if(bArmed) Watch::TeamKit::pose(P,Avatar.Gait,State.clock,Joints);
        const FTransform Root(FRotator(0,Avatar.Yaw,0),Avatar.Position);
        const bool bModel=AnimateDefender(I,bArmed?1+Variant:0,P,Root,bTitle?TitleSeconds:State.clock,
            Travel,DeltaSeconds,Loading,Joints);
        for(auto& Bone:Joints) Bone*=Root;
        for(const auto& Part:People[bArmed?1+Variant:0])
        {
            if(bModel && Part.Joint!=Rig::Muzzle)continue;
            if(Part.Joint==Rig::Muzzle && (Avatar.Gait.ShotAge>.065f || P.melee() || !P.armed())) continue;
            Poses[Part.Slot].Add(Part.Rest*Joints[Part.Joint]);
        }
        if(bArmed && P.armed() && Watch::SixTicket::equipped(State,I))
        {
            const auto& Mount=Joints[Rig::Gun];
            const auto Pin=Watch::SixTicket::hinge(true);
            const FTransform Tag[2]={FTransform(Pin)*Mount,Avatar.Charm.swing(Mount,Pin,DeltaSeconds)*Mount};
            for(const auto& Part:TeamTicket)
                Poses[Part.Slot].Add(Part.Rest*Tag[Part.Joint]);
        }
        else Avatar.Charm.release();
        if(bArmed && P.armed() && Watch::Arsenal::valid(P.weapon))
            for(const auto& Part:TeamKits[P.weapon])
            {
                const int32 Joint=Watch::TeamKit::joint(Part.Joint,P);
                if(Joint!=INDEX_NONE) Poses[Part.Slot].Add(Part.Rest*Joints[Joint]);
            }
    }
}

void AWatchScene::DropFoe(int32 Index,const Watch::Match& State)
{
    auto& Old=Living[Index];
    // Use the last full pose, including any limp, as the first pose of the fall.
    // The live slot is then free for the next visitor, even during the tumble.
    if(State.phase==Watch::Phase::Night || State.phase==Watch::Phase::Won ||
       (State.phase==Watch::Phase::Day && State.night()>.7f))
    {
        float Least=225.f*225.f;
        const FVector At=Old.Frame.GetLocation();
        for(const auto& P:State.players)
        {
            if(!P.active || P.hit<=0) continue;
            const FVector Foot(P.x*100,P.y*100,0);
            const FVector End=Foot+FRotator(0,P.yaw,0).Vector()*100.*(P.castLock>0?P.castDistance:P.aimDistance);
            const float D=float(FVector::DistSquared2D(End,At));
            if(D<Least)
            {
                Least=D;
                Old.Impulse=Old.Frame.InverseTransformVectorNoScale(At-Foot);
            }
        }
        SaveLastPose(Index);
        Fallen.Add(Old);
        Old.LastPose.Reset();
    }
    Old.Kind=INDEX_NONE;
    Old.Impulse=FVector::ZeroVector;
}

void AWatchScene::AnimateFalls(float DeltaSeconds)
{
    // Keep the settled body until its lower edge has returned through the seam.
    constexpr float StartSink=FoeMotion::FallDuration+.35f;
    constexpr float End=StartSink+.81f;
    for(int32 I=Fallen.Num()-1;I>=0;--I)
    {
        auto& Pose=Fallen[I];
        Pose.Age+=DeltaSeconds;
        if(Pose.Age>=End)
        {
            Fallen.RemoveAtSwap(I,1,EAllowShrinking::No);
            continue;
        }
        if(AnimateRemains(I,FMath::SmoothStep(StartSink,End,Pose.Age)))continue;
        FTransform Bones[FoeMotion::JointCount];
        for(int32 J=0;J<FoeMotion::JointCount;++J) Bones[J]=Pose.Rest[J];
        FoeMotion::Fall(Pose.Age,Pose.Kind,Pose.Id,Bones,Pose.Impulse);
        FTransform Floor=Pose.Frame;
        const float T=FMath::SmoothStep(StartSink,End,Pose.Age);
        Floor.AddToTranslation(FVector(0,0,-T*174));
        for(auto& Bone:Bones) Bone*=Floor;
        for(const auto& Part:Bodies[Pose.Kind]) Poses[Part.Slot].Add(Part.Rest*Bones[Part.Joint]);
    }
}

void AWatchScene::Drift(float DeltaSeconds)
{
    Watch::Weather::weather([&](int32 I,const FTransform& Pose)
        { Poses[WeatherSlots[I]].Add(Pose); },Air,Viewpoint,ViewAngles);
}
