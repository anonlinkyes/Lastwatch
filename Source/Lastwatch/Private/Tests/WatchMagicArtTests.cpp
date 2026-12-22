#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchMagicArt.h"
#include "../../SpellPractice.h"
#include "../../SculptSurface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMagicArtTest, "Lastwatch.Gameplay.MagicArt",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchMagicArtTest::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    Watch::Brush Parts[Art::JointCount];
    Art::hand(Parts);
    bool bWhole=true, bSound=true, bCast=true, bFinite=true, bTouches=true;
    for (const Watch::Brush& Part : Parts) bWhole &= !Part.pieces.empty();
    FTransform Bones[Art::JointCount];
    int Samples=0;
    const FVector Target(1260,-125,145);
    double Closest=1.e6;
    auto Emit=[&](int32 Index,const FTransform& Pose)
    {
        ++Samples;
        bSound &= Index>=0 && Index<Art::SwatchCount && Pose.IsValid() && Pose.GetScale3D().GetMin()>0.;
        Closest=FMath::Min(Closest,FVector::Dist(Pose.GetTranslation(),Target));
    };

    for (int Id=0; Id<Watch::Resonance::SpellCount; ++Id)
    {
        Closest=1.e6;
        const bool bWard=Watch::Resonance::spell(Id).element==0;
        FVector Last=Art::pose(Bones,Id,0.f);
        for (int Step=0; Step<=120; ++Step)
        {
            Samples=0;
            const float T=Step/120.f;
            const FVector Source=Art::pose(Bones,Id,T);
            bWhole &= FVector::Dist(Last,Source)<8.;
            Last=Source;
            for (const auto& Bone : Bones) bWhole &= Bone.IsValid();
            bWhole &= Bones[Art::Forearm].GetTranslation().Equals(Bones[Art::Palm].GetTranslation(),.01);
            constexpr double Lengths[]={4.06,4.33,3.87,3.12};
            for (int I=0; I<4; ++I)
            {
                const FVector End=Bones[Art::Pointer+I].TransformPosition(FVector(0,0,Lengths[I]));
                bWhole &= End.Equals(Bones[Art::PointerTip+I].GetTranslation(),.01);
            }
            bWhole &= Bones[Art::Thumb].TransformPosition(FVector(0,0,4.4))
                      .Equals(Bones[Art::ThumbTip].GetTranslation(),.01);
            Art::spell(Emit,Id,T,Source,Target);
            if (Step==17) bCast &= Samples>0;
            if (T>=Art::SpellTime) bFinite &= Samples==0;
            bSound &= Samples<132;
        }
        if (!bWard) bTouches &= Closest<.01;
        Samples=0;
        Art::spell(Emit,Id,.55f,FVector::ZeroVector,Target,false);
        bFinite &= Samples==0;
        Art::ward(Emit,Id,1.5f,3.f,FVector::ZeroVector);
        bCast &= bWard ? Samples>0 : Samples==0;
        Samples=0;
        Art::ward(Emit,Id,0,3.f,FVector::ZeroVector);
        bFinite &= Samples==0;
    }
    for (int I=1; I<=3; ++I)
    {
        Samples=0;
        Art::roundHit(Emit,I,.12f,Target);
        bCast &= Samples>0;
        Samples=0;
        Art::roundHit(Emit,I,Art::HitTime,Target);
        bFinite &= Samples==0;
    }
    for (int Id : {3,7})
    {
        Samples=0;
        Art::chain(Emit,Id,.12f,FVector::ZeroVector,Target);
        bCast &= Samples>0;
        Samples=0;
        Art::chain(Emit,Id,Art::ChainTime,FVector::ZeroVector,Target);
        bFinite &= Samples==0;
    }
    bool bReturns=true;
    for (int Id : {8,9})
    {
        double Furthest=0.;
        auto Track=[&](int32 Index,const FTransform& Pose)
        {
            Emit(Index,Pose);
            if (Index==Art::SwatchCount-1)
                Furthest=FMath::Max(Furthest,Pose.GetTranslation().X);
        };
        Art::spell(Track,Id,.155f,FVector::ZeroVector,Target);
        bReturns &= Furthest>1200.;
        Furthest=0.;
        Art::spell(Track,Id,.391f,FVector::ZeroVector,Target);
        bReturns &= Furthest>0. && Furthest<200.;
        Samples=0;
        Art::spell(Emit,Id,.33f,FVector::ZeroVector,Target,false);
        bReturns &= Samples==0;
    }
    Closest=1.e6;
    Samples=0;
    Art::mend(Emit,.73f,FVector(990,-150,135),Target);
    bReturns &= Closest<.01 && Samples>1;
    Samples=0;
    Art::mend(Emit,Art::SpellTime,FVector::ZeroVector,Target);
    bFinite &= Samples==0;
    TestTrue(TEXT("Life pulses return from confirmed hits and mending reaches an ally"),bReturns);
    TestTrue(TEXT("All casting fingers and wrist joints remain connected"),bWhole);
    TestTrue(TEXT("Each spell, round, ward and arc submits an effect"),bCast);
    TestTrue(TEXT("Offensive spells reach the supplied hit"),bTouches);
    TestTrue(TEXT("Effects fit shared instance batches and have valid transforms"),bSound);
    TestTrue(TEXT("Expired effects and missed shots leave no impact"),bFinite);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCastingFitTest, "Lastwatch.Gameplay.CastingFit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCastingFitTest::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    namespace Shape=Watch::Sculpt;
    Watch::Brush Parts[Art::JointCount];
    Art::hand(Parts);

    // Test each joint on both sides of the hinge. The winding of the
    // actual fitted hide around the pin catches an undersized pad even
    // if the two animation transforms meet perfectly.
    Shape::FModel Models[Shape::LibraryEnd-Shape::GlovePalm];
    auto Covers=[&](int Bone,int Kind,FVector Pin)
    {
        auto& Surface=Models[Kind-Shape::GlovePalm];
        if (Surface.Nodes.IsEmpty()) Surface.Build(Kind);
        for (const auto& P:Parts[Bone].pieces)
        {
            if (P.kind!=Kind) continue;
            const auto Turn=FRotator(P.pitch,P.yaw,P.roll);
            const auto Q=Turn.UnrotateVector(Pin*.01-FVector(P.x,P.y,P.z))/FVector(P.sx,P.sy,P.sz);
            if (Q.GetAbs().GetMax()>.5) continue;
            double Angle=0.;
            for (const auto& Face:Surface.Triangles)
            {
                const auto A=(Surface.Nodes[Face.X].P-Q).GetSafeNormal();
                const auto B=(Surface.Nodes[Face.Y].P-Q).GetSafeNormal();
                const auto C=(Surface.Nodes[Face.Z].P-Q).GetSafeNormal();
                Angle+=2.*FMath::Atan2(A|(B^C),1.+(A|B)+(B|C)+(C|A));
            }
            if (FMath::Abs(Angle)>3.99*UE_PI) return true;
        }
        return false;
    };
    const FVector Zero=FVector::ZeroVector;
    TestTrue(TEXT("Sleeve and cuff project past the wrist seam"),
        Covers(Art::Forearm,Shape::Forearm,FVector(-5,0,0)) &&
        Covers(Art::Forearm,Shape::WristCuff,FVector(-5,0,0)) &&
        Covers(Art::Forearm,Shape::WristCuff,Zero) && Covers(Art::Palm,Shape::GlovePalm,Zero));

    constexpr int Knuckles[]={Art::Thumb,Art::Pointer,Art::Middle,Art::Ring,Art::Little};
    constexpr int Tips[]={Art::ThumbTip,Art::PointerTip,Art::MiddleTip,Art::RingTip,Art::LittleTip};
    constexpr double Ends[]={3.4,4.23,4.53,4.14,3.32};
    FTransform Bones[Art::JointCount];
    Art::pose(Bones,0,.14f);
    for (int I=0; I<5; ++I)
    {
        const int K=Knuckles[I], D=Tips[I];
        const FVector Root=Bones[Art::Palm].InverseTransformPosition(Bones[K].GetTranslation());
        const FVector Bend=Bones[K].InverseTransformPosition(Bones[D].GetTranslation());
        TestTrue(*FString::Printf(TEXT("Fitted leather bridges both joints of digit %d"),I),
            Covers(Art::Palm,I ? Shape::GlovePalm:Shape::ThumbWeb,Root) &&
            Covers(K,Shape::Finger,Zero) && Covers(K,Shape::Finger,Bend) &&
            Covers(D,Shape::FingerPad,Zero) && Covers(D,Shape::FingerPad,FVector(.26,0,Ends[I])));
    }

    double Gap=100., Peak=0.;
    for (int Id=0; Id<Watch::Resonance::SpellCount; ++Id)
    {
        FVector Last[5]={};
        for (int Step=0; Step<=152; ++Step)
        {
            const float T=Step/240.f;
            const FVector Launch=Art::pose(Bones,Id,T);
            const auto& Palm=Bones[Art::Palm];
            if (!Palm.InverseTransformPosition(Launch).Equals(FVector(4.8,0,10.2),.001) ||
                !Bones[Art::Forearm].GetScale3D().Equals(FVector::OneVector))
            {
                AddError(TEXT("Cast lost its hand socket or scaled the fitted cuff"));
                return false;
            }
            FVector Pin[5][3];
            for (int I=0; I<5; ++I)
            {
                const auto& Tip=Bones[Tips[I]];
                Pin[I][0]=Bones[Knuckles[I]].GetTranslation();
                Pin[I][1]=Tip.GetTranslation();
                Pin[I][2]=Tip.TransformPosition(FVector(.26,0,Ends[I]));
                const auto End=Palm.InverseTransformPosition(Pin[I][2]);
                if (Step) Peak=FMath::Max(Peak,FVector::Dist(End,Last[I]));
                Last[I]=End;
                for (int J=0; J<I; ++J)
                    for (int A=0; A<2; ++A)
                        for (int B=0; B<2; ++B)
                        {
                            FVector M,N;
                            FMath::SegmentDistToSegment(Pin[I][A],Pin[I][A+1],Pin[J][B],Pin[J][B+1],M,N);
                            Gap=FMath::Min(Gap,FVector::Dist(M,N));
                        }
            }
        }
    }
    AddInfo(FString::Printf(TEXT("All signs at 240 Hz, nearest finger axes %.2f mm, peak tip travel %.2f mm"),10.*Gap,10.*Peak));
    TestTrue(TEXT("Adjacent digits stay apart through sign, cast and recovery"),Gap>2.11);
    TestTrue(TEXT("A fingertip moves less than 11 mm per sample in palm space"),Peak<1.1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCastingSealTest,"Lastwatch.Gameplay.CastingSeal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCastingSealTest::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    namespace Book=Watch::Resonance;
    namespace Lessons=Watch::SpellPractice;
    Watch::Brush Parts[Art::JointCount];
    Art::hand(Parts);

    // Locate the inset wells in the physical plate. Each earned light
    // must be seated over one of those wells, in left-to-right order.
    TArray<FVector> Wells;
    for(const auto& P:Parts[Art::Palm].pieces)
        if(P.kind==3 && P.sx>.0045f && P.sx<.005f && P.sz<.0015f && P.z<.036f)
            Wells.Add(FVector(P.x,P.y,P.z)*100.);
    Wells.Sort([](const FVector& A,const FVector& B){return A.Y<B.Y;});
    if(Wells.Num()!=Lessons::Needed)
    {
        AddError(TEXT("Expected one metal setting per mark"));
        return false;
    }

    FTransform Bones[Art::JointCount];
    bool bStuds=true,bCircuit=true,bSigns=true,bFits=true;
    int32 Peak=0;
    int32 Basic[Book::Schools]={};
    const FTransform Camera(FRotator(29,133,12),FVector(2779,-755,154));
    for(int Id=0;Id<Book::SpellCount;++Id)
    {
        const int School=Book::spell(Id).element;
        Art::pose(Bones,Id,.18f);
        const FTransform Palm=Bones[Art::Palm]*Camera;
        for(int N=0;N<=Lessons::Needed+2;++N)
        {
            Lessons::Record Record;
            const int Learned=FMath::Min(N,Lessons::Needed);
            Record.marks[School]=Learned;
            const bool bCharged=N==Lessons::Needed+1;
            if(bCharged) Record.ready=School;
            if(N==Lessons::Needed+2)
            {
                Record.ready=(School+1)%Book::Schools;
                Record.marks[Record.ready]=Lessons::Needed;
            }
            int Marks=0,Strokes=0,Rim=0;
            auto Sample=[&](int32 Hue,const FTransform& Piece)
            {
                const auto Local=Palm.InverseTransformPosition(Piece.GetTranslation());
                if(FMath::IsNearlyEqual(Local.X,-3.22,.01))
                {
                    bStuds &= Marks<Wells.Num() && Hue==School &&
                        Local.Equals(Wells[Marks]-FVector(.08,0,0),.002);
                    ++Marks;
                }
                else if(Local.X<-3.3)
                {
                    ++Strokes;
                    bSigns &= Hue==School;
                }
                else ++Rim;
            };
            Art::insignia(Sample,Id,.18f,Palm,Record);
            bStuds &= Marks==Learned;
            bCircuit &= bCharged ? Rim>=16:Rim==0;
            if(N==0 && Id==Book::atPage(School,0)) Basic[School]=Strokes;
            bSigns &= Strokes>=3 && (Id==Book::atPage(School,0) || Strokes>Basic[School]);
        }

        // Check the bounds of every luminous facet, including the
        // wrist roll into and out of release, in a rotated world frame.
        Lessons::Record Record;
        Record.ready=School;
        Record.marks[School]=Lessons::Needed;
        for(int Frame=0;Frame<=80;++Frame)
        {
            const float Age=Frame/120.f;
            Art::pose(Bones,Id,Age);
            const FTransform Anchor=Bones[Art::Palm]*Camera;
            int32 Count=0;
            auto Bounds=[&](int32 Slot,const FTransform& Piece)
            {
                ++Count;
                bFits &= Slot>=0 && Slot<Art::SwatchCount && Piece.IsValid() &&
                         Piece.GetScale3D().GetMin()>0.;
                for(int I=0;I<8;++I)
                {
                    const auto Point=Piece.TransformPosition(FVector(I&1 ? 50:-50,I&2 ? 50:-50,I&4 ? 50:-50));
                    const auto Local=Anchor.InverseTransformPosition(Point);
                    const auto View=Camera.InverseTransformPosition(Point);
                    bFits &= FMath::Square(Local.Y/3.4)+FMath::Square((Local.Z-5.4)/2.75)<1. &&
                             Local.X>-3.55 && Local.X<-3. && View.X>22. && View.Y<-.13*View.X;
                }
            };
            Art::insignia(Bounds,Id,Age,Anchor,Record);
            Peak=FMath::Max(Peak,Count);
            if(Frame==0 || Age>=Art::HandTime) bFits &= Count==0;
            if(Age>.17f && Age<.38f) bFits &= Count>20;
        }
    }
    TestTrue(TEXT("Each earned mark fills exactly one inset on the plate"),bStuds);
    TestTrue(TEXT("Only the selected school's readied gift closes the rim"),bCircuit);
    TestTrue(TEXT("Each advanced sign extends the basic sign in its school color"),bSigns);
    TestTrue(TEXT("Seal stays on the palm, away from aim, within 40 existing-slot instances"),bFits && Peak<=40);
    return true;
}
#endif
