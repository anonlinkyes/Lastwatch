#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../MercySignal.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSignalTest,"Lastwatch.Gameplay.Town.Signal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSignalTest::RunTest(const FString&)
{
    namespace Lamp=Watch::MercySignal;
    Watch::Brush Shell,Moving[Lamp::Count];
    Lamp::housing(Shell);
    Lamp::mechanism(Moving);
    TestTrue(TEXT("Hood, reservoir and three empty sockets"),Shell.pieces.size()>=135 && Shell.pieces.size()<=240);
    for(const auto& Part:Shell.pieces)
        if(!TestTrue(TEXT("Housing fits the existing beacon footprint"),Part.sx>0 && Part.sy>0 && Part.sz>0 &&
            Part.x*Part.x+Part.y*Part.y<1.2f*1.2f && Part.z>=0 && Part.z<=4.1f)) return false;
    for(int Relics=0;Relics<=7;++Relics)
    {
        int Count=0;
        for(int Id=Lamp::LampA;Id<=Lamp::LampC;++Id)
        {
            const auto Dial=Lamp::pose(Id,7.25f,100.f,Relics);
            if(Dial.scale>0) ++Count;
            TestTrue(TEXT("Socket lights only with its own instrument"),
                (Dial.scale>0)==bool(Relics&(1<<(Id-Lamp::LampA))));
        }
        TestEqual(TEXT("Each instrument has one light"),Count,(Relics&1)+((Relics>>1)&1)+((Relics>>2)&1));
    }
    for(int Part=0;Part<Lamp::Count;++Part)
    {
        TestFalse(TEXT("No missing mechanism"),Moving[Part].pieces.empty());
        TestEqual(TEXT("The mechanism stops on defeat"),Lamp::pose(Part,27.f,0.f,7).scale,0.f);
        if(Part>=Lamp::LampA) continue;
        for(int Frame=0;Frame<960;++Frame)
        {
            const auto A=Lamp::pose(Part,Frame/30.f,100,7);
            const auto B=Lamp::pose(Part,Frame/30.f,13,7);
            if(A.x*A.x+A.y*A.y>1600.f || A.z<188 || A.z>237 || A.scale<.9f || A.scale>1.04f ||
               !FMath::IsFinite(A.yaw) || B.scale>A.scale || B.yaw!=A.yaw)
            {
                AddError(TEXT("Moving assembly left the cage or jumped on a hit"));
                return false;
            }
        }
    }
    return true;
}
#endif
