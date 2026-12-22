#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../ArsenalRig.h"
#include "../../BrassMotion.h"
#include "../../GunCycle.h"
#include "../../RifleMotion.h"
#include "../../WeaponAudio.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGunCycle,"Lastwatch.Gameplay.Physics.GunCycle",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGunCycle::RunTest(const FString&)
{
    namespace C=Watch::GunCycle;
    namespace B=Watch::CaseMotion;
    namespace Art=Watch::ArsenalArt;
    for(int32 Id=0;Id<12;++Id)
    {
        const auto Cycle=C::timing(Id);
        const float Delay=Watch::Arsenal::stats(Id,1).delay;
        const FString Label=FString::Printf(TEXT("Model %d "),Id);
        const auto Pose=[&](float Time,float Finger=0.f,float Reload=0.f)
        {
            return Art::pose(Id,0,Reload,Finger,0.f,0.f,FTransform::Identity,Delay,0.f,C::action(Id,Time));
        };
        TestTrue(Label+TEXT("returns before the next shot, including fastest chambering"),
            Cycle.lock+Cycle.jitter<Delay && Cycle.lock>Cycle.rear && C::action(Id,0)==0 && C::action(Id,Delay)==0);
        B::Rack Rack;
        if(C::retained(Id))
        {
            TestTrue(Label+TEXT("keeps spent cartridges until opening the cylinder or hinge"),
                Rack.fired(Id,2)==0 && Rack.opened(Id,C::OpenAction-.001f)==0 &&
                Rack.opened(Id,C::OpenAction)==2 && Rack.opened(Id,C::OpenAction+.01f)==0);
            TestTrue(Label+TEXT("no early release even with finger squeezed"),
                Cycle.eject==0.f && Pose(Cycle.rear,1.f).Bolt.GetRotation().GetAngle()<(Id==5 ? .22 : .001));
            TestTrue(Label+TEXT("opens at unloading"),Pose(0,0,C::OpenAction).Bolt.GetRotation().GetAngle()>.12);
            continue;
        }

        TestTrue(Label+TEXT("extracts near full travel"),Rack.fired(Id,1)==1 &&
            Cycle.eject>Cycle.start && Cycle.eject<=Cycle.rear && C::action(Id,Cycle.eject)>.83f);
        if(Id)
        {
            const auto Delta=Art::sockets(Id).boltDelta;
            const auto Rear=Pose(Cycle.rear);
            TestTrue(Label+TEXT("rendered bolt reaches its socket when the rear stop sounds"),
                Delta.X<0 && Rear.Bolt.GetTranslation().Equals(Delta,.001) &&
                Pose(Cycle.eject).Bolt.GetTranslation().Equals(Delta*C::action(Id,Cycle.eject),.001));
            TestTrue(Label+TEXT("firing finger moves separately from the bolt"),
                Pose(0,1).Bolt.GetTranslation().IsNearlyZero() &&
                Rear.Trigger.Equals(Pose(0).Trigger,.001) && Pose(Cycle.lock).Bolt.GetTranslation().IsNearlyZero());
        }
        for(const int32 Hz:{30,60,144})
        {
            const float Dt=1.f/Hz;
            auto Shell=B::Case::launch(Id,0,1,1,FTransform::Identity,FVector::ZeroVector);
            FRifleMotion Rig;
            Rig.Update(Dt,0,FVector::ZeroVector,FRotator::ZeroRotator,false,0,0,1.f);
            Shell.synchronize(Dt,0,Delay);
            float First=-1;
            bool SameClock=true;
            for(int32 I=0;I<=Hz/2;++I)
            {
                Rig.Update(Dt,(I+1)*Dt,FVector::ZeroVector,FRotator::ZeroRotator,false,1,0,1.f);
                if(Shell.age>=0 && First<0) First=Rig.ShotAge;
                SameClock&=FMath::Abs((Shell.age+Cycle.eject)-Rig.ShotAge)<.00001f;
                if(!Id)
                {
                    // The starter retains its original lever and finger timing.
                    const float Expected=FRifleMotion::Ease(.008f,.052f,Rig.ShotAge)*
                        (1.f-FRifleMotion::Ease(.055f,.126f,Rig.ShotAge));
                    SameClock&=FMath::Abs(Rig.Action-Expected)<.00001f &&
                        FMath::Abs(Rig.Bolt.GetTranslation().X+4.3*Expected)<.00001;
                }
                Shell.tickAge(Dt);
            }
            TestTrue(Label+FString::Printf(TEXT("first visible frame follows extraction at %d Hz"),Hz),
                SameClock && First>=Cycle.eject-.00001f && First<=Cycle.eject+Dt+.00001f);
        }
    }
    TestTrue(TEXT("Tools, invalid models and times have no moving slide"),
        C::action(-1,.04f)==0 && C::action(16,.04f)==0 && C::action(12,.04f)==0 && C::action(3,-1)==0);
    const float Repeat=Watch::Arsenal::get(10).delay;
    auto Fresh=B::Case::launch(10,0,2,0,FTransform::Identity,FVector::ZeroVector);
    auto Older=B::Case::launch(10,0,1,0,FTransform::Identity,FVector::ZeroVector);
    Fresh.synchronize(.016f,0,Repeat);
    Older.synchronize(.016f,1,Repeat);
    TestTrue(TEXT("A merged SMG update releases the prior case one full cycle earlier"),
        Fresh.age<0 && Older.age>0 && FMath::IsNearlyEqual(Older.age-Fresh.age,Repeat));

    // Inspect the actual receiver transient in the dry right channel. The
    // first difference separates the sharp metal stop from outdoor echoes.
    TArray<int16> Scratch;
    constexpr auto Bolt=C::timing(1);
    for(float Contact:{Bolt.rear,Bolt.lock})
    {
        double Before=0,At=0;
        for(int32 Take=0;Take<3;++Take)
        {
            const auto& Signal=WatchWeaponAudio::Take(1,0,0,0,Take,Scratch);
            const auto Attack=[&](float Seconds)
            {
                const int32 Start=2*FMath::RoundToInt(48000.f*Seconds)+1;
                double Power=0;
                for(int32 I=Start;I<Start+2*288 && I<Signal.Num();I+=2)
                    Power+=FMath::Square(double(Signal[I])-Signal[I-2]);
                return Power;
            };
            Before+=Attack(Contact-.009f);
            At+=Attack(Contact);
        }
        TestTrue(FString::Printf(TEXT("Saltglass receiver transient at %.0f ms"),1000*Contact),At>2*Before);
    }
    return true;
}
#endif
