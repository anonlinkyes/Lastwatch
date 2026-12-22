#include "WatchScene.h"
#include "LandscapeMesh.h"
#include "Engine/Texture2D.h"
#include "PixelFormat.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/InstancedStaticMesh.h"
#include "LocalVertexFactory.h"
#include "PSOPrecacheMaterial.h"
#include "PSOPrecache.h"

struct FWatchMaterialWarmup
{
    TArray<FMaterialPSOPrecacheRequestID> Requests;
    FGraphEventArray Events;
    double Start=FPlatformTime::Seconds();
    bool bReported=false;
};

void AWatchScene::WarmMaterials()
{
    if(!IsComponentPSOPrecachingEnabled() || Warmup) return;
    // Procedural surfaces have no cooked component to request their PSOs
    // during PostLoad. Prime the actual vertex factories before first use.
    Warmup=MakeShared<FWatchMaterialWarmup>();
    FMaterialInterfacePSOPrecacheParamsList List;
    auto Add=[&](UMaterialInterface* Material,const FVertexFactoryType* Factory,bool Shadow)
    {
        if(!Material) return;
        auto& Entry=List.AddDefaulted_GetRef();
        Entry.MaterialInterface=Material;
        Entry.Priority=EPSOPrecachePriority::High;
        Entry.VertexFactoryDataList.Emplace(Factory);
        auto& Params=Entry.PSOPrecacheParams;
        Params.SetMobility(EComponentMobility::Movable);
        Params.bStaticLighting=false;
        Params.bUsesIndirectLightingCache=false;
        Params.bCastShadow=Shadow;
        Params.bAnyMaterialHasWorldPositionOffset=Material->IsUsingWorldPositionOffset_Concurrent(GMaxRHIShaderPlatform);
    };
    for(bool Shadow : {false,true})
    {
        Add(ValleyPaint,&FLocalVertexFactory::StaticType,Shadow);
        Add(Paint,&FInstancedStaticMeshVertexFactory::StaticType,Shadow);
    }
    Add(CanopyPaint,&FLocalVertexFactory::StaticType,true);
    Add(PowderPaint,&FLocalVertexFactory::StaticType,false);
    Add(FirePaint,&FLocalVertexFactory::StaticType,false);
    PrecacheMaterialPSOs(List,Warmup->Requests,Warmup->Events);
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH PIPELINES queued variants=%d requests=%d events=%d"),
        List.Num(),Warmup->Requests.Num(),Warmup->Events.Num());
}

void AWatchScene::CheckMaterials()
{
    if(!Warmup || Warmup->bReported) return;
    for(const auto& Event:Warmup->Events)
        if(Event.IsValid() && !Event->IsComplete()) return;
    Warmup->Events.Reset();
    Warmup->bReported=true;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH PIPELINES complete after %.1f ms"),(FPlatformTime::Seconds()-Warmup->Start)*1000.);
}

void AWatchScene::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Warmup)
    {
        ReleasePSOPrecacheData(Warmup->Requests);
        Warmup.Reset();
    }
    Terrain.Reset();
    Super::EndPlay(Reason);
}

void AWatchScene::PrepareSurfaces()
{
    // Strong references put every study in the cook, including combinations
    // first seen in a later day or a different seed. Colour alpha is roughness.
    static const TCHAR* Names[]={
        TEXT("RiverShale_CR"),TEXT("RiverShale_N"),
        TEXT("PitchPine_CR"),TEXT("PitchPine_N"),
        TEXT("BlueIron_CR"),TEXT("BlueIron_N"),
        TEXT("Oilskin_CR"),TEXT("Oilskin_N"),
        TEXT("SnowSlab_CR"),TEXT("SnowSlab_N"),
        TEXT("TidalSand_CR"),TEXT("TidalSand_N"),
        TEXT("SaltTide_CR"),TEXT("SaltTide_N"),
        TEXT("BurntBark_CR"),TEXT("BurntBark_N"),
        TEXT("Husk_CR"),TEXT("Husk_N"),
        TEXT("Brine_CR"),TEXT("Brine_N"),
        TEXT("Cinder_CR"),TEXT("Cinder_N"),
        TEXT("Saddle_CR"),TEXT("Saddle_N"),
        TEXT("Flint_CR"),TEXT("Flint_N"),
        TEXT("GuardHair_CR"),TEXT("GuardHair_N")
    };
    ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceAsset(TEXT("/Game/Art/Morning/M_LivingValleyDusk.M_LivingValleyDusk"));
    ValleyPaint=SurfaceAsset.Object;
    ConstructorHelpers::FObjectFinder<UMaterialInterface> Leaf(TEXT("/Game/Art/Morning/M_WatchCanopy.M_WatchCanopy"));
    ConstructorHelpers::FObjectFinder<UTexture2D> Atlas(TEXT("/Game/Art/Morning/T_Canopy.T_Canopy"));
    CanopyPaint=Leaf.Object;
    CanopyField=Atlas.Object;
    for(const TCHAR* Name:Names)
    {
        const FString Asset=FString::Printf(TEXT("/Game/Art/Morning/T_%s.T_%s"),Name,Name);
        ConstructorHelpers::FObjectFinder<UTexture2D> Found(*Asset);
        Studies.Add(Found.Object);
    }
}

