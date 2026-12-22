#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchPacket.h"
#include "../../HarvestMotion.h"
#include "FoleyScenarios.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WorkTrial
{
    using namespace Watch;

    void At(Match& M,int Id,int Slot=0,float Range=1.48f)
    {
        auto& P=M.players[Slot];
        const auto Target=Reclaim::spot(M.map,Id);
        const float Side=Target.y>0?1.f:-1.f;
        P.x=Target.x; P.y=Target.y-Range*Side; P.yaw=Side*90.f;
    }
    void Wait(Match& M,int Frames=60)
    {
        for(int I=0;I<Frames;++I) M.tick(1.f/60);
    }
    bool Replica(const Match& M)
    {
        Match Out;
        const auto Bytes=encode(M);
        return decode(Bytes.data(),int(Bytes.size()),Out) &&
            Out.stores.pack()==M.stores.pack() && Out.wood==M.wood;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWorksites,"Lastwatch.Gameplay.Harvest.SitesAndOrders",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWorksites::RunTest(const FString&)
{
    using namespace WorkTrial;
    Watch::Match M;
    M.join(0);
    for(unsigned Seed=1;Seed<=4096;++Seed)
    {
        M.begin(Seed,false);
        const auto Letter=M.map.decor[7];
        float ApproachX=Letter.x, ApproachY=Letter.y-1.f;
        Wild::pushOut(M.map,ApproachX,ApproachY);
        if(Wild::Detail::length2(ApproachX-Letter.x,ApproachY-Letter.y+1.f)>.00001f)
        {
            AddError(FString::Printf(TEXT("The coffer blocked the envelope in seed %u"),Seed));
            return false;
        }
        for(int Site=0;Site<=Reclaim::Board;++Site)
        {
            At(M,Site);
            auto& P=M.players[0];
            float X=P.x,Y=P.y;
            Wild::pushOut(M.map,X,Y);
            if(M.worksite(0)!=Site || Wild::Detail::length2(X-P.x,Y-P.y)>.00001f)
            {
                AddError(FString::Printf(TEXT("Approach blocked at seed %u site %d"),Seed,Site));
                return false;
            }
        }
    }
    M.begin(1048,false); M.join(1);
    auto& P=M.players[0];
    At(M,Reclaim::Pine);
    M.use(0);
    TestTrue(TEXT("The rifle cannot fell a tree"),P.shots==0 && M.stores.stage[0]==0);
    M.swap(0); Wait(M);
    TestTrue(TEXT("Bring the wood axe"),P.weapon==Reclaim::Tool);
    M.fire(0,-P.yaw,0); Wait(M);
    TestEqual(TEXT("Need to face the trunk"),M.stores.stage[0],0);
    M.use(0);
    Wait(M,6);
    TestEqual(TEXT("Windup is not contact"),M.stores.stage[0],0);
    P.x-=3;
    Wait(M);
    TestEqual(TEXT("Stepping away cancels work"),M.stores.stage[0],0);
    At(M,Reclaim::Pine); M.use(0); Wait(M);
    TestTrue(TEXT("The first cut leaves the pine standing"),M.stores.stage[0]==1 && M.wood==2 && Replica(M));
    TestTrue(TEXT("Attack binding cuts too"),M.fire(0,P.yaw,-18));
    Wait(M); M.use(0); Wait(M);
    TestTrue(TEXT("Stump cannot be farmed again"),M.stores.stage[0]==2 && M.wood==5 && Replica(M));
    At(M,Reclaim::Vein);
    TestTrue(TEXT("Turn to use the reverse pick"),M.pickReady(0));
    M.use(0); Wait(M);
    M.use(0); Wait(M);
    TestTrue(TEXT("Two iron for the watch"),M.stores.iron==2 && M.stores.stage[1]==2 && Replica(M));
    At(M,Reclaim::Coffer); At(M,Reclaim::Coffer,1);
    M.use(1);
    TestTrue(TEXT("Pry breaks the seal before collecting"),M.stores.stage[2]==1 && M.stores.iron==2 && Replica(M));
    M.use(0); M.use(1);
    TestTrue(TEXT("Both receive charges exactly once"),M.players[1].charges==4 && P.charges==4 && M.stores.iron==3);
    TestTrue(TEXT("Inspect the furnace ledger after collecting"),M.hud(1).notice.find("furnace")!=std::string::npos && Replica(M));
    P.x=9; P.y=0;
    M.use(0); M.use(0);
    TestTrue(TEXT("Base uses wood, plate consumes one ingot"),M.stores.iron==2 && M.wood==3 && M.gates[1]==120);
    At(M,Reclaim::Board);
    M.use(0); M.use(0); M.use(0);
    TestTrue(TEXT("Can cancel an order at no cost"),M.stores.order==0 && M.stores.iron==2 && M.wood==3);
    M.use(0); M.use(0);
    TestTrue(TEXT("Bram accepts one order"),M.stores.order==Reclaim::Mine && Replica(M));
    M.ready(0); M.ready(1);
    M.use(0);
    TestTrue(TEXT("Closed at night"),M.worksite(0)==-1 && M.stores.order==Reclaim::Mine);
    M.nightLeft=.02f; M.spawnTimer=2; Wait(M,3);
    TestTrue(TEXT("Shared delivery at first dawn"),M.day==2 && M.stores.iron==3 && M.wood==5 &&
        M.stores.order==0 && M.stores.delivered==Reclaim::Mine && Replica(M));
    At(M,Reclaim::Board); M.use(0);
    M.ready(0); M.ready(1); M.nightLeft=.02f; M.spawnTimer=2; Wait(M,3);
    TestTrue(TEXT("Extra timber survives second dawn"),M.day==3 && M.wood==9 && M.stores.iron==3);
    At(M,Reclaim::Board); M.use(0);
    TestTrue(TEXT("No undeliverable final order"),M.stores.order==0 && Replica(M));
    M.begin(1050,false);
    TestEqual(TEXT("Restart moves and resets materials"),M.stores.pack(),0);
    M.stores.order=3;
    TestTrue(TEXT("Reject invalid assignment"),Watch::encode(M).empty());
    M.stores.order=0; M.stores.stage[1]=3;
    TestTrue(TEXT("Reject invalid depletion"),Watch::encode(M).empty());
    M.stores.stage[1]=0;
    auto Corrupt=Watch::encode(M);
    if(Corrupt.size()<2) return false;
    Corrupt[Corrupt.size()-2]=3;
    TestFalse(TEXT("Receiver rejects impossible stage"),Watch::decode(Corrupt.data(),int(Corrupt.size()),M));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWorkMotion,"Lastwatch.Gameplay.Harvest.MotionAndContact",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWorkMotion::RunTest(const FString&)
{
    namespace H=Watch::HarvestMotion;
    using Pin=Watch::HarvestArt::Detail::Lid;
    const FVector Axis(100*Pin::PinX,0,100*Pin::PinZ);
    for(int Hz:{30,60,144}) for(int I=0;I<=Hz;++I)
    {
        const float T=float(I)/Hz;
        for(int L=1;L<=2;++L)
            if(!H::lid(L,T).TransformPosition(Axis).Equals(Axis,.0001))
            {AddError(TEXT("Lid pin drifted")); return false;}
        for(int J=0;J<H::Chips;++J)
            for(bool Ore:{true,false})
                if(H::chip(Ore,J,T).GetLocation().Z<1.999)
                {AddError(TEXT("Chip passed through the ground"));return false;}
    }
    TestTrue(TEXT("Tree pivots on the cut"),H::timber(2,.84f,1).TransformPosition({0,0,67}).Equals({0,0,67},.0001));
    TestTrue(TEXT("Lid settles"),H::lid(2,.5f).Equals(FTransform::Identity));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWorkSounds,"Lastwatch.Gameplay.Harvest.Sound",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWorkSounds::RunTest(const FString&)
{
    using namespace Watch::Foley;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::Samples;
    Watch::Match M; M.join(0); M.begin(1048,false);
    Director D;
    Engine Reel;
    Samples SamplesOut;
    float Now=0.f;
    int Played=0;
    for(int Site=0;Site<3;++Site)
    {
        WorkTrial::At(M,Site);
        const auto& P=M.players[0];
        const Listener View{P.x,P.y,P.yaw};
        D.live(Now,View,M,0,false);
        for(int L=1;L<=2;++L)
        {
            M.stores.stage[Site]=L;
            Now+=.016f;
            const Frame Out=D.live(Now,View,M,0,false);
            const Sound Expected=Site==0 ? (L==1?Sound::Chop:Sound::FellTree):Site==1 ? Sound::IronPick : Sound::IronLid;
            Frame In;
            for(int32 N=0;N<Out.count;++N) if(Out.calls[N].sound==Expected) In.calls[In.count++]=Out.calls[N];
            TestEqual(TEXT("One localized sound per change"),In.count,1);
            const Frame Repeat=D.live(Now+.001f,View,M,0,false);
            for(int32 N=0;N<Repeat.count;++N) TestTrue(TEXT("No looping at rest"),Repeat.calls[N].sound!=Expected);
            const int Duration=L==2 && Site==0 ? Rate*17/10:Rate*8/10;
            Samples Block(Duration*2);
            Reel.feed(In); Reel.render(Block.data(),Duration);
            TestTrue(TEXT("Unclipped, audible rendering"),Levels(Block).peak>400 && Levels(Block).peak<30000);
            if(Expected==Sound::FellTree)
                TestTrue(TEXT("Second impact on ground"),Levels(Block,Rate*95/100).peak>400);
            SamplesOut.insert(SamplesOut.end(),Block.begin(),Block.end());
            Played+=In.count;
        }
    }
    TestEqual(TEXT("Six material cues"),Played,6);
    const FString Out=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(SamplesOut.data()),int32(SamplesOut.size()*sizeof(int16)),2,Rate);
    TestTrue(TEXT("Material audio reel"),IFileManager::Get().MakeDirectory(*Out,true) &&
        FFileHelper::SaveArrayToFile(Wave,*(Out/TEXT("Salvage.wav"))));
    return !HasAnyErrors();
}
#endif
