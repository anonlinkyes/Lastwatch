#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchGaitFilm.h"
#include "../../WatchGame.h"
#include "../../FoeMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLimpContactTest, "Lastwatch.Gameplay.Foes.LimpContact",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchLimpContactTest::RunTest(const FString&)
{
    namespace M = FoeMotion;
    constexpr float Speeds[] = {245.f,182.f,164.f};
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        const M::FLimb Rig = M::Landmarks(Kind,1);
        const FVector Sole = Rig.Boot-FVector(0,0,Rig.SoleHeight);
        double MaxDrift = 0;
        bool bPlanted = true, bLimp = true;
        for (int32 Fps : {30,60,144})
        {
            // Wound immediately after right heel strike. Its original point
            // of contact must survive the whole blend into the injured gait.
            const float Dt = 1.f/Fps;
            M::FState State;
            State.bStarted = true;
            State.Phase = .51;
            State.Effort = 1.f;
            State.Coast = .065f;
            FTransform Pose[M::JointCount];
            M::Update(State,Kind,Dt,0,0,0,0,false,Kind,Pose);
            const FVector Start = Pose[M::FootR].TransformPosition(Sole);
            const float Distance = Speeds[Kind]*Dt*.18f;
            for (int32 Frame=1; Frame<=Fps/3; ++Frame)
            {
                M::Update(State,Kind,Dt,Frame*Dt,Distance,0,0,true,Kind,Pose);
                const FVector World = Pose[M::FootR].TransformPosition(Sole)+FVector(Frame*Distance,0,0);
                MaxDrift = FMath::Max(MaxDrift,FVector::Dist(World,Start));
                bPlanted &= FMath::Abs(World.Z)<.001;
            }
            bLimp &= State.Limp>.99f;
        }
        const FString Label = FString::Printf(TEXT("Species %d "),Kind);
        AddInfo(Label+FString::Printf(TEXT("maximum sole slip %.6f cm over 1/3 second at 30, 60 and 144 Hz"),MaxDrift));
        TestTrue(Label+TEXT("plant survives the entire injury transition"),bPlanted && bLimp && MaxDrift<.003);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeJawTest, "Lastwatch.Gameplay.Foes.Jaw",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeJawTest::RunTest(const FString&)
{
    namespace M = FoeMotion;
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        const FVector Pin=M::Hinge(Kind);
        bool bPinned=true, bAngles=true, bStrike=true;
        for (int32 Rate : {30,60,144})
        {
            const float Dt=1.f/Rate;
            M::FState Gait;
            FTransform J[M::JointCount];
            auto Opening=[&]()
            {
                const FVector Pivot=J[M::Head].TransformPosition(Pin);
                bPinned &= Pivot.Equals(J[M::Jaw].TransformPosition(Pin),.001);
                const FQuat Q=J[M::Head].GetRotation().Inverse()*J[M::Jaw].GetRotation();
                const double Open=-Q.Rotator().Pitch;
                bAngles &= Open>=-.001 && Open<26. && J[M::Jaw].IsValid();
                return Open;
            };
            double Low=100., High=0.;
            for (int32 Frame=0; Frame<Rate; ++Frame)
            {
                M::Update(Gait,Kind,Dt,Frame*Dt,M::Gaits[Kind].Cycle*Dt,0,0,false,Kind,J);
                const double Open=Opening();
                Low=FMath::Min(Low,Open);
                High=FMath::Max(High,Open);
            }
            double Snarl=0;
            for (int32 Frame=0; Frame<Rate*.52f; ++Frame)
            {
                const float Time=Frame*Dt;
                const float Attack=Time<.42f ? .42f-Time : 1.47f-Time;
                M::Update(Gait,Kind,Dt,1.f+Time,0,Attack,0,false,Kind,J);
                Snarl=FMath::Max(Snarl,Opening());
            }
            bStrike &= High-Low>1.6 && Snarl>High+3.;
            FTransform Live[M::JointCount];
            for (int32 I=0; I<M::JointCount; ++I) Live[I]=J[I];
            for (int32 Frame=0; Frame<Rate*1.3f; ++Frame)
            {
                for (int32 I=0; I<M::JointCount; ++I) J[I]=Live[I];
                M::Fall(Frame*Dt,Kind,Kind,J);
                Opening();
            }
        }
        const FString Label=FString::Printf(TEXT("Species %d "),Kind);
        TestTrue(Label+TEXT("jaw hinge stays attached to the skull including collapse"),bPinned);
        TestTrue(Label+TEXT("jaw movement stays within its mechanical range"),bAngles);
        TestTrue(Label+TEXT("jaw moves during the step and opens further with the strike"),bStrike);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGaitFilmTest, "Lastwatch.Gameplay.Foes.Film",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGaitFilmTest::RunTest(const FString&)
{
    constexpr float Speed[] = {2.45f,1.82f,1.64f};
    for (int32 Fps : {30,60})
    {
        FWatchGaitFilm Film;
        Watch::Match Bench;
        float Yaw=0, Pitch=0;
        const float Dt = 1.f/Fps;
        int32 Frame=0;
        bool bPath=true, bView=true;
        int32 Observed[3]={};
        Watch::Enemy Prev;
        while (Frame<22*Fps && Film.Step(Bench,0,Dt,Yaw,Pitch))
        {
            const int32 K = Frame/(7*Fps);
            if (K>2) return false;
            const auto& E = Bench.enemies[K];
            const auto& P = Bench.players[0];
            bView &= P.active && E.x>P.x && P.y==E.y && Yaw==0 && FMath::IsFinite(Pitch);
            if (E.alive && E.yaw==90 && Prev.alive && Prev.yaw==90 && Prev.crippled==E.crippled)
            {
                const float V = (E.y-Prev.y)*Fps;
                bPath &= FMath::Abs(V-Speed[K]*(E.crippled ? .18f : 1.f))<.001f;
                Observed[K] |= E.crippled ? 2 : 1;
            }
            if (E.yaw==180 && E.alive)
            {
                if (E.x-P.x<2.f) Observed[K] |= 4;
                if (E.engaged && E.attack<.43f) Observed[K] |= 8;
                if (E.engaged && E.attack>.7f) Observed[K] |= 16;
                if (E.flash>0) Observed[K] |= 32;
            }
            if (Prev.alive && !E.alive) Observed[K] |= 64;
            Prev = E;
            ++Frame;
        }
        TestTrue(TEXT("Isolated camera tracks each subject for seven seconds"),bView && Frame==21*Fps);
        TestTrue(TEXT("Day one speed is preserved before and after injury"),bPath);
        for (int32 Mask : Observed)
            TestTrue(TEXT("Profile, limp, close detail, windup, strike, hit and fall all visible"),Mask==127);
    }
    return true;
}
#endif
