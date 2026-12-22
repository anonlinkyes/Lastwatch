#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../RifleMotion.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchShoulderMotionTest, "Lastwatch.Gameplay.Shouldering",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchShoulderMotionTest::RunTest(const FString&)
{
    for (int32 Hz : {30,60,144})
    {
        const float Dt=1.f/Hz;
        bool bTurn=true, bSight=true, bBreak=true, bCarry=true;
        for (int32 Id=0; Id<Watch::Arsenal::Count; ++Id)
        {
            if (Watch::Arsenal::melee(Id)) continue;
            FRifleMotion Rig;
            Rig.Weapon=Id;
            Rig.AimSeconds=Watch::Arsenal::get(Id).raise;
            const FVector Muzzle=Watch::ArsenalArt::sockets(Id).muzzle;
            for (int32 I=0; I<=Hz; ++I)
            {
                Rig.Update(Dt,I*Dt,FVector(850.*I*Dt,0,0),FRotator::ZeroRotator,false,0,0,1,true);
                if (Id==0 && I>Hz/2)
                    bCarry &= Rig.Grip.TransformPosition(Muzzle).Z < -2.;
            }
            bTurn &= Rig.Run>.99f;
            const FRifleMotion Running=Rig;
            const float Budget=Watch::Shoulder::seconds(Id);
            for (const bool bADS : {false,true})
            {
                Rig=Running;
                for (int32 I=1; I*Dt<Budget+Dt-.00001f; ++I)
                {
                    const float Prior=Rig.Run;
                    // While aiming, keep a stale sprint flag high for one packet.
                    Rig.Update(Dt,1.f+I*Dt,FVector(850.+540.*I*Dt,0,0),FRotator::ZeroRotator,
                               bADS,0,0,1,bADS && I*Dt<=.034f);
                    bTurn &= Rig.Run<=Prior+.0001f && Rig.Run>=0 && Prior-Rig.Run<.45f;
                    if (I*Dt<Budget*.55f) bTurn &= Rig.Run>.4f;
                    if (bADS && I==1) bSight &= Rig.Aim>0;
                }
                bSight &= (bADS ? Rig.Raise>.4f : Rig.Aim==0);
                bTurn &= Rig.Run<.0001f && FMath::Abs(Rig.RunSpeed)<.001f;
                bBreak &= FMath::Abs(Rig.Grip.GetRotation().Rotator().Yaw)<9.;
            }
            // A client can miss the release entirely if a snapshot was dropped.
            Rig=Running;
            Rig.Update(Dt,1.f+Budget,Running.LastPosition,FRotator::ZeroRotator,false,1,0,1);
            bBreak &= Rig.Run==0 && Rig.Spring>.12f && FMath::Abs(Rig.Grip.GetRotation().Rotator().Yaw)<9.;
        }
        const FString Label=FString::Printf(TEXT("%d Hz "),Hz);
        TestTrue(Label+TEXT("every firearm returns progressively within its trigger delay"),bTurn);
        TestTrue(Label+TEXT("aiming overlaps the turn, even between sprint updates"),bSight);
        TestTrue(Label+TEXT("the first report never points across the screen"),bBreak);
        TestTrue(Label+TEXT("the running repeater clears the horizon"),bCarry);
    }

    FRifleMotion Hand;
    auto At=[&Hand](float R)
    {
        Hand.Update(1.f/120.f,R*1.65f,FVector::ZeroVector,FRotator::ZeroRotator,false,0,(1-R)*1.65f,1.65f);
        return Hand.CarryAnchor;
    };
    const FVector Outgoing=At(.3585f);
    const FVector Incoming=At(.4925f);
    TestTrue(TEXT("incoming cassette follows a distinct path outside the outgoing wrist"),
             Incoming.X>Outgoing.X+3 && Incoming.Z>Outgoing.Z+1 && Hand.GripClose>.999f);
    At(.655f);
    const FVector Held=Hand.Digits.TransformPosition(FVector(49,19.605,-17.2));
    At(.75f);
    const FVector Released=Hand.Digits.TransformPosition(FVector(49,19.605,-17.2));
    TestTrue(TEXT("fingertips open and clear the seated cassette before the lever returns"),
             Hand.Fret>-43 && Released.Z<Held.Z-4 && Released.Y<Held.Y-3 &&
             Hand.Pack.Equals(FTransform::Identity,.01));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCarryExchangeTest, "Lastwatch.Gameplay.CarryExchange",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCarryExchangeTest::RunTest(const FString&)
{
    for (int32 Hz : {30,60,144,240})
    for (int32 Id=0; Id<Watch::Arsenal::Count; ++Id)
    {
        FRifleMotion Rig;
        Rig.Weapon=Id;
        const float Dt=1.f/Hz;
        const float Duration=Watch::Arsenal::get(Id).reload;
        bool bStable=true;
        for (int32 I=0; I<=Hz; ++I)
        {
            const float T=float(I*60/Hz)/60;
            Rig.Update(Dt,T,FVector(850.*T,0,0),FRotator::ZeroRotator,false,0,0,Duration,true);
            if (I>Hz/2) bStable &= Rig.Run>.99f && FMath::Abs(Rig.Stride-850.f/540.f)<.01f;
        }
        const FString Label=FString::Printf(TEXT("%d Hz model %d "),Hz,Id);
        TestTrue(Label+TEXT("fixed simulation ticks keep the full sprint"),bStable);
        if (Watch::Arsenal::melee(Id)) continue;

        for (int32 I=1; I*Dt<Duration*.4f; ++I)
        {
            const float T=I*Dt;
            Rig.Update(Dt,1+T,FVector(850.+320.*T,0,0),FRotator::ZeroRotator,
                       false,0,Duration-T,Duration,T<.04f,0,0,0,FMath::Min(1.f,T*4));
            bStable &= Rig.Grip.IsValid() && Rig.Reload>0 &&
                (T<Watch::Shoulder::seconds(Id)+Dt || Rig.Run==0);
        }
        const float HandOff=Rig.Reload;
        Rig.bStowing=true;
        Rig.Update(Dt,2,Rig.LastPosition,FRotator::ZeroRotator,false,0,0,Duration);
        TestTrue(Label+TEXT("interrupted exchange stays in hand while lowering"),
                 bStable && HandOff>.3f && Rig.Reload==HandOff);
        Rig.bStowing=false;
        Rig.Weapon=12;
        Rig.Update(Dt,2+Dt,Rig.LastPosition,FRotator::ZeroRotator,false,0,0,Duration);
        TestTrue(Label+TEXT("draw clears the interrupted exchange"),Rig.Reload==0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPeerHandsTest, "Lastwatch.Gameplay.PeerHands",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchPeerHandsTest::RunTest(const FString&)
{
    Watch::Match Authority, Peer;
    FRifleMotion Rig;
    Rig.bReplicated=true;
    constexpr float Dt=1.f/120.f;
    auto Publish=[&]()
    {
        const auto Bytes=Watch::encode(Authority);
        return TestTrue(TEXT("motion snapshot decodes"),Watch::decode(Bytes.data(),int(Bytes.size()),Peer));
    };
    auto Present=[&]()
    {
        const auto& Local=Peer.players[0];
        Rig.Weapon=Local.weapon;
        Rig.SwingDelay=Local.melee() ? Local.shotDelay() : 0.f;
        Rig.SwingLeft=Local.cooldown;
        Rig.Update(Dt,Peer.clock,FVector(0,0,100.*Local.z),FRotator::ZeroRotator,false,Local.shots,
                   Local.reload,Local.reloadSeconds(),false,Local.landing,Local.z,Local.vertical);
    };

    // Actual game timers, sampled every two simulation ticks. Lose a single
    // update during extraction and present four frames per ordinary packet.
    if (!TestTrue(TEXT("a fresh keeper fires the repeater"),Authority.join(0) && Authority.fire(0,0,0))) return false;
    Authority.reload(0);
    Authority.act(0,Watch::Action::Jump);
    const float Duration=Authority.players[0].reloadSeconds();
    float MaxError=0, Up=0, Down=0;
    int32 Landings=0;
    bool bSmooth=true;
    for (int32 Frame=0; Frame<228; ++Frame)
    {
        if (Frame && Frame%2==0) Authority.tick(1.f/60.f);
        if (Frame%4==0 && Frame!=68 && !Publish()) return false;
        const float Before=Rig.Reload, Spring=Rig.GroundSpring;
        Present();
        if (Frame>0 && Frame*Dt<Duration-.05f)
        {
            const float StepSeconds=(Rig.Reload-Before)*Duration;
            bSmooth &= StepSeconds>.4f*Dt && StepSeconds<1.6f*Dt;
            MaxError=FMath::Max(MaxError,FMath::Abs(Rig.Reload*Duration-Frame*Dt));
        }
        Up=FMath::Max(Up,Rig.Air);
        Down=FMath::Min(Down,Rig.Air);
        Landings+=int(Spring<.5f && Rig.GroundSpring>=.5f);
    }
    TestTrue(TEXT("peer reload advances on each rendered frame, including a lost packet"),
             bSmooth && MaxError<.015f && Rig.Reload==0 && Rig.Palm.Equals(FTransform::Identity,.01));
    TestTrue(TEXT("height-only packets produce takeoff, descent and one landing"),
             Up>.4f && Down<-.4f && Landings==1 && Rig.GroundSpring==0);

    if (!TestTrue(TEXT("the completed reload permits a swap"),Authority.swap(0))) return false;
    Authority.tick(Watch::Match::ChangeSeconds+.035f);
    if (!TestTrue(TEXT("the axe starts its windup"),Authority.players[0].melee() && Authority.fire(0,0,0))) return false;
    int32 ContactFrame=INDEX_NONE;
    bool bSwing=true;
    for (int32 Frame=0; Frame<90; ++Frame)
    {
        if (Frame && Frame%2==0) Authority.tick(1.f/60.f);
        if (Frame%4==0 && !Publish()) return false;
        const float Before=Rig.Swing;
        Present();
        if (Frame>0 && Frame*Dt<Rig.SwingDelay-.03f) bSwing &= Rig.Swing>Before;
        if (ContactFrame==INDEX_NONE && Rig.Swing*Rig.SwingDelay>=Watch::Match::BladeContact)
            ContactFrame=Frame;
    }
    TestTrue(TEXT("the peer axe advances between updates and strikes on the contact beat"),
             bSwing && Rig.Swing==0 && FMath::Abs(ContactFrame*Dt-Watch::Match::BladeContact)<.012f);
    AddInfo(FString::Printf(TEXT("120 Hz from 30 Hz snapshots. Peak reload drift %.2f ms, axe contact %.2f ms"),
                            MaxError*1000,ContactFrame*Dt*1000));

    FRifleMotion::FActionPhase Lost;
    const float Start=Lost.Sample(Dt,3,0,4,.8f,1.6f,true);
    float Hold=Start;
    for (int32 I=0; I<120; ++I) Hold=Lost.Sample(Dt,3,0,4,.8f,1.6f,true);
    TestTrue(TEXT("a stalled stream cannot finish a reload"),Hold>Start && (Hold-Start)*1.6f<=.0651f);
    TestTrue(TEXT("a superseding action discards speculative motion"),
             Lost.Sample(Dt,3.1f,0,5,1.6f,1.6f,true)==0);
    TestTrue(TEXT("a host follows the authoritative phase immediately"),
             Lost.Sample(Dt,4,0,5,.5f,2.f,false)==.75f && Lost.Sample(Dt,4,0,5,.25f,1.f,false)==.75f);
    return true;
}
#endif
