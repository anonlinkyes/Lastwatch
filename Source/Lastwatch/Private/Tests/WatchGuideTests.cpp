#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchGuide.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFieldGuideTest,"Lastwatch.Gameplay.Guide.Navigation",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFieldGuideTest::RunTest(const FString&)
{
    namespace Pages=Watch::FieldGuide;
    TestTrue(TEXT("A single left turn from the opening reaches The Last Pickup"),
        Pages::turn(Pages::Approach,-1)==Pages::Pickup && Pages::turn(Pages::Pickup,1)==Pages::Approach);
    TestTrue(TEXT("The close button and missed clicks cannot select pages"),
        !Pages::valid(100) && !Pages::valid(INDEX_NONE) && !Pages::valid(Pages::Count));
    TestTrue(TEXT("Two turns left from the opening find the fishing guide"),
        Pages::turn(Pages::Pickup,-1)==Pages::Fishing && Pages::turn(Pages::Fishing,1)==Pages::Pickup);
    TestTrue(TEXT("Older input scripts reach the same guide pages"),
        Pages::Defense==1 && Pages::Spells==4 && Pages::Salvage==6);
    float LowerEdge=104.f;
    for(int32 Id=0;Id<Pages::Count;++Id)
    {
        TestTrue(TEXT("Guide rows remain in the desk and do not overlap"),
            Pages::valid(Id) && Pages::top(Id)>LowerEdge && Pages::top(Id)+Pages::RowHeight<628.f);
        LowerEdge=Pages::top(Id)+Pages::RowHeight;
        TestTrue(TEXT("Both directions agree on the same set of pages"),
            Pages::turn(Pages::turn(Id,-1),1)==Id && Pages::turn(Pages::turn(Id,1),-1)==Id);
    }
    namespace Notes=Watch::FieldNotes;
    const Notes::Mark Known[]={{706,339},{706,328}};
    const auto Moved=Notes::label(Known[0],{706,370},{146,204},{766,573},Known,2);
    TestTrue(TEXT("Close relay numbers clear both heading arrow and adjacent labels"),
        FMath::Square(Moved.x-706)+FMath::Square(Moved.y-370)>=42*42 &&
        (FMath::Abs(Moved.x-706)>=24 || FMath::Abs(Moved.y-328)>=24));
    const auto Corner=Notes::label({765,205},{765,205},{146,204},{766,573},Known,2);
    TestTrue(TEXT("A player standing over a site at the map edge can still read it"),
        Corner.x<=755 && Corner.y>=215 && Corner.x>=157 && Corner.y<=562);
    const auto Far=Notes::label(Known[0],{640,510},{146,204},{766,573},Known,2);
    TestTrue(TEXT("Distant markers preserve surveyed locations"),Far.x==706 && Far.y==339);
    for(bool Away:{false,true})
    {
        TestTrue(TEXT("First left turn from the journal lands on the latest local story"),
            Notes::entries(3,Away)-1==(Away ? 12:11) && Notes::entries(2,Away)==4);
        for(int32 Page:{2,3})
            TestTrue(TEXT("All rows and their hit boxes stay above the navigation strip"),
                232.f+Notes::rowHeight(Page,Away)*Notes::entries(Page,Away)<593.f);
    }
    return true;
}
#endif
