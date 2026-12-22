#include "WatchScene.h"
#include "WatchCast.h"
#include "TownMotion.h"
#include "SixTicket.h"
#include "BoreSmoke.h"
#include "FoeContact.h"
#include "RifleMotion.h"
#include "ArsenalArt.h"
#include "Animation/AnimSequence.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

#include "WatchGame.h"
#include "WatchFoesArt.h"
#include "SculptProfiles.h"
#include "WatchMagicArt.h"
#include "CreelArt.h"
#include "YardArt.h"
#include "KitchenGardenArt.h"
#include "TownGuard.h"
#include "AnswerArt.h"
#include "RuthsAnswer.h"
#include "SurfaceSpray.h"
#include "WatchTeamKit.h"
#include "TownLife.h"
#include "Components/StaticMeshComponent.h"
#include "Fox.h"
#include "WorldArt.h"
#include "Portal.h"
#include "LandscapeMesh.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr uint32 BrightBit = 1u << 26;

    uint32 BatchKey(int32 Shape, uint32 Rgb, bool bBright)
    {
        return (uint32(Shape) << 24) | Rgb | (bBright ? BrightBit : 0u);
    }

    // The low bits carry paint and the basic shape. Four high bits choose
    // a workshop profile. Ground plates and lights keep sharp seams.
    uint32 ArtKey(const Watch::Piece& Part,bool bDetail)
    {
        if(Part.kind>=Watch::Sculpt::Skull && Part.kind<Watch::Sculpt::LibraryEnd)
            return Watch::Sculpt::shapeCode(Part.kind)|BatchKey(0,Part.rgb,Part.glow);
        const uint32 Base=BatchKey(Part.kind,Part.rgb,Part.glow);
        if(Part.glow || (Part.kind!=0 && Part.kind!=3)) return Base;
        const float Sizes[]={Part.sx,Part.sy,Part.sz};
        const int32 Longest=Sizes[0]>Sizes[1] ? (Sizes[0]>Sizes[2]?0:2) : (Sizes[1]>Sizes[2]?1:2);
        const int32 Shortest=Sizes[0]<Sizes[1] ? (Sizes[0]<Sizes[2]?0:2) : (Sizes[1]<Sizes[2]?1:2);
        const float Max=Sizes[Longest], Min=Sizes[Shortest];
        if(Max<.0025f || Min<.00065f || Max>5.4f) return Base;
        if(Part.kind==3) return Base | (10u<<28);
        if(Max>2.4f && Min<.032f) return Base;
        const float Middle=Sizes[0]+Sizes[1]+Sizes[2]-Max-Min;
        // Bevels have constant width in the short dimensions, even on
        // thin roof sheets, trigger guard straps and very long sight rails.
        const uint32 Profile=Max>3.7f*Middle ? 4+Longest :
            Middle>3.5f*Min ? 7+Shortest :
            bDetail && Max<.124f && Max<2.6f*Min ? 3 :
            bDetail || Max<.42f ? 2 : 1;
        return Base | (Profile<<28);
    }

    FLinearColor ArtColor(uint32 Rgb)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Rgb >> 16), uint8(Rgb >> 8), uint8(Rgb)));
    }
}

