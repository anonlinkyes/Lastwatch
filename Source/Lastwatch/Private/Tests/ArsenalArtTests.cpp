#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../ArsenalArt.h"
#include "Misc/AutomationTest.h"

namespace ArsenalChecks
{
    // Conservative projected extents, including rotated corners of each
    // part's box. The sight ray must pass between even these larger bounds.
    static FVector extent(const Watch::Piece& P)
    {
        const FQuat Q=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
        return (Q.RotateVector(FVector(P.sx,0,0)).GetAbs()+
                Q.RotateVector(FVector(0,P.sy,0)).GetAbs()+
                Q.RotateVector(FVector(0,0,P.sz)).GetAbs())*50.;
    }

    static bool glove(int Kind)
    {
        return Kind>=Watch::Sculpt::GlovePalm && Kind<Watch::Sculpt::LibraryEnd;
    }

    static const Watch::Sculpt::FModel& profile(int Kind)
    {
        static thread_local Watch::Sculpt::FModel Models[Watch::Sculpt::LibraryEnd];
        auto& Surface=Models[Kind];
        if (Surface.Nodes.IsEmpty()) Surface.Build(Kind);
        return Surface;
    }

    // Exact support of the loaded mesh, measured in centimetres along
    // the chosen direction. Keep the small, physical welts in this test.
    static double support(const Watch::Piece& P,FVector Along)
    {
        const FVector Axis=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Along);
        const FVector Scale=Axis*FVector(P.sx,P.sy,P.sz)*100.;
        if (glove(P.kind))
        {
            double Limit=-1.e8;
            for (const auto& Node:profile(P.kind).Nodes)
                Limit=FMath::Max(Limit,FVector::DotProduct(Scale,Node.P));
            return Limit;
        }
        if (P.kind==0) return .5*(FMath::Abs(Scale.X)+FMath::Abs(Scale.Y)+FMath::Abs(Scale.Z));
        if (P.kind==2) return .5*Scale.Size();
        const double Radius=.5*FMath::Sqrt(Scale.X*Scale.X+Scale.Y*Scale.Y);
        return P.kind==1 ? FMath::Max(Scale.Z*.5,Radius-Scale.Z*.5) : Radius+.5*FMath::Abs(Scale.Z);
    }

    // A visible wrist seam or finger gap can coexist with perfectly
    // coincident motion transforms. Inspect the actual solid on both
    // sides of each animated pin, using the topology of the baked model.
    static bool inside(const Watch::Brush& Group,FVector Pin,int Kind)
    {
        for (const auto& P:Group.pieces)
        {
            if (P.kind!=Kind) continue;
            const FVector Offset=Pin-FVector(P.x,P.y,P.z)*100.;
            const FVector Q=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Offset)/
                            (FVector(P.sx,P.sy,P.sz)*100.);
            if (Q.GetAbs().GetMax()>.5) continue;
            const auto& Surface=profile(P.kind);
            bool Before=false,After=false;
            for (const FIntVector& Tri:Surface.Triangles)
            {
                const auto A=Surface.Nodes[Tri.X].P;
                const auto U=Surface.Nodes[Tri.Y].P-A;
                const auto V=Surface.Nodes[Tri.Z].P-A;
                const double D=U.Y*V.Z-U.Z*V.Y;
                if (FMath::Abs(D)<1.e-12) continue;
                const double T=((Q.Y-A.Y)*V.Z-(Q.Z-A.Z)*V.Y)/D;
                const double S=((Q.Z-A.Z)*U.Y-(Q.Y-A.Y)*U.Z)/D;
                if (T< -1.e-7 || S< -1.e-7 || S+T>1.0000001) continue;
                const double X=A.X+T*U.X+S*V.X;
                Before |= X<Q.X;
                After |= X>Q.X;
                if (Before && After) return true;
            }
        }
        return false;
    }

    static bool sound(const Watch::ArsenalArt::FArmPose& P)
    {
        return P.Palm.IsValid() && P.Sleeve.IsValid() && P.Bolt.IsValid() &&
               P.Pack.IsValid() && P.Loop.IsValid() && P.Swing.IsValid() &&
               P.Knuckles.IsValid() && P.Digits.IsValid() && P.Thumb.IsValid() && P.Trigger.IsValid();
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArsenalArtTest, "Lastwatch.Gameplay.ArsenalArt",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchArsenalArtTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    Watch::Brush Parts[Art::Count];
    const FTransform Grip(FRotator(7,-4,39),FVector(3,-6,1));
    for (int Id=1; Id<Watch::Arsenal::Count; ++Id)
    {
        const FString Name(UTF8_TO_TCHAR(Watch::Arsenal::get(Id).name));
        const bool bTool=Watch::Arsenal::melee(Id);
        bool bValid=true, bClear=true, bAligned=true, bConnected=true;
        for (int Barrel=0; Barrel<(bTool ? 1 : 3); ++Barrel)
        {
            const auto S=Art::sockets(Id,Barrel);
            for (int Optic=0; Optic<(bTool ? 1 : 2); ++Optic)
            {
                Art::make(Parts,Id,Barrel,Optic,Optic);
                double Front=0;
                for (int J=0; J<Art::Count; ++J)
                {
                    bValid &= Parts[J].pieces.empty()==(bTool && J==Art::Pack);
                    for (const Watch::Piece& P : Parts[J].pieces)
                    {
                        const FVector Centre(100.*P.x,100.*P.y,100.*P.z);
                        const FVector Extent=ArsenalChecks::extent(P);
                        bValid &= P.kind>=0 && (P.kind<=3 || ArsenalChecks::glove(P.kind)) && !Centre.ContainsNaN() &&
                                  !Extent.ContainsNaN() && P.sx>0 && P.sy>0 && P.sz>0;
                        if (bTool || J==Art::Sleeve) continue;
                        bClear &= FMath::Abs(Centre.Z+7.2)>Extent.Z+.1 ||
                                  FMath::Abs(Centre.Y-16.)>Extent.Y+.1;
                        Front=FMath::Max(Front,Centre.X+Extent.X);
                    }
                }
                if (!bTool) bAligned &= FMath::Abs(Front-S.muzzle.X)<.25;
            }
        }
        TestTrue(Name+TEXT(" has a complete set of finite parts"),bValid);
        const auto S=Art::sockets(Id);
        if (!bTool)
        {
            TestTrue(Name+TEXT(" clears the aim ray with both sights"),bClear);
            TestTrue(Name+TEXT(" tracks all three muzzle tips"),bAligned);
            for (int I=0; I<=120; ++I)
            {
                const float R=I/120.f;
                const auto P=Art::pose(Id,0,R,0,0,0,Grip);
                bConnected &= ArsenalChecks::sound(P);
                bConnected &= P.Sleeve.GetTranslation().Equals(P.Palm.TransformPosition(S.wrist),.01);
                if (R>=.17f && R<=.60f)
                    bConnected &= P.Palm.TransformPosition(S.support).Equals(P.Pack.TransformPosition(S.packGrip),.01);
                if (I==0 || I==120)
                    bConnected &= P.bCartridge && P.Pack.Equals(FTransform::Identity,.01);
                if (I==46) bConnected &= !P.bCartridge;
            }
            const auto Open=Art::pose(Id,0,.42f,0,0,0,Grip);
            if (S.feed==Art::EFeed::Break)
                bConnected &= Open.Bolt.TransformPosition(S.port).Z>S.port.Z+3 &&
                              Open.Bolt.TransformPosition(S.pivot).Equals(S.pivot,.01);
            if (S.feed==Art::EFeed::Cylinder)
                bConnected &= Open.Bolt.TransformPosition(S.port).Y<S.port.Y-7;
            if (S.feed==Art::EFeed::Base)
            {
                const auto Cycle=Art::pose(Id,0,0,1,0,0,Grip);
                bConnected &= Cycle.Bolt.GetTranslation().Equals(S.boltDelta,.01);
            }
            TestTrue(Name+TEXT(" seats, extracts and follows the support hand"),bConnected);
        }
        else
        {
            for (int Rank : {0,6})
            {
                const float Delay=Watch::Arsenal::stats(Id,0,0,0,0,Rank).delay;
                const auto Strike=Art::pose(Id,0,0,0,.13f/Delay,0,Grip,Delay);
                // Validate the same composition used by ShowWorld, including
                // the camera-relative bob, lean and turn lag of the grip.
                const FVector At=(Strike.Swing*Grip).TransformPosition(S.pivot);
                bAligned &= FMath::Abs(At.Y)<.01 && FMath::Abs(At.Z)<.01 && At.X>70;
                const FVector Start=Grip.TransformPosition(S.pivot);
                FVector Last=Start;
                for (int I=0; I<=240; ++I)
                {
                    const auto P=Art::pose(Id,0,0,0,I/240.f,0,Grip,Delay);
                    const FVector Edge=(P.Swing*Grip).TransformPosition(S.pivot);
                    bConnected &= ArsenalChecks::sound(P) && !P.bCartridge && FVector::Dist(Last,Edge)<14.;
                    bConnected &= P.Sleeve.GetTranslation().Equals(P.Palm.TransformPosition(S.wrist),.01);
                    bConnected &= P.Loop.GetTranslation().Equals(Art::Mounts::rightWrist(S),.01);
                    Last=Edge;
                }
                bConnected &= Last.Equals(Start,.01);
            }
            TestTrue(Name+TEXT(" strikes through centre at 130 ms"),bAligned);
            TestTrue(Name+TEXT(" keeps both wrists connected across the swing"),bConnected);
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArsenalGloveTest,"Lastwatch.Gameplay.ArsenalHands",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchArsenalGloveTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace M=Art::Mounts;
    Watch::Brush Hand[4];
    // The normal camera-relative reload roll, including its pivot and
    // translation. Keep the wrist to the left of the exposed shell rims.
    const FTransform Grip=M::around(FVector(19,16,-14),FRotator(8,-7.3,33),FVector(4.8,-1.4,1.6));
    for (int Id=1; Id<Watch::Arsenal::Count; ++Id)
    {
        const FString Name(UTF8_TO_TCHAR(Watch::Arsenal::get(Id).name));
        const bool bTool=Watch::Arsenal::melee(Id);
        const auto S=Art::sockets(Id);
        const FTransform Palm(S.supportFrame,S.support), Right(S.primaryFrame,S.grip);
        const FVector Root=Palm.TransformPosition(M::RootJoint), Tip=Palm.TransformPosition(M::TipJoint);
        const FVector Thumb=Palm.TransformPosition(M::ThumbJoint);
        const FVector Trigger=Right.TransformPosition(bTool ? M::RearJoint : M::IndexJoint);
        Art::hands(Hand[0],Hand[1],Hand[2],Hand[3],Id);
        bool bDrawn=true, bClear=true, bHinges=true, bTravel=true, bHidden=true, bRack=true;
        for (const Watch::Brush& Group : Hand)
        {
            bDrawn &= !Group.pieces.empty();
            for (const auto& Part : Group.pieces)
            {
                const FVector P=FVector(Part.x,Part.y,Part.z)*100.;
                const FVector Size=ArsenalChecks::extent(Part);
                bDrawn &= Part.sx>0 && Part.sy>0 && Part.sz>0 && !P.ContainsNaN() && !Size.ContainsNaN();
                if (!bTool) bClear &= FMath::Abs(P.Z+7.2)>Size.Z+.1 || FMath::Abs(P.Y-16.)>Size.Y+.1;
            }
        }
        double Open=0., Pull=0.;
        for (int F=0; F<=180; ++F)
        {
            const float T=F/180.f;
            const auto P=Art::pose(Id,0,bTool ? 0.f : T,0,bTool ? T : 0.f,0,Grip);
            bHinges &= P.Knuckles.TransformPosition(Root).Equals(P.Palm.TransformPosition(Root),.001)
                && P.Digits.TransformPosition(Tip).Equals(P.Knuckles.TransformPosition(Tip),.001)
                && P.Thumb.TransformPosition(Thumb).Equals(P.Palm.TransformPosition(Thumb),.001)
                && P.Trigger.TransformPosition(Trigger).Equals(Trigger,.001);
            const FQuat Curl=P.Knuckles.GetRotation().Inverse()*P.Digits.GetRotation();
            Open=FMath::Max(Open,Curl.GetAngle());
            Pull=FMath::Max(Pull,P.Trigger.GetRotation().GetAngle());
            if (bTool) continue;
            if (!P.bCartridge)
            {
                const FVector At=(P.Pack*Grip).TransformPosition(S.packGrip);
                bHidden &= At.Z < -.54*At.X-18.;
            }
            if (S.feed==Art::EFeed::Break && ((T>.176f && T<.252f) || (T>.53f && T<.596f)))
            {
                const FVector Cuff=(P.Palm*Grip).TransformPosition(S.wrist);
                const FVector Rim=(P.Pack*Grip).TransformPosition(S.port);
                bTravel &= Cuff.X>20 && Rim.X>20 && Rim.Y/Rim.X-Cuff.Y/Cuff.X>.15;
            }
            if (S.feed==Art::EFeed::Base && T>=.706f && T<=.745f)
            {
                // During the rack, keep the cuff out of the view of the
                // slide. Check the sculpted pads and their welts against the
                // central 4 cm of receiver, including their orientations.
                const bool bShort=Id==3 || Id==4;
                const FVector Cuff=(P.Palm*Grip).TransformPosition(S.wrist);
                const FVector Top=(P.Bolt*Grip).TransformPosition(M::point(bShort ? 400 : 356,0,14));
                bRack &= Cuff.X>15. && Top.X>20. && Top.Y/Top.X-Cuff.Y/Cuff.X>.21;
                double Nearest=-100.;
                const FVector Side=P.Digits.GetRotation().UnrotateVector(FVector::RightVector);
                for (const auto& Part : Hand[0].pieces)
                {
                    const double Radius=ArsenalChecks::support(Part,Side);
                    const FVector At=P.Digits.TransformPosition(FVector(Part.x,Part.y,Part.z)*100.);
                    Nearest=FMath::Max(Nearest,At.Y+Radius);
                }
                bRack &= Nearest<14. && Nearest>11.;
            }
        }
        TestTrue(Name+TEXT(" four articulated leather groups with a clear aim ray"),bDrawn && bClear);
        TestTrue(Name+TEXT(" thumb, index and finger chains stay pinned"),bHinges);
        TestTrue(Name+TEXT(" operating fingers release and compress"),Open>(bTool ? .02 : .7) && Pull>.012);
        if (!bTool)
            TestTrue(Name+TEXT(" load stays visible on screen and any split breech is exposed"),bTravel && bHidden);
        if (S.feed==Art::EFeed::Base)
            TestTrue(Name+TEXT(" exposes the bolt and keeps fingertip pads clear of the receiver"),bRack);
    }
    Art::hands(Hand[0],Hand[1],Hand[2],Hand[3],0);
    for (const auto& Group : Hand)
        TestTrue(TEXT("The starter retains its separate glove rig"),Group.pieces.empty());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArsenalFinishTest,"Lastwatch.Gameplay.ArsenalFinish",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchArsenalFinishTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace W=Art::Workshop;
    using V=FVector;
    Watch::Brush Parts[Art::Count];
    int32 PeakParts=0, PeakBatches=0;
    for (int32 Id=1; Id<Watch::Arsenal::Count; ++Id)
    {
        const FString Name(UTF8_TO_TCHAR(Watch::Arsenal::get(Id).name));
        if (Watch::Arsenal::melee(Id))
        {
            // The model must have a real edge at its animation contact,
            // even with the strip and socket details rotated into the hand.
            Art::make(Parts,Id,0,0);
            const V Contact=Art::sockets(Id).pivot;
            bool bEdge=false;
            for (const auto& P : Parts[Art::Fixed].pieces)
            {
                if (ArsenalChecks::glove(P.kind)) continue;
                const V Offset=Contact-V(P.x,P.y,P.z)*100.;
                const V Local=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Offset);
                const V Q=Local/(V(P.sx,P.sy,P.sz)*50.+V(.05));
                if (Q.GetAbs().GetMax()>1.) continue;
                if (P.kind==0 || (P.kind==2 && Q.SizeSquared()<=1.)) bEdge=true;
                const double Radius=P.kind==1 ? .5*(1.-Q.Z) : 1.;
                if (P.kind!=2 && Q.X*Q.X+Q.Y*Q.Y<=Radius*Radius) bEdge=true;
            }
            TestTrue(Name+TEXT(" has physical geometry at its contact point"),bEdge);
            continue;
        }
        bool bAttached=true, bMatte=true;
        for (int32 Barrel=0; Barrel<3; ++Barrel)
        {
            Art::make(Parts,Id,Barrel,0);
            const auto S=Art::sockets(Id,Barrel);
            Watch::Brush Marks;
            W::Pen G{Marks};
            W::ferrule(G,Id,Barrel,float(S.muzzle.X*10.),W::finish(Id));
            const auto& Group=Parts[S.feed==Art::EFeed::Break ? Art::Bolt : Art::Fixed].pieces;
            const int32 Count=int32(Marks.pieces.size()), Base=int32(Group.size())-Count;
            if (Base<=0 || Count<=0) return false;
            TSet<uint32> Existing, Additional;
            auto Key=[](const Watch::Piece& P) { return (uint32(P.kind)<<24)|P.rgb; };
            for (int32 I=0; I<Base; ++I)
                if (!Group[I].glow) Existing.Add(Key(Group[I]));
            // Grow the connected set from the base using a 0.5 mm bound.
            // A floating scratch and an orphaned group both fail.
            TArray<bool> Bound;
            Bound.Init(false,Count);
            for (int32 Pass=0; Pass<Count; ++Pass)
            {
                bool bChanged=false;
                for (int32 I=0; I<Count; ++I)
                {
                    if (Bound[I]) continue;
                    const auto& P=Group[Base+I];
                    bMatte &= !P.glow && P.rgb==Marks.pieces[I].rgb && P.kind==Marks.pieces[I].kind;
                    if (!Existing.Contains(Key(P))) Additional.Add(Key(P));
                    const V Extent=ArsenalChecks::extent(P)+V(.05);
                    for (int32 J=0; J<Base+Count; ++J)
                    {
                        if (J>=Base && !Bound[J-Base]) continue;
                        const auto& Other=Group[J];
                        if (ArsenalChecks::glove(Other.kind)) continue;
                        const V D=V(P.x-Other.x,P.y-Other.y,P.z-Other.z)*100.;
                        if ((D.GetAbs()-Extent-ArsenalChecks::extent(Other)).GetMax()>0.) continue;
                        Bound[I]=true;
                        bChanged=true;
                        break;
                    }
                }
                if (!bChanged) break;
            }
            for (bool Value : Bound) bAttached &= Value;
            PeakParts=FMath::Max(PeakParts,Count);
            PeakBatches=FMath::Max(PeakBatches,Additional.Num());
        }
        TestTrue(Name+TEXT(" has contiguous trim on the correct barrel group"),bAttached && bMatte);
    }
    AddInfo(FString::Printf(TEXT("Peak barrel finish %d instances and %d new shape/pigment pairs"),PeakParts,PeakBatches));
    TestTrue(TEXT("Forward repairs stay within the detail budget"),PeakParts<=18 && PeakBatches<=6);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGloveContactTest,"Lastwatch.Gameplay.HandSculpture",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGloveContactTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace Shape=Watch::Sculpt;
    namespace Rifle=Watch::SalvageRifle;
    using ArsenalChecks::inside;
    for (int Id=0;Id<Watch::Arsenal::Count;++Id)
    {
        const FString Label=UTF8_TO_TCHAR(Watch::Arsenal::get(Id).name);
        Watch::Brush Parts[Art::Count], RightArm, Tips, Roots, Thumb, Index;
        Art::make(Parts,Id,0,0,0,&RightArm);
        const auto S=Art::sockets(Id);
        const auto& Sleeve=Parts[Art::Sleeve];
        const auto& Rear=Watch::Arsenal::melee(Id) ? Parts[Art::Loop]:RightArm;
        auto& Palm=Parts[Art::Palm];
        if (Id==0)
        {
            Rifle::fingers(Palm,false);
            Rifle::knuckles(Roots);
            Rifle::fingers(Tips,true);
            Rifle::thumb(Thumb);
            Rifle::trigger(Index);
        }
        else Art::hands(Tips,Roots,Thumb,Index,Id);
        bool Wrist=true;
        for (const auto* Arm:{&Sleeve,&Rear})
        {
            const FVector Seam(-5.35,0,0);
            Wrist &= inside(*Arm,FVector::ZeroVector,Shape::WristCuff) &&
                inside(*Arm,Seam,Shape::Forearm) && inside(*Arm,Seam,Shape::WristCuff);
        }
        const FVector Socket=Id ? S.wrist:FVector(44.2,9.85,-25.15);
        Wrist &= inside(Palm,Socket,Shape::GlovePalm);
        TestTrue(Label+TEXT(" two coats, overlapping cuffs and covered wrist pin"),Wrist);
        const auto Local=FTransform(S.supportFrame,S.support);
        bool Linked=true;
        for (int I=0;I<4;++I)
        {
            const double X=Id ? -2.6+1.95*I:46.02+1.985*I;
            const FVector Base=Id ? Local.TransformPosition(FVector(X,-1.85,-3.4)):
                                    FVector(X,13.42,-20.3);
            const FVector Hinge=Id ? Local.TransformPosition(FVector(X,2.7,-2.7)):
                                     FVector(X,18.225,-19.75);
            Linked &= inside(Roots,Base,Shape::Finger) && inside(Roots,Hinge,Shape::Finger)
                && inside(Tips,Hinge,Shape::Finger);
            if (!Id) Linked &= inside(Palm,Base,Shape::Finger);
        }
        const auto At=Id ? Local.TransformPosition(Art::Mounts::ThumbJoint):FVector(46.67,11.51,-18.87);
        Linked &= inside(Thumb,At,Shape::Finger);
        if (!Watch::Arsenal::melee(Id))
        {
            const auto Pin=Id ? FTransform(S.primaryFrame,S.grip).TransformPosition(Art::Mounts::IndexJoint):
                                FVector(24.2,19.2,-20.1);
            Linked &= inside(Index,Pin,Shape::Finger);
        }
        TestTrue(Label+TEXT(" articulated leather physically covers all of its finger hinges"),Linked);
        int Pads=0;
        for (const auto& P:Tips.pieces) if (P.kind==Shape::FingerPad) ++Pads;
        TestEqual(Label+TEXT(" four individually rounded tips"),Pads,4);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSlideFitTest,"Lastwatch.Gameplay.PistolSlideFit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSlideFitTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    for (const int Id:{3,4})
    {
        Watch::Brush Parts[Art::Count],Tips,Roots,Thumb,Index;
        Art::make(Parts,Id,0,0);
        Art::hands(Tips,Roots,Thumb,Index,Id);

        // Work in the slide frame in centimetres. The side tab and the
        // three pieces of its fastener stand further out than the slide.
        struct FStop { FVector At,Half; FQuat Turn; bool Round; };
        TArray<FStop> Raised;
        for (const auto& P:Parts[Art::Bolt].pieces)
        {
            if (P.y>=.119f) continue;
            Raised.Add(FStop{FVector(P.x,P.y,P.z)*100.,FVector(P.sx,P.sy,P.sz)*50.,
                             FRotator(P.pitch,P.yaw,P.roll).Quaternion(),P.kind==3});
        }
        TArray<FVector> Points;
        for (const auto& P:Tips.pieces)
        {
            if (!ArsenalChecks::glove(P.kind)) continue;
            const auto R=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
            const FVector Centre=FVector(P.x,P.y,P.z)*100.;
            const FVector Scale=FVector(P.sx,P.sy,P.sz)*100.;
            for (const auto& Node:ArsenalChecks::profile(P.kind).Nodes)
                Points.Add(Centre+R.RotateVector(Scale*Node.P));
        }
        TestTrue(TEXT("Found the tab, fastener and eight shaped fingertip sections"),
                 Raised.Num()>=5 && Points.Num()>8000);
        double Tight=1.e3,Loose=-1.e3;
        for (int I=665;I<=785;++I)
        {
            const auto Pose=Art::pose(Id,0,I*.001f,0,0,0,FTransform::Identity);
            const FTransform Relative=Pose.Digits*Pose.Bolt.Inverse();
            double Clearance=1.e3;
            for (const FVector& P:Points)
            {
                const FVector Local=Relative.TransformPosition(P);
                if (Local.Y<10.) continue;
                for (const auto& Stop:Raised)
                {
                    const auto V=Stop.Turn.UnrotateVector(Local-Stop.At);
                    const double Gap=Stop.Round ?
                        FMath::Max(FMath::Abs(V.Z)-Stop.Half.Z,V.Size2D()-Stop.Half.X) :
                        (V.GetAbs()-Stop.Half).GetMax();
                    Clearance=FMath::Min(Clearance,Gap);
                }
            }
            Tight=FMath::Min(Tight,Clearance);
            if (I>=706 && I<=745) Loose=FMath::Max(Loose,Clearance);
        }
        AddInfo(FString::Printf(TEXT("Pistol %d  closest approach %.3f mm, largest held gap %.3f mm"),
            Id,Tight*10.,Loose*10.));
        TestTrue(TEXT("Fingertips clear the protruding screw during approach and release"),Tight>-.09);
        TestTrue(TEXT("Leather remains in contact with the slide as it moves"),Loose<.08);
    }
    return true;
}
#endif
