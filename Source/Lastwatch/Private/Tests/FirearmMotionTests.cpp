#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../ArsenalArt.h"
#include "../../RifleMotion.h"
#include "../../WatchGame.h"
#include "Misc/AutomationTest.h"

namespace WatchWeaponChecks
{
    static Watch::ArsenalArt::FArmPose At(const FRifleMotion& Rig,bool bEmpty,int Spent=0)
    {
        const int Id=Rig.Weapon;
        return Watch::ArsenalArt::pose(Id,0,Rig.Reload,Rig.Action,0,0,Rig.Grip,Watch::Arsenal::get(Id).delay,
            0,Watch::GunCycle::action(Id,Rig.ShotAge),0,Rig.ShotAge,Rig.Run,bEmpty,Spent);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFirearmResponseTest,"Lastwatch.Gameplay.Physics.FirearmResponse",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFirearmResponseTest::RunTest(const FString&)
{
    namespace A=Watch::Arsenal;
    namespace M=Watch::FirearmMotion;
    using WatchWeaponChecks::At;
    for (int Hz : {30,60,144})
    {
        const float Dt=1.f/Hz;
        double Across[A::Count]={}, Peak[A::Count]={};
        for (int Id=0; Id<A::Count; ++Id)
        {
            if (A::melee(Id)) continue;
            const auto& Model=A::get(Id);
            FRifleMotion Rig;
            Rig.Weapon=Id;
            Rig.AimSeconds=Model.raise;
            Rig.RecoilScale=Model.kick;
            int Samples=0;
            bool bIndex=true;
            for (int I=0; I<=Hz; ++I)
            {
                Rig.Update(Dt,I*Dt,FVector(850.*I*Dt,0,0),FRotator::ZeroRotator,false,0,0,1,true);
                if (I<=Hz/2) continue;
                const auto Index=Id ? At(Rig,false).Trigger : Rig.Trigger;
                bIndex &= Index.GetRotation().GetAngle()>.30;
                Across[Id]-=Rig.Grip.GetRotation().Rotator().Yaw;
                ++Samples;
            }
            Across[Id]/=Samples;
            for (int I=1; I<=Hz; ++I)
                Rig.Update(Dt,1.f+I*Dt,FVector(850,0,0),FRotator::ZeroRotator,true,0,0,1);
            const auto Reference=Rig.Grip;
            const FVector Sight=Reference.TransformPosition(FVector(52,16,-7.2));
            const auto Trigger=Id ? At(Rig,false).Trigger : Rig.Trigger;
            bIndex &= Trigger.Equals(FTransform::Identity,.001);
            bool bCentred=FMath::Abs(Sight.Y)+FMath::Abs(Sight.Z)<.001 && Rig.Aim==1.f;
            float Low=0;
            for (int I=0; I<=Hz/2; ++I)
            {
                Rig.Update(Dt,2.f+I*Dt,FVector(850,0,0),FRotator::ZeroRotator,true,1,0,1);
                bCentred &= Rig.Grip.IsValid() && Rig.EyeShift.IsNearlyZero();
                Peak[Id]=FMath::Max(Peak[Id],Rig.Grip.GetRotation().Rotator().Pitch);
                Low=FMath::Min(Low,Rig.Spring);
            }
            const FString Name=FString::Printf(TEXT("%d Hz %s "),Hz,UTF8_TO_TCHAR(Model.name));
            TestTrue(Name+TEXT("finger alongside guard in sprint, back on trigger after ADS"),bIndex);
            TestTrue(Name+TEXT("sight returns to the aim ray, eye never rotates with the gun"),
                bCentred && Reference.Equals(Rig.Grip,.001) && Peak[Id]>.45 && Low<-.0001f);
            if (!Id) continue;
            const auto P=M::profile(Id);
            const auto Early=M::reaction(Rig.Reports,1,P.Thrust);
            const auto Later=M::reaction(Rig.Reports,1,P.Rise);
            TestTrue(Name+TEXT("rearward travel leads muzzle climb"),
                Early.Push>Later.Push && Later.Climb>Early.Climb && Later.Climb>.99f);
        }
        TestTrue(TEXT("a sidearm stays tucked closer to the sight line than a carbine or long gun"),
            Across[3]+4.<Across[10] && Across[10]+4.<Across[6] && Across[10]+3.<Across[1]);
        TestTrue(TEXT("wrist, shoulder, and SMG impulses stay distinct at gameplay rates"),
            Peak[10]<Peak[3] && Peak[3]<Peak[5] && Peak[3]<Peak[6]);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLoadTransferTest,"Lastwatch.Gameplay.Physics.LoadTransfer",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchLoadTransferTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    for (int Id=1; Id<Watch::Arsenal::Count; ++Id)
    {
        if (Watch::Arsenal::melee(Id)) continue;
        auto Weight=[Id](float Phase,bool bEmpty)
        {
            FVector Shift=FVector::ZeroVector;
            FRotator Turn=FRotator::ZeroRotator;
            Watch::FirearmMotion::reloadWeight(Id,Phase,bEmpty,Shift,Turn);
            return FTransform(Turn,Shift);
        };
        const FString Label=FString::Printf(TEXT("Model %d "),Id);
        TestTrue(Label+TEXT("settles before reload completes"),
            Weight(.98f,false).Equals(FTransform::Identity,.001));
        if (Watch::GunCycle::retained(Id))
        {
            const auto Lock=Weight(.838f,true);
            TestTrue(Label+TEXT("hinge lifts or cylinder moves laterally at lock"),
                Id==5 ? Lock.GetLocation().Y>.5 : Lock.GetLocation().Z>.5);
            continue;
        }
        const bool bStop=Id==1 || Id==3 || Id==4;
        TestTrue(Label+TEXT("no second pull on a locked-open action"),
            Weight(.742f,true).Equals(FTransform::Identity,.001)==bStop &&
            Weight(.742f,false).GetLocation().X<-.5);
        FRifleMotion Rig;
        Rig.Weapon=Id;
        Rig.Grip=FTransform::Identity;
        const auto S=Art::sockets(Id);
        Rig.Reload=.32f;
        const auto Light=WatchWeaponChecks::At(Rig,true);
        const auto Heavy=WatchWeaponChecks::At(Rig,false);
        TestTrue(Label+TEXT("partly filled box tucks closer on withdrawal"),
            Light.Pack.TransformPosition(S.packGrip).X-Heavy.Pack.TransformPosition(S.packGrip).X>1.);
        double Prior=100.;
        bool bAligned=true;
        for (int I=514; I<=590; ++I)
        {
            Rig.Reload=I*.001f;
            const auto Pose=WatchWeaponChecks::At(Rig,true);
            const auto Offset=S.packFrame.UnrotateVector(Pose.Pack.TransformPosition(S.packGrip)-S.packGrip);
            bAligned &= Pose.Pack.GetRotation().Equals(FQuat::Identity,.001) &&
                FMath::Abs(Offset.Y)+FMath::Abs(Offset.Z)<.001 && -Offset.X<=Prior+.001;
            Prior=-Offset.X;
        }
        TestTrue(Label+TEXT("straight insertion through catch at .590"),bAligned && FMath::Abs(Prior)<.001);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBurstCarryTest,"Lastwatch.Gameplay.Physics.BurstCarry",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchBurstCarryTest::RunTest(const FString&)
{
    namespace M=Watch::FirearmMotion;
    constexpr float Dt=1.f/120;
    for (int Id : {9,10,11})
    {
        const float Period=Watch::Arsenal::get(Id).delay;
        FRifleMotion Rig;
        Rig.Weapon=Id;
        Rig.bReplicated=true;
        auto Show=[&Rig](int Shots,float Time)
        {
            Rig.Update(Dt,Time,FVector::ZeroVector,FRotator::ZeroRotator,false,Shots,0,1);
        };
        Show(0,0);
        Show(3,.3f);
        const auto Combined=M::reaction(Rig.Reports,3,Rig.ShotAge);
        M::History Single;
        Single.Model=Id;
        const auto Alone=M::reaction(Single,3,Rig.ShotAge);
        TestTrue(TEXT("coalesced reports preserve the preceding shoulder motion"),
            FMath::IsNearlyEqual(Rig.Reports.Previous,Period+Rig.ShotAge,.0001f) &&
            FMath::IsNearlyEqual(Rig.Reports.Older,2.f*Period+Rig.ShotAge,.0001f) &&
            FMath::Abs(Combined.Climb-Alone.Climb)>.001f);
        bool bFinite=true;
        for (int I=1; I<18; ++I)
        {
            Show(3+I,.3f+I*Dt);
            bFinite &= Rig.Grip.IsValid() && Rig.Spring<1.5f && Rig.Spring>.1f &&
                Rig.Reports.Previous>=.7f*Period && Rig.Reports.Older>Rig.Reports.Previous;
        }
        TestTrue(TEXT("queued snapshots cannot stack independent recoil peaks"),bFinite);
        Rig.Weapon=1;
        Show(20,.47f);
        TestTrue(TEXT("changing guns cannot transfer a recoil tail or cycle a fresh bolt"),
            Rig.Spring==0 && Rig.ShotAge==1 && WatchWeaponChecks::At(Rig,false).Bolt.Equals(FTransform::Identity,.001));
        Rig.Weapon=Id;
        Show(MAX_int32,.49f);
        Show(1,.51f);
        TestTrue(TEXT("a rolling shot count fires once with no previous contribution"),
            Rig.ShotAge<Dt && Rig.Spring>0 && Rig.Reports.Previous==1 && Rig.Reports.Older==1);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchManualCycleTest,"Lastwatch.Gameplay.Physics.ManualCycle",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchManualCycleTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    for (int Id : {1,3,4})
    {
        const auto S=Art::sockets(Id);
        const auto Lock=Watch::GunCycle::timing(Id);
        const FTransform Support(S.supportFrame,S.support);
        const FTransform Magazine(S.packFrame,S.packGrip);
        bool bHolds=true, bDry=true, bMagazine=true, bSleeve=true, bClosed=true;
        for (int Hz : {30,60,144})
        for (int Training : {0,4,254})
        for (int Ammo : {1,2})
        {
            Watch::Match Game;
            Game.join(0);
            auto& P=Game.players[0];
            P.weapon=Id;
            P.owned|=1<<Id;
            P.speed=Training;
            P.rank=1+Training;
            P.ammo=Ammo;
            FRifleMotion Rig;
            Rig.Weapon=Id;
            const float Dt=1.f/Hz;
            auto Show=[&]()
            {
                Rig.Update(Dt,Game.clock,FVector::ZeroVector,FRotator::ZeroRotator,false,
                           P.shots,P.reload,P.reloadSeconds());
                return WatchWeaponChecks::At(Rig,P.ammo==0,P.capacity()-P.ammo);
            };
            Show();
            if (!TestTrue(TEXT("round fired"),Game.fire(0,0,0))) return false;
            bool bSawLock=false;
            for (int I=0; I<Hz*3; ++I)
            {
                Game.tick(Dt);
                const auto Pose=Show();
                const float Age=Rig.ShotAge, R=Rig.Reload;
                const auto Hand=Support*Pose.Palm;
                if (Id==1 && ((Age>=Lock.start && Age<=Lock.lock && R<.169f) ||
                               (R>=.681f && R<=.817f)))
                {
                    bHolds &= Hand.Equals(Art::Mounts::tabGrip(Id,Pose.Bolt),.001);
                    bSawLock=true;
                }
                bSleeve &= Pose.Sleeve.GetLocation().Equals(Pose.Palm.TransformPosition(S.wrist),.001);
                if (Ammo==1 && Age>=Lock.rear && R>0 && R<.756f)
                {
                    bDry &= Pose.Bolt.GetLocation().Equals(S.boltDelta,.001);
                    if (Id!=1) bSawLock=true;
                }
                if (R>.23f && R<.605f)
                    bMagazine &= Hand.Equals(Magazine*Pose.Pack,.001);
                if (R==0 && Age>.45f)
                {
                    bClosed &= Pose.Palm.Equals(FTransform::Identity,.001) &&
                        Pose.Bolt.Equals(FTransform::Identity,.001) &&
                        P.ammo==(Ammo==1 ? P.capacity():1);
                    break;
                }
            }
            if (Ammo==1 || Id==1) bHolds &= bSawLock;
        }
        const FString Label=FString::Printf(TEXT("Model %d "),Id);
        TestTrue(Label+TEXT("working hand follows the straight pull"),bHolds);
        TestTrue(Label+TEXT("empty breech stays open until the new magazine seats"),bDry);
        TestTrue(Label+TEXT("glove and load travel together"),bMagazine);
        TestTrue(Label+TEXT("forearm follows wrist during the handoff"),bSleeve);
        TestTrue(Label+TEXT("assembly returns to rest with the expected ammunition"),bClosed);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchChamberIndexTest,"Lastwatch.Gameplay.Physics.ChamberIndex",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchChamberIndexTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    constexpr auto Pawl=Watch::GunCycle::timing(5);
    const auto S=Art::sockets(5);
    const auto Ring=Art::ejectionPort(5);
    bool bNext=true, bSmooth=true, bRims=true, bReseat=true;
    for (int Spent=1; Spent<=6; ++Spent)
    {
        FRifleMotion Rig;
        Rig.Weapon=5;
        Rig.Grip=FTransform::Identity;
        const auto Round=Art::ejectionPort(5,Spent);
        const auto Last=Art::ejectionPort(5,Spent-1);
        double Previous=10.;
        for (int I=0; I<=40; ++I)
        {
            Rig.ShotAge=FMath::Lerp(Pawl.rear,Pawl.lock,I/40.f);
            const auto Pose=WatchWeaponChecks::At(Rig,Spent==6,Spent);
            const auto Front=Pose.Pack.TransformPosition(Round);
            const double Remaining=FVector::Dist(Front,Ring);
            bSmooth &= Remaining<=Previous+.0001 && (I==0 || Previous-Remaining<.1);
            if (!I) bNext &= Pose.Bolt.TransformPosition(Last).Equals(Ring,.001);
            Previous=Remaining;
            bRims &= Front.Equals(Pose.Bolt.TransformPosition(Round),.001);
        }
        bNext &= Previous<.001;
        Rig.ShotAge=1.f;
        for (int I=0; I<=100; ++I)
        {
            Rig.Reload=I*.01f;
            const auto Pose=WatchWeaponChecks::At(Rig,Spent==6,Spent);
            const auto Normal=WatchWeaponChecks::At(Rig,false,0);
            bReseat &= Normal.Palm.Equals(Pose.Palm,.001) &&
                Pose.Pack.TransformPosition(S.packGrip).Equals(Normal.Pack.TransformPosition(S.packGrip),.001);
            if (I>73) bReseat &= Pose.Bolt.Equals(Normal.Bolt,.001) && Pose.Pack.Equals(Normal.Pack,.001);
            if (I<22 || I>60) bRims &= Pose.Pack.TransformPosition(Round).Equals(Pose.Bolt.TransformPosition(Round),.001);
        }
    }
    TestTrue(TEXT("each chamber carries through to the next stop"),bNext && bSmooth);
    TestTrue(TEXT("seated rims stay in the rotating bores"),bRims);
    TestTrue(TEXT("loader does not turn the hand and every fresh load indexes back to zero"),bReseat);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSaltglassContactTest,"Lastwatch.Gameplay.Physics.SaltglassContact",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSaltglassContactTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    namespace Sculpt=Watch::Sculpt;
    Watch::Brush Parts[Art::Count],Tips,Roots,Thumb,Trigger;
    Art::make(Parts,1,0,0);
    Art::hands(Tips,Roots,Thumb,Trigger,1);
    // Measure both sides of the grasp against the drawn ball, shaft and
    // end button, in millimetres in the moving bolt's coordinate system.
    struct FHandlePart { FVector Centre,Half; FQuat Rotation; bool bBall; };
    TArray<FHandlePart> Handle;
    for (const auto& P:Parts[Art::Bolt].pieces)
    {
        if (FMath::Abs(P.x-.353f)>.0001f || P.y>.14f) continue;
        Handle.Add(FHandlePart{FVector(P.x,P.y,P.z)*1000.,FVector(P.sx,P.sy,P.sz)*500.,
            FRotator(P.pitch,P.yaw,P.roll).Quaternion(),P.kind==2});
    }
    Sculpt::FModel Bone,Pad;
    Bone.Build(Sculpt::Finger);
    Pad.Build(Sculpt::FingerPad);
    auto Surface=[&](const Watch::Brush& Brush)
    {
        TArray<FVector> Vertices;
        for (const auto& P:Brush.pieces)
        {
            if (P.kind!=Sculpt::Finger && P.kind!=Sculpt::FingerPad) continue;
            const FVector Mid=FVector(P.x,P.y,P.z)*1000., Size=FVector(P.sx,P.sy,P.sz)*1000.;
            const auto Rotation=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
            for (const auto& V:(P.kind==Sculpt::Finger ? Bone:Pad).Nodes)
                Vertices.Add(Mid+Rotation.RotateVector(V.P*Size));
        }
        return Vertices;
    };
    const auto Pads=Surface(Tips), Opposing=Surface(Thumb);
    if (!TestTrue(TEXT("the full lever and both gripping surfaces are present"),
                  Handle.Num()==3 && Pads.Num()>8000 && Opposing.Num()>2000)) return false;
    auto Clearance=[&](const TArray<FVector>& Points,const FTransform& Relative)
    {
        const auto Shift=Relative.GetTranslation()*10.;
        double Nearest=1.e4;
        for (const FVector& P:Points)
        {
            const FVector At=Relative.TransformVector(P)+Shift;
            if (FMath::Abs(At.X-353.)>24.) continue;
            for (const auto& Part:Handle)
            {
                const auto V=Part.Rotation.UnrotateVector(At-Part.Centre);
                const double Gap=Part.bBall ? ((V/Part.Half).Size()-1.)*Part.Half.GetMin() :
                    FMath::Max(FMath::Abs(V.Z)-Part.Half.Z,V.Size2D()-Part.Half.X);
                Nearest=FMath::Min(Nearest,Gap);
            }
        }
        return Nearest;
    };
    double Nearest=1.e4, Furthest=-1.e4;
    FRifleMotion Rig;
    Rig.Weapon=1;
    Rig.Grip=FTransform::Identity;
    auto Measure=[&](bool bPinch)
    {
        const auto Pose=WatchWeaponChecks::At(Rig,false);
        const auto Local=Pose.Bolt.Inverse();
        const auto Fingers=Clearance(Pads,Pose.Digits*Local);
        const auto Opposed=Clearance(Opposing,Pose.Thumb*Local);
        Nearest=FMath::Min(Nearest,FMath::Min(Fingers,Opposed));
        if (bPinch) Furthest=FMath::Max(Furthest,FMath::Max(Fingers,Opposed));
    };
    constexpr auto Lock=Watch::GunCycle::timing(1);
    for (int I=0; I<108; ++I)
    {
        Rig.ShotAge=.004f*I;
        Measure(Rig.ShotAge>=Lock.start && Rig.ShotAge<=Lock.lock);
    }
    Rig.ShotAge=1.f;
    for (int I=0; I<=20; ++I)
    {
        Rig.Reload=.682f+I*.0066f;
        Measure(true);
    }
    AddInfo(FString::Printf(TEXT("Saltglass closest leather %.2f mm, largest held gap %.2f mm"),Nearest,Furthest));
    TestTrue(TEXT("approach, pull and release clear the bolt handle"),Nearest>-.85);
    TestTrue(TEXT("thumb and fingers stay on opposite sides of the handle"),Furthest<1.2);
    return true;
}
#endif
