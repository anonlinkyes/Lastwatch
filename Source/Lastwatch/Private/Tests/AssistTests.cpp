#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchPacket.h"
#include "../../ReturnKit.h"

namespace WatchAidChecks
{
    using Watch::Match;
    using Watch::Phase;
    constexpr int Last=Watch::PlayerCount-1;

    static void dusk(Match& town,int guests=1,unsigned seed=1048)
    {
        town.setValley(seed);
        for(int i=0;i<=guests;++i)
        {
            town.join(i);
            town.players[i].y=0;
        }
        for(int i=0;i<=guests;++i) town.ready(i);
        town.spawnTimer=45;
    }

    // Isolate a single target without changing the authority hit/credit path.
    static Watch::Enemy& target(Match& town,float hp=200.f,float x=8.f)
    {
        auto& foe=town.enemies[0];
        foe={};
        foe.x=x;
        foe.hp=hp;
        foe.alive=true;
        foe.engaged=true;
        return foe;
    }

    static bool finish(Match& town,int slot)
    {
        auto& foe=town.enemies[0];
        foe.hp=1;
        if(!town.fire(slot,0,-6) || foe.alive) return false;
        town.tick(.21f);
        return true;
    }

    static bool together(Match& town,int helper,int killer,bool twice=false)
    {
        auto& foe=target(town);
        if(!town.fire(helper,0,-6) || !(foe.hp>0 && foe.hp<200)) return false;
        if(twice)
        {
            town.tick(.21f);
            const float before=foe.hp;
            if(!town.fire(helper,0,-6) || !(foe.hp>0 && foe.hp<before)) return false;
        }
        return finish(town,killer);
    }

    static void dawn(Match& town)
    {
        town.pending=0;
        town.nightLeft=.001f;
        town.tick(.02f);
    }

