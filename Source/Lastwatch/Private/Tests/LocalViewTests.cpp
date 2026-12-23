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

// One keeper's hands, read the way the controller reads them. The host adds
// its fractional tick. A guest only gets what survives the real packet, sent
// every second or third tick, sometimes late and sometimes not at all.
struct FWatchHandsView
{
    struct FLink { const TCHAR* Name; int32 Period; float Late; int32 Lose; };
    struct FMail { double Due; std::vector<unsigned char> Bytes; };

    FLink Link;
    Watch::Match Host, Peer;
    Watch::Player Seen;
    FRifleMotion Rig;
    std::vector<FMail> Mail;
    double Time=0;
    float Debt=0, Lower=0, Was[5]={};
    int32 Tick=0, Sent=0, Stage=0, Wait=20, Count=0, FireTick=0, HoldTick=0, Blows=0;
    int32 Moving=0, Held=0, Backward=0, Swaps=0, Exposed=0, Early=0, Handoffs=0;
    bool bReady=false, bTrigger=false, bWasStowing=false;
    bool bDecoded=true, bPace=true, bFinish=true, bHandoff=true, bBlow=true, bAmmo=true, bRefused=true;

    explicit FWatchHandsView(const FLink& Setup) : Link(Setup)
    {
        Host.join(0);
        auto& Foe=Host.enemies[0];
        Foe.alive=true;
        Foe.kind=2;
        Foe.hp=2000;
        Foe.x=Host.players[0].x+1.3f;
        Foe.y=Host.players[0].y;
    }

    // Four blows, seven changes in a row, a reload interrupted by a change
    // and then finished, a prayer, and a trigger held into a change.
    void Act()
    {
        auto& P=Host.players[0];
        const bool bIdle=P.cooldown<=0 && P.windup<=0 && P.switching<=0 && P.castLock<=0 && P.reload<=0;
        if(P.switching>0) bRefused &= !Host.fire(0,0,0);
        if(Wait>0) { --Wait; return; }
        switch(Stage)
        {
        case 0: Stage+=Host.swap(0); break;
        case 1:
            if(bIdle && Host.fire(0,0,0)) { FireTick=Tick; Stage+=++Count==4; }
            break;
        case 2: if(bIdle && Host.swap(0)) { Count=0; ++Stage; } break;
        case 3: if(P.switching<=0 && Host.swap(0)) Stage+=++Count==7; break;
        case 4: if(bIdle && Host.swap(0)) { Count=0; ++Stage; } break;
        case 5: if(bIdle && Host.fire(0,0,0)) Stage+=++Count==3; break;
        case 6: if(bIdle) { Host.reload(0); Wait=44; ++Stage; } break;
        case 7: bAmmo &= P.reload>0 && Host.swap(0); Wait=30; ++Stage; break;
        case 8: if(bIdle && Host.swap(0)) ++Stage; break;
        case 9: if(bIdle) { bAmmo &= P.ammo==P.capacity()-3; Host.reload(0); ++Stage; } break;
        case 10:
            if(bIdle) { bAmmo &= P.ammo==P.capacity() && Host.cast(0,0,0); Wait=60; ++Stage; }
            break;
        case 11: if(bIdle && Host.swap(0)) { HoldTick=Tick; ++Stage; } break;
        case 12: bTrigger=Tick-HoldTick<14; Stage+=Tick-HoldTick>40; break;
        default: break;
        }
    }

    void Advance(float Dt)
    {
        Time+=Dt;
        for(Debt+=Dt;Debt>=Watch::View::Step;Debt-=Watch::View::Step)
        {
            Act();
            const auto& P=Host.players[0];
            const int32 Weapon=P.weapon, Ammo=P.ammo;
            const float Load=P.reload, Health=Host.enemies[0].hp;
            Host.tick(Watch::View::Step);
            ++Tick;
            if(P.melee() && Host.enemies[0].hp<Health)
            {
                ++Blows;
                bBlow &= P.impact==2 && Tick-FireTick==FMath::CeilToInt(Watch::Match::BladeContact/Watch::View::Step);
            }
            if(P.weapon==Weapon && P.ammo>Ammo) bAmmo &= Load>0 && P.reload<=0;
            if(!Link.Period || Tick%Link.Period) continue;
            if(Link.Lose && ++Sent%Link.Lose==0) continue;
            const double Due=Time+Link.Late*((Tick*5)%7)/6.;
            Mail.push_back({Mail.empty() ? Due : FMath::Max(Due,Mail.back().Due),Watch::encode(Host)});
        }
        for(;!Mail.empty() && Mail.front().Due<=Time;Mail.erase(Mail.begin()))
            bDecoded &= Watch::decode(Mail.front().Bytes.data(),int(Mail.front().Bytes.size()),Peer);
        const auto& World=Link.Period ? Peer : Host;
        if(!World.players[0].active) return;
        Present(World,Dt,Link.Period ? 0.f : Debt);
    }

