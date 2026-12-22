#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchPacket.h"
#include "../../PennyArt.h"
#include "../../WatchKeys.h"

namespace WatchPennyChecks
{
    namespace Coin=Watch::Penny;
    using Act=Watch::Action;
    using Stage=Watch::Phase;
    using Status=Coin::Status;

    static void morning(Watch::Match& town,int keepers=1)
    {
        town.setValley(1048);
        town.day=2;
        for(int i=0;i<keepers;++i)
        {
            town.join(i);
            auto& p=town.players[i];
            p.x=8.65f;
            p.y=0;
            p.charges=8;
        }
    }

    static void master(Watch::Player& p,int family)
    {
        for(int i=0;i<Watch::SpellPractice::Needed;++i)
        {
            p.practice.countedWard=false;
            p.practice.confirm(family);
        }
    }

    static Watch::Enemy& foe(Watch::Match& town,int i,float x)
    {
        auto& e=town.enemies[i];
        e={};
        e.x=x;
        e.y=0;
        e.lane=1;
        e.alive=true;
        e.engaged=true;
        e.hp=80;
        return e;
    }

    static void dusk(Watch::Match& town,int family)
    {
        morning(town);
        auto& p=town.players[0];
        master(p,family);
        town.use(0);
        town.act(0,Coin::request(1,family));
        town.ready(0);
        town.spawnTimer=20;
        foe(town,0,11);
    }

