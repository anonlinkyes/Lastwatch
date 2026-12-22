#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../Dawn.h"
#include "../../WatchPacket.h"
#include "../../WatchDawnFile.h"

namespace DawnChecks
{
    namespace Codec=Watch::Dawn;
    using State=Codec::Status;

    static void morning(Watch::Match& town,unsigned seed=15937)
    {
        town.setValley(seed);
        town.join(0);
        town.day=2;
    }

    static bool resume(Watch::Match& town)
    {
        const auto saved=Codec::encode(town,45);
        if(saved.empty()) return false;
        Watch::Match loaded;
        const auto result=Codec::decode(saved.data(),saved.size(),loaded);
        if(result.state!=State::Ready || result.generation!=45 ||
           saved!=Codec::encode(loaded,45) || Watch::encode(loaded).empty()) return false;
        town=loaded;
        return true;
    }

    // Test the real vote and final tick. The controller study covers the
    // complete first night with no simulation time or state shortcuts.
    static bool finishNight(Watch::Match& town)
    {
        town.ready(0);
        if(town.phase!=Watch::Phase::Night || !Codec::encode(town,1).empty()) return false;
        town.nightLeft=.001f;
        town.tick(.02f);
        return town.phase==Watch::Phase::Day || town.phase==Watch::Phase::Won;
    }

