#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchGame.h"
#include "../../HordeMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPatrolCover,"Lastwatch.Gameplay.Patrol.CoverAndSound",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPatrolCover::RunTest(const FString&)
{
    namespace W=Watch::Wild;
    Watch::Match M;
    M.join(0); M.begin(1048,false);
    const auto& Map=M.map;
    M.gates[1]=120;
    TestTrue(TEXT("The beacon hides standing players"),W::concealed({2,0},{-2,0},0,M.gates,Map));
    TestFalse(TEXT("Cover behind the target is irrelevant"),W::concealed({4,0},{2,0},0,M.gates,Map));
    TestTrue(TEXT("Low at the well"),W::concealed({-1,5.4f},{-4.2f,5.4f},1,M.gates,Map));
    TestFalse(TEXT("Visible above the well"),W::concealed({-1,5.4f},{-4.2f,5.4f},0,M.gates,Map));
    TestTrue(TEXT("Sheltered by reinforced boards"),W::concealed({12,0},{8,0},1,M.gates,Map));
    TestFalse(TEXT("Visible around gate end"),W::concealed({12,2.8f},{8,2.8f},1,M.gates,Map));
    M.gates[1]=60;
    TestFalse(TEXT("Damaged boards no longer conceal"),W::concealed({12,0},{8,0},1,M.gates,Map));
    M.phase=Watch::Phase::Night;
    M.nightLeft=24; M.spawnTimer=8;
    auto& P=M.players[0];
    P.x=Map.camp.x-1.83f; P.y=Map.camp.y;
    P.crouch=1; P.duck=true;
    auto& E=M.enemies[0];
    E.alive=true; E.x=Map.camp.x+1.83f; E.y=P.y; E.hp=120;
    M.tick(.02f);
    TestEqual(TEXT("No tracking through canvas"),E.mind.memory,0.f);
    TestTrue(TEXT("A shot from cover"),M.fire(0,-90,80));
    TestTrue(TEXT("A gunshot gives away the old location"),E.mind.memory>0 && E.mind.lead.x==P.x);
    const float Heard=P.y;
    M.move(0,0,.05f);
    M.tick(.02f);
    TestTrue(TEXT("Crouching moves without broadcasting position"),E.mind.lead.y==Heard && P.y!=Heard);
    P.duck=false; P.crouch=0;
    M.tick(.02f);
    TestEqual(TEXT("Reacquire visible target"),E.mind.lead.y,P.y);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPatrolCrowd,"Lastwatch.Gameplay.Patrol.CrowdContact",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPatrolCrowd::RunTest(const FString&)
{
    namespace W=Watch::Wild;
    const auto Map=W::layout(1048);
    int Gates[3]={0,60,0};
    for(int Hz:{30,60,144})
    {
        Watch::Enemy Pack[8];
        for(auto& E:Pack){ E.alive=true; E.x=18; E.y=0; }
        Pack[7].alive=false;
        float Peak=0;
        for(int T=0;T<Hz*3;++T)
        {
            float Last[7]={};
            for(int I=0;I<7;++I) Last[I]=Pack[I].y;
            W::spread(Pack,Map,Gates,1.f/Hz);
            for(int I=0;I<7;++I) Peak=FMath::Max(Peak,FMath::Abs(Last[I]-Pack[I].y)*Hz);
        }
        TestTrue(TEXT("Bounded lateral speed"),Peak<2.902f);
        for(int I=1;I<7;++I)
            TestTrue(TEXT("Shared arrivals separate"),Pack[I].y-Pack[I-1].y>.63f);
        TestEqual(TEXT("No displacement of corpses"),Pack[7].y,0.f);
        Watch::Enemy Pair[2];
        for(auto& E:Pair){ E.alive=true; E.x=18; E.y=0; }
        Pair[1].kind=2;
        Pair[1].y=.69f;
        for(int I=0;I<Hz;++I) W::spread(Pair,Map,Gates,1.f/Hz);
        TestTrue(TEXT("Heavier foe gives less ground"),-Pair[0].y>(Pair[1].y-.69f)*2.f);
        Pair[0].y=Pair[1].y=0; Pair[0].x=10.91f; Pair[1].x=11.f;
        for(int I=0;I<Hz;++I) W::spread(Pair,Map,Gates,1.f/Hz);
        TestTrue(TEXT("A crowd cannot tunnel through the gate"),Pair[0].x>=10.909f && Pair[1].x>=11.7f);
        Watch::Match M;
        M.join(0); M.begin(1048,false);
        M.phase=Watch::Phase::Night; M.spawnTimer=30; M.nightLeft=42;
        M.players[0].x=30; M.players[0].y=7;
        for(int I=0;I<8;++I)
        {
            auto& E=M.enemies[I];
            E.x=15.5f; E.y=0; E.alive=true;
        }
        for(int I=0;I<Hz*12 && M.phase==Watch::Phase::Night;++I) M.tick(1.f/Hz);
        TestTrue(TEXT("Pursuers in a tight group can still reach and attack the beacon"),M.core<80.f);
    }
    return true;
}
#endif
