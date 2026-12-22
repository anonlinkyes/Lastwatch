#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../LocalView.h"
#include "../../RifleMotion.h"
#include "../../WatchPacket.h"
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

// A swing, a weapon change and a prayer from the real match, drawn on the
// host and on a guest that only sees every second tick through the packet.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHandlingViewTest,"Lastwatch.Gameplay.View.Handling",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHandlingViewTest::RunTest(const FString&)
{
    using namespace Watch;
    constexpr float Times[]={.005f,.013f,.004f,.012f,.007f,.012f,.008f,.021f,.002f};
    for(const bool bGuest : {false,true})
    for(const int32 Rate : {60,120,144,240,0})
    {
        Match Host,Peer;
        auto& Body=Host.players[0];
        const bool bSeated=Host.join(0) && Host.swap(0);
        for(int32 I=0;I<30;++I) Host.tick(View::Step);
        if(!TestTrue(TEXT("Draw the starting blade"),bSeated && Body.melee() && Body.switching<=0)) return false;
        FRifleMotion Rig;
        Rig.bReplicated=bGuest;
        float Debt=0,Swing=0,Change=0,Cast=0;
        int32 Held=0,Moving=0,Tick=0,Model=Body.weapon,Stage=0;
        bool bPace=true,bHidden=true,bFinish=true,bOrder=true;
        const float Delay=Body.shotDelay();
        for(int32 Frame=0;Frame<2400 && Stage<4;++Frame)
        {
            const float Dt=Rate ? 1.f/Rate : Times[Frame%UE_ARRAY_COUNT(Times)];
            for(Debt+=Dt;Debt>=View::Step;Debt-=View::Step)
            {
                const bool bIdle=Body.cooldown<=0 && Body.windup<=0 && Body.switching<=0 && Body.castLock<=0;
                if(Tick>12 && bIdle && Tick%12==0)
                {
                    if(Stage==0) bOrder &= Host.fire(0,0,0);
                    if(Stage==1) bOrder &= Host.swap(0);
                    if(Stage==2) Body.castLock=.63f;
                    ++Stage;
                }
                Host.tick(View::Step);
                if(++Tick%2==0 && bGuest)
                {
                    const auto Bytes=encode(Host);
                    if(!TestTrue(TEXT("Handling snapshot decodes"),decode(Bytes.data(),int(Bytes.size()),Peer))) return false;
                }
            }
            const auto& Shown=bGuest ? Peer : Host;
            const auto& Local=Shown.players[0];
            if(!Local.active) continue;
            const float Ahead=bGuest ? 0.f : Debt;
            Rig.Weapon=Local.weapon;
            Rig.bStowing=Local.switching>Match::ChangeSeconds*.5f;
            Rig.SwingDelay=Local.melee() ? Local.shotDelay() : 0.f;
            Rig.SwingLeft=View::Remaining(Local.cooldown,Ahead);
            Rig.Update(Dt,Shown.clock,FVector::ZeroVector,FRotator::ZeroRotator,false,Local.shots,0,1.65f,false);
            const float Dip=Rig.ChangeDip(Dt,Shown.clock,View::Remaining(Local.switching,Ahead),Match::ChangeSeconds);
            const float Pray=Rig.CastDip(Dt,Shown.clock,View::Remaining(Local.castLock,Ahead));
            bFinish &= (Dip>0 || Local.switching<=0 || Local.switching>Match::ChangeSeconds*.95f) && (Dip==0 || Local.switching>0) &&
                (Pray==0 || Local.castLock>0) && (Rig.Swing==0 || Local.cooldown>0);
            // The model may only change while the grip is out of sight.
            if(Local.weapon!=Model) bHidden &= Dip>.88f;
            Model=Local.weapon;
            if(Swing>0 && Rig.Swing>0 && Rig.Swing<.95f)
            {
                ++Moving;
                const float Travel=(Rig.Swing-Swing)*Delay/Dt;
                Held+=Travel<.01f;
                bPace &= bGuest ? Travel>.4f && Travel<1.6f : FMath::Abs(Travel-1.f)<.02f;
            }
            const auto Still=[&](float Before,float After)
            {
                if(Before<.05f || Before>.93f || After<.05f || After>.93f) return;
                ++Moving;
                Held+=FMath::Abs(After-Before)<.0001f;
            };
            Still(Change,Dip);
            Still(Cast,Pray);
            Swing=Rig.Swing; Change=Dip; Cast=Pray;
            if(Stage==3 && Tick%12==0 && Local.castLock<=0 && Body.castLock<=0) ++Stage;
        }
        const FString Label=FString::Printf(TEXT("%s at %d Hz "),bGuest ? TEXT("Guest") : TEXT("Host"),Rate);
        TestTrue(Label+TEXT("swings, changes weapon and prays"),bOrder && Stage==4 && Moving>20);
        TestEqual(Label+TEXT("hands never wait for a tick or packet"),Held,0);
        TestTrue(Label+TEXT("swing keeps the match's pace"),bPace);
        TestTrue(Label+TEXT("weapon changes out of sight"),bHidden);
        TestTrue(Label+TEXT("only the match completes an action"),bFinish);
    }

    // The last packet before the exchange, then silence.
    FRifleMotion Late;
    Late.bReplicated=Late.bStowing=true;
    float Lowest=0;
    bool bWaits=true;
    for(int32 I=0;I<20;++I)
    {
        const float Dip=Late.ChangeDip(1.f/144,3.f,Match::ChangeSeconds*.52f,Match::ChangeSeconds);
        bWaits &= Dip>=Lowest;
        Lowest=Dip;
    }
    TestTrue(TEXT("A late packet never raises the outgoing weapon"),bWaits && Lowest>.99f);
    return true;
}
#endif
