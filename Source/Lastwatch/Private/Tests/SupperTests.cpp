#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../Dawn.h"
#include "../../ReturnKit.h"
#include "../../WatchPacket.h"

namespace SupperChecks
{
    namespace Song=Watch::JoSong;
    using Match=Watch::Match;
    using Player=Watch::Player;
    using Phase=Watch::Phase;

    static void kitchen(Player& p)
    {
        p.x=Song::X; p.y=-10.87f; p.yaw=-90;
    }
    static void clue(Match& town,int slot,int site)
    {
        auto& p=town.players[slot];
        const auto at=Watch::Wild::Stories[site];
        p.x=at.x; p.y=at.y;
        town.use(slot);
    }
    static void trained(Player& p)
    {
        p.memories=Song::Chair|Song::Radio;
        p.song=Song::Learned;
    }
    static bool sent(const Match& town)
    {
        const auto packet=Watch::encode(town);
        if(packet.empty()) return false;
        Match replica;
        if(!Watch::decode(packet.data(),int(packet.size()),replica)) return false;
        for(int id=0;id<Watch::PlayerCount;++id)
        {
            const auto& from=town.players[id];
            const auto& to=replica.players[id];
            if(!from.active) continue;
            if(from.song!=to.song || from.memories!=to.memories || from.slate.visited!=to.slate.visited ||
               from.notice!=to.notice || from.magic.energy!=to.magic.energy) return false;
        }
        return true;
    }
    struct Guest
    {
        int index=0;
        bool IsValid() const { return index>0; }
        bool operator==(const Guest& other) const { return index==other.index; }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoKitchen,"Lastwatch.Gameplay.Supper.Window",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchJoKitchen::RunTest(const FString&)
{
    using namespace SupperChecks;
    Match town;
    town.join(0);
    auto& p=town.players[0];
    // Include both lateral extremes of the route used by the input study.
    // A relic, dispatch or letter interaction always has first refusal.
    bool accessible=true;
    for(unsigned seed=1;seed<=4096 && accessible;++seed)
    {
        town.setValley(seed);
        for(float drift:{-.21f,.21f})
        {
            p=Player{};
            p.active=true; p.yaw=-90;
            p.x=Song::X+drift; p.y=-6.41f;
            for(int step=0;step<23;++step) town.move(0,0,-.20f);
            town.use(0);
            accessible=p.y< -10.77f && p.song==Song::Asked && p.notice==Song::Question &&
                !p.memories && !p.letters && !town.relics;
            if(!accessible) break;
        }
    }
    TestTrue(TEXT("Reach the hatch without spending a relic or disturbing nearby objects across 4096 seeds"),accessible);
    kitchen(p);
    town.setValley(0);
    TestFalse(TEXT("Original waves have no kitchen quest"),Song::hatch(town,p));
    town.setValley(1048); town.wayline=true;
    TestFalse(TEXT("No accidental quest in a different settlement"),Song::hatch(town,p));
    town.wayline=false; town.phase=Phase::Night;
    TestFalse(TEXT("Shutter closes at night"),Song::hatch(town,p));
    town.phase=Phase::Day; town.recall=true;
    TestFalse(TEXT("No interruption during recall"),Song::hatch(town,p));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoStory,"Lastwatch.Gameplay.Supper.Story",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchJoStory::RunTest(const FString&)
{
    using namespace SupperChecks;
    for(int first:{int(Watch::Mercy::Chair),int(Watch::Mercy::Radio)})
    for(int before=0;before<=2;++before)
    {
        Match town;
        town.setValley(529);
        town.join(0); town.join(1);
        auto& p=town.players[1];
        const int second=first==Watch::Mercy::Chair ? Watch::Mercy::Radio : Watch::Mercy::Chair;
        if(before>0) clue(town,1,first);
        if(before==2) clue(town,1,second);
        kitchen(p);
        TestTrue(TEXT("An ordinary use prompt invites the guest"),town.hud(1).prompt.find("Jo")!=std::string::npos);
        town.use(1);
        TestTrue(TEXT("The first visit never skips the question"),
            p.song==Song::Asked && p.notice==Song::Question && p.noticeTime==Song::NoticeSeconds && sent(town));
        if(before<2)
        {
            if(!before)
            {
                clue(town,1,first);
                TestTrue(TEXT("First stop shows the second child's marks or the missing words"),town.hud(1).notice==Song::clue(first));
            }
            kitchen(p); town.use(1);
            TestTrue(TEXT("One clue alone never awards a serving"),p.song==Song::Asked && !Song::both(p.memories));
            clue(town,1,second);
            TestTrue(TEXT("Second stop remembers both families"),town.hud(1).notice==Song::clue(second));
        }
        kitchen(p); town.use(1);
        TestTrue(TEXT("Both discovery orders work without sound, crafting, Pip or an owned story item"),
            p.song==Song::Learned && p.notice==Song::Reply && !p.slate.upgrades && !p.letters &&
            !town.choice && !town.relics && town.fox.owner<0 && !town.players[0].song &&
            std::string(Song::journal(p)).find("Mum")!=std::string::npos && sent(town));
        town.use(1);
        TestTrue(TEXT("A return visit changes the conversation"),p.notice==Song::Chorus && p.song==Song::Learned);
        for(int choice=0;choice<4;++choice)
            for(int earlier=0;earlier<choice;++earlier)
                TestTrue(TEXT("Each well outcome has its own reply"),std::string(Song::supper(choice))!=Song::supper(earlier));
        // The four-site revelation still has its own notice. A repeat use
        // of the radio is reserved for Kit's tape when Mira has requested it.
        clue(town,1,Watch::Mercy::Case);
        clue(town,1,Watch::Mercy::Dispatch);
        TestTrue(TEXT("Hal's final call remains intact"),town.hud(1).notice==Watch::Mercy::reveal(Watch::Mercy::All).notice);
        p.letters=Watch::Letters::All;
        p.link=Watch::FerryLink::Asked;
        clue(town,1,Watch::Mercy::Radio);
        TestTrue(TEXT("The other radio thread still works"),p.link==Watch::FerryLink::Heard && p.song==Song::Learned);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoHelping,"Lastwatch.Gameplay.Supper.Helping",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchJoHelping::RunTest(const FString&)
{
    using namespace SupperChecks;
    Match town;
    town.setValley(926); town.join(0);
    auto& p=town.players[0]; trained(p);
    p.magic.energy=18;
    TestTrue(TEXT("No spending at the practice coat or in daylight"),!town.cast(0,0,0) &&
        p.magic.energy==18 && p.song==Song::Learned);
    town.ready(0);
    p.magic.energy=17;
    TestTrue(TEXT("A shortfall above twelve fails normally"),!town.cast(0,0,0) &&
        p.song==Song::Learned && p.magic.energy==17 && !p.casts);
    p.magic.energy=18; p.reload=.5f;
    TestFalse(TEXT("A reload still blocks the cast"),town.cast(0,0,0));
    p.reload=0; p.magic.cooldown=.2f;
    TestFalse(TEXT("A spell cooldown still applies"),town.cast(0,0,0));
    p.magic.cooldown=0; p.spell=8; p.hp=float(Watch::Resonance::bloodPrice(8));
    TestTrue(TEXT("A song cannot substitute for health"),!town.cast(0,0,0) &&
        p.song==Song::Learned && p.magic.energy==18);
    p.hp=100; p.spell=7; p.magic.energy=36;
    TestTrue(TEXT("No borrowing around a mastery lock"),!town.cast(0,0,0) &&
        p.song==Song::Learned && p.magic.energy==36);
    p.spell=0; p.magic.energy=30;
    TestTrue(TEXT("Full price does not spend the song"),town.cast(0,0,0) && !p.magic.energy &&
        p.song==Song::Learned && p.casts==1);
    p.magic.cooldown=p.castLock=0; p.magic.energy=18;
    TestTrue(TEXT("Exactly twelve light can finish a real ward"),town.cast(0,0,0) && !p.magic.energy &&
        p.magic.ward>0 && p.song==Song::Spent && p.casts==2 && p.notice==Song::Receive && sent(town));
    p.magic.cooldown=p.castLock=0; p.magic.energy=29;
    TestTrue(TEXT("A second request fails, even for one light"),!town.cast(0,0,0) && p.magic.energy==29);
    town.nightLeft=.001f; town.tick(.02f);
    TestTrue(TEXT("Restore at dawn with no replayed helping notice"),p.song==Song::Learned &&
        p.notice<Song::Question && town.day==2 && sent(town));
    town.ready(0); p.spell=8; p.magic.energy=23; p.hp=65;
    TestTrue(TEXT("Next night still charges the blood price and a miss earns no practice"),
        town.cast(0,0,40) && p.hp==65-Watch::Resonance::bloodPrice(8) &&
        !p.magic.energy && !p.practice.marks[4] && p.song==Song::Spent);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoCompany,"Lastwatch.Gameplay.Supper.Company",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchJoCompany::RunTest(const FString&)
{
    using namespace SupperChecks;
    Match town;
    town.setValley(118);
    town.join(0); town.join(1); town.join(2);
    auto& p=town.players[0];
    auto& a=town.players[1]; auto& b=town.players[2];
    p.x=9; p.y=0; a.x=11; a.y=0; b.x=6; b.y=0;
    trained(a); trained(b);
    town.gates[1]=60;
    town.ready(0); town.ready(2);
    TestTrue(TEXT("An intact gate excludes the nearer voice"),Song::donor(town,0,2)==2);
    b.x=4.99f;
    TestEqual(TEXT("Beyond four metres"),Song::donor(town,0,2),-1);
    b.x=5;
    TestEqual(TEXT("Exactly four metres"),Song::donor(town,0,2),2);
    b.hp=0;
    TestEqual(TEXT("Only a standing donor can give"),Song::donor(town,0,2),-1);
    b.hp=100; town.gates[1]=0;
    TestEqual(TEXT("Nearest living keeper"),Song::donor(town,0,2),1);
    b.x=7;
    TestEqual(TEXT("Stable slot resolves ties"),Song::donor(town,0,2),1);
    trained(p);
    TestEqual(TEXT("Spend the caster's own helping first"),Song::donor(town,0,2),0);
    p.song=Song::Stranger;
    p.magic.energy=17;
    TestTrue(TEXT("Two offers never stack"),!town.cast(0,0,0) && a.song==Song::Learned && b.song==Song::Learned);
    p.magic.energy=23; p.hp=60;
    p.letters=Watch::Letters::All; p.link=Watch::FerryLink::Kept;
    a.magic.energy=5;
    TestTrue(TEXT("A guest can sponsor another keeper's ward and Kit's link"),
        town.cast(0,0,0) && !p.magic.energy && p.hp==88 && p.link==Watch::FerryLink::MendUsed &&
        p.notice==Song::ReceiveLink && !p.song && a.notice==Song::Share && a.song==Song::Spent &&
        a.magic.energy==5 && b.song==Song::Learned && sent(town));
    Watch::ReturnKit::Locker<Guest> locker;
    const Guest guest{1};
    locker.hold(town,1,&guest,10.);
    town.leave(1);
    TestTrue(TEXT("Recipients can keep the notice after departure"),sent(town));
    TestTrue(TEXT("A mid-night return cannot farm a second helping"),
        locker.join(town,&guest,11.)==1 && a.song==Song::Spent && !a.notice);
    locker.hold(town,1,&guest,12.);
    town.leave(1);
    town.nightLeft=.001f; town.tick(.02f);
    TestTrue(TEXT("A returning donor crosses a real dawn"),
        locker.join(town,&guest,13.)==1 && a.song==Song::Learned && sent(town));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoContinuity,"Lastwatch.Gameplay.Supper.Continuity",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchJoContinuity::RunTest(const FString&)
{
    using namespace SupperChecks;
    Match town;
    town.setValley(301); town.join(0); town.day=2;
    auto& p=town.players[0];
    p.slate.upgrades=15; p.slate.visited=(std::uint64_t(1)<<60)-1; p.slate.sites=2047;
    const auto v1=Watch::Dawn::encode(town,8);
    const auto original=Watch::encode(town);
    p.song=Song::Asked;
    const auto asked=Watch::encode(town);
    if(!TestTrue(TEXT("No extra wire byte"),!asked.empty() && asked.size()==original.size() && sent(town))) return false;
    std::size_t byte=0,diff=0;
    for(std::size_t i=0;i<asked.size();++i) if(asked[i]!=original[i]) { byte=i; ++diff; }
    TestTrue(TEXT("Only the spare chart bit changed"),diff==1 && original[byte]==15 && asked[byte]==31);
    Match replica;
    auto malformed=asked;
    malformed[byte]=47;
    TestFalse(TEXT("A learned song needs both personal records"),Watch::decode(malformed.data(),int(malformed.size()),replica));
    malformed[byte]=79;
    TestFalse(TEXT("Reserved chart bits stay invalid"),Watch::decode(malformed.data(),int(malformed.size()),replica));
    p.slate.visited|=(std::uint64_t(1)<<60);
    TestTrue(TEXT("The encoder cannot smuggle a malformed chart into the verse"),
        Watch::encode(town).empty() && Watch::Dawn::encode(town,8).empty());
    p.slate.visited&=(std::uint64_t(1)<<60)-1;
    trained(p);
    const auto v2=Watch::Dawn::encode(town,9);
    TestTrue(TEXT("Original checkpoints remain valid, new ones preserve the personal story"),
        !v1.empty() && v1.size()==v2.size() && v1[4]==1 && v2[4]==2 &&
        Watch::Dawn::decode(v1.data(),v1.size(),replica).state==Watch::Dawn::Status::Ready && !replica.players[0].song &&
        Watch::Dawn::decode(v2.data(),v2.size(),replica).state==Watch::Dawn::Status::Ready &&
        replica.players[0].song==Song::Learned && replica.players[0].slate.visited==p.slate.visited);
    p.song=Song::Spent;
    TestTrue(TEXT("No spent verse at dawn"),Watch::encode(town).empty() && Watch::Dawn::encode(town,9).empty());
    p.song=Song::Learned;
    p.notice=Song::Share;
    TestTrue(TEXT("A false share notice is rejected"),Watch::encode(town).empty());
    p.notice=0;
    town.day=3; town.phase=Phase::Won; town.relics=7; town.choice=1; town.epilogue=true;
    town.ready(0);
    TestTrue(TEXT("Carry an earned song to the outpost without moving the Mercy conversations"),
        town.wayline && p.song==Song::Learned && !Song::hatch(town,p) && sent(town));
    for(int i=1;i<Watch::PlayerCount;++i)
    {
        town.join(i);
        auto& ally=town.players[i];
        TestTrue(TEXT("Late guests start with their own untold stories"),ally.song==Song::Stranger);
        trained(ally);
        ally.slate.upgrades=15; ally.slate.visited=(std::uint64_t(1)<<60)-1;
    }
    town.relays=1; town.relayLane=0;
    for(int i=0;i<6;++i) town.ready(i);
    for(auto& enemy:town.enemies) enemy.alive=true;
    TestTrue(TEXT("Ten keepers, 32 enemies and the written songs fit"),town.phase==Phase::Night && sent(town));
    town.phase=Phase::Won;
    for(int i=0;i<6;++i) town.restart(i);
    TestTrue(TEXT("Restart leaves only the original seed"),!town.wayline && !p.song && !p.memories);
    return true;
}
#endif
