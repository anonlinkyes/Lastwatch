#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Forest.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCanopyTest,"Lastwatch.Gameplay.Road.Canopy",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCanopyTest::RunTest(const FString&)
{
    namespace Botany=Valley::Trees;
    auto Valid=[](const Valley::FCanvasMesh& Mesh)
    {
        const int32 N=Mesh.Positions.Num();
        if (N!=3*Mesh.Swatches.Num() || N!=Mesh.Normals.Num() || N!=Mesh.Colors.Num() ||
            N!=Mesh.UV.Num() || N!=Mesh.Indices.Num()) return false;
        for (int32 I=0;I<N;++I)
        {
            const auto& C=Mesh.Colors[I];
            if (Mesh.Positions[I].ContainsNaN() || !Mesh.Normals[I].IsNormalized() ||
                !FMath::IsFinite(Mesh.UV[I].X+Mesh.UV[I].Y) ||
                !FMath::IsFinite(C.R+C.G+C.B) || C.A!=1.f || Mesh.Indices[I]!=I) return false;
        }
        return true;
    };

    // Measure the actual tree framed between the cottages in the title.
    Valley::FCanvasMesh Maple;
    Botany::Hardwood(Maple,-9.8f,.25f,8.1f,Botany::Maple,false,true);
    if (!TestTrue(TEXT("The tree by the beacon has finite normals and valid pigments"),Valid(Maple)))
        return false;
    int32 Soft=0, Lit=0, Stems=0;
    double Apex=0., Foot=0., Breadth=0.;
    for (int32 I=0;I<Maple.Positions.Num();I+=3)
    {
        if (!Maple.Normals[I].Equals(Maple.Normals[I+1],.001)) ++Soft;
        if (!Maple.Colors[I].Equals(Maple.Colors[I+2],.02f)) ++Lit;
        if (Maple.Swatches[I/3]==0x67412d) ++Stems;
        const auto& P=Maple.Positions[I];
        Apex=FMath::Max(Apex,P.Z);
        Foot=FMath::Min(Foot,P.Z);
        Breadth=FMath::Max(Breadth,FMath::Abs(P.Y-25.));
    }
    TestTrue(TEXT("The maple has a buried root, spreading forks and a layered high crown"),
        Stems>480 && Apex>714. && Foot<0. && Breadth>210.);
    TestTrue(TEXT("Leaf clumps retain rounded lighting, gradient colour and a bounded budget"),
        Soft>2100 && Lit>1700 && Maple.Swatches.Num()<11000);

    int32 Previous=0;
    for (int32 Detail=0;Detail<3;++Detail)
    {
        Valley::FCanvasMesh Spruce;
        Botany::Spruce(Spruce,0,0,11,Detail);
        const FString Label=FString::Printf(TEXT("Spruce detail %d "),Detail);
        if (!TestTrue(Label+TEXT("has valid surface data"),Valid(Spruce))) return false;
        bool Filled[20]{};
        int32 Leader=0;
        for (int32 I=0;I<Spruce.Positions.Num();++I)
        {
            const uint32 Swatch=Spruce.Swatches[I/3];
            if (Swatch==0x51312a || Swatch==0x67402f) continue;
            const double H=Spruce.Positions[I].Z/1100.;
            Filled[FMath::Clamp(int32(H*20),0,19)]=true;
            if (H>.91) ++Leader;
        }
        int32 Occupied=0;
        for (int32 K=5;K<20;++K) if (Filled[K]) ++Occupied;
        TestTrue(Label+TEXT("carries a continuous spiral of boughs to the leader"),
            Occupied>=14 && Filled[19] && Leader>20);
        constexpr int32 Limits[]={500,1360,3100};
        TestTrue(Label+TEXT("increases detail progressively within the distance budget"),
            Spruce.Swatches.Num()>Previous && Spruce.Swatches.Num()<=Limits[Detail]);
        Previous=Spruce.Swatches.Num();
    }

    Valley::FCanvasMesh NearRoad,MidDistance;
    Botany::Spruce(NearRoad,0,0,9.5f,1,1.f);
    Botany::Spruce(MidDistance,0,0,9.5f,1);
    const int32 Accent=NearRoad.Swatches.Num()-MidDistance.Swatches.Num();
    int32 Curved=0;
    for (int32 K=0;K<NearRoad.Positions.Num();K+=3)
        if (!NearRoad.Normals[K].Equals(NearRoad.Normals[K+1],.01) &&
            !NearRoad.Colors[K].Equals(NearRoad.Colors[K+1],.002f)) ++Curved;
    TestTrue(TEXT("Only the low roadside boughs need extra needles and folded edges"),
        Valid(NearRoad) && Accent>130 && Accent<820 && Curved>610);
    TestTrue(TEXT("Extra foliage leaves the following tree and rock locations unchanged"),
        NearRoad.Random.GetCurrentSeed()==MidDistance.Random.GetCurrentSeed());
    AddInfo(FString::Printf(TEXT("Road fir %d triangles including %d edge faces, %d shaded folds"),
        NearRoad.Swatches.Num(),Accent,Curved));

    Valley::FCanvasMesh Grove;
    Valley::Forest(Grove);
    bool Clear=true;
    for (const auto& P : Grove.Positions)
        Clear &= P.Z<0. || P.Z>184. || P.X< -600. || P.X>3100. || FMath::Abs(P.Y)>825.;
    TestTrue(TEXT("The full autumn grove leaves all three village lanes unobstructed"),Clear);
    TestTrue(TEXT("Village trees and undergrowth share a bounded mesh"),Grove.Swatches.Num()<185000);
    AddInfo(FString::Printf(TEXT("Maple %d triangles, %d smooth and %d with colour gradients, grove %d triangles"),
        Maple.Swatches.Num(),Soft,Lit,Grove.Swatches.Num()));
    return true;
}
#endif
