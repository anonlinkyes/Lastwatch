#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

namespace PracticeTrial
{
    void Open(Watch::Match& M)
    {
        M.join(0);
        M.begin(1048,false);
        M.phase=Watch::Phase::Night;
        M.nightLeft=31;
        M.spawnTimer=9;
        auto& P=M.players[0];
        P.x=14; P.y=0; P.yaw=0;
        auto& E=M.enemies[0];
        E.alive=true; E.hp=1200; E.x=19; E.y=0; E.yaw=180;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPracticeLedger,"Lastwatch.Gameplay.Magic.PracticeLedger",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPracticeLedger::RunTest(const FString&)
{
    namespace S=Watch::SpellPractice;
    Watch::Match M;
    M.join(0);
    auto& P=M.players[0];
    for(int N=0;N<=S::MarkMask;++N)
    {
        S::Record R;
        if(!R.unpack(N) || R.packed()!=N) { AddError(TEXT("Invalid practice packing")); return false; }
        P.round=N%4; P.xp=N%5;
        for(int Page=0;Page<Watch::Resonance::Schools;++Page)
            if(R.marks[Page]==S::Needed) R.ready=Page;
        P.practice=R;
        Watch::Match Out;
        const auto Bytes=Watch::encode(M);
        if(!Watch::decode(Bytes.data(),int(Bytes.size()),Out) ||
            Out.players[0].practice.packed()!=N || Out.players[0].practice.ready!=R.ready ||
            Out.players[0].xp!=P.xp || Out.players[0].round!=P.round)
        {
            AddError(FString::Printf(TEXT("Snapshot lost practice at %d"),N));
            return false;
        }
    }
    S::Record Invalid;
    TestFalse(TEXT("Reject reserved high bit"),Invalid.unpack(S::MarkMask+1));
    Invalid.ready=1;
    TestFalse(TEXT("Untrained effect cannot be ready"),Invalid.valid());
    P.practice.ready=6;
    TestTrue(TEXT("Reject a nonexistent bonus"),Watch::encode(M).empty());
    P.practice.ready=-1; P.practice.marks[0]=4;
    TestTrue(TEXT("Reject overtraining"),Watch::encode(M).empty());
    P.practice.marks[0]=-1;
    TestTrue(TEXT("Reject negative marks"),Watch::encode(M).empty());
    S::Record Fresh;
    for(int I=0;I<4;++I) Fresh.confirm(3);
    TestEqual(TEXT("Training caps at three"),Fresh.marks[3],3);
    Fresh.confirm(1); Fresh.confirm(1);
    TestEqual(TEXT("Studying a new school keeps the charge"),Fresh.ready,3);
    Fresh.confirm(1);
    TestEqual(TEXT("Most recent trained success replaces, never stacks"),Fresh.ready,1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPracticeField,"Lastwatch.Gameplay.Magic.UseAndDischarge",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPracticeField::RunTest(const FString&)
{
    namespace S=Watch::SpellPractice;
    for(int School=0;School<Watch::Resonance::Schools;++School)
    {
        Watch::Match M;
        PracticeTrial::Open(M);
        auto& P=M.players[0];
        auto& E=M.enemies[0];
        auto& Next=M.enemies[1];
        if(School==4) P.hp=35;
        TestTrue(TEXT("Bind starting art"),M.learn(0,Watch::Resonance::atPage(School,0)));
        TestTrue(TEXT("Cast without contact"),M.cast(0,90,0));
        TestEqual(TEXT("A cast alone earns nothing"),P.practice.marks[School],0);
        P.magic.energy=100;
        for(int I=1;I<=S::Needed;++I)
        {
            P.castLock=0; P.magic.cooldown=0;
            TestTrue(TEXT("Cast one spell"),M.cast(0,0,0));
            if(!School)
            {
                const float Before=P.hp;
                E.x=P.x+1;
                E.engaged=true; E.attack=0;
                M.tick(.02f);
                E.engaged=true; E.attack=0;
                M.tick(.02f);
                TestEqual(TEXT("Ward halves both blows"),Before-P.hp,10.f);
                E.x=19;
            }
            TestEqual(TEXT("One mark per successful cast"),P.practice.marks[School],I);
            TestEqual(TEXT("No early bonus"),P.practice.ready,I==S::Needed?School:-1);
        }
        E.chill=E.burn=0;
        Next.alive=true; Next.hp=100; Next.x=19; Next.y=1.95f;
        P.castLock=0;
        TestTrue(TEXT("Miss one weapon shot"),M.fire(0,-90,0));
        TestEqual(TEXT("Weapon misses keep the charge"),P.practice.ready,School);
        Watch::Match Out;
        auto Bytes=Watch::encode(M);
        TestTrue(TEXT("Charged state is replicable"),Watch::decode(Bytes.data(),int(Bytes.size()),Out));
        TestEqual(TEXT("Correct school primed"),Out.players[0].practice.ready,School);
        P.cooldown=0;
        const float Before=P.hp;
        const int Light=P.magic.energy;
        TestTrue(TEXT("Fire at standing enemy"),M.fire(0,0,0));
        TestEqual(TEXT("Only one charge spent"),P.practice.ready,-1);
        switch(School)
        {
            case 0: TestEqual(TEXT("Return light"),P.magic.energy,Light+14); break;
            case 1: TestEqual(TEXT("Ignite dry enemy"),E.burn,1.6f); break;
            case 2: TestEqual(TEXT("Chill persistently"),E.chill,3.5f); break;
            case 3: TestEqual(TEXT("Connect to another foe"),Next.hp,82.f); break;
            case 4: TestEqual(TEXT("Return eight health"),P.hp,Before+8.f); break;
        }
        E.chill=E.burn=0;
        P.cooldown=0;
        M.fire(0,0,0);
        TestTrue(TEXT("Second shot has no bonus"),E.chill==0 && E.burn==0 &&
            Next.hp==(School==3?82.f:100.f) && P.hp==(School==4?Before+8.f:Before) &&
            P.magic.energy==(School==0?Light+14:Light));
        TestEqual(TEXT("Training survives the shot"),P.practice.marks[School],3);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPracticeLimits,"Lastwatch.Gameplay.Magic.PracticeLimits",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPracticeLimits::RunTest(const FString&)
{
    Watch::Match M;
    PracticeTrial::Open(M);
    auto& P=M.players[0];
    auto& E=M.enemies[0];
    P.practice.marks[3]=P.practice.marks[4]=3;
    P.practice.ready=3;
    M.fire(0,0,0);
    TestEqual(TEXT("No second target keeps the arc"),P.practice.ready,3);
    P.practice.confirm(4); P.cooldown=0;
    M.fire(0,0,0);
    TestEqual(TEXT("At full health the charge stays"),P.practice.ready,4);
    P.hp=50; P.cooldown=0; E.hp=2;
    M.fire(0,0,0);
    TestEqual(TEXT("No overheal from overkill"),P.hp,52.f);
    TestEqual(TEXT("A small return still consumes one effect"),P.practice.ready,-1);
    M.begin(1048,false);
    TestEqual(TEXT("A new match starts untrained"),P.practice.packed(),0);
    PracticeTrial::Open(M);
    P.practice.marks[2]=3; P.practice.ready=2;
    M.swap(0);
    for(int I=0;I<10;++I) M.tick(.04f);
    TestTrue(TEXT("Equipped axe"),P.melee());
    E.x=P.x+1.2f; E.attack=1;
    TestTrue(TEXT("Wind up axe"),M.fire(0,0,0));
    TestEqual(TEXT("No premature discharge"),P.practice.ready,2);
    for(int I=0;I<4;++I) M.tick(.04f);
    TestTrue(TEXT("Blade contact transfers the effect"),P.practice.ready==-1 && E.chill>3.3f);
    return true;
}
#endif
