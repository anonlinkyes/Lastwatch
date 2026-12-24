#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../LocalView.h"
#include "../../RifleMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchStartStopViewTest,"Lastwatch.Gameplay.View.StartStop",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchStartStopViewTest::RunTest(const FString&)
{
    using namespace Watch::View;
    Watch::Footwork::State Feet;
    Watch::Player Body;
    Body.active=true;
    double LinearError=0,ViewError=0;
    bool bBounded=true;
    for(int32 Tick=0;Tick<100;++Tick)
    {
        const float Forward=Tick<22 ? 1.f : Tick>=42 && Tick<70 ? -1.f : 0.f;
        const float Right=Tick>=24 && Tick<42 ? 1.f : 0.f;
        const auto Start=FPose::Read(Body,Feet.velocity());
        const auto Initial=Feet;
        const auto Delta=Feet.step(Forward,Right,8.5f,true,Step);
        Body.x+=Delta.x;
        Body.y+=Delta.y;
        Feet.resolve(Delta.x,Delta.y);
        const auto End=FPose::Read(Body,Feet.velocity());
        for(float Fraction : {.25f,.5f,.75f})
        {
            // Evaluate the integrator over just the displayed fraction
            // for an independent reference between fixed ticks.
            auto Partial=Initial;
            const auto Offset=Partial.step(Forward,Right,8.5f,true,Fraction*Step);
            const auto Exact=Start.Position+FVector(Offset.x,Offset.y,0)*100.;
            const auto View=Start.BetweenTicks(End,Fraction);
            ViewError+=FVector::Dist(View.Position,Exact);
            LinearError+=FVector::Dist(Start.Blend(End,Fraction).Position,Exact);
            bBounded &= FBox(Start.Position.ComponentMin(End.Position),
                Start.Position.ComponentMax(End.Position)).ExpandBy(.001).IsInside(View.Position);
        }
    }
    AddInfo(FString::Printf(TEXT("300 start, turn and brake samples, mean error linear %.5f cm, displayed %.5f cm"),
        LinearError/300.,ViewError/300.));
    TestTrue(TEXT("Tracks acceleration and stays inside the resolved step"),bBounded && ViewError<LinearError*.2);
    FPose Wall{FVector(0,0,0),0,true};
    Wall.Velocity={8.5f,-8.5f};
    FPose Stopped{FVector(.01,.01,0),0,true};
    for(float T : {0.f,.25f,.5f,.75f,1.f})
    {
        const auto P=Wall.BetweenTicks(Stopped,T).Position;
        TestTrue(TEXT("No overshoot at a wall or a reversal"),P.X>=0 && P.X<=.01 && P.Y>=0 && P.Y<=.01);
    }
    Stopped.Position.X=125;
    TestTrue(TEXT("Recall discards old momentum"),Wall.BetweenTicks(Stopped,.1f).Position==Stopped.Position);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCameraGapTest,"Lastwatch.Gameplay.View.SprintPacketGaps",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchCameraGapTest::RunTest(const FString&)
{
    using namespace Watch::View;
    // A six-second sprint with 0-16 ms of jitter and every seventh update missing.
    constexpr double Late[]={0.,.008,0.,.016,0.,.002};
    for(int32 Rate : {60,120,144,165,240})
    for(int32 Packets : {20,30})
    {
        FPeer Camera;
        double Last=0,Peak=0,Lag=0;
        float Clock=0;
        int32 Sent=0,Holds=0;
        bool bSafe=true;
        for(int32 Frame=0;Frame<=6*Rate;++Frame)
        {
            while(double(Sent+1)/Packets+Late[(Sent+1)%UE_ARRAY_COUNT(Late)]<=double(Frame)/Rate)
                if(++Sent%7) Clock=float(Sent)/Packets;
            const FPose Received{FVector(850.*Clock,0,0),0,true};
            const double X=Camera.Sample(Received,Clock,1.f/Rate).Position.X;
            if(Frame>Rate/2)
            {
                bSafe &= X>=Last-.0001 && X<=Received.Position.X+.0001;
                Peak=FMath::Max(Peak,(X-Last)*Rate/850.);
                Lag=FMath::Max(Lag,(Received.Position.X-X)/850.);
                Holds+=X-Last<.005;
            }
            Last=X;
        }
        const FString Label=FString::Printf(TEXT("%d FPS, %d Hz"),Rate,Packets);
        AddInfo(FString::Printf(TEXT("%s holds %d, peak %.3fx, max history %.1f ms"),*Label,Holds,Peak,Lag*1000.));
        TestTrue(Label+TEXT(" smooth and bounded"),bSafe && Peak<=1.201 && Lag<=.13 && Holds==0);
        for(int32 Frame=1;Frame<=Rate;++Frame)
        {
            Clock=6.f+float(Frame*30/Rate)/30;
            Camera.Sample({FVector(850.*Clock,0,0),0,true},Clock,1.f/Rate);
        }
        TestTrue(Label+TEXT(" returns to normal delay on a clean connection"),
            Clock-Camera.Cursor<=FPeer::Normal+.003);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchViewLandingTest,"Lastwatch.Gameplay.View.Landing",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchViewLandingTest::RunTest(const FString&)
{
    using namespace Watch::View;
    Watch::Player Body;
    Body.active=true;
    Body.z=.23f;
    const auto Air=FPose::Read(Body);
    Body.z=0;
    Body.landing=1.f;
    const auto Ground=FPose::Read(Body);
    FRifleMotion Rig;
    Rig.bReplicated=Rig.bRenderPace=true;
    int32 Springs=0;
    bool bAligned=true;
    for(int32 I=0;I<=48;++I)
    {
        const auto View=Air.Blend(Ground,I/8.f);
        Rig.Update(1.f/240,1.f,View.Position,FRotator::ZeroRotator,false,0,0,1,false,
            View.Landing,View.Height,View.Vertical,View.Crouch,.96f+I/240.f);
        if(I<8) bAligned &= !Rig.Feet.grounded && Rig.GroundSpring==0;
        if(Rig.Rebound<=1.f/240) ++Springs;
    }
    TestTrue(TEXT("Landing recoil stays with the visible feet"),bAligned && Springs==1 && Rig.Feet.grounded);
    return true;
}
#endif
