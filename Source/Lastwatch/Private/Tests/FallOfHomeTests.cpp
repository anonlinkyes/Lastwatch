#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FallOfHome.h"
#include "../../SculptSurface.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFallOfHomeSetTest, "Lastwatch.Gameplay.Prologue.Stage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFallOfHomeSetTest::RunTest(const FString&)
{
    namespace Film = FallOfHome;
    TArray<Watch::Brush> Groups;
    Groups.SetNum(Film::Count);
    Film::Build(Groups.GetData());
    int32 Pieces = 0;
    bool bValid = true;
    int32 Faces=0,Hands=0;
    for (int32 Index=0;Index<Groups.Num();++Index)
    {
        const auto& Group=Groups[Index];
        const bool Kit=Index>=Film::Keeper && Index<=Film::Grip;
        const bool Beast=Index>=Film::Body && Index<=Film::TalonR;
        const bool Glove=Index==Film::Palm || Index==Film::Fingers;
        bValid &= !Group.pieces.empty();
        for (const auto& Piece : Group.pieces)
        {
            ++Pieces;
            const bool Profile=((Beast && Piece.kind>=Watch::Sculpt::Skull) ||
                                ((Glove || Kit) && Piece.kind>=Watch::Sculpt::GlovePalm)) &&
                Piece.kind<Watch::Sculpt::LibraryEnd &&
                Watch::Sculpt::fromCode(Watch::Sculpt::shapeCode(Piece.kind))==Piece.kind;
            Faces+=Index==Film::KitFace && Piece.kind==Watch::Sculpt::KeeperFace;
            Hands+=(Index==Film::Stop || Index==Film::Grip) && Piece.kind==Watch::Sculpt::GlovePalm;
            bValid &= Piece.kind >= 0 && (Piece.kind < 4 || Profile) && Piece.rgb <= 0xffffffu &&
                      Piece.sx > 0 && Piece.sy > 0 && Piece.sz > 0 &&
                      FMath::IsFinite(Piece.x + Piece.y + Piece.z + Piece.sx + Piece.sy + Piece.sz +
                                      Piece.pitch + Piece.yaw + Piece.roll);
        }
    }
    TestTrue(TEXT("Kit uses the shared face and both hand profiles"),Faces==1 && Hands==2);
    TestTrue(TEXT("Every section has renderable geometry"),bValid && Pieces > 1800);
    Film::Build(Groups.GetData());
    for (const auto& Group : Groups) Pieces -= int32(Group.pieces.size());
    TestTrue(TEXT("Rebuilding the prologue does not duplicate pieces"),Pieces == 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFerryGiantFit,"Lastwatch.Gameplay.Prologue.Landing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFerryGiantFit::RunTest(const FString&)
{
    namespace Film=FallOfHome;
    namespace Form=Watch::Sculpt;
    TArray<Watch::Brush> Parts;
    Parts.SetNum(Film::Count);
    Film::Build(Parts.GetData());

    // Independently evaluate every profile in the two hands, talons
    // and feet, including parts outside the abbreviated contact hull.
    TArray<FVector> Templates[Form::LibraryEnd];
    TArray<FVector> Points[Film::Count];
    const auto Gather=[&](int Joint)
    {
        for(const auto& P:Parts[Joint].pieces)
        {
            const FVector At(P.x,P.y,P.z),Size(P.sx,P.sy,P.sz);
            const FQuat Turn=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
            if(P.kind<Form::Skull)
            {
                for(int Corner=0;Corner<8;++Corner)
                {
                    const FVector Sign(Corner&1 ? -.5 : .5,Corner&2 ? -.5 : .5,Corner&4 ? -.5 : .5);
                    Points[Joint].Add(100.*(At+Turn.RotateVector(Sign*Size)));
                }
                continue;
            }
            if(P.kind>=Form::LibraryEnd) continue;
            auto& Nodes=Templates[P.kind];
            if(Nodes.IsEmpty()) Form::Samples(P.kind,Nodes);
            for(const FVector& Dot:Nodes)
                Points[Joint].Add(100.*(At+Turn.RotateVector(Dot*Size)));
        }
    };
    for(int Joint:{Film::ClawL,Film::ClawR,Film::TalonL,Film::TalonR,Film::FootL,Film::FootR})
        Gather(Joint);
    Film::FFrame Frame;
    const auto Lowest=[&](int Joint)
    {
        const auto& Pose=Frame.Pose[Joint];
        const FVector Axis=Pose.GetRotation().UnrotateVector(FVector::UpVector)*Pose.GetScale3D();
        double Depth=1.e6;
        for(const FVector& Dot:Points[Joint]) Depth=FMath::Min(Depth,FVector::DotProduct(Dot,Axis));
        return Depth+Pose.GetLocation().Z;
    };
    double Worst=1.e6,LoadError=0.,SoleError=0.;
    for(int Index=0;Index<462;++Index)
    {
        const float Seconds=6.23f+Index/24.f;
        Film::Sample(Seconds,Frame);
        for(int Side=0;Side<2;++Side)
        {
            const double Hand=FMath::Min(Lowest(Film::ClawL+Side),Lowest(Film::TalonL+Side));
            Worst=FMath::Min(Worst,Hand);
            if(!Side && Seconds>18.27f) LoadError=FMath::Max(LoadError,FMath::Abs(Hand-.3));
            const int Foot=Film::FootL+Side;
            SoleError=FMath::Max(SoleError,FMath::Abs(Lowest(Foot)-Frame.Pose[Foot].GetLocation().Z));
        }
    }
    AddInfo(FString::Printf(TEXT("Lowest claw %.3f cm. Loaded palm error %.3f cm. Sole error %.3f cm."),
        Worst,LoadError,SoleError));
    TestTrue(TEXT("Walking claws clear the landing and the kneeling hand stays braced"),
        Worst>=-.015 && LoadError<.05);
    TestTrue(TEXT("All foot poses bring the sole down exactly to the step"),SoleError<.02);

    const auto Number=[&](int Joint,int Kind)
    {
        int N=0;
        for(const auto& P:Parts[Joint].pieces) N+=P.kind==Kind;
        return N;
    };
    TestTrue(TEXT("A moving clock scale, curved antlers and four independent nail forms per hand"),
        Parts[Film::Blades].pieces.size()>=32 && Number(Film::Mask,Form::Horn)>=4 &&
        Number(Film::TalonL,Form::Claw)==4 && Number(Film::TalonR,Form::Claw)==4);
    TestTrue(TEXT("The observer's left hand has a cuff and a full set of fingers at the transfer"),
        Number(Film::Palm,Form::GlovePalm)==1 && Number(Film::Palm,Form::WristCuff)==1 &&
        Number(Film::Fingers,Form::FingerPad)==4);

    // At full contraction neither brass shutter should pass through the
    // lens. Use oriented bounds, including the thin rotating brass rim.
    Gather(Film::Iris);
    Gather(Film::LidTop);
    Gather(Film::LidBottom);
    Film::Sample(19.165f,Frame);
    const auto MaskPoint=[&](int Joint,FVector Point)
    {
        return Frame.Pose[Film::Mask].InverseTransformPosition(Frame.Pose[Joint].TransformPosition(Point));
    };
    double Front=0.,Rear=-1.e6;
    for(const auto& Dot:Points[Film::Iris]) Front=FMath::Min(Front,MaskPoint(Film::Iris,Dot).X);
    for(const int Lid:{Film::LidTop,Film::LidBottom})
        for(const auto& Dot:Points[Lid]) Rear=FMath::Max(Rear,MaskPoint(Lid,Dot).X);
    TestTrue(TEXT("A physical gap separates the shutters and the moving iris"),Front-Rear>.5);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFallOfHomeTimelineTest, "Lastwatch.Gameplay.Prologue.Timeline",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFallOfHomeTimelineTest::RunTest(const FString&)
{
    namespace Film = FallOfHome;
    Film::FFrame A, B;
    auto Centered = [&](int32 Group, double Cosine)
    {
        const FVector Aim = (A.Pose[Group].GetLocation()-A.Eye).GetSafeNormal();
        return FVector::DotProduct(Aim,A.View.Vector()) > Cosine;
    };
    Film::Sample(1.45f,A);
    TestTrue(TEXT("The opening frames the miniature ferry"),Centered(Film::Boat,.98) && A.Black == 0);
    const FTransform FirstRoof=A.Pose[Film::RoofL];
    Film::Sample(4.71f,A);
    const auto& Runner=A.Pose[Film::KitFace];
    const FVector ToObserver=(A.Eye-Runner.GetLocation()).GetSafeNormal();
    TestTrue(TEXT("Kit turns back in frame at the second alarm"),
        Centered(Film::KitFace,.97) && Centered(Film::Stop,.94) && Centered(Film::Grip,.94) &&
        FVector::DotProduct(Runner.GetRotation().GetForwardVector(),ToObserver)>.93 &&
        FString(A.Subtitle).Contains(TEXT("Kit")) && A.Lights[5].Intensity>0);
    bool bChain=true;
    for(int32 Step=0;Step<=120;++Step)
    {
        Film::Sample(3.6f+Step*.022f,B);
        FVector Pin=B.Pose[Film::Grip].TransformPosition(FVector(0,0,-2.4));
        for(int32 Link=Film::Chain0;Link<=Film::Chain6;++Link)
        {
            bChain &= B.Pose[Link].GetLocation().Equals(Pin,.01);
            Pin=B.Pose[Link].TransformPosition(FVector(0,0,-25));
        }
        bChain &= Pin.Z>3 && Pin.Z<8;
    }
    TestTrue(TEXT("The links are paired end to end and scrape the landing"),bChain);
    Film::Sample(5.43f,B);
    const FQuat ClosedGate=B.Pose[Film::GateL].GetRotation();
    TestTrue(TEXT("Only the left house has collapsed at the first crash"),
        FirstRoof.GetLocation().Z-B.Pose[Film::RoofL].GetLocation().Z > 300. &&
        A.Pose[Film::RoofR].Equals(B.Pose[Film::RoofR]));
    Film::Sample(6.81f,A);
    const FVector Bell = A.Pose[Film::Bell].TransformPosition(FVector(0,0,-113));
    const FVector Iris = A.Pose[Film::Iris].GetLocation();
    const double Gap = FVector::DotProduct((Bell-A.Eye).GetSafeNormal(),(Iris-A.Eye).GetSafeNormal());
    TestTrue(TEXT("The tumbling bell clears the eye as the gate opens"),Gap < .993);
    TestTrue(TEXT("The gate burst fades to a readable exposure during the reveal"),
        A.Lights[3].Intensity > 80 && A.Lights[3].Intensity < 400);
    Film::Sample(10.42f,B);
    TestTrue(TEXT("The other side is visible as the smaller lights follow Kit off to the right"),
        B.Pose[Film::TearR].GetScale3D().Y>.99 &&
        B.Pose[Film::ScoutA].GetLocation().Y>A.Pose[Film::ScoutA].GetLocation().Y+30 &&
        B.Pose[Film::ScoutB].GetLocation().Y>A.Pose[Film::ScoutB].GetLocation().Y+20);
    const FVector First=B.Pose[Film::ScoutA].GetLocation(), Second=B.Pose[Film::ScoutB].GetLocation();
    TestTrue(TEXT("The scouts crest the ramp separately inside the gate before turning into the firelight"),
        First.Z>45 && Second.Z>45 && Second.Y-First.Y>50 && Second.Y<370 &&
        FVector::DotProduct((First-B.Eye).GetSafeNormal(),(Second-B.Eye).GetSafeNormal())<.9996);
    Film::Sample(8.55f,A);
    TestTrue(TEXT("The second roof and gate give way as the viewer hits the ground"),
        A.Pose[Film::RoofR].GetLocation().Z < 190 && A.Pose[Film::Lintel].GetLocation().Z < 95 &&
        A.Eye.Z < 70 && A.Pose[Film::GateL].GetRotation().AngularDistance(ClosedGate) > 1.);
    for (int32 I = 0; I < 4; ++I)
    {
        const float Time = 9.4f+1.7f*I;
        Film::Sample(Time,A);
        Film::Sample(Time+.21f,B);
        const int32 Foot = Film::FootL+(I%2);
        TestTrue(TEXT("Each audible footfall coincides with a planted foot"),
            FMath::Abs(A.Pose[Foot].GetLocation().Z) < .01 && A.Pose[Foot].Equals(B.Pose[Foot],.001));
    }
    Film::Sample(19.86f,A);
    Film::Sample(14.48f,B);
    const double Separation = FVector::Dist(A.Eye,A.Pose[Film::Iris].GetLocation());
    TestTrue(TEXT("A close, motionless stare follows the approach"),
        Centered(Film::Iris,.995) && Separation > 150 && Separation < 420 &&
        A.Pose[Film::Mask].GetLocation().Z < B.Pose[Film::Mask].GetLocation().Z-180.);
    Film::Sample(20.62f,B);
    TestTrue(TEXT("A small answer in the glove precedes the strike without a second full flash"),
        A.Pose[Film::Brace].GetScale3D().X<.01 && B.Pose[Film::Brace].GetScale3D().X>.75 &&
        B.Flash==0 && B.Lights[5].Intensity>0 && B.Lights[5].Intensity<.1f);
    Film::Sample(24.73f,A);
    Film::Sample(25.355f,B);
    TestTrue(TEXT("Raised claw sweeps at the camera before displacement"),
        A.Pose[Film::ClawR].GetLocation().Z > 550 && !A.Flash && B.Flash > .2f &&
        FVector::Dist(B.Pose[Film::ClawR].GetLocation(),B.Eye) < 230.);
    Film::Sample(25.55f,A);
    Film::Sample(Film::Duration,B);
    TestTrue(TEXT("A single flash resolves before control returns"),A.Flash > .95f && B.Flash == 0 && B.Black > .99f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFallOfHomeMotionTest, "Lastwatch.Gameplay.Prologue.Motion",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFallOfHomeMotionTest::RunTest(const FString&)
{
    namespace Film = FallOfHome;
    Film::FFrame Frame, Reference;
    Film::Sample(17.5f,Reference);
    for (int32 Rate : {30,60,144})
    {
        bool bValid = true, bJoined = true, bContinuous = true;
        FVector Previous = FVector::ZeroVector;
        for (int32 Sample = 0; Sample <= int32(Film::Duration*Rate); ++Sample)
        {
            Film::Sample(float(Sample)/Rate,Frame);
            for (const auto& Pose : Frame.Pose) bValid &= Pose.IsValid() && Pose.GetScale3D().GetMin() > 0;
            for (const auto& Lamp : Frame.Lights)
                bValid &= !Lamp.Position.ContainsNaN() && Lamp.Radius > 0 && Lamp.Intensity >= 0 && FMath::IsFinite(Lamp.Intensity);
            bValid &= !Frame.Eye.ContainsNaN() && !Frame.View.ContainsNaN() && Frame.Eye.Z > 38 &&
                      Frame.Fov >= 55 && Frame.Fov < 105 && Frame.Black >= 0 && Frame.Black <= 1 &&
                      Frame.Flash >= 0 && Frame.Flash <= 1 && Frame.Subtitle != nullptr;
            if (Sample > 0) bContinuous &= FVector::Dist(Previous,Frame.Eye) < 565./Rate;
            Previous = Frame.Eye;
            for (int32 Side = 0; Side < 2; ++Side)
            {
                const auto& Arm = Frame.Pose[Film::ArmL+Side];
                const auto& Wrist = Frame.Pose[Film::WristL+Side];
                const auto& Thigh = Frame.Pose[Film::ThighL+Side];
                const auto& Shin = Frame.Pose[Film::ShinL+Side];
                bJoined &= Arm.TransformPosition(FVector(0,0,-200)).Equals(Wrist.GetLocation(),.01)
                    && Wrist.TransformPosition(FVector(0,0,-231)).Equals(Frame.Pose[Film::ClawL+Side].GetLocation(),.01)
                    && Thigh.TransformPosition(FVector(0,0,-171)).Equals(Shin.GetLocation(),.01)
                    && Shin.TransformPosition(FVector(0,0,-158)).Equals(Frame.Pose[Film::FootL+Side].GetLocation()+FVector(0,0,53),.01);
            }
        }
        TestTrue(TEXT("Lighting, lens and geometry stay valid"),bValid);
        TestTrue(TEXT("Bilateral elbow, wrist, knee and ankle contacts remain attached"),bJoined);
        TestTrue(TEXT("The observer stays on a continuous path"),bContinuous);
        Film::Sample(17.5f,Frame);
        bool bRepeat = Frame.Eye.Equals(Reference.Eye) && Frame.View.Equals(Reference.View);
        for (int32 I = 0; I < Film::Count; ++I)
            bRepeat &= Frame.Pose[I].Equals(Reference.Pose[I]);
        TestTrue(TEXT("Direct seeking and playback give the same pose"),bRepeat);
    }
    return true;
}
#endif
