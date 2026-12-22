#include "LandscapeMesh.h"
#include "Forest.h"
#include "RoadArt.h"
#include "LandscapeRegions.h"
#include "VergeFlora.h"
#include "TownGround.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"

namespace Valley
{
void FCanvasMesh::Face(const FVector& A, FVector B, FVector C, uint32 Rgb,
                       const FVector& Outward, float Brightness)
{
    FVector N = FVector::CrossProduct(C-A,B-A);
    if (N.IsNearlyZero(1.e-9)) return;
    if (FVector::DotProduct(N, Outward) < 0)
    {
        Swap(B,C);
        N *= -1;
    }
    N.Normalize(1.e-15);
    FLinearColor Paint = FLinearColor::FromSRGBColor(FColor(uint8(Rgb >> 16),uint8(Rgb >> 8),uint8(Rgb))) * Brightness;
    Paint.A = 1.f;
    Swatches.Add(Rgb);
    for (FVector Point : { A, B, C })
    {
        Indices.Add(Positions.Add(Point*100.0));
        Normals.Add(N);
        Colors.Add(Paint);
        UV.Add(FVector2D(Point.X+.41*Point.Z, Point.Y+.19*Point.Z));
    }
}

enum class ESection : uint8 { Ridge, Verge, Orchard };

// Work from the original paint swatch, never from the final lit colour.
// This keeps the two halves of a quad together on a slope or under snow.
static ELayer Cover(uint32 Rgb,ESection Section)
{
    if(Rgb==Watch::TownGround::ClayMark) return CartTrack;
    if (Rgb&Leaves::Mask) return Canopy;
    if (Rgb&VergeFlora::Rooted) return Foliage;
    if(Section==ESection::Orchard)
    {
        switch(Rgb)
        {
        case 0x67402f: case 0x51312a: case 0xd6bd94: case 0x67412d:
        case 0x533631: case 0x644328: case 0x523932: case 0x493830:
        case 0xb6ad99: case 0x544a4a: case 0x806e62: case 0x512f27:
        case 0x5c392d: case 0x6d432e: case 0x56372c: case 0x916541:
        case 0x73462e: case 0xc79258: case 0x6e503f: case 0x88664c:
        case 0x76513e: case 0x70503c: case 0x69412e: case 0x986741:
        case 0x30232a: case 0x422d2c:
            return Bark;
        default: return Foliage;
        }
    }
    switch(Rgb)
    {
    case 0x68b6a9: case 0x9edcc1: case 0x50caba: case 0x24ada9:
    case 0x1a929e: case 0x137490: case 0x145d80: case 0x174568:
    case 0xacedd9: case 0xe9fff0: case 0x89dbd2: case 0xabefe3:
    case 0x90ded4: case 0x275377: case 0x489b96: case 0x9ee5da: case 0x106578:
        return Tide;
    case 0xe1edf5: case 0xc4d6e7: case 0xc3d7e6: case 0xd1dce4:
    case 0xa6978d: case 0x83787a: case 0xaba4a0: case 0xc6c5c3: case 0xabc3d8:
    case 0xd0e1ea: case 0xe1eefc: case 0x91a9ba:
        return Drift;
    case 0xe6ad61: case 0xffebbc: case 0xe3a25b: case 0xf7c575:
    case 0xe6af62: case 0xf5dda8: case 0xefcd88: case 0xffe4a4:
    case 0xcf8b54: case 0xb46e46: case 0xcf8553: case 0xe4995a: case 0xeab266:
    case 0xd78948: case 0xf1b16e: case 0xe9ab68: case 0xf7bb80:
    case 0xb99469: case 0x9c7e58: case 0xb99562: case 0xdab677: case 0xf8dd9f:
    case 0xbe9e69:
        return Dune;
    case 0x608247: case 0x809241: case 0xa3ad50: case 0x76934f: case 0x426638:
    case 0xa9bc64: case 0xd0bd64: case 0xffcf5d: case 0xf88c61: case 0xffedde:
    case 0xafa1e0: case 0x689247: case 0x366538: case 0x6e814b: case 0x66644f:
    case 0x87a83d: case 0x9da65b: case 0xccdded: case 0x47813c:
    case 0xd02b32: case 0xe64422: case 0xffbf3d:
        return Foliage;
    default:
        return Shale;
    }
}

// Workers own only geometry. A page limits the cost of a single scene proxy
// creation, even for a half-million vertices of canopy in one material.
struct FPage
{
    FProcMeshSection Mesh;
    ESection Group;
    ELayer Layer;
};
constexpr int32 PageTriangles=12288;
using FPages=TArray<FPage>;

static void Prepare(FPages& Pages,const FCanvasMesh& Data,ESection Section)
{
    if(Data.Positions.IsEmpty() || !ensure(Data.Swatches.Num()*3==Data.Positions.Num())) return;

    // Group the triangles by surface once when loading the seed. A water
    // pixel therefore samples only water, regardless of the other biomes.
    TArray<int32> Triangles[LayerCount];
    for(int32 I=0;I<Data.Swatches.Num();++I)
        Triangles[Cover(Data.Swatches[I],Section)].Add(I*3);

    for(int32 Layer=0;Layer<LayerCount;++Layer)
    {
        if(Triangles[Layer].IsEmpty()) continue;
        const int32 Count=Triangles[Layer].Num();
        const int32 PageCount=FMath::DivideAndRoundUp(Count,PageTriangles);
        const int32 Base=Pages.AddDefaulted(PageCount);
        // Keep the generator's random streams and draw order deterministic.
        // Each task reads immutable faces and owns one preassigned page.
        ParallelFor(PageCount,[&](int32 Index)
        {
            auto& Page=Pages[Base+Index];
            Page.Layer=ELayer(Layer);
            Page.Group=Section;
            auto* Output=&Page.Mesh;
            const int32 Offset=Index*PageTriangles;
            const int32 End=FMath::Min(Offset+PageTriangles,Count);
            Output->ProcVertexBuffer.Reserve(3*(End-Offset));
            Output->ProcIndexBuffer.Reserve(3*(End-Offset));
            for(int32 Tri=Offset;Tri<End;++Tri)
            {
                const int32 First=Triangles[Layer][Tri];
                const FVector Normal=Data.Normals[First];
                const bool Herb=(Data.Swatches[First/3]&VergeFlora::Rooted)!=0;
                // On a steep face planar ground UVs become near-parallel,
                // pulling every chip into a tall pale stripe. Project the
                // ridge rock from the most face-on axis of the actual triangle.
                const bool Cliff=Section==ESection::Ridge && (Layer==Shale || Layer==Drift || Layer==Dune);
                int32 AxisIndex=2;
                bool Reverse=false;
                if (Cliff)
                {
                    const FVector Winding=FVector::CrossProduct(Data.Positions[First+2]-Data.Positions[First],
                        Data.Positions[First+1]-Data.Positions[First]);
                    const FVector Plane=Winding.GetAbs();
                    if (Plane.X>Plane.Z || Plane.Y>Plane.Z) AxisIndex=Plane.X>Plane.Y ? 0 : 1;
                    Reverse=AxisIndex==0 ? Winding.X<0 : AxisIndex==1 ? Winding.Y>0 : Winding.Z<0;
                }
                FVector Along=Layer==Bark ? FVector(Normal.Y,-Normal.X,0.) :
                    FVector::ForwardVector-Normal*Normal.X;
                if(!Along.Normalize()) Along=(FVector::RightVector-Normal*Normal.Y).GetSafeNormal();
                if(Along.IsNearlyZero()) Along=FVector::ForwardVector;
                for(int32 I=First;I<First+3;++I)
                {
                    const FVector Point=Data.Positions[I]*.01;
                    Output->ProcIndexBuffer.Add(Output->ProcVertexBuffer.Num());
                    auto& Vertex=Output->ProcVertexBuffer.AddDefaulted_GetRef();
                    Vertex.Position=Data.Positions[I];
                    Output->SectionLocalBox+=Vertex.Position;
                    const FVector Corner=Data.Normals[I];
                    Vertex.Normal=Corner;
                    Vertex.Color=Data.Colors[I].ToFColor(false);
                    if (Cliff)
                    {
                        // The tangent follows a contour of constant texture V.
                        // This keeps the normal map in register on the faces
                        // where the winding is opposite the projection.
                        const FVector Row=AxisIndex==2 ? FVector::RightVector : FVector::UpVector;
                        const FVector Column=AxisIndex==0 ? FVector::RightVector : FVector::ForwardVector;
                        FVector Axis=FVector::CrossProduct(Row*.34-Column*.042,Corner);
                        if (!Axis.Normalize()) Axis=Along;
                        Vertex.Tangent=FProcMeshTangent(Reverse ? -Axis : Axis,Reverse);
                    }
                    else if (Corner!=Normal)
                    {
                        FVector Axis=Along-Corner*FVector::DotProduct(Corner,Along);
                        if (!Axis.Normalize())
                            Axis=FVector::CrossProduct(Corner,FMath::Abs(Corner.Z)<.87 ?
                                FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
                        Vertex.Tangent=FProcMeshTangent(Axis,false);
                    }
                    else Vertex.Tangent=FProcMeshTangent(Along,Layer==Bark);
                    const bool Tree=Section==ESection::Orchard;
                    // The cutout atlas occupies UV0. UV1.y restores the wood
                    // wind phase so a tree still moves as one at its forks.
                    // For ground fans the tile-local V is a root-to-tip ramp.
                    const bool Card=Layer==Canopy;
                    const double Lean=Tree ? FMath::Clamp((Point.Z-.15)*.186,0.,1.52) :
                        Card ? Leaves::bendWeight(Data.UV[I]) : Herb ? Data.UV[I].Y :
                        FMath::Clamp((Point.Z-.013)*1.25,0.,.43);
                    const double Depth=Card ? (Tree ? Point.X*.69+Point.Y*.71 : Point.X) :
                        FMath::Clamp((-Point.Z-.30)*.8,0.,1.);
                    Vertex.UV1=FVector2D(Lean,Depth);
                    if (Card) Vertex.UV0=Data.UV[I];
                    else if (Cliff)
                    {
                        const double U=AxisIndex==0 ? Point.Y : Point.X;
                        const double V=AxisIndex==2 ? Point.Y : Point.Z;
                        Vertex.UV0=FVector2D(.34*U+.042*V,.34*V-.042*U);
                    }
                    else Vertex.UV0=VergeFlora::surfaceUV(ELayer(Layer),Tree,Point,Data.UV[I]);
                }
            }
        },EParallelForFlags::BackgroundPriority);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SURFACE group=%d layer=%d triangles=%d"),
            int32(Section),Layer,Triangles[Layer].Num());
    }
}

static void Stone(FCanvasMesh& Mesh, const FVector& Center, float Width, float Length,
                  float Height, uint32 Shade, float Angle)
{
    // A broken ring forms the chamfer. Keep the lip dark so adjacent
    // stones are readable even under the diffuse light of the night sky.
    const double Cos = FMath::Cos(Angle), Sin = FMath::Sin(Angle);
    FVector Lower[7], Upper[7];
    const float Light = Mesh.Span(.76f,1.23f);
    for (int I=0; I<7; ++I)
    {
        const double T = I*UE_TWO_PI/7.0 + Mesh.Span(-.15f,.15f);
        const double U = FMath::Cos(T) * Width * Mesh.Span(.83f,1.12f);
        const double V = FMath::Sin(T) * Length * Mesh.Span(.83f,1.12f);
        const FVector Radial(Cos*U-Sin*V,Sin*U+Cos*V,0);
        Lower[I] = Center + Radial - FVector(0,0,.027);
        Upper[I] = Center + Radial*Mesh.Span(.62f,.89f) + FVector(0,0,Height*Mesh.Span(.72f,.94f));
    }
    for (int I=0; I<7; ++I)
    {
        const int K=(I+1)%7;
        Mesh.Quad(Lower[I],Lower[K],Upper[K],Upper[I],Shade,Lower[I]-Center+FVector(0,0,.3),.69f*Light);
        Mesh.Face(Upper[I],Upper[K],Center+FVector(0,0,Height),Shade,FVector::UpVector,Light);
    }
}

static void VillageFloor(FCanvasMesh& Mesh,uint32 Seed)
{
    const auto Sites=Watch::Wild::layout(Seed);
    auto Meadow=[&](const FVector& Base,float Scale,bool Bloom)
    {
        if (!VergeFlora::room(Sites,Base)) return;
        const float Density=VergeFlora::warmth(Base);
        const float H=Mesh.Span(.115f,.235f)*Scale*(.97f+.18f*Density);
        const bool Full=FMath::Abs(Base.Y)>8.4 && Mesh.Span(0,1)<.5f;
        VergeFlora::patch(Mesh,Mesh.Random,Base,H,Watch::Regions::Autumn,Bloom,Full);
    };
    // The road fans into three lanes. Lay irregular courses at the edges,
    // leaving compacted dirt, shallow wheel tracks and patches of paving.
    constexpr uint32 Paving[] = {0x987662,0x877467,0xb48f75,0x997766,0xad8d79,0x826e66};
    for (int Lane=-1; Lane<=1; ++Lane)
    {
        const double Start=Lane==0 ? 2.8 : 7.3;
        for (int Side : {-1,1})
        {
            for (double X=Start; X<37; X+=Mesh.Span(.31f,.55f))
            {
                const auto Bed=Watch::WagonRoad::course(Seed,float(X),Lane);
                const double Y=Bed.at(Side*1.94f)+.13*FMath::Sin(X*1.6)+Mesh.Span(-.15f,.15f);
                const bool Eroded=Seed && FMath::Sin(.83*X+Lane+Side*1.13)+.57*FMath::Cos(2.34*X+Side)>.35;
                if(!Eroded)
                    Stone(Mesh,FVector(X,Y,.014),Mesh.Span(.18f,.30f),Mesh.Span(.1f,.18f),
                        Mesh.Span(.038f,.102f),Paving[Mesh.Random.RandRange(0,5)],Mesh.Span(-.27f,.27f));
                if (Mesh.Span(0,1)<.83f)
                    Meadow(FVector(X,Y+Side*Mesh.Span(.06f,.45f),-.009),.78f,Mesh.Span(0,1)<.16f);
            }
            // Tracks fade and drift with the path. Dropped leaves gather in the margins.
            for (int I=0; I<195; ++I)
            {
                const float X=Mesh.Span(float(Start),34.f);
                const FVector Spot(X,Watch::WagonRoad::course(Seed,X,Lane).at(Side*Mesh.Span(.18f,2.0f)),Mesh.Span(.034f,.042f));
                const FVector R(Mesh.Span(.021f,.123f),Mesh.Span(-.044f,.044f),.002);
                const FVector W(-R.Y*.52,R.X*.52,.001);
                const bool Leaf=I%4==0;
                const uint32 Hue=Leaf ? ((I%3)==0 ? 0xcb5431 : 0xe49534) : (I%2==0 ? 0x92674c : 0xbd8b60);
                Mesh.Quad(Spot-R,Spot+W,Spot+R,Spot-W,Hue,FVector::UpVector,Mesh.Span(.79f,1.2f));
                if (Leaf) Mesh.Face(Spot-R,Spot+W,Spot+FVector(0,0,.018),0xffbe50);
            }
        }
        for (int Row=0; Row<87; ++Row)
        {
            const float X=float(Start)+Row*.36f;
            for (int Column=-4; Column<=4; ++Column)
            {
                const float Y=Column*.38f + Mesh.Span(-.06f,.06f);
                const double Pattern=.19*FMath::Cos(Y*4+X*1.5) + .44*FMath::Sin(X*1.76+Y);
                const bool NearGate=FMath::Abs(X-10)<1.42f || FMath::Abs(X-31)<1.22f;
                if (!NearGate && Mesh.Span(0,1) > Pattern + .17) continue;
                const FVector P(X+Mesh.Span(-.08f,.08f),Watch::WagonRoad::course(Seed,X,Lane).at(Y),.016);
                Stone(Mesh,P,Mesh.Span(.16f,.238f),Mesh.Span(.16f,.24f),Mesh.Span(.019f,.048f),
                      Paving[Mesh.Random.RandRange(0,5)],Mesh.Span(-.42f,.42f));
            }
        }
    }
    for (int Side : {-1,1})
    {
        for (int I=0; I<545; ++I)
        {
            const bool Edge=I<310;
            const float X=Mesh.Span(Edge ? -5.f : 8.9f,35.f);
            const float Y=Side*(Edge ? Mesh.Span(8.1f,11.43f) : Mesh.Span(2.27f,3.73f));
            Meadow(FVector(X,Y,-.009),Edge ? 1.17f : .91f,Mesh.Span(0,1)<.172f);
        }
        for (int I=0; I<95; ++I)
        {
            const double X=Mesh.Span(-5.f,37.f);
            Stone(Mesh,FVector(X,Side*Mesh.Span(10.48f,11.39f),-.041),Mesh.Span(.18f,.51f),
                Mesh.Span(.1f,.37f),Mesh.Span(.08f,.39f),0x677167,Mesh.Span(0,6));
        }
    }
}

static FPages Generate(uint32 Seed,bool Journey)
{
    FCanvasMesh Ridges,Verge,Pines;
    // Size for the usual valley, without imposing a cap on denser seeds.
    const auto Reserve=[](FCanvasMesh& Mesh,int32 Faces)
    {
        Mesh.Positions.Reserve(Faces*3);
        Mesh.Normals.Reserve(Faces*3);
        Mesh.Colors.Reserve(Faces*3);
        Mesh.Indices.Reserve(Faces*3);
        Mesh.UV.Reserve(Faces*3);
        Mesh.Swatches.Reserve(Faces);
    };
    Reserve(Ridges,40000);
    Reserve(Verge,Journey ? 176000 : 90000);
    Reserve(Pines,Journey ? 280000 : 145000);
    Verge.Random.Initialize(Seed ? int32(Seed):970015);
    if(Watch::Regions::biome(Seed)==Watch::Regions::Autumn)
    {
        VillageFloor(Verge,Seed);
        Forest(Pines,Watch::Wild::westStreet(Seed));
    }
    Watch::Regions::ApplyLandscape(Verge,Pines,Ridges,Seed,Journey);
    Watch::TownGround::upland(Verge,Seed);
    if(Watch::Wild::westStreet(Seed))Watch::TownGround::market(Verge,Seed);
    if(Journey) Watch::Road::ApplyTerrain(Verge,Pines,Seed);
    VergeFlora::town(Verge,Seed);
    FPages Pages;
    Prepare(Pages,Ridges,ESection::Ridge);
    Prepare(Pages,Verge,ESection::Verge);
    Prepare(Pages,Pines,ESection::Orchard);
    return Pages;
}

struct FStream
{
    uint32 Wanted=0,Building=0;
    bool bJourney=false,bBuildingRoad=false;
    TFuture<FPages> Pending;
    FPages Pages;
    int32 Next=0;
    double Start=0,Peak=0,WorkerMs=0;