    static bool mirrors(const Watch::Match& town)
    {
        const auto data=Watch::encode(town);
        Watch::Match copy;
        if(data.empty() || data.size()>Watch::Packet::MaxBytes ||
           !Watch::decode(data.data(),int(data.size()),copy) || Watch::encode(copy)!=data) return false;
        for(int i=0;i<3;++i) if(copy.pennies[i]!=town.pennies[i] || copy.gates[i]!=town.gates[i]) return false;
        return copy.relics==town.relics && copy.choice==town.choice;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyKeeper,"Lastwatch.Gameplay.Pennies.Keepers",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyKeeper::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    Watch::Match M;
    morning(M,2);
    auto& Host=M.players[0];
    auto& Guest=M.players[1];
    const Act Fire=Coin::request(1,Coin::Fire);
    const Act Ice=Coin::request(1,Coin::Ice);
    TestEqual(TEXT("No bare gate"),M.pennyGate(1),-1);
    M.act(1,Fire);
    M.use(0);
    Guest.practice.confirm(Coin::Fire);
    Guest.practice.confirm(Coin::Fire);
    M.act(1,Fire);
    TestTrue(TEXT("Two marks cannot charge a gate"),M.gates[1]==60 && !M.pennies[1] &&
        Guest.charges==8 && Coin::placement(M,1,1,Coin::Fire)==Status::Train);
    Guest.practice.confirm(Coin::Fire);
    master(Guest,Coin::Lightning);
    Guest.charges=1;
    M.act(1,Fire);
    TestTrue(TEXT("No charge borrowing"),Coin::placement(M,1,1,Coin::Fire)==Status::Supply &&
        !M.pennies[1] && Guest.charges==1 && Host.charges==8);
    Guest.charges=2;
    Guest.round=2;
    M.act(1,Coin::request(0,Coin::Fire));
    M.act(1,Coin::request(3,Coin::Ice));
    M.act(-1,Fire); M.act(Watch::PlayerCount,Fire); M.act(1,Act::Count);
    Guest.quest=2; M.act(1,Fire); Guest.quest=0;
    Guest.ready=true; M.act(1,Fire); Guest.ready=false;
    M.recall=true; M.act(1,Fire); M.recall=false;
    M.epilogue=true; M.act(1,Fire); M.epilogue=false;
    Guest.hp=0; M.act(1,Fire); Guest.hp=100;
    Guest.x=5; M.act(1,Fire); Guest.x=8.65f;
    TestTrue(TEXT("Malformed, late, distant or unavailable requests spend nothing"),!M.pennies[1] && Guest.charges==2);
    M.act(1,Fire);
    M.act(1,Fire);
    master(Host,Coin::Ice);
    M.act(0,Ice);
    TestTrue(TEXT("One stamp wins a race and preserves an unrelated gift"),
        M.pennies[1]==Coin::coin(Coin::Fire) && Coin::placement(M,0,1,Coin::Ice)==Status::Placed &&
        !Guest.charges && !Guest.round && Guest.practice.ready==Coin::Lightning && Guest.magic.energy==100 &&
        !Guest.casts && Host.charges==8 && mirrors(M));
    M.leave(1);
    M.join(1);
    master(Host,Coin::Fire);
    Host.y=6; M.gates[2]=60;
    M.act(0,Coin::request(2,Coin::Fire));
    TestTrue(TEXT("First guest's coin persists without copying mastery into a new slot"),
        !Guest.practice.packed() && M.pennies[1]==2 && !M.pennies[2] &&
        Coin::placement(M,0,2,Coin::Fire)==Status::Taken && Host.charges==8);
    M.act(0,Coin::request(2,Coin::Ice));
    TestTrue(TEXT("A second keeper can guard a different approach"),M.pennies[2]==3 && Host.charges==6);
    M.ready(0); M.ready(1);
    Host.y=-6; M.gates[0]=60;
    master(Host,Coin::Ward);
    M.act(0,Coin::request(0,Coin::Ward));
    TestTrue(TEXT("Votes lock every lane at night"),M.phase==Stage::Night && !M.pennies[0] && Host.charges==6 && mirrors(M));
    M.nightLeft=.005f;
    M.tick(.02f);
    TestTrue(TEXT("Unused copper expires without refund, memories stay"),
        M.day==3 && !M.pennies[1] && !M.pennies[2] && Host.charges==6 && Host.practice.ready==Coin::Ward);
    M.setValley(0);
    M.act(0,Coin::request(0,Coin::Ward));
    TestTrue(TEXT("No gate magic in the wave room"),!M.pennies[0] && M.pennyGate(0)<0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyWard,"Lastwatch.Gameplay.Pennies.WardAndBait",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyWard::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    Watch::Match M;
    morning(M);
    auto& P=M.players[0];
    master(P,Coin::Ward);
    P.creel.code=Watch::Creel::Held;
    P.creel.rank=1;
    M.stores.iron=1;
    M.use(0);
    M.act(0,Coin::request(1,Coin::Ward));
    M.use(0);
    TestTrue(TEXT("A coin never replaces repair, plating or the held fish"),
        M.gates[1]==120 && !M.stores.iron && !M.bait && P.creel.held() && M.pennies[1]==1);
    M.use(0);
    TestTrue(TEXT("Both defenses fit and replicate"),M.bait==2 && !P.creel.held() && M.pennies[1]==1 && mirrors(M));
    M.choice=1; M.relics=7;
    M.grubs=true; M.ripe=false; M.crop=Watch::KitchenGarden::Rush;
    M.fox.owner=0; M.fox.guard=2;
    M.ready(0);
    M.spawnTimer=30;
    auto& First=foe(M,0,11);
    M.tick(.01f);
    TestTrue(TEXT("Bait goes before a penny"),!M.bait && M.gates[1]==120 && First.chill>0 && M.pennies[1]==1);
    foe(M,1,11);
    M.tick(.01f);
    TestTrue(TEXT("Ward cancels the next strike and never repairs over 120"),
        M.pennies[1]==6 && M.gates[1]==120 && P.practice.ready==Coin::Ward && mirrors(M));
    foe(M,2,11);
    M.tick(.01f);
    TestEqual(TEXT("Subsequent hits see only rush, shared water and Pip"),M.gates[1],117);
    Watch::Match Mending;
    dusk(Mending,Coin::Ward);
    Mending.tick(.01f);
    TestTrue(TEXT("One ward actually repairs twelve on a basic gate"),
        Mending.gates[1]==72 && Mending.stage(1)==2 && mirrors(Mending));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyElements,"Lastwatch.Gameplay.Pennies.Elements",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyElements::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    Watch::Match Flame;
    dusk(Flame,Coin::Fire);
    auto& Burning=Flame.enemies[0];
    Burning.burn=.85f;
    Burning.source=0;
    Flame.tick(.01f);
    TestTrue(TEXT("A keeper's burn keeps its source"),Burning.source==0 && Burning.burn<.86f && Flame.pennies[1]==2);
    Burning.alive=false;
    auto& Fresh=foe(Flame,1,11);
    Fresh.hp=35;
    Flame.tick(.01f);
    TestTrue(TEXT("Fire ignites a fresh attacker for 2.4 seconds"),Fresh.burn==2.4f && Fresh.source==-1 &&
        Flame.pennies[1]==7 && Flame.gates[1]==40 && mirrors(Flame));
    Flame.tick(1); Flame.tick(1);
    TestTrue(TEXT("Fire kills grant no unearned progress"),!Fresh.alive && !Flame.players[0].kills &&
        !Flame.players[0].xp && Flame.players[0].practice.ready==Coin::Fire);

    Watch::Match Ice;
    dusk(Ice,Coin::Ice);
    auto& Near=foe(Ice,1,14.9f);
    auto& Farther=foe(Ice,2,15.1f);
    auto& Behind=foe(Ice,3,8.4f);
    auto& Hot=foe(Ice,4,12.2f); Hot.burn=.9f;
    Ice.tick(.01f);
    TestTrue(TEXT("Frost covers four metres on the struck side and preserves fire"),
        Ice.enemies[0].chill==3.5f && Near.chill>3.45f && !Farther.chill && !Behind.chill && !Hot.chill &&
        Hot.burn>0 && Ice.pennies[1]==8 && Ice.gates[1]==50 && mirrors(Ice));
    const auto Reaction=Watch::Resonance::impact(3,20,Near.burn,Near.chill);
    TestTrue(TEXT("A later arc can consume gate frost"),Reaction.combo==Watch::Resonance::Conduction && !Near.chill);

    Watch::Match Arc;
    dusk(Arc,Coin::Lightning);
    auto& Outer=foe(Arc,1,15.9f);
    auto& Middle=foe(Arc,2,13.7f);
    auto& Inner=foe(Arc,3,12.2f);
    auto& Inside=foe(Arc,4,9.f);
    Arc.enemies[0].hp=11;
    Arc.tick(.01f);
    TestTrue(TEXT("The attack lands even if feedback kills the striker. Arc takes only two nearest clear targets"),
        !Arc.enemies[0].alive && Arc.gates[1]==50 && Outer.hp==80 && Middle.hp==62 && Inner.hp==62 &&
        Inside.hp==80 && Arc.pennies[1]==9 && !Arc.players[0].kills && mirrors(Arc));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyBlood,"Lastwatch.Gameplay.Pennies.Blood",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyBlood::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    Watch::Match M;
    dusk(M,Coin::Blood);
    M.join(1); M.join(2); M.join(3);
    auto& A=M.players[0];
    auto& B=M.players[1];
    auto& Distant=M.players[2];
    auto& Down=M.players[3];
    B.x=6.f; B.y=0;
    Distant.x=4.9f; Distant.y=0; Distant.hp=10;
    Down.x=8; Down.y=0; Down.hp=0; Down.down=3;
    M.tick(.01f);
    TestTrue(TEXT("The coin waits through a strike with no eligible recipient"),
        M.enemies[0].hp==80 && M.pennies[1]==5 && M.gates[1]==50);
    A.hp=71; B.hp=36;
    auto& Next=foe(M,1,11);
    M.tick(.01f);
    TestTrue(TEXT("The weakest living keeper within five metres receives eighteen health"),
        B.hp==54 && A.hp==71 && Next.hp==62 && !Down.hp && Distant.hp==10 && M.pennies[1]==10 && mirrors(M));
    Watch::Match Last;
    dusk(Last,Coin::Blood);
    Last.players[0].hp=88; Last.enemies[0].hp=7;
    Last.tick(.01f);
    TestTrue(TEXT("No more health than the victim had"),Last.players[0].hp==95 && !Last.enemies[0].alive);
    Watch::Match Empty;
    dusk(Empty,Coin::Blood);
    Empty.gates[1]=1;
    Empty.tick(.01f);
    TestTrue(TEXT("A broken gate loses an unused coin"),!Empty.gates[1] && !Empty.pennies[1] && mirrors(Empty));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyPacket,"Lastwatch.Gameplay.Pennies.Packet",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyPacket::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    Watch::Match M,Guest;
    morning(M,Watch::PlayerCount);
    M.day=1;
    M.setValley(Watch::Wayline::nextSeed(1048));
    M.wayline=true; M.homeSeed=1048;
    M.relics=7; M.choice=3;
    M.relays=2; M.relayLane=1;
    for(int& hp:M.gates) hp=120;
    for(auto& Foe:M.enemies) Foe.alive=true;
    M.phase=Stage::Night;
    const auto Base=Watch::encode(M);
    M.pennies[0]=Coin::coin(Coin::Lightning,true);
    M.pennies[1]=Coin::coin(Coin::Ward);
    M.pennies[2]=Coin::coin(Coin::Blood,true);
    const auto Full=Watch::encode(M);
    if(!TestTrue(TEXT("All three gate records share two bytes with the well on a full outpost"),
        !Base.empty() && Full.size()==Base.size() && mirrors(M))) return false;

    // Exercise every combination of live marks and spent coppers. A
    // consumed school still occupies its place until dawn.
    bool Exhaustive=true;
    for(int A=0;A<=10;++A)
    for(int B=0;B<=10;++B)
    for(int C=0;C<=10;++C)
    {
        const int Labels[]={A,B,C};
        bool Legal=true;
        for(int I=0;I<3;++I)
        {
            M.pennies[I]=Labels[I];
            for(int J=0;J<I;++J)
                if(Labels[I] && Labels[J] && (Labels[I]-1)%5==(Labels[J]-1)%5) Legal=false;
        }
        const int Raw=Coin::pack(M);
        if((Raw>=0)!=Legal) Exhaustive=false;
        if(!Legal) continue;
        Coin::unpack(Guest,Raw);
        Exhaustive &= Guest.choice==3 && Guest.relics==7 && Guest.pennies[0]==A &&
            Guest.pennies[1]==B && Guest.pennies[2]==C;
    }
    TestTrue(TEXT("All 1,331 formations, including duplicate schools"),Exhaustive);
    M.pennies[0]=0; M.pennies[1]=0;
    M.pennies[2]=11;
    TestTrue(TEXT("A malformed family cannot wrap into the next lane"),Watch::encode(M).empty());
    M.pennies[2]=-1;
    TestTrue(TEXT("Negative coin rejected"),Watch::encode(M).empty());
    M.pennies[2]=1; M.gates[2]=0;
    TestTrue(TEXT("No active coin on a destroyed gate"),Watch::encode(M).empty());
    M.gates[2]=120; M.pennies[2]=6; M.phase=Stage::Day;
    TestTrue(TEXT("No spent coin by day"),Watch::encode(M).empty());
    M.pennies[2]=0; M.choice=4;
    TestTrue(TEXT("A well decision cannot spill into gate A"),Watch::encode(M).empty());
    M.choice=3; M.relics=8;
    TestTrue(TEXT("A relic cannot spill into a well decision"),Watch::encode(M).empty());

    int Fields=0;
    auto High=Base, Duplicate=Base;
    for(std::size_t I=0;I<Full.size();++I)
    {
        if(Base[I]==Full[I]) continue;
        High[I]=255;
        // 31 (all relics and third choice) + (1 + 11) * 32.
        Duplicate[I]=Fields ? 1:159;
        ++Fields;
    }
    Guest.core=16.f;
    TestTrue(TEXT("Bad digits and duplicate schools fail without replacing a view"),
        Fields==2 && !Watch::decode(High.data(),int(High.size()),Guest) &&
        !Watch::decode(Duplicate.data(),int(Duplicate.size()),Guest) && Guest.core==16.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPennyKeysArt,"Lastwatch.Gameplay.Pennies.Hooks",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPennyKeysArt::RunTest(const FString&)
{
    using namespace WatchPennyChecks;
    using Key=EWatchKey;
    namespace Art=Watch::PennyArt;
    FWatchKeys Input;
    TestTrue(TEXT("Default action uses Cast"),Input.PennyKey()==EKeys::F);
    Input.Rebind(int(Key::Cast),EKeys::T);
    TestTrue(TEXT("Custom Cast follows into the book"),Input.PennyKey()==EKeys::T);
    Input.Rebind(int(Key::Arts),EKeys::F);
    bool Distinct=true;
    for(const FKey& K:{EKeys::One,EKeys::Five,EKeys::Enter,EKeys::Left,EKeys::Tab,EKeys::LeftMouseButton})
    {
        Input.Rebind(int(Key::Cast),K);
        Distinct &= !FWatchKeys::PageControl(Key::Arts,Input.PennyKey()) &&
            Input.PennyKey()!=Input[Key::Arts] && Input.PennyKey()!=K;
    }
    TestTrue(TEXT("Closing, turning and reading never spend the charges"),Distinct);
    Watch::Match M;
    morning(M);
    for(int& Gate:M.gates) Gate=60;
    bool Accessible=true;
    for(unsigned Seed=1;Seed<=4096;++Seed)
    {
        M.setValley(Seed);
        for(int Lane=0;Lane<3;++Lane)
        for(float Offset:{-1.35f,1.35f})
        {
            auto& P=M.players[0];
            P.x=10.f+Offset;
            P.y=6.f*(Lane-1);
            Accessible &= M.pennyGate(0)==Lane;
        }
    }
    TestTrue(TEXT("Both sides of each built gate remain reachable in all climates"),Accessible);
    Watch::Brush Hook;
    Art::hook(Hook);
    bool Clear=!Hook.pieces.empty();
    for(int Family=0;Family<Coin::Count;++Family)
    {
        Watch::Brush Face;
        Art::face(Face,Family);
        int Enamel=0;
        for(auto& Piece:Face.pieces)
        {
            if(Piece.glow && Piece.rgb==Art::Inlay[Family]) ++Enamel;
            Clear &= Piece.sx>0 && Piece.sy>0 && Piece.sz>0 &&
                std::abs(Piece.x)<.05f && std::abs(Piece.y)<.17f && std::abs(Piece.z)<.17f;
        }
        Clear &= Enamel>=6 && Face.pieces.size()<=61;
        for(int Lane=0;Lane<3;++Lane)
        {
            M.pennies[Lane]=Coin::coin(Family);
            Clear &= Art::position(M,Family)==Lane;
            M.pennies[Lane]=Coin::coin(Family,true);
            Clear &= Art::position(M,Family)==Lane;
            M.gates[Lane]=0;
            Clear &= Art::position(M,Family)==-1;
            M.gates[Lane]=60;
            M.pennies[Lane]=0;
        }
    }
    TestTrue(TEXT("Five distinct enamel stamps, one reusable mesh each, both sides below the rail"),Clear);
    return true;
}
#endif
