#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchPacket.h"
#include <limits>

namespace ExchangeChecks
{
    using Watch::Match;
    using Watch::Player;
    using Act=Watch::Action;
    using Who=Watch::Speaker;
    using How=Watch::Delivery;
    namespace Boot=Watch::LastBoot;
    namespace Song=Watch::JoSong;
    namespace Link=Watch::FerryLink;

    // Place the keeper within normal reach and let collision and the
    // ordinary action handler decide which interaction actually wins.
    static void visit(Match& m,int slot,float x,float y,Act input=Act::Use)
    {
        m.players[slot].x=x;
        m.players[slot].y=y;
        m.move(slot,0,0);
        m.act(slot,input);
    }

    static void camp(Match& m,int slot)
    {
        const auto tent=m.map.camp;
        visit(m,slot,tent.x,tent.y+(tent.y>0 ? -1.92f:1.92f));
    }

    static void board(Match& m,int slot,Act input=Act::Use)
    {
        const auto post=Watch::Reclaim::spot(m.map,Watch::Reclaim::Board);
        visit(m,slot,post.x,post.y-1.23f,input);
    }

    static bool spoken(const Player& p,Who actor,How tone,float duration,int day=1)
    {
        const auto line=Watch::dialogue(p,day);
        return line.actor==actor && line.tone==tone && line.seconds==duration;
    }

    static bool quiet(const Player& p,int day=1)
    {
        return spoken(p,Who::Nobody,How::Neutral,0,day);
    }

