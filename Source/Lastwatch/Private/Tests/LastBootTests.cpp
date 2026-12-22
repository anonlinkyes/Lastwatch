#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../LastBoot.h"
#include "../../LastBootArt.h"
#include "../../WatchKeys.h"
#include "../../WatchPacket.h"
#include "../../ReturnKit.h"

namespace LastwatchBootTests
{
    namespace Boot=Watch::LastBoot;
    static void setup(Watch::Match& world,unsigned seed=1048u)
    {
        world.join(0); world.join(1); world.begin(seed,false);
        auto& keeper=world.players[0];
        keeper.x=3; keeper.y=-4;
        world.use(0);
        keeper.x=4.3f; keeper.y=-3;
        world.act(0,Watch::Action::Bond);
    }

    static bool approach(Watch::Match& world,int who,int id)
    {
        auto& p=world.players[who];
        const auto site=world.map.decor[id];
        p.x=site.x+(id==Boot::BeamSite ? .94f:0.f);
        p.y=site.y+(id==Boot::BeamSite ? .84f:-1.23f);
        const float x=p.x, y=p.y;
        Watch::Wild::pushOut(world.map,p.x,p.y);
        return x==p.x && y==p.y;
    }

    static bool mirrors(const Watch::Match& world)
    {
        auto data=Watch::encode(world);
        Watch::Match copy;
        if(data.empty() || data.size()>Watch::Packet::MaxBytes ||
            !Watch::decode(data.data(),int(data.size()),copy) || Watch::encode(copy)!=data) return false;
        for(int i=0;i<Watch::PlayerCount;++i)
            if(world.players[i].boot!=copy.players[i].boot) return false;
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBootSites,"Lastwatch.Gameplay.LastBoot.Sites",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBootSites::RunTest(const FString&)
{
    using namespace LastwatchBootTests;
    using Act=Watch::Action;
    for(unsigned Seed=1;Seed<=4096;++Seed)
    {
        Watch::Match M;
        setup(M,Seed);
        auto& P=M.players[1];
        const bool Reverse=(Seed&4u)!=0;
        const int First=Reverse ? Boot::BeamSite:Boot::RackSite;
        const int Second=Reverse ? Boot::RackSite:Boot::BeamSite;
        bool Good=approach(M,1,First);
        M.use(1);
        Good&=P.boot==Boot::Blank && M.fox.owner==0;
        M.act(0,Seed&8u ? Act::Scout:Act::Guard);
        M.use(1); M.use(1);
        Good&=P.boot==(Reverse ? Boot::Beam:Boot::Patterns) && M.players[0].boot==Boot::Blank;
        Good&=approach(M,1,Second);
        M.use(1);
        M.act(1,Act::FitSplint);
        Good&=P.boot==Boot::Both && !Boot::canFit(M,P);
        Good&=approach(M,1,6);
        Good&=M.worksite(1)==Watch::Reclaim::Board && Boot::canFit(M,P);
        M.use(1);
        Good&=M.stores.order==Watch::Reclaim::Cut && P.boot==Boot::Both;
        M.act(1,Act::FitSole); M.act(1,Act::FitSplint);
        Good&=P.boot==Boot::Sole && M.stores.order==Watch::Reclaim::Cut && !M.relics &&
            !P.memories && !P.link && !P.letters && !P.charges && !P.ready;
        if(!Good) { AddError(FString::Printf(TEXT("Boot approach or board collision at seed %u"),Seed)); return false; }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBootKeeper,"Lastwatch.Gameplay.LastBoot.Keepers",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBootKeeper::RunTest(const FString&)
{
    using namespace LastwatchBootTests;
    using Act=Watch::Action;
    Watch::Match M;
    setup(M);
    auto& P=M.players[1];
    M.act(0,Act::Guard);
    approach(M,1,Boot::BeamSite);
    M.use(1);
    M.leave(0);
    M.join(0);
    TestTrue(TEXT("Pip keeps the trail open after a disconnect"),
        M.fox.owner==-1 && !M.players[0].boot && P.boot==Boot::Beam && mirrors(M));
    approach(M,1,Boot::RackSite);
    M.use(1);
    approach(M,1,6);
    M.act(0,Act::FitSole);
    TestTrue(TEXT("Guests can finish only their own trail"),
        Boot::canFit(M,P) && !M.players[0].boot && M.hud(1).prompt.find("C   Ask Bram")!=std::string::npos);
    M.phase=Watch::Phase::Night;
    M.act(1,Act::FitSplint);
    TestTrue(TEXT("No fitting after dusk"),P.boot==Boot::Both);
    M.phase=Watch::Phase::Day;
    M.recall=true;
    M.act(1,Act::FitSplint);
    TestTrue(TEXT("No fitting while recalled"),P.boot==Boot::Both);
    M.recall=false;
    M.act(1,Act::FitSplint);
    TestTrue(TEXT("The new splint is personal and travels in the return kit"),
        P.boot==Boot::Splint && M.hud(1).notice.find("rescue splint")!=std::string::npos &&
        Watch::ReturnKit::carried(P).boot==P.boot && mirrors(M));
    M.relics=7; M.choice=2; M.epilogue=true; M.day=3; M.phase=Watch::Phase::Won;
    M.ready(0); M.ready(1);
    TestTrue(TEXT("An earned fitting travels to the next watch"),
        M.wayline && P.boot==Boot::Splint && !M.players[0].boot && mirrors(M));
    for(int Site:{Boot::RackSite,Boot::BeamSite})
    {
        approach(M,0,Site);
        M.use(0);
    }
    TestTrue(TEXT("No new finds at the outpost"),!M.players[0].boot);
    M.phase=Watch::Phase::Lost;
    M.restart(0); M.restart(1);
    TestTrue(TEXT("Restart clears the trail"),!P.boot && !M.fox.guard && mirrors(M));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBootField,"Lastwatch.Gameplay.LastBoot.Field",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBootField::RunTest(const FString&)
{
    using namespace LastwatchBootTests;
    Watch::Match M;
    setup(M);
    M.act(0,Watch::Action::Scout);
    M.ready(0); M.ready(1);
    auto& P=M.players[1];
    auto& Owner=M.players[0];
    auto& Enemy=M.enemies[0];
    Enemy.alive=true; Enemy.x=11; Enemy.y=0;
    const auto Step=[&](int Fit,bool Running,float Crouch)
    {
        P.boot=Fit; P.x=4; P.y=0; P.stepTravel=.92f; P.crouch=Crouch; P.sprinting=Running;
        Enemy.mind={};
        M.move(1,1,0);
        return Enemy.mind.memory>0;
    };
    TestTrue(TEXT("An enemy six metres away hears normal walking"),
        Step(Boot::Blank,false,0) && Step(Boot::Splint,false,0));
    TestTrue(TEXT("Only walking changes. Sprint and crouch retain their ranges"),
        !Step(Boot::Sole,false,0) && Step(Boot::Sole,true,0) && !Step(Boot::Sole,false,1));
    Enemy.x=8.9f;
    TestTrue(TEXT("Quiet soles can still be heard up close"),Step(Boot::Sole,false,0));
    P.x=9; P.y=0; Owner.x=11; Owner.y=0; Owner.boot=Boot::Splint;
    M.gates[1]=60;
    TestTrue(TEXT("The gate blocks another keeper's aid"),Boot::recovery(M,P)==5);
    M.gates[1]=0;
    TestTrue(TEXT("A clear path allows the brace to help"),Boot::recovery(M,P)==4);
    Owner.x=P.x+4.01f;
    TestTrue(TEXT("A distant keeper cannot help"),Boot::recovery(M,P)==5);
    Owner.x=P.x+3.f; Owner.hp=0;
    TestTrue(TEXT("A second downed keeper cannot help"),Boot::recovery(M,P)==5);
    P.boot=Boot::Splint;
    TestTrue(TEXT("Personal brace works alone"),Boot::recovery(M,P)==4);
    Owner.hp=100;
    TestTrue(TEXT("Multiple splints do not stack"),Boot::recovery(M,P)==4);
    P.boot=Boot::Sole; P.hp=1;
    Enemy.x=P.x-.9f; Enemy.y=P.y; Enemy.engaged=true; Enemy.attack=0;
    M.tick(.01f);
    TestTrue(TEXT("A lethal hit uses the ally's splint at impact"),P.hp==0 && P.down==4.f && mirrors(M));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBootPacket,"Lastwatch.Gameplay.LastBoot.Packet",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBootPacket::RunTest(const FString&)
{
    using namespace LastwatchBootTests;
    Watch::Match M;
    setup(M);
    M.act(0,Watch::Action::Guard);
    for(int I=2;I<Watch::PlayerCount;++I) M.join(I);
    const auto Size=Watch::encode(M).size();
    for(int I=0;I<Watch::PlayerCount;++I)
    {
        auto& P=M.players[I];
        P.slate.upgrades=15; P.slate.sites=2047; P.slate.visited=1;
        P.creel.rank=2; P.creel.code=Watch::Creel::Spent;
        P.memories=15; P.letters=15; P.link=Watch::FerryLink::MendUsed;
        P.wellVote=I%4; P.boot=I%6;
    }
    TestTrue(TEXT("Ten keepers, maximum masks, no extra bytes"),mirrors(M) && Watch::encode(M).size()==Size);
    auto& P=M.players[1];
    P.boot=Boot::Blank;
    const auto None=Watch::encode(M);
    P.boot=Boot::Both;
    const auto Both=Watch::encode(M);
    P.boot=Boot::Sole;
    const auto Fitted=Watch::encode(M);
    if(!TestTrue(TEXT("Complete story packets"),!None.empty() && None.size()==Both.size() &&
        Both.size()==Fitted.size())) return false;
    auto Broken=None;
    for(size_t I=0;I<Broken.size();++I) Broken[I]=Both[I]|Fitted[I];
    Watch::Match Stand;
    Stand.join(0); Stand.players[0].kills=31;
    TestTrue(TEXT("Invalid packed stage rejected without partial progress"),
        !Watch::decode(Broken.data(),int(Broken.size()),Stand) && Stand.players[0].kills==31);
    P.boot=6;
    TestTrue(TEXT("Invalid local stage rejected"),Watch::encode(M).empty());
    P.boot=Boot::Both; P.notice=Boot::SoleWord;
    TestTrue(TEXT("Choice notice cannot precede the fitting"),Watch::encode(M).empty());
    P.notice=0;
    M.fox.guard=0;
    TestTrue(TEXT("No boot finds exist before a lesson"),Watch::encode(M).empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBootArt,"Lastwatch.Gameplay.LastBoot.FormsAndKeys",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBootArt::RunTest(const FString&)
{
    using Key=EWatchKey;
    FWatchKeys Bind;
    TestTrue(TEXT("Standard keys"),Bind.PipTrailKey()==EKeys::Tab && Bind.PipChoiceKey(false)==EKeys::One &&
        Bind.PipChoiceKey(true)==EKeys::Two);
    Bind.Rebind(int(Key::Guard),EKeys::Tab);
    Bind.Rebind(int(Key::Bond),EKeys::T);
    Bind.Rebind(int(Key::Scout),EKeys::Y);
    TestTrue(TEXT("Lesson shortcuts stay independent"),Bind.PipTrailKey()==EKeys::Enter);
    Bind.Rebind(int(Key::Guard),EKeys::One);
    Bind.Rebind(int(Key::Bond),EKeys::Two);
    Bind.Rebind(int(Key::Scout),EKeys::Three);
    TestTrue(TEXT("Bond cannot accidentally take a fitting"),
        Bind.PipChoiceKey(false)==EKeys::Four && Bind.PipChoiceKey(true)==EKeys::Five);
    for(int Id:{0,1})
    {
        Watch::Brush Art;
        if(Id) Watch::LastBootArt::beam(Art); else Watch::LastBootArt::rack(Art);
        int Blue=0;
        bool Clear=Art.pieces.size()>70 && Art.pieces.size()<255;
        for(const auto& Piece:Art.pieces)
        {
            if(Piece.rgb==Watch::LastBootArt::Wool) ++Blue;
            Clear&=Piece.x*Piece.x+Piece.y*Piece.y<.25f && Piece.z>0 && Piece.z<1.61f &&
                Piece.sx>0 && Piece.sy>0 && Piece.sz>0;
        }
        TestTrue(TEXT("Both models keep their blue wool and compact footprint"),Clear && Blue>=5);
    }
    return true;
}
#endif
