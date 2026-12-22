#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../Creel.h"
#include "../../WatchPacket.h"
#include "../../LetterCache.h"
#include "../../Mercy.h"
#include "../../Reclamation.h"

namespace CreelScenarios
{
namespace C=Watch::Creel;

static bool complete(C::Line& pole,C::Cast plan)
{
    if(pole.use(plan)!=C::CastOff) return false;
    for(bool reel:{false,true})
    {
        const auto w=C::window(plan,pole.rank,reel);
        pole.tick(plan,(w.start+w.end)*.5f);
        if(pole.use(plan)!=(reel ? C::Landed:C::Hooked)) return false;
    }
    return pole.held();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelTimingTest,"Lastwatch.Gameplay.Creel.Timing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCreelTimingTest::RunTest(const FString&)
{
    using namespace CreelScenarios;
    bool bAgreed=true,bWon=true,bForward=false,bBackward=false,bVaried=false,bBites=true;
    for(int32 Day=1;Day<=6;++Day)
    for(int32 Slot=0;Slot<10;++Slot)
    for(bool bGrubs:{false,true})
    for(int32 Skill=0;Skill<=2;++Skill)
    {
        const C::Cast Plan{unsigned(11023+Day*811),Day,Slot,bGrubs};
        const auto Wait=C::window(Plan,Skill,false), Reel=C::window(Plan,Skill,true);
        bVaried|=Wait.start!=C::window({Plan.seed,Day,0,bGrubs},Skill,false).start;
        bForward|=!Reel.reverse;
        bBackward|=Reel.reverse;
        const auto Plain=C::window({Plan.seed,Day,Slot,false},0,false);
        const auto First=C::window(Plan,0,true);
        bAgreed &= Wait.start==Plain.start &&
            FMath::IsNearlyEqual(Wait.end-Plain.end,(Skill ? .18f:0.f)+(bGrubs ? .32f:0.f),.0001f) &&
            FMath::IsNearlyEqual(Reel.end-First.end,(Skill>=2 ? .16f:0.f),.0001f);
        for(int32 Rate:{30,60,144})
        {
            C::Line Pole;
            Pole.rank=Skill;
            bWon &= Pole.use(Plan)==C::CastOff;
            int32 Bobs=0;
            float Last=0;
            for(int32 Frame=0;Frame<Rate*8 && Pole.active();++Frame)
            {
                const auto Result=Pole.tick(Plan,1.f/Rate);
                const auto Gauge=C::gauge(Pole,Plan);
                if(Result==C::Nibble) ++Bobs;
                if(!Pole.active()) { bWon=false; break; }
                // A client can draw everything from the byte. A frozen
                // display clock must not change the apparent cue.
                C::Line Guest;
                Guest.rank=Skill;
                Guest.code=Pole.code;
                const auto View=C::gauge(Guest,Plan);
                bAgreed &= Guest.valid() && Guest.active() && View.bite==Gauge.bite &&
                    View.reel==Gauge.reel && View.dip==Gauge.dip && View.progress==Gauge.progress &&
                    Gauge.low<Gauge.high && Gauge.low>=0 && Gauge.high<=1 && Gauge.dip>=0 && Gauge.dip<=1;
                const float Travel=Gauge.reverse ? 1.f-Gauge.progress:Gauge.progress;
                bAgreed &= Travel+.0001f>=Last;
                Last=Travel;
                if(!Gauge.reel) bBites &= (Gauge.dip>.9f)==Gauge.bite;
                if(!Gauge.bite || FMath::Abs(Gauge.progress-(Gauge.low+Gauge.high)*.5f)>.025f) continue;
                bWon &= Pole.use(Plan)==(Gauge.reel ? C::Landed:C::Hooked);
                Last=0;
            }
            bWon &= Pole.held() && Pole.rank==FMath::Min(Skill+1,2);
            bBites &= Bobs>=1 && Bobs<=2;
        }
    }
    TestTrue(TEXT("A float twitches before the deep dip"),bBites);
    TestTrue(TEXT("Players receive distinct waits and both reel directions"),bVaried && bForward && bBackward);
    TestTrue(TEXT("Rank, grubs and quantised timing agree with the display"),bAgreed);
    TestTrue(TEXT("Both directional pulls land at 30, 60 and 144 Hz"),bWon);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelRulesTest,"Lastwatch.Gameplay.Creel.Rules",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCreelRulesTest::RunTest(const FString&)
{
    using namespace CreelScenarios;
    const C::Cast Plan{1048,1,0,false};
    const auto Wait=C::window(Plan,0,false), Reel=C::window(Plan,0,true);
    C::Line Pole;
    bool bBlocked=true;
    for(int32 I=0;I<480;++I)
    {
        Pole.use(Plan);
        Pole.tick(Plan,1.f/60);
        bBlocked &= !Pole.held() && !Pole.rank;
    }
    TestTrue(TEXT("Spamming Use can never land a fish"),bBlocked);
    Pole.cancel();
    Pole.use(Plan);
    Pole.tick(Plan,.86f);
    TestTrue(TEXT("A nibble is too early"),Pole.use(Plan)==C::EarlyHook && !Pole.active());
    Pole.use(Plan);
    TestTrue(TEXT("An unattended cast escapes"),Pole.tick(Plan,Wait.end+.16f)==C::LateHook && !Pole.active());
    Pole.use(Plan);
    Pole.tick(Plan,Wait.end+.08f);
    TestTrue(TEXT("A slightly delayed reply at hook-up is accepted"),Pole.use(Plan)==C::Hooked);
    TestTrue(TEXT("The first input cannot also land the fish"),Pole.use(Plan)==C::EarlyReel && !Pole.active());
    Pole.use(Plan);
    Pole.tick(Plan,Wait.start);
    Pole.use(Plan);
    TestTrue(TEXT("Waiting past the brass band loses the fish"),Pole.tick(Plan,Reel.end+.16f)==C::LateReel);
    Pole.use(Plan);
    Pole.tick(Plan,Wait.start);
    Pole.use(Plan);
    Pole.cancel();
    TestTrue(TEXT("Leaving the bank lets a hooked fish go"),!Pole.active() && !Pole.rank);
    TestTrue(TEXT("After a miss, another cast is free"),complete(Pole,Plan) && Pole.rank==1);
    Pole.cancel();
    TestTrue(TEXT("No second catch before dawn"),Pole.held() && Pole.use(Plan)==C::Already);
    int Bait=2;
    TestFalse(TEXT("Cannot stack fish on one gate"),Pole.dress(Bait,1));
    TestTrue(TEXT("Invalid gate leaves the catch alone"),!Pole.dress(Bait,-1) && !Pole.dress(Bait,3) && Pole.held());
    TestTrue(TEXT("One other gate can take this catch"),Pole.dress(Bait,2) && Bait==6 && Pole.code==C::Spent);
    float Hp=20, Frost=2.8f;
    TestTrue(TEXT("Spent bait cannot be eaten or recaught"),
        !Pole.supper(Hp) && Hp==20 && Pole.use(Plan)==C::Already);
    TestTrue(TEXT("One strike per armed gate, preserving stronger frost"),
        !C::snare(Bait,0,Frost) && C::snare(Bait,2,Frost) && Frost==2.8f && !C::snare(Bait,2,Frost) && Bait==2);
    Frost=0;
    TestTrue(TEXT("The next gate chills its own attacker"),C::snare(Bait,1,Frost) && Frost==2 && !Bait);
    Pole.dawn();
    TestTrue(TEXT("New day, same skill"),!Pole.code && !Pole.elapsed && Pole.rank==1 && complete(Pole,{1048,2,0,true}));
    for(float Safe:{100.f,50.f,0.f,-1.f})
        TestFalse(TEXT("No waste at half health and no revival"),Pole.supper(Safe));
    Hp=49.f;
    TestTrue(TEXT("Supper heals once at night below half"),Pole.supper(Hp) && Hp==74 && !Pole.held());
    Hp=13.f;
    TestTrue(TEXT("Cannot eat twice"),!Pole.supper(Hp) && Hp==13.f);
    Pole.dawn();
    TestTrue(TEXT("Rank caps at two and a new day allows another catch"),
        complete(Pole,{1048,3,0,false}) && Pole.rank==C::MaxRank);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelSiteTest,"Lastwatch.Gameplay.Creel.Bank",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCreelSiteTest::RunTest(const FString&)
{
    namespace C=Watch::Creel;
    bool bClear=true;
    for(unsigned Seed=1;Seed<=4096;++Seed)
    {
        const auto Map=Watch::Wild::layout(Seed);
        for(float X:{-5.66f,-5.03f,-4.4f})
        {
            float PX=X, PY=9.68f;
            Watch::Wild::pushOut(Map,PX,PY,.32f);
            bClear &= PX==X && PY==9.68f && C::facing(PX,PY,90) &&
                Watch::Mercy::nearby(PX,PY)<0 && Watch::Letters::nearby(Map,PX,PY)<0 &&
                Watch::Reclaim::nearby(Map,PX,PY)<0;
        }
    }
    TestTrue(TEXT("Three approaches stay free of obstructions and other tasks across all climates"),bClear);
    bool bPreserved=true;
    for(unsigned Seed=1;Seed<=64;++Seed)
    {
        Watch::Match Game;
        Game.setValley(Seed);
        Game.join(0);
        auto& Keeper=Game.players[0];
        Keeper.slate.upgrades=Watch::FieldSlate::Device|Watch::FieldSlate::Log;
        Keeper.x=Game.map.camp.x;
        Keeper.y=Game.map.camp.y+(Game.map.camp.y>0 ? -1.85f:1.85f);
        Keeper.yaw=90;
        Game.use(0);
        bPreserved &= !Game.canFish(0) && Keeper.slate.rumors==(1<<Watch::FieldSlate::CampStory);
        for(const auto& Site:Watch::Wild::Stories)
        {
            Keeper.x=Site.x;
            Keeper.y=Site.y+1.1f;
            Game.use(0);
            bPreserved &= !Game.canFish(0);
        }
        bPreserved &= Keeper.memories==Watch::Mercy::All && !Keeper.creel.code;
        Keeper.x=Watch::Wild::Well.x;
        Keeper.y=Watch::Wild::Well.y-1.85f;
        bPreserved &= Game.atWell(0) && !Game.canFish(0);
        Game.relics=7;
        Game.choice=2;
        Keeper.x=C::Station.x;
        Keeper.y=9.65f;
        Game.use(0);
        bPreserved &= Keeper.creel.active();
    }
    TestTrue(TEXT("Ada, all four records and the well keep their uses. The bank works after the market closes."),bPreserved);
    TestTrue(TEXT("Turn toward the water and stay in reach"),
        C::facing(-5.03f,9.6f,90) && !C::facing(-5.03f,9.6f,-90) && !C::facing(-5.03f,8.9f,90) &&
        C::inReach(-5.03f,9.05f,C::Slack) && !C::inReach(-5.03f,9.05f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelSnapshotTest,"Lastwatch.Gameplay.Creel.Snapshot",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCreelSnapshotTest::RunTest(const FString&)
{
    using namespace CreelScenarios;
    Watch::Match Game;
    Game.setValley(Watch::Wayline::nextSeed(1048));
    Game.homeSeed=1048;
    Game.wayline=true;
    Game.choice=1;
    Game.relics=7;
    Game.gates[1]=120;
    Game.bait=2;
    Game.ripe=false;
    Game.grubs=true;
    // Fill every snapshot slot to prove that the fishing fields do not
    // remove a player, enemy or part of the independently recorded chart.
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        Game.join(I);
        auto& Player=Game.players[I];
        Player.x=C::Station.x;
        Player.y=9.7f;
        Player.yaw=90;
        Player.talked=I%2;
        Player.slate.upgrades=15;
        Player.slate.sites=2047;
        Player.slate.visited=(std::uint64_t{1}<<60)-1;
        Player.creel.rank=I%3;
        const auto Plan=Game.fishing(I);
        if(I<4)
        {
            Player.creel.use(Plan);
            Player.creel.tick(Plan,C::window(Plan,Player.creel.rank,false).end-.08f);
        }
        else if(I<8)
        {
            Player.creel.use(Plan);
            Player.creel.tick(Plan,C::window(Plan,Player.creel.rank,false).start+.23f);
            Player.creel.use(Plan);
            Player.creel.tick(Plan,.55f);
        }
        else
        {
            complete(Player.creel,Plan);
            if(I==9) { float Hp=30.f; Player.creel.supper(Hp); }
        }
    }
    for(auto& Monster:Game.enemies) Monster.alive=true;
    const auto Bytes=Watch::encode(Game);
    Watch::Match Guest;
    if(!TestTrue(TEXT("Full outpost packet stays within the budget"),
        !Bytes.empty() && Bytes.size()<=Watch::Packet::MaxBytes && Watch::decode(Bytes.data(),int(Bytes.size()),Guest)))
        return false;
    TestTrue(TEXT("The packed bed and bait persist"),Guest.grubs && !Guest.ripe && Guest.bait==2 && Guest.gates[1]==120);
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        const auto& Original=Game.players[I];
        const auto& Copy=Guest.players[I];
        TestTrue(TEXT("Rank, line, talk and ledger coexist in the shared bytes"),
            Copy.active && Original.creel.rank==Copy.creel.rank && Original.creel.code==Copy.creel.code &&
            Original.talked==Copy.talked && Copy.slate.sites==2047 && !Copy.creel.elapsed);
    }
    TestTrue(TEXT("The decoded display can be encoded again"),Watch::encode(Guest)==Bytes);
    auto& First=Game.players[0];
    // Locate the rank's shared byte by observing a known one-bit change,
    // keeping the test independent of unrelated fields in earlier slots.
    First.creel.rank=1;
    auto Corrupt=Watch::encode(Game);
    First.creel.rank=0;
    if(!TestTrue(TEXT("Player ranks use a fixed-width field"),Corrupt.size()==Bytes.size())) return false;
    int32 Changed=0;
    for(std::size_t I=0;I<Bytes.size();++I)
    {
        if(Corrupt[I]==Bytes[I]) continue;
        ++Changed;
        Corrupt[I]=static_cast<unsigned char>(Corrupt[I]|24u);
    }
    Guest.core=41.f;
    TestTrue(TEXT("A malformed rank cannot partially overwrite a live game"),
        Changed==1 && !Watch::decode(Corrupt.data(),int(Corrupt.size()),Guest) && Guest.core==41.f);
    First.y=5;
    TestTrue(TEXT("An active line requires a nearby player"),Watch::encode(Game).empty());
    First.y=9.7f;
    First.creel.rank=3;
    TestTrue(TEXT("Invalid rank rejected"),Watch::encode(Game).empty());
    First.creel.rank=0;
    First.creel.code=C::Held;
    TestTrue(TEXT("A landed catch earns rank"),Watch::encode(Game).empty());
    First.creel.code=255;
    TestTrue(TEXT("Unused line codes rejected"),Watch::encode(Game).empty());
    First.creel={};
    Game.ripe=true;
    TestTrue(TEXT("Grubs cannot precede the harvest"),Watch::encode(Game).empty());
    Game.ripe=false;
    Game.gates[1]=60;
    TestTrue(TEXT("Only a full barricade can carry bait"),Watch::encode(Game).empty());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelPartyTest,"Lastwatch.Gameplay.Creel.Party",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCreelPartyTest::RunTest(const FString&)
{
    namespace C=Watch::Creel;
    Watch::Match Game;
    Game.setValley(1048);
    for(int32 I=0;I<3;++I) Game.join(I);
    const auto Bank=[&](int32 Slot)
    {
        auto& Keeper=Game.players[Slot];
        Keeper.x=C::Station.x+.4f*(Slot-1);
        Keeper.y=9.58f;
        Keeper.yaw=90;
    };
    auto& A=Game.players[0];
    auto& B=Game.players[1];
    auto& D=Game.players[2];
    Bank(0); Bank(1);
    Game.use(0);
    Game.use(1);
    Game.tick(.25f);
    const auto PlainGauge=C::gauge(A.creel,Game.fishing(0));
    const float Original=C::window(Game.fishing(0),0,false).end;
    D.x=3; D.y=3.62f;
    Game.use(2);
    TestTrue(TEXT("Harvest preserves its timber and leaves a bare bed"),!Game.ripe && Game.wood==6 && !Game.grubs);
    Game.use(2);
    Game.use(2);
    TestTrue(TEXT("Turning roots once extends existing casts for the whole watch"),
        Game.wood==6 && Game.grubs && C::window(Game.fishing(0),0,false).end>Original+.3f);
    const auto NewGauge=C::gauge(A.creel,Game.fishing(0));
    TestTrue(TEXT("Tilling widens the target without jerking the float back"),
        NewGauge.progress==PlainGauge.progress && NewGauge.low==PlainGauge.low && NewGauge.high>PlainGauge.high);
    A.yaw=-90.f;
    B.yaw=-90.f;
    TestTrue(TEXT("Looking away after the cast keeps each line"),Game.canFish(0) && Game.canFish(1));
    Game.tick(.15f);
    Game.use(1);
    TestTrue(TEXT("One keeper's early tap leaves the other line intact"),!B.creel.active() && A.creel.active());
    Game.use(1);
    TestFalse(TEXT("A fresh cast requires facing the float"),B.creel.active());
    B.yaw=90.f;
    Game.use(1);
    for(int32 Frame=0;Frame<420 && (!A.creel.held() || !B.creel.held());++Frame)
    {
        Game.tick(1.f/60);
        for(int32 I=0;I<2;++I)
        {
            const auto Gauge=C::gauge(Game.players[I].creel,Game.fishing(I));
            if(Gauge.bite && FMath::Abs(Gauge.progress-(Gauge.low+Gauge.high)*.5f)<.03f) Game.use(I);
        }
    }
    TestTrue(TEXT("Two independent catches with no inventory sharing"),
        A.creel.held() && B.creel.held() && A.creel.rank==1 && B.creel.rank==1 && !D.creel.held());
    A.x=B.x=8.59f;
    A.y=B.y=0;
    Game.use(0);
    Game.use(1);
    TestTrue(TEXT("Build and repair take priority over spending either fish"),
        A.creel.held() && B.creel.held() && Game.gates[1]==120 && Game.wood==2 && !Game.bait);
    Game.use(0);
    Game.use(1);
    TestTrue(TEXT("Only one bait on a gate, second keeper retains supper"),
        Game.bait==2 && A.creel.code==C::Spent && B.creel.held());
    Bank(2);
    Game.use(2);
    Game.move(2,0,-1.f);
    TestTrue(TEXT("Walking away cancels just the unlanded line"),!D.creel.active() && B.creel.held());
    Bank(2);
    Game.use(2);
    Game.ready(0);
    TestTrue(TEXT("One vote preserves a third player's activity"),D.creel.active());
    Game.ready(1);
    TestTrue(TEXT("A majority starts the watch without waiting for a bite"),
        Game.phase==Watch::Phase::Night && !D.creel.active() && !Game.canFish(2) && B.creel.held());
    B.hp=42;
    Game.tick(.02f);
    TestTrue(TEXT("Supper belongs only to the keeper who saved it"),B.hp==67 && B.creel.code==C::Spent && Game.bait==2);
    Game.nightLeft=.01f;
    Game.tick(.02f);
    TestTrue(TEXT("Only fishing practice survives dawn"),Game.day==2 && Game.ripe && !Game.grubs && !Game.bait &&
        !A.creel.code && !B.creel.code && A.creel.rank==1 && B.creel.rank==1 && !D.creel.rank);
    Game.phase=Watch::Phase::Won;
    Game.day=3;
    Game.choice=1;
    Game.relics=7;
    Game.epilogue=true;
    Game.ready(0); Game.ready(2);
    TestTrue(TEXT("Departure carries each keeper's own skill"),Game.wayline && A.creel.rank==1 &&
        B.creel.rank==1 && !D.creel.rank && !Game.bait && !Game.grubs);
    Game.begin(1048,false);
    TestTrue(TEXT("A fresh watch starts untrained"),!A.creel.rank && !B.creel.rank);
    return true;
}
#endif
