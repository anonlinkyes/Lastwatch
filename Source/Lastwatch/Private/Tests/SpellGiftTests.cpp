#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchMagicArt.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGiftArt,"Lastwatch.Gameplay.Magic.GiftArt",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGiftArt::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    const FVector A(0,0,131),B(1300,0,131);
    for(int School=0;School<5;++School)
    {
        FVector Start=FVector::ZeroVector;
        int SampleCount=0;
        bool Sane=true;
        for(int Step=0;Step<=60;++Step)
        {
            const float Age=Step/120.f;
            int Count=0;
            auto See=[&](int32 Swatch,const FTransform& Pose)
            {
                if(SampleCount==0) Start=Pose.GetLocation();
                Sane &= Pose.IsValid() && Pose.GetScale3D().GetMin()>0 && Swatch>=0 && Swatch<Art::SwatchCount;
                ++Count; ++SampleCount;
            };
            Art::gift(See,School,Age,A,B);
            Sane &= Count<=40 && (Age<Art::HitTime || Count==0);
        }
        TestTrue(TEXT("A finite transfer"),SampleCount>90 && Sane);
        TestTrue(TEXT("Light and blood return, offensive gifts travel outward"),
            (School==0 || School==4) ? Start.X>1200:Start.X<100);
    }
    return true;
}
#endif
