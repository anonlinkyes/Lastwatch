#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../FoeMotion.h"
#include "../../StrikeMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeBraceTest,"Lastwatch.Gameplay.Foes.Brace",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeBraceTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    namespace Hits=Watch::StrikeMotion;
    for (int32 Kind=0;Kind<3;++Kind)
    {
        double Worst=0., Reach=0., Lift=0.;
        int32 Supports=0;
        bool bStationary=true,bReplant=true,bStable=true,bStraight=true;
        for (int32 Rate : {30,60,144})
        for (int32 Case=0;Case<5;++Case)
        {
            const float Dt=1.f/Rate;
            const int32 Weapon=Case==0 ? 3 : Case==1 ? 15 : 6;
            Hits::Reaction Force;
            Force.add(Case==2 ? 0.f : -1.f,Case==2 ? 1.f : 0.f,
                Hits::push(Weapon,1,1,false,0,false),Kind);
            M::FState S;
            FTransform J[M::JointCount];
            FVector Prior[2]={FVector::ZeroVector,FVector::ZeroVector};
            FVector PriorPoint=FVector::ZeroVector;
            bool Planted[2]={};
            bool bLift=false;
            double Phase=0;
            for (int32 I=0;I<=Rate;++I)
            {
                const float Time=I*Dt;
                const float Recoil=Case<3 ? 100.f*(1.f-FMath::Exp(-Hits::Drag*Time)) : 0.f;
                const float Turn=Case==3 ? 84.f*M::Smooth(Time/.49f) : 0.f;
                const FVector Place(1890.+Recoil*Force.x+(Case==4 ? 198.*Time : 0.),-133.+Recoil*Force.y,0);
                const FTransform Root(FRotator(0,Turn,0),Place);
                const float Travel=I ? float(FVector::Dist(Place,PriorPoint)) : 0.f;
                PriorPoint=Place;
                M::Update(S,Kind,Dt,Time,Travel,0,Case<3 ? FMath::Max(0.f,.095f-Time) : 0.f,
                    false,Kind,J,&Root);
                if (!I) Phase=S.Phase;
                if (Case!=4) bStationary &= S.Phase==Phase;
                for (int32 Side=0;Side<2;++Side)
                {
                    const auto Rig=M::Landmarks(Kind,Side);
                    const FTransform Foot=J[M::FootL+Side]*Root;
                    const FVector P=Foot.TransformPosition(Rig.Boot);
                    const double Floor=P.Z-M::RestHeight(Kind,Side ? 1. : -1.,Rig.SoleHeight,Foot.GetRotation());
                    bStable &= Floor>=-.01 && Foot.IsValid();
                    const bool Down=Floor<.0001;
                    if (Down && Planted[Side])
                    {
                        Worst=FMath::Max(Worst,FVector::Dist(P,Prior[Side]));
                        ++Supports;
                    }
                    Planted[Side]=Down;
                    Prior[Side]=P;
                    Reach=FMath::Max(Reach,J[M::ThighL+Side].GetScale3D().X);
                    if (Case==1) Lift=FMath::Max(Lift,Floor);
                    bLift |= Floor>1.;
                    if (Case==4) bStraight &= S.Contacts[Side].Step==0;
                }
            }
            if (Case!=4) bReplant &= Planted[0] && Planted[1] && bLift==(Case!=0);
            else bStraight &= bLift;
        }
        const FString Label=FString::Printf(TEXT("Species %d "),Kind);
        TestTrue(Label+TEXT("reverse and crossing hits never wind the forward gait"),bStationary);
        TestTrue(Label+TEXT("light hits stay grounded, shoves and turns take a catch step"),bReplant && Lift>5.);
        TestTrue(Label+TEXT("the feet stay put during support and clear the floor during swing"),
            bStable && Supports>500 && Worst<.003 && Reach<1.28 && bStraight);
        AddInfo(FString::Printf(TEXT("%s%d contacts, worst drift %.6f cm, catch %.2f cm, peak leg scale %.3f"),
            *Label,Supports,Worst,Lift,Reach));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeGraspTest,"Lastwatch.Gameplay.Foes.Grasp",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeGraspTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    for (int32 Kind=0;Kind<3;++Kind)
    {
        bool bConnected=true,bActive=true;
        for (int32 Rate : {30,60,144})
        {
            M::FState State;
            FTransform J[M::JointCount];
            double Open=-90., Closed=90.;
            for (int32 I=0;I<=Rate*2;++I)
            {
                const float Time=float(I)/Rate;
                const float Attack=Time<.42f ? .42f-Time : 1.47f-Time;
                if (Time<.75f) M::Update(State,Kind,1.f/Rate,Time,0,Attack,0,false,0,J);
                FTransform Pose[M::JointCount];
                for (int32 K=0;K<M::JointCount;++K) Pose[K]=J[K];
                if (Time>=.75f) M::Fall(Time-.75f,Kind,0,Pose,FVector(-1,.34,0));
                const FVector Pin=M::BeltPin(Kind);
                bConnected &= Pose[M::Pelvis].TransformPosition(Pin).Equals(Pose[M::Hem].TransformPosition(Pin),.001);
                for (int32 Side=0;Side<2;++Side)
                {
                    const FVector Palm=M::Palm(Kind,Side), Fingers=M::Knuckles(Kind,Side);
                    const auto& Fore=Pose[M::ForearmL+Side];
                    const auto& Hand=Pose[M::WristL+Side];
                    const auto& Claws=Pose[M::ClawL+Side];
                    bConnected &= Hand.IsValid() && Claws.IsValid() &&
                        Fore.TransformPosition(Palm).Equals(Hand.TransformPosition(Palm),.001) &&
                        Hand.TransformPosition(Fingers).Equals(Claws.TransformPosition(Fingers),.001);
                    if (Side!=0 || Time>.74f) continue;
                    const double Pitch=(Hand.GetRotation().Inverse()*Claws.GetRotation()).Rotator().Pitch;
                    if (Time<.47f) Open=FMath::Max(Open,Pitch);
                    else Closed=FMath::Min(Closed,Pitch);
                }
            }
            bActive &= Open>14. && Open-Closed>20.;
        }
        const FString Label=FString::Printf(TEXT("Species %d "),Kind);
        TestTrue(Label+TEXT("palm, finger roots and torn sash stay attached through contact and fall"),bConnected);
        TestTrue(Label+TEXT("the lead hand opens, then hooks across its target"),bActive);
    }
    return true;
}
#endif
