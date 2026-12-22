#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../ReturnKit.h"
#include "../../WatchPacket.h"

namespace NightArrivalChecks
{
    using Watch::Match;
    using Watch::Player;
    using Watch::Phase;

    static void setup(Match& town,unsigned seed,bool away,int day)
    {
        town.setValley(away ? Watch::Wayline::nextSeed(seed) : seed);
        town.day=day;
        if(away)
        {
            town.homeSeed=seed;
            town.wayline=true;
            town.relics=7;
            town.choice=1;
            town.relays=(1<<day)-1;
            town.relayLane=day-1;
        }
        town.join(0);
        town.ready(0);
        town.spawnTimer=30;
    }

    static void breach(Match& town,int kind)
    {
        auto& intruder=town.enemies[0];
        intruder.alive=true;
        intruder.engaged=true;
        intruder.attack=.009f;
        intruder.x=1.35f;
        intruder.y=0;
        intruder.kind=kind;
    }

    static bool walkable(const Match& town,int slot)
    {
        const auto& p=town.players[slot];
        if(!p.active || p.x<-6 || p.x>1.7f || p.x*p.x+p.y*p.y>64.f ||
           p.x*p.x+p.y*p.y<1.33f*1.33f || FMath::Square(p.x-3)+FMath::Square(p.y+4)<1.f) return false;
        float x=p.x,y=p.y;
        Watch::Wild::pushOut(town.map,x,y,.5f);
        if(x!=p.x || y!=p.y) return false;
        for(const auto& other:town.players)
            if(other.active && &other!=&p && FMath::Square(other.x-x)+FMath::Square(other.y-y)<.99f) return false;
        return true;
    }

