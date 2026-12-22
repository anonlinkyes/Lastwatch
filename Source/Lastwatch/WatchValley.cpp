#include "WatchScene.h"
#include "CreelArt.h"
#include "JoSong.h"
#include "JoChime.h"
#include "WatchGame.h"
#include "SurvivorArt.h"
#include "TownClimate.h"
#include "TownMotion.h"
#include "SalvageRifle.h"
#include "HearthMotion.h"
#include "RoadArt.h"
#include "MailArt.h"
#include "OutpostArt.h"
#include "TownGuard.h"
#include "WaylineArt.h"
#include "ReliefCart.h"
#include "MercyArt.h"
#include "SixArt.h"
#include "LetterCache.h"
#include "LastBoot.h"
#include "LastBootArt.h"
#include "PennyArt.h"
#include "LandscapeMesh.h"
#include "Portal.h"
#include "FallOfHome.h"
#include "FerryWind.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

namespace
{
    const FVector FerryOffset(-48500,66000,0);
    FVector SiteLocation(Watch::Wild::Point Point,float Z=0)
    {
        return FVector(Point.x*100.,Point.y*100.,Z);
    }
    void Visible(USceneComponent* Item,bool bShow)
    {
        if(IsValid(Item) && Item->IsVisible()!=bShow) Item->SetVisibility(bShow,true);
    }
}

void AWatchScene::Dispose(USceneComponent* Group)
{
    if(!IsValid(Group)) return;
    TArray<USceneComponent*> Children;
    Group->GetChildrenComponents(true,Children);
    for(int32 I=Children.Num()-1;I>=0;--I)
        if(IsValid(Children[I])) Children[I]->DestroyComponent();
    Group->DestroyComponent();
}

bool AWatchScene::StageValley(unsigned Seed,bool Journey,bool Relief,float DeltaSeconds)
{
    CheckMaterials();
    const double Start=FPlatformTime::Seconds();
    const bool Changed=!RegionRoot || RegionSeed!=Seed || bRoad!=Journey || bOutpost!=Relief;
    if(Changed)
    {
        if(FApp::CanEverRender())
        {
            PrepareValley();
            Valley::Request(Terrain,Seed,Journey);
            ValleyOpacity=1.f;
            TownStart=Start;
            TownPeak=0.;
        }
        TGuardValue<bool> Defer(bQueueTown,FApp::CanEverRender());
        BuildValley(Seed,Journey,Relief);
    }
    if(!TownDrops.IsEmpty() || !TownAdds.IsEmpty()) AdvanceTown(Start);
    if(Terrain && FPlatformTime::Seconds()-Start<.002 &&
        Valley::Advance(*Terrain,this,RegionRoot,ValleyLayers)) Terrain.Reset();
    if(TerrainReady()) ValleyOpacity=FMath::Max(0.f,ValleyOpacity-FMath::Min(.033f,DeltaSeconds)*6.f);
    return Changed;
}

// Scene components belong to the game thread. Retire old leaves before their
// parents, then populate the new groups while the worker prepares terrain.
void AWatchScene::AdvanceTown(double SliceStart)
{
    while(FPlatformTime::Seconds()-SliceStart<.002)
    {
        if(!TownDrops.IsEmpty())
        {
            if(auto* Part=TownDrops.Pop(EAllowShrinking::No).Get()) Part->DestroyComponent();
        }
        else if(!TownAdds.IsEmpty())
        {
            auto Batch=TownAdds.Pop(EAllowShrinking::No);
            if(auto* Parent=Batch.Parent.Get()) AttachBatch(Parent,Batch.Key,Batch.Shadows,Batch.Instances);
        }
        else break;
    }
    const double Now=FPlatformTime::Seconds();
    TownPeak=FMath::Max(TownPeak,Now-SliceStart);
    if(TownDrops.IsEmpty() && TownAdds.IsEmpty())
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH TOWN ready seed=%u wallMs=%.2f peakSliceMs=%.2f"),
            RegionSeed,(Now-TownStart)*1000.,TownPeak*1000.);
}

