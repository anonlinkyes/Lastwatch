// Reproducible, original model studies for Lastwatch. Baking is gated by an
// explicit editor-only flag and is never part of a normal build or playtest.
#include "CoreMinimal.h"
#include "../../SculptSurface.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace LastwatchWorkshop
{
struct FPoint
{
    FVector3f Position=FVector3f::ZeroVector;
    FVector3f Normal=FVector3f::UpVector;
    FVector3f Tangent=FVector3f::ForwardVector;
    FVector2f UV=FVector2f::ZeroVector;
    float Brightness=1.f;
    float Sign=1.f;
};

struct FStock
{
    FMeshDescription Description;
    FStaticMeshAttributes Attr;
    FPolygonGroupID Group;
    TMap<FIntVector,FVertexID> Joins;
    bool bSound=true;

    FStock() : Attr(Description)
    {
        Attr.Register();
        Attr.GetVertexInstanceUVs().SetNumChannels(1);
        Group=Description.CreatePolygonGroup();
        Attr.GetPolygonGroupMaterialSlotNames()[Group]=FName(TEXT("Surface"));
    }

    FVertexInstanceID Corner(const FPoint& P)
    {
        const auto& X=P.Position;
        FIntVector K(FMath::RoundToInt(X.X*1000),FMath::RoundToInt(X.Y*1000),FMath::RoundToInt(X.Z*1000));
        FVertexID V;
        if(auto* Key=Joins.Find(K)) V=*Key;
        else
        {
            V=Description.CreateVertex();
            Attr.GetVertexPositions()[V]=X;
            Joins.Add(K,V);
        }
        const auto Id=Description.CreateVertexInstance(V);
        const auto T=(P.Tangent-P.Normal*FVector3f::DotProduct(P.Tangent,P.Normal)).GetSafeNormal();
        const float B=P.Brightness;
        bSound &= !T.IsNearlyZero() && !P.Normal.ContainsNaN() && !X.ContainsNaN();
        Attr.GetVertexInstanceNormals()[Id]=P.Normal;
        Attr.GetVertexInstanceTangents()[Id]=T;
        Attr.GetVertexInstanceBinormalSigns()[Id]=P.Sign;
        Attr.GetVertexInstanceUVs().Set(Id,0,P.UV);
        Attr.GetVertexInstanceColors()[Id]=FVector4f(B,B,B,1.f);
        return Id;
    }

    void Face(const FPoint& A,const FPoint& B,const FPoint& C)
    {
        const auto Normal=FVector3f::CrossProduct(C.Position-A.Position,B.Position-A.Position);
        const float Dot=FVector3f::DotProduct(Normal,A.Normal+B.Normal+C.Normal);
        if(FMath::Abs(Dot)<.0001f) { bSound=false;return; }
        FVertexInstanceID Corners[]={Corner(A),Corner(B),Corner(C)};
        if(Dot<0.f) Swap(Corners[1],Corners[2]);
        Description.CreateTriangle(Group,Corners);
    }
    void Quad(const FPoint& A,const FPoint& B,const FPoint& C,const FPoint& D)
    {
        Face(A,B,C);
        Face(A,C,D);
    }

    void Fillet(const FVector3f& Radius)
    {
        // Tangent planes meet along the edge of the inner box. Shared
        // normals round the silhouette while the centre stays exactly flat.
        for(int32 Axis=0;Axis<3;++Axis)
        for(int32 Side:{-1,1})
        {
            const int32 U=(Axis+1)%3,V=(Axis+2)%3;
            FPoint Grid[4][4];
            for(int32 I=0;I<4;++I) for(int32 J=0;J<4;++J)
            {
                auto& P=Grid[I][J];
                FVector3f S=FVector3f::ZeroVector,D=FVector3f::ZeroVector;
                S[Axis]=D[Axis]=float(Side);
                S[U]=I<2 ? -1.f:1.f;
                S[V]=J<2 ? -1.f:1.f;
                if(I==0 || I==3) D[U]=S[U];
                if(J==0 || J==3) D[V]=S[V];
                const FVector3f Unit=D.GetSafeNormal();
                P.Position=((FVector3f::OneVector-Radius)*S+Unit*Radius)*50.f;
                // The gradient of an anisotropic corner follows its inverse axes.
                P.Normal=(Unit/Radius).GetSafeNormal();
                P.UV=FVector2f(.5f+P.Position[U]*.01f,.5f+P.Position[V]*.01f);
                P.Tangent=FVector3f::ZeroVector;
                P.Tangent[U]=1.f;
                P.Sign=float(Side);
                P.Brightness=D.SizeSquared()>1.01f?1.f:.937f;
            }
            for(int32 I=0;I<3;++I) for(int32 J=0;J<3;++J)
                Quad(Grid[I][J],Grid[I+1][J],Grid[I+1][J+1],Grid[I][J+1]);
        }
    }

    void Turn(int32 Sides)
    {
        // Rolled lips at both ends keep grazing highlights off the flat end
        // of a barrel. The seam repeats the UV, but shares a welded edge.
        constexpr float Height[]={-50,-49.2f,-47.8f,47.8f,49.2f,50};
        constexpr float Radius[]={46.4f,49.1f,50,50,49.1f,46.4f};
        constexpr float Incline[]={-90.f,-44.f,0,0,44.f,90.f};
        const auto Ring=[&](int32 I,int32 J)
        {
            float Sin,Cos,Sn,Cs;
            FMath::SinCos(&Sin,&Cos,(I%Sides)*UE_TWO_PI/Sides);
            FMath::SinCos(&Sn,&Cs,FMath::DegreesToRadians(Incline[J]));
            FPoint P;
            P.Position=FVector3f(Cos*Radius[J],Sin*Radius[J],Height[J]);
            P.Normal=FVector3f(Cos*Cs,Sin*Cs,Sn).GetSafeNormal();
            P.Tangent=FVector3f(-Sin,Cos,0);
            P.UV=FVector2f(float(I)/Sides,.5f+Height[J]*.01f);
            P.Brightness=(J==2 || J==3)?.924f:1.f;
            return P;
        };
        for(int32 I=0;I<Sides;++I)
        {
            for(int32 J=0;J<5;++J)
                Quad(Ring(I,J),Ring(I+1,J),Ring(I+1,J+1),Ring(I,J+1));
            for(int32 J:{0,5})
            {
                auto Cap=[&](FPoint P)
                {
                    P.UV=FVector2f(.5f+P.Position.X*.01f,.5f+P.Position.Y*.01f);
                    P.Normal=FVector3f(0.f,0.f,J==0?-1.f:1.f);
                    P.Sign=P.Normal.Z;
                    P.Tangent=FVector3f::ForwardVector;
                    return P;
                };
                FPoint Centre;
                Centre.Position.Z=Height[J];
                Face(Cap(Centre),Cap(Ring(I,J)),Cap(Ring(I+1,J)));
            }
        }
    }

    bool Store(const FString& Name,bool bUnit=true)
    {
        if(!bSound || Joins.Num()<8) return false;
        for(const FEdgeID Edge:Description.Edges().GetElementIDs())
            if(Description.GetEdgeConnectedTriangleIDs(Edge).Num()!=2)
            {
                UE_LOG(LogTemp,Error,TEXT("LASTWATCH WORKSHOP open edge %s"),*Name);
                return false;
            }

        const FString Path=TEXT("/Game/Art/Morning/")+Name;
        if(FPackageName::DoesPackageExist(Path))
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WORKSHOP kept existing asset %s"),*Name);
            return true;
        }
        UPackage* Package=CreatePackage(*Path);
        if(!Package) return false;
        UStaticMesh* Mesh=NewObject<UStaticMesh>(Package,FName(*Name),RF_Public|RF_Standalone);
        Mesh->SetNumSourceModels(1);
        Mesh->SetLightingGuid();
        Mesh->SetLightMapCoordinateIndex(0);
        Mesh->GetNaniteSettings().bEnabled=false;
        for(const auto Id:Description.PolygonGroups().GetElementIDs())
        {
            const auto Slot=Attr.GetPolygonGroupMaterialSlotNames()[Id];
            Mesh->GetStaticMaterials().Emplace(UMaterial::GetDefaultMaterial(MD_Surface),Slot,Slot);
        }
        auto& Settings=Mesh->GetSourceModel(0).BuildSettings;
        Settings.bRecomputeNormals=false;
        Settings.bRecomputeTangents=false;
        Settings.bGenerateLightmapUVs=false;
        Settings.bUseHighPrecisionTangentBasis=true;
        const int32 Triangles=Description.Triangles().Num(),Vertices=Description.Vertices().Num();
        Mesh->CreateMeshDescription(0,MoveTemp(Description));
        Mesh->CommitMeshDescription(0);
        TArray<FText> Errors;
        UStaticMesh::FBuildParameters Params;
        Params.bInSilent=true;
        Params.OutErrors=&Errors;
        Mesh->Build(Params);
        for(const FText& Error:Errors) UE_LOG(LogTemp,Warning,TEXT("Model %s %s"),*Name,*Error.ToString());
        const auto Bounds=Mesh->GetBounds();
        if(bUnit && (!Bounds.Origin.IsNearlyZero(.01) || !Bounds.BoxExtent.Equals(FVector(50.),.05)))
        {
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH WORKSHOP wrong bounds %s"),*Name);
            return false;
        }
        FAssetRegistryModule::AssetCreated(Mesh);
        Package->MarkPackageDirty();
        const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags=RF_Public | RF_Standalone;
        Args.SaveFlags=SAVE_NoError;
        const bool bSaved=UPackage::SavePackage(Package,Mesh,*File,Args);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH WORKSHOP %s verts=%d triangles=%d saved=%d"),
            *Name,Vertices,Triangles,bSaved);
        return bSaved;
    }
};

