#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

namespace Watch::PostChecks
{
    static bool Replica(const Match& M)
    {
        Match Received;
        const auto PacketBytes=encode(M);
        return !PacketBytes.empty() && decode(PacketBytes.data(),int(PacketBytes.size()),Received) &&
            Received.seed==M.seed && Received.recall==M.recall && Received.hornUsed==M.hornUsed &&
            Received.mail==M.mail && Received.count()==M.count() && encode(Received)==PacketBytes;
    }
    static void Stand(Match& M,int Slot,int Which)
    {
        auto& P=M.players[Slot];
        const auto Target=MailRun::spot(M.seed,Which);
        P.x=Target.x; P.y=Target.y;
        if (Which==MailRun::Offered || Which==MailRun::Return) { P.x=30.78f; P.y=-1.14f; }
        else P.y+=(Target.y>Road::center(Target.x) ? -1.88f : 1.88f);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPostDelivery,"Lastwatch.Gameplay.Mail.SharedDeliveryAndSignal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPostDelivery::RunTest(const FString&)
{
    using namespace Watch;
    Match M;
    M.join(0); M.join(1);
    for (unsigned Seed=1;Seed<=4096;++Seed)
    {
        M.begin(Seed,false);
        auto& P=M.players[0];
        P.x=31; P.y=0; M.move(0,.17f,0);
        if (P.outside()) { AddError(TEXT("Road must first be opened by reading the red postbox")); return false; }
        P.x=2.38f; P.y=-2.55f;
        M.use(0);
        if (M.mail!=MailRun::Offered || P.charges!=8) { AddError(TEXT("Conversation must retain the first gift")); return false; }
        for (int Step=MailRun::Offered;Step<=MailRun::Return;++Step)
        {
            const int Slot=Step%2;
            PostChecks::Stand(M,Slot,Step);
            if (!M.postNearby(Slot) || M.hud(Slot).prompt!=MailRun::prompt(Step))
            {
                AddError(FString::Printf(TEXT("Seed %u blocked step %d"),Seed,Step)); return false;
            }
            M.use(Slot);
            M.use(Slot);
            if (M.mail!=Step+1 || M.hud(1-Slot).notice!=MailRun::discovery(Seed,Step+1) ||
                M.players[1].charges || P.charges!=8 || M.relics || M.wood!=2)
            { AddError(TEXT("One use advances the letter for the watch. It must never farm supplies.")); return false; }
        }
    }
    TestTrue(TEXT("The other watcher still out on the road can read the reply"),PostChecks::Replica(M));
    M.ready(0);
    TestFalse(TEXT("One vote cannot bring two people home"),M.recall);
    M.ready(0); TestFalse(TEXT("Withdrawal"),M.players[0].ready);
    M.ready(0); M.ready(1);
    TestTrue(TEXT("Watch calls a return"),M.recall && PostChecks::Replica(M));
    for (int I=0;I<1200 && M.recall;++I) M.tick(1.f/60);
    TestTrue(TEXT("No one stranded"),M.phase==Phase::Night && !M.recall);
    // Move the patrol out of line-of-sight range. A nearby visible player
    // should still override the call and has separate coverage below.
    M.players[0].x=M.players[1].x=2.f;
    M.spawnTimer=25;
    for(int I=0;I<3;++I)
    {
        auto& E=M.enemies[I];
        E.x=22.f+I; E.y=-1.f+I; E.alive=true;
        M.tick(.016f);
        TestEqual(TEXT("Wait until three are in earshot"),M.hornUsed,I==2);
    }
    const auto& Mind=M.enemies[0].mind;
    TestTrue(TEXT("Outside invader heard the echo"),Mind.memory>1 && Mind.lead.x==24.f && Mind.lead.y==0);
    TestTrue(TEXT("Night signal is replicated"),PostChecks::Replica(M));
    M.enemies[0].mind.memory=0;
    M.tick(.05f);
    TestTrue(TEXT("No second signal"),Mind.memory==0);
    M.players[0].x=19.5f; M.players[0].y=-1;
    M.tick(.016f);
    TestTrue(TEXT("A nearby watcher overrides sound"),Mind.memory>2.f && Mind.lead.x==19.5f);
    M.nightLeft=.001f; M.tick(.015f);
    TestTrue(TEXT("Recharge at dawn, preserve the answer"),!M.hornUsed && M.mail==MailRun::Delivered && PostChecks::Replica(M));
    M.begin(142,false);
    TestTrue(TEXT("New world has no June memory"),!M.recall && M.mail==MailRun::Closed && !M.hornUsed);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPostTravel,"Lastwatch.Gameplay.Mail.ContinuousReturn",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPostTravel::RunTest(const FString&)
{
    using namespace Watch;
    for (int Hz:{30,60,144})
    for (int Side:{-1,1})
    for (float Start:{145.f,139.891f,115.f,114.12f,93.f,90.03f,64.f,31.12f})
    {
        Match M;
        M.join(0); M.begin(8384,false);
        auto& P=M.players[0];
        M.mail=MailRun::Return;
        P.x=Start; P.y=Road::center(P.x)+Side*.005f;
        if (Start==114.12f) { P.z=.95f; P.vertical=2; }
        if (Start==90.03f) { P.duck=true; P.crouch=1; }
        M.ready(0);
        M.join(1); M.join(2);
        float Elapsed=0;
        bool Safe=M.recall;
        while (M.recall && Elapsed<=17.f)
        {
            const float Old=P.x, Lat=P.y;
            M.move(0,.2f,0);
            M.tick(1.f/Hz);
            Safe=Safe && P.x<=Old+.001f && Old-P.x<=8.f/Hz+.003f && FMath::Abs(Lat-P.y)<9.f/Hz+.001f &&
                FMath::Abs(P.y-Road::center(P.x))<=Road::width(P.x)+.001f &&
                (FMath::Abs(P.x-Road::JumpX)>=.559f || P.z>=Road::CartHeight || FMath::Abs(P.y-Road::center(Road::JumpX))>=Road::CartHalfWidth) &&
                (FMath::Abs(P.x-Road::DuckX)>=.589f || P.crouch>=.737f || FMath::Abs(P.y-Road::center(Road::DuckX))>=Road::LogHalfWidth);
            Elapsed+=1.f/Hz;
        }
        if (!Safe || P.x!=31 || M.recall || M.phase!=Phase::Night || M.mail!=MailRun::Delivered ||
            Elapsed<(Start-31)/8.f || !PostChecks::Replica(M))
        { AddError(FString::Printf(TEXT("Return failure start %.2f, side %d at %dHz. Final x %.2f after %.2f."),Start,Side,Hz,P.x,Elapsed)); return false; }
    }
    Match M;
    M.join(0); M.join(1); M.begin(9,false);
    M.mail=MailRun::Second; M.players[1].x=144;
    M.ready(0); M.ready(1); M.leave(1);
    TestTrue(TEXT("Last traveler leaving still starts the watch"),M.phase==Phase::Night && !M.recall && M.mail==MailRun::Second);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPostWire,"Lastwatch.Gameplay.Mail.PacketLimitsAndLegacy",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPostWire::RunTest(const FString&)
{
    using namespace Watch;
    Match M;
    M.setValley(1048);
    for(int I=0;I<PlayerCount;++I) M.join(I);
    for(auto& E:M.enemies) E.alive=true;
    M.mail=MailRun::Pouch;
    M.players[0].x=145;
    M.players[1].x=-6;
    M.players[2].x=128.00390625f;
    M.players[2].y=Road::center(M.players[2].x);
    TestTrue(TEXT("Long route, 10 players, 32 threats"),PostChecks::Replica(M) && encode(M).size()==1091);
    M.players[0].x=145.01f;
    TestTrue(TEXT("Reject an overrun"),encode(M).empty());
    M.players[0].x=145; M.mail=MailRun::Offered;
    TestTrue(TEXT("Locked road"),encode(M).empty());
    M.mail=MailRun::Delivered; M.phase=Phase::Night;
    TestTrue(TEXT("Nobody fights from the verge"),encode(M).empty());
    M.phase=Phase::Day; M.mail=7;
    TestTrue(TEXT("No invented steps"),encode(M).empty());
    M.mail=MailRun::First;
    auto Bad=encode(M);
    if(Bad.empty()) return false;
    Bad[0]=0x58;
    TestFalse(TEXT("Previous coordinate version refused"),decode(Bad.data(),int(Bad.size()),M));
    return true;
}
#endif
