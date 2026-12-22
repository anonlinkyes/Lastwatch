// Import the original workshop scene into native Unreal assets. No file reader
// or authoring dependencies are needed in the packaged game.
#include "CoreMinimal.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetCompilingManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "SkeletalMeshAttributes.h"
#include "StaticMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace WatchBake
{
template<class T>
T* Asset(const FString& Name)
{
    const FString Path=TEXT("/Game/Art/Foundry/")+Name;
    UPackage* Pkg=CreatePackage(*Path);
    return NewObject<T>(Pkg,*Name,RF_Public|RF_Standalone|RF_Transactional);
}

bool Save(UObject* Obj)
{
    FAssetCompilingManager::Get().FinishAllCompilation();
    UPackage* Package=Obj->GetOutermost();
    const FString Filename=FPackageName::LongPackageNameToFilename(Package->GetName(),FPackageName::GetAssetPackageExtension());
    FAssetRegistryModule::AssetCreated(Obj);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const bool Ok=UPackage::SavePackage(Package,Obj,*Filename,Args);
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH FOUNDRY %s saved=%d"),*Obj->GetName(),Ok);
    return Ok;
}

struct FSource
{
    TArray<uint8> Bytes;
    TUniquePtr<FMemoryReader> File;
    TArray<FName> Names;
    TArray<int32> Parents;
    TArray<FTransform> Rest;
    template<class T>
    T Read()
    {
        T Out{};
        File->Serialize(&Out,sizeof(T));
        return Out;
    }
    FString Name()
    {
        uint8 Count=Read<uint8>();
        ANSICHAR NameText[256]={};
        File->Serialize(NameText,Count);
        return FString(ANSI_TO_TCHAR(NameText));
    }
    FTransform Pose()
    {
        float A[10]={};
        File->Serialize(A,sizeof A);
        return FTransform(FQuat(A[3],A[4],A[5],A[6]).GetNormalized(),
            FVector(A[0],A[1],A[2]),FVector(A[7],A[8],A[9]));
    }
    bool Open(FString Filename)
    {
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectSavedDir()/TEXT("Foundry")/Filename)))return false;
        File=MakeUnique<FMemoryReader>(Bytes);
        if(Read<uint32>()!=0x3230574c)return false;
        const int32 Count=Read<int32>();
        if(Count<0 || Count>128)return false;
        for(int32 I=0;I<Count;++I)
        {
            Names.Emplace(*Name());
            Parents.Add(Read<int32>());
            Rest.Add(Pose());
            if(Parents[I]>=I || Parents[I]<(I ? 0 : -1) || Names[I].IsNone() || !Rest[I].IsValid())return false;
        }
        return !File->IsError();
    }
    bool Done()const {return !File->IsError() && File->Tell()==File->TotalSize();}
};

