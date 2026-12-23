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
    Add(SignPaint,&FLocalVertexFactory::StaticType,false);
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
        TEXT("GuardHair_CR"),TEXT("GuardHair_N"),
        TEXT("WeatheredSkin_CR"),TEXT("WeatheredSkin_N"),
        TEXT("Herringbone_CR"),TEXT("Herringbone_N"),
        TEXT("Limewash_CR"),TEXT("Limewash_N"),
        TEXT("FerryEnamel_CR"),TEXT("FerryEnamel_N"),
        TEXT("MercySigns_CR"),TEXT("MercySigns_N"),
        TEXT("CartTrack_CR"),TEXT("CartTrack_N"),
        TEXT("MercyPaper_CR"),TEXT("MercyPaper_N")
    };
    static_assert(UE_ARRAY_COUNT(Names)==PaperStudy+2);
    ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceAsset(TEXT("/Game/Art/Morning/M_LivingValleyDusk.M_LivingValleyDusk"));
    ValleyPaint=SurfaceAsset.Object;
    ConstructorHelpers::FObjectFinder<UMaterialInterface> Panels(TEXT("/Game/Art/Morning/M_Signpaint.M_Signpaint"));
    SignPaint=Panels.Object;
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
    constexpr int32 Family[] = {0,4,5,6,7,7,-1,19};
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
        // The cart track has its own maps, but it catches rain like shale.
        Layer->SetScalarParameterValue(TEXT("Surface"),Id==Valley::CartTrack?0.f:float(Id));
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
    enum : int32 { Clay, Boards, Steel, Cloth, Snow, Sand,
        Saddle=11, Flint=12, Pelt=13, Skin=14, Twill=15, Lime=16, Enamel=17 };
    int32 Family=Cloth;
    float Surface=0, Strength=.38f, Repeat=.74f, Metal=0, SkinRough=.83f;
    switch(Pigment)
    {
    case 0xd74518: case 0xf77321: case 0xffa548: case 0x542d30: case 0x231c28: case 0x953322:
    case 0xffedd1: case 0xe9b27f:
        Family=13; Surface=6; Strength=.78f; Repeat=1; SkinRough=.81f; break;
    // The physical UV scale on both the sleeves and faces is 16 cm.
    // Pores and hair follow the skin, even on the moving lip and brow.
    case 0xda9369: case 0xb96c4d: case 0xbe7753: case 0x964834: case 0x995b40: case 0x714237:
    case 0xb16b51: case 0xe09c7b: case 0xa14b45: case 0x92533c: case 0xcb805d: case 0x824238:
    case 0xa66449: case 0x70342f: case 0xa96045: case 0xd0886e: case 0x874139: case 0x8e503b:
    case 0xc97a60: case 0x8f4544: case 0xbc7b58: case 0x8f4f3d: case 0xc58468: case 0x8e4540:
    case 0x9c5c41: case 0x70382e: case 0xaf6b50: case 0x893b3f: case 0xa55d40: case 0xdb8a70: case 0x9e5346:
        Family=Skin; Surface=6; Strength=.74f; Repeat=1.f; SkinRough=.63f; break;
    case 0x40292a: case 0x84513c: case 0x472721: case 0x855638: case 0x2f2028: case 0x603636:
    case 0x4d515b: case 0xc4beb0: case 0x251f28: case 0x58403d: case 0x565461: case 0xd2c6ac:
    case 0x291e26: case 0x624144: case 0x844026: case 0xc87c45:
        Family=Pelt; Surface=6; Strength=.67f; Repeat=.8f; SkinRough=.79f; break;
    case 0xb73f2d: case 0x803726: case 0xeda23f: case 0x1d5e68: case 0x192f40: case 0xe49c38:
    case 0x737b48: case 0x573932: case 0xc34432: case 0xad6336: case 0x633d2d: case 0x213048:
    case 0x1c3447: case 0x224d59: case 0x31919a: case 0x1b6872: case 0x204159: case 0xe8ad46:
    case 0xc94732: case 0x942f29: case 0xf6dcab: case 0x67734a: case 0x343e39: case 0x78432f:
    case 0x2c4853: case 0x243a44: case 0x42636b: case 0x678081:
        Family=Twill; Surface=5; Strength=.88f; Repeat=.41f; SkinRough=.86f; break;
    // KeepersDress tools share the character's physical UV scale.
    case 0x516674: case 0xa4adb0: case 0xb36a3e:
        Family=Flint; Surface=4; Strength=.76f; Repeat=.8f; Metal=.68f; SkinRough=.4f; break;
    case 0x8e4e31: case 0xcc9053:
        Family=Boards; Surface=1; Strength=.71f; Repeat=.77f; SkinRough=.69f; break;
    case 0x603927: case 0x422725:
        Family=Saddle; Surface=6; Strength=.84f; Repeat=.84f; SkinRough=.62f; break;
    case 0xb3392f: case 0xf4e3c9: case 0x203449: case 0xaf302c: case 0xf8dfb9: case 0x286674:
        Family=Twill; Surface=5; Strength=.85f; Repeat=.43f; SkinRough=.83f; break;
    case 0x183b62: case 0x257dbc: case 0xe0edda: case 0x336e8f:
        Family=Enamel; Surface=4; Strength=.66f; Metal=.12f; Repeat=.88f; SkinRough=.42f; break;
    case 0xb46240: case 0xeac690: case 0x287372: case 0x304f73:
        Family=Enamel; Surface=6; Strength=.57f; Repeat=.72f; SkinRough=.4f; break;
    case 0x517b72: case 0x627f86: case 0x629396: case 0xabc4ae: case 0x315963:
        Family=9; Surface=6; Strength=.73f; Repeat=.84f; SkinRough=.37f; break;
    case 0xd0ae82: case 0xc78863: case 0x97a58c: case 0xd1be97: case 0x8c9c99:
        Family=Lime; Surface=1; Strength=.95f; Repeat=1.18f; SkinRough=.81f; break;
    case 0x9e4434: case 0x236163: case 0xb37936: case 0x465963: case 0x4e7263:
        Family=Enamel; Surface=1; Strength=.96f; Metal=.19f; Repeat=1.43f; break;
    // Moving skin uses local UVs so age lines stay fixed on the same
    // cheek during a turn. Both codes in a pair share an atlas.
    case 0xf4b349: case 0x6ee6cf: case 0xbd635d:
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
        case 0x754431: case 0x583326: case 0x3c2521: case 0x492c26: case 0x62392b: case 0x9c6444:
        case 0x432822:
            Family=Saddle; Surface=6; Strength=.96f; SkinRough=.58f; Metal=0; Repeat=.94f; break;
        case 0xc0a77a: case 0xb5834a: case 0xd3a365: case 0x435053:
        case 0x926c49: case 0xe8af60:
            Family=Flint; Surface=4; Strength=.79f; SkinRough=.37f; Metal=.72f; Repeat=.81f; break;
        case 0x376063: case 0x713e31: case 0xb5432d: case 0xdf7443:
            Family=Enamel; Surface=4; Strength=.94f; SkinRough=.47f; Metal=.23f; Repeat=.75f; break;
        case 0x716858: case 0xb3a082: case 0xe6ddbb:
            Family=Twill; Surface=5; Strength=.94f; SkinRough=.83f; Repeat=.45f; break;
        case 0x151e25: case 0x303e48: case 0x536167: case 0x91a3a4: case 0xc0c6bb:
            Family=Flint; Surface=4; Strength=.92f; SkinRough=.41f; Repeat=.91f;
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