AWatchScene::AWatchScene()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Village")));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(
        TEXT("/Game/Art/Morning/M_FrontierMorning.M_FrontierMorning"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> HorizonPaint(
        TEXT("/Game/Art/Morning/M_MercySkyOvercast.M_MercySkyOvercast"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Atlas(
        TEXT("/Game/Art/Morning/T_Conjunction.T_Conjunction"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BurningQuay(
        TEXT("/Game/Art/Morning/M_FerryFires.M_FerryFires"));
    FirePaint=BurningQuay.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Jet(
        TEXT("/Game/Art/Morning/M_MercyBlast.M_MercyBlast"));
    PowderPaint=Jet.Object;
    SkyFields=Atlas.Object;
    PrepareSurfaces();
    LoadFoundry();
#if WITH_EDITOR
    if(!FParse::Param(FCommandLine::Get(),TEXT("WatchBakeBlender")))
#endif
    {
        static ConstructorHelpers::FObjectFinder<UStaticMesh> Bell(TEXT("/Game/Art/Morning/SM_WestBell.SM_WestBell"));
        static ConstructorHelpers::FObjectFinder<UStaticMesh> Guard(TEXT("/Game/Art/Morning/SM_MercyGuard.SM_MercyGuard"));
        WestBell=Bell.Object;
        MercyGuard=Guard.Object;
    }
    Shapes.Add(Cube.Object);
    Shapes.Add(Cone.Object);
    Shapes.Add(Sphere.Object);
    Shapes.Add(Cylinder.Object);
    for(int32 Shape=Watch::Sculpt::Skull;Shape<Watch::Sculpt::LibraryEnd;++Shape)
    {
#if WITH_EDITOR
        // The workshop creates the meshes inside this editor process.
        // Game loads, cooks and tests always take hard references below.
        if(FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WatchBakeShapes")))
        {
            Shapes.Add(nullptr);
            continue;
        }
#endif
        const FString Name=Watch::Sculpt::Path(Shape);
        const FString Asset=FString::Printf(TEXT("/Game/Art/Morning/%s.%s"),*Name,*Name);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Detail(*Asset);
        Shapes.Add(Detail.Object);
    }
    Paint = Surface.Object;
    static const TCHAR* Stock[]={TEXT("Planed"),TEXT("Forged"),TEXT("Sewn"),TEXT("StaveX"),TEXT("StaveY"),
        TEXT("StaveZ"),TEXT("SheetX"),TEXT("SheetY"),TEXT("SheetZ"),TEXT("Turned")};
    for(const TCHAR* Item:Stock)
    {
        const auto Path=FString::Printf(TEXT("/Game/Art/Morning/SM_%s.SM_%s"),Item,Item);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Lookup(*Path);
        Profiles.Add(Lookup.Object);
    }

    // The game simulates the yard in metres on a flat plane. Decorative mesh bounds
    // must never block players, interactions or hitscan traces.
    UBoxComponent* Ground = CreateDefaultSubobject<UBoxComponent>(TEXT("Ground"));
    Ground->SetupAttachment(GetRootComponent());
    Ground->InitBoxExtent(FVector(3200, 1300, 10));
    Ground->SetRelativeLocation(FVector(1100, 0, -10));
    Ground->SetGenerateOverlapEvents(false);
    Ground->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Ground->SetCollisionObjectType(ECC_WorldStatic);
    Ground->SetCanEverAffectNavigation(false);
    Ground->SetCollisionResponseToAllChannels(ECR_Ignore);
    Ground->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Ground->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);

    Horizon=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TwoSkies"));
    Horizon->SetupAttachment(GetRootComponent());
    Horizon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Horizon->SetCanEverAffectNavigation(false);
    Horizon->SetGenerateOverlapEvents(false);
    Horizon->SetCastShadow(false);
    Horizon->SetStaticMesh(Sphere.Object);
    Horizon->SetRelativeScale3D(FVector(4600));
    Horizon->SetMaterial(0,HorizonPaint.Object);
    Horizon->SetVisibleInRayTracing(false);

    Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
    Atmosphere->SetupAttachment(GetRootComponent());
    Atmosphere->SetMobility(EComponentMobility::Movable);

    Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetDynamicShadowDistanceMovableLight(6000.f);
    Sun->SetDynamicShadowCascades(4);
    Sun->SetLightSourceAngle(1.32f);
    Sun->SetLightSourceSoftAngle(.5f);

    Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Skylight"));
    Sky->SetupAttachment(GetRootComponent());
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);

    Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ValleyMist"));
    Fog->SetupAttachment(GetRootComponent());
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetFogHeightFalloff(.58f);
    Fog->SetStartDistance(800.f);
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogScatteringDistribution(.46f);
    Fog->SetVolumetricFogDistance(6400.f);
    Fog->SetVolumetricFogStartDistance(95.f);
    Fog->SetVolumetricFogNearFadeInDistance(560.f);
    Fog->SetVolumetricFogExtinctionScale(.57f);

    // Keep the night dark even when the camera turns away from the beacon.
    Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
    Grade->SetupAttachment(GetRootComponent());
    Grade->bUnbound = true;
    Grade->Settings.bOverride_AutoExposureMethod = true;
    Grade->Settings.AutoExposureMethod = AEM_Manual;
    Grade->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Grade->Settings.AutoExposureApplyPhysicalCameraExposure = false;
    Grade->Settings.bOverride_AutoExposureBias = true;
    Grade->Settings.AutoExposureBias = -.55f;
    Grade->Settings.bOverride_ColorGammaShadows=true;
    Grade->Settings.bOverride_ColorGainShadows=true;
    Grade->Settings.bOverride_ColorContrastMidtones=true;
    Grade->Settings.bOverride_ColorGainHighlights=true;
    Grade->Settings.bOverride_MotionBlurAmount = true;
    Grade->Settings.MotionBlurAmount = 0.f;
    Grade->Settings.bOverride_VignetteIntensity = true;
    Grade->Settings.VignetteIntensity = .26f;
    // Small-scale contact below planed edges, moss and a planted boot.
    Grade->Settings.bOverride_AmbientOcclusionIntensity = true;
    Grade->Settings.AmbientOcclusionIntensity = .87f;
    Grade->Settings.bOverride_AmbientOcclusionRadiusInWS = true;
    Grade->Settings.AmbientOcclusionRadiusInWS = true;
    Grade->Settings.bOverride_AmbientOcclusionRadius = true;
    Grade->Settings.AmbientOcclusionRadius = 83.f;
}

UStaticMesh* AWatchScene::ShapeFor(uint32 Key) const
{
    const int32 Variant=int32(Key>>28)-1;
    const int32 ModelKind=Watch::Sculpt::fromCode(Key);
    if(Shapes.IsValidIndex(ModelKind) && Shapes[ModelKind]) return Shapes[ModelKind];
    if(Profiles.IsValidIndex(Variant) && Profiles[Variant]) return Profiles[Variant];
    return Shapes[int32((Key>>24)&3u)];
}

FTransform AWatchScene::PieceTransform(const Watch::Piece& Piece,uint32 Key) const
{
    // Use the mesh's actual dimensions and pivot so a cone and a cube agree
    // about their centre, including rotated roof details and rifle sights.
    const auto Bounds = ShapeFor(Key)->GetBounds();
    const FVector Scale = FVector(Piece.sx, Piece.sy, Piece.sz) * 50.0 / FVector(Bounds.BoxExtent);
    const FQuat Rotation = FRotator(Piece.pitch, Piece.yaw, Piece.roll).Quaternion();
    const FVector Centre = FVector(Piece.x, Piece.y, Piece.z) * 100.0;
    return FTransform(Rotation, Centre - Rotation.RotateVector(FVector(Bounds.Origin) * Scale), Scale);
}

UStaticMeshComponent* AWatchScene::Mount(USceneComponent* Parent,UStaticMesh* Model,FVector Position)
{
    if(!Model) return nullptr;
    const bool bEquipment=Parent->GetOwner()!=this;
    auto* Part=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Part->SetupAttachment(Parent);
    Part->SetRelativeLocation(Position);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetStaticMesh(Model);
    if(bEquipment) Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Part->SetCastShadow(!bEquipment);
    const auto& Slots=Model->GetStaticMaterials();
    for(int32 I=0;I<Slots.Num();++I)
    {
        const uint32 RGB=FCString::Strtoui64(*Slots[I].MaterialSlotName.ToString(),nullptr,16)&0xffffff;
        auto& Dye=Palette.FindOrAdd(RGB | (bEquipment ? 1u<<28:0u));
        if(!Dye && Paint)
        {
            Dye=UMaterialInstanceDynamic::Create(Paint,this);
            SetSurface(Dye,RGB,false,bEquipment);
        }
        if(Dye) Part->SetMaterial(I,Dye);
    }
    Part->RegisterComponent();
    return Part;
}

UInstancedStaticMeshComponent* AWatchScene::MakeBatch(USceneComponent* Parent, uint32 Key, bool bShadows)
{
    const bool bBright = (Key & BrightBit) != 0;
    const bool bEffect=bBright && (Key & (1u<<27))!=0;
    // The same dye appears on the keeper's gun and on town fittings.
    // Only the view model gets the fine receiver and glove finishes.
    const bool bEquipment=Parent->GetOwner()!=this;
    const uint32 ColorKey = (Key & (0xffffffu | BrightBit | (bEffect ? 1u<<27 : 0u))) |
        (bEquipment ? 1u<<28 : 0u);
    auto& Material = Palette.FindOrAdd(ColorKey);
    if (!Material && Paint)
    {
        Material = UMaterialInstanceDynamic::Create(Paint, this);
        SetSurface(Material,ColorKey & 0xffffffu,bBright,bEquipment);
        if(bEffect) Material->SetScalarParameterValue(TEXT("Glow"),3.24f);
    }

    auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetupAttachment(Parent);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetStaticMesh(ShapeFor(Key));
    if(Parent->GetOwner()!=this)
        Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    if (Material) Mesh->SetMaterial(0, Material);
    Mesh->SetCastShadow(bShadows && !bBright);
    return Mesh;
}

USceneComponent* AWatchScene::Build(USceneComponent* Parent, const Watch::Brush& Art,
                                   const FVector& Location, float Yaw, bool bShadows)
{
    auto* Group = NewObject<USceneComponent>(Parent->GetOwner());
    Group->SetupAttachment(Parent);
    Group->SetRelativeLocationAndRotation(Location, FRotator(0, Yaw, 0));
    Group->RegisterComponent();
    TMap<uint32, TArray<FTransform>> Groups;
    for (const Watch::Piece& Piece : Art.pieces)
    {
        if (Shapes.IsValidIndex(Piece.kind) && Shapes[Piece.kind])
        {
            const uint32 Key=ArtKey(Piece,Parent->GetOwner()!=this);
            Groups.FindOrAdd(Key).Add(PieceTransform(Piece,Key));
        }
    }
    for (auto& Pair : Groups)
    {
        if(bQueueTown)
            TownAdds.Add(FTownBatch{Group,Pair.Key,bShadows,MoveTemp(Pair.Value)});
        else AttachBatch(Group,Pair.Key,bShadows,Pair.Value);
    }
    return Group;
}

void AWatchScene::AttachBatch(USceneComponent* Parent,uint32 Key,bool Shadows,const TArray<FTransform>& Instances)
{
    auto* Mesh=MakeBatch(Parent,Key,Shadows);
    // Harvest variants and relics can change before the queued mesh arrives.
    Mesh->SetVisibility(Parent->IsVisible());
    Mesh->AddInstances(Instances,false,false,false);
    Mesh->RegisterComponent();
}

UPointLightComponent* AWatchScene::MakeLight(const FVector& Location, uint32 Rgb, float Radius)
{
    auto* Light = NewObject<UPointLightComponent>(this);
    Light->SetupAttachment(GetRootComponent());
    Light->SetRelativeLocation(Location);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(0.f);
    Light->SetLightColor(ArtColor(Rgb));
    Light->SetAttenuationRadius(Radius);
    Light->SetSourceRadius(12.f);
    Light->RegisterComponent();
    return Light;
}

void AWatchScene::PaintSky(float Night,float Seconds,bool bFerry,int Bells)
{
    for(UMaterialInstanceDynamic* Layer:ValleyLayers)
    {
        if(!Layer) continue;
        Layer->SetScalarParameterValue(TEXT("Breeze"),Air.Wind);
        Layer->SetScalarParameterValue(TEXT("RiverTime"),Seconds*.82f+float(Air.WindSeconds)*.18f);
        Layer->SetScalarParameterValue(TEXT("Rain"),Air.Rain);
        Layer->SetScalarParameterValue(TEXT("Moon"),Night);
    }
    if(!SkyPaint) return;
    const float Cover=bFerry ? .56f : 1.f-Air.Clear;
    const auto AirTint=bFerry ? FLinearColor(1.f,.79f,.82f) : Air.Tint;
    SkyPaint->SetScalarParameterValue(TEXT("Night"),Night);
    SkyPaint->SetScalarParameterValue(TEXT("WindTime"),bFerry ? Seconds : float(Air.WindSeconds)+Seconds*.17f);
    SkyPaint->SetScalarParameterValue(TEXT("Cover"),Cover);
    SkyPaint->SetVectorParameterValue(TEXT("SkyTint"),AirTint);
    SkyPaint->SetScalarParameterValue(TEXT("VeilLight"),Air.Flash);
    SkyPaint->SetScalarParameterValue(TEXT("Basin"),bFerry ? 0.f : float(RegionSeed&3u));
    SkyPaint->SetScalarParameterValue(TEXT("Ferry"),bFerry?1.f:0.f);
    SkyPaint->SetScalarParameterValue(TEXT("Bells"),float(FMath::Clamp(Bells,0,3)));
}

void AWatchScene::SetNight(float Night)
{
    if (FMath::IsNearlyEqual(LastNight, Night, .001f) &&
        FMath::IsNearlyEqual(LastSun,Air.SunScale,.002f) &&
        FMath::IsNearlyEqual(LastFog,Air.FogScale,.002f)) return;
    LastSun=Air.SunScale;
    LastFog=Air.FogScale;
    LastNight = Night;
    const float Sunset = 4.f * Night * (1.f - Night);
    // Protect chalk, snow and cloud detail. Soft reflected light in the
    // blue end of the shadows keeps dark silhouettes readable in motion.
    const double Moon=Night;
    Grade->Settings.AutoExposureBias = -.55f+.16f*Night;
    Grade->Settings.ColorGammaShadows=FVector4(1.006+.022*Moon,1.021+.022*Moon,1.044+.012*Moon,1.);
    Grade->Settings.ColorGainShadows=FVector4(1.0+.056*Moon,1.014+.037*Moon,1.039+.046*Moon,1.);
    Grade->Settings.ColorContrastMidtones=FVector4(1.,1.,1.,1.043-.055*Moon);
    Grade->Settings.ColorGainHighlights=FVector4(1.,.987,.962,.944+.056*Moon);
    Atmosphere->SetSkyLuminanceFactor(FMath::Lerp(FLinearColor(1.04f, 1.78f, 2.68f),
                                                   FLinearColor::White, Night)*Air.Tint*Air.SkyScale);
    const FLinearColor Key = FMath::Lerp(ArtColor(0xffe4b9), ArtColor(0x92b7ff), Night);
    Sun->SetLightColor(FMath::Lerp(Key, ArtColor(0xffac70), Sunset * .65f)*Air.Tint);
    // Long shadow at dusk. The key swings toward the gorge at night,
    // tracing the shoulders of creatures approaching from the east.
    Sun->SetRelativeRotation(FRotator(-31.f + 8.f * Night + 15.f * Sunset, 56.f + 80.f * Night, 0));
    Sun->SetIntensity(FMath::Lerp(9.32f, 2.06f, Night)*Air.SunScale);
    Sky->SetIntensity(FMath::Lerp(1.24f, 1.41f, Night)*Air.SkyScale);
    const auto FogTint=FMath::Lerp(ArtColor(0x496284),ArtColor(0x684061),.32f+.31f*Air.Storm);
    Fog->SetFogInscatteringColor(FMath::Lerp(ArtColor(0x9dd1ff),FogTint,Night)*Air.Tint);
    Fog->SetFogDensity(FMath::Lerp(.047f, .159f, Night)*Air.FogScale);
    const bool bOpen = RegionSeed==0 && Night > .04f;
    if (Breach->IsVisible() != bOpen) Breach->SetVisibility(bOpen, true);
    if (bOpen) Breach->SetRelativeScale3D(FVector(Night));
    BreachLight->SetIntensity(bOpen ? 44.f*Night*Night : 0.f);
    for (int32 Index = 1; Index < Lanterns.Num(); ++Index)
    {
        const auto Location=Lanterns[Index]->GetRelativeLocation();
        const float Power=Location.X>3000 ? 32.f : 25.f;
        Lanterns[Index]->SetIntensity(3.1f+Power*Night);
    }
}

void AWatchScene::BeginPlay()
{
    Super::BeginPlay();
    WarmMaterials();
    auto* Root = GetRootComponent();
    SkyPaint=Horizon->CreateDynamicMaterialInstance(0);
    PaintSky(0.f,0.f);
    Watch::Brush Lamp;
    Watch::beacon(Lamp);
    Build(Root,Lamp);
    ReportMaterials();

    for (int32 Lane = 0; Lane < 3; ++Lane)
    {
        for (int32 Stage = 0; Stage < 3; ++Stage)
        {
            Watch::Brush Gate;
            Watch::TownGuard::gate(Gate,Stage,Lane);
            if(Stage>0)
            {
                // A shuttered oil lamp hung on the inside of the barricade.
                // Its low mounting leaves the center of the lane unobstructed.
                constexpr float X=-.305f,Y=2.048f;
                Gate.box(-.175f,Y,.652f,.33f,.195f,.044f,0x44352e);
                Gate.tube(X,Y,.744f,.189f,.189f,.069f,0x3d3933);
                Gate.tube(X,Y,.857f,.147f,.147f,.165f,0xffb247,0,0,0,true);
                Gate.tube(X,Y,.947f,.194f,.194f,.041f,0x544234);
                Gate.cone(X,Y,.995f,.207f,.207f,.094f,0x342e2b);
                for(float S:{-1.f,1.f}) Gate.box(X,Y+.078f*S,.856f,.024f,.022f,.202f,0x493c35);
            }
            auto* Group = Build(Root, Gate, FVector(1000, (Lane - 1) * 600, 0));
            Group->SetVisibility(Stage == 0, true);
            GateVariants.Add(Group);
        }
        GateLamps.Add(MakeLight(FVector(948, (Lane-1)*600+205,100),0xffa44f,423.f));
        Watch::Brush Lure;
        Watch::CreelArt::bait(Lure,Lane);
        auto* Bait=Build(Root,Lure,FVector(1000,(Lane-1)*600,0));
        Bait->SetVisibility(false,true);
        GateBait.Add(Bait);
    }
    for (int32 Stage = 0; Stage < 2; ++Stage)
    {
        Watch::Brush Plot;
        Watch::TownGuard::plot(Plot,Stage!=0);
        auto* Group = Build(Root, Plot, FVector(300, 400, 0));
        Group->SetVisibility(Stage == 0, true);
        PlotVariants.Add(Group);
    }
    // Raked furrows with unearthed roots and a small tin of grubs mark
    // the shared day's bait. Keep them clear of the uncut reed patch.
    Watch::Brush Bed;
    for(int32 I=0;I<3;++I)
    for(int32 J=0;J<6;++J)
    {
        const float X=(J-2.5f)*.285f,Y=(I-1)*.37f;
        Bed.ball(X,Y,.128f,.39f,.22f,.107f,(J+I)%3==0 ? 0x624230 : 0x482f25,4.f*(I-J),0,8);
        Bed.tube(X+.046f,Y-.057f,.158f,.034f,.037f,.143f,0xb78350,0,61.f-I*28);
        if((J+I)%4==0) Bed.ball(X-.097f,Y-.038f,.176f,.068f,.033f,.026f,0xe0bc9c,21.f*J);
    }
    Bed.tube(.66f,.74f,.237f,.32f,.32f,.27f,0x53636a);
    Bed.tube(.66f,.74f,.372f,.329f,.329f,.024f,0x91a3a4);
    Bed.tube(.66f,.74f,.385f,.28f,.28f,.016f,0x34211f);
    for(int I=0;I<8;++I) Bed.ball(.66f+.089f*FMath::Sin(2.4f*I),.74f+.088f*FMath::Cos(2.4f*I),
        .403f,.062f,.026f,.029f,0xdbac8a,37.f*I);
    TurnedBed=Build(Root,Bed,FVector(300,400,0));
    TurnedBed->SetVisibility(false,true);
    for (int Crop=0; Crop<=2; ++Crop)
    {
        Watch::Brush Rows;
        Watch::KitchenGarden::build(Rows,Crop);
        auto* Sprouts=Build(Root,Rows,FVector(300,400,0));
        Sprouts->SetVisibility(false,true);
        GardenBeds.Add(Sprouts);
    }
    Lanterns.Add(MakeLight(FVector(0, 0, 222), 0xffb14c, 830.f));
    PrepareBreach();
    for (int32 Side : {-1, 1})
    {
        for (int32 X : {0, 1200, 2400})
            Lanterns.Add(MakeLight(FVector(X, Side * 1160, 260), 0xffb561, 650.f));
        for (int32 Y : {300, 900})
            Lanterns.Add(MakeLight(FVector(3110, Side * Y, 325), 0xff7653, 560.f));
        Lanterns.Add(MakeLight(FVector(4380, Side * 860, 366), 0xff9559, 500.f));
    }
    SetNight(0.f);
    PrepareFoes();
    PrepareFeedback();
}

void AWatchScene::PrepareBreach()
{
    Watch::Brush Rift;
    Watch::portalVeil(Rift);
    Breach = Build(GetRootComponent(), Rift, FVector(4565, 0, 92), 0.f, false);
    BreachLight = MakeLight(FVector(4225, 0, 242), 0x74f5ff, 1060.f);
}

void AWatchScene::UpdateBreach(float Time)
{
    if (!Breach->IsVisible()) return;
    // Two reused instance batches for drifting sparks and broken stone tablets.
    for (int32 I = 0; I < 22; ++I)
    {
        const float Phase = I * 2.39996f;
        const float Drift = Time * .81f + Phase;
        const float Y = 525.f * FMath::Sin(Phase) + 21.f * FMath::Cos(Drift);
        const float Z = 95.f + (I % 5) * 87.f + 38.f * FMath::Sin(Drift);
        const FVector Position(4410.f + 48.f * FMath::Sin(Drift), LastNight * Y, 92.f + LastNight * Z);
        const float Size = LastNight * (I % 4 == 0 ? .19f : .085f);
        Poses[MoteSlot].Add(FTransform(FRotator(0, Time * 17.f + I * 31.f, 45.f + 12.f * FMath::Sin(Drift)),
            Position, FVector(Size, Size, Size * 1.55f)));
    }
    for (int32 I = 0; I < 6; ++I)
    {
        const float Drift = .55f * Time + I * 2.37f;
        const float Side = I % 2 == 0 ? -1.f : 1.f;
        const float Y = Side * (439.f - (I / 2) * 67.f + 37.f * FMath::Cos(Drift));
        const float Z = 110.f + (I / 2) * 155.f + 32.f * FMath::Sin(Drift);
        const float W = LastNight * (.365f + .079f * (I % 3));
        const FRotator Tilt(14.f * FMath::Cos(Drift), 18.f * FMath::Sin(Drift), 43.f + 15.f * Side);
        const FVector Centre(4310.f + 39.f * FMath::Sin(Drift), LastNight * Y, 92.f + LastNight * Z);
        Poses[ShardSlot].Add(FTransform(Tilt, Centre, FVector(W * .72f, W, W * 1.56f)));
        const FVector Rune = Centre + Tilt.RotateVector(FVector(-39.f * W, 0, 0));
        Poses[MoteSlot].Add(FTransform(Tilt, Rune, FVector(W * .14f, W * .42f, W * .42f)));
    }
}

bool AWatchScene::FWeaponView::Matches(USceneComponent* Parent,int32 Model,int32 Code) const
{
    return Id==Model && Parts==Code && Root.IsValid() && Root->GetAttachParent()==Parent &&
        Palm.IsValid() && Digits.IsValid() && Knuckles.IsValid() && Thumb.IsValid() && Trigger.IsValid() &&
        Sleeve.IsValid() && Magazine.IsValid() && Bolt.IsValid() && Lever.IsValid();
}

void AWatchScene::LoadFoundry()
{
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("WatchFoundry"))) return;
#endif
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Skin(TEXT("/Game/Art/Foundry/SK_Mercy.SK_Mercy"));
    FoundryArms=Skin.Object;
    LoadCast();
    for(const TCHAR* Key:{TEXT("Body"),TEXT("Pack"),TEXT("Bolt"),TEXT("Loop"),TEXT("Trigger")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Art/Foundry/SM_Mercy%s.SM_Mercy%s"),Key,Key);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Model(*Path);
        if(Model.Object) FoundryRifle.Add(Model.Object);
    }
    for(const TCHAR* Key:{TEXT("Rest"),TEXT("Reload"),TEXT("Fire"),TEXT("Sprint"),
        TEXT("Aim"),TEXT("Inspect"),TEXT("Cast"),TEXT("Draw")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Art/Foundry/A_Mercy%s.A_Mercy%s"),Key,Key);
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*Path);
        if(Clip.Object) FoundryActions.Add(Clip.Object);
    }
}

void AWatchScene::AnimateArms(UPoseableMeshComponent& Arms,const FRifleMotion& Motion,int32 Weapon)
{
    // The simulation owns action time. Sample the authored fingers on the same
    // normalized clock that moves the cassette, including when interrupted.
    const auto& Bind=FoundryArms->GetRefSkeleton().GetRefBonePose();
    auto& Bones=Arms.BoneSpaceTransforms;
    if(Bones.Num()!=Bind.Num())return;
    auto Sample=[&](int32 Index,float Phase,float Weight=1.f)
    {
        if(Weight<=.0001f)return;
        const auto* Clip=Weapon ? WeaponActions[Watch::Cast::HandCount*Weapon+Index].Get():FoundryActions[Index].Get();
        const FAnimExtractContext Context(double(FMath::Clamp(Phase,0.f,1.f))*Clip->GetPlayLength());
        for(int32 I=0;I<Bones.Num();++I)
        {
            // During an aimed shot the stock stays under the cheek, but the
            // trigger finger must still pull and recover with the mechanism.
            if(Index==4 && Motion.ShotAge<.15f && I>0)
            {
                const FName Joint=FoundryArms->GetRefSkeleton().GetBoneName(I);
                if(Joint==TEXT("index_01_r") || Joint==TEXT("index_02_r") || Joint==TEXT("index_03_r"))continue;
            }
            FTransform Local=Bind[I];
            Clip->GetBoneTransform(Local,FSkeletonPoseBoneIndex(I),Context,false);
            if(Weight>=.9999f)Bones[I]=Local;
            else Bones[I].BlendWith(Local,Weight);
        }
    };
    if(Motion.Reload>0 && !Watch::Arsenal::melee(Weapon)) Sample(1,Motion.Reload);
    else if(Motion.DrawPhase<1) Sample(7,Motion.DrawPhase);
    else if(Motion.InspectPhase>0) Sample(5,Motion.InspectPhase);
    else if(Motion.CastPhase>0) Sample(6,Motion.CastPhase);
    else
    {
        const float Duration=Weapon==1 ? .45f:.25f;
        const bool Tool=Watch::Arsenal::melee(Weapon);
        const bool Active=Tool ? Motion.Swing>0.f && Motion.Swing<1.f : Motion.ShotAge<Duration;
        if(Active)Sample(2,Tool?Motion.Swing:Motion.ShotAge/Duration);
        else Sample(0,0);
        Sample(4,Motion.Aim,Active?Motion.Aim:float(Motion.Aim>.0001f));
        Sample(3,Motion.Step/UE_TWO_PI,Motion.Run*(1.f-Motion.Aim)*(Active?0.f:1.f));
    }
    Arms.MarkRefreshTransformDirty();
    Arms.RefreshBoneTransforms();
}

void AWatchScene::Assemble(FWeaponView& Rig,USceneComponent* Camera,int32 Weapon,int32 Code,bool bStored)
{
    namespace Art=Watch::ArsenalArt;
    if(Rig.Root.IsValid()) Dispose(Rig.Root.Get());
    Rig.Id=Weapon;
    Rig.Parts=Code;
    Watch::Brush Parts[Art::Count],Tips,KnuckleArt,ThumbArt,TriggerArt,RightSleeveArt;
    const bool bMade=!Weapon && FoundryArms && FoundryRifle.Num()==5 && FoundryActions.Num()==8;
    const int32 ActionId=Weapon*Watch::Cast::HandCount;
    const bool bGloves=bMade || (Weapon>0 && FoundryArms && WeaponActions.IsValidIndex(ActionId)
        && WeaponActions[ActionId]);
    if(bMade)
    {
        Art::caseSlot(Parts[Art::Fixed],0);
        Watch::SalvageRifle::barrel(Parts[Art::Fixed],Code>>2);
        Watch::SalvageRifle::optic(Parts[Art::Fixed],(Code>>1)&1,Code>>2);
        Watch::SalvageRifle::FeedPlate::scaleMarks(Parts[Art::Pack]);
    }
    else
    {
        Art::make(Parts,Weapon,Code>>2,(Code>>1)&1,Code&1,&RightSleeveArt,!bGloves);
        if(bGloves && Watch::Arsenal::melee(Weapon))
        {
            const auto S=Art::sockets(Weapon,Code>>2);
            const FTransform Tool(S.primaryFrame,S.support);
            Art::Workshop::place(Parts[Art::Fixed],0,Tool);
            Art::Workshop::place(Parts[Art::Bolt],0,Tool);
        }
    }
    Watch::Brush Rounds[UE_ARRAY_COUNT(Rig.Cartridges)];
    if (bMade)
    {
        for(int i=0;i<4;++i) Watch::SalvageRifle::caseInPack(Rounds[i],i);
    }
    else if (!Weapon)
    {
        Parts[Art::Pack].pieces.clear();
        Watch::SalvageRifle::pack(Parts[Art::Pack],false,false);
        for(int i=0;i<4;++i) Watch::SalvageRifle::caseInPack(Rounds[i],i);
        Watch::SalvageRifle::fingers(Parts[Art::Palm],false);
        Watch::SalvageRifle::fingers(Tips,true);
        Watch::SalvageRifle::knuckles(KnuckleArt);
        Watch::SalvageRifle::thumb(ThumbArt);
        Watch::SalvageRifle::trigger(TriggerArt);
    }
    else
    {
        Art::separate(Weapon,Parts[Art::Pack],Rounds);
        if(!bGloves)Art::hands(Tips,KnuckleArt,ThumbArt,TriggerArt,Weapon);
    }
    Rig.Root=Build(Camera,Parts[Art::Fixed],FVector::ZeroVector,0.f,false);
    auto Piece=[&](const Watch::Brush& Detail)
        { return Build(Rig.Root.Get(),Detail,FVector::ZeroVector,0.f,false); };
    Rig.Palm=Piece(Parts[Art::Palm]);
    if(!Weapon && !bMade) Mount(Rig.Palm.Get(),MercyGuard,FVector::ZeroVector);
    Rig.Digits=Piece(Tips);
    Rig.Knuckles=Piece(KnuckleArt);
    Rig.Thumb=Piece(ThumbArt);
    Rig.Trigger=Piece(TriggerArt);
    Rig.Sleeve=Piece(Parts[Art::Sleeve]);
    if(!RightSleeveArt.pieces.empty()) Rig.RightSleeve=Piece(RightSleeveArt);
    else Rig.RightSleeve.Reset();
    Rig.Magazine=Piece(Parts[Art::Pack]);
    Rig.FeedPointer.Reset();
    if(!Weapon)
    {
        // The pointer stays on the tray, even after every case is spent.
        Watch::Brush Pointer;
        Watch::SalvageRifle::FeedPlate::follower(Pointer);
        Rig.FeedPointer=Build(Rig.Magazine.Get(),Pointer,FVector::ZeroVector,0.f,false);
    }
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Rig.Cartridges));++I)
    {
        Rig.Cartridges[I].Reset();
        if(!Rounds[I].pieces.empty())
            Rig.Cartridges[I]=Build(Rig.Magazine.Get(),Rounds[I],FVector::ZeroVector,0.f,false);
    }
    Rig.Bolt=Piece(Parts[Art::Bolt]);
    Rig.Lever=Piece(Parts[Art::Loop]);
    Rig.Shoe.Reset();
    Rig.Arms.Reset();
    if(bMade)
    {
        Mount(Rig.Root.Get(),FoundryRifle[0],FVector::ZeroVector);
        Mount(Rig.Magazine.Get(),FoundryRifle[1],FVector::ZeroVector);
        Mount(Rig.Bolt.Get(),FoundryRifle[2],FVector::ZeroVector);
        Mount(Rig.Lever.Get(),FoundryRifle[3],FVector::ZeroVector);
        Rig.Shoe=Mount(Rig.Root.Get(),FoundryRifle[4],FVector::ZeroVector);
    }
    if(bGloves)
    {
        auto* Hands=NewObject<UPoseableMeshComponent>(Camera->GetOwner());
        Hands->SetupAttachment(Rig.Root.Get());
        Hands->SetSkinnedAssetAndUpdate(FoundryArms);
        Hands->SetCastShadow(false);
        Hands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hands->SetGenerateOverlapEvents(false);
        Hands->SetCanEverAffectNavigation(false);
        Hands->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        Hands->SetBoundsScale(2.f);
        const auto& Slots=FoundryArms->GetMaterials();
        for(int32 I=0;I<Slots.Num();++I)
        {
            const uint32 Color=FCString::Strtoui64(*Slots[I].MaterialSlotName.ToString(),nullptr,16)&0xffffff;
            auto& Layer=GloveDyes.FindOrAdd(Color);
            if(!Layer)
            {
                Layer=UMaterialInstanceDynamic::Create(Slots[I].MaterialInterface,this);
                SetSurface(Layer,Color,false,true);
            }
            Hands->SetMaterial(I,Layer);
        }
        Hands->RegisterComponent();
        Rig.Arms=Hands;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH FOUNDRY equipped bones=%d actions=%d model=%d"),
            Hands->GetNumBones(),Watch::Arsenal::melee(Weapon)?7:8,Weapon);
    }
    Rig.TicketHook.Reset();
    Rig.Ticket.Reset();
    Rig.Charm.release();
    Rig.ReturnCoil.Reset();
    Rig.RestingDial.Reset();
    Rig.LiveDial.Reset();
    if(Weapon==Watch::Answer::Weapon)
    {
        Watch::Brush Wire,Idle,Live;
        Watch::AnswerArt::receiver(Wire,Idle,Live);
        Rig.ReturnCoil=Piece(Wire);
        Rig.RestingDial=Piece(Idle);
        Rig.LiveDial=Piece(Live);
        Rig.ReturnCoil->SetVisibility(false,true);
        Rig.RestingDial->SetVisibility(false,true);
        Rig.LiveDial->SetVisibility(false,true);
    }
    if(!Camera->IsVisible()) Rig.Root->SetVisibility(false,true);
    if(bStored) Rig.Root->SetHiddenInGame(true,true);
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH RIG assembled model=%d parts=%d holstered=%d"),Weapon,Code,bStored);
}

