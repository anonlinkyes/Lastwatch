#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../RifleMotion.h"
#include "../../SalvageRifle.h"
#include "../../ArsenalWorkshop.h"
#include "Misc/AutomationTest.h"

namespace HandReview
{
using V=FVector;

static V extent(const Watch::Piece& P)
{
    const auto Q=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
    return (Q.RotateVector(V(P.sx,0,0)).GetAbs()+Q.RotateVector(V(0,P.sy,0)).GetAbs()
            +Q.RotateVector(V(0,0,P.sz)).GetAbs())*50.;
}

static bool joined(const FRifleMotion& M)
{
    return M.Palm.TransformPosition(M.FingerBase).Equals(M.Knuckles.TransformPosition(M.FingerBase),.01)
        && M.Knuckles.TransformPosition(M.FingerHinge).Equals(M.Digits.TransformPosition(M.FingerHinge),.01)
        && M.Palm.TransformPosition(M.ThumbBase).Equals(M.Thumb.TransformPosition(M.ThumbBase),.01)
        && M.Trigger.TransformPosition(M.TriggerBase).Equals(M.TriggerBase,.01)
        && M.Palm.TransformPosition(M.Wrist).Equals(M.Sleeve.GetTranslation(),.01);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHandTest,"Lastwatch.Gameplay.RifleHands",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchHandTest::RunTest(const FString&)
{
    namespace Rifle=Watch::SalvageRifle;
    using namespace HandReview;
    Watch::Brush Hand, Fingers, Tips, Thumb, Trigger, Sleeve, Pack;
    Rifle::gloves(Hand);
    Rifle::fingers(Hand,false);
    Rifle::knuckles(Fingers);
    Rifle::fingers(Tips,true);
    Rifle::thumb(Thumb);
    Rifle::trigger(Trigger);
    Rifle::sleeve(Sleeve);
    Rifle::pack(Pack);
    bool bValid=true, bClear=true, bAligned=true;
    for (const auto* B : {&Hand,&Fingers,&Tips,&Thumb,&Trigger,&Sleeve,&Pack})
    {
        bValid &= !B->pieces.empty();
        for (const auto& P : B->pieces)
        {
            const V C=V(P.x,P.y,P.z)*100.;
            const V D=extent(P);
            bValid &= !C.ContainsNaN() && !D.ContainsNaN() && P.sx>0 && P.sy>0 && P.sz>0;
            if (B!=&Pack) continue;
            // The port is open between the rails. The thicker bottom
            // plate must stop before the lower rail starts at Y=11.4 cm.
            bClear &= C.Y+D.Y<=12.651;
            if (C.Y+D.Y>11.399)
                bClear &= C.Z-D.Z>=-15.501 && C.Z+D.Z<=-12.799;
        }
    }
    for (int Barrel=0; Barrel<3; ++Barrel)
        for (int Optic=0; Optic<2; ++Optic)
        {
            Watch::Brush Gun;
            Rifle::fixed(Gun);
            Rifle::barrel(Gun,Barrel);
            Rifle::optic(Gun,Optic,Barrel);
            Rifle::bolt(Gun);
            Rifle::lever(Gun);
            double Front=0;
            for (const auto& P : Gun.pieces)
            {
                const V C=V(P.x,P.y,P.z)*100.;
                const V D=extent(P);
                bAligned &= FMath::Abs(C.Z+7.2)>D.Z+.1 || FMath::Abs(C.Y-16.)>D.Y+.1;
                Front=FMath::Max(Front,C.X+D.X);
            }
            bAligned &= FMath::Abs(Front-Rifle::muzzleX(Barrel))<.01;
        }
    TestTrue(TEXT("Starter weapon has finite articulated groups"),bValid);
    TestTrue(TEXT("Cassette and rounds fit outside the port and inside the rails"),bClear);
    TestTrue(TEXT("All starter barrel and sight combinations clear the aim line"),bAligned);

    bool bAttached=true, bContact=true, bVisible=true, bTrigger=true;
    for (int Fps : {30,60,144})
    {
        const float Dt=1.f/Fps;
        for (float Duration : {.79f,1.65f})
        {
            FRifleMotion M;
            int FramesHeld=0, FramesVisible=0;
            for (int Frame=0; Frame<=Fps*Duration+1; ++Frame)
            {
                const float T=Frame*Dt;
                M.Update(Dt,T,V::ZeroVector,FRotator::ZeroRotator,false,0,Duration-T,Duration);
                bAttached &= joined(M) && M.bCartridge && M.Sleeve.IsValid() && M.Pack.IsValid();
                if (M.GripClose<.9999f) continue;
                ++FramesHeld;
                const V ThumbAt=M.Pack.InverseTransformPosition(M.Thumb.TransformPosition(M.ThumbPad));
                const V FingerAt=M.Pack.InverseTransformPosition(M.Digits.TransformPosition(V(49,19.605,-17.2)));
                // Leather pad radii are 12.15 and 9.9 mm. The exposed
                // surfaces are the outer lip and the underside flange.
                bContact &= ThumbAt.X>33.4 && ThumbAt.X<37. && FMath::Abs(ThumbAt.Y+1.215-8.2)<.13
                          && FMath::Abs(ThumbAt.Z+13.5)<.45;
                bContact &= FingerAt.Y>9. && FingerAt.Y<11. && FMath::Abs(FingerAt.Z+.99+15.605)<.1;
                const V Centre=M.Grip.TransformPosition(M.CarryAnchor);
                if (Centre.Z<-.34*Centre.X) continue;
                ++FramesVisible;
                const V Cuff=M.Grip.TransformPosition(M.Sleeve.GetTranslation());
                // Leave the cassette visible around the rolled cuff.
                bVisible &= V::CrossProduct(Cuff,Centre.GetSafeNormal()).Size()>8.;
            }
            bContact &= FramesHeld>3;
            bVisible &= FramesVisible>=2;
            bAttached &= M.Palm.Equals(FTransform::Identity,.01) && M.Digits.Equals(FTransform::Identity,.01)
                      && M.Knuckles.Equals(FTransform::Identity,.01) && M.Thumb.Equals(FTransform::Identity,.01);
            const V Tip(32.9,16.06,-19.2);
            M.Update(Dt,2,V::ZeroVector,FRotator::ZeroRotator,false,1,0,Duration);
            bTrigger &= M.Trigger.TransformPosition(Tip).X<Tip.X-.12;
            for (int I=0; I<Fps; ++I)
            {
                M.Update(Dt,2+I*Dt,V(850.*I*Dt,0,0),FRotator::ZeroRotator,false,1,0,Duration,true);
                bAttached &= joined(M);
            }
            bTrigger &= M.Trigger.TransformPosition(Tip).Y>18.5;
        }
    }
    TestTrue(TEXT("Glove, cuff and finger joints stay connected with the cassette present"),bAttached);
    TestTrue(TEXT("Thumb and finger pads touch opposite edges through the exchange"),bContact);
    TestTrue(TEXT("Cuff clears the held cassette in projection"),bVisible);
    TestTrue(TEXT("Trigger finger squeezes on fire and clears the guard on sprint"),bTrigger);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGloveReturnTest,"Lastwatch.Gameplay.RifleReturn",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGloveReturnTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    using V=FVector;
    // Inspect the built glove in the same local frame as the long row of
    // stitches. A separate rounded hinge here can break through the welt.
    auto Frame=[](const Watch::Piece& P)
    {
        return FTransform(FRotator(P.pitch,P.yaw,P.roll).Quaternion(),100.*V(P.x,P.y,P.z),
                          100.*V(P.sx,P.sy,P.sz));
    };
    for(int Id:{2,3})
    {
        Watch::Brush Hand;
        Art::Workshop::triggerHand(Hand,Art::sockets(Id));
        const Watch::Piece *Heel=nullptr,*Stem=nullptr;
        for(const auto& P:Hand.pieces)
        {
            if(P.kind==Watch::Sculpt::FingerPad && P.sz>.09f) Heel=&P;
            if(Heel && P.kind==Watch::Sculpt::Finger) { Stem=&P; break; }
        }
        if(!TestTrue(TEXT("Found shooting hand welt and proximal thumb"),Heel && Stem)) return false;
        const V Root=Frame(*Heel).InverseTransformPosition(Frame(*Stem).TransformPosition(V(0,0,-.5)));
        TestTrue(TEXT("Thumb emerges from inside the back strap, beneath its stitched face"),
            Root.X<0 && Root.X>-.23 && FMath::Abs(Root.Y)<.2 && Root.Z>.15 && Root.Z<.4 &&
            Watch::Sculpt::Front(Heel->kind,Root.Y,Root.Z)>.21);
    }

    // Follow the real tip panels, including the short outer finger.
    Watch::Brush Group;
    Watch::SalvageRifle::fingers(Group,true);
    TArray<V> Pads;
    for(const auto& P:Group.pieces)
        if(P.kind==Watch::Sculpt::FingerPad)
            Pads.Add(Frame(P).TransformPosition(V(0,0,.13)));
    if(!TestEqual(TEXT("Four independent contact pads"),Pads.Num(),4)) return false;
    FRifleMotion Rig;
    bool bBelow=true, bClear=true;
    double Lift=0;
    for(int I=750; I<=910; ++I)
    {
        const float T=I*.001f;
        Rig.Update(.001f,T,V::ZeroVector,FRotator::ZeroRotator,false,0,1-T,1);
        Lift=FMath::Max(Lift,Rig.Digits.TransformVector(Pads[2]-Pads[0]).Z);
        for(const V& Pad:Pads)
        {
            const V At=Rig.Digits.TransformPosition(Pad);
            bBelow &= At.Z<-19.;
            bClear &= At.X>40. || At.Y<13.;
        }
    }
    TestTrue(TEXT("Wrist rolls to separate the relaxed middle and little finger"),Lift>1.35 && Lift<2.3);
    TestTrue(TEXT("Release clears the receiver and passes below the fore-end"),bBelow && bClear);
    return true;
}
#endif
