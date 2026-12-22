#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../OrraReach.h"

namespace OrraChecks
{
    using namespace Watch::Orra;
    struct Probe
    {
        int32 Samples=0;
        bool Good=true;
        double Nearest[2]={1.e6,1.e6};
        void render(const Echo& Effect,const FoeMotion::FState& S,const FTransform* Bones,
                    const FTransform& Root,int Kind,int Slot,float Clock,bool bEngaged=true)
        {
            const auto Draw=[&](int Hue,const FTransform& T)
            {
                const FVector Scale=T.GetScale3D();
                if(Hue<0 || Hue>=Count || T.ContainsNaN() || !T.GetRotation().IsNormalized() ||
                    Scale.GetMin()<=0. || Scale.GetMax()>3.) { Good=false; return; }
                ++Samples;
                if(Palette[Hue].kind==2) return;
                const FVector Axis=Palette[Hue].kind==0 ? FVector::ForwardVector:FVector::UpVector;
                const FVector Tip=T.TransformPosition(Axis*50.);
                for(int Side=0;Side<2;++Side)
                {
                    const auto Goal=Root.TransformPosition(FoeMotion::ContactGoal(S,Kind,Side,Root));
                    Nearest[Side]=FMath::Min(Nearest[Side],FVector::Dist(Goal,Tip));
                }
            };
            Effect.draw(Draw,S,Bones,Root,Kind,Slot,Clock,bEngaged);
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrraTalonTest,"Lastwatch.Gameplay.Orra.Reach",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FOrraTalonTest::RunTest(const FString&)
{
    using namespace OrraChecks;
    namespace M=FoeMotion;
    int Bodies=0,Spans=0,Instances=0;
    double Worst=0.;
    // Vary facing, leading hand, update rate and stance. Check the tip of
    // the final rendered mesh, independently of the solve's stored target.
    for(int Kind=0;Kind<3;++Kind)
    for(int Slot:{0,1})
    for(int FPS:{30,60,144})
    for(float Z:{78.f,119.f})
    {
        const FTransform Root(FRotator(0,Slot?169.2:-47.1,0),FVector(711,309,0));
        const float Dt=1.f/FPS;
        M::FAim Aim;
        Aim.bTarget=true;
        Aim.Point=Root.TransformPosition(FVector(Kind==2 ? 233.:119.,0,Z));
        M::FState S;
        FTransform Bones[M::JointCount];
        Echo Effect;
        int Hits=0;
        for(int I=0;I<FPS;++I)
        {
            const float Time=I*Dt;
            const float Attack=Time<.42f ? .42f-Time:1.47f-Time;
            M::Update(S,Kind,Dt,Time,0,Attack,0,false,Slot,Bones,&Root,true,Aim);
            const float Longest=Effect.capture(S,Bones,Root,Kind,Slot,Dt);
            Probe View;
            View.render(Effect,S,Bones,Root,Kind,Slot,Time);
            if(!View.Good || View.Samples>72 || (!S.bImpact && Longest>0) ||
                ((Time<.29f || Time>.71f) && View.Samples))
            {
                AddError(FString::Printf(TEXT("Invalid contact frame kind %d time %.4f count %d"),Kind,Time,View.Samples));
                return false;
            }
            if(!S.bImpact) continue;
            ++Hits;
            Instances+=View.Samples;
            for(int Side=0;Side<2;++Side)
            {
                if(Kind!=2 && Side!=Slot) continue;
                const auto Base=Root.TransformPosition(M::ClawPoint(Kind,Side,Bones));
                const auto Tip=Root.TransformPosition(M::ContactGoal(S,Kind,Side,Root));
                const auto Gap=FVector::Distance(Base,Tip);
                if(Gap<5.) continue;
                if(!View.Samples || Gap>Longest+.01 || View.Nearest[Side]>.05)
                {
                    AddError(FString::Printf(TEXT("Unbridged gap on body %d hand %d at %d Hz, length %.2f error %.2f"),
                        Kind,Side,FPS,Gap,View.Nearest[Side]));
                    return false;
                }
                Worst=FMath::Max(Worst,View.Nearest[Side]);
                ++Spans;
            }
        }
        TestEqual(TEXT("One actual impact per take"),Hits,1);
        ++Bodies;
    }
    TestTrue(TEXT("Each type exercised at extension"),Bodies==36 && Spans>=36);
    AddInfo(FString::Printf(TEXT("%d strikes, %d projected spans, %d contact transforms. Furthest terminal error %.5f cm"),
        Bodies,Spans,Instances,Worst));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrraDismissTest,"Lastwatch.Gameplay.Orra.Withdrawal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FOrraDismissTest::RunTest(const FString&)
{
    using namespace OrraChecks;
    FTransform Bones[FoeMotion::JointCount];
    const auto Root=FTransform::Identity;
    for(int Kind=0;Kind<3;++Kind)
    {
        FoeMotion::FState S;
        S.bAimed=true; S.LastAttack=.036f; S.FocusWeight=.92f;
        S.Contact=FVector(109,0,112);
        Echo Effect;
        Probe Before,After;
        Before.render(Effect,S,Bones,Root,Kind,0,.13f);
        After.render(Effect,S,Bones,Root,Kind,0,.14f,false);
        TestTrue(TEXT("Wind-up reaches part way only"),Before.Samples>0 && Before.Nearest[0]>5.);
        TestEqual(TEXT("Evasion stops the arc even during the arm's return"),After.Samples,0);
        S.bImpact=true;
        S.LastAttack=1.05f;
        S.Contact=FVector(2900,0,0);
        TestEqual(TEXT("Reject a discontinuous target"),Effect.capture(S,Bones,Root,Kind,0,.017f),0.f);
        Effect.reset();
        Probe Cleared;
        Cleared.render(Effect,S,Bones,Root,Kind,0,.3f);
        TestEqual(TEXT("A reused spawn slot cannot inherit a strike"),Cleared.Samples,0);
    }
    return true;
}
#endif
