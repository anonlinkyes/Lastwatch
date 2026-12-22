#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchFoesArt.h"
#include "../../WatchGame.h"
#include "../../SculptSurface.h"
#include "Misc/AutomationTest.h"

namespace CarvingTests
{
using V=FVector;

// Cache the exact triangles used to bake each authored shape. Supporting
// a tilted boot or claw against its bounding box overestimates reach.
static const Watch::Sculpt::FModel& sculpture(int Kind)
{
    static thread_local Watch::Sculpt::FModel Models[Watch::Sculpt::End];
    auto& Surface=Models[Kind];
    if (Surface.Nodes.IsEmpty()) Surface.Build(Kind);
    return Surface;
}

static bool sculptContains(int Kind,V Q)
{
    const auto& Surface=sculpture(Kind);
    double Low=.51,High=-.51;
    // Intersect along X through the test point. The art anchors lie in
    // solid regions of the mesh, away from the cut ends of the fringe.
    for (const auto& Tri:Surface.Triangles)
    {
        const V A=Surface.Nodes[Tri.X].P;
        const V U=Surface.Nodes[Tri.Y].P-A, W=Surface.Nodes[Tri.Z].P-A;
        const double D=U.Y*W.Z-U.Z*W.Y;
        if (FMath::Abs(D)<1.e-13) continue;
        const double T=((Q.Y-A.Y)*W.Z-(Q.Z-A.Z)*W.Y)/D;
        const double S=((Q.Z-A.Z)*U.Y-(Q.Y-A.Y)*U.Z)/D;
        if (T< -1.e-7 || S< -1.e-7 || T+S>1.0000001) continue;
        const double X=A.X+T*U.X+S*W.X;
        Low=FMath::Min(Low,X);
        High=FMath::Max(High,X);
    }
    return Low<=Q.X && Q.X<=High;
}

static double reach(const Watch::Brush& Shape,V Direction)
{
    double Far=-1.e6;
    for (const auto& P : Shape.pieces)
    {
        const V Centre=V(P.x,P.y,P.z)*100.;
        const V Axis=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Direction);
        const V D=Axis*V(P.sx,P.sy,P.sz)*50.;
        if (P.kind>=Watch::Sculpt::Skull && P.kind<Watch::Sculpt::End)
        {
            const double Offset=V::DotProduct(Centre,Direction);
            for (const auto& Node:sculpture(P.kind).Nodes)
                Far=FMath::Max(Far,Offset+2.*V::DotProduct(Node.P,D));
            continue;
        }
        const double Radius=FMath::Sqrt(D.X*D.X+D.Y*D.Y);
        const double Extent=P.kind==0 ? FMath::Abs(D.X)+FMath::Abs(D.Y)+FMath::Abs(D.Z) :
                            P.kind==1 ? FMath::Max(D.Z,Radius-D.Z) :
                            P.kind==2 ? D.Size() : Radius+FMath::Abs(D.Z);
        Far=FMath::Max(Far,V::DotProduct(Centre,Direction)+Extent);
    }
    return Far;
}

