#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../ArsenalArt.h"
#include "../../RifleMotion.h"
#include "../../WatchGame.h"
#include "../../WorldFoley.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCarryTest,"Lastwatch.Gameplay.WeaponCarry",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCarryTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace Sound=Watch::Foley;
    using V=FVector;
    for (const int32 Hz : {30,60,144})
    {
        const float Dt=1.f/Hz;
        Watch::Match Game;
        Watch::Player& Player=Game.players[0];
        Player.active=true;
        FRifleMotion M;
        Sound::Director Audio;
        int32 Strikes=0;
        bool bTogether=true, bView=true, bShoulder=true;
        float Radius=0, Fastest=0;
        for (int32 Frame=0; Frame<=Hz*12; ++Frame)
        {
            const float T=Frame*Dt;
            Player.crouch=Frame>=2*Hz && Frame<3*Hz ? 1.f : 0.f;
            Player.sprinting=Frame>=3*Hz;
            if (Frame && Frame<11*Hz)
                Player.x+=Dt*(Player.sprinting ? 8.5f : Player.crouch>0 ? 2.25f : 5.4f);
            const bool Before=M.Feet.left();
            const float PriorRun=M.Run;
            M.Update(Dt,T,V(100.*Player.x,0,0),FRotator::ZeroRotator,
                     false,0,0,1.65f,Player.sprinting,0,0,0,Player.crouch);
            Fastest=FMath::Max(Fastest,FMath::Abs(M.Run-PriorRun)/Dt);
            const Sound::Frame Events=Audio.live(T,{Player.x,0,0},Game,0,false);
            int32 Contacts=0;
            for (int32 I=0; I<Events.count; ++I)
            {
                const auto& E=Events.calls[I];
                if (E.sound!=Sound::Sound::Stone && E.sound!=Sound::Sound::Dirt &&
                    E.sound!=Sound::Sound::Grass && E.sound!=Sound::Sound::Snow &&
                    E.sound!=Sound::Sound::Sand) continue;
                ++Contacts;
                bTogether &= (E.pan<0)==M.Feet.left();
            }
            bTogether &= Contacts==int32(M.Feet.left()!=Before);
            Strikes+=Contacts;
            Radius=FMath::Max(Radius,float(M.EyeShift.Size()));
            bView &= M.EyeShift.Size()<.9 && FMath::Abs(M.EyeShift.X)<.001;
            if (Frame>4*Hz && Frame<11*Hz)
            {
                const FTransform Arm=Art::shootingSleeve(0,M.Grip);
                const V Elbow=M.Grip.TransformPosition(Arm.TransformPosition(V(-42,0,0)));
                bShoulder &= Arm.IsValid() && Elbow.Z<-.65*Elbow.X && Elbow.Y>23.;
            }
        }
        const FString Label=FString::Printf(TEXT("%d Hz "),Hz);
        TestTrue(Label+TEXT("each foot plant and boot sound agree through gait changes"),bTogether && Strikes>=39);
        TestTrue(Label+TEXT("sub-centimetre eye travel settles against a wall"),
                 bView && Radius>.5f && M.Run<.01f && M.EyeShift.IsNearlyZero(.001));
        TestTrue(Label+TEXT("rear coat continues from the wrist to below the frame"),bShoulder);
        TestTrue(Label+TEXT("shoulder turn eases in and out of a run"),Fastest>5 && Fastest<8.15f);
        AddInfo(FString::Printf(TEXT("%d Hz, %d steps, %.3f cm maximum eye travel"),Hz,Strikes,Radius));

        M.AimSeconds=.136f;
        V At=M.LastPosition;
        bool bLocked=true;
        float High=0, Low=0;
        for (int32 Frame=1; Frame<=2*Hz; ++Frame)
        {
            const bool Run=Frame<=Hz;
            const bool Jump=Frame>Hz && Frame<=Hz+Hz/2;
            At.Y+=Dt*(Run ? 850.f : 217.f);
            M.Update(Dt,12+Dt*Frame,At,FRotator(0,90,0),!Run,0,0,1.65f,Run,0,Jump ? .5f : 0.f,Jump ? 2.f : 0.f);
            Low=FMath::Min(Low,M.GroundSpring);
            High=FMath::Max(High,M.GroundSpring);
            if (Frame<=Hz+Hz/5) continue;
            const V Sight=M.Grip.TransformPosition(V(52,16,-7.2));
            bLocked &= M.Aim>.9999f && M.EyeShift.IsNearlyZero(.001) &&
                FMath::Abs(Sight.Y)<.001 && FMath::Abs(Sight.Z)<.001;
        }
        TestTrue(Label+TEXT("fast aim after sprint holds the sight through jump and landing"),bLocked);
        TestTrue(Label+TEXT("landing compresses and recovers once"),High>.8f && Low<-.15f && M.GroundSpring==0);

        // Full running takeoff and touchdown. Do not let the disappearing
        // leg motion knock the whole rifle back into its walking stance.
        for (int32 Frame=0; Frame<=Hz*2; ++Frame)
        {
            const bool Airborne=Frame>=Hz && Frame<Hz*3/2;
            At.X+=850.*Dt;
            M.Update(Dt,14+Dt*Frame,At,FRotator::ZeroRotator,false,0,0,1.65f,
                     true,0,Airborne ? .65f : 0.f);
            if (Frame>=Hz) bShoulder &= M.Run>.995f;
        }
        TestTrue(Label+TEXT("shoulder stays turned through running touchdown"),bShoulder);
    }

    double Lowest=0, Smallest=100.;
    for (int32 Id=0; Id<Watch::Arsenal::Count; ++Id)
    {
        const auto S=Art::sockets(Id);
        const FString Label=FString::Printf(TEXT("Model %d "),Id);
        Watch::Brush Parts[Art::Count],ArmArt;
        Art::make(Parts,Id,0,0,0,&ArmArt);
        TestTrue(Label+TEXT("single shooting sleeve"),ArmArt.pieces.empty()==Watch::Arsenal::melee(Id));
        if (Watch::Arsenal::melee(Id))
        {
            TestTrue(Label+TEXT("no ejection from a hand tool"),Art::ejectionPort(Id).IsZero());
            continue;
        }
        const bool Retained=S.feed==Art::EFeed::Break || S.feed==Art::EFeed::Cylinder;
        const auto& Group=Parts[Retained ? Art::Pack : Art::Fixed];
        bool bPorts=true;
        const int32 Chambers=Retained ? Watch::Arsenal::get(Id).magazine : 1;
        for (int32 Index=0; Index<Chambers; ++Index)
        {
            const V Port=Art::ejectionPort(Id,Index);
            bool bFound=false;
            for (const auto& P : Group.pieces)
                bFound |= (Retained ? P.glow : P.rgb==Art::Workshop::Ink)
                    && Port.Equals(V(P.x,P.y,P.z)*100.,.01);
            bPorts &= bFound;
            if (Retained)
            {
                const auto Open=Art::pose(Id,0,.225f,0,0,0,FTransform::Identity);
                bPorts &= V::Dist(Open.Pack.TransformPosition(Port),Open.Bolt.TransformPosition(Port))>5.;
            }
        }
        TestTrue(Label+TEXT("each case origin coincides with a slot or an exposed shell rim"),bPorts);
        FRifleMotion M;
        M.Weapon=Id;
        double Top=-100.,Bottom=100.;
        bool bArm=true,bVisible=true;
        for (int32 Frame=0; Frame<=200; ++Frame)
        {
            const float Progress=Frame*.005f;
            M.Update(.01f,Frame*.01f,V::ZeroVector,FRotator::ZeroRotator,
                     false,0,2*(1-Progress),2);
            const FTransform Coat=Art::shootingSleeve(Id,M.Grip);
            const V Cuff=Art::Mounts::shootingWrist(S);
            bArm &= Coat.IsValid() && Coat.GetLocation().Equals(Cuff,.001);
            if (Frame>=40 && Frame<=110)
            {
                const double Height=M.Grip.TransformPosition(S.muzzle).Z;
                Top=FMath::Max(Top,Height);
                Bottom=FMath::Min(Bottom,Height);
            }
            if (S.feed!=Art::EFeed::Base) continue;
            const auto Pose=Art::pose(Id,0,M.Reload,M.Action,0,0,M.Grip);
            const V Magazine=(Pose.Pack*M.Grip).TransformPosition(S.packGrip);
            if ((Frame>=40 && Frame<=50) || (Frame>=108 && Frame<=118))
            {
                bVisible &= Pose.bCartridge && Magazine.X>30 && FMath::Abs(Magazine.Y)<.6*Magazine.X &&
                            Magazine.Z>-.50*Magazine.X;
                Lowest=FMath::Min(Lowest,Magazine.Z/Magazine.X);
            }
            if (!Pose.bCartridge) bVisible &= Magazine.Z<-.55*Magazine.X-18.;
        }
        Smallest=FMath::Min(Smallest,Top-Bottom);
        TestTrue(Label+TEXT("rear wrist remains connected and moves through the exchange"),bArm && Top-Bottom>2.);
        TestTrue(Label+TEXT("load passes through view and only changes below it"),bVisible);
    }
    AddInfo(FString::Printf(TEXT("Lowest presented magazine Z/X %.3f, least reload muzzle motion %.2f cm"),
                            Lowest,Smallest));
    return true;
}
#endif
