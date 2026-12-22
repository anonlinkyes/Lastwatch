#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../SixArt.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSkySignal,"Lastwatch.Gameplay.Six.Signal",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWatchSkySignal::RunTest(const FString&)
{
    using namespace Watch::Six;
    bool Smooth=true;
    for(float Clock:{.0f,1.23f,2.78f,3.66f,5.4f,7.1f,9.96f})
    {
        const int Count=Clock==.0f || Clock>9.f ? 0:Clock<1.5f ? 2:Clock<3.f ? 3:Clock<4.f?4:5;
        for(int I=0;I<Lamps;++I)
        {
            const float Sample=pulse(Clock,I);
            TestEqual(TEXT("Lit windows tell the story in sequence"),Sample,I<Count ? 1.f:0.f,.001f);
            TestEqual(TEXT("Same pattern twenty cycles later"),pulse(Clock+20.f*Cycle,I),Sample,.001f);
        }
    }
    for(int I=0;I<Lamps;++I)
    {
        int Rise=0,Fall=0;
        float Before=0;
        for(int J=1;J<=1248;++J)
        {
            const float Now=pulse(J/120.f,I);
            if(Before<.5f && Now>=.5f) ++Rise;
            if(Before>.5f && Now<=.5f) ++Fall;
            if(!FMath::IsFinite(Now) || Now<0 || Now>1 || FMath::Abs(Before-Now)>.05f) Smooth=false;
            Before=Now;
        }
        TestEqual(TEXT("Single soft light per signal"),Rise,1);
        TestEqual(TEXT("One dimmer fall"),Fall,1);
    }
    TestTrue(TEXT("No abrupt pulses"),Smooth);
    TestEqual(TEXT("No preceding pull"),pulse(5,-1),0.f);
    TestEqual(TEXT("No extra pull"),pulse(5,5),0.f);
    TestTrue(TEXT("Pause between groups"),Steps[3]-Steps[2]>2.f*(Steps[1]-Steps[0]));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSchoolGeometry,"Lastwatch.Gameplay.Six.Geometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWatchSchoolGeometry::RunTest(const FString&)
{
    Watch::Brush B[3];
    Watch::Six::coach(B[0]);
    Watch::Six::signal(B[1]);
    Watch::Six::pollen(B[2]);
    for(const auto& Group:B)
    {
        TestFalse(TEXT("Each visible layer has a mesh"),Group.pieces.empty());
        for(const auto& P:Group.pieces)
        {
            if(!(P.sx>.001f && P.sy>.001f && P.sz>.001f &&
                P.sx<40 && P.sy<40 && P.sz<40 &&
                FMath::Abs(P.x)<24.f && FMath::Abs(P.y)<6.f && FMath::Abs(P.z)<13.f &&
                FMath::IsFinite(P.pitch+P.roll+P.yaw)))
            {
                AddError(TEXT("Invalid carriage instance or appears too close to the ground"));
                return false;
            }
        }
    }
    return true;
}
#endif