void AWatchScene::BuildValley(unsigned Seed,bool bJourney,bool bRelief)
{
    RegionSeed=Seed;
    bRoad=bJourney;
    bOutpost=bRelief;
    Landmark=nullptr;
    EchoTrain.Reset();
    Delivery.Reset();
    RelaySites.Reset();
    TownAdds.Reset();
    if(bQueueTown && IsValid(RegionRoot))
    {
        // Another request can arrive during teardown. Keep its outstanding
        // removals, but never attach more geometry to an obsolete group.
        TArray<USceneComponent*> Parts;
        RegionRoot->GetChildrenComponents(true,Parts);
        TownDrops.Add(RegionRoot.Get());
        for(auto* Part:Parts) TownDrops.Add(Part);
    }
    else Dispose(RegionRoot);
    Keepsakes.Reset();
    WorkSites.Reset();
    CofferLids.Reset();
    FieldChips.Reset();
    for(int32& Stage:WorkStage) Stage=-1;
    Hearth.Reset();
    Trades.Reset();
    Market.Reset();
    Gorge.Reset();
    MailSites.Reset();
    GatePennies.Reset();
    Depot=Pump=SupplyTent=SupperSpoon=nullptr;
    PumpType=-1;
    for(auto Light:SignalLights) if(IsValid(Light)) Light->DestroyComponent();
    SignalLights.Reset();
    for(auto Light:ShopLights) if(IsValid(Light)) Light->DestroyComponent();
    ShopLights.Reset();
    Watch::Brush World;
    Watch::SurvivorArt::landscape(World,Seed);
    if (!World.pieces.empty() && Seed)
    {
        auto& Ground=World.pieces[0];
        if((Seed&3u)!=0) { Ground.x=13; Ground.sx=66; Ground.sy=32; }
        else if(bJourney) { Ground.x=-40; Ground.sx=172; }
    }
    if(!Seed) Watch::portalStonework(World);
    Watch::HearthMotion::supports(World);
    Watch::TownClimate::adapt(World,Seed);
    Watch::TownWorks::dress(World,Seed);
    if(Seed) Watch::TownGuard::entrance(World,Seed);
    if(bRelief) Watch::OutpostArt::dress(World,Seed);
    if(Seed) Watch::CreelArt::station(World,Seed);
    if(Seed && !bRelief) Watch::JoChime::service(World);
    RegionRoot=Build(GetRootComponent(),World);
    if(Watch::Wild::westStreet(Seed))
    {
        Mount(RegionRoot,WestBell,FVector(-2200,0,0));
        BuildLettering();
        // The lamp casts a warm, short spill from the glass, deliberately
        // below the roof and away from the outside face of the rear wall.
        for(int I=0;I<Watch::Market::Places;++I)
        {
            const auto& F=Watch::Market::frame(I);
            const bool Open=I>=Watch::Market::Count;
            // The hatch lamp bounces off the wooden sign over Jo. Keep
            // its spill clear of the bundles hanging under the awning.
            const bool Kitchen=I==Watch::Market::index(Watch::Market::Kitchen);
            const auto Site=Kitchen ? F.world(2.232f,.178f) :
                Open ? F.world(1.97f,1.18f) :
                I==Watch::Market::Gunsmith ? F.world(-.87f,-.58f) : F.world(-1.08f,-1.65f);
            const uint32 Dye=I==Watch::Market::Relics ? 0x86e6bf :
                I==Watch::Market::Infirmary || I==Watch::Market::Survey ? 0xffdfae :
                Open ? 0xffcc89 : 0xffae5c;
            auto* Lamp=MakeLight(FVector(Site.x*100.,Site.y*100.,198.*F.scale),Dye,326.f*F.scale);
            Lamp->SetSourceRadius(18.f);
            Lamp->SetVisibility(false);
            ShopLights.Add(Lamp);
        }
        for(int32 Id=Watch::TownMotion::Signs;Id<Watch::TownMotion::MarketCount;++Id)
        {
            Watch::Brush Assembly;
            Watch::TownMotion::market(Assembly,Id);
            auto* Part=Build(RegionRoot,Assembly,FVector::ZeroVector,0.f,false);
            Part->SetRelativeTransform(Watch::TownMotion::marketPose(Id,0.f));
            Market.Add(Part);
        }
    }
    if(Seed && !bRelief)
    {
        using namespace Watch::JoChime;
        Watch::Brush Utensil;
        spoon(Utensil);
        SupperSpoon=Build(RegionRoot,Utensil,FVector(100*PegX,100*PegY,100*PegZ),0.f,false);
    }
    for(int32 Group=0;Group<Watch::TownMotion::Count;++Group)
    {
        Watch::Brush Work;
        Watch::TownMotion::art(Work,Group);
        Trades.Add(Build(RegionRoot,Work,FVector::ZeroVector,0.f,false));
    }
    LastNight=-1;
    SetNight(0);
    if (!Seed) return;
    const auto Map=Watch::Wild::layout(Seed);
    BuildHarvest(Seed);
    const auto Add = [&](auto Make,const FVector& P,float Yaw=0)
    {
        Watch::Brush Art; Make(Art);
        return Build(RegionRoot,Art,P,Yaw);
    };
    // Each school can only be hung once, so move five stamps between
    // three hooks. Changes never rebuild a barricade or a coin mesh.
    for(int32 Lane=0;Lane<3;++Lane)
        GatePennies.Add(Add(Watch::PennyArt::hook,FVector(1000,(Lane-1)*600,0)));
    for(int32 Family=0;Family<Watch::Penny::Count;++Family)
        GatePennies.Add(Add([Family](Watch::Brush& B){Watch::PennyArt::face(B,Family);},FVector::ZeroVector));
    if (bRelief)
    {
        Watch::Brush Machine;
        Watch::OutpostArt::moving(Machine,Seed);
        Landmark=Build(RegionRoot,Machine,FVector::ZeroVector,0.f,true);
        const FVector Stop=SiteLocation(Watch::Wild::Well);
        Add(Watch::ReliefCart::wagon,Stop,-50.f);
        for(int32 Cargo=1;Cargo<=3;++Cargo)
            Delivery.Add(Add([Cargo](Watch::Brush& B){Watch::ReliefCart::load(B,Cargo);},Stop,-50.f));
    }
    else Add(Watch::SurvivorArt::well,SiteLocation(Watch::Wild::Well),-50);
    SupplyTent=Add(Watch::SurvivorArt::camp,SiteLocation(Map.camp),Map.camp.y>0 ? -90.f : 90.f);
    for(int32 I=0;I<8;++I)
    {
        const int32 Find=Watch::Letters::slot(I);
        if(Find>=0 && !bRelief)
            Add([=](Watch::Brush& B){Watch::Letters::art(B,Seed,Find);},SiteLocation(Map.decor[I]),Watch::Letters::yaw(Find));
        else if(!bRelief && I==Watch::LastBoot::RackSite)
            Add(Watch::LastBootArt::rack,SiteLocation(Map.decor[I]),-90.f);
        else if(!bRelief && I==Watch::LastBoot::BeamSite)
            Add(Watch::LastBootArt::beam,SiteLocation(Map.decor[I]),90.f);
        else Add([I](Watch::Brush& B){Watch::SurvivorArt::decor(B,I%4);},SiteLocation(Map.decor[I]),float(I*67));
    }
    for(int32 I=0;I<3;++I)
    {
        const FVector Point=SiteLocation(Map.relics[I]);
        const float Face=Point.Y>=0 ? -92.f : 92.f;
        if(bRelief)
        {
            for(int32 Lit=0;Lit<=1;++Lit)
                RelaySites.Add(Add([I,Lit](Watch::Brush& B){Watch::WaylineArt::site(B,I,Lit!=0);},Point,Face));
            continue;
        }
        Add(Watch::SurvivorArt::pedestal,Point,Face);
        Keepsakes.Add(Add([I](Watch::Brush& B){Watch::MercyArt::relic(B,I);},Point+FVector(0,0,56),Face));
    }
    for(int32 I=0;I<4;++I)
    {
        const FVector Point=SiteLocation(Watch::Wild::Stories[I]);
        if(bRelief) Add([I](Watch::Brush& B){Watch::SurvivorArt::decor(B,(I+1)%4);},Point,Point.Y>0 ? -90.f:90.f);
        else Add([I](Watch::Brush& B){Watch::MercyArt::site(B,I);},Point,Point.Y>0 ? -90.f : 90.f);
    }
    for(int32 I=0;I<Watch::HearthMotion::Count;++I)
    {
        Watch::Brush Art;
        Watch::HearthMotion::art(Art,I);
        Hearth.Add(Build(RegionRoot,Art,FVector::ZeroVector,0,I<6));
    }
    if(bJourney)
    {
        for (int32 Step=Watch::MailRun::Offered;Step<=Watch::MailRun::Pouch;++Step)
        {
            auto Site=[=](Watch::Brush& Art){ Watch::MailArt::site(Art,Seed,Step); };
            MailSites.Add(Add(Site,SiteLocation(Watch::MailRun::spot(Seed,Step)),Watch::MailRun::yaw(Seed,Step)));
        }
        MailSites.Add(Add(Watch::MailArt::horn,FVector::ZeroVector));
        Watch::Brush Trail[Watch::Road::Count];
        Watch::Road::Build(Trail,Seed);
        for(int32 I=0;I<Watch::Road::Count;++I)
            Gorge.Add(Build(RegionRoot,Trail[I],FVector::ZeroVector,0,I<=Watch::Road::Satchel));
        auto Lure=MakeLight(FVector(Watch::Road::SparkX*100,Watch::Road::center(Watch::Road::SparkX)*100,135),0x62fff2,400);
        Lure->SetIntensity(17);
        SignalLights.Add(Lure);

        Watch::Brush Crate;
        Watch::SurvivorArt::Salvage::crate(Crate,0,0,0,0);
        Crate.box(0,0,.615f,.644f,1.061f,.074f,0x7f3827);
        Crate.box(.307f,0,.43f,.04f,.917f,.351f,0xb5432d);
        for(float H:{.38f,.49f}) Crate.box(.334f,0,H,.015f,.247f,.058f,0xeeddad);
        Crate.box(0,.52f,1,.081f,.082f,2.135f,0x58372e);
        Watch::SurvivorArt::Salvage::lamp(Crate,0,.52f,1.74f);
        Depot=Build(RegionRoot,Crate,FVector(Watch::Match::CacheX*100,Watch::Match::CacheY*100,0));
        Watch::Brush Rifle;
        // The hand and its forearm are camera props, never part of the pickup.
        Watch::Woodcut::Repeater Gun{Rifle};
        Watch::SalvageRifle::Paint::stock(Gun);
        Watch::SalvageRifle::Paint::casework(Gun);
        Watch::SalvageRifle::Paint::grip(Gun);
        Watch::SalvageRifle::barrel(Rifle,0);
        Watch::SalvageRifle::bolt(Rifle);
        Watch::SalvageRifle::lever(Rifle);
        Watch::SalvageRifle::optic(Rifle,0);
        Watch::SalvageRifle::pack(Rifle);
        // Two felt-lined cradle blocks support the stock and the fore-end.
        Watch::Brush Rest;
        Rest.box(0,-.16f,.696f,.205f,.065f,.088f,0x58372e);
        Rest.box(0,.16f,.724f,.193f,.057f,.144f,0x58372e);
        Build(Depot,Rest);
        Build(Depot,Rifle,FVector(16,-43,89),90.f);
        auto CrateLamp=MakeLight(Depot->GetComponentLocation()+FVector(0,52,162),0xffb45c,450);
        CrateLamp->SetIntensity(14);
        SignalLights.Add(CrateLamp);
        auto Winch=MakeLight(FVector((Watch::Road::DuckX+1.f)*100,Watch::Road::center(Watch::Road::DuckX)*100,275),
            0xffbe69,490);
        Winch->SetIntensity(19);
        SignalLights.Add(Winch);
    }
}

