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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchShopCeilings,"Lastwatch.Gameplay.Workshop.ShopCeilings",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchShopCeilings::RunTest(const FString&)
{
    using namespace Watch;
    for(const auto& Lot:Market::Lots)
    {
        if(Lot.Sign<Market::Gunsmith)continue;
        Brush Roof;
        MarketArt::roofline(Roof,Lot.Sign);
        // Check the volume available to the player, not only the door.
        // The third flue previously descended through the pottery ceiling.
        for(const auto& P:Roof.pieces)
        {
            const FTransform T(FRotator(P.pitch,P.yaw,P.roll),FVector(P.x,P.y,P.z));
            const FVector R=.5*FVector(P.sx,P.sy,P.sz);
            const FBox Bounds=FBox(-R,R).TransformBy(T);
            if(Bounds.Max.X>Market::RearLimit && Bounds.Min.X<Market::InnerX &&
               Bounds.Min.Y<Market::RightLimit && Bounds.Max.Y>Market::LeftLimit &&
               Bounds.Min.Z<2.39)
            {
                AddError(FString::Printf(TEXT("Low roof at %hs (%.2f, %.2f, %.2f)"),Lot.Name,P.x,P.y,Bounds.Min.Z));
                break;
            }
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCounterFixtures,"Lastwatch.Gameplay.Workshop.CounterFixtures",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCounterFixtures::RunTest(const FString&)
{
    using namespace Watch;
    using namespace Watch::PrintShop;
    int32 Drawn[Count]={};
    for(const auto& Image:Prints)
    {
        ++Drawn[Image.Tile];
        TestTrue(TEXT("Art stays inside the mip bleed margin"),
            Image.Top>=Trim && Image.Bottom<=Size-Trim && Image.Bottom>Image.Top);
        TestTrue(TEXT("Frames stay behind the counter and below the ceiling"),
            Image.X<=-1.25f && Image.Z+.5f*Image.Height<Market::Ceiling);
        // A mounted sheet must touch the front of its actual backing,
        // including the face on the radio and the rounded clock case.
        Brush Shop;
        MarketArt::work(Shop,Image.Shop);
        bool Attached=false;
        for(const auto& P:Shop.pieces)
        {
            if(FMath::Abs(P.y-Image.Y)>.001f || FMath::Abs(P.z-Image.Z)>.001f)continue;
            const bool Dial=Image.Base==Mount::Dial;
            if((Dial && P.kind!=3) || (!Dial && P.kind!=0))continue;
            const float Gap=Image.X-P.x-.5f*(Dial?P.sz:P.sx);
            if(Gap>0 && Gap<=.006f && P.sy>=Image.Width && (Dial?P.sx:P.sz)>=Image.Height)Attached=true;
        }
        if(!Attached)AddError(FString::Printf(TEXT("No support for print %d in trade %d"),int(Image.Tile),int(Image.Shop)));
    }
    for(int32 I=0;I<Count;++I)TestEqual(TEXT("Every panel used once except the split radio tile"),Drawn[I],I==Wireless?2:1);

    Brush Optics;
    MarketArt::scope(Optics,0,0,0);
    const FVector Centre(0,0,.621);
    const FVector Axis(0,-FMath::Cos(FMath::DegreesToRadians(17.)),FMath::Sin(FMath::DegreesToRadians(17.)));
    int32 Parts=0;
    for(const auto& P:Optics.pieces)
    {
        if(FMath::Abs(P.y)<.08f)continue;
        const FVector Along=FRotator(P.pitch,P.yaw,P.roll).RotateVector(FVector::UpVector);
        const FVector D=FVector(P.x,P.y,P.z)-Centre;
        TestTrue(TEXT("The surveyor's fittings follow the bore"),
            FVector::DotProduct(Along,Axis)>.99999 && FVector::CrossProduct(D,Axis).Length()<.0001);
        ++Parts;
    }
    TestTrue(TEXT("Surveyor has a draw tube, barrel, eyepiece and objective"),Parts>=4);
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
