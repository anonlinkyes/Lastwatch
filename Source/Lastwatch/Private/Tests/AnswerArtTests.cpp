#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../AnswerArt.h"
#include "../../ArsenalArt.h"
#include "../../RifleMotion.h"

namespace FerryFit
{
using V=FVector;
FTransform shape(const Watch::Piece& P)
{
    return FTransform(FRotator(P.pitch,P.yaw,P.roll),V(P.x,P.y,P.z)*100.,V(P.sx,P.sy,P.sz)*100.);
}

FBox bounds(const FTransform& T)
{
    const V R=.5*(T.TransformVector(V::ForwardVector).GetAbs()+T.TransformVector(V::RightVector).GetAbs()+
                  T.TransformVector(V::UpVector).GetAbs());
    return FBox(T.GetTranslation()-R,T.GetTranslation()+R);
}

// Work in the receiver frame. Tighten a glove's broad bounding box with
// the vertices of its actual leather profile before reporting an overlap.
struct FReceiver
{
    FBox Hull{ForceInit};
    TArray<FBox> Metal;
    TArray<V> Surfaces[Watch::Sculpt::LibraryEnd-Watch::Sculpt::GlovePalm];

    bool crosses(const Watch::Piece& P,const FTransform& Movement)
    {
        const auto Frame=shape(P)*Movement;
        const FBox Coarse=bounds(Frame);
        if (!Hull.Intersect(Coarse)) return false;
        for (const auto& Stop:Metal)
        {
            if (!Stop.Intersect(Coarse)) continue;
            if (P.kind<Watch::Sculpt::GlovePalm) return true;
            auto& Mesh=Surfaces[P.kind-Watch::Sculpt::GlovePalm];
            if (Mesh.IsEmpty()) Watch::Sculpt::Samples(P.kind,Mesh);
            for (const auto& Node:Mesh)
                if (Stop.IsInside(Frame.TransformPosition(Node))) return true;
        }
        return false;
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAnswerFit,"Lastwatch.Gameplay.AnswerArt",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAnswerFit::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    Watch::Brush Body,Idle,Charged;
    Watch::AnswerArt::receiver(Body,Idle,Charged);
    FerryFit::FReceiver Meter;
    bool Sound=true;
    int32 Lights=0;
    for (const auto* Group:{&Body,&Idle,&Charged})
    {
        for (const auto& P:Group->pieces)
        {
            const auto Frame=FerryFit::shape(P);
            Sound &= Frame.IsValid() && Frame.GetScale3D().GetMin()>0.;
            const auto Bounds=FerryFit::bounds(Frame);
            Meter.Hull+=Bounds;
            Meter.Metal.Add(Bounds);
            if (P.glow)
            {
                ++Lights;
                Sound &= Group==&Charged;
            }
        }
    }
    TestTrue(TEXT("Only the primed needle and small contacts light up"),
        Sound && Lights>2 && Lights<18 && Body.pieces.size()<88 &&
        Idle.pieces.size()==Charged.pieces.size() && Charged.pieces.size()<19);
    TestTrue(TEXT("The entire fitting stays left of the sight line and behind the bolt handle"),
        Meter.Hull.Max.Y<13.7 && Meter.Hull.Max.X<27.5 && Meter.Hull.Max.Z< -8.1);
    if (Idle.pieces.empty() || Charged.pieces.empty()) return false;
    const FVector Rest=FerryFit::shape(Idle.pieces.front()).GetTranslation();
    const FVector Primed=FerryFit::shape(Charged.pieces.front()).GetTranslation();
    TestTrue(TEXT("The needle changes position independently of the rim light"),
        Primed.Y-Rest.Y>.57 && FMath::Abs(Primed.Z-Rest.Z)<.1);

    // Check both sides of a draw, a full shot and a complete reload. Run
    // the same world-to-elbow solve as the camera, including the sleeves.
    Watch::Brush Parts[Art::Count],Tips,Roots,Thumb,Index,Right;
    Art::make(Parts,2,0,0,0,&Right);
    Art::hands(Tips,Roots,Thumb,Index,2);
    for (const auto& P:Parts[Art::Fixed].pieces)
        if (P.kind>=Watch::Sculpt::GlovePalm && Meter.crosses(P,FTransform::Identity))
        {
            AddError(TEXT("The returned wire overlaps the shooting glove"));
            return false;
        }
    FRifleMotion Rig;
    Rig.Weapon=2;
    Rig.AimSeconds=Watch::Arsenal::get(2).raise;
    Rig.RecoilScale=Watch::Arsenal::get(2).kick;
    const float Duration=Watch::Arsenal::get(2).reload;
    bool Visible=true;
    for (int Frame=0;Frame<=800;++Frame)
    {
        const float Time=Frame/240.f;
        Rig.Zoom=Frame<144 ? 52.f:48.f;
        const bool bAiming=Frame>=59 && Frame<225;
        const float Load=Frame>=258 ? FMath::Max(0.f,Duration-(Frame-258)/240.f):0.f;
        Rig.Update(1.f/240.f,Time,FVector::ZeroVector,FRotator::ZeroRotator,
                   bAiming,Frame>=176 ? 1:0,Load,Duration);
        const auto Pose=Art::pose(2,0,Rig.Reload,Rig.Action,0,Time,Rig.Grip);
        auto Clear=[&](const Watch::Brush& Group,const FTransform& Move,const TCHAR* Name)
        {
            for (const auto& P:Group.pieces)
                if (Meter.crosses(P,Move))
                {
                    AddError(FString::Printf(TEXT("Ruth's Answer crosses %s at frame %d, shape %d"),
                        Name,Frame,P.kind));
                    return false;
                }
            return true;
        };
        if (!Clear(Parts[Art::Bolt],Pose.Bolt,TEXT("bolt")) ||
            !Clear(Parts[Art::Pack],Pose.Pack,TEXT("magazine")) ||
            !Clear(Parts[Art::Palm],Pose.Palm,TEXT("supporting palm")) ||
            !Clear(Tips,Pose.Digits,TEXT("loading fingertips")) ||
            !Clear(Roots,Pose.Knuckles,TEXT("loading knuckles")) ||
            !Clear(Thumb,Pose.Thumb,TEXT("loading thumb")) ||
            !Clear(Index,Pose.Trigger,TEXT("firing finger")) ||
            !Clear(Right,Art::shootingSleeve(2,Rig.Grip),TEXT("right sleeve")) ||
            !Clear(Parts[Art::Sleeve],Pose.Sleeve,TEXT("loading sleeve"))) return false;

        if (Frame==55 || Frame==141 || Frame==174)
        {
            const double Half=FMath::Tan(FMath::DegreesToRadians(double(Rig.Fov)*.5));
            for (const auto& Tip:{Rest,Primed})
            {
                const auto P=Rig.Grip.TransformPosition(Tip);
                // Signed screen coordinates relative to the reticle.
                const double X=P.Y/(P.X*Half),Y=-P.Z/(P.X*Half*.5625);
                Visible &= P.X>15 && FMath::Abs(X)>.15 && FMath::Abs(X)<.8 && Y>.34 && Y<.93;
            }
        }
    }
    TestTrue(TEXT("Both needle positions project into view at the hip, on irons and under the red dot"),Visible);
    return true;
}
#endif