void AWatchScene::BindRifle(USceneComponent* Camera, const FRifleMotion& Motion, const Watch::Player& Local,bool bCoil,bool bHasTicket,float Step)
{
    if(!IsValid(Camera)) return;
    // Only these two assemblies live at any time. A swap changes visibility
    // at the lowest point of the draw, never rebuilding meshes mid-swing.
    if(!Equipped.Matches(Camera,Local.weapon,Local.parts()))
    {
        if(Holstered.Matches(Camera,Local.weapon,Local.parts()))
        {
            Swap(Equipped,Holstered);
            if(Holstered.Root.IsValid()) Holstered.Root->SetHiddenInGame(true,true);
            Equipped.Root->SetHiddenInGame(false,true);
            Equipped.Root->SetVisibility(Camera->IsVisible(),true);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH RIG drawn model=%d parts=%d"),Local.weapon,Local.parts());
        }
        else Assemble(Equipped,Camera,Local.weapon,Local.parts(),false);
        RifleRoot=Equipped.Root;
    }
    if(Local.armed() && !Holstered.Matches(Camera,Local.other,Local.otherParts))
        Assemble(Holstered,Camera,Local.other,Local.otherParts,true);
    // Keep the ticket on the exact receiver. Restored keepers can earn it
    // before they first draw the repeater, or while another gun is out.
    if(!Local.weapon)
    {
        const bool Display=bHasTicket && Local.armed() && Camera->IsVisible();
        if(Display && !Equipped.Ticket.IsValid())
        {
            Watch::Brush Stud,Slip;
            Watch::SixTicket::make(Stud,Slip);
            const auto Pin=Watch::SixTicket::hinge();
            Equipped.TicketHook=Build(Equipped.Root.Get(),Stud,Pin,0.f,false);
            Equipped.Ticket=Build(Equipped.Root.Get(),Slip,Pin,0.f,false);
        }
        if(Equipped.Ticket.IsValid())
        {
            for(auto* Part:{Equipped.TicketHook.Get(),Equipped.Ticket.Get()})
                if(Part && Part->IsVisible()!=Display) Part->SetVisibility(Display,true);
            if(Display)
                Equipped.Ticket->SetRelativeTransform(Equipped.Charm.swing(
                    Equipped.Root->GetComponentTransform(),Watch::SixTicket::hinge(),Step));
            else Equipped.Charm.release();
        }
    }
    if(Holstered.Id==0) Holstered.Charm.release();
    // The reward can be earned with the lance slung, or while holding
    // it. Toggle the loading and resting needles after the swap so no
    // variant requires constructing a fresh rig at the moment of a hit.
    if(Equipped.ReturnCoil.IsValid())
    {
        const bool Show=bCoil && Camera->IsVisible();
        const bool Charged=Local.practice.ready==Watch::Answer::Lightning;
        auto Toggle=[](USceneComponent* Group,bool On)
        { if(Group && Group->IsVisible()!=On) Group->SetVisibility(On,true); };
        Toggle(Equipped.ReturnCoil.Get(),Show);
        Toggle(Equipped.RestingDial.Get(),Show && !Charged);
        Toggle(Equipped.LiveDial.Get(),Show && Charged);
    }
    Equipped.Digits->SetRelativeTransform(Motion.Digits);
    Equipped.Knuckles->SetRelativeTransform(Motion.Knuckles);
    Equipped.Thumb->SetRelativeTransform(Motion.Thumb);
    Equipped.Trigger->SetRelativeTransform(Motion.Trigger);
    Equipped.Palm->SetRelativeTransform(Motion.Palm);
    Equipped.Sleeve->SetRelativeTransform(Motion.Sleeve);
    if(auto* Hands=Equipped.Arms.Get())
    {
        AnimateArms(*Hands,Motion,Equipped.Id);
        if(Equipped.Id==12)
        {
            const auto S=Watch::ArsenalArt::sockets(12,0);
            // Rotate the handle through the fingers as the axe flips to
            // the pick. Rotating the wrists along with it breaks both arms.
            Hands->SetRelativeTransform(Watch::ArsenalArt::Mounts::localTurn(
                FTransform(S.primaryFrame,S.support),FVector::ZeroVector,FRotator(0,0,-180.f*Motion.PickBlend)));
        }
        const float Pull=1.f-FRifleMotion::Ease(.034f,.115f,Motion.ShotAge);
        if(Equipped.Shoe.IsValid())
            Equipped.Shoe->SetRelativeTransform(FRifleMotion::Around({32.3,16,-17.75},FRotator(-5*Pull,0,0)));
    }
    if(Equipped.RightSleeve.IsValid())
        Equipped.RightSleeve->SetRelativeTransform(Watch::ArsenalArt::shootingSleeve(Local.weapon,Motion.Grip));
    Equipped.Lever->SetRelativeTransform(Motion.Loop);
    Equipped.Bolt->SetRelativeTransform(Motion.Bolt);
    Equipped.Magazine->SetRelativeTransform(Motion.Pack);
    const bool bShowPack=Motion.bCartridge && Camera->IsVisible();
    if(Equipped.Magazine->IsVisible()!=bShowPack)
        Equipped.Magazine->SetVisibility(bShowPack,true);
    if(auto* Pointer=Equipped.FeedPointer.Get())
    {
        Pointer->SetRelativeLocation(Watch::SalvageRifle::FeedPlate::travel(
            Local.ammo,Motion.Reload,Motion.ShotAge));
        if(Pointer->IsVisible()!=bShowPack) Pointer->SetVisibility(bShowPack,true);
    }
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Equipped.Cartridges));++I)
        if(auto* Brass=Equipped.Cartridges[I].Get())
        {
            const bool Show=bShowPack && (!Local.weapon ?
                Watch::SalvageRifle::brassVisible(I,Local.ammo,Motion.Reload) :
                Watch::ArsenalArt::loaded(Local.weapon,I,Local.ammo,Motion.Reload));
            if(Brass->IsVisible()!=Show) Brass->SetVisibility(Show,true);
        }
    const bool bShowHand=Camera->IsVisible() && Local.castLock<=0;
    if(Equipped.Palm->IsVisible()!=bShowHand)
    {
        Equipped.Palm->SetVisibility(bShowHand,true);
        Equipped.Digits->SetVisibility(bShowHand,true);
        Equipped.Knuckles->SetVisibility(bShowHand,true);
        Equipped.Thumb->SetVisibility(bShowHand,true);
        Equipped.Sleeve->SetVisibility(bShowHand,true);
    }
}