    static void seal(Codec::Bytes& data)
    {
        const auto crc=Codec::checksum(data.data(),data.size()-4);
        for(unsigned i=0;i<4;++i) data[data.size()-4+i]=std::uint8_t(crc>>(8*i));
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnDurable,"Lastwatch.Gameplay.Dawn.Keeper",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnDurable::RunTest(const FString&)
{
    using namespace DawnChecks;
    Watch::Match town;
    morning(town,0xffffffffu);
    town.day=3;
    town.fox={0,1,2,0,true};
    town.wood=22; town.core=43.875f; town.clock=643.125f;
    town.gates[0]=87; town.gates[1]=120; town.gates[2]=1;
    town.relics=7; town.choice=3; town.mail=Watch::MailRun::Delivered;
    town.stores.stage[0]=2; town.stores.stage[1]=1;
    town.stores.iron=63; town.stores.delivered=Watch::Reclaim::Mine;
    const auto relic=town.map.relics[0];
    auto& p=town.players[0];
    p.x=14; p.y=4; p.yaw=112; p.pitch=-32; p.hp=64.125f;
    p.quest=4; p.lessons=63; p.talked=2;
    p.rank=7; p.power=3; p.speed=2; p.xp=4; p.kills=26; p.shots=432; p.casts=23;
    p.owned=Watch::Arsenal::All; p.round=2; p.charges=31;
    p.weapon=2; p.other=5; p.ammo=2; p.otherAmmo=3; p.setParts(11); p.otherParts=7;
    p.alternate=true;
    p.stored[0]=1; // Empty, never silently refilled on the next refit.
    p.stored[1]=3;
    p.spell=9; p.magic.energy=54; p.magic.recharge=.8125;
    for(int& mark:p.practice.marks) mark=3;
    p.practice.ready=3; p.practice.countedWard=true;
    p.slate.upgrades=15; p.slate.rumors=15; p.slate.sites=2047;
    p.slate.visited=(std::uint64_t(1)<<60)-1;
    p.letters=15; p.memories=15; p.link=Watch::FerryLink::MendUsed;
    p.boot=Watch::LastBoot::Splint; p.creel.rank=2;
    p.cooldown=.4f; p.reload=.5f; p.aiming=true; p.sprinting=true;
    p.castLock=.2f; p.magic.ward=1.3f; p.hit=.1f; p.noticeTime=2;
    town.twilight=1;
    TestTrue(TEXT("Save and restore twice without another grant"),resume(town) && resume(town));
    TestTrue(TEXT("Seed rebuilds the same valley, well, board, stores and actual gate condition"),
        town.seed==0xffffffffu && town.homeSeed==town.seed && town.map.relics[0].x==relic.x &&
        town.map.relics[0].y==relic.y && town.core==43.875f && town.clock==643.125f && town.wood==22 &&
        town.gates[0]==87 && town.gates[1]==120 && town.gates[2]==1 && town.ripe &&
        town.stores.iron==63 && town.stores.stage[0]==2 && town.stores.stage[1]==1 &&
        town.stores.delivered==Watch::Reclaim::Mine && town.choice==3);
    TestTrue(TEXT("Health, rank, story path and spent points survive exactly"),
        p.hp==64.125f && p.quest==4 && p.lessons==63 && p.talked==2 && p.rank==7 && p.xp==4 &&
        p.kills==26 && p.shots==432 && p.casts==23 && p.power==3 && p.speed==2);
    TestTrue(TEXT("Pip, magic, fishing and personal histories are preserved"),
        town.fox.owner==0 && town.fox.bell && town.fox.guard==1 && town.fox.scout==2 &&
        p.slate.upgrades==15 && p.slate.rumors==15 && p.slate.sites==2047 &&
        p.slate.visited==(std::uint64_t(1)<<60)-1 && p.letters==15 && p.memories==15 &&
        town.mail==Watch::MailRun::Delivered && p.link==Watch::FerryLink::MendUsed &&
        p.boot==Watch::LastBoot::Splint && p.creel.rank==2 && p.spell==9 && p.magic.energy==54 &&
        p.magic.recharge==.8125 && p.practice.marks[4]==3 && p.practice.ready==3);
    TestTrue(TEXT("No lingering movement, combat or input at the beacon"),
        p.x==1.7f && !p.y && !p.yaw && !p.pitch && !p.cooldown && !p.reload && !p.aiming &&
        !p.sprinting && !p.castLock && !p.magic.ward && !p.practice.countedWard && !p.hit &&
        !p.noticeTime && !town.twilight && !town.remaining() && !p.ready && !p.depart && !p.wellVote);
    TestTrue(TEXT("Both weapons and their parts, paid ammunition and locker condition survive"),
        p.weapon==2 && p.other==5 && p.ammo==2 && p.otherAmmo==3 && p.parts()==11 && p.otherParts==7 &&
        p.alternate && p.round==2 && p.charges==31 && p.owned==Watch::Arsenal::All &&
        p.stored[1]==3 && town.equip(0,0,2) && !p.ammo);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnRoute,"Lastwatch.Gameplay.Dawn.SixNights",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnRoute::RunTest(const FString&)
{
    using namespace DawnChecks;
    for(int choice=1;choice<=3;++choice) for(int late=0;late<2;++late)
    {
        Watch::Match town;
        const unsigned seed=7912u+unsigned(choice*2+late);
        town.setValley(seed); town.join(0);
        auto& p=town.players[0];
        p.quest=3; p.lessons=5;
        town.stores.order=Watch::Reclaim::Cut;
        town.fox={0,1,0,0,false};
        town.ripe=false; town.grubs=true; town.crop=Watch::KitchenGarden::Mint;
        TestTrue(TEXT("No replacement before the first dawn"),Codec::encode(town,1).empty());
        TestTrue(TEXT("Earn day two, carry the delivered order once"),finishNight(town) && resume(town) &&
            town.day==2 && town.wood==6 && town.fox.points==1 && town.stores.order==0 &&
            town.stores.delivered==Watch::Reclaim::Cut && town.ripe && !town.grubs && !town.crop &&
            p.quest==4 && p.lessons==5);
        TestTrue(TEXT("Third morning has only one more fox point"),finishNight(town) && resume(town) &&
            town.day==3 && !town.epilogue && town.fox.points==2 && town.wood==8);
        const auto decide=[&]()
        {
            town.relics=7;
            p.x=Watch::Wild::Well.x+1.4f; p.y=Watch::Wild::Well.y;
            town.act(0,choice==1 ? Watch::Action::Share : choice==2 ? Watch::Action::Reserve : Watch::Action::Demand);
            return town.choice==choice;
        };
        if(!late) TestTrue(TEXT("Settle before the third night"),decide());
        TestTrue(TEXT("The third dawn is readable for each outcome"),finishNight(town) && resume(town) && town.epilogue);
        if(late)
        {
            TestTrue(TEXT("Unfinished Mercy can be settled after a reload"),
                town.phase==Watch::Phase::Day && !town.canDepart() && decide() && resume(town));
        }
        TestTrue(TEXT("Finished Mercy allows the real departure vote"),town.canDepart());
        town.ready(0);
        TestTrue(TEXT("Arrival is a resumable fourth morning with a fresh valley"),
            town.wayline && town.worldDay()==4 && town.seed==Watch::Wayline::nextSeed(seed) &&
            town.homeSeed==seed && town.choice==choice && town.mustLight() && !town.wagon && resume(town));
        p.x=Watch::Wild::Well.x+1.4f; p.y=Watch::Wild::Well.y;
        town.unpack(0);
        for(int day=1;day<=3;++day)
        {
            const int id=(choice+day)%3;
            const auto point=town.map.relics[id];
            p.x=point.x; p.y=point.y;
            town.use(0);
            TestTrue(TEXT("A lit relay is not a dawn"),town.relayLane==id && !town.mustLight() && Codec::encode(town,1).empty());
            TestTrue(TEXT("Survive after a real broadcast"),finishNight(town));
            if(day<3)
                TestTrue(TEXT("Carry relays and the unloaded wagon into the next day"),
                    resume(town) && town.worldDay()==4+day && town.mustLight() && town.wagon &&
                    Watch::Wayline::lit(town.relays)==day && town.relayLane==-1);
            else
                TestTrue(TEXT("Keep day six for replay after the outpost victory"),
                    town.phase==Watch::Phase::Won && town.wayline && Codec::encode(town,1).empty());
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnEdges,"Lastwatch.Gameplay.Dawn.LastTick",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnEdges::RunTest(const FString&)
{
    using namespace DawnChecks;
    for(int swapped=0;swapped<=1;++swapped)
    {
        Watch::Match town;
        morning(town);
        auto& p=town.players[0];
        p.setParts(11);
        town.ready(0);
        town.act(0,Watch::Action::Jump);
        town.tick(.36f);
        TestTrue(TEXT("Start a real equipment swap while falling"),p.z>0 && p.vertical<0 && town.swap(0));
        if(swapped) town.tick(.20f);
        town.nightLeft=.001f;
        town.tick(.02f);
        TestTrue(TEXT("Dawn occurs in either half of the swap"),p.switching>0 && p.z>0 &&
            p.weapon==(swapped ? 12 : 0) && !p.ready && town.phase==Watch::Phase::Day);
        TestTrue(TEXT("Keep the committed weapon pair and attachments, release the fall and input"),
            resume(town) && p.weapon==(swapped ? 12 : 0) && p.other==(swapped ? 0 : 12) &&
            (swapped ? p.otherParts : p.parts())==11 && p.alternate==bool(swapped) &&
            p.ammo==p.capacity() && !p.switching && !p.z && !p.vertical && !p.landing);
    }
    {
        Watch::Match town;
        morning(town);
        auto& p=town.players[0];
        town.day=3; town.relics=7; town.choice=3;
        town.fox={0,2,1,0,true};
        town.ready(0);
        p.ammo=1;
        town.reload(0);
        TestTrue(TEXT("A reload is active before the keeper falls"),p.reload>0);
        p.hp=0; p.down=2.1f;
        town.nightLeft=.001f;
        town.tick(.02f);
        TestTrue(TEXT("Demand leaves a fallen keeper wounded but alive at victory"),
            town.canDepart() && p.hp==40 && resume(town) && town.canDepart() && p.hp==40 &&
            !p.down && !p.reload && p.ammo==p.capacity() && town.fox.bell && town.fox.guard==2 &&
            town.fox.scout==1 && !town.fox.points);
    }
    {
        Watch::Match town;
        morning(town);
        town.day=3;
        auto& p=town.players[0];
        TestTrue(TEXT("Return to unresolved Mercy"),finishNight(town) && resume(town) && town.epilogue);
        town.relics=7;
        p.x=Watch::Wild::Well.x+1.4f; p.y=Watch::Wild::Well.y;
        p.ammo=3;
        town.reload(0);
        town.act(0,Watch::Action::Reserve);
        TestTrue(TEXT("Late vote while reloading persists the actual magazine, never the vote"),
            town.canDepart() && p.reload>0 && !p.wellVote && resume(town) &&
            !p.wellVote && !p.reload && p.ammo==3 && town.choice==2);
        town.ready(0);
        TestTrue(TEXT("A departure creates a fresh day without a stale vote or half-finished reload"),
            town.wayline && resume(town) && town.worldDay()==4 && !p.ready && !p.depart &&
            !p.wellVote && !p.reload && p.ammo==p.capacity());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnReject,"Lastwatch.Gameplay.Dawn.Rejection",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnReject::RunTest(const FString&)
{
    using namespace DawnChecks;
    Watch::Match source;
    morning(source);
    const auto blocked=[&](auto edit)
    {
        auto copy=source;
        edit(copy);
        return Codec::encode(copy,1).empty();
    };
    TestTrue(TEXT("Decline early, non-survival, dead, lost and multiplayer states"),
        blocked([](auto& m){m.day=1;}) && blocked([](auto& m){m.setValley(0);}) &&
        blocked([](auto& m){m.core=0;}) && blocked([](auto& m){m.phase=Watch::Phase::Lost;}) &&
        blocked([](auto& m){m.join(1);}) && blocked([](auto& m){m.players[0].hp=0;}) &&
        blocked([](auto& m){m.players[0].x=44;}) && blocked([](auto& m){m.enemies[0].alive=true;}));
    TestTrue(TEXT("Do not silently lose undischarged effects or reveal unearned records"),
        blocked([](auto& m){m.bait=2;}) && blocked([](auto& m){m.pennies[2]=2;}) &&
        blocked([](auto& m){m.players[0].link=Watch::FerryLink::Kept;}) &&
        blocked([](auto& m){m.players[0].practice.ready=2;}) &&
        blocked([](auto& m){m.players[0].boot=Watch::LastBoot::Sole;}) &&
        blocked([](auto& m){m.players[0].slate.visited=1;}) && blocked([](auto& m){m.choice=1;}));
    TestTrue(TEXT("Reject impossible weapons, points, personal history or malformed numbers"),
        blocked([](auto& m){m.players[0].stored[3]=1;}) &&
        blocked([](auto& m){m.players[0].other=0;}) && blocked([](auto& m){m.players[0].power=1;}) &&
        blocked([](auto& m){m.players[0].spell=9;}) && blocked([](auto& m){m.fox.points=3;}) &&
        blocked([](auto& m){m.players[0].magic.recharge=1.;}) &&
        blocked([](auto& m){m.core=std::numeric_limits<float>::quiet_NaN();}));
    const auto bytes=Codec::encode(source,62);
    if(!TestTrue(TEXT("Fixed-size bounded frame"),bytes.size()>28 && bytes.size()<=Codec::MaxBytes)) return false;
    Watch::Match sentinel;
    sentinel.wood=954;
    bool unchanged=true;
    for(std::size_t i=0;i<bytes.size();++i)
    {
        auto bad=bytes;
        bad[i]^=1;
        unchanged &= Codec::decode(bytes.data(),i,sentinel).state!=State::Ready;
        unchanged &= Codec::decode(bad.data(),bad.size(),sentinel).state!=State::Ready;
    }
    TestTrue(TEXT("Every truncation and every one-bit field change rejected without touching the active watch"),
        unchanged && sentinel.wood==954);
    auto bad=bytes;
    bad[24]=0; // v1 day follows the header and both seeds.
    seal(bad);
    TestTrue(TEXT("A valid checksum cannot legitimize an impossible day"),
        Codec::decode(bad.data(),bad.size(),sentinel).state==State::Damaged && sentinel.wood==954);
    bad=bytes;
    bad[4]=Codec::Version+1;
    TestTrue(TEXT("A future version is protected even when its checksum format changes"),
        Codec::decode(bad.data(),bad.size(),sentinel).state==State::Unsupported);
    bad=bytes;
    bad.push_back(0);
    TestTrue(TEXT("No trailing bytes and no unsigned counter rollover"),
        Codec::decode(bad.data(),bad.size(),sentinel).state==State::Damaged &&
        Codec::encode(source,0).empty() && Codec::select({State::Ready,~std::uint64_t(0)},{}).save<0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnDisk,"Lastwatch.Gameplay.Dawn.TwoSlots",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnDisk::RunTest(const FString&)
{
    using namespace DawnChecks;
    const auto latest=Codec::select({State::Ready,12},{State::Ready,10});
    const auto interrupted=Codec::select({State::Damaged,0},{State::Ready,11});
    const auto protectedSlot=Codec::select({State::Ready,12},{State::Unsupported,0});
    TestTrue(TEXT("Alternate generations protect the current dawn and never replace unknown data"),
        latest.load==0 && latest.save==1 && latest.next==13 &&
        interrupted.load==1 && interrupted.save==0 && interrupted.next==12 && interrupted.backup &&
        protectedSlot.load==0 && protectedSlot.save<0 && Codec::select({State::Unreadable,0},{}).save<0);
    FString Error;
    const bool bPassed=FWatchDawnFile::CheckIsolatedSlots(Error);
    TestTrue(bPassed ? TEXT("Scratch-only disk slots") : *Error,bPassed);
    return true;
}
#endif
