#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FieldAdvice.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWelcomeAdviceTest,"Lastwatch.Gameplay.Advice.FirstFight",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWelcomeAdviceTest::RunTest(const FString&)
{
    using namespace Watch;
    using namespace Watch::FieldAdvice;
    Match Town;
    Town.join(0);
    Town.begin(1048,false);
    float Day=-1,Start=-1;
    TestFalse(TEXT("Ordinary morning gets no combat card"),firstFight(Town,0,true,false,Day));
    Town.phase=Phase::Night; Town.clock=116.f; Town.nightLeft=26.f;
    TestFalse(TEXT("Existing keeper does not get a greeting at nightfall"),firstFight(Town,0,true,false,Day));
    TestFalse(TEXT("Do not age a vacant post"),firstFight(Town,1,true,false,Start));
    TestTrue(TEXT("New keeper"),Town.join(1));
    auto& P=Town.players[1];
    TestTrue(TEXT("Night guest sees their controls"),firstFight(Town,1,true,false,Start));
    TestFalse(TEXT("Do not cover the sight"),firstFight(Town,1,true,true,Start));
    P.hurt=.01f;
    TestFalse(TEXT("Do not cover incoming damage"),firstFight(Town,1,true,false,Start));
    P.hurt=0;
    P.noticeTime=1;
    TestFalse(TEXT("Other communications take precedence"),firstFight(Town,1,true,false,Start));
    P.noticeTime=0;
    Town.clock+=6.75f;
    TestTrue(TEXT("Cue returns briefly if still idle"),firstFight(Town,1,true,false,Start));
    Town.clock+=.25f;
    TestFalse(TEXT("Seven seconds elapsed"),firstFight(Town,1,true,false,Start));
    Start=-1;
    P.shots=1;
    TestFalse(TEXT("Active defender no longer needs the controls"),firstFight(Town,1,true,false,Start));
    P.shots=0;
    TestFalse(TEXT("A shot counter wrap cannot restore the card"),firstFight(Town,1,true,false,Start));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryEssentialsTest,"Lastwatch.Gameplay.Advice.StoryEssentials",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FStoryEssentialsTest::RunTest(const FString&)
{
    using namespace Watch::FieldAdvice;
    for(int I=0;I<=4;++I)
    {
        TestTrue(TEXT("Essentials compact after taking a weapon and at every later dawn"),
            compact(true,false,I,false,false)==(I==0 || I>=3));
        TestFalse(TEXT("Full guide kept out of ADS"),compact(false,false,I,false,false));
        TestFalse(TEXT("Keep fishing timing"),compact(true,true,I,true,false));
        TestFalse(TEXT("Always show recall"),compact(true,true,I,false,true));
    }
    TestTrue(TEXT("Lower the guide while aiming"),compact(false,true,3,false,false));
    return true;
}
#endif