void AWatchScene::PrepareFoes()
{
    DrawPositions.Init(FVector2D(1000, 0), Watch::EnemyCount);
    Gaits.SetNum(Watch::EnemyCount);
    Reaches.SetNum(Watch::EnemyCount);
    Living.SetNum(Watch::EnemyCount);
    Defenders.SetNum(Watch::PlayerCount+1);
    Prayers.SetNum(Watch::PlayerCount);
    RuneLight=MakeLight(FVector::ZeroVector,0xffb173,285);
    RuneLight->SetIntensity(0.f);
    for(int32 I=0;I<3;++I) ContactLights.Add(MakeLight(FVector::ZeroVector,0xffdca1,268.f));
    TMap<uint32, int32> Slots;
    auto GetSlot = [&](uint32 Key)
    {
        if (const int32* ExistingSlot = Slots.Find(Key)) return *ExistingSlot;
        auto* Mesh = MakeBatch(GetRootComponent(), Key, !(Key&(1u<<27)));
        Mesh->RegisterComponent();
        const int32 BatchIndex = MovingMeshes.Add(Mesh);
        Poses.AddDefaulted();
        Slots.Add(Key, BatchIndex);
        return BatchIndex;
    };

    auto AddPieces = [&](const Watch::Brush* Parts,int32 Count,TArray<FBodyPart>& Into,
                         bool bShadow=true)
    {
        for(int32 Joint=0;Joint<Count;++Joint)
            for(const auto& Part:Parts[Joint].pieces)
            {
                if(!Shapes.IsValidIndex(Part.kind) || !Shapes[Part.kind]) continue;
                const auto Key=ArtKey(Part,true) | (bShadow ? 0u : 1u<<27);
                Into.Add({PieceTransform(Part,Key),GetSlot(Key),Joint});
            }
    };
    for(int32 Lane=0;Lane<3;++Lane)
    {
        Watch::Brush Pieces[Watch::GateMotion::Count];
        Watch::GateMotion::make(Pieces,Lane);
        AddPieces(Pieces,Watch::GateMotion::Count,GateRails[Lane],false);
    }
    {
        Watch::Brush Flags[Watch::TownMotion::Signs];
        for(int32 I=0;I<Watch::TownMotion::Signs;++I)Watch::TownMotion::market(Flags[I],I);
        AddPieces(Flags,Watch::TownMotion::Signs,Pennants,false);
    }
    for(int32 Kind=0; Kind<3; ++Kind)
    {
        Watch::Brush Body[FoeMotion::JointCount];
        Watch::FoesArt::make(Body,Kind);
        AddPieces(Body,FoeMotion::JointCount,Bodies[Kind],true);
    }
    for(int32 Kind=0;Kind<=Watch::Villager::AppearanceCount;++Kind)
    {
        Watch::Brush ActorArt[Watch::Villager::Count];
        Watch::Villager::Build(ActorArt,Kind!=0,FMath::Max(0,Kind-1));
        if(Kind!=0)
            for(auto Joint:{Watch::Villager::Gun,Watch::Villager::MagazineWell,Watch::Villager::Bolt})
                ActorArt[Joint].pieces.clear();
        AddPieces(ActorArt,Watch::Villager::Count,People[Kind]);
    }
    static_assert(Watch::Arsenal::Count==16,"Each weapon needs a third-person kit.");
    for(int32 Id=0;Id<Watch::Arsenal::Count;++Id)
    {
        Watch::Brush Kit[Watch::TeamKit::Count];
        Watch::TeamKit::make(Kit,Id);
        AddPieces(Kit,Watch::TeamKit::Count,TeamKits[Id]);
    }
    Watch::Brush EngineParts[Watch::MercySignal::Count];
    Watch::MercySignal::mechanism(EngineParts);
    AddPieces(EngineParts,Watch::MercySignal::Count,SignalParts,false);
    Watch::Brush Fox[Watch::Pip::Count], Hand[Watch::MagicArt::JointCount];
    Watch::Pip::make(Fox);
    AddPieces(Fox,Watch::Pip::Count,PipParts);
    Watch::Brush DockKit;
    Watch::CreelArt::rig(DockKit,1048,0,false,0,0,false);
    AddPieces(&DockKit,1,LineParts,true);
    Watch::Brush BrassTag[2];
    Watch::SixTicket::make(BrassTag[0],BrassTag[1],true);
    AddPieces(BrassTag,2,TeamTicket);
    Watch::Brush CoatArt[Watch::YardArt::Count];
    Watch::YardArt::make(CoatArt);
    AddPieces(CoatArt,Watch::YardArt::Count,YardParts,true);
    Watch::MagicArt::hand(Hand);
    AddPieces(Hand,Watch::MagicArt::JointCount,CastingHand,false);
    for(const auto& S:Watch::MagicArt::Swatches)
        SpellSlots.Add(GetSlot(BatchKey(S.kind,S.rgb,S.glow)|(1u<<27)));
    for(const auto& S:Watch::Orra::Palette)
        ReachSlots.Add(GetSlot(BatchKey(S.kind,S.rgb,S.glow)|(1u<<27)));
    for(const auto& S:Watch::Weather::Swatches)
        WeatherSlots.Add(GetSlot(BatchKey(S.kind,S.rgb,S.glow)|(1u<<27)));
    for(auto Hue : {0xc68d48u,0xffd398u,0x574339u,0x69313bu,0xded7c8u})
        StrikeSlots.Add(GetSlot(BatchKey(0,Hue,Hue==0xffd398u)|(1u<<27)));
    // Body, raised rim, dark mouth and lacquered paper hull.
    for(auto Hue:{0xc98a41u,0xfad193u,0x302119u,0x943729u})
        StrikeSlots.Add(GetSlot(BatchKey(3,Hue,false)|(1u<<27)));
    check(StrikeSlots.Num()==Watch::Spray::Chip);
    for(uint32 Hue:Watch::Spray::Dyes)
        StrikeSlots.Add(GetSlot(BatchKey(0,Hue,Hue==0xff762bu || Hue==0xffe792u)|(1u<<27)));
    MoteSlot = GetSlot(BatchKey(0, 0x9fffee, true));
    ShardSlot = GetSlot(BatchKey(0, 0x443e49, false));
    Poses[MoteSlot].Reserve(28);
    Poses[ShardSlot].Reserve(6);
    const int32 BeforeTown=Slots.Num();
    Watch::Brush Workers[Watch::TownLife::Count];
    Watch::TownLife::build(Workers);
    AddPieces(Workers,Watch::TownLife::Count,Townspeople);
    UE_LOG(LogTemp,Verbose,TEXT("LASTWATCH TOWN %d parts, %d additional batches"),Townspeople.Num(),Slots.Num()-BeforeTown);
}