    static bool mirrors(const Match& town)
    {
        const auto bytes=Watch::encode(town);
        Match copy;
        if(bytes.empty() || !Watch::decode(bytes.data(),int(bytes.size()),copy)) return false;
        for(int i=0;i<Watch::PlayerCount;++i)
        {
            if(!town.players[i].active) continue;
            const auto& old=town.players[i];
            const auto& fresh=copy.players[i];
            if(old.kills!=fresh.kills || old.xp!=fresh.xp || old.rank!=fresh.rank) return false;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAidFinish,"Lastwatch.Gameplay.Assists.Finish",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAidFinish::RunTest(const FString&)
{
    using namespace WatchAidChecks;
    Match town;
    town.fox.owner=0;
    town.fox.points=1;
    dusk(town,Last);
    TestTrue(TEXT("A second shot on the same target counts only once"),together(town,0,Last,true));
    auto& helper=town.players[0];
    TestTrue(TEXT("No advance payout"),!helper.xp && !helper.kills && town.players[Last].xp==1 && mirrors(town));
    TestTrue(TEXT("A guest does not carry pending aid in their kit"),!Watch::ReturnKit::carried(helper).xp);
    const auto snapshot=Watch::encode(town);
    Match peer;
    TestTrue(TEXT("A client sees exactly the ordinary snapshot"),!snapshot.empty() &&
        Watch::decode(snapshot.data(),int(snapshot.size()),peer) && Watch::encode(peer)==snapshot);
    // Advancing the replica alone is a test of what the wire omitted. A
    // real peer receives the paid rank in the next authoritative update.
    dawn(peer);
    TestTrue(TEXT("Unpaid assistance is absent from a decoded frame"),peer.phase==Phase::Day && !peer.players[0].xp);
    dawn(town);
    TestTrue(TEXT("One XP for the helper, one kill for the guest, none for idle keepers"),
        town.phase==Phase::Day && helper.xp==1 && !helper.kills && !helper.charges && !town.fox.bell &&
        town.players[Last].kills==1 && town.players[Last].xp==1 && !town.players[1].xp && mirrors(town));
    // No new damage in the next watch. A previous hit never carries over.
    for(int i=0;i<Watch::PlayerCount;++i) town.ready(i);
    dawn(town);
    TestTrue(TEXT("The same assist cannot be paid twice"),town.day==3 && helper.xp==1 && !helper.kills);

    Match burn;
    dusk(burn);
    auto& foe=target(burn);
    burn.players[0].charges=1;
    burn.select(0,1);
    TestTrue(TEXT("Fire rounds light the foe"),burn.fire(0,0,-6) && foe.burn>0);
    burn.tick(.2f);
    TestTrue(TEXT("A second keeper lands the last shot"),finish(burn,1));
    dawn(burn);
    TestTrue(TEXT("Burn ticks never multiply an assist"),burn.players[0].xp==1 && !burn.players[0].kills);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAidLimit,"Lastwatch.Gameplay.Assists.Limits",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAidLimit::RunTest(const FString&)
{
    using namespace WatchAidChecks;
    for(int kills=0;kills<=6;++kills)
    {
        Match town;
        dusk(town);
        for(int i=0;i<3;++i)
            if(!together(town,0,1)) { AddError(TEXT("Prepare three assisted kills")); return false; }
        for(int i=0;i<kills;++i)
        {
            target(town);
            if(!finish(town,0)) { AddError(TEXT("Prepare ordinary finishes")); return false; }
        }
        const auto& p=town.players[0];
        TestTrue(TEXT("Kills pay fully before dawn"),p.kills==kills && p.rank==1+kills/5 && p.xp==kills%5);
        dawn(town);
        const int total=kills+(kills<4 ? 2:kills==4 ? 1:0);
        TestTrue(TEXT("Up to two assists toward the first five XP only"),p.kills==kills &&
            p.rank==1+total/5 && p.xp==total%5 && town.players[1].xp==3 && mirrors(town));
    }
    Match heavy;
    dusk(heavy);
    TestTrue(TEXT("Assist before the warden"),together(heavy,0,1));
    TestTrue(TEXT("Two distinct targets"),together(heavy,0,1));
    target(heavy).kind=2;
    TestTrue(TEXT("Finish a warden personally"),finish(heavy,0));
    target(heavy);
    TestTrue(TEXT("Another ordinary finish"),finish(heavy,0));
    dawn(heavy);
    TestTrue(TEXT("Three warden XP leave room for one assist after a normal kill"),
        heavy.players[0].rank==2 && !heavy.players[0].xp && heavy.players[0].kills==2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAidShield,"Lastwatch.Gameplay.Assists.Shields",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAidShield::RunTest(const FString&)
{
    using namespace WatchAidChecks;
    Match town;
    dusk(town);
    auto& caster=town.players[0];
    auto& ally=town.players[1];
    ally.x=3.8f;
    TestTrue(TEXT("Cast a ward over a teammate"),town.cast(0,0,0));
    target(town,80,4.6f);
    town.tick(.01f);
    town.tick(1.f);
    town.tick(.1f);
    TestTrue(TEXT("Two strikes against one shield"),ally.hp==90 && caster.hp==100 && caster.practice.marks[0]==1);
    dawn(town);
    TestTrue(TEXT("One award per cast"),caster.xp==1 && !caster.kills && !ally.xp);
    town.ready(0);
    town.ready(1);
    town.spawnTimer=45;
    target(town,80,4.6f);
    town.tick(.01f);
    TestTrue(TEXT("The old ward is still briefly live"),ally.hp==95);
    town.enemies[0].alive=false;
    for(int i=0;i<6;++i) town.tick(1.f);
    TestTrue(TEXT("Another cast earns a fresh chance"),town.cast(0,0,0));
    target(town,80,4.6f);
    town.tick(.01f);
    dawn(town);
    TestTrue(TEXT("A single cast cannot pay twice across dawn"),caster.xp==2 && caster.practice.marks[0]==2);

    Match self;
    dusk(self);
    self.players[1].x=7;
    TestTrue(TEXT("Ward yourself"),self.cast(0,0,0));
    target(self,80,2.35f);
    self.tick(.01f);
    TestTrue(TEXT("Self ward still blocks and trains"),self.players[0].hp==95 && self.players[0].practice.marks[0]==1);
    dawn(self);
    TestTrue(TEXT("Self only is not an assist"),!self.players[0].xp);

    // Equal effects do not stack. Prefer the nearest light and break
    // exact ties in watch order. A protected keeper's own ward is closer.
    for(int mode=0;mode<3;++mode)
    {
        Match overlap;
        dusk(overlap,2);
        overlap.players[1].x=mode==0 ? 1.7f:2.4f;
        overlap.players[2].x=3.8f;
        TestTrue(TEXT("Overlap two ward circles"),overlap.cast(0,0,0) && overlap.cast(1,0,0));
        if(mode==2) TestTrue(TEXT("Target casts too"),overlap.cast(2,0,0));
        target(overlap,80,4.6f);
        overlap.tick(.01f);
        TestTrue(TEXT("Only one reduction, practice intact"),overlap.players[2].hp==95 &&
            overlap.players[0].practice.marks[0]==1 && overlap.players[1].practice.marks[0]==1);
        dawn(overlap);
        TestTrue(TEXT("At most one effective assist, no self award"),overlap.players[0].xp==(mode==0 ? 1:0) &&
            overlap.players[1].xp==(mode==1 ? 1:0) && !overlap.players[2].xp);
    }

    for(int guests:{0,1})
    {
        Match beacon;
        dusk(beacon,guests);
        auto& keeper=beacon.players[0];
        keeper.x=-2.95f;
        keeper.crouch=1;
        keeper.duck=true;
        if(guests) beacon.players[1].x=21;
        TestTrue(TEXT("Cover the beacon while hidden"),beacon.cast(0,0,0));
        target(beacon,80,1.3f);
        beacon.tick(.01f);
        TestTrue(TEXT("Ward only protects the beacon"),beacon.core==95 && keeper.hp==100);
        dawn(beacon);
        TestTrue(TEXT("The beacon earns an assist in a team only"),keeper.xp==guests && !keeper.kills);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAidScope,"Lastwatch.Gameplay.Assists.Scope",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAidScope::RunTest(const FString&)
{
    using namespace WatchAidChecks;
    Match town;
    dusk(town);
    TestTrue(TEXT("A guest helps once"),together(town,1,0));
    target(town);
    TestTrue(TEXT("A guest also chips a second target"),town.fire(1,0,-6));
    town.leave(1);
    town.join(1);
    TestTrue(TEXT("Someone else fills the same post"),finish(town,0));
    dawn(town);
    TestTrue(TEXT("No pending or in-progress credit transferred"),town.players[0].kills==2 && !town.players[1].xp);

    Match lost;
    dusk(lost);
    TestTrue(TEXT("Assist in an unsuccessful watch"),together(lost,1,0));
    lost.core=0;
    dawn(lost);
    TestTrue(TEXT("A failed defense only pays the actual kill"),lost.phase==Phase::Lost &&
        lost.players[0].xp==1 && !lost.players[1].xp);

    Match waves;
    dusk(waves,1,0);
    TestTrue(TEXT("An ordinary wave kill"),together(waves,0,1));
    dawn(waves);
    TestTrue(TEXT("Classic rewards remain unchanged"),waves.phase==Phase::Day && !waves.players[0].xp && waves.players[1].xp==1);

    Match stray;
    dusk(stray);
    auto& foe=target(stray);
    TestTrue(TEXT("One keeper wounds a prowler"),stray.fire(1,0,-6));
    foe.burn=1;
    foe.source=-1;
    foe.hp=.005f;
    stray.tick(.2f);
    TestFalse(TEXT("A sourceless burn finishes it"),foe.alive);
    target(stray);
    TestTrue(TEXT("A new enemy reuses that position"),finish(stray,0));
    dawn(stray);
    TestTrue(TEXT("No credit for the trap or a recycled target"),!stray.players[1].xp && stray.players[0].xp==1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAidEnding,"Lastwatch.Gameplay.Assists.Ending",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAidEnding::RunTest(const FString&)
{
    using namespace WatchAidChecks;
    for(bool away:{false,true})
    {
        Match town;
        town.day=3;
        town.relics=7;
        town.choice=1;
        if(away)
        {
            town.wayline=true;
            town.relays=7;
            town.relayLane=2;
        }
        dusk(town,1,away ? Watch::Wayline::nextSeed(1048):1048u);
        town.homeSeed=1048;
        town.players[1].xp=4;
        TestTrue(TEXT("A final assist before dawn"),together(town,1,0));
        dawn(town);
        TestTrue(TEXT("A winning dawn pays immediately and appears in the world frame"),town.phase==Phase::Won &&
            town.players[1].rank==2 && town.players[1].xp==0 && !town.players[1].kills && mirrors(town));
        if(!away)
        {
            town.ready(0);
            town.ready(1);
            TestTrue(TEXT("Expedition carries the paid rank without another assist"),town.wayline &&
                town.players[1].rank==2 && town.players[1].xp==0);
        }
    }
    return true;
}
#endif
