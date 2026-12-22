#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../RoadArt.h"
#include "../../VergeFlora.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchVergeTest,"Lastwatch.Gameplay.Road.Foliage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchVergeTest::RunTest(const FString&)
{
    namespace Flora=Valley::VergeFlora;
    namespace Path=Watch::Road;
    bool bWind=true;
    for (int32 I=0;I<30;++I)
    {
        const FVector P(-8.+I*3.3,14.+I*.86,1.+I*.43);
        bWind &= Flora::surfaceUV(Valley::Bark,true,P,FVector2D(0.,0.))==
                 Flora::surfaceUV(Valley::Foliage,true,P,FVector2D(1.,1.));
        bWind &= Flora::surfaceUV(Valley::Foliage,false,P,FVector2D(0.,0.))==FVector2D(P.X,P.Y);
    }
    TestTrue(TEXT("tree leaves and wood share the wind phase, grass follows the bank"),bWind);
    for (uint32 Seed=1048;Seed<1052;++Seed)
    {
        Valley::FCanvasMesh Floor,Trees;
        Path::ApplyTerrain(Floor,Trees,Seed);
        const int32 RoadEnd=Floor.Swatches.Num();
        Flora::town(Floor,Seed);
        int32 RoadTriangles=0, TownTriangles=0;
        int32 StaticCorners=0, FlexibleCorners=0;
        bool bBound=true, bClear=true, bPlants=true;
        bool Bands[8]{};
        for (int32 I=0;I<Floor.Swatches.Num();++I)
        {
            if (!(Floor.Swatches[I]&Flora::Rooted)) continue;
            if (I<RoadEnd) ++RoadTriangles;
            else ++TownTriangles;
            for (int32 K=I*3;K<I*3+3;++K)
            {
                const FVector Point=Floor.Positions[K]*.01;
                const auto& Color=Floor.Colors[K];
                const double Lean=Floor.UV[K].Y;
                bPlants &= !Point.ContainsNaN() && FMath::IsFinite(Color.R+Color.G+Color.B)
                        && Color.A==1 && Floor.Normals[K].IsNormalized();
                bBound &= FMath::IsFinite(Lean) && Lean>=0 && Lean<=.431;
                if (Lean==0) ++StaticCorners;
                if (Lean>.08) ++FlexibleCorners;
                const float X=float(Point.X);
                if (I<RoadEnd)
                {
                    const float Y=float(Point.Y)-Path::center(X);
                    bClear &= FMath::Abs(Y)>1.32f;
                    if (FMath::Abs(X-Path::SatchelX)<.9f)
                        bClear &= Y<.8f || Y>1.93f;
                    Bands[FMath::Clamp(int32((X-53)/11),0,7)]=true;
                }
                else
                {
                    const double Y=FMath::Abs(Point.Y);
                    bClear &= Y>2.06 && FMath::Abs(Y-6.)>1.96 && Point.Z<.48;
                }
            }
        }
        int32 Covered=0;
        for (bool Found : Bands) if (Found) ++Covered;
        const FString Label=FString::Printf(TEXT("Region %u "),Seed);
        TestTrue(Label+TEXT("rooted patches have finite geometry and stable wind weights"),
            bPlants && bBound && StaticCorners>400 && FlexibleCorners>400);
        TestTrue(Label+TEXT("plantings leave the guidepost, open road and village lanes clear"),bClear);
        TestTrue(Label+TEXT("vegetation reaches both ends without exhausting the mesh budget"),
            Covered>=7 && RoadTriangles>1200 && RoadTriangles<47000 && TownTriangles>3300 && TownTriangles<19000);
        AddInfo(FString::Printf(TEXT("Region %u, %d bank and %d clustered village triangles"),
            Seed,RoadTriangles,TownTriangles));
    }
    return true;
}
#endif