void AWatchScene::PoseYard(const Watch::Match& State)
{
    if(bTitle || !State.yardActive() || YardParts.IsEmpty()) return;
    namespace Yard=Watch::Oilskin;
    namespace Cloth=Watch::YardArt;
    float Latest=-1.f;
    auto Zone=Yard::Zone::None;
    // The coat is shared. Paint a single reaction to the newest confirmed
    // contact even when multiple keepers are shooting at the same time.
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        if(!State.yard(I)) continue;
        const auto& Keeper=State.players[I];
        const float Since=FMath::Max(0.f,Yard::Duration-Keeper.noticeTime);
        if(Latest<0.f || Since<Latest || (Since==Latest && I==Viewer))
        {
            Latest=Since;
            Zone=Yard::zone(Keeper.notice);
        }
    }
    const FTransform Frame(FRotator(0,Yard::Yaw,0),FVector(100.*Yard::X,100.*Yard::Y,0));
    FTransform Hinges[Cloth::Count];
    Cloth::pose(Hinges,State.clock,Latest,int(Zone));
    for(FTransform& Joint:Hinges) Joint*=Frame;
    for(const auto& Part:YardParts)
        Poses[Part.Slot].Add(Part.Rest*Hinges[Part.Joint]);
}

void AWatchScene::PoseCreel(const Watch::Match& State)
{
    if(!RegionSeed || LineParts.IsEmpty()) return;
    // A player at the rail sees their own timing. Spectators see the first
    // active rod. Changing the camera never alters either player's line.
    int32 Fisher=INDEX_NONE;
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        const auto& P=State.players[I];
        if(P.active && P.creel.active() && (Fisher==INDEX_NONE || I==Viewer))
            Fisher=I;
    }
    const bool bLine=Fisher!=INDEX_NONE;
    const Watch::Creel::Gauge Gauge=bLine ? Watch::Creel::gauge(State.players[Fisher].creel,State.fishing(Fisher)) : Watch::Creel::Gauge{};
    Watch::Brush Rod;
    Rod.pieces.reserve(LineParts.Num());
    Watch::CreelArt::rig(Rod,RegionSeed,bTitle ? TitleSeconds:State.clock,bLine,Gauge.dip,Gauge.progress,Gauge.reel);
    if(!ensure(int32(Rod.pieces.size())==LineParts.Num())) return;
    for(int32 I=0;I<LineParts.Num();++I)
    {
        const auto& Detail=Rod.pieces[I];
        Poses[LineParts[I].Slot].Add(PieceTransform(Detail,ArtKey(Detail,true)));
    }
}