    void Launch()
    {
        Building=Wanted;
        bBuildingRoad=bJourney;
        Pending=Async(EAsyncExecution::ThreadPool,[Seed=Building,Journey=bBuildingRoad]()
        {
            return Generate(Seed,Journey);
        });
    }
};

void Request(TSharedPtr<FStream>& Stream,uint32 Seed,bool Journey)
{
    check(IsInGameThread());
    if(!Stream) Stream=MakeShared<FStream>();
    Stream->Wanted=Seed;
    Stream->bJourney=Journey;
    Stream->Next=0;
    Stream->Pages.Reset();
    Stream->Start=FPlatformTime::Seconds();
    Stream->Peak=0;
    // Rapid seed changes coalesce behind one job. Never wait in the menu.
    if(!Stream->Pending.IsValid()) Stream->Launch();
}

bool Advance(FStream& Stream,AActor* Scene,USceneComponent* Parent,const FLayers& Layers)
{
    check(IsInGameThread());
    if(Stream.Pending.IsValid())
    {
        if(!Stream.Pending.IsReady()) return false;
        auto Result=Stream.Pending.Consume();
        if(Stream.Wanted!=Stream.Building || Stream.bJourney!=Stream.bBuildingRoad)
        {
            Stream.Launch();
            return false;
        }
        Stream.Pages=MoveTemp(Result);
        Stream.WorkerMs=(FPlatformTime::Seconds()-Stream.Start)*1000.;
    }
    if(!ensure(Layers.Num()==LayerCount && !Stream.Pages.IsEmpty())) return false;
    const double Begin=FPlatformTime::Seconds();
    do
    {
        auto& Page=Stream.Pages[Stream.Next++];
        auto* Mesh=NewObject<UProceduralMeshComponent>(Scene);
        Mesh->SetupAttachment(Parent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(Page.Group!=ESection::Ridge);
        Mesh->SetBoundsScale(1.025f);
        // SetProcMeshSection copies its argument. Publish the exact bounds
        // and flags, then move the two large buffers before registration.
        // These render-only pages never participate in collision cooking.
        check(!Page.Mesh.bEnableCollision && !Mesh->IsRegistered());
        FProcMeshSection Header;
        Header.SectionLocalBox=Page.Mesh.SectionLocalBox;
        Header.bSectionVisible=Page.Mesh.bSectionVisible;
        Mesh->SetProcMeshSection(0,Header);
        auto* Section=Mesh->GetProcMeshSection(0);
        Section->ProcVertexBuffer=MoveTemp(Page.Mesh.ProcVertexBuffer);
        Section->ProcIndexBuffer=MoveTemp(Page.Mesh.ProcIndexBuffer);
        Mesh->SetMaterial(0,Layers[Page.Layer]);
        Mesh->RegisterComponent();
    }
    while(Stream.Next<Stream.Pages.Num() && FPlatformTime::Seconds()-Begin<.002);
    Stream.Peak=FMath::Max(Stream.Peak,FPlatformTime::Seconds()-Begin);
    if(Stream.Next<Stream.Pages.Num()) return false;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH TERRAIN ready seed=%u journey=%d pages=%d wallMs=%.2f peakUploadMs=%.2f firstUploadMs=%.2f"),
        Stream.Wanted,int32(Stream.bJourney),Stream.Next,(FPlatformTime::Seconds()-Stream.Start)*1000.,Stream.Peak*1000.,Stream.WorkerMs);
    Stream.Pages.Reset();
    return true;
}
}
