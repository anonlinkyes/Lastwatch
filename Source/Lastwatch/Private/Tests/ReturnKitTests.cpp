#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../ReturnKit.h"
#include "../../WatchPacket.h"

// Deliberately isolated from the engine's login and transport paths.
namespace LastwatchReturnTests
{
    // These tokens exist only inside the unit-test locker.
    struct Token
    {
        int value=0;
        bool IsValid() const { return value>0; }
        bool operator==(const Token& rhs) const { return value==rhs.value; }
    };
    constexpr Token First{1},Second{2},NoToken{};
    using Locker=Watch::ReturnKit::Locker<Token>;

    struct Room
    {
        Watch::Match world;
        Locker kits;
        Room()
        {
            world.join(0);
            world.begin(1048,false);
            world.join(1);
        }
        void drop(int slot,const Token* key,double now)
        {
            kits.hold(world,slot,key,now);
            const Watch::ReturnKit::WatchPoint before(world);
            world.leave(slot);
            if(!slot || before.changed(world)) kits.clear();
        }
        int back(const Token* key,double now) { return kits.join(world,key,now); }
        bool mirrors() const
        {
            const auto data=Watch::encode(world);
            Watch::Match copy;
            return !data.empty() && data.size()<=Watch::Packet::MaxBytes &&
                Watch::decode(data.data(),int(data.size()),copy) && Watch::encode(copy)==data;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReturnPost,"Lastwatch.Gameplay.ReturnKit.Post",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReturnPost::RunTest(const FString&)
{
    using namespace LastwatchReturnTests;
    Room R;
    auto& M=R.world;
    auto& Old=M.players[1];
    Old.x=3; Old.y=-4;
    M.use(1);
    if(!TestTrue(TEXT("Mira supplies the guest"),Old.talked==1 && Old.charges==8)) return false;
    M.relics=3;
    Old.rank=3; Old.xp=2; Old.kills=12; Old.power=1; Old.speed=1;
    Old.ammo=0;
    if(!TestTrue(TEXT("A real bench purchase lockers an empty magazine"),
        M.equip(1,Watch::Answer::Weapon,11) && Old.stored[0]==1 && Old.charges==2)) return false;
    Old.ammo=4; Old.round=3;
    Old.spell=3;
    for(int I=0;I<3;++I)
    {
        Old.practice.confirm(Watch::Answer::Blood);
        Old.practice.confirm(Watch::Answer::Lightning);
    }
    Old.letters=15; Old.memories=15; Old.link=Watch::FerryLink::MendUsed;
    Old.slate.upgrades=15; Old.slate.visit(Old.x,Old.y,M.map); Old.slate.hear(0);
    const auto Notes=Old.slate;
    Old.creel.rank=1; Old.creel.code=Watch::Creel::Spent;
    Old.hp=73; Old.magic.energy=36;
    Old.ready=true; Old.wellVote=1; Old.magic.ward=2; Old.practice.countedWard=true;
    Old.shots=8; Old.casts=6; Old.castLock=.4f; Old.reload=.3f; Old.switching=.2f;
    Old.windup=.1f; Old.sprinting=true; Old.duck=true; Old.aiming=true;
    R.drop(1,&First,10.);
    TestTrue(TEXT("No reserved post or inherited role"),
        R.back(&Second,11.)==1 && Old.rank==1 && Old.charges==0 && !Old.letters &&
        !Old.talked && !Old.slate.upgrades && !Old.quest && !Watch::Answer::earned(M,1));
    Old.charges=7;
    if(!TestTrue(TEXT("A new post is free to take the old keeper"),R.back(&First,12.)==2)) return false;
    auto& P=M.players[2];
    TestTrue(TEXT("Fitting, history and two equipped weapons survive"),
        P.rank==3 && P.kills==12 && P.xp==2 && P.power==1 && P.speed==1 && P.charges==2 &&
        P.round==3 && P.ammo==4 && P.parts()==11 && P.other==12 && P.stored[0]==1 &&
        P.spell==3 && P.practice.ready==Watch::Answer::Lightning && Watch::Answer::earned(M,2) &&
        P.letters==15 && P.memories==15 && P.link==Watch::FerryLink::MendUsed &&
        P.slate.upgrades==15 && P.slate.sites==Notes.sites && P.slate.visited==Notes.visited &&
        P.slate.rumors==1 && P.creel.code==Watch::Creel::Spent && P.creel.rank==1);
    TestTrue(TEXT("Only the fresh post's position and no held actions or stale votes"),
        P.x==1.7f && P.y==-1.1f && P.hp==73 && P.magic.energy==36 && !P.magic.ward &&
        !P.practice.countedWard && !P.notice && !P.coat && !P.shots && !P.casts && !P.castLock &&
        !P.reload && !P.switching && !P.aiming && !P.windup && !P.sprinting && !P.duck &&
        !P.ready && !P.wellVote && !P.depart && !P.quest && Old.charges==7 && R.mirrors());
    P.x=3; P.y=-4; M.use(2);
    TestTrue(TEXT("Daily charges and empty guns cannot be reclaimed twice"),
        P.charges==2 && M.equip(2,0,0) && !P.ammo && R.mirrors());
    TestTrue(TEXT("A claim consumes the held kit"),R.back(&First,13.)==3 && M.players[3].rank==1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReturnTiming,"Lastwatch.Gameplay.ReturnKit.TimeAndCapacity",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReturnTiming::RunTest(const FString&)
{
    using namespace LastwatchReturnTests;
    Room R;
    auto& M=R.world;
    auto& P=M.players[1];
    P.rank=2; R.drop(1,&First,40.);
    for(int I=1;I<Watch::PlayerCount;++I) M.join(I);
    TestTrue(TEXT("A full room cannot consume a kit"),R.back(&First,45.)==-1 && M.count()==10);
    M.leave(7);
    TestTrue(TEXT("No seat held, can claim before the deadline in a different post"),
        R.back(&First,159.999)==7 && M.players[7].rank==2 && R.mirrors());
    R.drop(7,&First,180.);
    M.leave(1);
    TestTrue(TEXT("Previous post preferred if available"),R.back(&First,181.)==7);
    R.drop(7,&First,200.);
    TestTrue(TEXT("At 120 seconds the pack expires"),R.back(&First,320.)==1 && P.rank==1);
    P.rank=4; R.drop(1,nullptr,330.);
    TestTrue(TEXT("A null guest never parks a kit"),R.back(nullptr,331.)==1 && P.rank==1);
    P.rank=5; R.drop(1,&NoToken,332.);
    TestTrue(TEXT("Invalid credentials never match"),R.back(&NoToken,333.)==1 && P.rank==1);
    P.rank=6; R.drop(1,&First,334.);
    TestTrue(TEXT("Missing identity never consumes another's kit"),
        R.back(nullptr,335.)==1 && P.rank==1 && R.back(&First,336.)==7 && M.players[7].rank==6);
    Room Busy;
    for(int I=1;I<=Watch::ReturnKit::Capacity+1;++I)
    {
        const Token Key{I};
        Busy.world.join(1);
        Busy.world.players[1].rank=I+1;
        Busy.drop(1,&Key,10.+I);
    }
    const Token Last{Watch::ReturnKit::Capacity+1};
    TestTrue(TEXT("Only oldest kit evicted when all hooks fill"),
        Busy.back(&First,30.)==1 && Busy.world.players[1].rank==1 &&
        Busy.back(&Last,31.)==2 && Busy.world.players[2].rank==Watch::ReturnKit::Capacity+2 &&
        Busy.back(&Second,32.)==3 && Busy.world.players[3].rank==3 && Busy.mirrors());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReturnDawn,"Lastwatch.Gameplay.ReturnKit.DuskAndDawn",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReturnDawn::RunTest(const FString&)
{
    using namespace LastwatchReturnTests;
    Room R;
    auto& M=R.world;
    auto& P=M.players[1];
    P.talked=1; P.ammo=1; P.creel.rank=2; P.creel.code=Watch::Creel::Held;
    M.ripe=false; M.grubs=true; M.crop=Watch::KitchenGarden::Mint; M.bait=1; M.gates[0]=120;
    M.ready(0);
    R.drop(1,&First,1.);
    TestTrue(TEXT("Remaining majority starts night with shared crops and bait"),
        M.phase==Watch::Phase::Night && M.count()==1 && M.bait==1 && M.grubs &&
        M.crop==Watch::KitchenGarden::Mint && R.back(&First,3.)==1 &&
        P.creel.held() && P.ammo==P.capacity() && !P.ready && R.mirrors());
    P.ammo=3; P.hp=0; P.down=5; P.magic.energy=9; P.magic.cooldown=4;
    R.drop(1,&First,4.);
    M.clock+=1.f;
    TestTrue(TEXT("No immediate heal, reload or free energy on a quick return"),
        R.back(&First,5.)==1 && P.down==4 && !P.hp && P.ammo==3 && P.magic.energy==9 &&
        P.magic.cooldown==3 && R.mirrors());
    R.drop(1,&First,6.);
    M.clock+=4.f;
    TestTrue(TEXT("Normal return after the down timer"),
        R.back(&First,10.)==1 && P.down==0 && P.hp==100 && P.ammo==P.capacity() && !P.magic.cooldown);
    P.hp=19; P.ammo=3;
    R.drop(1,&First,11.);
    M.relics=7; M.choice=3; M.nightLeft=.005f; M.tick(.01f);
    TestTrue(TEXT("Dawn applies the well choice and clears stale supper, bait and crops"),
        M.day==2 && M.phase==Watch::Phase::Day && !M.bait && !M.grubs && !M.crop &&
        R.back(&First,12.)==1 && P.talked==1 && P.hp==40 && P.ammo==P.capacity() &&
        P.creel.rank==2 && !P.creel.code && R.mirrors());
    P.x=3; P.y=-4; M.use(1); M.use(1);
    TestTrue(TEXT("Next morning's gift still available once"),P.charges==8 && P.talked==2);
    M.day=3; M.choice=0; P.creel.code=Watch::Creel::Spent; M.ready(0); M.ready(1);
    P.hp=30;
    R.drop(1,&First,14.);
    M.nightLeft=.005f; M.tick(.01f);
    TestTrue(TEXT("Final dawn with no well decision also clears the daily catch"),
        M.day==3 && M.epilogue && R.back(&First,15.)==1 && P.hp==100 && !P.creel.code && R.mirrors());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReturnRoles,"Lastwatch.Gameplay.ReturnKit.Roles",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReturnRoles::RunTest(const FString&)
{
    using namespace LastwatchReturnTests;
    Room R;
    auto& M=R.world;
    auto& P=M.players[1];
    P.talked=1; P.x=4.3f; P.y=-3;
    M.act(1,Watch::Action::Bond); M.act(1,Watch::Action::Guard);
    if(!TestTrue(TEXT("Pip has an owner and a lesson"),M.fox.owner==1 && M.fox.guard==1)) return false;
    P.x=Watch::Creel::Station.x; P.y=10.f; P.yaw=90; M.use(1);
    if(!TestTrue(TEXT("The owner has a line in the water"),P.creel.active())) return false;
    R.drop(1,&First,3.);
    auto& Host=M.players[0];
    Host.talked=1; Host.x=4.3f; Host.y=-3;
    M.act(0,Watch::Action::Bond);
    TestTrue(TEXT("Rejoining cannot reclaim Pip, farm a point or resume a live fishing cast"),
        R.back(&First,4.)==1 && M.fox.owner==0 && !M.fox.points && M.fox.guard==1 &&
        !P.creel.active() && R.mirrors());
    M.mail=Watch::MailRun::Return;
    P.x=110; P.y=Watch::Road::center(P.x);
    M.ready(0); M.ready(1);
    if(!TestTrue(TEXT("An outside guest holds the return open"),M.recall && P.outside())) return false;
    R.drop(1,&First,6.);
    TestTrue(TEXT("Leaving the road ends recall. Returning goes to the beacon"),
        M.phase==Watch::Phase::Night && !M.recall && R.back(&First,8.)==1 && !P.outside() &&
        !P.ready && M.fox.owner==0 && R.mirrors());
    auto& Fire=M.enemies[0];
    Fire.alive=true; Fire.source=1; Fire.x=23; Fire.y=0; Fire.hp=.1f; Fire.burn=1;
    P.rank=2; P.kills=5; P.xp=4;
    R.drop(1,&First,9.);
    R.back(&First,10.);
    M.tick(.02f);
    TestTrue(TEXT("No stale burn credit even for the original guest"),
        Fire.source==-1 && !Fire.alive && P.rank==2 && P.kills==5 && P.xp==4 && R.mirrors());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReturnBoundary,"Lastwatch.Gameplay.ReturnKit.WatchBoundary",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReturnBoundary::RunTest(const FString&)
{
    using namespace LastwatchReturnTests;
    Room R;
    auto& M=R.world;
    auto& P=M.players[1];
    M.phase=Watch::Phase::Lost;
    P.rank=2;
    M.restart(0);
    R.drop(1,&First,10.);
    TestTrue(TEXT("Same seed and even zero elapsed time cannot restore a previous run"),
        M.seed==1048 && M.phase==Watch::Phase::Day && R.back(&First,11.)==1 && P.rank==1);
    M.phase=Watch::Phase::Won; M.day=3; M.epilogue=true; M.relics=7; M.choice=1;
    M.ready(0);
    P.rank=3;
    R.drop(1,&First,12.);
    TestTrue(TEXT("A departure on disconnect invalidates the old valley's kit"),
        M.wayline && R.back(&First,13.)==1 && P.rank==1 && !P.depart && R.mirrors());
    P.rank=4;
    R.drop(1,&First,14.);
    TestTrue(TEXT("The new outpost has its own return window"),
        R.back(&First,15.)==1 && P.rank==4 && !P.quest && !P.ready && R.mirrors());
    R.drop(1,&First,16.);
    R.kits.clear();
    TestTrue(TEXT("Explicit teardown drops the locker even before timeout"),
        R.back(&First,17.)==1 && P.rank==1);
    P.rank=5;
    R.drop(1,&First,18.);
    R.drop(0,nullptr,19.);
    M.join(0); M.begin(1048,true);
    TestTrue(TEXT("A solo opening cannot inherit a previous host's guest kit"),
        M.players[0].onRoad() && R.back(&First,20.)==1 && !P.quest && P.rank==1);
    return true;
}
#endif