void AWatchScene::PoseFoes(const Watch::Match& State, float DeltaSeconds)
{
    for (auto& Batch : Poses) Batch.Reset();
    UpdateBreach(State.clock);
    PosePip(State,DeltaSeconds);
    PosePeople(State,DeltaSeconds);
    if(Watch::Wild::westStreet(RegionSeed) && Viewpoint.X<5200.)
    {
        FTransform Hems[Watch::TownMotion::Signs];
        for(int32 I=0;I<Watch::TownMotion::Signs;++I)
            Hems[I]=Watch::TownMotion::marketPose(I,bTitle ? TitleSeconds : State.clock);
        for(const auto& Part:Pennants)
            Poses[Part.Slot].Add(Part.Rest*Hems[Part.Joint]);
    }
    PoseSignal(State);
    PoseCreel(State);
    PoseYard(State);
    // A lost cap can still be falling when the rails break. Both are
    // carried by the same instancing pool as the rest of the town.
    for(int32 Lane=0;Lane<3;++Lane)
    {
        const auto& Impact=GateResponse[Lane];
        if(!Impact.debris()) continue;
        FTransform Rail[Watch::GateMotion::Count];
        if(Watch::GateMotion::pose(Rail,Lane,Impact))
            for(const FBodyPart& Part:GateRails[Lane])
                if(Impact.visible(Part.Joint)) Poses[Part.Slot].Add(Part.Rest*Rail[Part.Joint]);
    }
    PoseMagic(State,DeltaSeconds);
    PoseBrass(State,DeltaSeconds);
    Drift(DeltaSeconds);

    const float Residual = FMath::Exp(-55.f * DeltaSeconds);
    for (int32 Index = 0; Index < Watch::EnemyCount; ++Index)
    {
        const Watch::Enemy& Enemy = State.enemies[Index];
        FVector2D& Draw = DrawPositions[Index];
        if (!Enemy.alive)
        {
            if(Living[Index].Kind!=INDEX_NONE) DropFoe(Index,State);
            Draw = FVector2D(1000, 0);
            continue;
        }
        // Smooth network stair-steps without moving the apparent target by
        // more than 5 cm. Spawn, restart and teleport always snap.
        const FVector2D Aim(Enemy.x, Enemy.y);
        const FVector2D Offset = Draw - Aim;
        const double Distance = Offset.Size();
        const FVector2D Old = Draw;
        Draw = Distance > .75 || Distance < .0001 ? Aim :
            Aim + Offset * FMath::Min(double(Residual), .05 / Distance);
        const int32 Kind = FMath::Clamp(int32(Enemy.kind), 0, 2);
        if (Distance > .75)
        {
            Gaits[Index] = {};
            Reaches[Index].reset();
        }
        const float Travel = Distance > .75 ? 0.f : float((Draw-Old).Size()*100);
        auto& Pose=Living[Index];
        const float Previous=float(Pose.Frame.Rotator().Yaw);
        const float Yaw=Distance>.75 || Pose.Kind!=Kind ? Enemy.yaw :
            Previous+FMath::FindDeltaAngleDegrees(Previous,Enemy.yaw)*(1.f-FMath::Exp(-29.f*DeltaSeconds));
        const float Depth=State.seed ? Watch::Wild::burial(Enemy.x,Kind) : 0.f;
        const float Floor=State.map.market() ? Watch::Market::support(float(Draw.X),float(Draw.Y)).ground:0.f;
        const FTransform Root(FRotator(0,Yaw,0),FVector(Draw.X*100,Draw.Y*100,(Floor-Depth)*100));
        if(Depth>0.f && Depth<2.65f)
        {
            // A low ring of loose cobbles lifts just ahead of the crown.
            const double Rise=FMath::Sin(UE_DOUBLE_PI*Depth/2.65);
            for(int I=0;I<7;++I)
            {
                const double A=I*2.4+Index*.46;
                const FVector Stone(Draw.X*100+FMath::Cos(A)*(32+Rise*19),
                    Draw.Y*100+FMath::Sin(A)*(29+Rise*12),Rise*(9+I*3)-4.);
                const FRotator Tip(A*48+Rise*45,A*27,Rise*I*23);
                Poses[ShardSlot].Add(FTransform(Tip,Stone,FVector(.13,.08,.067)*Rise));
                if(I%2) Poses[MoteSlot].Add(FTransform(Tip,Stone+FVector(0,0,7+Rise*11),FVector(.015,.022,.055)*Rise));
            }
        }
        if(Depth>0 && Depth<1.86f && Pose.Kind==Kind && Pose.Frame.GetLocation().Z<=-186.)
            ScatterChips(FVector(Draw.X*100,Draw.Y*100,6),FVector(-1,0,0),6);
        FTransform Bones[FoeMotion::JointCount];
        FoeMotion::Update(Gaits[Index],Kind,DeltaSeconds,State.clock,Travel,
                           Enemy.attack,Enemy.flash,Enemy.crippled,Index,Bones,&Root,!State.seed || Enemy.engaged,
                           FoeMotion::Focus(State,Enemy,Root));
        // Preserve the complete fallback pose for a later procedural fall.
        // Sampling the skin replaces only the effect anchors in Bones.
        for(int32 Joint=0;Joint<FoeMotion::JointCount;++Joint) Pose.Rest[Joint]=Bones[Joint];
        const bool bSkin=AnimateHunter(Index,Kind,Root,State.clock,Travel,DeltaSeconds,Depth,
            !State.seed || Enemy.engaged,Bones);
        float OrraCm=0.f;
        if(!bTitle)
        {
            auto& Echo=Reaches[Index];
            OrraCm=Echo.capture(Gaits[Index],Bones,Root,Kind,Index,DeltaSeconds);
            Echo.draw([this](int32 Swatch,const FTransform& T){ Poses[ReachSlots[Swatch]].Add(T); },
                Gaits[Index],Bones,Root,Kind,Index,State.clock,Enemy.engaged || !State.seed);
        }
        if(Depth<.04f) Audio.FoeStep(Index,Gaits[Index],OrraCm);
        if(Gaits[Index].bImpact && Gaits[Index].Surface && !bTitle)
        {
            // Use the same moment of contact and surface as the attacking
            // hand. The incoming strike remains the simulation's decision.
            auto& Blow=Impacts.AddDefaulted_GetRef();
            Blow.Age=0;
            Blow.bGateStrike=true;
            Blow.Id=Index*2017+FMath::RoundToInt(Watch::EnemyCount*FMath::Fmod(State.clock,3600.f));
            Blow.SeenImpact=1;
            Blow.Surface=Gaits[Index].Surface;
            Blow.Start=Root.GetLocation()+FVector(0,0,Kind==2 ? 158.:104.);
            Blow.End=Gaits[Index].Contact;
            Blow.ContactNormal=(Blow.Start-Blow.End).GetSafeNormal2D();
        }
        Pose.Kind=Kind;
        Pose.Id=Index;
        Pose.Frame=Root;
        for(auto& Bone:Bones) Bone*=Root;
        if(!bSkin)
            for (const FBodyPart& Part : Bodies[Kind])
                Poses[Part.Slot].Add(Part.Rest * Bones[Part.Joint]);

        if(Enemy.burn>0.f || Enemy.chill>0.f)
            Watch::MagicArt::affliction([this](int32 Swatch,const FTransform& T)
                { Poses[SpellSlots[Swatch]].Add(T); },Kind,Index,State.clock,Enemy.burn,Enemy.chill,
                Bones[FoeMotion::Torso],Bones[FoeMotion::ShinL],Bones[FoeMotion::ShinR],Viewpoint);
    }

    AnimateFalls(DeltaSeconds);
    HideCast();
    for (int32 I = 0; I < Poses.Num(); ++I)
    {
        auto* Mesh = MovingMeshes[I].Get();
        const auto& Transforms = Poses[I];
        if (Mesh->GetInstanceCount() != Transforms.Num())
        {
            Mesh->ClearInstances();
            if (!Transforms.IsEmpty()) Mesh->AddInstances(Transforms, false, false, false);
        }
        else if (!Transforms.IsEmpty())
        {
            // UE 5.9 tracks dirty transforms and uploads just the instances.
            // Recreating every proxy on every animation frame is unnecessary.
            Mesh->BatchUpdateInstancesTransforms(0, Transforms, false, false, true);
        }
    }
}

