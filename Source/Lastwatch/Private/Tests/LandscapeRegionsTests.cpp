#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../LandscapeRegions.h"
#include "../../LandscapeMesh.h"
#include "../../RoadArt.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRegionSeedTest, "Lastwatch.Gameplay.Regions.Seeds",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRegionSeedTest::RunTest(const FString&)
{
    namespace Map = Watch::Regions;
    static_assert(Map::biome(0) == Map::Autumn);
    for (unsigned Initial : {0u,1u,2u,3u,1048u,66517u,3000000000u,0xffffffffu})
    {
        for (int32 I = 0; I < Map::BiomeCount; ++I)
        {
            const auto Type = Map::Biome(I);
            const unsigned Seed = Map::select(Initial,Type);
            TestTrue(TEXT("A selected region survives serialization as a nonzero seed"),
                Seed != 0 && Map::biome(Seed) == Type && Map::select(Seed,Type) == Seed &&
                Map::name(Type)[0] && (Initial < 4 || Seed/4 == Initial/4));
        }
    }
    return true;
}

namespace WatchRegionChecks
{
    using Mesh = Valley::FCanvasMesh;

    bool Valid(const Mesh& Section)
    {
        const int32 Count = Section.Positions.Num();
        if (Count < 3000 || Count%3 != 0 || Count != Section.Indices.Num() ||
            Count != Section.UV.Num() || Count != Section.Colors.Num() ||
            Count != Section.Normals.Num()) return false;
        for (int32 I = 0; I < Count; ++I)
        {
            const FLinearColor& C = Section.Colors[I];
            if (Section.Indices[I] != I || Section.Positions[I].ContainsNaN() ||
                Section.Normals[I].ContainsNaN() || Section.UV[I].ContainsNaN() ||
                !FMath::IsFinite(C.R+C.G+C.B) || C.A != 1.f) return false;
        }
        return true;
    }

    bool Roadbed(const Mesh& Floor, int32 Split)
    {
        // Verify both terrain sections meet on the same ring,
        // including the outlying banks. Include every half-metre along
        // the centre of the walk from the toll road to the blast site.
        TArray<FVector> Border, Shared;
        bool Covered[229]{};
        for (int32 I = 0; I < Floor.Positions.Num(); ++I)
        {
            const FVector& P = Floor.Positions[I];
            const float X = float(P.X*.01);
            if (FMath::Abs(X-53.f) < .00001f)
            {
                if (I < Split) Border.AddUnique(P);
                else if (Border.Contains(P)) Shared.AddUnique(P);
            }
            const int32 Row = FMath::RoundToInt((X-31.f)*2);
            if (Row >= 0 && Row < 229 && FMath::Abs(31.f+.5f*Row-X) < .0001f &&
                FMath::Abs(P.Y-Watch::Road::center(X)*100.) < .001 && FMath::Abs(P.Z) < 4.)
                Covered[Row] = true;
        }
        for (bool bSolid : Covered) if (!bSolid) return false;
        // Fifteen bands on either side plus the centre. The island's
        // breaking foam is separate decoration on top of the coast.
        return Shared.Num() >= 31;
    }

    bool Clear(const Mesh& Trees)
    {
        for (const FVector& P : Trees.Positions)
        {
            if (P.Z > 184. || P.Z < 0.) continue;
            if (P.X > -600 && P.X < 4100 && FMath::Abs(P.Y) < 1100.) return false;
            const float X = float(P.X*.01);
            if (X >= 41.f && X <= 145.f && FMath::Abs(P.Y-Watch::Road::center(X)*100.) < 73.)
                return false;
        }
        return true;
    }

    struct FSignature
    {
        FVector Points[18];
        explicit FSignature(unsigned Seed)
        {
            Mesh Floor, Trees, Ridges;
            Watch::Regions::ApplyLandscape(Floor,Trees,Ridges,Seed,false);
            int32 I = 0;
            for (const Mesh* Section : {&Floor,&Trees,&Ridges})
            {
                for (int32 J = 1; J <= 6; ++J)
                {
                    const int32 Index = J*Section->Positions.Num()/7;
                    Points[I++] = Section->Positions.IsValidIndex(Index) ?
                        Section->Positions[Index] : FVector::ZeroVector;
                }
            }
        }
        bool operator==(const FSignature& Other) const
        {
            for (int32 I = 0; I < 18; ++I) if (Points[I] != Other.Points[I]) return false;
            return true;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRegionGeometryTest, "Lastwatch.Gameplay.Regions.Geometry",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRegionGeometryTest::RunTest(const FString&)
{
    namespace Map = Watch::Regions;
    namespace Probe = WatchRegionChecks;
    for (const auto Type : {Map::Boreal,Map::Desert,Map::Island})
    {
        const unsigned Seed = Map::select(1048,Type);
        Valley::FCanvasMesh Floor, Trees, Ridges;
        Map::ApplyLandscape(Floor,Trees,Ridges,Seed,true);
        const int32 Split = Floor.Positions.Num();
        Watch::Road::ApplyTerrain(Floor,Trees,Seed);
        TestTrue(TEXT("Finite surface, botany and backdrop data"),Probe::Valid(Floor) &&
            Probe::Valid(Trees) && Probe::Valid(Ridges));
        TestTrue(TEXT("Both banks meet the level village road exactly"),Probe::Roadbed(Floor,Split));
        TestTrue(TEXT("The settlement and centre of the road stay clear of branches"),Probe::Clear(Trees));
        TestTrue(TEXT("Bounded regional scene complexity"),
            Floor.Indices.Num()+Trees.Indices.Num()+Ridges.Indices.Num() < 1150000);
        Watch::Brush Art[Watch::Road::Count];
        Watch::Road::Build(Art,Seed);
        TestTrue(TEXT("The sign, travel bag and spark survive all dressings"),
            Art[Watch::Road::Trail].pieces.size() > 400 &&
            !Art[Watch::Road::Satchel].pieces.empty() && !Art[Watch::Road::Spark].pieces.empty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRegionRevisitTest, "Lastwatch.Gameplay.Regions.Revisit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRegionRevisitTest::RunTest(const FString&)
{
    using WatchRegionChecks::FSignature;
    const FSignature First(1051u), Nearby(1055u), Again(1051u);
    TestTrue(TEXT("Returning to the seed restores a coast after another quick start"),
        First == Again && !(First == Nearby));
    return true;
}
#endif
