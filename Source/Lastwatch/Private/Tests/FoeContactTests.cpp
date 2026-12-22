#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../FoeContact.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

namespace WatchFoeChecks
{
    namespace M=FoeMotion;

    // Test against the artwork's actual middle digit and rim, not just the
    // reach coefficient. Reject a pose that stretches or detaches the claw.
    bool Directed(int32 Kind,int32 Side,const FTransform* J,FVector Goal)
    {
        const auto Rig=M::Landmarks(Kind,Side);
        const auto& Arm=J[M::UpperArmL+Side];
        const auto& Fore=J[M::ForearmL+Side];
        const auto& Wrist=J[M::WristL+Side];
        const auto& Claw=J[M::ClawL+Side];
        const FVector Hand=M::Palm(Kind,Side);
        const FVector Finger=M::Knuckles(Kind,Side);
        if (!Arm.TransformPosition(Rig.Elbow).Equals(Fore.TransformPosition(Rig.Elbow),.001) ||
            !Fore.TransformPosition(Hand).Equals(Wrist.TransformPosition(Hand),.001) ||
            !Wrist.TransformPosition(Finger).Equals(Claw.TransformPosition(Finger),.001)) return false;
        for (const auto* Part : {&Arm,&Fore,&Wrist,&Claw})
            if (!Part->IsValid() || !Part->GetScale3D().Equals(FVector::OneVector,.0001)) return false;
        const FVector Base=Arm.TransformPosition(Rig.Shoulder);
        const FVector Joint=Arm.TransformPosition(Rig.Elbow);
        const FVector Tip=Claw.TransformPosition(Hand+M::Finger(Kind,0).Tip);
        const double Upper=FVector::Dist(Base,Joint), Lower=FVector::Dist(Joint,Tip);
        const double Reach=FVector::Dist(Base,Goal);
        const double Nearest=FMath::Max(0.,FMath::Max(Reach-Upper-Lower,FMath::Abs(Upper-Lower)-Reach));
        return FVector::Dist(Tip,Goal)<Nearest+1.1;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeCommitTest,"Lastwatch.Gameplay.Foes.CommittedStrike",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeCommitTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    using Material=Watch::Collision::Material;
    for (int32 Kind=0; Kind<3; ++Kind)
    for (int32 Boards : {120,1})
    {
        Watch::Match Server,Client;
        Server.join(0);
        Server.begin(1048,false);
        Server.phase=Watch::Phase::Night;
        Server.nightLeft=30;
        Server.spawnTimer=10;
        Server.players[0].x=4;
        Server.players[0].y=0;
        Server.gates[1]=Boards;
        auto& E=Server.enemies[0];
        E.alive=true; E.hp=100; E.x=11.08f; E.y=0; E.kind=Kind; E.lane=1;
        M::FState S;
        FTransform J[M::JointCount];
        constexpr float Dt=1.f/120.f;
        int32 Hits=0;
        bool bDirected=true,bRail=true;
        // 120 Hz simulation, 24 Hz packets. For the one-HP board the
        // client sees a gap in the barricade before the FX are emitted.
        for (int32 Frame=0; Frame<102; ++Frame)
        {
            Server.tick(Dt);
            if (Frame%5==0)
            {
                const auto Data=Watch::encode(Server);
                if (!Watch::decode(Data.data(),int(Data.size()),Client))
                {
                    AddError(TEXT("Failed to recover the combat snapshot"));
                    return false;
                }
            }
            const auto& Remote=Client.enemies[0];
            const FTransform Root(FRotator(0,Remote.yaw,0),FVector(Remote.x*100.,Remote.y*100.,0));
            M::Update(S,Kind,Dt,Client.clock,0,Remote.attack,Remote.flash,Remote.crippled,0,J,
                &Root,Remote.engaged,M::Focus(Client,Remote,Root));
            if (!S.bImpact) continue;
            ++Hits;
            bRail &= S.Surface==int32(Boards>60 ? Material::Metal : Material::Wood) &&
                S.Contact.Equals(FVector(998.6,0,77.2),.05) && Client.gates[1]<Boards;
            for (int32 Side=0; Side<(Kind==2 ? 2 : 1); ++Side)
            {
                FVector Goal=Root.InverseTransformPosition(S.Contact);
                if (Kind==2) Goal.Y+=Side ? 16. : -16.;
                bDirected &= WatchFoeChecks::Directed(Kind,Side,J,Goal);
            }
        }
        const FString Label=FString::Printf(TEXT("Model %d, gate %d "),Kind,Boards);
        TestTrue(Label+TEXT("one confirmed front-rail contact per damage event"),Hits==1 && bRail);
        TestTrue(Label+TEXT("articulated fingers reach toward the actual point of impact"),Hits && bDirected);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeTargetsTest,"Lastwatch.Gameplay.Foes.Aim",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeTargetsTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    Watch::Match World;
    World.join(0);
    World.begin(1048,false);
    auto& Keeper=World.players[0];
    auto& E=World.enemies[0];
    E.alive=E.engaged=true;
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        E.kind=Kind;
        E.x=1.32f; E.y=0; E.yaw=180;
        Keeper.x=5; Keeper.y=-5;
        const FTransform Lamp(FRotator(0,180,0),FVector(132,0,0));
        const auto Cage=M::Focus(World,E,Lamp);
        TestTrue(TEXT("tall horns reach higher on the lamp"),
            Cage.bTarget && Cage.Material==int32(Watch::Collision::Material::Metal) &&
            Cage.Point.Equals(Kind==2 ? FVector(55,0,178) : FVector(62.5,0,124),.05));
        E.x=6.f; E.yaw=0;
        Keeper.x=6.55f; Keeper.y=0;
        const FTransform Root(FVector(600,0,0));
        for (float Crouch : {0.f,1.f})
        {
            Keeper.crouch=Crouch;
            const auto Aim=M::Focus(World,E,Root);
            TestTrue(TEXT("track the keeper's torso, accounting for stance"),
                Aim.bTarget && !Aim.Material && FMath::Abs(Aim.Point.Z-72.*Keeper.eyeZ())<.01);
            M::FState S;
            FTransform J[M::JointCount];
            for (int32 I=0; I<=42; ++I)
                M::Update(S,Kind,.01f,I*.01f,0,I==42 ? 1.05f : .42f-I*.01f,0,false,0,J,&Root,true,Aim);
            FVector Goal=Root.InverseTransformPosition(Aim.Point);
            if (Kind==2) Goal.Y-=9.;
            TestTrue(TEXT("a live target gets an aimed blow without debris"),
                     S.bImpact && !S.Surface && WatchFoeChecks::Directed(Kind,0,J,Goal));
            M::FState Evaded;
            M::Update(Evaded,Kind,.01f,0,0,.2f,0,false,0,J,&Root,true,Aim);
            bool bMiss=true;
            for (int32 I=1; I<30; ++I)
            {
                M::Update(Evaded,Kind,.01f,I*.01f,0,FMath::Max(.2f-.01f*I,0.f),0,false,0,J,&Root,false);
                bMiss &= !Evaded.bImpact && Evaded.FocusWeight==0.f;
            }
            TestTrue(TEXT("a broken windup has no contact pulse"),bMiss);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeSupportTest,"Lastwatch.Gameplay.Foes.Footing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeSupportTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    for (int32 Kind=0; Kind<3; ++Kind)
    for (int32 Hz : {30,60,144})
    {
        const float Dt=1.f/Hz;
        const float Cruise=Kind==0 ? 245.f : Kind==1 ? 182.f : 164.f;
        bool bClear=true, bRest=true;
        int32 OnStone=0, Planted=0;
        double Worst=0, SlowLift=0, HighLift=0;
        Watch::Match World;
        World.begin(1048,false);
        auto& E=World.enemies[0];
        E.alive=true; E.kind=Kind; E.y=0; E.yaw=0;
        for (int32 Pass=0; Pass<2; ++Pass)
        {
            // Cross an open foundation, then stop. On the other pass,
            // apply the actual combined chill and injured-leg pace.
            E.x=Pass ? 16.f : 7.5f;
            const float Change=1.2f;
            const float Halt=Pass ? 9.f : 540.f/Cruise;
            M::FState S;
            FVector Prior[2]={};
            bool Support[2]={};
            FTransform J[M::JointCount];
            for (int32 Frame=0; Frame<(Halt+.55f)*Hz; ++Frame)
            {
                const float Time=Frame*Dt;
                const bool bSlow=Pass && Time>Change;
                const float Step=Time<Halt ? Cruise*Dt*(bSlow ? .32f*.18f : 1.f) : 0.f;
                E.x+=.01f*Step;
                const FTransform Root(FVector(E.x*100.,0,0));
                const auto Aim=M::Focus(World,E,Root);
                M::Update(S,Kind,Dt,Time,Step,0,0,bSlow,Kind,J,&Root,false,Aim);
                for (int32 Side=0; Side<2; ++Side)
                {
                    const auto Rig=M::Landmarks(Kind,Side);
                    const FTransform Boot=J[M::FootL+Side]*Root;
                    const FVector At=Boot.TransformPosition(Rig.Boot);
                    const double Floor=At.Z-M::RestHeight(Kind,Side ? 1. : -1.,Rig.SoleHeight,Boot.GetRotation());
                    bClear &= Floor>=-.002 && Boot.IsValid();
                    if (Time>=Halt+.34f)
                        bRest &= S.Contacts[Side].bDown && Floor<.01;
                    if (Pass && Time>Change+1.5f && Time<Halt) SlowLift=FMath::Max(SlowLift,Floor);
                    if (Pass && Time<Change) HighLift=FMath::Max(HighLift,Floor);
                    if (S.Contacts[Side].bDown && Support[Side])
                    {
                        Worst=FMath::Max(Worst,FVector::Dist(Prior[Side],At));
                        ++Planted;
                    }
                    if (FMath::Abs(At.X-1000.)<39.4 && S.Contacts[Side].bDown)
                    {
                        ++OnStone;
                        bClear &= FMath::Abs(Floor-8.6)<.01;
                    }
                    Support[Side]=S.Contacts[Side].bDown;
                    Prior[Side]=At;
                }
            }
        }
        const FString Label=FString::Printf(TEXT("Model %d at %d Hz "),Kind,Hz);
        TestTrue(Label+TEXT("both boots settle promptly on stopping"),bRest);
        TestTrue(Label+TEXT("support follows stone and stays fixed in world space"),
                 bClear && Planted>Hz && OnStone>0 && Worst<.005);
        TestTrue(Label+TEXT("a chilled limp takes low steps instead of hanging in midair"),
                 HighLift>4 && SlowLift>.1 && SlowLift<.36*HighLift);
        AddInfo(Label+FString::Printf(TEXT("%d supports, %d on stone, drift %.5f cm, high %.2f / low %.2f cm"),
            Planted,OnStone,Worst,HighLift,SlowLift));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeYieldTest,"Lastwatch.Gameplay.Foes.Weight",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeYieldTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    float Settle[3]={};
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        M::FState Wounded, Idle;
        FTransform A[M::JointCount], B[M::JointCount];
        const FTransform Root(FVector(1100,200,0));
        const FVector Belt(0,0,M::Gaits[Kind].HipZ);
        double Sag=0;
        bool bPinned=true;
        for (int32 Frame=0; Frame<60; ++Frame)
        {
            const float Dt=1.f/120.f, Time=Frame*Dt;
            // Repeated identical hit values mimic a held snapshot.
            M::Update(Idle,Kind,Dt,Time,0,0,0,false,0,A,&Root,false);
            M::Update(Wounded,Kind,Dt,Time,0,0,Frame<6 ? .09f : 0.f,false,0,B,&Root,false);
            const double Drop=A[M::Pelvis].TransformPosition(Belt).Z-B[M::Pelvis].TransformPosition(Belt).Z;
            Sag=FMath::Max(Sag,Drop);
            if (Drop>.1) Settle[Kind]=Time;
            bPinned &= A[M::FootL].Equals(B[M::FootL],.001) && A[M::FootR].Equals(B[M::FootR],.001);
        }
        TestTrue(TEXT("the body yields after impact and recovers over planted boots"),
            bPinned && Sag>2. && A[M::Pelvis].Equals(B[M::Pelvis],.001));
    }
    TestTrue(TEXT("a warden takes longest to settle, a runner least"),
        Settle[0]+.03f<Settle[1] && Settle[1]+.03f<Settle[2]);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeExtensionTest,"Lastwatch.Gameplay.Foes.Extension",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeExtensionTest::RunTest(const FString&)
{
    namespace M=FoeMotion;
    Watch::Match World;
    World.join(0);
    World.begin(1048,false);
    World.gates[1]=120;
    auto& Keeper=World.players[0];
    auto& E=World.enemies[0];
    E.alive=E.engaged=true;
    const TCHAR* Sites[]={TEXT("standing"),TEXT("crouched"),TEXT("rail"),TEXT("close")};
    for(int32 Kind=0;Kind<3;++Kind)
    for(int32 Case=0;Case<4;++Case)
    {
        const bool Rail=Case==2;
        E.kind=Kind; E.x=Rail ? 11.08f:6.f; E.y=0.f; E.yaw=Rail ? 180.f:0.f;
        Keeper.x=Rail ? 4.f:E.x+(Case==3 ? .55f : Kind==2 ? 2.6f:1.45f);
        Keeper.y=0.f; Keeper.crouch=Case==1 ? 1.f:0.f;
        const FTransform Root(FRotator(0,E.yaw,0),FVector(E.x*100.,0,0));
        const auto Aim=M::Focus(World,E,Root);
        auto Free=Aim;
        Free.bTarget=false;
        bool Stable=Aim.bTarget,Connected=true,Closer=true;
        int Samples=0;
        double Before=0.,After=0.,Peak=0.;
        const auto Spot=Watch::Weak[Kind];
        const FVector Weak(Spot.x*100.,Spot.y*100.,Spot.z*100.);
        for(int32 Id=0;Id<12;++Id)
        {
            M::FState Driven,Rest;
            FTransform Strike[M::JointCount],Reference[M::JointCount];
            // The reference carries the same gait, windup and target but
            // applies the original fixed-shoulder solve at impact.
            for(int32 Frame=0;Frame<=42;++Frame)
            {
                const float T=.731f*Id+.01f*Frame;
                const float Timer=Frame==42 ? 1.05f:.42f-.01f*Frame;
                M::Update(Driven,Kind,.01f,T,0,Timer,0,false,Id,Strike,&Root,true,Aim);
                M::Update(Rest,Kind,.01f,T,0,Timer,0,false,Id,Reference,&Root,true,Free);
                for(int32 Joint:{M::Head,M::Pelvis,M::FootL,M::FootR})
                    Stable &= Strike[Joint].Equals(Reference[Joint],.001);
                const int32 HitPart=Kind==2 ? M::Head:M::Torso;
                Stable &= Strike[HitPart].TransformPosition(Weak).Equals(
                    Reference[HitPart].TransformPosition(Weak),.001);
                for(int32 Side=0;Side<2;++Side)
                {
                    const FVector Shoulder=M::Landmarks(Kind,Side).Shoulder;
                    Connected &= Strike[M::UpperArmL+Side].TransformPosition(Shoulder).Equals(
                        Strike[M::Torso].TransformPosition(Shoulder),.001);
                }
            }
            Stable &= Driven.bImpact;
            for(int32 Side=0;Side<2;++Side)
            {
                if(Kind!=2 && Side!=(Id%3==1 ? 1:0)) continue;
                const FVector Goal=M::ContactGoal(Driven,Kind,Side,Root);
                M::DirectHand(Kind,Side,Reference,Goal,1.f);
                const double OldGap=FVector::Dist(M::ClawPoint(Kind,Side,Reference),Goal);
                const double NewGap=FVector::Dist(M::ClawPoint(Kind,Side,Strike),Goal);
                Before+=OldGap;
                After+=NewGap;
                Peak=FMath::Max(Peak,NewGap);
                ++Samples;
                Closer &= NewGap<=OldGap+.02;
                Connected &= WatchFoeChecks::Directed(Kind,Side,Strike,Goal);
            }
        }
        const FString Label=FString::Printf(TEXT("Model %d %s"),Kind,Sites[Case]);
        AddInfo(FString::Printf(TEXT("%s mean shortfall %.2f -> %.2f cm, peak %.2f cm"),
            *Label,Before/Samples,After/Samples,Peak));
        TestTrue(Label+TEXT(" keeps the hit points and both feet stable"),Stable);
        TestTrue(Label+TEXT(" holds both shoulder pivots and all arm lengths"),Connected);
        TestTrue(Label+TEXT(" reaches closer when necessary and preserves close contact"),
            Closer && (Case>=2 || After<Before-3.*Samples));
    }
    return true;
}
#endif