struct FWorkshop
{
    USkeleton* Skeleton=nullptr;
    USkeletalMesh* Arms=nullptr;
    UMaterial* Leather=nullptr;
    bool Prepare()
    {
        const auto Master=LoadObject<UMaterial>(nullptr,TEXT("/Game/Art/Morning/M_FrontierMorning.M_FrontierMorning"));
        if(!Master)return false;
        Leather=DuplicateObject<UMaterial>(Master,CreatePackage(TEXT("/Game/Art/Foundry/M_Oilcloth")),TEXT("M_Oilcloth"));
        Leather->SetFlags(RF_Public|RF_Standalone);
        Leather->SetMaterialUsage(MATUSAGE_SkeletalMesh);
        Leather->PostEditChange();
        return Save(Leather);
    }
    bool Model(FString Id)
    {
        FSource S;
        if(!S.Open(Id+TEXT(".lwmesh")))return false;
        const bool Skin=!S.Names.IsEmpty();
        const int32 Materials=S.Read<int32>(),Points=S.Read<int32>(),Faces=S.Read<int32>();
        if(Materials<=0 || Materials>128 || Points<3 || Points>250000 || Faces<=0 || Faces>500000)return false;
        FMeshDescription D;
        FSkeletalMeshAttributes Bones(D);
        FStaticMeshAttributes Flat(D);
        FStaticMeshAttributes& A=Skin ? static_cast<FStaticMeshAttributes&>(Bones) : Flat;
        if(Skin)Bones.Register();else Flat.Register();
        A.GetVertexInstanceUVs().SetNumChannels(1);
        D.ReserveNewVertices(Points);
        D.ReserveNewVertexInstances(Faces*3);
        D.ReserveNewTriangles(Faces);
        TArray<FName> Slots;
        for(int32 I=0;I<Materials;++I)
        {
            Slots.Emplace(*S.Name());
            A.GetPolygonGroupMaterialSlotNames()[D.CreatePolygonGroup()]=Slots.Last();
        }
        FReferenceSkeleton Ref;
        if(Skin)
        {
            Skeleton=Asset<USkeleton>(TEXT("S_Mercy"));
            FReferenceSkeletonModifier Edit(Ref,Skeleton);
            for(int32 I=0;I<S.Names.Num();++I)
            {
                Edit.Add(FMeshBoneInfo(S.Names[I],S.Names[I].ToString(),S.Parents[I]),S.Rest[I]);
                auto B=Bones.CreateBone();
                Bones.GetBoneNames()[B]=S.Names[I];
                Bones.GetBoneParentIndices()[B]=S.Parents[I];
                Bones.GetBonePoses()[B]=S.Rest[I];
            }
        }
        TArray<float> AO;
        for(int32 I=0;I<Points;++I)
        {
            const auto V=D.CreateVertex();
            const auto P=S.Read<FVector3f>();
            if(P.ContainsNaN())return false;
            A.GetVertexPositions()[V]=P;
            AO.Add(S.Read<float>());
            const int32 N=S.Read<uint8>();
            if((N>0)!=Skin || N>4)return false;
            if(Skin)
            {
                TArray<UE::AnimationCore::FBoneWeight,TInlineAllocator<4>> Weights;
                for(int32 J=0;J<N;++J)
                {
                    uint8 Index=S.Read<uint8>();
                    const float Weight=S.Read<float>();
                    if(Index>=S.Names.Num() || !(Weight>0 && Weight<=1.001f))return false;
                    Weights.Emplace(Index,Weight);
                }
                Bones.GetVertexSkinWeights().Set(V,MakeArrayView(Weights));
            }
        }
        for(int32 F=0;F<Faces;++F)
        {
            const int32 Slot=S.Read<uint8>();
            if(!Slots.IsValidIndex(Slot))return false;
            FVertexInstanceID Corners[3];
            for(auto& C:Corners)
            {
                const int32 V=S.Read<int32>();
                const FVector3f N=S.Read<FVector3f>();
                const FVector2f UV=S.Read<FVector2f>();
                if(!AO.IsValidIndex(V) || !N.IsNormalized() || UV.ContainsNaN())return false;
                C=D.CreateVertexInstance(FVertexID(V));
                A.GetVertexInstanceNormals()[C]=N;
                A.GetVertexInstanceUVs().Set(C,0,UV);
                A.GetVertexInstanceColors()[C]=FVector4f(AO[V],AO[V],AO[V],1.f);
            }
            D.CreateTriangle(FPolygonGroupID(Slot),Corners);
        }
        if(!S.Done())return false;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH FOUNDRY %s vertices=%d tris=%d slots=%d bones=%d"),*Id,Points,Faces,Materials,S.Names.Num());
        if(Skin)
        {
            Arms=Asset<USkeletalMesh>(TEXT("SK_Mercy"));
            TArray<FSkeletalMaterial> Mats;
            for(auto Slot:Slots)Mats.Emplace(Leather,Slot,Slot);
            const FMeshDescription* Levels[]={&D};
            FStaticToSkeletalMeshConverter::FInitializationParams Params;
            Params.Materials=Mats;
            Arms->SetHasVertexColors(true);
            if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Arms,Levels,Ref,Params))return false;
            FAssetCompilingManager::Get().FinishAllCompilation();
            Arms->SetSkeleton(Skeleton);
            if(!Skeleton->MergeAllBonesToBoneTree(Arms,false))return false;
            Skeleton->SetBoneTranslationRetargetingMode(0,EBoneTranslationRetargetingMode::Animation,true);
            Skeleton->SetPreviewMesh(Arms);
            return Save(Skeleton) && Save(Arms);
        }
        auto* Model=Asset<UStaticMesh>(TEXT("SM_Mercy")+Id);
        Model->SetNumSourceModels(1);
        Model->SetLightingGuid();
        Model->SetLightMapCoordinateIndex(0);
        Model->GetNaniteSettings().bEnabled=false;
        for(auto Slot:Slots)Model->GetStaticMaterials().Emplace(UMaterial::GetDefaultMaterial(MD_Surface),Slot,Slot);
        auto& Setup=Model->GetSourceModel(0).BuildSettings;
        Setup.bRecomputeNormals=false;
        Setup.bRecomputeTangents=true;
        Setup.bGenerateLightmapUVs=false;
        Setup.bUseHighPrecisionTangentBasis=true;
        Model->CreateMeshDescription(0,MoveTemp(D));
        Model->CommitMeshDescription(0);
        Model->Build(true);
        return Save(Model);
    }
    bool Clip(FString Name,int32 Rate)
    {
        FSource S;
        if(!Skeleton || !S.Open(Name+TEXT(".lwpose")) || S.Names.Num()!=Arms->GetRefSkeleton().GetNum())return false;
        const int32 Frames=S.Read<int32>();
        if(Frames<2 || Frames>1000)return false;
        TArray<FTransform> Keys;
        for(int32 I=0;I<Frames*S.Names.Num();++I)
        {
            if(!Keys.Add_GetRef(S.Pose()).IsValid())return false;
        }
        if(!S.Done())return false;
        UAnimSequence* Anim=Asset<UAnimSequence>(TEXT("A_Mercy")+Name);
        Anim->SetSkeleton(Skeleton);
        Anim->SetPreviewMesh(Arms);
        auto& Controller=Anim->GetController();
        Controller.OpenBracket(FText::FromString(TEXT("Sample Blender action")),false);
        Controller.InitializeModel();
        Controller.SetFrameRate(FFrameRate(Rate,1),false);
        Controller.SetNumberOfFrames(FFrameNumber(Frames-1),false);
        bool Ok=true;
        for(int32 I=0;I<S.Names.Num();++I)
        {
            const FName Track=S.Names[I];
            TArray<FVector3f> P,Scale;
            TArray<FQuat4f> Q;
            for(int32 J=0;J<Frames;++J)
            {
                const auto& T=Keys[I+J*S.Names.Num()];
                P.Add(FVector3f(T.GetTranslation()));
                Q.Add(FQuat4f(T.GetRotation()));
                Scale.Add(FVector3f(T.GetScale3D()));
            }
            Ok&=Controller.AddBoneCurve(Track,false);
            Ok&=Controller.SetBoneTrackKeys(Track,P,Q,Scale,false);
        }
        Controller.NotifyPopulated();
        Controller.CloseBracket(false);
        return Ok && Save(Anim);
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoundryBake,"Lastwatch.Foundry.Bake",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchFoundryBake::RunTest(const FString&)
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("WatchFoundry")))return true;
    WatchBake::FWorkshop W;
    if(!TestTrue(TEXT("Skeletal material"),W.Prepare()))return false;
    for(const TCHAR* Id:{TEXT("Arms"),TEXT("Body"),TEXT("Pack"),TEXT("Bolt"),TEXT("Loop"),TEXT("Trigger")})
        if(!TestTrue(Id,W.Model(Id)))return false;
    for(const TCHAR* Id:{TEXT("Rest"),TEXT("Reload"),TEXT("Fire"),TEXT("Sprint"),TEXT("Aim"),TEXT("Inspect"),TEXT("Cast"),TEXT("Draw")})
        if(!TestTrue(Id,W.Clip(Id,120)))return false;
    return true;
}
#endif