void AWatchScene::PrepareValley()
{
    if(!ValleyLayers.IsEmpty()) return;
    // One shared instance per material family, even when the same plants
    // appear in a different set of road, hillside and orchard triangles.
    constexpr int32 Family[] = {0,4,5,6,7,7,-1};
    static_assert(UE_ARRAY_COUNT(Family)==Valley::LayerCount);
    for(int32 Id=0;Id<Valley::LayerCount;++Id)
    {
        auto* Graph=Id==Valley::Canopy && CanopyPaint ? CanopyPaint.Get() :
            ValleyPaint ? ValleyPaint.Get() : Paint.Get();
        auto* Layer=UMaterialInstanceDynamic::Create(Graph,this);
        ValleyLayers.Add(Layer);
        if(!Layer || Family[Id]<0) continue;
        const int32 First=Family[Id]*2;
        if(Studies.IsValidIndex(First+1))
        {
            Layer->SetTextureParameterValue(TEXT("Pigment"),Studies[First]);
            Layer->SetTextureParameterValue(TEXT("Relief"),Studies[First+1]);
        }
        Layer->SetScalarParameterValue(TEXT("Surface"),float(Id));
    }
}

void AWatchScene::ReportMaterials() const
{
    if(SkyFields)
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MATERIAL %s size=%dx%d mips=%d resident=%d format=%s"),
            *SkyFields->GetName(),SkyFields->GetSizeX(),SkyFields->GetSizeY(),SkyFields->GetNumMips(),SkyFields->GetNumResidentMips(),
            GPixelFormats[SkyFields->GetPixelFormat()].Name);
    if(CanopyField)
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MATERIAL %s size=%dx%d mips=%d resident=%d format=%s"),
            *CanopyField->GetName(),CanopyField->GetSizeX(),CanopyField->GetSizeY(),CanopyField->GetNumMips(),
            CanopyField->GetNumResidentMips(),GPixelFormats[CanopyField->GetPixelFormat()].Name);
    for(UTexture2D* Map:Studies)
    {
        if(!Map) { UE_LOG(LogTemp,Error,TEXT("LASTWATCH missing surface study")); continue; }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MATERIAL %s size=%dx%d mips=%d resident=%d format=%s"),
            *Map->GetName(),Map->GetSizeX(),Map->GetSizeY(),Map->GetNumMips(),Map->GetNumResidentMips(),
            GPixelFormats[Map->GetPixelFormat()].Name);
    }
}