    static bool mirrors(const Match& town)
    {
        const auto bytes=Watch::encode(town);
        Match peer;
        if(bytes.empty() || !Watch::decode(bytes.data(),int(bytes.size()),peer)) return false;
        for(int i=0;i<Watch::PlayerCount;++i)
        {
            const auto& a=town.players[i];
            const auto& b=peer.players[i];
            if(a.active!=b.active || (a.active && (FMath::Abs(a.x-b.x)>.003f || FMath::Abs(a.y-b.y)>.003f ||
               a.rank!=b.rank || a.xp!=b.xp || a.kills!=b.kills || a.notice!=b.notice))) return false;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchNightJoinBreach,"Lastwatch.Gameplay.NightJoin.Breach",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchNightJoinBreach::RunTest(const FString&)
{
    using namespace NightArrivalChecks;
    for(bool away:{false,true}) for(int kind:{0,1,2})
    {
        Match town;
        setup(town,1048,away,kind==2?3:2);
        town.players[0].x=17;
        breach(town,kind);
        if(!TestTrue(TEXT("Join a live breach"),town.phase==Phase::Night && town.join(1))) return false;
        auto& guest=town.players[1];
        TestTrue(TEXT("A new keeper enters with the ordinary starter kit and no travel banner"),
            walkable(town,1) && !guest.notice && !guest.noticeTime && !guest.xp && !guest.kills &&
            guest.rank==1 && !guest.charges && guest.weapon==0 && guest.other==12 &&
            guest.owned==Watch::Arsenal::Starter && guest.ammo==guest.capacity() && mirrors(town));

        // The very same strike lands on someone at the old fixed post.
        Match exposed=town;
        exposed.players[1].x=1.7f; exposed.players[1].y=1.1f;
        exposed.tick(.02f);
        TestTrue(TEXT("Control at the front post is in the existing swing"),exposed.players[1].hp<100);
        TestTrue(TEXT("The attack was neither interrupted nor delayed by joining"),
            town.enemies[0].engaged && town.enemies[0].attack==.009f);
        town.tick(.02f);
        TestTrue(TEXT("Fresh keeper has space to respond on the first update"),
            guest.hp==100 && !guest.hurt && !guest.magic.ward && mirrors(town));
    }

    Match daylight;
    setup(daylight,1048,true,1);
    daylight.nightLeft=.005f;
    daylight.tick(.02f);
    daylight.join(1);
    TestTrue(TEXT("A daylight outpost arrival retains the personal story and usual post"),
        daylight.phase==Phase::Day && daylight.players[1].x==1.7f && daylight.players[1].y==1.1f &&
        daylight.hud(1).notice==Watch::Wayline::arrival(daylight.seed) && mirrors(daylight));

    Match waves;
    setup(waves,0,false,3);
    breach(waves,2);
    waves.join(1);
    TestTrue(TEXT("Legacy wave mode keeps fixed posts"),
        waves.players[1].x==1.7f && waves.players[1].y==1.1f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchNightJoinPosts,"Lastwatch.Gameplay.NightJoin.Posts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchNightJoinPosts::RunTest(const FString&)
{
    using namespace NightArrivalChecks;
    Match quiet;
    setup(quiet,65872,false,3);
    quiet.enemies[0].alive=true;
    quiet.enemies[0].x=9;
    for(int i=1;i<Watch::PlayerCount;++i)
    {
        quiet.join(i);
        TestTrue(TEXT("Safe normal post stays fixed even during a night"),
            quiet.players[i].x==1.7f && quiet.players[i].y==((i+1)/2)*(i%2?1.1f:-1.1f));
    }
    quiet.leave(1);
    quiet.players[2].y=1.1f;
    quiet.join(1);
    TestTrue(TEXT("Replacing an occupied post moves the newcomer alone"),
        quiet.players[2].x==1.7f && quiet.players[2].y==1.1f && walkable(quiet,1));

    bool safe=true;
    for(unsigned seed=1;seed<=512 && safe;++seed)
    {
        Match town;
        setup(town,seed,(seed&4)!=0,3);
        breach(town,2);
        Match same=town;
        for(int i=1;i<Watch::PlayerCount;++i)
        {
            if(!town.join(i) || !same.join(i)) { safe=false; break; }
            const auto& p=town.players[i];
            safe&=walkable(town,i) && same.players[i].x==p.x && same.players[i].y==p.y &&
                FMath::Square(p.x-1.35f)+FMath::Square(p.y)>=4.6f*4.6f-.001f;
        }
        safe&=town.count()==10 && mirrors(town);
    }
    TestTrue(TEXT("All nine guests fit clear of a warden, each other and scenery across 512 worlds"),safe);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchNightJoinReturn,"Lastwatch.Gameplay.NightJoin.Return",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchNightJoinReturn::RunTest(const FString&)
{
    using namespace NightArrivalChecks;
    struct Token
    {
        unsigned tag=0;
        bool IsValid() const { return tag!=0; }
        bool operator==(const Token& other) const { return tag==other.tag; }
    };
    const Token key{1};
    Watch::ReturnKit::Locker<Token> locker;
    Match town;
    setup(town,1048,true,3);
    town.join(1);
    auto& old=town.players[1];
    old.rank=2; old.xp=3; old.kills=8; old.charges=4; old.hp=53; old.ammo=5;
    old.x=16; old.y=4;
    locker.hold(town,1,&key,10.);
    town.leave(1);
    breach(town,2);
    if(!TestTrue(TEXT("New guest takes the free slot, original keeper returns to the next post"),
        locker.join(town,nullptr,11.)==1 && locker.join(town,&key,12.)==2)) return false;
    const auto& restored=town.players[2];
    TestTrue(TEXT("Threat-aware placement does not copy kits or heal a returning defender"),
        walkable(town,1) && walkable(town,2) && old.rank==1 && !old.xp && !old.kills && !old.charges &&
        restored.rank==2 && restored.xp==3 && restored.kills==8 && restored.charges==4 &&
        restored.hp==53 && restored.ammo==5 && mirrors(town));
    return true;
}
#endif
