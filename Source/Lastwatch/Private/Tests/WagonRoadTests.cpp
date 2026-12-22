#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownGround.h"
#include "../../WorldArt.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWagonRoad, "Lastwatch.Gameplay.Town.WagonRoad",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchWagonRoad::RunTest(const FString&)
{
    namespace Bed=Watch::WagonRoad;
    float Slope=0.f,Gap=10.f;
    bool Valid=true;
    for(const unsigned Seed : {1u,1048u,1049u,1050u,1051u,21889u,8177711u,0xffffffffu})
    {
        float Shift=0.f;
        for(int I=30;I<471;++I)
        {
            const float X=I*.1f;
            float Edge=-20.f;
            for(int Lane=-1;Lane<=1;++Lane)
            {
                const auto T=Bed::course(Seed,X,Lane),U=Bed::course(Seed,X+.1f,Lane);
                Gap=FMath::Min(Gap,T.at(-2.7f)-Edge);
                Edge=T.at(2.7f);
                Shift=FMath::Max(Shift,FMath::Abs(T.middle-6.f*Lane));
                Slope=FMath::Max(Slope,FMath::Abs(T.middle-U.middle)*10.f);
                Valid &= T.scale>.59f && T.scale<=1.f && FMath::Abs(T.middle)<7.68f;
                if(FMath::Abs(X-10.f)<.5f || FMath::Abs(X-31.84f)<.6f)
                    Valid &= T.middle==6.f*Lane && T.scale==1.f;
            }
        }
        Valid &= Shift>.77f;
    }
    TestTrue(TEXT("A wandering cart track straightens under every gate and signal"),Valid);
    TestTrue(TEXT("Even wide opposite verges remain separate"),Gap>.13f && Slope<1.2f);
    AddInfo(FString::Printf(TEXT("Smallest clear shoulder %.2f m. Maximum gradient %.3f"),Gap,Slope));
    for(const unsigned Seed : {1048u,1049u})
    {
        Valley::FCanvasMesh Mesh;
        const int32 Start=Mesh.Random.GetCurrentSeed();
        Watch::TownGround::upland(Mesh,Seed);
        bool Clean=Mesh.Positions.Num()==3*Mesh.Swatches.Num() && Mesh.Swatches.Num()==3*112*16*2;
        for(int I=0;I<Mesh.Positions.Num();++I)
            Clean &= !Mesh.Positions[I].ContainsNaN() && Mesh.Positions[I].Z<4.5 &&
                Mesh.Normals[I].Z>.81 && Mesh.Colors[I].A==1 && Mesh.Indices[I]==I;
        TestTrue(TEXT("Pressed mud and snow leave the random placement stream unchanged"),
            Clean && Mesh.Random.GetCurrentSeed()==Start);
        Watch::Brush Terrain;
        Watch::Woodcut::Scatter Scatter;
        Watch::Woodcut::terrain(Terrain,Scatter,Seed);
        for (const auto& Part : Terrain.pieces)
        {
            Clean &= Part.sx<39 || Part.sx>48;
            Clean &= !(Part.kind==2 && Part.sx>.79f && Part.sz<.042f);
        }
        TestTrue(TEXT("Old straight sheets no longer overlap the town surface"),Clean);
    }
    return true;
}
#endif