    void Present(const Watch::Match& World,float Dt,float Ahead)
    {
        using Watch::View::Remaining;
        const auto& Local=World.players[0];
        Rig.Weapon=Local.weapon;
        Rig.bReplicated=Link.Period>0;
        Rig.bStowing=Local.switching>Watch::Match::ChangeSeconds*.5f && Local.hp>0;
        Rig.SwingDelay=Local.melee() ? Local.shotDelay() : 0.f;
        Rig.SwingLeft=Remaining(Local.cooldown,Ahead);
        Rig.Update(Dt,World.clock,FVector::ZeroVector,FRotator::ZeroRotator,false,Local.shots,
                   Remaining(Local.reload,Ahead),Local.reloadSeconds());
        Lower=Rig.Exchange(Dt,World.clock,Remaining(Local.switching,Ahead),Watch::Match::ChangeSeconds,
                           true,Local.reload>0 || Local.cooldown>0 || bTrigger);
        Rig.Prayer(Dt,World.clock,Local.casts,Remaining(Local.castLock,Ahead));

        const float Now[]={Rig.Swing,Lower,Rig.DrawPhase,Rig.CastPhase,Rig.Reload};
        const bool bStow=Rig.bStowing, bRaise=Local.switching>0 && !bStow;
        if(bReady && Local.weapon==Seen.weapon && Local.shots==Seen.shots && Local.casts==Seen.casts &&
            bStow==bWasStowing && Local.switching<=Seen.switching && Local.reload<=Seen.reload)
        {
            const bool bLive[]={Local.melee() && Local.cooldown>0,bStow,bRaise,Local.castLock>0,Local.reload>0};
            for(int32 I=0;I<5;++I)
            {
                if(!bLive[I]) continue;
                // A prayer lowers the hand, waits, then brings it back.
                const float Travel=(Now[I]-Was[I])*(I==3 && Local.castLock<.36f ? -1.f : 1.f);
                Backward+=Travel<-.0001f;
                if(FMath::Min(Now[I],Was[I])<.03f || FMath::Max(Now[I],Was[I])>.96f) continue;
                ++Moving;
                Held+=FMath::Abs(Travel)<.00001f;
                if(I==0)
                {
                    const float Pace=Travel*Rig.SwingDelay/Dt;
                    bPace &= Link.Period ? Pace>.4f && Pace<1.6f : FMath::Abs(Pace-1.f)<.02f;
                }
            }
        }
        if(bReady && Local.weapon!=Seen.weapon)
        {
            ++Swaps;
            Exposed+=Was[1]<.88f;
        }
        if(bReady && bStow && Seen.reload>0 && Local.weapon==Seen.weapon)
        {
            ++Handoffs;
            bHandoff &= Rig.Reload>.2f && Rig.Reload==Was[4];
        }
        Early+=bRaise && Rig.DrawPhase>=1.f;
        bFinish &= (Rig.Swing==0 || Local.cooldown>0) && (Rig.CastPhase==0 || Local.castLock>0) &&
            (Rig.Reload==0 || Local.reload>0 || bStow) && Rig.Swing<1.f && Rig.Reload<1.f;
        for(int32 I=0;I<5;++I) Was[I]=Now[I];
        Seen=Local;
        bWasStowing=bStow;
        bReady=true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHandlingViewTest,"Lastwatch.Gameplay.View.Handling",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHandlingViewTest::RunTest(const FString&)
{
    constexpr float Times[]={.005f,.013f,.004f,.012f,.007f,.012f,.008f,.021f,.002f};
    const FWatchHandsView::FLink Links[]={{TEXT("Host"),0,0.f,0},{TEXT("30 Hz guest"),2,0.f,0},
        {TEXT("20 Hz guest"),3,0.f,0},{TEXT("30 Hz guest, uneven arrival"),2,.012f,0},
        {TEXT("30 Hz guest, lost packets"),2,.012f,9},{TEXT("20 Hz guest, lost packets"),3,.012f,9}};
    for(const auto& Link : Links)
    for(const int32 Rate : {60,144,240,0})
    {
        FWatchHandsView View(Link);
        for(int32 Frame=0;Frame<6000 && View.Stage<13;++Frame)
            View.Advance(Rate ? 1.f/Rate : Times[Frame%UE_ARRAY_COUNT(Times)]);
        const FString Label=FString::Printf(TEXT("%s at %d FPS "),Link.Name,Rate);
        AddInfo(Label+FString::Printf(TEXT("moving %d, repeated %d, backward %d, changes %d, in view %d"),
            View.Moving,View.Held,View.Backward,View.Swaps,View.Exposed));
        TestTrue(Label+TEXT("finishes the session"),View.bDecoded && View.Stage==13 && View.Moving>150);
        // Simulation rules hold at every frame rate and on every link.
        TestTrue(Label+TEXT("lands each blow on the match's tick"),View.bBlow && View.Blows==4);
        TestTrue(Label+TEXT("only a completed reload fills the magazine"),View.bAmmo);
        TestTrue(Label+TEXT("cannot fire during a change"),View.bRefused);
        TestTrue(Label+TEXT("only the match completes an action"),View.bFinish);
        TestEqual(Label+TEXT("weapon is never ready ahead of the match"),View.Early,0);
        TestEqual(Label+TEXT("hands never move backwards"),View.Backward,0);
        TestTrue(Label+TEXT("interrupted reload stays in hand while lowering"),View.bHandoff && View.Handoffs==1);
        if(Link.Lose)
        {
            // A long gap stops the hands at the last known pose.
            TestTrue(Label+TEXT("pauses are short"),View.Held*8<View.Moving);
            continue;
        }
        TestEqual(Label+TEXT("hands never wait for a tick or packet"),View.Held,0);
        TestTrue(Label+TEXT("swing keeps the match's pace"),View.bPace);
        TestTrue(Label+TEXT("weapon changes out of sight"),View.Swaps==13 && View.Exposed==0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLateExchangeTest,"Lastwatch.Gameplay.View.LateExchange",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchLateExchangeTest::RunTest(const FString&)
{
    // The last packet before the exchange, then silence.
    constexpr float Dt=1.f/144.f, Change=Watch::Match::ChangeSeconds;
    FRifleMotion Late;
    Late.bReplicated=Late.bStowing=Late.bPreviouslyArmed=true;
    float Lowest=0;
    bool bWaits=true;
    for(int32 I=0;I<20;++I)
    {
        const float Lower=Late.Exchange(Dt,3.f,Change*.52f,Change,true,false);
        bWaits &= Lower>=Lowest && Late.DrawPhase==1;
        Lowest=Lower;
    }
    TestTrue(TEXT("A late packet never raises the outgoing weapon"),bWaits && Lowest>.99f);

    // The next packet is already well into the draw. The new weapon still
    // rises from its lowest point and finishes only after the match does.
    Late.bStowing=false;
    float Raised=0, Largest=0;
    bool bRises=true;
    for(int32 I=0;I<60;++I)
    {
        const float Left=FMath::Max(0.f,Change*.3f-I*Dt);
        bRises &= Late.Exchange(Dt,3.1f+I*Dt,Left,Change,true,true)==0;
        bRises &= Late.DrawPhase>=Raised && (Left<=0 || Late.DrawPhase<1);
        if(Left>0) Largest=FMath::Max(Largest,Late.DrawPhase-Raised);
        Raised=Late.DrawPhase;
    }
    TestTrue(TEXT("A late exchange raises the new weapon from the bottom"),bRises && Raised==1 && Largest<.075f);

    // Weapon timers share the frame with a view that follows the floor.
    Watch::Player Stair;
    Stair.active=true;
    Stair.floorZ=.18f;
    const auto Before=Watch::View::FPose::Read(Stair);
    Stair.floorZ=.36f;
    Stair.switching=.1f;
    const auto Step=Before.Blend(Watch::View::FPose::Read(Stair),.5f);
    TestTrue(TEXT("A change on the stairs keeps the interpolated floor"),FMath::IsNearlyEqual(Step.Position.Z,27.,.001));
    TestTrue(TEXT("A live timer never completes between ticks"),Watch::View::Remaining(.01f,.016f)>0 &&
        Watch::View::Remaining(0,.016f)==0 && FMath::IsNearlyEqual(Watch::View::Remaining(.1f,.01f),.09f));
    return true;
}
#endif
