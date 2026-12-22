#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../ArsenalRig.h"
#include "../../RifleMotion.h"
#include "../../WatchPacket.h"
#include "../../WatchKeys.h"
#include "../../WatchAudio.h"
#include "../../TownMotion.h"
#include "FoleyScenarios.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMarketTest,"Lastwatch.Gameplay.Workshop.Market",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMarketTest::RunTest(const FString&)
{
    using namespace Watch::TownMotion;
    for(int32 I=0;I<MarketCount;++I)
    {
        Watch::Brush Art;
        market(Art,I);
        const auto A=marketPose(I,0.f),B=marketPose(I,.78f);
        TestTrue(TEXT("Moving market assembly has art and a fixed, finite pivot"),
            !Art.pieces.empty() && !A.ContainsNaN() && !B.ContainsNaN() &&
            A.GetLocation().Equals(B.GetLocation(),.01) && !A.GetRotation().Equals(B.GetRotation(),.0001));
    }
    TestTrue(TEXT("The recorded bank is available"),FWatchAudio::HasRecordings());
    for(int I=0;I<int(FWatchAudio::ETouch::Count);++I)
    {
        const auto& Clip=FWatchAudio::TouchPCM(FWatchAudio::ETouch(I));
        int32 Peak=0;
        for(int16 V:Clip) Peak=FMath::Max(Peak,FMath::Abs(int32(V)));
        TestTrue(TEXT("Every local interaction has a distinct non-clipped tail"),Peak>900 && Peak<29000 &&
            !Clip.IsEmpty() && Clip.Last()==0 && (!I || Clip!=FWatchAudio::TouchPCM(FWatchAudio::ETouch(I-1))));
    }
    using namespace Watch::Foley;
    using Watch::Foley::Tests::instances;
    Watch::Match World;
    World.setValley(1048);
    World.join(0);
    auto& Player=World.players[0];
    Director Stage;
    int Boards=0,Bearings=0;
    for(int I=0;I<120;++I)
    {
        Player.x=-18.f+I*.068f;
        Player.y=.37f;
        const auto Out=Stage.live(I/60.f,{Player.x,Player.y,0},World,0,false);
        Boards+=instances(Out,Sound::Boardwalk);
        Bearings+=instances(Out,Sound::Bearing);
    }
    TestTrue(TEXT("Timber contacts and a nearby fan"),Boards>=4 && Bearings>0);
    World.phase=Watch::Phase::Night;
    auto& Enemy=World.enemies[0];
    Enemy.alive=true;
    Enemy.kind=0;
    Enemy.y=3.f;
    Player.x=26.f;
    int Breaches=0;
    for(int I=0;I<120;++I)
    {
        Enemy.x=34.3f-I*.021f;
        const auto Out=Stage.live(2.f+I/60.f,{26,0,0},World,0,false);
        Breaches+=instances(Out,Sound::GroundBreak);
        if(Enemy.x>32.1f) TestEqual(TEXT("No submerged steps"),instances(Out,Sound::HuskStep),0);
    }
    TestEqual(TEXT("One cue per breach"),Breaches,1);
    for(auto Type:{Sound::GroundBreak,Sound::Bearing,Sound::Boardwalk})
    {
        Frame Events;
        Events.add(Type,.8f,.54f);
        Engine Mixer;
        Mixer.feed(Events);
        Watch::Foley::Tests::Samples Clip(Rate*2);
        Mixer.render(Clip.data(),Rate);
        Watch::Foley::Tests::Levels Meter(Clip);
        TestTrue(TEXT("Spatialized world contact in range"),Meter.peak>120 && Meter.peak<27000 && Meter.width>.02);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWestStreetTest,"Lastwatch.Gameplay.Workshop.WestStreet",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWestStreetTest::RunTest(const FString&)
{
    for(unsigned Seed : {1048u,1049u,1050u,1051u})
    {
        Watch::Match Town,Other;
        Town.setValley(Seed);
        Town.join(0);
        auto& Walker=Town.players[0];
        Walker.y=3.25f;
        const auto Before=Watch::encode(Town);
        for(int I=0;I<250;++I) Town.move(0,-.12f,0);
        TestTrue(TEXT("The old west rail is open as far as the post office"),
            Seed==1048 ? Walker.x<-21.f && Walker.x>=Watch::Market::West:Walker.x==-6.f);
        const auto Data=Watch::encode(Town);
        TestTrue(TEXT("Same packet size on the new street"),!Data.empty() && Data.size()==Before.size());
        TestTrue(TEXT("A peer receives the exact western position"),
            Watch::decode(Data.data(),int(Data.size()),Other) && FMath::Abs(Other.players[0].x-Walker.x)<.0021f);
        if(Seed==1048)
        {
            // The new market must not become a safe strip where foes
            // snap back to the former rail on pursuit or knockback.
            Watch::Wild::Mind Mind;
            int Lane=1;
            float X=Walker.x+5.2f,Y=Walker.y;
            for(int Step=0;Step<120;++Step)
                Watch::Wild::step(Mind,X,Y,Lane,Town.gates,Town.players,.05f,2.4f,1.1f,&Town.map);
            TestTrue(TEXT("Pursuit reaches the post office"),X<-18.7f && X>=Watch::Market::West);
            Watch::Wild::constrain(X,Y,X,Y,&Town.map,Town.gates);
            TestTrue(TEXT("Contact resolution keeps the western position"),X<-18.7f);
            auto& Enemy=Town.enemies[0];
            Enemy.alive=true;
            Enemy.x=X;
            Enemy.y=Y;
            const auto InMarket=Watch::encode(Town);
            TestTrue(TEXT("The pursuing enemy also round trips"),
                !InMarket.empty() && Watch::decode(InMarket.data(),int(InMarket.size()),Other) &&
                FMath::Abs(Other.enemies[0].x-X)<.005f);
        }
        Walker.x=Watch::Wild::westLimit(Seed)-1.f;
        TestTrue(TEXT("Beyond the fence remains invalid"),Watch::encode(Town).empty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchToolStationTest,"Lastwatch.Gameplay.Workshop.GripAndInspect",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchToolStationTest::RunTest(const FString&)
{
    FWatchKeys Keys;
    TestTrue(TEXT("Inspect has its own rebindable key"),Keys[EWatchKey::Inspect]==EKeys::I &&
        Keys.Rebind(int32(EWatchKey::Inspect),EKeys::J) && Keys[EWatchKey::Inspect]==EKeys::J);
    for(int Id=0;Id<16;++Id)
    {
        const auto Start=FRifleMotion::Inspect(Id,0.f);
        const auto End=FRifleMotion::Inspect(Id,FRifleMotion::InspectDuration);
        TestTrue(TEXT("Inspection starts and ends exactly in grip"),
            Start.Equals(FTransform::Identity,.001) && End.Equals(Start,.001));
        const auto Show=FRifleMotion::Inspect(Id,.7f);
        TestTrue(TEXT("Turn over the equipped model without scaling it"),!Show.ContainsNaN() &&
            Show.GetRotation().GetAngle()>.45 && Show.GetScale3D().Equals(FVector::OneVector));
        if(Id<12) continue;
        const auto S=Watch::ArsenalArt::sockets(Id);
        const FVector Separation=S.primaryFrame.UnrotateVector(S.grip-S.support);
        const double Stations[]={20.8,-9.1,30.2,22.5};
        TestTrue(TEXT("Right glove takes the former left station"),
            Separation.Equals(FVector(Stations[Id-12],0,0),.001));
        TestTrue(TEXT("Left glove replaces the original right"),
            S.support.Equals(Id==13 ? FVector(41,22,-14.5):FVector(34,23,-21),.001));
    }
    return true;
}
#endif
