#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../LandscapeMesh.h"
#include "../../LandscapeRegions.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHorizonTest,"Lastwatch.Gameplay.Regions.Horizon",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchHorizonTest::RunTest(const FString&)
{
    namespace Regions=Watch::Regions;
    for (const unsigned Seed : {0u,1048u,1049u,1050u,1051u})
    {
        const bool Journey=Seed!=0;
        const auto Climate=Regions::biome(Seed);
        Valley::FCanvasMesh Ground,Trees,Backdrop;
        Regions::ApplyLandscape(Ground,Trees,Backdrop,Seed,Journey);
        const FString Label=FString::Printf(TEXT("Seed %u "),Seed);
        const int32 Count=Backdrop.Swatches.Num();
        if (!TestTrue(Label+TEXT("the backdrop is bounded and has complete vertex data"),
            Count>2500 && Count<65000 && Count*3==Backdrop.Positions.Num() &&
            Count*3==Backdrop.Colors.Num() && Count*3==Backdrop.Normals.Num())) return false;
        int32 Slopes=0,Gradients=0,Highlights=0,Firs=0;
        bool bValid=true,bClear=true;
        double Summit=0.;
        bool Directions[24]{};
        double Crest[96]{};
        for (int32 I=0;I<Count;++I)
        {
            // Check only the continuous slope sheets. The same combined
            // draw also contains sea foam and the stone arch at the pass.
            const uint32 Hue=Backdrop.Swatches[I];
            if (Hue==0x253e4e || Hue==0x153536) ++Firs;
            const bool bRidge=Hue==0x213e40 || Hue==0x465978 || Hue==0x75869f ||
                Hue==0x405867 || Hue==0x476580 || Hue==0x718ca6 ||
                Hue==0x984b39 || Hue==0xc58470 || Hue==0x658b8d;
            if (!bRidge) continue;
            const int32 Start=I*3;
            if (!Backdrop.Normals[Start].Equals(Backdrop.Normals[Start+1],.001)) ++Slopes;
            if (!Backdrop.Colors[Start].Equals(Backdrop.Colors[Start+1],.001f)) ++Gradients;
            for (int32 K=Start;K<Start+3;++K)
            {
                const FVector P=Backdrop.Positions[K]*.01;
                const auto& C=Backdrop.Colors[K];
                Summit=FMath::Max(Summit,P.Z);
                bValid &= !P.ContainsNaN() && Backdrop.Normals[K].IsNormalized() &&
                    FMath::IsFinite(C.R+C.G+C.B) && C.A==1.f;
                bClear &= P.X< -15. || P.X>(Journey ? 150. : 44.) || FMath::Abs(P.Y)>17.;
                if (P.Z>20. && C.B>.43f && C.G>.36f) ++Highlights;
                if (P.Z>5.)
                {
                    const double A=FMath::Atan2(P.Y,P.X-(Journey ? 63. : 16.));
                    Directions[FMath::Clamp(int32(12.+A*(12./UE_DOUBLE_PI)),0,23)]=true;
                    const int32 Slice=FMath::Clamp(int32(48.+A*(48./UE_DOUBLE_PI)),0,95);
                    Crest[Slice]=FMath::Max(Crest[Slice],P.Z);
                }
            }
        }
        int32 Sectors=0;
        for (bool Seen : Directions) if (Seen) ++Sectors;
        TestTrue(Label+TEXT("slopes have valid normals and stay outside both road and settlement"),
            bValid && bClear);
        TestTrue(Label+TEXT("the rendered ridges retain continuous slope normals and varied pigments"),
            Slopes>500 && Gradients>500);
        if (Climate==Regions::Island)
            TestTrue(TEXT("Separated island chains leave open sea"),Sectors>=4 && Sectors<22 && Summit>11.);
        else
        {
            TestTrue(Label+TEXT("the hills enclose the whole route"),Sectors==24);
            if (Climate==Regions::Desert)
                TestTrue(TEXT("The red benches stay below the snow ranges"),Summit>20. && Summit<50.);
            else
            {
                TestTrue(Label+TEXT("high exposed crests carry snow"),Summit>45. && Highlights>160);
                int32 Passes=0,Peaks=0;
                for (const double Z : Crest)
                {
                    if (Z>5. && Z<Summit*.51) ++Passes;
                    if (Z>Summit*.68) ++Peaks;
                }
                TestTrue(Label+TEXT("several deep passes separate the high summits"),
                    Passes>6 && Peaks>4);
                TestTrue(Label+TEXT("the foreground ridge carries a broken line of firs"),
                    Firs>900 && Firs<6800);
            }
        }
        AddInfo(FString::Printf(TEXT("%s%d backdrop triangles, %.1f m summit, %d of 24 skyline sectors"),
                *Label,Count,Summit,Sectors));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchConjunctionFrame,"Lastwatch.Gameplay.Regions.Conjunction",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchConjunctionFrame::RunTest(const FString&)
{
    // Keep these angular extents in step with the painted sky. Measure
    // both the high ground and the tops of its firs, from the beacon,
    // the centre barricade and the outermost torch on the street.
    const FVector Sunward=FVector(.97,-.19,.30).GetSafeNormal();
    const FVector Veil=(Sunward+FVector(.036,.074,.028)).GetSafeNormal();
    for (const unsigned Seed : {1048u,1049u})
        for (const bool Journey : {false,true})
        {
            Valley::FCanvasMesh Floor,Trees,Backdrop;
            Watch::Regions::ApplyLandscape(Floor,Trees,Backdrop,Seed,Journey);
            double Space=1.;
            for (int32 I=0;I<Backdrop.Swatches.Num();++I)
            {
                const uint32 Hue=Backdrop.Swatches[I];
                if (Hue!=0x213e40 && Hue!=0x465978 && Hue!=0x75869f && Hue!=0x405867 &&
                    Hue!=0x476580 && Hue!=0x718ca6 && Hue!=0x153536 && Hue!=0x405e4d &&
                    Hue!=0x253e4e && Hue!=0x79969f) continue;
                const FVector A=Backdrop.Positions[I*3]*.01;
                const FVector B=Backdrop.Positions[I*3+1]*.01;
                const FVector C=Backdrop.Positions[I*3+2]*.01;
                if (FMath::Max3(A.X,B.X,C.X)<40. || FMath::Min3(A.Y,B.Y,C.Y)>1.) continue;
                for (double X : {2.1,10.,29.})
                    for (const FVector& P : {A,B,C,(A+B+C)/3.})
                    {
                        const FVector Direction=(P-FVector(X,0,1.6)).GetSafeNormal();
                        Space=FMath::Min3(Space,FVector::Dist(Direction,Sunward)-.073,
                            FVector::Dist(Direction,Veil)-.061);
                    }
            }
            const FString Label=FString::Printf(TEXT("Seed %u %s"),Seed,Journey ? TEXT("road") : TEXT("town"));
            TestTrue(Label+TEXT(" leaves room around both discs above the mountain pass"),Space>.008 && Space<.56);
            AddInfo(FString::Printf(TEXT("%s minimum clearance %.3f rad"),*Label,Space));
        }
    return true;
}
#endif
