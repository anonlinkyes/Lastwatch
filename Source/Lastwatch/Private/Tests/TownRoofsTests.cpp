#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownWorks.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTownRooflines,"Lastwatch.Gameplay.Town.Rooflines",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTownRooflines::RunTest(const FString&)
{
    namespace Lots=Watch::TownWorks::Detail;
    for(unsigned Province=0;Province<4;++Province)
    {
        int Snow=0;
        for(const auto& Site:Lots::Lots)
        {
            Watch::Brush Addition;
            Lots::extensions(Addition,Site.Sign,Watch::Regions::biome(1048u+Province));
            bool Clear=true;
            float Height=0;
            TSet<uint32> Colors;
            const bool Shelter=Site.Sign==Lots::Kitchen || Site.Sign==Lots::Carpenter;
            for(const auto& P: Addition.pieces)
            {
                Height=FMath::Max(Height,P.z);
                Colors.Add(P.rgb);
                if(P.rgb==0xd1dce4u) ++Snow;
                // Project the oriented corners against the facade. Leave
                // a clear centre channel in front of the trade sign, and
                // keep the new dressing clear of the two moving workers.
                const FRotator Rot(P.pitch,P.yaw,P.roll);
                for(int N=0;N<8;++N)
                {
                    const FVector Point=FVector(P.x,P.y,P.z)+Rot.RotateVector(FVector(
                        P.sx*(N&1 ? .5:-.5),P.sy*(N&2 ? .5:-.5),P.sz*(N&4 ? .5:-.5)));
                    if(Shelter)
                        Clear &= Point.X<.4 || FMath::Abs(Point.Y)>1.38 || Point.Z>2.82;
                    else
                        Clear &= Point.X<2.33 || FMath::Abs(Point.Y+.337)>.77 ||
                            Point.Z>3.41 || Point.Z<2.61;
                }
            }
            TestTrue(TEXT("Every business has its own substantial silhouette in the shared palette"),
                Height>4.32f && Height<7.1f && Colors.Num()>=5 && Addition.pieces.size()>=24);
            TestTrue(FString::Printf(TEXT("Signs and working spaces remain clear for lot %d, region %u"),
                int(Site.Sign),Province),Clear);
            if(Site.Sign==Lots::Mail || Site.Sign==Lots::Grain)
                TestTrue(TEXT("The two homes nearest the beacon have distinct roof activities"),
                    Height>(Site.Sign==Lots::Mail ? 6.2f:5.15f));
        }
        TestTrue(TEXT("Only the boreal awnings collect snow"),Snow==(Province==1 ? 2:0));
    }
    return true;
}
#endif