// A bounded set of local Chaos bodies. Only the ground responds to them.
// These fragments have no influence on aim, damage or player movement.
void AWatchScene::ScatterChips(FVector Origin,FVector Normal,int32 Count)
{
    if(!FApp::CanEverRender() || bTitle || !Shapes.IsValidIndex(0) || !Shapes[0]) return;
    constexpr int32 Limit=24;
    for(int32 I=0;I<Count;++I)
    {
        const int32 Index=NextChip;
        NextChip=(NextChip+1)%Limit;
        if(Index==Chips.Num())
        {
            auto* Part=NewObject<UStaticMeshComponent>(this);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(Shapes[0]);
            Part->SetCastShadow(false);
            Part->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
            Part->SetCollisionObjectType(ECC_PhysicsBody);
            Part->SetCollisionResponseToAllChannels(ECR_Ignore);
            Part->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
            Part->SetLinearDamping(.38f);
            Part->SetAngularDamping(1.8f);
            Part->SetUseCCD(true);
            if(Paint)
            {
                auto* Coat=Part->CreateDynamicMaterialInstance(0,Paint);
                if(Coat) SetSurface(Coat,Index%2 ? 0x67402f : 0x92532f,false,false);
            }
            Part->SetWorldScale3D(FVector(.055+.018*(I%3),.039,.028));
            Part->RegisterComponent();
            Chips.Add(Part);
            ChipLife.Add(0);
        }
        auto* Bit=Chips[Index].Get();
        const double Angle=I*2.4+Index*.17;
        const FVector Fan(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const FVector At=Origin+Normal*5.+Fan*6.;
        Bit->SetWorldLocationAndRotation(FVector(At.X,At.Y,FMath::Max(At.Z,7.)),FRotator(0,Angle*57.,0),
            false,nullptr,ETeleportType::TeleportPhysics);
        Bit->SetVisibility(true);
        Bit->SetSimulatePhysics(true);
        Bit->SetPhysicsLinearVelocity(Normal*83.+Fan*(76.+19.*I)+FVector(0,0,192.+I*25.));
        Bit->SetPhysicsAngularVelocityInDegrees(FVector(271.-45.*I,415.+I*64.,-318.+95.*I));
        ChipLife[Index]=4.f;
    }
}

void AWatchScene::AgeChips(float Dt,bool Clear)
{
    for(int32 I=0;I<Chips.Num();++I)
    {
        if(ChipLife[I]<=0) continue;
        ChipLife[I]-=Dt;
        if(!Clear && ChipLife[I]>0) continue;
        Chips[I]->SetSimulatePhysics(false);
        Chips[I]->SetVisibility(false);
        ChipLife[I]=0;
    }
}

void AWatchScene::Present(const Watch::Match& State, float DeltaSeconds, int32 Slot,bool bFront,uint32 PreviewSeed)
{
    Viewer=Slot;
    bTitle=bFront;
    TitleSeconds=bTitle ? TitleSeconds+DeltaSeconds : 0.f;
    const unsigned Seed=bFront ? PreviewSeed : State.seed;
    const bool Journey=!bFront && Seed!=0;
    const bool Relief=!bFront && State.wayline;
    const bool Changed=StageValley(Seed,Journey,Relief,DeltaSeconds);
    AgeChips(DeltaSeconds,Changed || bFront);
    UpdateValley(State);
    if (GateVariants.Num() != 9 || PlotVariants.Num() != 2 || SpellSlots.Num()!=Watch::MagicArt::SwatchCount) return;
    for (int32 Lane = 0; Lane < 3; ++Lane)
    {
        const int32 Stage = State.stage(Lane);
        auto& Impact=GateResponse[Lane];
        if(Changed || State.clock+.25f<LastGateSample) Impact={};
        Impact.advance(State.gates[Lane],DeltaSeconds,!bFront && State.phase==Watch::Phase::Night);
        for (int32 I = 0; I < 3; ++I)
        {
            auto* Group = GateVariants[Lane * 3 + I].Get();
            if (Group->IsVisible() != (Stage == I)) Group->SetVisibility(Stage == I, true);
            if(Stage==I)
            {
                const FTransform Wanted=Impact.standing(Lane);
                if(!Group->GetRelativeTransform().Equals(Wanted,.00001)) Group->SetRelativeTransform(Wanted);
            }
        }
    }
    LastGateSample=State.clock;
    for(int32 I=0;I<GateBait.Num();++I)
    {
        const bool bHung=RegionSeed && (State.bait&(1<<I))!=0 && State.gates[I]==120;
        if(GateBait[I]->IsVisible()!=bHung) GateBait[I]->SetVisibility(bHung,true);
    }
    if(TurnedBed && TurnedBed->IsVisible()!=State.grubs) TurnedBed->SetVisibility(State.grubs,true);
    for (int Index=0; Index<GardenBeds.Num(); ++Index)
    {
        auto* Rows=GardenBeds[Index].Get();
        const bool bSown=State.seed && State.grubs && !State.ripe && State.crop==Index;
        if(Rows && Rows->IsVisible()!=bSown) Rows->SetVisibility(bSown,true);
    }
    if (PlotVariants[1]->IsVisible() != State.ripe)
    {
        PlotVariants[0]->SetVisibility(!State.ripe, true);
        PlotVariants[1]->SetVisibility(State.ripe, true);
    }
    const float Target=bFront ? .51f+.095f*FMath::Sin(TitleSeconds*.061f) : State.night();
    const float Night=bFront ? Target : FMath::FInterpConstantTo(LastNight,Target,DeltaSeconds,.8f);
    Air=Watch::Weather::sample(RegionSeed,bTitle ? TitleSeconds : State.clock,int(RegionSeed&3u),Night);
    SetNight(Night);
    // At arm's length the key from the far moon is a backlight. Spill
    // from the keeper's mark falls across the path and anyone close
    // enough to reach the player. It never singles out a body part.
    if(WatchLight)
    {
        const float Glow=bFront || !State.seed ? 0.f : 2.55f*Night*Night;
        if(Glow>.001f)
        {
            const FRotator Bearing(0,ViewAngles.Yaw,0);
            WatchLight->SetWorldLocation(Viewpoint+Bearing.RotateVector(FVector(-37,-96,57)));
        }
        WatchLight->SetIntensity(Glow);
    }
    const int Mask=State.fieldMask();
    PaintSky(Night,bFront ? TitleSeconds : State.clock,false,
        bFront ? 2 : (Mask&1)+((Mask>>1)&1)+((Mask>>2)&1));
    for(int32 Lane=0;Lane<GateLamps.Num();++Lane)
    {
        const float Fuel=State.stage(Lane)==2 ? 14.8f : 11.5f;
        const float Flame=FMath::Sin(State.clock*3.4f+Lane)*FMath::Cos(State.clock*1.8f-Lane);
        const float Power=State.stage(Lane)>0 ? Fuel*(.18f+.82f*Night)*(1.f+.045f*Flame) : 0.f;
        GateLamps[Lane]->SetIntensity(Power);
    }
    PoseFoes(State, DeltaSeconds);
    if(!bFront) Audio.Ambience(State.clock,Viewpoint,float(ViewAngles.Yaw),State,Viewer,State.players[Viewer].onRoad() || State.players[Viewer].outside());
    UpdateShot(DeltaSeconds);
}

void AWatchScene::PrepareFeedback()
{
    Audio.Initialize(this);
    Watch::Brush Streak;
    Streak.box(0, 0, 0, 1.f, .0043f, .0043f, 0xffe7a7, 0, 0, 0, true);
    Flash=NewObject<UStaticMeshComponent>(this);
    Flash->SetupAttachment(GetRootComponent());
    Flash->SetMobility(EComponentMobility::Movable);
    Flash->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flash->SetCanEverAffectNavigation(false);
    Flash->SetGenerateOverlapEvents(false);
    Flash->SetCastShadow(false);
    Flash->SetVisibleInRayTracing(false);
    Flash->SetStaticMesh(Shapes[0]);
    Flash->SetMaterial(0,PowderPaint);
    PowderGas=Flash->CreateDynamicMaterialInstance(0);
    Flash->RegisterComponent();
    Tracer = Build(GetRootComponent(), Streak, FVector::ZeroVector, 0.f, false);
    Flash->SetVisibility(false, true);
    Tracer->SetVisibility(false, true);
    ShotLight = MakeLight(FVector::ZeroVector, 0xffbf77, 360.f);
    WatchLight=MakeLight(FVector::ZeroVector,0xffd9ba,965.f);
    WatchLight->SetUseInverseSquaredFalloff(false);
    WatchLight->SetIntensityUnits(ELightUnits::Unitless);
    WatchLight->SetLightFalloffExponent(2.3f);
    WatchLight->SetSourceRadius(33.f);
    WatchLight->SetSpecularScale(.52f);
    WatchLight->SetVolumetricScatteringIntensity(.025f);
}

void AWatchScene::LocalFeedback(const Watch::Match& Match, int32 Slot, const FVector& Eye, const FRotator& View)
{
    const auto& Player = Match.players[Slot];
    if (!Player.active || !ShotLight)
    {
        if (ReloadPhase>=0.f) Audio.CancelReload();
        ReloadPhase=-1.f;
        SeenShots = INDEX_NONE;
        return;
    }
    Viewpoint=Eye; ViewAngles=View;
    if (Match.seed!=FeedbackSeed || Match.clock<FeedbackClock)
    {
        // A single controller follows the party into the next town. A reset
        // cast counter isn't a fresh ward, and the new clip wasn't reloaded.
        SeenCast=SeenShots=BrassShots=INDEX_NONE;
        HeardShots.Reset();
        ShotAge=1.f;
        bFreshJet=false;
        if (ReloadPhase>=0.f) Audio.CancelReload();
        ReloadPhase=-1.f;
        LastHit=ShotSpan=0;
        for(auto& Effect:Prayers) Effect=FMiracle{};
        for(auto& Effect:Impacts) Effect=FMiracle{};
        for(auto& Gait:Gaits) Gait=FoeMotion::FState{};
        for(auto& Reach:Reaches) Reach.reset();
        // A travel, new watch or loaded dawn can reuse a slot without a
        // frame in between. An old body must not collapse in the new valley.
        Fallen.Reset();
        for(auto& Pose:Living) Pose.Kind=INDEX_NONE;
        for(auto& Position:DrawPositions) Position=FVector2D(1000,0);
        for(auto& Defender:Defenders) Defender.bSeen=false;
        PipPartner=INDEX_NONE;
        PipTrail={};
        Flash->SetVisibility(false,true);
        Tracer->SetVisibility(false,true);
        ShotLight->SetIntensity(0.f);
    }
    FeedbackSeed=Match.seed; FeedbackClock=Match.clock;
    // The eight-bit serial rolls through zero. The live cast guard also
    // keeps a stale or reset snapshot from retriggering a prayer.
    if(SeenCast!=INDEX_NONE && Player.casts!=SeenCast && Player.castLock>0)
        Audio.Cast(Player.lastSpell);
    SeenCast=Player.casts;
    if (HeardShots.IsEmpty()) HeardShots.Init(INDEX_NONE, Watch::PlayerCount);
    for (int32 I=0; I<Watch::PlayerCount; ++I)
    {
        const auto& Other = Match.players[I];
        if (!Other.active || I == Slot) { HeardShots[I] = INDEX_NONE; continue; }
        if (HeardShots[I] != INDEX_NONE && Other.shots > HeardShots[I])
        {
            Audio.FieldReport(Match,I,Slot,float(View.Yaw),Other.shots-HeardShots[I]);
        }
        HeardShots[I] = Other.shots;
    }
    if (SeenShots != INDEX_NONE)
    {
        if (Player.shots > SeenShots)
        {
            Audio.FieldReport(Match,Slot,Slot,float(View.Yaw),1);
        }
        if (Player.shots > SeenShots && !Player.melee())
        {
            const FVector Offset=Watch::ArsenalArt::sockets(Player.weapon,Player.barrel).muzzle;
            Muzzle = RifleRoot.IsValid() ? RifleRoot->GetComponentTransform().TransformPosition(Offset)
                                        : Eye + View.RotateVector(Offset);
            // In deep cover an optical hit can be nearer than the
            // hip socket. Keep the flash and travel on the player's
            // side of the barrier even for the first frame of a turn.
            const double Along=(Muzzle-Eye)|View.Vector();
            const double MaxOut=FMath::Max(6.,Player.aimDistance*100.-21.);
            if(Player.impact==1 && Along>MaxOut)
                Muzzle=Eye+(Muzzle-Eye)*(MaxOut/Along);
            const FVector Segment=Eye+View.Vector()*Player.aimDistance*100.0-Muzzle;
            if(Player.impact==1 && Player.aimDistance<35.f)
                ScatterChips(Muzzle+Segment,-View.Vector(),4);
            ShotSpan=FMath::Max(0.f,float(Segment|View.Vector())>0 ? float(Segment.Size()) : 0.f);
            ShotDirection=Segment.GetSafeNormal(1e-6,View.Vector());
            constexpr uint32 Tints[] = {0xffbf77, 0xff6331, 0x68cef8, 0xba94ff};
            const int32 Round=Player.lastRound;
            const int32 Hue=FMath::Clamp(Round,0,3);
            ShotLight->SetLightColor(ArtColor(Tints[Hue]));
            ShotLight->SetWorldLocation(Muzzle + ShotDirection * FMath::Min(20.f,ShotSpan*.5f));
            JetPower=Watch::BoreSmoke::size(Player.weapon,Player.caliber,Player.barrel);
            if(PowderGas)
            {
                constexpr uint32 Flames[] = {0xff9b36,0xff4e1c,0x53cfff,0xae86ff};
                PowderGas->SetVectorParameterValue(TEXT("Flame"),ArtColor(Flames[Hue]));
                PowderGas->SetScalarParameterValue(TEXT("Fleck"),float(Player.shots%157));
            }
            Tracer->SetVisibility(true, true);
            ShotAge=0.f;
            bFreshJet=true;
        }
        if (Player.hit > LastHit)
            Audio.Play(Player.crit ? FWatchAudio::Critical : FWatchAudio::Impact);
        if (Player.reload > 0.f)
        {
            const float Fraction = FMath::Clamp(1.f - Player.reload/Player.reloadSeconds(),0.f,1.f);
            if (Fraction<ReloadPhase) Audio.CancelReload();
            const float Previous = ReloadPhase < 0.f || Fraction < ReloadPhase ? 0.f : ReloadPhase;
            if(!Previous) bReloadFromEmpty=Player.ammo==0;
            Audio.ReloadProgress(Previous,Fraction,Player.caliber,Player.weapon,Player.barrel,
                Player.reloadSeconds(),bReloadFromEmpty);
            ReloadPhase = Fraction;
        }
        else if (ReloadPhase >= 0.f)
        {
            if (Player.hp > 0 && Player.switching<=0 && !Player.melee() && Player.ammo == Player.capacity())
                Audio.ReloadProgress(ReloadPhase,1.f,Player.caliber,Player.weapon,Player.barrel,
                    Player.reloadSeconds(),bReloadFromEmpty);
            else Audio.CancelReload();
            ReloadPhase = -1.f;
        }
    }
    LastHit = Player.hit;
    PreviousRound = Player.round;
    SeenShots = Player.shots;
}

void AWatchScene::UpdateShot(float DeltaSeconds)
{
    namespace Smoke=Watch::BoreSmoke;
    if(ShotAge>=Smoke::Lifetime) return;
    ShotAge=Smoke::age(ShotAge,DeltaSeconds,bFreshJet);
    bFreshJet=false;
    const auto Gas=Smoke::sample(Muzzle,ShotDirection,ShotSpan,JetPower,Air.Wind,ShotAge);
    const float Life=FMath::Min(1.f,ShotAge/Smoke::Light);
    ShotLight->SetIntensity(Gas.Luminance);
    const bool Draw=Gas.Visible && PowderGas && FVector::DistSquared(Viewpoint,Gas.Centre)>FMath::Square(15.);
    if(Flash->IsVisible()!=Draw) Flash->SetVisibility(Draw);
    if(Draw)
    {
        const FRotator Axis=ShotDirection.Rotation();
        const auto RGB=[](const FVector& V){return FLinearColor(float(V.X),float(V.Y),float(V.Z));};
        Flash->SetWorldTransform(FTransform(Axis,Gas.Centre,Gas.HalfSpan*.02));
        PowderGas->SetVectorParameterValue(TEXT("JetCentre"),RGB(Gas.Centre));
        PowderGas->SetVectorParameterValue(TEXT("HalfSpan"),RGB(Gas.HalfSpan));
        PowderGas->SetVectorParameterValue(TEXT("ViewAxis"),RGB(ViewAngles.Vector()));
        PowderGas->SetVectorParameterValue(TEXT("Bore"),RGB(ShotDirection));
        PowderGas->SetVectorParameterValue(TEXT("Crosswind"),RGB(Axis.RotateVector(FVector::RightVector)));
        PowderGas->SetScalarParameterValue(TEXT("SecondsOld"),ShotAge);
    }
    if (Life >= 1.f)
    {
        Tracer->SetVisibility(false, true);
        return;
    }
    const float Traveled=16.f+Life*FMath::Min(ShotSpan,3800.f);
    if (Traveled>=ShotSpan) { Tracer->SetVisibility(false,true); return; }
    const FVector Start = Muzzle + ShotDirection * Traveled;
    const float Length=FMath::Min(ShotSpan-Traveled,65.f+Life*124.f);
    Tracer->SetWorldLocationAndRotation(Start + ShotDirection * (.5f * Length), ShotDirection.Rotation());
    Tracer->SetWorldScale3D(FVector(Length * .01f, 1.f - Life, 1.f - Life));
}
