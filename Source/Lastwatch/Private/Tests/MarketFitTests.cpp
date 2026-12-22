#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MarketScenarios.h"
#include "../../TownMotion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchStreetTests,"Lastwatch.Gameplay.Workshop.StreetVisits",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchStreetTests::RunTest(const FString&)
{
    using namespace LastwatchTests;
    for(auto Check:{MarketInteriors,MarketBook,MarketPeers})
        if(const auto* Message=Check())AddError(UTF8_TO_TCHAR(Message));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMarketFit,"Lastwatch.Gameplay.Workshop.MarketFastenings",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMarketFit::RunTest(const FString&)
{
    using namespace Watch::TownMotion;
    // Both clamped corners must ride the same line through gusts. Checking
    // just the centre at rest would miss the old rigid-strip failure.
    double Gap=0;
    for(int32 I=0;I<Signs;++I)
    {
        const double A=-11.7+.9*segment(I),B=A+.9;
        const double X=100.*Watch::SurvivorArt::Crossings[I/PerSpan];
        const FVector L(X,A*100.,Watch::SurvivorArt::wire(A)*100.);
        const FVector R(X,B*100.,Watch::SurvivorArt::wire(B)*100.);
        for(int32 Frame=0;Frame<81;++Frame)
        {
            const auto T=marketPose(I,Frame*.127f);
            for(float Side:{-14.3f,14.3f})
            {
                const auto Tack=T.TransformPosition(FVector(0,Side,0));
                Gap=FMath::Max(Gap,FMath::PointDistToSegment(Tack,L,R));
            }
        }
    }
    TestTrue(TEXT("All banner ties stay within 0.1 mm of the sloping line"),Gap<.01);
    for(int32 I=Fans;I<MarketCount;++I)
    {
        Watch::Brush B;
        market(B,I);
        int32 Arms=0,Paddles=0;
        for(const auto& P:B.pieces)
        {
            if(P.kind!=0 || !(FMath::IsNearlyEqual(P.sz,1.15f) || FMath::IsNearlyEqual(P.sz,.521f)))continue;
            const bool Beam=P.sz>1.f;
            if(Beam)++Arms;else ++Paddles;
            const FVector Middle(P.x,P.y,P.z);
            const FVector Direction=FRotator(P.pitch,P.yaw,P.roll).RotateVector(FVector::UpVector);
            const FVector Inside=Middle-Direction*(.5*P.sz);
            const double Along=FVector::DotProduct(Direction,Middle);
            const auto Lateral=(Middle-Direction*Along).Size();
            if(Beam) TestTrue(TEXT("Inner spar seats in the hub"),Inside.Size()<.225 && Lateral<.001);
            else TestTrue(TEXT("Sheet bears on spar"),Along>.6 && Along<1.16 && Lateral<.09);
            for(int32 Frame=0;Frame<36;++Frame)
            {
                const auto T=marketPose(I,.237f*Frame);
                const auto Distance=FVector::Dist(T.GetLocation(),T.TransformPosition(Inside*100.));
                if(Distance>(Beam?22.5:67.)) { AddError(TEXT("Blade separates in rotation"));break; }
            }
        }
        TestEqual(TEXT("Eight structural spars"),Arms,8);
        TestEqual(TEXT("Eight metal paddles"),Paddles,8);
    }
    return !HasAnyErrors();
}
#endif
