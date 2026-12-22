#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchRosterGallery.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRosterTest,"Lastwatch.Gameplay.Roster",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchRosterTest::RunTest(const FString&)
{
    namespace R=Watch::Roster;
    namespace Gallery=Watch::Roster::Gallery;
    Watch::Match W;
    W.join(0);
    TestTrue(TEXT("Only a waiting network host sees open posts when alone"),
        !R::menuVisible(0,true) && !R::menuVisible(1,false) &&
        R::menuVisible(1,true) && R::menuVisible(2,false));
    TestTrue(TEXT("Solo and invalid viewers have no field entries"),
        R::read(W,0,0,false).shown==0 && R::read(W,-1,0,false).total==0);
    TSet<FString> Names;
    for (int32 I=0; I<Watch::PlayerCount; ++I) Names.Add(FString(R::call(I)));
    TestTrue(TEXT("One nonempty call sign for each watch post"),Names.Num()==10 && !Names.Contains(FString()));

    Gallery::prepare(W,Gallery::First);
    auto T=R::read(W,0,0,false);
    TestTrue(TEXT("Two watchers require two votes and show one friend"),
        T.total==2 && T.majority()==2 && T.votes==1 && T.shown==1 && T.field[0]==1);
    T=R::read(W,1,0,false);
    TestTrue(TEXT("Guest sees host instead of own bar"),T.shown==1 && T.field[0]==0);
    auto& Guest=W.players[1];
    Guest.x=W.players[0].x; Guest.y=5;
    TestTrue(TEXT("Right, ahead, behind are relative to the camera"),
        FMath::IsNearlyEqual(R::read(W,0,0,false).members[1].bearing,90.f,.01f) &&
        FMath::IsNearlyZero(R::read(W,0,90,false).members[1].bearing,.01f) &&
        FMath::IsNearlyEqual(FMath::Abs(R::read(W,0,-90,false).members[1].bearing),180.f,.01f));
    TestTrue(TEXT("Clear view when aiming past a healthy partner"),R::read(W,0,0,true).shown==0);
    Guest.y=0; Guest.x=W.players[0].x+12.1f;
    TestTrue(TEXT("Distant healthy ally stays in the menu only"),R::read(W,0,0,false).shown==0);
    Guest.hurt=.25f;
    TestTrue(TEXT("Recent hit overrides distance and sights"),R::read(W,0,0,true).shown==1);
    Guest.hurt=0;

    Gallery::prepare(W,Gallery::First+1);
    T=R::read(W,0,0,false);
    TestTrue(TEXT("Ten defenders, five votes, six needed and only two healthy rows"),
        T.total==10 && T.votes==5 && T.majority()==6 && T.shown==2);
    Gallery::prepare(W,Gallery::First+2);
    T=R::read(W,0,0,false);
    TestTrue(TEXT("Distant critical, recent hit, then wounded nearby"),
        T.shown==3 && T.field[0]==5 && T.field[1]==4 && T.field[2]==2);
    Gallery::prepare(W,Gallery::First+3);
    T=R::read(W,0,0,false);
    TestTrue(TEXT("Return timer takes priority over critical and hurt"),
        T.shown==3 && T.field[0]==9 && T.field[1]==5 && T.field[2]==4);
    T=R::read(W,0,0,true);
    TestTrue(TEXT("Sights keep only the most urgent row"),T.shown==1 && T.field[0]==9);
    const FString SavedCall(R::call(9));
    W.leave(9);
    T=R::read(W,0,0,true);
    TestTrue(TEXT("Departures leave no stale bearing or count"),T.total==9 && T.field[0]==5 && T.members[9].slot==INDEX_NONE);
    W.join(9);
    TestTrue(TEXT("Same post on rejoin, no stale injury"),
        SavedCall==R::call(9) && R::read(W,0,0,false).members[9].care==R::Care::Nearby);
    return true;
}
#endif