void AWatchScene::UpdateValley(const Watch::Match& State)
{
    // These moving decorations cast no shadows. Skip hierarchy updates only
    // when the whole sweep is behind the eye. Absolute time brings every
    // pivot back in phase before any part can enter the view.
    const FVector Forward=ViewAngles.Vector();
    for(int I=0;I<ShopLights.Num();++I)
    {
        auto* Lamp=ShopLights[I].Get();
        const float Range=float(FVector::DistSquared(Viewpoint,Lamp->GetComponentLocation()));
        const float Fade=1.f-FMath::SmoothStep(850.f*850.f,1360.f*1360.f,Range);
        if(Lamp->IsVisible()!=(Fade>0.f)) Lamp->SetVisibility(Fade>0.f);
        if(Fade>0.f)
        {
            const float Breathing=.975f+.014f*FMath::Sin(I+State.clock*5.1f)+.011f*FMath::Sin(4.2f*I+State.clock*11.9f);
            // Rain darkens the sky above the awning. Bring up the wicks
            // instead of lifting exposure for the whole village.
            const float Wick=I==Watch::Market::Gunsmith ? 6.3f+Air.Rain*2.f :
                I==Watch::Market::index(Watch::Market::Kitchen) ? 5.f+Air.Rain*2.6f :
                I>=Watch::Market::Count ? 6.5f+Air.Rain*3.5f : 12.f;
            Lamp->SetIntensity((Wick+State.night()*3.f)*Breathing*Fade);
        }
    }
    for(int32 Id=0;Id<Market.Num();++Id)
    {
        auto* Part=Market[Id].Get();
        constexpr double Margin=185.;
        if(!bTitle && ((Part->GetComponentLocation()-Viewpoint)|Forward)<-Margin) continue;
        Part->SetRelativeTransform(Watch::TownMotion::marketPose(Id+Watch::TownMotion::Signs,bTitle ? TitleSeconds : State.clock));
    }
    for(int32 I=0;I<Trades.Num();++I)
        Trades[I]->SetRelativeTransform(Watch::TownMotion::pose(I,bTitle ? TitleSeconds : State.clock));
    if(!RegionSeed) return;
    // A personal glimpse of the school. Build only at the final discovery.
    const bool ShowEcho=!bTitle && Watch::Six::visible(State,Viewer);
    if(ShowEcho && EchoTrain.IsEmpty())
    {
        Watch::Brush Carriage,Glass,Seeds;
        Watch::Six::coach(Carriage);
        Watch::Six::signal(Glass);
        Watch::Six::pollen(Seeds);
        EchoTrain.Add(Build(RegionRoot,Carriage,FVector(6600,3000,2900),114.f,false));
        for(int I=0;I<Watch::Six::Lamps;++I)
        {
            const FVector L(100*Watch::Six::Lights[I],195,405);
            EchoTrain.Add(Build(EchoTrain[0],Glass,L,0.f,false));
        }
        EchoTrain.Add(Build(EchoTrain[0],Seeds,FVector::ZeroVector,0.f,false));
    }
    if(!EchoTrain.IsEmpty())
    {
        Visible(EchoTrain[0],ShowEcho);
        if(ShowEcho)
        {
            for(int I=0;I<Watch::Six::Lamps;++I)
            {
                auto* Glass=EchoTrain[I+1].Get();
                const float Shape=Watch::Six::pulse(State.clock,I);
                Visible(Glass,Shape>.01f);
                if(Shape>.01f)
                    Glass->SetRelativeScale3D(FVector(.38f+.62f*Shape,1.f,Shape));
            }
            EchoTrain[Watch::Six::Motes]->SetRelativeLocation(FVector(
                62.f*FMath::Sin(.26f*State.clock),0,74.f*FMath::Cos(.43f*State.clock)));
        }
    }
    UpdateHarvest(State);
    if(SupperSpoon)
    {
        namespace Song=Watch::JoSong;
        float Age=-1.f;
        for(const auto& Visitor:State.players)
        {
            if(!Visitor.active || Visitor.noticeTime<=0.f || Visitor.notice<Song::Question ||
                Visitor.notice>Song::Chorus) continue;
            const float T=FMath::Max(0.f,Song::NoticeSeconds-Visitor.noticeTime);
            if(Age<0.f || T<Age) Age=T;
        }
        SupperSpoon->SetRelativeRotation(FRotator(Watch::JoChime::turn(State.clock,Age),0,0));
    }
    if(GatePennies.Num()==3+Watch::Penny::Count)
    {
        for(int32 Lane=0;Lane<3;++Lane)
            Visible(GatePennies[Lane],State.gates[Lane]>0 && State.pennies[Lane]!=0);
        for(int32 Family=0;Family<Watch::Penny::Count;++Family)
        {
            const int32 Lane=Watch::PennyArt::position(State,Family);
            auto* Coin=GatePennies[3+Family].Get();
            Visible(Coin,Lane>=0);
            if(Lane<0) continue;
            // A spent penny turns its ferry stamp toward the village.
            const bool bSpent=Watch::Penny::spent(State.pennies[Lane]);
            const float Yaw=bSpent ? 180.f : 4.2f*FMath::Sin(State.clock*2.7f+Family);
            Coin->SetRelativeLocationAndRotation(
                FVector(1000+100*Watch::PennyArt::X,(Lane-1)*600,100*Watch::PennyArt::Z),FRotator(0,Yaw,0));
        }
    }
    const auto Camp=RegionSeed==State.seed ? State.map.camp : Watch::Wild::layout(RegionSeed).camp;
    for (int32 I=0;I<Keepsakes.Num();++I)
        Visible(Keepsakes[I],(State.relics&(1<<I))==0);
    if (bOutpost)
    {
        if (Landmark) Landmark->SetRelativeTransform(Watch::OutpostArt::pose(RegionSeed,State.clock,State.relays==Watch::Wayline::All));
        for (int32 I=0;I<RelaySites.Num();++I)
            Visible(RelaySites[I],(I&1)==((State.relays>>(I/2))&1));
        for (int32 I=0;I<Delivery.Num();++I) Visible(Delivery[I],I+1==State.choice && !State.wagon);
    }
    Visible(SupplyTent,State.choice!=2);
    for (int32 I=0;I<Hearth.Num();++I)
    {
        Visible(Hearth[I],I<8 || State.choice!=2);
        Hearth[I]->SetRelativeTransform(Watch::HearthMotion::pose(I,State.clock,Camp));
    }
    if (!bOutpost && PumpType!=State.choice)
    {
        if(Pump) {Dispose(Pump);Pump=nullptr;}
        PumpType=State.choice;
        if(PumpType>0)
        {
            Watch::Brush Work;
            Watch::MercyArt::well(Work,PumpType);
            Pump=Build(RegionRoot,Work,SiteLocation(Watch::Wild::Well),-50.f);
        }
    }
    if (bRoad && Gorge.Num()==Watch::Road::Count)
    {
        const auto& P=State.players[Viewer];
        const bool bSpark=P.onRoad() && (P.lessons&2)==0;
        const bool bCollect=P.onRoad() || P.quest==2;
        Visible(Depot,bCollect);
        Visible(Gorge[Watch::Road::Satchel],P.onRoad() && !(P.lessons&1));
        if (MailSites.Num()==5)
        {
            Visible(MailSites[0],!bOutpost && State.mail>=Watch::MailRun::Offered);
            for (int32 I=1;I<4;++I) Visible(MailSites[I],!bOutpost && State.mail==I+1);
            Visible(MailSites[4],State.mail==Watch::MailRun::Delivered);
        }
        Visible(Gorge[Watch::Road::Spark],bSpark);
        Visible(Gorge[Watch::Road::Halo],bSpark);
        Visible(Gorge[Watch::Road::Motes],bSpark);
        Visible(SignalLights[0],bSpark);
        Visible(SignalLights[1],bCollect);
        FTransform Pose[Watch::Road::Count];
        Watch::Road::Sample(State.clock,Pose);
        for(int32 I=0;I<Gorge.Num();++I) Gorge[I]->SetRelativeTransform(Pose[I]);
    }
}

