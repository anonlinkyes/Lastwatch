#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../Canopy.h"
#include "../../Forest.h"
#include "../../VergeFlora.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLeafAtlasTest,"Lastwatch.Gameplay.Road.LeafAtlas",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchLeafAtlasTest::RunTest(const FString&)
{
    namespace Leaf=Valley::Leaves;
    namespace Grove=Valley::Trees;
    static_assert(Leaf::Bramble==15 && Valley::Canopy==6 && Valley::CartTrack==7 && Valley::LayerCount==8);
    bool Complete=true,Finite=true,Anchored=true;
    auto Sample=[&](const Valley::FCanvasMesh& Mesh)
    {
        uint32 Seen=0;
        for(int32 I=0;I<Mesh.Swatches.Num();++I)
        {
            if(!(Mesh.Swatches[I]&Leaf::Mask)) continue;
            int32 Tile=-1;
            for(int32 J=0;J<3;++J)
            {
                const int32 K=I*3+J;
                const FVector2D& UV=Mesh.UV[K];
                const int32 Column=FMath::FloorToInt(4.*UV.X),Row=FMath::FloorToInt(4.*UV.Y);
                const int32 Current=Row*4+Column;
                if(J==0) Tile=Current;
                const double U=4.*UV.X-Column,V=4.*UV.Y-Row;
                Complete &= Current==Tile && Current>=0 && Current<16 &&
                    U>.0049 && U<.9951 && V>.0069 && V<.9931;
                if(Current>=0 && Current<16) Seen |= 1u<<Current;
                const double Weight=Leaf::bendWeight(UV);
                if(V>.99) Anchored &= Weight==0.;
                if(V<.01) Anchored &= Weight>.30 && Weight<.32;
                const auto& C=Mesh.Colors[K];
                Finite &= !Mesh.Positions[K].ContainsNaN() && Mesh.Normals[K].IsNormalized() &&
                    Mesh.Indices[K]==K && C.A==1.f && FMath::IsFinite(C.R+C.G+C.B);
            }
            const FVector A=Mesh.Positions[I*3],B=Mesh.Positions[I*3+1],D=Mesh.Positions[I*3+2];
            Finite &= FVector::CrossProduct(D-A,B-A).SizeSquared()>1.e-15;
        }
        return Seen;
    };

    Valley::FCanvasMesh Study;
    for(int32 Tile=0;Tile<16;++Tile)
    {
        for(bool Mirror:{false,true})
            Leaf::frond(Study,Tile,FVector(0,0,0),FVector(.17,.21,1),FVector(0,.38,0),
                FVector(.25,0,0),FVector::ForwardVector,.098,0x526035,0x92a63a,1.11f,4,.42,Mirror);
    }
    TestEqual(TEXT("The full set of mirrored and upright atlas studies decodes"),Sample(Study),0xffffu);

    Valley::FCanvasMesh Pines,Maple,Flowers;
    Grove::Spruce(Pines,0,0,10.f,1,1.f);
    Grove::Hardwood(Maple,-9.8f,.25f,8.1f,Grove::Maple,false,true);
    const uint32 Conifers=Sample(Pines);
    const uint32 Autumn=Sample(Maple);
    TestTrue(TEXT("Fir combs, maple crowns and loose edge sprays all reach the mesh"),
        (Conifers&7u)==7u && (Autumn&(1u<<Leaf::Maple)) && (Autumn&(1u<<Leaf::Spray)));
    for(unsigned Seed=1048;Seed<1052;++Seed) Valley::VergeFlora::town(Flowers,Seed);
    const uint32 Field=Sample(Flowers);
    TestTrue(TEXT("The regional verges include fern, sage, grasses, seed heads and bramble"),
        (Field&(1u<<Leaf::Fern)) && (Field&(1u<<Leaf::Sage)) &&
        (Field&(1u<<Leaf::Grass)) && (Field&(1u<<Leaf::SeedHeads)) && (Field&(1u<<Leaf::Bramble)));
    TestTrue(TEXT("Every triangle stays in one padded tile with finite surface data"),Complete && Finite);
    TestTrue(TEXT("Wind leaves the bottom of a spray planted while its tip moves"),Anchored);
    return true;
}
#endif
