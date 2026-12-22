#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FerryWind.h"
#include "Materials/MaterialInterface.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFerryWindTest, "Lastwatch.Gameplay.Prologue.Quay",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFerryWindTest::RunTest(const FString&)
{
    const auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Morning/M_FerryFires.M_FerryFires"));
    TestNotNull(TEXT("Fire material cooks with the game"),Paint);
    if(Paint) TestTrue(TEXT("The fire is translucent"),Paint->GetBlendMode()==BLEND_Translucent);
    bool Good=true,Left=false,Right=false;
    double Gap=1.e6;
    for(int32 I=0;I<=int32(FallOfHome::Duration*90);++I)
    {
        FerryWind::Frame Frame;
        const float Seconds=I/90.f;
        FallOfHome::Sample(Seconds,Frame);
        for(int32 Joint=FerryWind::First;Joint<=FerryWind::Last;++Joint)
        {
            const auto Fire=FerryWind::Sample(Frame,Joint);
            const FTransform Box=Fire.Pose(FVector::ZeroVector);
            const FVector Far=Box.TransformPosition(FVector(50));
            Good&=Fire.Radius.GetMin()>.01 && !Box.ContainsNaN() &&
                Far.Equals(Fire.Centre+Fire.Radius,.001) &&
                (Fire.Soot==(Joint>=FallOfHome::Smoke0)) && (Fire.Centre.Y*Fire.Bank>0);
            const double Distance=((Frame.Eye-Fire.Centre).GetAbs()-Fire.Radius).GetMax();
            Gap=FMath::Min(Gap,Distance);
            if(Joint==FallOfHome::Flame6 || Joint==FallOfHome::Flame7)
            {
                const bool L=Joint==FallOfHome::Flame6;
                if(Seconds<(L?4.65f:7.75f)) Good&=Fire.Radius.Z<2;
                if(Seconds>(L?5.29f:8.48f))
                {
                    Good&=Fire.Radius.Z>40;
                    if(L) Left=true; else Right=true;
                }
            }
        }
    }
    AddInfo(FString::Printf(TEXT("Opening camera clearance to the nearest fire volume %.1f cm"),Gap));
    TestTrue(TEXT("The view stays outside the volume and near plane"),Gap>12.);
    TestTrue(TEXT("Ten optical volumes sample cleanly. Debris ignites after its roof falls."),Good && Left && Right);
    return true;
}
#endif
