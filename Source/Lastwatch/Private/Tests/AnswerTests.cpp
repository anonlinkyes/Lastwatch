#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchPacket.h"

namespace LastwatchAnswerTests
{
    namespace Coil=Watch::Answer;

    static void watch(Watch::Match& M)
    {
        M.join(0);
        M.begin(1048,false);
        M.relics=3;
        auto& P=M.players[0];
        P.rank=2;
        P.charges=8;
        P.x=14; P.y=0;
    }

    static void trained(Watch::Player& P)
    {
        for(int I=0;I<Watch::SpellPractice::Needed;++I)
        {
            P.practice.confirm(Coil::Blood);
            P.practice.confirm(Coil::Lightning);
        }
    }

    static void armed(Watch::Match& M)
    {
        watch(M);
        auto& P=M.players[0];
        trained(P);
        M.equip(0,Coil::Weapon,0);
        M.ready(0);
        M.spawnTimer=10;
        P.hp=80;
        auto& E=M.enemies[0];
        E.alive=true; E.x=19; E.y=0; E.hp=300; E.yaw=180;
    }

    // Aim from the real eye position at a standing skeleton's local target.
    static bool shoot(Watch::Match& M,float Height=Watch::Weak[0].z)
    {
        const auto& P=M.players[0];
        const float DX=M.enemies[0].x-Watch::Weak[0].x-P.x;
        return M.fire(0,0,std::atan2(Height-P.eyeZ(),DX)*57.29577951f);
    }

