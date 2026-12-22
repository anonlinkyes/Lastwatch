#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../ArsenalArt.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAxePickTest,"Lastwatch.Gameplay.ArsenalPick",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchAxePickTest::RunTest(const FString&)
{
    namespace Art=Watch::ArsenalArt;
    const auto S=Art::sockets(12);
    const FVector Tip=Art::pickPoint();
    const FTransform Shaft(S.primaryFrame,S.grip);
    Watch::Brush Parts[Art::Count];
    Art::make(Parts,12,0,0);
    double Error=100.;
    int32 Extra=0;
    for (const auto& P : Parts[Art::Fixed].pieces)
    {
        const FVector At=FVector(P.x,P.y,P.z)*100.;
        if (Shaft.InverseTransformPosition(At).Z>8.7) ++Extra;
        if (P.kind==1)
        {
            const FVector Point=At+FRotator(P.pitch,P.yaw,P.roll).RotateVector(FVector(0,0,50.*P.sz));
            Error=FMath::Min(Error,FVector::Dist(Point,Tip));
        }
    }
    TestTrue(TEXT("The curved steel tine finishes exactly at the iron contact"),
        Error<.003 && Extra>=18 && Extra<=46);
    TestTrue(TEXT("The rear glove has its own group, with no magazine or second weapon"),
        !Parts[Art::Bolt].pieces.empty() && Parts[Art::Pack].pieces.empty());

    bool bReady=true, bAnchored=true, bCommitted=true;
    double Drift=0., Contact=0., Angle=0., Lead=100.;
    for (int32 Rate : {30,60,144})
    {
        const float Dt=1.f/Rate;
        for (int32 Rank : {0,6})
        {
            const float Delay=Watch::Arsenal::stats(12,0,0,0,0,Rank).delay;
            Art::FPickTurn Turn;
            float Prev=0;
            for (int32 F=0;F<=Rate;++F)
            {
                const bool bIron=F<Rate/2;
                const float Flip=Turn.Update(Dt,true,bIron,0,Delay);
                const auto Pose=Art::pose(12,0,0,0,0,F*Dt,FTransform::Identity,Delay,Flip);
                if (F==Rate/3) bReady &= Flip==1;
                if (F==Rate) bReady &= Flip==0;
                Angle=FMath::Max(Angle,180.*FMath::Abs(Flip-Prev));
                Prev=Flip;
                const auto& M=Pose.Swing;
                const FVector Guide=(Pose.Palm*M).TransformPosition(S.support);
                const FVector Rear=(Pose.Bolt*M).TransformPosition(S.grip);
                Drift=FMath::Max(Drift,FVector::Dist(Guide,S.support));
                Drift=FMath::Max(Drift,FVector::Dist(Rear,S.grip));
                const FVector Wrist=Art::Mounts::rightWrist(S);
                bAnchored &= Pose.Sleeve.GetTranslation().Equals(Pose.Palm.TransformPosition(S.wrist),.002) &&
                    Pose.Loop.GetTranslation().Equals(Pose.Bolt.TransformPosition(Wrist),.002);
                if (Flip==1)
                {
                    bReady &= (Pose.Palm*M).Equals(FTransform::Identity,.002) &&
                        (Pose.Bolt*M).Equals(FTransform::Identity,.002);
                    bReady &= M.TransformPosition(Tip).Z<M.TransformPosition(S.pivot).Z-10.;
                }
            }
            for (bool bIron : {true,false})
            {
                // Start in the opposite orientation. Cross out of range
                // before the hit, as when another survivor takes the ore.
                for (int32 I=0;I<Rate/2;++I) Turn.Update(Dt,true,!bIron,0,Delay);
                for (int32 I=1;I*Dt<.13f;++I)
                    Turn.Update(Dt,true,I==1 ? bIron : !bIron,I*Dt/Delay,Delay);
                const float Hit=.13f/Delay;
                const float Choice=Turn.Update(Dt,true,!bIron,Hit,Delay);
                bCommitted &= Choice==(bIron ? 1.f : 0.f);
                for (const FTransform& Grip : {FTransform::Identity,
                    FTransform(FRotator(7,-4,18),FVector(-3,4,2))})
                {
                    const auto Pose=Art::pose(12,0,0,0,Hit,0,Grip,Delay,Choice);
                    const FTransform Hold=Pose.Swing*Grip;
                    const FVector Point=Hold.TransformPosition(bIron ? Tip : S.pivot);
                    Contact=FMath::Max(Contact,FVector(0,Point.Y,Point.Z).Size());
                    bCommitted &= Point.X>70. && Hold.IsValid() && !Pose.bCartridge;
                    if (bIron && Grip.Equals(FTransform::Identity))
                    {
                        Lead=FMath::Min(Lead,Point.X-Hold.TransformPosition(S.pivot).X);
                        const FVector Wrist=(Pose.Palm*Hold).TransformPosition(S.wrist);
                        bCommitted &= Wrist.Y>6.5 && Wrist.Z< -3.;
                    }
                }
                bCommitted &= Turn.Update(Dt,false,true,0,Delay)==0.f;
            }
        }
    }
    TestTrue(TEXT("Both gloves stay on the haft and retain their sleeves throughout reversal"),
        bAnchored && Drift<.003);
    TestTrue(TEXT("The half-turn is gradual and fully reversible"),bReady && Angle<40.);
    TestTrue(TEXT("The chosen edge leads through the reticle at 130 ms despite changes of target"),
        bCommitted && Contact<.003 && Lead>3.);
    AddInfo(FString::Printf(TEXT("Axe point error %.6f cm, glove drift %.6f cm, sight error %.6f cm, iron lead %.2f cm"),
        Error,Drift,Contact,Lead));
    return true;
}
#endif
