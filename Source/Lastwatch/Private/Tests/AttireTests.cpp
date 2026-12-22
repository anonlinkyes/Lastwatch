#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchFoesArt.h"
#include "../../SculptSurface.h"

namespace WatchAttireChecks
{
namespace M=FoeMotion;
using FPose=FTransform[M::JointCount];

static FQuat JointTurn(const FPose& Pose,bool bTassel)
{
    const int32 Base=bTassel ? M::Pelvis:M::Torso;
    const int32 Part=bTassel ? M::Tassel:M::Drape;
    return Pose[Base].GetRotation().Inverse()*Pose[Part].GetRotation();
}

static double Change(const FPose& A,const FPose& B,bool bTassel)
{
    return FMath::RadiansToDegrees(JointTurn(A,bTassel).AngularDistance(JointTurn(B,bTassel)));
}

// Evaluate primitive support and the actual sculpt vertices, including the
// ragged lower edge and curled folds between the solver's contact points.
using FSamples=TArray<FVector>[Watch::Sculpt::End];
static double Bottom(const Watch::Brush& Shape,const FTransform& Pose,FSamples& Profiles)
{
    const FVector Down=Pose.GetRotation().UnrotateVector(FVector::DownVector);
    double Lowest=1.e6;
    for(const Watch::Piece& P:Shape.pieces)
    {
        const FVector Center=FVector(P.x,P.y,P.z)*100.;
        const FVector Extent=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Down)*FVector(P.sx,P.sy,P.sz)*50.;
        const double Radius=Extent.Size2D();
        double Height=P.kind==0 ? FMath::Abs(Extent.X)+FMath::Abs(Extent.Y)+FMath::Abs(Extent.Z) :
            P.kind==1 ? FMath::Max(Extent.Z,Radius-Extent.Z) :
            P.kind==2 ? Extent.Size():Radius+FMath::Abs(Extent.Z);
        if(P.kind>=Watch::Sculpt::Skull && P.kind<Watch::Sculpt::End)
        {
            auto& Points=Profiles[P.kind];
            if(Points.IsEmpty()) Watch::Sculpt::Samples(P.kind,Points);
            Height=-1.e6;
            for(const FVector& Point:Points)
                Height=FMath::Max(Height,2.*FVector::DotProduct(Point,Extent));
        }
        Lowest=FMath::Min(Lowest,Pose.TransformPosition(Center).Z-Height);
    }
    return Lowest;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAttireStrideTest,"Lastwatch.Gameplay.Foes.Attire.Stride",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAttireStrideTest::RunTest(const FString&)
{
    using namespace WatchAttireChecks;
    for(int32 Kind=0;Kind<3;++Kind)
    {
        Watch::Brush Pieces[M::JointCount];
        Watch::FoesArt::make(Pieces,Kind);
        TestTrue(TEXT("The tailor's two joints carry actual geometry"),
            !Pieces[M::Drape].pieces.empty() && !Pieces[M::Tassel].pieces.empty());
        FQuat Reference[24][2];
        for(int32 Fps:{30,60,144})
        {
            const float Dt=1.f/Fps;
            const FString Label=FString::Printf(TEXT("Kind %d, %d fps "),Kind,Fps);
            M::FState State;
            FPose Pose;
            double SumPitch=0, SumOut=0, Maximum=0, Error=0, Shift=0;
            double MinPitch=90, MaxPitch=-90, MinSwing=90, MaxSwing=-90;
            bool bFinite=true;
            for(int32 Frame=1;Frame<=4*Fps;++Frame)
            {
                const float Seconds=Frame*Dt;
                const float Speed=Frame<=2*Fps ? 190.f:95.f;
                M::Update(State,Kind,Dt,Seconds,Speed*Dt,0,0,Frame>2*Fps,4,Pose);
                for(int32 Part=0;Part<2;++Part)
                {
                    const int32 Base=Part ? M::Pelvis:M::Torso;
                    const int32 Child=Part ? M::Tassel:M::Drape;
                    const auto Guide=M::DropGuide(Kind,Part!=0);
                    const auto Relative=JointTurn(Pose,Part!=0);
                    const auto Rotation=Relative.Rotator();
                    bFinite &= Pose[Child].IsValid() && Pose[Child].GetScale3D().Equals(FVector::OneVector);
                    Shift=FMath::Max(Shift,FVector::Dist(Pose[Child].TransformPosition(Guide.Pin),
                        Pose[Base].TransformPosition(Guide.Pin)));
                    Maximum=FMath::Max(Maximum,FMath::RadiansToDegrees(Relative.AngularDistance(FQuat::Identity)));
                    if(Frame%(Fps/6)==0)
                    {
                        const int32 Index=Frame/(Fps/6)-1;
                        if(Fps==30) Reference[Index][Part]=Relative;
                        else Error=FMath::Max(Error,FMath::RadiansToDegrees(Relative.AngularDistance(Reference[Index][Part])));
                    }
                    if(!Part)
                    {
                        SumPitch+=Rotation.Pitch;
                        MinPitch=FMath::Min(MinPitch,Rotation.Pitch);
                        MaxPitch=FMath::Max(MaxPitch,Rotation.Pitch);
                    }
                    else
                    {
                        SumOut+=Rotation.Roll*(Guide.Pin.Y<0. ? 1.:-1.);
                        const double Swing=Kind==1 ? Rotation.Pitch:Rotation.Roll;
                        MinSwing=FMath::Min(MinSwing,Swing);
                        MaxSwing=FMath::Max(MaxSwing,Swing);
                    }
                }
            }
            TestTrue(Label+TEXT("fabric stays fixed at its seam and hardware at the belt"),bFinite && Shift<.0001);
            TestTrue(Label+TEXT("cloth streams back and fittings ride outside the hip"),
                SumPitch<-1.5*4*Fps && SumOut>.45*4*Fps);
            TestTrue(Label+TEXT("free ends swing in stride without wrapping through the body"),
                Maximum<=12.1 && MaxPitch-MinPitch>2. && MaxSwing-MinSwing>5.);
            TestTrue(Label+TEXT("matching poses agree at shared instants including the change of pace"),
                Error<1.15);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAttireResponseTest,"Lastwatch.Gameplay.Foes.Attire.Response",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAttireResponseTest::RunTest(const FString&)
{
    using namespace WatchAttireChecks;
    for(int32 Kind=0;Kind<3;++Kind)
    {
        constexpr float Dt=1.f/60;
        const FString Label=FString::Printf(TEXT("Kind %d "),Kind);
        const FTransform Root=FTransform::Identity;
        M::FState Initial;
        FPose Base;
        M::Update(Initial,Kind,Dt,0,0,0,0,false,4,Base,&Root);
        for(int32 Cue=0;Cue<5;++Cue)
        {
            M::FState Quiet=Initial, Driven=Initial;
            FPose Control, Played;
            double Peak[2]={};
            bool bValid=true;
            for(int32 Frame=1;Frame<=144;++Frame)
            {
                const float Now=Frame*Dt;
                const bool bActive=Frame<=14;
                const float Attack=Cue==0 ? .20f:Cue==1 ? .95f:0.f;
                const float Hit=Cue==2 && Frame<=6 ? .095f:0.f;
                const double Heading=Cue==3 ? 3.*FMath::Min(14,Frame):0.;
                const FTransform Turn(FRotator(0.,Heading,0.));
                M::Update(Quiet,Kind,Dt,Now,0,0,0,false,4,Control,&Root);
                M::Update(Driven,Kind,Dt,Now,0,bActive ? Attack:0.f,Hit,Cue==4 && bActive,4,Played,&Turn);
                for(int32 I=0;I<2;++I)
                {
                    Peak[I]=FMath::Max(Peak[I],Change(Played,Control,I!=0));
                    bValid &= Played[M::Drape+I].IsValid();
                }
            }
            const TCHAR* Events[]={TEXT("wind-up"),TEXT("impact"),TEXT("flinch"),TEXT("turn"),TEXT("limp")};
            TestTrue(Label+Events[Cue]+TEXT(" moves both free ends"),bValid &&
                Peak[0]>(Cue==4 ? .24:.65) && Peak[1]>.35);
            TestTrue(Label+Events[Cue]+TEXT(" settles to the resting pose"),
                Change(Played,Control,false)<.02 && Change(Played,Control,true)<.02);
        }

        // Same step phase, different arrival velocity. Isolate inertia
        // from sinusoidal gait and the yaw of the root.
        M::FState Running=Initial, Standing=Initial;
        Running.Travel=1.f;
        FPose Cruise, Start;
        double Lag=0;
        for(int32 Frame=1;Frame<=15;++Frame)
        {
            M::Update(Running,Kind,Dt,Frame*Dt,220.f*Dt,0,0,false,4,Cruise);
            M::Update(Standing,Kind,Dt,Frame*Dt,220.f*Dt,0,0,false,4,Start);
            Lag=FMath::Max(Lag,Change(Cruise,Start,true));
        }
        TestTrue(Label+TEXT("acceleration throws the strap back at the same gait phase"),Lag>1.);
        bool bStable=true;
        for(float Interval:{0.f,.000001f,.084f,.17f,.49f,Dt})
        {
            M::Update(Standing,Kind,Interval,1.f,1.f,.15f,.095f,true,4,Start);
            for(int32 Part:{M::Drape,M::Tassel})
                bStable &= Start[Part].IsValid() &&
                    JointTurn(Start,Part==M::Tassel).AngularDistance(FQuat::Identity)<.22;
        }
        TestTrue(Label+TEXT("zero delta, stutter and long frames stay bounded"),bStable);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAttireFallTest,"Lastwatch.Gameplay.Foes.Attire.Fall",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAttireFallTest::RunTest(const FString&)
{
    using namespace WatchAttireChecks;
    const FVector Directions[]={{1,0,.2},{-1,0,0},{.2,-1,0},{-.2,1,.2},{0,0,0}};
    FSamples Profiles;
    for(int32 Kind=0;Kind<3;++Kind)
    {
        Watch::Brush Pieces[M::JointCount];
        Watch::FoesArt::make(Pieces,Kind);
        double Gap[2]={1.e6,1.e6}, Error[2]={}, Contact[2]={1.e6,1.e6};
        bool bValid=true, bRest=true;
        for(int32 Id=0;Id<5;++Id)
        {
            M::FState State;
            FPose Live, Fallen, Last;
            constexpr float Dt=1.f/60;
            for(int32 Frame=0;Frame<20;++Frame)
                M::Update(State,Kind,Dt,Frame*Dt,Id%2 ? 0.f:3.4f,Id%2 ? .94f:0.f,
                    Frame>=17 ? .092f:0.f,Id==2,Id,Live);
            for(int32 Frame=0;Frame<=75;++Frame)
            {
                for(int32 J=0;J<M::JointCount;++J) Fallen[J]=Live[J];
                const float Seconds=Frame*Dt;
                M::Fall(Seconds,Kind,Id,Fallen,Directions[Id]);
                for(int32 Part=0;Part<2;++Part)
                {
                    const auto Guide=M::DropGuide(Kind,Part!=0);
                    const auto& Parent=Fallen[Part ? M::Pelvis:M::Torso];
                    const int32 Idx=Part ? M::Tassel:M::Drape;
                    const auto& Joint=Fallen[Idx];
                    bValid &= Joint.IsValid();
                    if(!Frame) bRest &= Joint.Equals(Live[Idx]);
                    if(Seconds>M::FallDuration+Dt) bRest &= Joint.Equals(Last[Idx],.001);
                    Last[Idx]=Joint;
                    const FVector Fastening=Parent.TransformPosition(Guide.Pin);
                    const FVector Pin=Joint.TransformPosition(Guide.Pin);
                    const double Allowance=FMath::Max(0.,Guide.Radius+.24-Fastening.Z);
                    Error[Part]=FMath::Max(Error[Part],FVector::Dist(Pin,Fastening)-Allowance);
                    const double Height=Bottom(Pieces[Idx],Joint,Profiles);
                    Gap[Part]=FMath::Min(Gap[Part],Height);
                    if(Seconds>=M::FallDuration) Contact[Part]=FMath::Min(Contact[Part],Height);
                }
            }
        }
        const FString Label=FString::Printf(TEXT("Kind %d "),Kind);
        TestTrue(Label+TEXT("live, fallen and final samples agree at transition boundaries"),bValid && bRest);
        for(int32 Part=0;Part<2;++Part)
        {
            const FString Name=Label+(Part ? TEXT("tassel "):TEXT("drape "));
            TestTrue(Name+TEXT("remains attached above the floor"),Error[Part]<.001);
            TestTrue(Name+FString::Printf(TEXT("lowest sculpted surface clears the floor (%.2f cm)"),Gap[Part]),
                Gap[Part]>=-.05 && Gap[Part]<1.e5);
            TestTrue(Name+FString::Printf(TEXT("settles within its thickness of the floor (%.2f cm)"),Contact[Part]),
                Contact[Part]<M::DropGuide(Kind,Part!=0).Radius+.5);
        }
    }
    return true;
}
#endif