void AWatchScene::SetSurface(UMaterialInstanceDynamic* Material,uint32 Pigment,bool bBright,bool bEquipment)
{
    const bool bWindow=Pigment==0xffe298 || Pigment==0xffc04f;
    enum : int32 { Clay, Boards, Steel, Cloth, Snow, Sand };
    int32 Family=Cloth;
    float Surface=0, Strength=.38f, Repeat=.74f, Metal=0, SkinRough=.83f;
    switch(Pigment)
    {
    case 0xd74518: case 0xf77321: case 0xffa548: case 0x542d30: case 0x231c28: case 0x953322:
    case 0xffedd1: case 0xe9b27f:
        Family=13; Surface=6; Strength=.78f; Repeat=1; SkinRough=.81f; break;
    // A thin matte glaze on human skin. The warm shadow differs by one
    // blue value from the bright metal rust assigned to salvaged gear.
    case 0xda9369: case 0xb96c4d: case 0xbe7753: case 0x964834: case 0x995b40: case 0x714237:
        Family=Clay; Surface=6; Strength=.071f; Repeat=.43f; SkinRough=.68f; break;
    // Moving skin uses local UVs so age lines stay fixed on the same
    // cheek during a turn. Both codes in a pair share an atlas.
    case 0x231c29: case 0xf4b34a:
    case 0x234456: case 0x2b6366: case 0x346d78: case 0x28747f: case 0x568d92: case 0xb1d3ca:
        Family=6; Surface=6; Strength=.14f; Repeat=1; SkinRough=.26f; break;
    case 0xd1b488: case 0xa4876f:
        Family=8; Surface=6; Strength=.88f; Repeat=1; SkinRough=.74f; break;
    case 0x989968: case 0x68704b:
        Family=9; Surface=6; Strength=.71f; Repeat=2; SkinRough=.48f; break;
    case 0x48303c: case 0x87413c:
        Family=10; Surface=6; Strength=.92f; Repeat=1; SkinRough=.63f; break;
    case 0x382d2d: case 0x58372e: case 0x92532f: case 0xc78648: case 0x807263:
    case 0x946d4b: case 0xc8a672: case 0x873f23: case 0xc5743a: case 0x81442c:
    case 0x5d3427: case 0x76472f: case 0x995335: case 0x955a39: case 0x663825:
        Family=Boards; Surface=1; Strength=.98f; Repeat=.67f; break;
    case 0xd1dce4: case 0xa6978d: case 0xaba4a0: case 0xb5aba5: case 0x83787a: case 0xb7cdd6:
    case 0xc8d5dd: case 0xe2edf2: case 0xa9cbd8:
        Family=Snow; Surface=2; Strength=.79f; break;
    case 0xeab266: case 0xcf8b54: case 0xcf8553: case 0xe0a46d: case 0xb46e46: case 0xba8c48: case 0xb7a458:
    case 0xf8dd9f: case 0xb99469: case 0xb99562: case 0xd5b986: case 0x9c7e58: case 0xbab56d: case 0x839854:
        Family=Sand; Surface=2; Strength=.8f; break;
    case 0x607444: case 0x85634e: case 0xa67d5b: case 0xb28f72: case 0x976e50: case 0x858b4d:
    case 0x5a6a3e: case 0x786d63: case 0xa1947e: case 0x637043: case 0x47454a:
        Family=Clay; Surface=2; Strength=.94f; break;
    case 0x263245: case 0x78888b: case 0x53636a: case 0x964833: case 0x151e25:
    case 0x303e48: case 0x536167: case 0x91a3a4: case 0xc0c6bb: case 0x376063: case 0x713e31:
    case 0xb5432d: case 0xdf7443: case 0xce8e43: case 0x203043: case 0x899cb0: case 0x101922:
    case 0x2b5d5c: case 0x926c49: case 0xd2a359: case 0xa26a32: case 0xe8af60:
        Family=Steel; Surface=4; Strength=.86f; Repeat=.53f; Metal=.52f; break;
    case 0x297aaf:
    case 0x26424c: case 0x28424c: case 0x3d575c: case 0x29434c: case 0x4b2b22:
    case 0x69402e: case 0x34211f: case 0x824934: case 0xb3a082: case 0x716858:
    case 0x9f6040: case 0x523225: case 0x694031: case 0x432822: case 0x7e4e34: case 0x532c23:
    case 0x775440: case 0x59382e: case 0x76412d: case 0x87503b: case 0x713c2c:
    case 0xb9a57e: case 0x72744f: case 0x8b5435: case 0x452821:
        Family=Cloth; Surface=5; Repeat=.49f; Strength=.82f;break;
    default:
        break;
    }
    if(bEquipment && !bBright)
    {
        // A single wrap on the glove puts the pad and heel on the same
        // grain. Tool marks brighten at the boundaries of each steel face.
        switch(Pigment)
        {
        case 0x34211f: case 0x4b2b22: case 0x532c23: case 0x69402e:
        case 0x824934: case 0x9f6040: case 0x452821:
            Family=11; Surface=6; Strength=.86f; SkinRough=.61f; Metal=0; Repeat=1.f; break;
        case 0x151e25: case 0x303e48: case 0x536167: case 0x91a3a4: case 0xc0c6bb:
            Family=12; Surface=4; Strength=.92f; SkinRough=.41f; Repeat=1.f;
            Metal=Pigment==0x91a3a4 || Pigment==0xc0c6bb ? .74f : .63f; break;
        default: break;
        }
    }
    if(Studies.IsValidIndex(Family*2+1))
    {
        Material->SetTextureParameterValue(TEXT("Pigment"),Studies[Family*2]);
        Material->SetTextureParameterValue(TEXT("Relief"),Studies[Family*2+1]);
    }
    FLinearColor Colour=FLinearColor::FromSRGBColor(FColor(uint8(Pigment>>16),uint8(Pigment>>8),uint8(Pigment)));
    if(!bBright) Colour=FMath::Lerp(Colour,Colour.Desaturate(.4f),.26f);
    Material->SetVectorParameterValue(TEXT("Color"),Colour);
    Material->SetScalarParameterValue(TEXT("Surface"),Surface);
    Material->SetScalarParameterValue(TEXT("Detail"),bBright ? .12f : Strength);
    Material->SetScalarParameterValue(TEXT("Metal"),bBright ? 0 : Metal);
    Material->SetScalarParameterValue(TEXT("Pitch"),Repeat);
    // Reserved enamel on the heart and its two orbit tracks.
    const float StrengthAtNight=Pigment==0xffebbf || Pigment==0xeaffff ? 5.6f :
        Pigment==0xff8c37 ? 3.2f : Pigment==0x60ffeb ? 2.12f : bWindow ? .73f : 1.04f;
    Material->SetScalarParameterValue(TEXT("Glow"),bBright ? StrengthAtNight : 0.f);
    Material->SetScalarParameterValue(TEXT("Roughness"),bBright ? .42f : Family==Steel ? .43f : SkinRough);
}