void AWatchScene::Opening(UCameraComponent* Camera,float Seconds)
{
    FallOfHome::FFrame Frame;
    FallOfHome::Sample(Seconds,Frame);
    if(OpeningParts.IsEmpty())
    {
        TArray<Watch::Brush> Art; Art.SetNum(FallOfHome::Count);
        FallOfHome::Build(Art.GetData());
        for(int32 I=0;I<Art.Num();++I)
        {
            if(I>=FerryWind::First && I<=FerryWind::Last && FirePaint && Shapes.IsValidIndex(0))
            {
                // Integrate fire inside a single outward-facing box. Opaque
                // depth clips every ray, so falling beams cut through it.
                auto* Stack=NewObject<UStaticMeshComponent>(this);
                Stack->SetupAttachment(GetRootComponent());
                Stack->SetMobility(EComponentMobility::Movable);
                Stack->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Stack->SetCanEverAffectNavigation(false);
                Stack->SetGenerateOverlapEvents(false);
                Stack->SetCastShadow(false);
                Stack->SetVisibleInRayTracing(false);
                Stack->SetStaticMesh(Shapes[0]);
                Stack->SetMaterial(0,FirePaint);
                Stack->SetTranslucentSortPriority(I>=FallOfHome::Smoke0 ? -1 : 0);
                UMaterialInstanceDynamic* Layer=Stack->CreateDynamicMaterialInstance(0);
                FireLayers.Add(Layer);
                Stack->RegisterComponent();
                OpeningParts.Add(Stack);
                // Preserve the physical blackening wood at the foot.
                if(I<FallOfHome::Smoke0)
                {
                    Watch::Brush Wood;
                    for(const auto& Coal:Art[I].pieces)
                        if(!Coal.glow && Coal.kind==0) Wood.pieces.push_back(Coal);
                    if(!Wood.pieces.empty())
                    {
                        auto* Planks=Build(Stack,Wood,FVector(0,0,-44.5),0,false);
                        // The optical volume swells. Wood stays the same size.
                        Planks->SetAbsolute(false,false,true);
                    }
                }
                continue;
            }
            const bool Shadow=I<FallOfHome::Shard0 || (I>=FallOfHome::Keeper && I<=FallOfHome::Fingers);
            OpeningParts.Add(Build(GetRootComponent(),Art[I],FerryOffset,0,Shadow));
        }
        for (auto& L:Frame.Lights)
            OpeningLights.Add(MakeLight(L.Position+FerryOffset,L.Rgb,L.Radius));
    }
    for(int32 I=0;I<OpeningParts.Num();++I)
    {
        if(FireLayers.IsValidIndex(I-FerryWind::First))
        {
            const auto V=FerryWind::Sample(Frame,I);
            auto* Stack=OpeningParts[I].Get();
            const FTransform Pose=V.Pose(FerryOffset);
            Stack->SetRelativeTransform(Pose);
            const bool Kindled=V.Radius.Z>2.;
            Visible(Stack,Kindled);
            auto* Layer=FireLayers[I-FerryWind::First].Get();
            if(Kindled && Layer)
            {
                const auto RGB=[](const FVector& V3)
                {
                    return FLinearColor(float(V3.X),float(V3.Y),float(V3.Z));
                };
                Layer->SetVectorParameterValue(TEXT("StackCentre"),RGB(Pose.GetLocation()));
                Layer->SetVectorParameterValue(TEXT("HalfSpan"),RGB(V.Radius));
                Layer->SetVectorParameterValue(TEXT("ViewAxis"),RGB(Frame.View.Vector()));
                Layer->SetScalarParameterValue(TEXT("WindTime"),Seconds);
                Layer->SetScalarParameterValue(TEXT("Bank"),V.Bank);
                Layer->SetScalarParameterValue(TEXT("Soot"),V.Soot?1.f:0.f);
            }
            continue;
        }
        FTransform Pose=Frame.Pose[I];
        Pose.AddToTranslation(FerryOffset);
        if(!OpeningParts[I]->GetRelativeTransform().Equals(Pose,1.e-6))
            OpeningParts[I]->SetRelativeTransform(Pose);
    }
    for(int32 I=0;I<OpeningLights.Num();++I)
    {
        OpeningLights[I]->SetRelativeLocation(Frame.Lights[I].Position+FerryOffset);
        OpeningLights[I]->SetIntensity(Frame.Lights[I].Intensity);
    }
    Air=Watch::Weather::FState{};
    SetNight(Frame.Night);
    PaintSky(Frame.Night,Seconds,true);
    Audio.Opening(Seconds,Frame.Eye,float(Frame.View.Yaw));
    Fog->SetFogDensity(Frame.FogDensity);
    Fog->SetFogInscatteringColor(FLinearColor::FromSRGBColor(FColor(uint8(Frame.FogRgb>>16),
        uint8(Frame.FogRgb>>8),uint8(Frame.FogRgb))));
    Camera->SetWorldLocationAndRotation(FerryOffset+Frame.Eye,Frame.View);
    Camera->SetFieldOfView(Frame.Fov);
}

void AWatchScene::CloseOpening()
{
    if(OpeningParts.IsEmpty()) return;
    for(auto P:OpeningParts) Dispose(P);
    for(auto L:OpeningLights) if(IsValid(L)) L->DestroyComponent();
    FireLayers.Reset();
    OpeningLights.Reset();
    OpeningParts.Reset();
    LastNight=-1;
    SetNight(0.f);
}