    static bool roundTrip(const Watch::Match& M)
    {
        const auto Data=Watch::encode(M);
        Watch::Match Client;
        if(Data.empty() || Data.size()>Watch::Packet::MaxBytes ||
            !Watch::decode(Data.data(),int(Data.size()),Client) || Watch::encode(Client)!=Data) return false;
        for(int I=0;I<Watch::PlayerCount;++I)
        {
            if(!M.players[I].active) continue;
            if(Coil::earned(M,I)!=Coil::earned(Client,I) || M.players[I].notice!=Client.players[I].notice ||
                M.hud(I).notice!=Client.hud(I).notice) return false;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerUnlockTest,"Lastwatch.Gameplay.Answer.Unlock",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerUnlockTest::RunTest(const FString&)
{
    using namespace LastwatchAnswerTests;
    Watch::Match M;
    watch(M);
    auto& P=M.players[0];
    trained(P);
    TestFalse(TEXT("Memories and regulator alone do not grant the weapon"),Coil::earned(M,0));
    if(!TestTrue(TEXT("Six charges at the ordinary bench fit the coil once"),
        M.equip(0,Coil::Weapon,0) && P.charges==2 && P.notice==Coil::Mounted &&
        Coil::earned(M,0) && roundTrip(M))) return false;
    bool bUnique=true;
    for(int32 I=0;I<Watch::Arsenal::Count;++I) bUnique &= Coil::fitted(M,0,I)==(I==Coil::Weapon);
    TestTrue(TEXT("Exactly one model takes this winding"),bUnique && !Coil::earned(M,-1) &&
        !Coil::earned(M,Watch::PlayerCount) && !Coil::earned(M,1));
    TestTrue(TEXT("Refitting every conventional part is free and keeps the coil"),
        M.equip(0,Coil::Weapon,11) && P.parts()==11 && P.charges==2 && P.notice!=Coil::Mounted &&
        Coil::earned(M,0) && M.equip(0,0,0) && Coil::earned(M,0));
    M.relics=5;
    TestFalse(TEXT("Other relics cannot take the place of the regulator"),Coil::earned(M,0));
    const auto& Reg=M.map.relics[1];
    P.x=Reg.x; P.y=Reg.y+(Reg.y<0?1.22f:-1.22f);
    M.use(0);
    TestTrue(TEXT("Finding the regulator last also fits a stored rifle"),
        M.relics==7 && Coil::earned(M,0) && M.hud(0).notice.find("Ruth's Answer")!=std::string::npos);
    M.join(1);
    auto& B=M.players[1];
    B.owned=P.owned;
    B.rank=P.rank;
    B.practice.marks[3]=3;
    B.practice.marks[4]=2;
    TestFalse(TEXT("School practice stays personal"),Coil::earned(M,1));
    M.phase=Watch::Phase::Won; M.day=3; M.epilogue=true; M.choice=2;
    M.ready(0); M.ready(1);
    TestTrue(TEXT("A stored coil travels to the outpost with its owner"),
        M.wayline && Coil::earned(M,0) && !Coil::earned(M,1) && roundTrip(M));
    M.begin(1048,false);
    TestFalse(TEXT("A new watch starts fresh"),Coil::earned(M,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerHitTest,"Lastwatch.Gameplay.Answer.Return",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerHitTest::RunTest(const FString&)
{
    using namespace LastwatchAnswerTests;
    Watch::Match M;
    armed(M);
    auto& P=M.players[0];
    auto& E=M.enemies[0];
    P.practice.marks[3]=2;
    P.practice.ready=-1;
    TestTrue(TEXT("The third useful cast can be the final requirement"),M.learn(0,3) && M.cast(0,0,0) &&
        P.castHit && P.practice.ready==3 && P.hp==80 && P.notice==Coil::Mounted && Coil::earned(M,0));
    P.castLock=0;
    const int Before=P.magic.energy;
    const float Health=E.hp;
    TestTrue(TEXT("A precise shot keeps ordinary cost and damage. One charge mends the lone shooter."),
        shoot(M) && P.lastRound==3 && P.crit && P.hp==88 && P.notice==Coil::Received && P.ammo==8 &&
        P.magic.energy==Before-11 && FMath::IsNearlyEqual(Health-E.hp,80.f,.001f) &&
        P.practice.ready==-1 && P.charges==2 && !P.xp && !P.kills && roundTrip(M));
    P.cooldown=0;
    TestTrue(TEXT("A rifle shot cannot prime its own reply"),shoot(M) && P.hp==88 && P.practice.ready==-1);

    armed(M);
    P.hp=98;
    auto& Second=M.enemies[1];
    Second.alive=true; Second.hp=180; Second.x=19; Second.y=2;
    TestTrue(TEXT("A near-full keeper receives only missing health. Ordinary bounce and arc keep exact damage."),
        shoot(M) && P.hp==100 && P.practice.ready==-1 && E.hp==220 && Second.hp==130 && P.crit);
    armed(M);
    P.hp=100;
    TestTrue(TEXT("With no target the prime remains available"),shoot(M) && P.practice.ready==3);
    P.cooldown=0; P.hp=60;
    TestTrue(TEXT("A miss preserves the prime but spends ammunition and light"),
        M.fire(0,0,28) && P.ammo==7 && P.magic.energy==78 && P.hp==60 && P.practice.ready==3);
    P.cooldown=0;
    TestTrue(TEXT("An ordinary hit alone cannot send a pulse"),shoot(M,.96f) && !P.crit &&
        P.hp==60 && P.practice.ready==3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerPartyTest,"Lastwatch.Gameplay.Answer.Party",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerPartyTest::RunTest(const FString&)
{
    using namespace LastwatchAnswerTests;
    Watch::Match M;
    armed(M);
    for(int I=1;I<6;++I)
    {
        M.join(I);
        M.players[I].x=14; M.players[I].y=float(I);
    }
    auto* Team=M.players;
    Team[1].hp=0; Team[1].down=2;
    Team[2].hp=4; Team[2].x=9; Team[2].y=0;
    Team[3].hp=3; Team[3].y=5.01f;
    Team[4].hp=40; Team[4].y=-2;
    Team[5].hp=32;
    M.gates[1]=120;
    TestTrue(TEXT("Send one pulse to the most wounded living keeper in reach, exactly five metres away"),
        shoot(M) && Team[0].hp==80 && Team[1].hp==0 && Team[2].hp==4 && Team[3].hp==3 &&
        Team[4].hp==40 && Team[5].hp==40 && Team[0].notice==Coil::Sent &&
        Team[5].notice==Coil::Received && Team[0].practice.ready==-1 && roundTrip(M));
    M.gates[1]=0;
    Team[0].cooldown=0;
    Team[0].practice.confirm(3);
    TestTrue(TEXT("An open gate restores the path to the injured keeper"),shoot(M) && Team[2].hp==12);
    M.leave(0);
    TestTrue(TEXT("A delivered reply survives the sender leaving the watch"),roundTrip(M));
    TestTrue(TEXT("A keeper cannot claim another's rifle on rejoin"),M.join(0) && !Coil::earned(M,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerIsolationTest,"Lastwatch.Gameplay.Answer.Isolation",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerIsolationTest::RunTest(const FString&)
{
    using namespace LastwatchAnswerTests;
    Watch::Match M;
    armed(M);
    auto& P=M.players[0];
    P.magic.energy=10;
    TestTrue(TEXT("A dry rifle fires plainly and keeps Live Wire"),shoot(M) && P.crit && !P.lastRound &&
        P.hp==80 && P.magic.energy==10 && P.practice.ready==3);
    P.cooldown=0; M.select(0,1);
    TestTrue(TEXT("Loaded fire overrides the enchantment"),shoot(M) && P.lastRound==1 && P.hp==80 &&
        P.practice.ready==3 && P.charges==1);
    P.cooldown=0; M.select(0,3);
    TestTrue(TEXT("The last loaded Arc works without a second light debit"),shoot(M) && P.lastRound==3 &&
        P.hp==88 && P.magic.energy==10 && !P.charges && !P.round && P.practice.ready==-1);
    armed(M);
    P.practice.marks[4]=2;
    TestTrue(TEXT("An unearned rifle keeps the original isolated-target behavior"),
        shoot(M) && P.crit && P.practice.ready==3 && P.hp==80);
    armed(M);
    M.phase=Watch::Phase::Day;
    M.enemies[0].alive=false;
    P.x=Watch::Oilskin::X;
    P.y=Watch::Oilskin::LineY;
    TestTrue(TEXT("Practice damage neither spends the prime nor heals the shooter"),
        M.fire(0,-90,-.2f) && M.yard(0) && P.hp==80 && P.practice.ready==3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerPacketTest,"Lastwatch.Gameplay.Answer.Packet",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerPacketTest::RunTest(const FString&)
{
    using namespace LastwatchAnswerTests;
    Watch::Match M;
    armed(M);
    for(int32 I=1;I<Watch::PlayerCount;++I) M.join(I);
    for(auto& Foe:M.enemies) {Foe.alive=true; Foe.x=24; Foe.y=1;}
    auto& P=M.players[0];
    P.noticeTime=2.f;
    P.notice=Coil::Sent;
    const auto Full=Watch::encode(M);
    P.notice=Coil::Received;
    auto Bad=Watch::encode(M);
    if(!TestTrue(TEXT("No extra bytes at maximum roster with all enemy slots occupied"),
        roundTrip(M) && Full.size()==Bad.size() && Full.size()<=Watch::Packet::MaxBytes)) return false;
    int Changed=0;
    for(std::size_t I=0;I<Bad.size();++I)
    {
        if(Bad[I]==Full[I]) continue;
        ++Changed;
        Bad[I]=Coil::Received+1;
    }
    Watch::Match Observer;
    Observer.core=34;
    TestTrue(TEXT("Out-of-range reports cannot overwrite a client view"),
        Changed==1 && !Watch::decode(Bad.data(),int(Bad.size()),Observer) && Observer.core==34);
    P.practice.marks[4]=2;
    P.notice=Coil::Sent;
    TestTrue(TEXT("Only an earned coil can send a reply"),Watch::encode(M).empty());
    P.notice=Coil::Mounted;
    TestTrue(TEXT("Only an earned coil can receive the fitting notice"),Watch::encode(M).empty());
    P.notice=Coil::Received;
    TestTrue(TEXT("Any wounded keeper can receive one"),roundTrip(M));
    return true;
}
#endif