// Tools/BlenderWorkshop.py exports the evaluated bevels and split normals.
// This editor-only path shares the closed-edge validation of the original
// carvings. Keep separate parts unwelded where stitches touch the leather.
static bool BakeBlender(const FString& Name,float Scale)
{
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("Workshop")/(Name+TEXT(".mesh")))))
        return false;
    FStock Stock;
    TMap<FName,FPolygonGroupID> Slots;
    FPoint Points[3];
    int32 Corner=0;
    for(const FString& Row:Rows)
    {
        if(Row.StartsWith(TEXT("m ")))
        {
            if(Corner || Row.Len()!=8) return false;
            const FName Slot(*Row.Mid(2));
            if(!Slots.Contains(Slot))
            {
                const auto Id=Slots.IsEmpty()?Stock.Group:Stock.Description.CreatePolygonGroup();
                Slots.Add(Slot,Id);
                Stock.Attr.GetPolygonGroupMaterialSlotNames()[Id]=Slot;
            }
            Stock.Group=Slots.FindChecked(Slot);
            Stock.Joins.Reset();
            continue;
        }
        TArray<FString> Values;
        if(Slots.IsEmpty() || Row.ParseIntoArrayWS(Values)!=6) return false;
        auto Triple=[&](int32 I)
        {
            return FVector3f(FCString::Atof(*Values[I]),FCString::Atof(*Values[I+1]),FCString::Atof(*Values[I+2]));
        };
        auto& P=Points[Corner++];
        P.Position=Triple(0);
        P.Normal=Triple(3).GetSafeNormal();
        if(!P.Normal.IsNormalized() || P.Position.ContainsNaN()) return false;
        P.Tangent=FMath::Abs(P.Normal.X)>.78f?FVector3f::RightVector:FVector3f::ForwardVector;
        P.UV=FVector2f(P.Position.X*.59f+P.Position.Y,P.Position.Z+.37f*P.Position.X)*Scale;
        P.Brightness=.94f+.04f*P.Normal.Z;
        if(Corner==3)
        {
            Stock.Face(Points[0],Points[1],Points[2]);
            Corner=0;
        }
    }
    return !Corner && Stock.Description.Triangles().Num()>100 && Stock.Store(Name,false);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBlenderBake,"Lastwatch.Workshop.BakeBlender",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBlenderBake::RunTest(const FString&)
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("WatchBakeBlender"))) return true;
    TestTrue(TEXT("West bell"),LastwatchWorkshop::BakeBlender(TEXT("SM_WestBell"),.006f));
    TestTrue(TEXT("Mercy glove"),LastwatchWorkshop::BakeBlender(TEXT("SM_MercyGuard"),.11f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCarvingBake,"Lastwatch.Workshop.BakeShapes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCarvingBake::RunTest(const FString&)
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("WatchBakeShapes"))) return true;
    using namespace LastwatchWorkshop;
    const auto Block=[&](const TCHAR* Name,FVector3f Bevel)
    {
        FStock Stock;
        Stock.Fillet(Bevel);
        TestTrue(Name,Stock.Store(Name));
    };
    Block(TEXT("SM_Planed"),FVector3f(.037f));
    Block(TEXT("SM_Forged"),FVector3f(.131f));
    Block(TEXT("SM_Sewn"),FVector3f(.354f));
    Block(TEXT("SM_StaveX"),FVector3f(.015f,.135f,.135f));
    Block(TEXT("SM_StaveY"),FVector3f(.135f,.015f,.135f));
    Block(TEXT("SM_StaveZ"),FVector3f(.135f,.135f,.015f));
    Block(TEXT("SM_SheetX"),FVector3f(.258f,.026f,.026f));
    Block(TEXT("SM_SheetY"),FVector3f(.026f,.258f,.026f));
    Block(TEXT("SM_SheetZ"),FVector3f(.026f,.026f,.258f));
    FStock Lathe;
    Lathe.Turn(20);
    TestTrue(TEXT("Rolled edge profile"),Lathe.Store(TEXT("SM_Turned")));
    for(int Kind=Watch::Sculpt::Skull;Kind<Watch::Sculpt::LibraryEnd;++Kind)
    {
        Watch::Sculpt::FModel Surface;
        Surface.Build(Kind);
        FStock Detail;
        auto Node=[&](int Index)
        {
            FPoint Vertex;
            const auto& Mark=Surface.Nodes[Index];
            Vertex.Position=FVector3f(Mark.P*100.);
            Vertex.Normal=FVector3f(Mark.Normal);
            Vertex.Tangent=FVector3f(Mark.Tangent);
            Vertex.UV=Mark.UV;
            Vertex.Brightness=Mark.Value;
            return Vertex;
        };
        for(auto Tri:Surface.Triangles)
            Detail.Face(Node(Tri.X),Node(Tri.Y),Node(Tri.Z));
        const FString Label=Watch::Sculpt::Path(Kind);
        TestTrue(Label,Detail.Store(Label));
    }
    return true;
}
#endif
