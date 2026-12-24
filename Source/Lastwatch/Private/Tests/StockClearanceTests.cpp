#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../StockClearance.h"
#include "../../SurfaceSpray.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchStockClearance,"Lastwatch.Gameplay.Physics.ShoulderAtCover",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchStockClearance::RunTest(const FString&)
{
    Watch::Match Village;
    Village.join(0);
    Village.begin(1048,false);
    using Brace=Watch::FStockClearance;
    auto& Holder=Village.players[0];
    const auto Pine=Village.map.works[Watch::Reclaim::Pine];
    Holder.x=Pine.x-.953f; Holder.y=Pine.y;
    const auto Approach=[&](double Length)
    {
        return Brace::obstruction(Village,Holder,FRotator(0,0,0),FVector(Length,0,0));
    };
    TestTrue(TEXT("A long barrel must tuck in sooner"),Approach(98.)>.9f && Approach(98.)>Approach(70.) && Approach(42.)==0.f);
    const FVector BufferedEye=FVector(Holder.x-.4f,Holder.y,Holder.eyeZ())*100.;
    TestTrue(TEXT("Stock follows the displayed eye during a buffered approach"),
        Brace::obstruction(Village,Holder,FRotator::ZeroRotator,FVector(70,0,0),BufferedEye)<Approach(70.));
    for(int32 Rate:{30,60,144})
    {
        Brace Motion;
        const float Dt=1.f/Rate;
        for(int32 I=0;I<Rate/3;++I) Motion.advance(Dt,1.f);
        const FTransform Close=Motion.offset(0,1);
        const FTransform Sights=Motion.offset(1,1);
        const FVector Along(90.,0.,0.), Rear(18.,0.,0.);
        TestTrue(TEXT("Draws hip stock away from surface"),Close.TransformPosition(Along).X<70.);
        TestTrue(TEXT("Preserves sight axis in ADS"),Sights.TransformPosition(Along).Equals({85.,0.,0.},.01));
        TestTrue(TEXT("Rigid grip, no hand scaling"),FMath::Abs((Close.TransformPosition(Along)-Close.TransformPosition(Rear)).Size()-72.)<.0001);
        for(int32 I=0;I<Rate;++I) Motion.advance(Dt,0);
        TestEqual(TEXT("Leaves cover without drift"),Motion.pull,0.f);
    }
    Village.stores.stage[0]=2;
    TestEqual(TEXT("Felled trunk no longer obstructs the weapon"),Approach(98.),0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSurfaceFragments,"Lastwatch.Gameplay.Physics.SurfaceFragments",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchSurfaceFragments::RunTest(const FString&)
{
    using namespace Watch::Spray;
    bool bStable=true;
    int32 Cases=0;
    for(Type Mat:{Type::Ground,Type::Wood,Type::Stone,Type::Metal,Type::Cloth,Type::Ice,Type::Sand})
    {
        for(FVector N:{FVector::UpVector,FVector::RightVector,-FVector::ForwardVector,FVector(.8,0.,.6)})
        {
            for(int32 Serial=1;Serial<=23;++Serial)
                for(int32 J=0;J<count(Mat);++J)
                {
                    const FVector Ray=(-N+FVector(.1,.31,0.)).GetSafeNormal();
                    const auto F=Watch::Spray::cast(Serial,Mat,J,Ray,N);
                    const FVector P(0.,0.,25.);
                    bStable&=F.ink>=Chip && F.ink<End && (F.velocity|N)>0 && !F.velocity.ContainsNaN();
                    FTransform X;
                    bStable&=sample(F,.02f,P,N,X) && X.IsValid() && ((X.GetTranslation()-P)|N)>0;
                    bStable&=!sample(F,F.lifetime,P,N,X);
                    if(Mat==Type::Wood || Mat==Type::Sand) bStable&=!F.spark;
                    ++Cases;
                }
        }
    }
    AddInfo(FString::Printf(TEXT("%d ballistic fragment trajectories"),Cases));
    TestTrue(TEXT("Each strike scatters away from the surface and expires"),bStable);
    return true;
}
#endif