    static bool mirrors(const Match& m,int slot)
    {
        const auto bytes=Watch::encode(m);
        Match peer;
        if(bytes.empty() || !Watch::decode(bytes.data(),int(bytes.size()),peer)) return false;
        const auto line=Watch::dialogue(m.players[slot],m.day);
        return spoken(peer.players[slot],line.actor,line.tone,line.seconds,peer.day) &&
            peer.hud(slot).notice==m.hud(slot).notice;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchExchangeVisitors,"Lastwatch.Gameplay.Exchange.Visitors",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchExchangeVisitors::RunTest(const FString&)
{
    using namespace ExchangeChecks;
    for(unsigned seed=1048;seed<=1051;++seed)
    {
        Match m;
        m.setValley(seed);
        m.join(0); m.join(1);
        auto& p=m.players[0];
        auto& guest=m.players[1];
        visit(m,0,2.f,-3.24f);
        camp(m,1);
        TestTrue(TEXT("Mira and Ada can address different keepers at once"),
            spoken(p,Who::Mira,How::Resolve,9) && p.noticeTime==9 &&
            spoken(guest,Who::Ada,How::Worried,9) && guest.noticeTime==9 &&
            mirrors(m,0) && mirrors(m,1));
        TestTrue(TEXT("Only the visitor to Mira gets charges"),
            p.charges==8 && p.talked==1 && !guest.charges && !guest.talked);
        m.move(0,-.30f,2.5f);
        m.tick(.875f);
        const auto before=Watch::encode(m);
        for(int i=0;i<60;++i)
            if(!spoken(p,Who::Mira,How::Resolve,9) || !spoken(guest,Who::Ada,How::Worried,9))
            {
                AddError(TEXT("A lingering notice changed the acting cue"));
                return false;
            }
        TestTrue(TEXT("Reading acting direction changes neither the timer nor inventory"),
            p.noticeTime>8 && p.noticeTime<8.2f && before==Watch::encode(m) && p.charges==8 && mirrors(m,0));
        m.act(0,Act::MakeSlate);
        m.act(0,Act::MakeLog);
        TestTrue(TEXT("Crafting interrupts one line. The other listener still hears Ada"),
            quiet(p) && p.charges==4 && p.slate.upgrades==3 &&
            spoken(guest,Who::Ada,How::Worried,9));
        visit(m,0,2.f,-3.24f);
        TestTrue(TEXT("A repeated conversation writes the log without duplicating the daily rounds"),
            p.charges==4 && p.slate.rumors==1 && p.noticeTime==9 && spoken(p,Who::Mira,How::Resolve,9));
        camp(m,0);
        TestTrue(TEXT("Ada takes over and writes her own rumor"),
            p.slate.rumors==9 && p.charges==4 && spoken(p,Who::Ada,How::Worried,9) && mirrors(m,0));
        const int last=p.notice;
        for(int i=0;i<10;++i) m.tick(1.f);
        TestTrue(TEXT("An old notice id cannot keep either face talking"),
            p.notice==last && p.noticeTime==0 && quiet(p) && quiet(guest) && mirrors(m,0));
        m.relics=7;
        visit(m,0,Watch::Wild::Well.x+1.61f,Watch::Wild::Well.y,Act::Reserve);
        visit(m,1,Watch::Wild::Well.x+1.61f,Watch::Wild::Well.y,Act::Reserve);
        camp(m,0);
        TestTrue(TEXT("The chalk note left by the absent camp is silent"),
            m.choice==2 && p.noticeTime>0 && quiet(p) && mirrors(m,0));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchExchangeOrders,"Lastwatch.Gameplay.Exchange.Orders",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchExchangeOrders::RunTest(const FString&)
{
    using namespace ExchangeChecks;
    for(const auto choice:{Act::FitSole,Act::FitSplint})
    {
        Match m;
        m.setValley(1048);
        m.join(0); m.join(1);
        auto& p=m.players[0];
        auto& guest=m.players[1];
        const int wood=m.wood;
        for(int i=1;i<=3;++i)
        {
            board(m,0);
            const How tone=i==3 ? How::Warm:How::Resolve;
            TestTrue(TEXT("Bram confirms a shared order without paying it before dawn"),
                spoken(p,Who::Bram,tone,5) && spoken(guest,Who::Bram,tone,5) &&
                p.noticeTime==5 && guest.noticeTime==5 && m.stores.order==i%3 &&
                m.wood==wood && !m.stores.iron && mirrors(m,1));
        }
        visit(m,0,2.f,-3.24f);
        visit(m,0,4.3f,-2.72f,Act::Bond);
        m.act(0,Act::Guard);
        const auto rack=m.map.decor[Boot::RackSite];
        const auto beam=m.map.decor[Boot::BeamSite];
        visit(m,1,rack.x,rack.y-1.23f);
        TestTrue(TEXT("A discovery away from the carpenter is silent"),quiet(guest) && guest.boot==Boot::Patterns);
        visit(m,1,beam.x+.94f,beam.y+.84f);
        TestTrue(TEXT("Pip only brings the keeper to Bram"),quiet(guest) && guest.boot==Boot::Both);
        board(m,1,choice);
        TestTrue(TEXT("Only the guest who chose the fitting gets Bram's close reply"),
            spoken(guest,Who::Bram,How::Warm,7) && guest.noticeTime==7 && quiet(p) &&
            guest.boot==(choice==Act::FitSole ? Boot::Sole:Boot::Splint) &&
            !p.boot && !guest.charges && !m.stores.order && mirrors(m,1));
        m.day=3;
        board(m,1);
        TestTrue(TEXT("The boarded shop on day three leaves a silent notice"),
            guest.noticeTime>0 && m.hud(1).notice.find("boarded up")!=std::string::npos &&
            quiet(guest,m.day) && !m.stores.order && mirrors(m,1));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchExchangeHatch,"Lastwatch.Gameplay.Exchange.Hatch",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchExchangeHatch::RunTest(const FString&)
{
    using namespace ExchangeChecks;
    Match m;
    m.setValley(1048);
    m.join(0);
    auto& p=m.players[0];
    visit(m,0,Song::X,-10.8f);
    TestTrue(TEXT("Jo asks at the serving hatch"),p.song==Song::Asked &&
        spoken(p,Who::Jo,How::Warm,Song::NoticeSeconds) && p.noticeTime==Song::NoticeSeconds && mirrors(m,0));
    visit(m,0,-3.5f,-4.6f);
    TestTrue(TEXT("Finding the chair interrupts Jo without making another character speak"),quiet(p) && p.memories==Song::Chair);
    visit(m,0,6.85f,1.6f);
    TestTrue(TEXT("A recorded voice is not a live speaker"),quiet(p) && Song::both(p.memories));
    visit(m,0,Song::X,-10.8f);
    TestTrue(TEXT("Jo recognizes the answer and takes a different tone"),
        p.song==Song::Learned && spoken(p,Who::Jo,How::Worried,Song::NoticeSeconds) && mirrors(m,0));
    m.act(0,Act::Use);
    TestTrue(TEXT("Jo is warm on the return visit"),spoken(p,Who::Jo,How::Warm,Song::NoticeSeconds));
    m.act(0,Act::Ready);
    TestTrue(TEXT("Dusk ends even a fresh exchange"),m.phase==Watch::Phase::Night && quiet(p) && p.noticeTime==0);
    p.magic.energy=23;
    m.act(0,Act::Cast);
    TestTrue(TEXT("An automatic helping is a benefit, not a conversation"),
        p.song==Song::Spent && p.notice==Song::Receive && p.magic.ward>0 && quiet(p) && mirrors(m,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchExchangeTape,"Lastwatch.Gameplay.Exchange.Tape",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchExchangeTape::RunTest(const FString&)
{
    using namespace ExchangeChecks;
    Match m;
    m.setValley(1048);
    m.join(0);
    auto& p=m.players[0];
    p.letters=Watch::Letters::All;
    visit(m,0,2.f,-3.24f);
    m.act(0,Act::Use);
    TestTrue(TEXT("Mira asks about Kit without giving a second gift"),
        p.link==Link::Asked && spoken(p,Who::Mira,How::Worried,10) && p.noticeTime==10 &&
        p.charges==8 && mirrors(m,0));
    visit(m,0,6.85f,1.6f);
    TestTrue(TEXT("The original radio recording takes precedence"),quiet(p) && p.link==Link::Asked);
    m.act(0,Act::Use);
    TestTrue(TEXT("Mira does not speak along with Kit's tape"),
        p.link==Link::Heard && p.noticeTime>0 && quiet(p) && mirrors(m,0));
    visit(m,0,2.f,-3.24f,Act::KeepLink);
    TestTrue(TEXT("The decision returns to Mira"),
        p.link==Link::Kept && spoken(p,Who::Mira,How::Worried,10) && mirrors(m,0));
    m.act(0,Act::Ready);
    p.hp=67;
    m.act(0,Act::Cast);
    TestTrue(TEXT("The night report does not trigger a second conversation"),
        p.link==Link::MendUsed && p.hp==95 && p.noticeTime>0 && quiet(p));
    m.nightLeft=.001f;
    m.tick(.025f);
    camp(m,0);
    TestTrue(TEXT("Showing the broken link to Ada changes her delivery"),
        p.link==Link::MendUsed && spoken(p,Who::Ada,How::Warm,9) && mirrors(m,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchExchangeSilence,"Lastwatch.Gameplay.Exchange.Silence",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchExchangeSilence::RunTest(const FString&)
{
    using namespace ExchangeChecks;
    Match m;
    m.setValley(1048);
    m.join(0);
    visit(m,0,2.f,-3.24f);
    const Player active=m.players[0];
    Player p=active;
    p.active=false;
    TestTrue(TEXT("Vacant slot"),quiet(p));
    p.active=true;
    p.hp=0;
    TestTrue(TEXT("Fallen listener"),quiet(p));
    p=active;
    for(float time:{0.f,-1.f,std::numeric_limits<float>::quiet_NaN()})
    {
        p.noticeTime=time;
        TestTrue(TEXT("Missing or expired duration"),quiet(p));
    }
    p=active;
    for(int invalid:{-1,0,Song::ReceiveCoil+1,255,256,std::numeric_limits<int>::max()})
    {
        p.notice=invalid;
        TestTrue(TEXT("Unknown notice id"),quiet(p));
    }
    visit(m,0,3.f,2.8f);
    TestTrue(TEXT("Inventory feedback replaces the line immediately"),
        !m.ripe && m.players[0].noticeTime>0 && quiet(m.players[0]) && mirrors(m,0));
    return true;
}
#endif
