#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../LocalView.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchViewCadenceTest,"Lastwatch.Gameplay.View.Cadence",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchViewCadenceTest::RunTest(const FString&)
{
    using Watch::View::FPose;
    auto At=[](double Seconds) { return FPose{FVector(850.*Seconds,0,0),float(Seconds*.5),true}; };
    for(int32 Rate : {30,60,120,144,240})
    {
        Watch::View::FPeer Peer;
        double LastHost=0,LastPeer=0;
        bool bHost=true,bPeer=true;
        for(int32 Frame=0;Frame<=2*Rate;++Frame)
        {
            const int32 Tick=Frame*60/Rate;
            const auto Host=At((Tick-1)/60.).Blend(At(Tick/60.),float(Frame*60%Rate)/Rate);
            const float Packet=float(Frame*30/Rate)/30;
            const auto Guest=Peer.Sample(At(Packet),Packet,1.f/Rate);
            if(Frame>Rate/2)
            {
                bHost &= FMath::Abs(Host.Position.X-LastHost-850./Rate)<.001;
                bPeer &= FMath::Abs(Guest.Position.X-LastPeer-850./Rate)<.002 &&
                    Guest.Position.X<=850.*Packet+.001;
            }
            LastHost=Host.Position.X;
            LastPeer=Guest.Position.X;
        }
        TestTrue(FString::Printf(TEXT("Consistent host sprint at %d Hz"),Rate),bHost);
        TestTrue(FString::Printf(TEXT("Interpolate 30 Hz snapshots at %d Hz"),Rate),bPeer);
        for(int32 Frame=0;Frame<Rate/2;++Frame) Peer.Sample(At(2),2,1.f/Rate);
        TestTrue(TEXT("Never drift after packet loss"),Peer.Sample(At(2),2,.01f).Position.Equals(At(2).Position));
        TestTrue(TEXT("Snap after a recall"),Peer.Sample(At(0),2.03f,.01f).Position.IsZero());
        TestTrue(TEXT("Reset on clock rollback"),Peer.Sample(At(.03),0,.01f).Position.Equals(At(.03).Position));
    }
    FPose Fallen=At(0);
    Fallen.bAlive=false;
    TestTrue(TEXT("Revive at current position"),Fallen.Blend(At(.1),0).Position.Equals(At(.1).Position));
    TestTrue(TEXT("Crouch between simulation ticks"),FMath::IsNearlyEqual(At(0).Blend(At(.1),.5f).Crouch,.025f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchUnevenViewTest,"Lastwatch.Gameplay.View.UnevenFrames",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchUnevenViewTest::RunTest(const FString&)
{
    using namespace Watch::View;
    constexpr float Times[]={.005f,.013f,.004f,.019f,.007f,.012f,.008f,.037f,.002f};
    FPose Previous{},Current{FVector::ZeroVector,0,true};
    FPeer Guest;
    float Debt=0,PacketTime=0;
    double Time=0,LastPeer=0;
    bool bHost=true,bGuest=true;
    for(int32 I=0;I<300;++I)
    {
        const float Dt=Times[I%UE_ARRAY_COUNT(Times)];
        Debt+=Dt;
        Time+=Dt;
        while(Debt>=Step)
        {
            Previous=Current;
            Current.Position.X+=540.*Step;
            Debt-=Step;
        }
        const auto Host=Previous.Blend(Current,Debt/Step);
        bHost &= FMath::Abs(Host.Position.X-540.*FMath::Max(0.,Time-Step))<.01;

        // Drop one packet out of every seven. Positions must stay within
        // received history and keep moving in the requested direction.
        const int32 Packet=FMath::FloorToInt(Time*30.);
        if(Packet%7!=3) PacketTime=float(Packet)/30;
        const FPose Newest{FVector(540.*PacketTime,0,0),0,true};
        const auto View=Guest.Sample(Newest,PacketTime,Dt);
        bGuest &= View.Position.X>=LastPeer-.001 && View.Position.X<=Newest.Position.X+.001 &&
            Newest.Position.X-View.Position.X<45.;
        LastPeer=View.Position.X;
    }
    TestTrue(TEXT("Carry over all fractional time across short and long frames"),bHost);
    TestTrue(TEXT("Bound local peer motion during packet gaps"),bGuest);
    return true;
}
#endif
