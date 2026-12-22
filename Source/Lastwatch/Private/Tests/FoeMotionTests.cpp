#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FoeMotion.h"
#include "../../WorldArt.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeStrideTest, "Lastwatch.Gameplay.Foes.Stride",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoeStrideTest::RunTest(const FString&)
{
    namespace Motion = FoeMotion;
    constexpr float Speeds[] = {245.f, 182.f, 164.f};
    const FVector Skulls[] = {{11,0,173}, {2.4,-9.7,179.3}, {9,0,240.4}};
    for (int32 Kind = 0; Kind < 3; ++Kind)
    {
        const Watch::Target Mark = Watch::Weak[Kind];
        const FVector Weak = FVector(Mark.x,Mark.y,Mark.z)*100.;
        const int32 WeakJoint = Kind == 2 ? Motion::Head : Motion::Torso;
        Watch::Brush Model;
        Watch::foe(Model, Kind);
        int32 Count[Motion::JointCount] = {};
        for (const Watch::Piece& Piece : Model.pieces)
        {
            const int32 Joint = Motion::JointFor(Piece, Kind);
            if (!TestTrue(TEXT("Every generated part is bound"), Joint >= 0 && Joint < Motion::JointCount))
                return false;
            ++Count[Joint];
        }
        // Watch::foe carries the original body. Watch::FoesArt::make
        // binds the additional garments in the sculpture and attire tests.
        for (int32 Joint=0;Joint<Motion::Drape;++Joint)
            TestTrue(TEXT("Every base joint drives real art"), Count[Joint] > 0);
        TestTrue(TEXT("One boot per side"), Count[Motion::FootL] == 1 && Count[Motion::FootR] == 1);

        FTransform Reference[Motion::JointCount];
        for (int32 Fps : {30,60,144})
        {
            const float Dt = 1.f/Fps;
            const FString Label = FString::Printf(TEXT("Kind %d at %d fps "), Kind, Fps);
            Motion::FState State;
            FTransform Bones[Motion::JointCount];
            FVector Last[2] = {FVector::ZeroVector, FVector::ZeroVector};
            bool Planted[2] = {};
            int32 Contacts[2] = {};
            int32 Strides[2] = {};
            double Peaks[2] = {};
            double Slip = 0, Drift = 0;
            bool bConnected = true, bGround = true, bFinite = true;
            for (int32 Frame = 1; Frame <= Fps*4; ++Frame)
            {
                // A slowing debuff must change cadence without sliding.
                const float Travel = Speeds[Kind]*Dt*(Frame <= 2*Fps ? 1.f : .32f);
                Motion::Update(State,Kind,Dt,Frame*Dt,Travel,0,0,false,7,Bones);
                for (const FTransform& Pose : Bones)
                    bFinite &= Pose.IsValid() && Pose.GetScale3D().X < 1.16;
                Drift = FMath::Max(Drift, FVector::Dist(Weak, Bones[WeakJoint].TransformPosition(Weak)));
                Drift = FMath::Max(Drift, FVector::Dist(Skulls[Kind], Bones[Motion::Head].TransformPosition(Skulls[Kind])));
                for (int32 I = 0; I < 2; ++I)
                {
                    const Motion::FLimb Rig = Motion::Landmarks(Kind,I);
                    const FTransform& Foot = Bones[Motion::FootL+I];
                    const FTransform& Shin = Bones[Motion::ShinL+I];
                    const FTransform& Thigh = Bones[Motion::ThighL+I];
                    const FVector Point = Foot.TransformPosition(Rig.Boot);
                    const double Lift = Point.Z - Rig.SoleHeight;
                    Peaks[I] = FMath::Max(Peaks[I], Lift);
                    const bool bDown = Lift < .00001;
                    if (bDown && Planted[I])
                    {
                        ++Contacts[I];
                        Slip = FMath::Max(Slip, FVector::Dist(Point + FVector(Travel,0,0), Last[I]));
                    }
                    if (bDown && !Planted[I]) ++Strides[I];
                    Last[I] = Point;
                    Planted[I] = bDown;
                    bGround &= Lift >= -.001;
                    bConnected &= Foot.TransformPosition(Rig.Ankle).Equals(Shin.TransformPosition(Rig.Ankle),.001)
                        && Shin.TransformPosition(Rig.Knee).Equals(Thigh.TransformPosition(Rig.Knee),.001)
                        && Thigh.TransformPosition(Rig.Hip).Equals(Bones[Motion::Pelvis].TransformPosition(Rig.Hip),.001)
                        && Bones[Motion::UpperArmL+I].TransformPosition(Rig.Elbow).Equals(
                           Bones[Motion::ForearmL+I].TransformPosition(Rig.Elbow),.001);
                }
            }
            TestTrue(Label+TEXT("valid poses and bounded stretch"), bFinite);
            TestTrue(Label+TEXT("articulated chains remain attached"), bConnected);
            TestTrue(Label+TEXT("support foot stays fixed in world space"), Slip < .003 && bGround);
            TestTrue(Label+TEXT("head and target follow hit volumes"), Drift < 11.);
            for (int32 I = 0; I < 2; ++I)
                TestTrue(Label+TEXT("both boots lift and land repeatedly"),
                    Contacts[I] > Fps && Strides[I] >= 2 && Peaks[I] > 5. && Peaks[I] < 23.);
            bool bSamePose = true;
            for (int32 I = 0; I < Motion::JointCount; ++I)
            {
                if (Fps == 30) Reference[I] = Bones[I];
                else if (I<Motion::Drape) bSamePose &= Reference[I].Equals(Bones[I], .005);
                else
                {
                    // Garments respond to acceleration during the speed
                    // transition. Their rest pivots must still coincide.
                    const FVector Pin=Motion::DropGuide(Kind,I==Motion::Tassel).Pin;
                    bSamePose &= Reference[I].TransformPosition(Pin).Equals(Bones[I].TransformPosition(Pin),.005);
                }
            }
            TestTrue(Label+TEXT("same pose after same distance and time"), bSamePose);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeActionTest, "Lastwatch.Gameplay.Foes.Actions",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoeActionTest::RunTest(const FString&)
{
    namespace Motion = FoeMotion;
    for (int32 Kind = 0; Kind < 3; ++Kind)
    {
        const Motion::FLimb Left = Motion::Landmarks(Kind,0), Right = Motion::Landmarks(Kind,1);
        for (int32 Fps : {30,60,144})
        {
            const float Dt = 1.f/Fps;
            const FString Label = FString::Printf(TEXT("Kind %d at %d fps "),Kind,Fps);
            Motion::FState State;
            FTransform Bones[Motion::JointCount];
            Motion::Update(State,Kind,Dt,0,0,0,0,false,0,Bones);
            const FTransform Idle = Bones[Motion::Torso];
            const FTransform Plant = Bones[Motion::FootL];
            const double X = Bones[Motion::UpperArmL].TransformPosition(Left.Elbow).X;
            Motion::Update(State,Kind,Dt,.5f,0,0,0,false,0,Bones);
            TestTrue(Label+TEXT("breath without skating"),
                !Idle.Equals(Bones[Motion::Torso], .01) && Plant.Equals(Bones[Motion::FootL]));
            Motion::Update(State,Kind,Dt,.5f,0,.23f,0,false,0,Bones);
            const double Draw = Bones[Motion::UpperArmL].TransformPosition(Left.Elbow).X;
            for (int32 I = 0; I < Fps/6; ++I)
                Motion::Update(State,Kind,Dt,.5f+I*Dt,0,1.05f-I*Dt,0,false,0,Bones);
            const double Punch = Bones[Motion::UpperArmL].TransformPosition(Left.Elbow).X;
            TestTrue(Label+TEXT("elbow withdraws before lunging"), Draw < X-7. && Punch > X+12.);
            for (int32 I = 0; I < Fps; ++I)
                Motion::Update(State,Kind,Dt,1.f+I*Dt,0,0,0,false,0,Bones);
            const FVector Face = Bones[Motion::Head].TransformPosition(FVector(20,0,Motion::Gaits[Kind].NeckZ+20));
            Motion::Update(State,Kind,Dt,2.f,0,0,.09f,false,0,Bones);
            const FVector Hit = Bones[Motion::Head].TransformPosition(FVector(20,0,Motion::Gaits[Kind].NeckZ+20));
            TestTrue(Label+TEXT("hit snaps head back without moving planted foot"),
                Hit.X < Face.X-3. && Plant.Equals(Bones[Motion::FootL]));

            double Healthy = 0, Injured = 0;
            for (int32 I = 0; I < 3*Fps; ++I)
            {
                Motion::Update(State,Kind,Dt,3.f+I*Dt,Motion::Gaits[Kind].Cycle*Dt,0,0,true,0,Bones);
                if (I < Fps) continue;
                Healthy = FMath::Max(Healthy, Bones[Motion::FootL].TransformPosition(Left.Boot).Z-Left.SoleHeight);
                Injured = FMath::Max(Injured, Bones[Motion::FootR].TransformPosition(Right.Boot).Z-Right.SoleHeight);
            }
            TestTrue(Label+TEXT("injured side drags beyond hit recovery"),
                Healthy > 5. && Injured > .5 && Injured < .45*Healthy);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeTransitionTest, "Lastwatch.Gameplay.Foes.Guard",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoeTransitionTest::RunTest(const FString&)
{
    namespace Motion = FoeMotion;
    for (int32 Kind = 0; Kind < 3; ++Kind)
    {
        for (int32 Fps : {30,60,144})
        {
            const float Dt = 1.f/Fps;
            const FString Label = FString::Printf(TEXT("Kind %d at %d fps "),Kind,Fps);
            Motion::FState First, Second;
            FTransform A[Motion::JointCount], B[Motion::JointCount];
            for (int32 Frame = 0; Frame < Fps; ++Frame)
            {
                // Incoming network samples arrive in batches at high frame rates.
                const float Distance = Frame%2 ? 0.f : 300.f*Dt;
                Motion::Update(First,Kind,Dt,Frame*Dt,Distance,0,0,false,0,A);
                Motion::Update(Second,Kind,Dt,Frame*Dt,Distance,0,0,false,1,B);
            }
            TestTrue(Label+TEXT("network gaps do not halt the step"), First.Effort > .98f);
            TestTrue(Label+TEXT("individuals in a group break cadence"),
                !A[Motion::FootL].Equals(B[Motion::FootL],.1) && !A[Motion::Torso].Equals(B[Motion::Torso],.1));
            const double Phase = First.Phase;
            const auto Left = Motion::Landmarks(Kind,0);
            const auto Right = Motion::Landmarks(Kind,1);
            for (int32 Frame = 0; Frame < Fps; ++Frame)
                Motion::Update(First,Kind,Dt,1.f+Frame*Dt,0,0,0,false,0,A);
            const FTransform Front = A[Motion::FootL], Back = A[Motion::FootR];
            TestTrue(Label+TEXT("guard stops both feet on the ground"), First.Phase == Phase &&
                FMath::Abs(Front.TransformPosition(Left.Boot).Z-Left.SoleHeight) < .001 &&
                FMath::Abs(Back.TransformPosition(Right.Boot).Z-Right.SoleHeight) < .001);
            const FVector Center(0,0,Motion::Gaits[Kind].HipZ);
            double MinX = 0, MaxX = 0;
            bool bAnchored = true;
            for (int32 Frame = 0; Frame*Dt < .42f; ++Frame)
            {
                Motion::Update(First,Kind,Dt,2.f+Frame*Dt,0,.42f-Frame*Dt,0,false,0,A);
                const double Offset = A[Motion::Pelvis].TransformPosition(Center).X;
                MinX = FMath::Min(MinX,Offset);
                MaxX = FMath::Max(MaxX,Offset);
                bAnchored &= Front.Equals(A[Motion::FootL],.001) && Back.Equals(A[Motion::FootR],.001);
            }
            TestTrue(Label+TEXT("weight transfers before first contact without sliding"),
                bAnchored && MinX < -2. && MaxX > 1.8);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeFallTest, "Lastwatch.Gameplay.Foes.Fall",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoeFallTest::RunTest(const FString&)
{
    namespace Motion = FoeMotion;
    const FVector Skulls[] = {{11,0,173}, {2.4,-9.7,179.3}, {9,0,240.4}};
    const FVector Directions[] = {{-1,0,.2},{1,0,-.3},{0,1,0},{0,-1,0},{0,0,0}};
    for (int32 Kind = 0; Kind < 3; ++Kind)
    {
        const FVector Center(0,0,Motion::Gaits[Kind].HipZ);
        for (int32 Fps : {30,60,144})
        {
            const FString Label = FString::Printf(TEXT("Kind %d at %d fps "),Kind,Fps);
            const float Dt = 1.f/Fps;
            bool bConnected = true, bDirected = true, bContinuous = true, bValid = true;
            for (int32 Id = 0; Id < 5; ++Id)
            {
                Motion::FState State;
                FTransform Live[Motion::JointCount], Bones[Motion::JointCount];
                Motion::Update(State,Kind,Dt,2.f,Id%2 ? 0.f : 4.f,Id%2 ? .94f : 0.f,.06f,Id==2,Id,Live);
                const FVector Start = Live[Motion::Pelvis].TransformPosition(Center);
                FVector Prior = Live[Motion::Head].TransformPosition(Skulls[Kind]);
                for (int32 Frame = 0; Frame <= Fps+Fps/4; ++Frame)
                {
                    for (int32 I = 0; I < Motion::JointCount; ++I) Bones[I] = Live[I];
                    const float Time = Frame*Dt;
                    Motion::Fall(Time,Kind,Id,Bones,Directions[Id]);
                    for (int32 I = 0; I < Motion::JointCount; ++I)
                    {
                        bValid &= Bones[I].IsValid();
                        if (!Frame) bContinuous &= Bones[I].Equals(Live[I]);
                    }
                    const FVector Skull = Bones[Motion::Head].TransformPosition(Skulls[Kind]);
                    bContinuous &= FVector::Dist(Prior,Skull) < 1550.*Dt && Skull.Z > 15.;
                    if (Time > Motion::FallDuration+Dt) bContinuous &= Skull.Equals(Prior,.001);
                    Prior = Skull;
                    const FVector Hips = Bones[Motion::Pelvis].TransformPosition(Center);
                    if (Time > .30f && Time < .36f) bDirected &= Hips.Z < Start.Z-15.;
                    if (Time >= Motion::FallDuration)
                    {
                        bDirected &= Hips.Z < 36. && Skull.Z < 35.;
                        if (Id != 4) bDirected &= FVector::DotProduct(Skull-Start,Directions[Id].GetSafeNormal2D()) > 75.;
                    }
                    for (int32 Side = 0; Side < 2; ++Side)
                    {
                        const auto Rig = Motion::Landmarks(Kind,Side);
                        const auto& Upper = Bones[Motion::UpperArmL+Side];
                        const auto& Thigh = Bones[Motion::ThighL+Side];
                        const auto& Shin = Bones[Motion::ShinL+Side];
                        bConnected &= Upper.TransformPosition(Rig.Shoulder).Equals(Bones[Motion::Torso].TransformPosition(Rig.Shoulder),.002)
                            && Upper.TransformPosition(Rig.Elbow).Equals(Bones[Motion::ForearmL+Side].TransformPosition(Rig.Elbow),.002)
                            && Thigh.TransformPosition(Rig.Hip).Equals(Bones[Motion::Pelvis].TransformPosition(Rig.Hip),.002)
                            && Thigh.TransformPosition(Rig.Knee).Equals(Shin.TransformPosition(Rig.Knee),.002)
                            && Shin.TransformPosition(Rig.Ankle).Equals(Bones[Motion::FootL+Side].TransformPosition(Rig.Ankle),.002);
                    }
                }
            }
            TestTrue(Label+TEXT("valid falling poses"),bValid);
            TestTrue(Label+TEXT("buckles then settles along impact direction"),bDirected);
            TestTrue(Label+TEXT("no discontinuity at impact or after settling"),bContinuous);
            TestTrue(Label+TEXT("arm and leg joints remain connected throughout collapse"),bConnected);
        }
    }
    return true;
}
#endif
