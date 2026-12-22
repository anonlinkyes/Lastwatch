#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../ArsenalArt.h"
#include "../../BrassMotion.h"
#include "../../RifleMotion.h"
#include "../../WatchGame.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFinalRoundTest,"Lastwatch.Gameplay.Physics.FinalRound",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFinalRoundTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace C=Watch::GunCycle;
    for (int32 Id=0; Id<Watch::Arsenal::Count; ++Id)
    {
        if (Watch::Arsenal::melee(Id)) continue;
        const auto S=Art::sockets(Id);
        bool bCycle=true, bEmpty=true, bFinger=true;
        for (int32 Hz : {30,60,144})
        for (int32 Handling : {0,4,24,254})
        {
            Watch::Match World;
            World.join(0);
            auto& P=World.players[0];
            P.weapon=Id;
            P.owned|=1<<Id;
            P.speed=Handling;
            P.rank=1+Handling;
            P.ammo=1;
            const float Dt=1.f/Hz;
            FRifleMotion Rig;
            Rig.Weapon=Id;
            auto Present=[&]()
            {
                Rig.Update(Dt,World.clock,FVector::ZeroVector,FRotator::ZeroRotator,false,
                           P.shots,P.reload,P.reloadSeconds());
            };
            Present();
            if (!TestTrue(TEXT("final cartridge starts a reload"),
                          World.fire(0,0,0) && P.reload>0 && P.ammo==0)) return false;
            Watch::CaseMotion::Rack Rack;
            int32 Ejected=Rack.fired(Id,1);
            float PeakCycle=0;
            for (int32 I=0; I<3*Hz && P.reload>0; ++I)
            {
                World.tick(Dt);
                Present();
                const float Cycle=C::action(Id,Rig.ShotAge);
                const auto Pose=Art::pose(Id,0,Rig.Reload,Rig.Action,0,World.clock,Rig.Grip,P.shotDelay(),0,Cycle);
                if (Id)
                {
                    if (!I) bFinger &= Rig.Action>.99f && Pose.Trigger.GetRotation().GetAngle()>.06;
                    if (Rig.ShotAge>=P.shotDelay()) bFinger &= Rig.Action==0;
                }
                if (C::retained(Id))
                {
                    const int32 Opened=Rack.opened(Id,Rig.Reload);
                    if (Opened) bCycle &= Rig.Reload>=C::OpenAction && Pose.Bolt.GetRotation().GetAngle()>.12;
                    Ejected+=Opened;
                }
                else if (Cycle>0)
                {
                    PeakCycle=FMath::Max(PeakCycle,Cycle);
                    const double Pull=Id ? -Pose.Bolt.GetTranslation().X : -Rig.Bolt.GetTranslation().X;
                    bCycle &= Pull+.001>=(Id ? -S.boltDelta.X : 4.3)*Cycle;
                }
            }
            bCycle &= C::retained(Id) || PeakCycle>.7f;
            bEmpty &= Ejected==1 && P.reload==0 && P.ammo==P.capacity();
        }
        const FString Label=FString::Printf(TEXT("Model %d "),Id);
        TestTrue(Label+TEXT("last-round action still moves during automatic reload"),bCycle);
        TestTrue(Label+TEXT("one spent case and a fresh load"),bEmpty);
        TestTrue(Label+TEXT("trigger breaks with ignition and releases before a second shot"),bFinger);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchToolArcTest,"Lastwatch.Gameplay.Physics.ToolArc",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchToolArcTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    constexpr float Hit=Watch::Match::BladeContact;
    static_assert(Hit==Art::ContactTime,"The contact pose must track the authority");
    constexpr float Epsilon=.0002f;
    double LargestChange=0;
    for (int32 Id=12; Id<=15; ++Id)
    {
        const auto S=Art::sockets(Id);
        bool bBeat=true, bRecoils=true, bRelease=true, bFlex=true;
        for (int32 Handling : {0,6,254})
        for (float Pick : {0.f,1.f})
        {
            if (Id!=12 && Pick>0) continue;
            const float Delay=Watch::Arsenal::stats(Id,0,0,0,0,Handling).delay;
            const FVector Edge=Pick>0 ? Art::pickPoint() : S.pivot;
            auto At=[&](float Seconds,float Force)
            {
                return Art::pose(Id,0,0,0,Seconds/Delay,0,FTransform::Identity,Delay,Pick,0,Force).Swing;
            };
            const auto Before=At(Hit-Epsilon,0);
            const auto Contact=At(Hit,0);
            const auto After=At(Hit+Epsilon,0);
            for (const FVector& Point : {Edge,S.grip,S.support})
            {
                // Difference between incoming and outgoing velocity in m/s.
                const FVector In=Contact.TransformPosition(Point)-Before.TransformPosition(Point);
                const FVector Out=After.TransformPosition(Point)-Contact.TransformPosition(Point);
                LargestChange=FMath::Max(LargestChange,(In-Out).Size()/(100.*Epsilon));
            }
            const FVector Centre=Contact.TransformPosition(Edge);
            bBeat &= Centre.X>70 && FMath::Abs(Centre.Y)+FMath::Abs(Centre.Z)<.005
                && At(Hit,1).Equals(Contact,.001) && At(.085f,1).Equals(At(.085f,0),.001);
            const auto Reach=[&](float Seconds,float Force)
            {
                return FVector::Dist(Centre,At(Seconds,Force).TransformPosition(Edge));
            };
            const float EndTime=Hit*1.69f;
            const double Miss=Reach(EndTime,0), Hard=Reach(EndTime,1), Soft=Reach(EndTime,.575f);
            bRecoils &= Miss>4 && Hard<.35*Miss && Soft<.70*Miss && Soft>.40*Miss;
            // A pike compresses along its length after the thrust. The
            // swinging tools spring back earlier, across the direction of cut.
            bFlex &= (Id==14 ? Reach(.186f,1)>Hard+1. :
                Reach(.159f,1)>Reach(.186f,1)+1. && Reach(.159f,0)<Reach(.186f,0));
            bRelease &= At(Delay,1).Equals(At(0,0),.001);
        }
        const FString Label=FString::Printf(TEXT("Tool %d "),Id);
        TestTrue(Label+TEXT("contact still crosses the camera ray at 130 ms"),bBeat);
        TestTrue(Label+TEXT("hard and soft hits stop short of a miss"),bRecoils);
        TestTrue(Label+TEXT("a resisted cut springs back before recovery"),bFlex);
        TestTrue(Label+TEXT("all swings finish on the same haft"),bRelease);
    }
    TestTrue(TEXT("a miss carries its momentum through the contact point"),LargestChange<.10);
    AddInfo(FString::Printf(TEXT("Maximum contact velocity change across 0.4 ms %.3f m/s"),LargestChange));

    FRifleMotion Rig;
    Rig.Weapon=12;
    Rig.SwingDelay=Watch::Arsenal::get(12).delay;
    Rig.Seen=1;
    auto Response=[&](float Time,int Impact)
    {
        Rig.Swing=Time/Rig.SwingDelay;
        return Rig.ContactResponse(Impact,1.f/120);
    };
    TestTrue(TEXT("no anticipation, then a resisted hit"),Response(.12f,1)==0 &&
        Response(.135f,1)>0 && Response(.17f,1)>.99f);
    ++Rig.Seen;
    TestTrue(TEXT("a delayed update cannot yank a recovering tool backwards"),
             Response(.18f,0)==0 && Response(.24f,1)==0);
    ++Rig.Seen;
    Response(.14f,2);
    const float Flesh=Response(.19f,2);
    TestTrue(TEXT("fresh swing clears stale delay and an enemy yields more than timber"),
             Flesh>.45f && Flesh<.7f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchVisibleLoadsTest,"Lastwatch.Gameplay.Physics.VisibleLoads",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchVisibleLoadsTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace C=Watch::GunCycle;
    for (int32 Id=1; Id<Watch::Arsenal::Count; ++Id)
    {
        if (Watch::Arsenal::melee(Id)) continue;
        Watch::Brush Parts[Art::Count], Rounds[6];
        Art::make(Parts,Id,0,0);
        auto& FeedArt=Parts[Art::Pack];
        const auto Before=FeedArt.pieces.size();
        Art::separate(Id,FeedArt,Rounds);
        auto Total=FeedArt.pieces.size();
        const int32 Capacity=Watch::Arsenal::get(Id).magazine;
        const bool bRetained=C::retained(Id);
        const int32 Marks=Id<=2 ? 5 : 4;
        const int32 Groups=bRetained ? Capacity : 1+Marks;
        bool bArt=true, bEject=true, bFresh=true, bSeats=true;
        for (int32 I=0; I<6; ++I)
        {
            const auto& Pieces=Rounds[I].pieces;
            Total+=Pieces.size();
            const int32 Expected=I>=Groups ? 0 : bRetained ? (Id==7 ? 1 : 4) : (!I && Id<=4 ? 2 : 1);
            bArt &= int32(Pieces.size())==Expected;
            if (bRetained)
            {
                const FVector Port=Art::ejectionPort(Id,I);
                for (const auto& P : Pieces)
                    bArt &= FMath::Abs(P.y*100.-Port.Y)+FMath::Abs(P.z*100.-Port.Z)<.01;
            }
            for (int32 Ammo=0; Ammo<=Capacity; ++Ammo)
            {
                const bool Live=bRetained ? I<Capacity && I>=Capacity-Ammo :
                    I<Groups && (!I ? Ammo>0 : Ammo>Capacity*(I-1)/Marks);
                bEject &= Art::loaded(Id,I,Ammo,C::OpenAction)==Live;
                const bool Held=bRetained && Id!=7 ? I<Capacity : Live;
                bSeats &= Art::loaded(Id,I,Ammo,0)==Held &&
                          Art::loaded(Id,I,Ammo,C::OpenAction-.001f)==Held;
                bFresh &= Art::loaded(Id,I,Ammo,.44f)==(I<Groups);
            }
        }
        const FString Label=FString::Printf(TEXT("Feed %d "),Id);
        TestTrue(Label+TEXT("separate only the rounds, cinder pockets or witness marks"),bArt && Total==Before);
        TestTrue(Label+TEXT("spent brass remains until extraction and cinder light fades on firing"),bSeats);
        TestTrue(Label+TEXT("extract only spent chambers, or show remaining rounds in the lifted magazine"),bEject);
        TestTrue(Label+TEXT("full replacement load on the return from the belt"),bFresh);
        const auto Hidden=Art::pose(Id,0,.38f,0,0,0,FTransform::Identity);
        const auto InView=Art::pose(Id,0,.44f,0,0,0,FTransform::Identity);
        TestTrue(Label+TEXT("the change occurs out of view"),!Hidden.bCartridge && InView.bCartridge);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMidLoadTest,"Lastwatch.Gameplay.Physics.TrainWhileLoading",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchMidLoadTest::RunTest(const FString&)
{
    for (int32 Id : {0,3,5,8,10})
    {
        Watch::Match Server, Client;
        Server.join(0);
        Server.begin(1048,false);
        auto& Local=Server.players[0];
        Local.rank=2;
        Local.owned|=1<<Id;
        Local.weapon=Id;
        Local.ammo=Local.capacity()-1;
        Server.reload(0);
        constexpr float Dt=1.f/120.f;
        FRifleMotion::FActionPhase HostPhase, PeerPhase;
        Watch::CaseMotion::Rack Rack;
        Rack.fired(Id,1);
        int32 Spent=0;
        float Host=0, Peer=0, Drift=0;
        bool bSmooth=true, bTrained=false;
        for (int32 Frame=0; Frame<360 && Local.reload>0; ++Frame)
        {
            // Buy the perk just before the release of any retained cases.
            // Tick at 120 Hz and transmit every fifth frame.
            Server.tick(Dt);
            if (Host>.185f && !bTrained)
            {
                const float Seconds=Local.reload, Remaining=Seconds/Local.reloadSeconds();
                Server.act(0,Watch::Action::Speed);
                bTrained=Local.speed==1 && Local.reload<Seconds &&
                    FMath::Abs(Local.reload/Local.reloadSeconds()-Remaining)<.00001f;
                if (!TestTrue(TEXT("training preserves the current normalized phase"),bTrained)) return false;
            }
            if (Frame%5==0 || Local.reload==0)
            {
                const auto Bytes=Watch::encode(Server);
                if (!TestTrue(TEXT("read back the actual player timers"),
                              Watch::decode(Bytes.data(),int(Bytes.size()),Client))) return false;
            }
            const auto& Remote=Client.players[0];
            const float LastPeer=Peer;
            Host=HostPhase.Sample(Dt,Server.clock,Id,Local.shots,Local.reload,Local.reloadSeconds(),false);
            Peer=PeerPhase.Sample(Dt,Client.clock,Id,Remote.shots,Remote.reload,Remote.reloadSeconds(),true);
            Spent+=Rack.opened(Id,Peer);
            if (Remote.reload<=0) continue;
            Drift=FMath::Max(Drift,FMath::Abs(Host-Peer));
            bSmooth &= Peer>=LastPeer && Peer-LastPeer<.024f;
        }
        const FString Label=FString::Printf(TEXT("Gun %d "),Id);
        TestTrue(Label+TEXT("no reversal or lurch on the receiving player"),
                 bSmooth && bTrained && Drift<.025f && Peer==0 && Host==0 && Client.players[0].speed==1);
        TestEqual(Label+TEXT("a quicker exchange does not double-eject"),Spent,Watch::GunCycle::retained(Id)?1:0);
    }
    return true;
}
#endif