static bool covers(const Watch::Brush& Shape,V Position,double Margin=1.)
{
    for (const auto& P : Shape.pieces)
    {
        const V Offset=Position-V(P.x,P.y,P.z)*100.;
        const V Local=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Offset);
        const V Width=V(P.sx,P.sy,P.sz)*50.+V(Margin);
        const V Q=Local/Width;
        if (Q.GetAbs().GetMax()>1.) continue;
        if (P.kind>=Watch::Sculpt::Skull && P.kind<Watch::Sculpt::End)
        {
            if (sculptContains(P.kind,Q*.5)) return true;
            continue;
        }
        if (P.kind==0 || (P.kind==2 && Q.SizeSquared()<=1.)) return true;
        const double Radius=P.kind==1 ? .5*(1.-Q.Z) : 1.;
        if (P.kind!=2 && Q.X*Q.X+Q.Y*Q.Y<=Radius*Radius) return true;
    }
    return false;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoesArtTest,"Lastwatch.Gameplay.Foes.Sculpture",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoesArtTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    using namespace CarvingTests;
    Watch::Brush Parts[M::JointCount];
    TSet<uint32> Batches,Profiles;
    TSet<int> Kinds;
    for (int Kind=0; Kind<3; ++Kind)
    {
        Watch::FoesArt::make(Parts,Kind);
        const FString Label=FString::Printf(TEXT("Species %d "),Kind);
        int Count=0, Round=0, Sculpted=0, Triangles=0;
        bool bBound=true, bNatural=true, bAnchors=true, bSole=true;
        double Top=0;
        for (const Watch::Brush& Part : Parts)
        {
            bBound &= !Part.pieces.empty();
            Top=FMath::Max(Top,reach(Part,V::UpVector));
            for (const Watch::Piece& P : Part.pieces)
            {
                ++Count;
                Round+=P.kind==2;
                const auto Key=(uint32(P.kind)<<24)|P.rgb;
                if (P.kind>=Watch::Sculpt::Skull && P.kind<Watch::Sculpt::End)
                {
                    Kinds.Add(P.kind);
                    Profiles.Add(Key);
                    ++Sculpted;
                    Triangles+=sculpture(P.kind).Triangles.Num();
                }
                else Batches.Add(Key);
                bBound &= P.kind>=0 && P.kind<Watch::Sculpt::End && P.sx>0 && P.sy>0 && P.sz>0;
                bBound &= !V(P.x,P.y,P.z).ContainsNaN() && !V(P.sx,P.sy,P.sz).ContainsNaN() &&
                          !FRotator(P.pitch,P.yaw,P.roll).ContainsNaN();
                bNatural &= !P.glow;
            }
        }
        AddInfo(FString::Printf(TEXT("%s%d instances, %d authored (%d triangles), %d ovoids. Height %.1f cm"),
                *Label,Count,Sculpted,Triangles,Round,Top));
        TestTrue(Label+TEXT("has finite art on every animated joint"),bBound);
        TestTrue(Label+TEXT("has no emissive markers"),bNatural);
        TestTrue(Label+TEXT("fits the instance budget"),Count>100 && Count<=275 && Round<=48);
        TestTrue(Label+TEXT("uses the authored silhouettes"),Sculpted>42 && Triangles<82000);
        TestTrue(Label+TEXT("both moving ornaments have physical pins"),
            covers(Parts[M::Drape],M::DrapePin(Kind),1.) &&
            covers(Parts[M::Tassel],M::TasselPin(Kind),1.));
        constexpr double Tall[]={192.,205.,315.};
        TestTrue(Label+TEXT("has the intended silhouette height"),FMath::Abs(Top-Tall[Kind])<6.);

        const auto Weak=Watch::Weak[Kind], Face=Watch::Head[Kind];
        const int Anchor=Kind==2 ? M::Head : M::Torso;
        const V Mark=V(Weak.x,Weak.y,Weak.z)*100., Centre=V(Face.x,Face.y,Face.z)*100.;
        TestTrue(Label+TEXT("has anatomy at the hit positions"),
            covers(Parts[Anchor],Mark,1.5) && covers(Parts[M::Head],Centre));
        // Inspect the new ornaments in the frame of the joint that
        // owns them. The toe, claw and weak volume tests retain the
        // original rig and contact tolerances.
        const auto& Decor=Parts[Kind==2 ? M::Jaw:M::Head];
        const auto BaseKind=Kind==0 ? Watch::Sculpt::Skull:
                            Kind==1 ? Watch::Sculpt::Caul:Watch::Sculpt::Tusk;
        Watch::Brush Base;
        for(const auto& P:Decor.pieces)
            if(P.kind==BaseKind) Base.pieces.push_back(P);
        int32 Planted=0;
        for(const auto& P:Decor.pieces)
        {
            const V Spot=V(P.x,P.y,P.z)*100.;
            const V LocalZ=FRotator(P.pitch,P.yaw,P.roll).RotateVector(V::UpVector);
            if(Kind==0 && P.kind==3 && P.sx<.012f && P.sz<.041f && P.z>1.77f)
            {
                // The staple legs pierce the dome, the bridge sits above it.
                const V End=LocalZ*(P.sz*42.);
                if(covers(Base,Spot-End,.12) || covers(Base,Spot+End,.12)) ++Planted;
            }
            if(Kind==1 && P.kind==3 && P.z>1.87f &&
               (P.rgb==0xa4876f || P.rgb==0x989968))
            {
                // The lower lip of a shell penetrates the actual caul.
                if(covers(Base,Spot-LocalZ*(P.sz*39.),.2)) ++Planted;
            }
            if(Kind==2 && P.kind==Watch::Sculpt::Bandage && covers(Base,Spot,.12)) ++Planted;
        }
        TestEqual(Label+TEXT("repairs, shells or root bands sit against the moving sculpture"),
                  Planted,Kind==2 ? 2:4);
        if (Kind==0)
        {
            Watch::Brush Lower;
            for (const auto& P:Parts[M::Jaw].pieces)
                if (P.kind==Watch::Sculpt::Mandible) Lower.pieces.push_back(P);
            int Rooted=0;
            for (const auto& P:Parts[M::Jaw].pieces)
                if (P.kind==Watch::Sculpt::Tooth)
                {
                    const V Axis=FRotator(P.pitch,P.yaw,P.roll).RotateVector(V::UpVector);
                    const V Root=V(P.x,P.y,P.z)*100.-Axis*(P.sz*50.);
                    if (covers(Lower,Root,0.)) ++Rooted;
                }
            TestEqual(TEXT("Four lower teeth planted in the canted jaw"),Rooted,4);
        }
        for (int Side=0; Side<2; ++Side)
        {
            const auto L=M::Landmarks(Kind,Side);
            const auto& Foot=Parts[M::FootL+Side];
            const double Floor=-reach(Foot,-V::UpVector);
            bSole &= FMath::Abs(Floor-L.Boot.Z+L.SoleHeight)<.01;
            bAnchors &= covers(Parts[M::ThighL+Side],L.Hip) && covers(Parts[M::ThighL+Side],L.Knee)
                    && covers(Parts[M::ShinL+Side],L.Knee) && covers(Parts[M::ShinL+Side],L.Ankle)
                    && covers(Foot,L.Ankle) && covers(Parts[M::UpperArmL+Side],L.Shoulder)
                    && covers(Parts[M::UpperArmL+Side],L.Elbow)
                    && covers(Parts[M::ForearmL+Side],L.Elbow,2.);
        }
        TestTrue(Label+TEXT("limbs meet at shoulder, elbow, knee and ankle pivots"),bAnchors);
        TestTrue(Label+TEXT("soles contact the gait solver's floor"),bSole);
    }
    TestTrue(TEXT("All three species share a bounded material and shape palette"),
        Batches.Num()<96 && Profiles.Num()<116);
    TestEqual(TEXT("Every sculpted profile is used"),Kinds.Num(),int32(Watch::Sculpt::End-Watch::Sculpt::Skull));
    AddInfo(FString::Printf(TEXT("%d primitive and %d sculpted shape/colour pairs"),Batches.Num(),Profiles.Num()));
    Watch::FoesArt::make(Parts,-1);
    for (const Watch::Brush& Part : Parts)
        TestTrue(TEXT("Invalid species clears previous art"),Part.pieces.empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSettledFeetTest,"Lastwatch.Gameplay.Foes.SettledFeet",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSettledFeetTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    using namespace CarvingTests;
    Watch::Brush Parts[M::JointCount];
    const V Directions[]={{-1,0,0},{1,0,0},{0,1,0},{0,-1,0},{-.3,.9,0},{0,0,0}};
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        Watch::FoesArt::make(Parts,Kind);
        double Worst=0.;
        for (int32 I=0; I<6; ++I)
        {
            M::FState State;
            FTransform Live[M::JointCount];
            M::Update(State,Kind,1.f/60,2.f,I%2 ? 0.f : 4.f,0,0,I==2,I,Live);
            for (float T : {.90f,M::FallDuration,1.34f})
            {
                FTransform Pose[M::JointCount];
                for (int32 J=0; J<M::JointCount; ++J) Pose[J]=Live[J];
                M::Fall(T,Kind,I,Pose,Directions[I]);
                for (int32 Foot : {M::FootL,M::FootR})
                {
                    // Measure every mesh in the actual tilted boot, including
                    // toes and decorative fittings, independently of its IK.
                    const V Down=Pose[Foot].GetRotation().UnrotateVector(V::DownVector);
                    const double Floor=Pose[Foot].GetTranslation().Z-reach(Parts[Foot],Down);
                    Worst=FMath::Max(Worst,FMath::Abs(Floor));
                }
            }
        }
        AddInfo(FString::Printf(TEXT("Species %d maximum settled sole error %.6f cm"),Kind,Worst));
        TestTrue(TEXT("Both heels and toes settle against ground over six fall directions"),Worst<.01);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFallenHandsTest,"Lastwatch.Gameplay.Foes.FallenHands",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFallenHandsTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    using namespace CarvingTests;
    Watch::Brush Parts[M::JointCount];
    for (int32 Kind=0;Kind<3;++Kind)
    {
        Watch::FoesArt::make(Parts,Kind);
        double MinZ=100., Closest=100., ClothZ=100.;
        for (int32 I=0;I<8;++I)
        {
            const double Angle=I*UE_PI*.25;
            const V Direction(FMath::Cos(Angle),FMath::Sin(Angle),0);
            M::FState State;
            FTransform Live[M::JointCount];
            for (int32 T=0;T<8;++T)
                M::Update(State,Kind,1.f/60,T/60.f,I%2 ? 0.f : 3.3f,I%2 ? .99f : 0.f,0,I==2,I,Live);
            for (int32 Frame=0;Frame<=36;++Frame)
            {
                FTransform Pose[M::JointCount];
                for (int32 J=0;J<M::JointCount;++J) Pose[J]=Live[J];
                M::Fall(Frame/30.f,Kind,I,Pose,Direction);
                for (int32 Joint:{M::Drape,M::Tassel})
                {
                    const V Down=Pose[Joint].GetRotation().UnrotateVector(V::DownVector);
                    ClothZ=FMath::Min(ClothZ,Pose[Joint].GetTranslation().Z-reach(Parts[Joint],Down));
                }
                for (int32 Side=0;Side<2;++Side)
                for (int32 Joint : {M::WristL+Side,M::ClawL+Side})
                {
                    const V Down=Pose[Joint].GetRotation().UnrotateVector(V::DownVector);
                    const double Z=Pose[Joint].GetTranslation().Z-reach(Parts[Joint],Down);
                    MinZ=FMath::Min(MinZ,Z);
                    if (Frame==36) Closest=FMath::Min(Closest,Z);
                }
            }
        }
        AddInfo(FString::Printf(TEXT("Species %d lowest falling hand surface %.3f cm, closest at rest %.3f cm"),
            Kind,MinZ,Closest));
        TestTrue(TEXT("Articulated talons and wrists clear the floor over eight fall directions"),MinZ>-.40);
        TestTrue(TEXT("Hands settle against the ground"),Closest<3.);
        AddInfo(FString::Printf(TEXT("Species %d lowest trailing cloth or hardware %.3f cm"),Kind,ClothZ));
        TestTrue(TEXT("The drape and hip hardware do not sink into the ground"),ClothZ>-.40);
    }
    return true;
}
#endif
