#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../PipMotion.h"
#include "../../SculptSurface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPipMotionTest, "Lastwatch.Gameplay.PipMotion",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchPipMotionTest::RunTest(const FString&)
{
    namespace Rig = Watch::Pip;
    Watch::Brush Parts[Rig::Count];
    Rig::make(Parts);
    for (const Watch::Brush& Part : Parts)
        if (Part.pieces.empty()) return TestTrue(TEXT("Every fox joint has geometry"),false);

    constexpr float Dt=1.f/60.f;
    PipMotion::FState S;
    FTransform Bones[Rig::Count];
    bool bJoined=true, bClear=true, bFinite=true, bSmooth=true, bInMotion=false;
    FVector Previous(0,0,34);
    for (int32 I=0; I<1200; ++I)
    {
        const float T=I*Dt;
        const float Travel=T<14.f ? 0.f : Dt*FMath::Min(672.f,(T-14.f)*176.f);
        PipMotion::Update(S,Dt,T,Travel,T>=13.f,true,T>=13.f ? 25.f : 0.f,false,Bones);
        const FVector Centre=Bones[Rig::Body].TransformPosition(FVector(0,0,34));
        bSmooth &= FVector::Dist(Previous,Centre)<4.5;
        Previous=Centre;
        for (const FTransform& Bone : Bones) bFinite &= Bone.IsValid();
        for (int J=0; J<4; ++J)
        {
            const double Length=J<2?16.:14.;
            const FTransform& Upper=Bones[Rig::FrontLeft+J];
            const FTransform& Shin=Bones[Rig::ShinFL+J];
            const FTransform& Paw=Bones[Rig::PawFL+J];
            bJoined &= Upper.TransformPosition(FVector(0,0,-Length)).Equals(Shin.GetTranslation(),.01);
            FVector End=Shin.TransformPosition(FVector(0,0,-Length));
            if (J>=2)
            {
                const FTransform& Hock=Bones[Rig::HockLeft+J-2];
                bJoined &= End.Equals(Hock.GetTranslation(),.01);
                End=Hock.TransformPosition(FVector(0,0,-9));
            }
            bJoined &= End.Equals(Paw.TransformPosition(FVector(0,0,3.7)),.01);
            bClear &= Paw.GetTranslation().Z>=0 && Shin.GetTranslation().Z>=4.29;
            bInMotion |= Paw.GetTranslation().Z>4.;
            if (I<780) bClear &= Paw.GetTranslation().Z<.01;
        }
        if (I==143)
            TestTrue(TEXT("Investigates a scent"),S.Sniff>.94f &&
                Bones[Rig::Head].TransformPosition(FVector(52,0,55)).Z<18.);
        if (I==420) TestTrue(TEXT("Rests on haunches"),S.Sit>.95f && Centre.Z<26.);
        if (I==750) TestTrue(TEXT("Settles on the ground"),S.Lie>.95f && Centre.Z<16.);
        if (I==836) TestTrue(TEXT("Stands to guard"),S.Guard>.97f && Centre.Z>30.);
    }
    TestTrue(TEXT("Connected hips, knees, hocks and paws"),bJoined && bFinite);
    TestTrue(TEXT("Paws plant at ground level and lift on swing"),bClear && bInMotion);
    TestTrue(TEXT("Spine moves continuously when roused or running"),bSmooth);

    S={};
    S.Cycle=.08f;
    S.Effort=1;
    S.Speed=120;
    PipMotion::Update(S,Dt,2,2,false,true,0,false,Bones);
    const FVector First=Bones[Rig::PawFL].GetTranslation();
    PipMotion::Update(S,Dt,2+Dt,2,false,true,0,false,Bones);
    TestTrue(TEXT("Planted forepaw cancels exact forward travel"),
             First.Equals(Bones[Rig::PawFL].GetTranslation()+FVector(2,0,0),.01));
    S.Cycle=.99999f;
    PipMotion::Update(S,0,2,0,false,true,0,false,Bones);
    const FVector Before=Bones[Rig::PawFL].GetTranslation();
    S.Cycle=.00001f;
    PipMotion::Update(S,0,2,0,false,true,0,false,Bones);
    TestTrue(TEXT("No discontinuity as a new stride starts"),
             Before.Equals(Bones[Rig::PawFL].GetTranslation(),.01));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPipSculptTest, "Lastwatch.Gameplay.PipPortrait",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchPipSculptTest::RunTest(const FString&)
{
    namespace Rig=Watch::Pip;
    namespace Form=Watch::Sculpt;
    Watch::Brush Art[Rig::Count];
    Rig::make(Art);
    int Pieces=0, Paws=0, Ears=0, Eyes=0;
    bool White=false, Crest=false, Socket=true, Mounted=true, Surface=true, Charm=false;
    TArray<FVector> Pads;
    Form::Samples(Form::FoxPaw,Pads);
    for (int Joint=0;Joint<Rig::Count;++Joint)
    {
        for (const Watch::Piece& P:Art[Joint].pieces)
        {
            ++Pieces;
            Mounted &= P.kind>=0 && P.kind<Form::LibraryEnd && P.sx>0 && P.sy>0 && P.sz>0 &&
                FMath::IsFinite(P.x+P.y+P.z+P.sx+P.sy+P.sz+P.yaw+P.pitch+P.roll);
            if (P.kind>=Form::Skull) Mounted &= Form::fromCode(Form::shapeCode(P.kind))==P.kind;
            if (P.glow) { Mounted &= Joint==Rig::Bell; Charm=true; }
            Crest |= Joint==Rig::Head && P.kind==Form::FoxHead;
            White |= Joint==Rig::Tip && P.kind==Form::FoxBrush && P.rgb==Rig::Ivory;
            if (P.kind==Form::FoxEar && (Joint==Rig::LeftEar || Joint==Rig::RightEar)) ++Ears;
            if (Joint==Rig::Eyes)
            {
                ++Eyes;
                const double X=Form::Front(Form::FoxHead,P.y/.314,(P.z-.584)/.269);
                const double Depth=P.x-(.326+.377*X);
                // The socket floor is recessed just below the brow.
                // No eye should stand proud of it by more than 34 mm.
                Socket &= X>-.5 && Depth>0. && Depth<.49*P.sx && Depth+.5*P.sx<.034 &&
                    P.sz<.75*P.sy && FMath::Abs(P.z-.613)<.001;
            }
            if (P.kind==Form::FoxPaw)
            {
                ++Paws;
                double Ground=100.;
                const FTransform Pad(FRotator(P.pitch,P.yaw,P.roll),
                    FVector(P.x,P.y,P.z),FVector(P.sx,P.sy,P.sz));
                for (const FVector& Vertex:Pads)
                    Ground=FMath::Min(Ground,Pad.TransformPosition(Vertex).Z);
                Surface &= Joint>=Rig::PawFL && Joint<=Rig::PawRR && FMath::Abs(Ground)<.0001;
            }
        }
    }
    AddInfo(FString::Printf(TEXT("Pip has %d pieces on %d articulated joints"),Pieces,int(Rig::Count)));
    TestTrue(TEXT("The fox uses four sculpted profiles and a single removable bell"),
        Mounted && Crest && White && Ears==2 && Charm && Pieces<=220);
    TestTrue(TEXT("Both eyes sit inside the sculpted sockets at the blink line"),Eyes==2 && Socket);
    TestTrue(TEXT("The heel and toe meshes plant at the solved ground plane"),Paws==4 && Surface);

    PipMotion::FState State;
    FTransform Pose[Rig::Count];
    bool Attached=true, Blink=false;
    double Pant=0., Sniff=0., Bib=0.;
    const auto Gap=[&](int Child,int Parent,const FVector& Local)
    {
        return FVector::Distance(Pose[Child].TransformPosition(Local),Pose[Parent].TransformPosition(Local));
    };
    for (int I=0;I<720;++I)
    {
        const float T=I/60.f;
        PipMotion::Update(State,1.f/60.f,T,T>=8.f ? 9.f : 0.f,T>=10.f,true,22.f*FMath::Sin(T),false,Pose);
        Attached &= Gap(Rig::Jaw,Rig::Head,FVector(35,0,51))<.001 &&
            Gap(Rig::ChestTuft,Rig::Neck,FVector(25.6,0,40))<.001 &&
            Gap(Rig::Pupil,Rig::Eyes,FVector(40,8,61.3))<.4 &&
            Pose[Rig::Pupil].GetScale3D().Equals(Pose[Rig::Eyes].GetScale3D(),.001);
        Blink |= Pose[Rig::Pupil].GetScale3D().Z<.15;
        if (State.Sniff>.9f) Sniff=FMath::Max(Sniff,Gap(Rig::Muzzle,Rig::Head,FVector(52,0,55)));
        if (State.Speed>450.f) Pant=FMath::Max(Pant,Gap(Rig::Jaw,Rig::Head,FVector(48,0,49)));
        Bib=FMath::Max(Bib,Gap(Rig::ChestTuft,Rig::Neck,FVector(29,0,26)));
    }
    TestTrue(TEXT("Gaze follows the lids and the jaw and bib stay attached"),Attached && Blink);
    TestTrue(TEXT("Subtle scent, breath and running gestures stay in proportion"),
        Sniff>.12 && Sniff<.5 && Pant>1.9 && Pant<3.5 && Bib>.6 && Bib<2.);

    State={};
    for (int I=0;I<120;++I)
        PipMotion::Update(State,1.f/60.f,I/60.f,0,false,false,0,true,Pose);
    TestTrue(TEXT("A nearby visitor attracts an upward look"),Pose[Rig::Head].Rotator().Pitch>16.);
    int Dips=0;
    bool Low=false;
    for (int I=0;I<600;++I)
    {
        PipMotion::Update(State,1.f/60.f,I/60.f,0,false,true,18.f,true,Pose,0.f,true);
        if (!Low && State.Sniff>.92f) { ++Dips; Low=true; }
        if (State.Sniff<.1f) Low=false;
    }
    TestTrue(TEXT("A trail prompts repeated scent checks near a visitor"),
        Dips==3 && State.Sit<.01f && State.Attend<.01f);
    for (int I=0;I<90;++I)
        PipMotion::Update(State,1.f/60.f,10.f+I/60.f,0,true,true,0,false,Pose,0,true);
    TestTrue(TEXT("Night guard supersedes the trail"),State.Guard>.99f && State.Sniff<.01f);
    return true;
}
#endif
