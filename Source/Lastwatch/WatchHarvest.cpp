#include "WatchScene.h"
#include "WatchGame.h"
#include "HarvestMotion.h"
#include "Components/SceneComponent.h"

namespace
{
    FVector Station(const Watch::Wild::Layout& Map,int32 Id)
    {
        const auto P=Watch::Reclaim::spot(Map,Id);
        return FVector(P.x*100,P.y*100,0);
    }
    double Heading(const Watch::Wild::Layout& Map,int32 Id)
    {
        return Id==Watch::Reclaim::Board ? -120. : (Station(Map,Id).Y>0 ? -90.:90.);
    }
    void ShowStation(USceneComponent* Part,bool Visible)
    {
        if(Part && Part->IsVisible()!=Visible) Part->SetVisibility(Visible,true);
    }
}

void AWatchScene::BuildHarvest(unsigned Seed)
{
    using namespace Watch;
    const auto Map=Wild::layout(Seed);
    for(int32 Id=0;Id<Reclaim::Count;++Id)
    {
        for(int32 Level=0;Level<=2;++Level)
        {
            Brush Art,Panel;
            if(Id==Reclaim::Pine) HarvestArt::tree(Art,Level);
            else if(Id==Reclaim::Vein) HarvestArt::ore(Art,Level);
            else HarvestArt::hoard(Art,Level,&Panel);
            auto* Body=Build(RegionRoot,Art,Station(Map,Id),Heading(Map,Id));
            WorkSites.Add(Body);
            if(Id==Reclaim::Coffer) CofferLids.Add(Build(Body,Panel));
            ShowStation(Body,false);
        }
        if(Id==Reclaim::Coffer) continue;
        for(int32 N=0;N<HarvestMotion::Chips;++N)
        {
            Brush Chip;
            if(Id==Reclaim::Pine)
                Chip.box(0,0,0,.067f+.009f*(N%3),.013f,.022f,N%2 ? 0xd28a43:0xf2cf8a,18.f);
            else
            {
                Chip.ball(0,0,0,.059f,.047f,.032f,N%2 ? 0x705961:0x9aaeb2);
                Chip.box(.009f,0,.015f,.036f,.005f,.004f,0xff9b51,13,0,0,true);
            }
            auto* Piece=Build(RegionRoot,Chip,FVector::ZeroVector,0,false);
            ShowStation(Piece,false);
            FieldChips.Add(Piece);
        }
    }
    Brush Broken;
    HarvestArt::fallenTop(Broken);
    WorkSites.Add(Build(RegionRoot,Broken));
    Brush Desk,Pin;
    HarvestArt::board(Desk,&Pin);
    auto* Orders=Build(RegionRoot,Desk,Station(Map,Reclaim::Board),Heading(Map,Reclaim::Board));
    WorkSites.Add(Build(Orders,Pin));
}

void AWatchScene::UpdateHarvest(const Watch::Match& State)
{
    using namespace Watch;
    if(WorkSites.Num()!=11 || CofferLids.Num()!=3) return;
    const auto& Stock=State.stores;
    const auto Map=RegionSeed==State.seed?State.map:Wild::layout(RegionSeed);
    for(int32 Id=0;Id<Reclaim::Count;++Id)
    {
        const int Level=bTitle ? 0:Stock.stage[Id];
        if(WorkStage[Id]!=Level)
        {
            // A newly joined client sees the settled result. No replay
            // of a harvest that took place before the join.
            WorkTime[Id]=State.clock-(WorkStage[Id]>=0 && WorkStage[Id]+1==Level ? 0.f : 4.f);
            WorkStage[Id]=Level;
        }
        const float Age=State.clock>=WorkTime[Id]?State.clock-WorkTime[Id]:4.f;
        const bool bTree=Id==Reclaim::Pine;
        const bool bFall=bTree && Level==2 && Age<HarvestMotion::TreeEnd;
        for(int32 S=0;S<3;++S)
            ShowStation(WorkSites[Id*3+S],S==Level);
        if(Id==Reclaim::Coffer)
        {
            CofferLids[Level]->SetRelativeTransform(HarvestMotion::lid(Level,Age));
            continue;
        }
        const FVector At=Station(Map,Id);
        const FTransform Root(FRotator(0,Heading(Map,Id),0),At);
        if(bTree)
        {
            ShowStation(WorkSites[9],bFall);
            if(bFall) WorkSites[9]->SetRelativeTransform(HarvestMotion::timber(2,Age,At.Y>0?-1.f:1.f)*Root);
            if(Level==1) WorkSites[1]->SetRelativeTransform(HarvestMotion::timber(1,Age,1.f)*Root);
        }
        const bool Burst=Level>0 && Age<1.f;
        for(int32 N=0;N<HarvestMotion::Chips;++N)
        {
            auto* Part=FieldChips[Id*HarvestMotion::Chips+N].Get();
            ShowStation(Part,Burst);
            if(Burst) Part->SetRelativeTransform(HarvestMotion::chip(!bTree,N,Age)*Root);
        }
    }
    WorkSites.Last()->SetRelativeLocation(FVector(0,100*HarvestArt::orderY(Stock.order),0));
}
