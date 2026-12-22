#include "WatchScene.h"
#include "MarketStreet.h"
#include "MarketArt.h"
#include "ArsenalArt.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void AWatchScene::BuildLettering()
{
    namespace Street=Watch::Market;
    namespace Art=Watch::MarketArt;
    using Watch::Brush;
    // One section, one material, one upload for the whole market. Give
    // each shop a small bleed margin so lower mips cannot sample a neighbour.
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    TArray<FProcMeshTangent> Tangents;
    for(int32 I=0;I<Street::Places;++I)
    {
        const auto& Lot=Street::place(I);
        const auto& Site=Street::frame(I);
        const int32 Tile=int32(Lot.Sign);
        const bool Stall=I>=Street::Count;
        const double Width=Art::SignWidth,Height=Art::SignHeight;
        const float X=Stall ? Art::StallX:Art::ShopX,Y=Stall ? 0.f:Street::DoorY;
        const float H=Stall ? Art::StallZ:Art::ShopZ;
        const int32 Start=Points.Num();
        for(int32 K=0;K<4;++K)
        {
            const bool Right=K==1 || K==2, Bottom=K>1;
            const auto At=Site.world(X+.065f,Y+float(Width*(Right?-.5:.5)));
            Points.Emplace(100.*At.x,100.*At.y,100.*Site.scale*(H+Height*(Bottom?-.5:.5)));
            Normals.Emplace(Site.c,Site.s,0);
            Tangents.Emplace(FVector(Site.s,-Site.c,0),false);
            UV.Emplace(((Tile%4)*1024+(Right?1014.:10.))/4096.,
                       ((Tile/4)*512+(Bottom?502.:10.))/4096.);
        }
        for(int32 Corner:{0,2,1,0,3,2})Faces.Add(Start+Corner);
    }
    auto* Shopfronts=NewObject<UProceduralMeshComponent>(this);
    Shopfronts->SetupAttachment(RegionRoot);
    Shopfronts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shopfronts->SetGenerateOverlapEvents(false);
    Shopfronts->SetCanEverAffectNavigation(false);
    Shopfronts->SetCastShadow(false);
    Shopfronts->SetMaterial(0,SignPaint);
    Shopfronts->CreateMeshSection_LinearColor(0,Points,Faces,Normals,UV,TArray<FLinearColor>(),Tangents,false);
    Shopfronts->RegisterComponent();

    // Display actual equipment, unloaded. Centre the bores between the
    // pegs by removing the common first-person offset of (0,16,-14) cm.
    const auto& Lot=Street::Lots[Street::Gunsmith];
    const FTransform Frame(FRotator(0,Lot.Yaw,0),FVector(Lot.X*100.,Lot.Y*100.,0),FVector(Lot.Scale));
    for(int32 I=0;I<2;++I)
    {
        Brush Rack;
        if(I)
        {
            Watch::SalvageRifle::barrel(Rack,1);
            Watch::SalvageRifle::optic(Rack,1,1);
        }
        else
        {
            namespace Kit=Watch::ArsenalArt;
            Brush Parts[Kit::Count];
            Kit::make(Parts,8,0,0,0,nullptr,false);
            for(int32 Group:{int32(Kit::Fixed),int32(Kit::Bolt),int32(Kit::Loop)})
                Rack.pieces.insert(Rack.pieces.end(),Parts[Group].pieces.begin(),Parts[Group].pieces.end());
        }
        auto* Display=Build(RegionRoot,Rack);
        const auto Aim=FRotator(0,90,0);
        const auto At=FVector(-171,I?-52.:-45.,169.7+41.9*I)-Aim.RotateVector(FVector(0,16,-14));
        Display->SetRelativeTransform(FTransform(Aim,At)*Frame);
        if(I)
            for(UStaticMesh* Part:FoundryRifle)
                Mount(Display,Part,FVector::ZeroVector);
    }
}
