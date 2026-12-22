#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownClimate.h"
#include "../../SurvivorArt.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTownClimate,"Lastwatch.Gameplay.Regions.Mercy",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTownClimate::RunTest(const FString&)
{
    Watch::Brush Master;
    Watch::SurvivorArt::landscape(Master);
    const int32 Original=int32(Master.pieces.size());
    for(int32 Type=0;Type<4;++Type)
    {
        auto Town=Master;
        Watch::TownClimate::adapt(Town,1048u+Type);
        TestTrue(TEXT("Seasonal ground"),Town.pieces[0].rgb==Watch::TownClimate::Soils[Type][0]);
        int32 High=0;
        bool bClear=true;
        for(int32 I=Original; I<int32(Town.pieces.size()); ++I)
        {
            const auto& P=Town.pieces[I];
            if(P.z>1.5f) ++High;
            if(P.x>=-6.f && P.x<34.f && FMath::Abs(P.y)<11.f) bClear=false;
        }
        TestTrue(TEXT("Roofing accepted by every region"),Type?High>=26:High==0);
        TestTrue(TEXT("New accents outside walking area"),bClear);
    }
    return true;
}
#endif
