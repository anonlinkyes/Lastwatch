#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownGround.h"
#include "../../TownClimate.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTownGround,"Lastwatch.Gameplay.Town.SandyLanes",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchTownGround::RunTest(const FString&)
{
    namespace Site=Watch::TownGround;
    for (const uint32 Seed : {0u,1049u,1050u,1051u,186u,65535u})
    {
        Valley::FCanvasMesh B;
        const int32 Before=B.Random.GetCurrentSeed();
        Site::apply(B,Seed);
        TestEqual(TEXT("Surface accents do not move the road or the pickups"),
            B.Random.GetCurrentSeed(),Before);
        if (Seed==0 || Seed==1049u)
        {
            TestTrue(TEXT("The forest and winter have their own ground treatments"),B.Positions.IsEmpty());
            continue;
        }
        const FString Label=FString::Printf(TEXT("Seed %u "),Seed);
        if (!TestTrue(Label+TEXT("the sand uses a bounded, complete mesh"),
            B.Swatches.Num()>11000 && B.Swatches.Num()<34000 &&
            B.Swatches.Num()*3==B.Positions.Num() && B.Positions.Num()==B.Colors.Num() &&
            B.Positions.Num()==B.Normals.Num() && B.Positions.Num()==B.UV.Num())) return false;
        const auto Layout=Watch::Wild::layout(Seed);
        bool Valid=true,Clear=true;
        int32 Gradients=0;
        double Tallest=0.;
        for (int32 I=0;I<B.Positions.Num();++I)
        {
            const auto P=B.Positions[I]*.01;
            const auto& Color=B.Colors[I];
            Tallest=FMath::Max(Tallest,P.Z);
            Valid &= !P.ContainsNaN() && B.Normals[I].IsNormalized() && Color.A==1.f &&
                FMath::IsFinite(Color.R+Color.G+Color.B) && B.Indices[I]==I;
            if (I%3==0 && !Color.Equals(B.Colors[I+2],.01f)) ++Gradients;
            // All three approaches must still read as open ground. Keep
            // clumps off the foundations and away from the working sites.
            const double Y=FMath::Abs(P.Y);
            if (Y<1.6 || FMath::Abs(Y-6.)<1.6) Clear &= P.Z<.18;
            if (FMath::Abs(P.X-10.)<.49 && Y<8.3) Clear &= P.Z<.083;
            if (P.Z>.094)
                Watch::Wild::Detail::obstacles(Layout,[&](Watch::Wild::Point At,float Radius)
                {
                    Clear &= FMath::Square(P.X-At.x)+FMath::Square(P.Y-At.y)>Radius*Radius;
                });
        }
        TestTrue(Label+TEXT("shallow wheel tracks and wind spills blend into the sand"),
            Valid && Gradients>5500);
        TestTrue(Label+TEXT("ground detail clears the lanes, sites and gate bases"),
            Clear && Tallest<.31);
        AddInfo(FString::Printf(TEXT("%s%d triangles, %d gradients, max %.1f cm"),
            *Label,B.Swatches.Num(),Gradients,100.*Tallest));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTownYards,"Lastwatch.Gameplay.Town.YardClearance",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchTownYards::RunTest(const FString&)
{
    for (bool Coast : {false,true})
    {
        Watch::Brush Assembly;
        if (Coast) Watch::TownClimate::Yard::skiff(Assembly);
        else Watch::TownClimate::Yard::waterStore(Assembly);
        double Height=0.;
        bool Clear=true,Valid=true;
        TSet<unsigned> Colors;
        for (const auto& Part : Assembly.pieces)
        {
            Valid &= Part.sx>0.f && Part.sy>0.f && Part.sz>0.f && !Part.glow;
            Colors.Add(Part.rgb);
            const FRotator Tilt(Part.pitch,Part.yaw,Part.roll);
            for (int32 K=0;K<8;++K)
            {
                const FVector P=FVector(Part.x,Part.y,Part.z)+Tilt.RotateVector(
                    FVector(Part.sx*(K&1 ?.5:-.5),Part.sy*(K&2 ?.5:-.5),Part.sz*(K&4 ?.5:-.5)));
                Height=FMath::Max(Height,P.Z);
                Clear &= !P.ContainsNaN() && (P.X< -6.13 || FMath::Abs(P.Y)>11.11);
            }
        }
        TestTrue(TEXT("The assembled silhouette stays behind the fence"),
            Clear && Height>2.9 && Height<4.3);
        TestTrue(TEXT("The repair yard reuses an economical palette of opaque parts"),
            Valid && Colors.Num()<=20 && Assembly.pieces.size()>100 && Assembly.pieces.size()<230);
        AddInfo(FString::Printf(TEXT("%s %d pieces with %d colours, %.2f m high"),
            Coast ? TEXT("Skiff") : TEXT("Cistern shade"),int32(Assembly.pieces.size()),Colors.Num(),Height));
    }
    return true;
}
#endif
