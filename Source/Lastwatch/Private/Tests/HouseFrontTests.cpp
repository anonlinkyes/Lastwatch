#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownWorks.h"
#include "../../TownLife.h"

namespace Watch::HouseCheck
{
    // Test a complete shack, including planks, lintels and the shortened
    // wall core. Conservative boxes also include the round goods. Test
    // rays start just behind the outdoor stock and end at the rear light.
    static int32 through(const Brush& Building,TSet<uint32>& Profiles)
    {
        constexpr int32 Across=20;
        bool Shade[Across][Across]={};
        for(const auto& P:Building.pieces)
        {
            const FVector R=50.*FVector(P.sx,P.sy,P.sz);
            const FVector Pin=100.*FVector(P.x,P.y,P.z);
            const double Radius=R.Size();
            if(Pin.X+Radius<161 || Pin.X-Radius>222.6 ||
               FMath::Abs(Pin.Y-111.2)-Radius>56 || FMath::Abs(Pin.Z-170.3)-Radius>52) continue;
            const FBox Bounds(-R,R);
            const FQuat Spin=FRotator(P.pitch,P.yaw,P.roll).Quaternion().Inverse();
            const FVector Ray=Spin.RotateVector(FVector(-61.6,0,0));
            for(int32 Row=0;Row<Across;++Row)
                for(int32 Col=0;Col<Across;++Col)
                {
                    if(Shade[Row][Col]) continue;
                    const FVector Start=Spin.RotateVector(
                        FVector(222.6,55.2+112.*(Col+.5)/Across,118.6+103.4*(Row+.5)/Across)-Pin);
                    Shade[Row][Col]=FMath::LineBoxIntersection(Bounds,Start,Start+Ray,Ray);
                }
        }
        int32 Clear=0;
        uint32 Code=17;
        for(const auto& Row:Shade)
            for(bool Occluded:Row)
            {
                Code=Code*33u^uint32(Occluded);
                if(!Occluded) ++Clear;
            }
        Profiles.Add(Code);
        return Clear;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHouseFronts,"Lastwatch.Gameplay.Town.HouseFronts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHouseFronts::RunTest(const FString&)
{
    namespace Village=Watch::TownWorks::Detail;
    namespace Wood=Watch::SurvivorArt::Salvage;
    namespace People=Watch::TownLife;
    TSet<uint32> Profiles;
    bool Valid=true,Depth=true,Outside=true,Workers=true;
    int32 Total=0;
    for(const auto& Site:Village::Lots)
    {
        Watch::Brush House;
        const int32 Number=int32(Site.Sign)+1;
        if(Number<=6)
        {
            Wood::shack(House,0,0,0,Number,1);
            const int32 Through=Watch::HouseCheck::through(House,Profiles);
            Depth &= Through>=100 && Through<345;
            // Restore each actual side choice for the street boundary test.
            House.pieces.clear();
            Wood::shack(House,Site.X,Site.Y,Site.Yaw,Number,Site.Scale);
        }
        else
        {
            Wood::shelter(House,Site.X,Site.Y,Site.Yaw,Site.Sign==Village::Kitchen);
            Watch::Brush Trim;
            Wood::Fronts::backWall(Trim,Site.Sign==Village::Kitchen);
            Wood::Fronts::valance(Trim,Site.Sign==Village::Kitchen);
            for(const auto& P:Trim.pieces)
            {
                const FVector R=.5*FVector(P.sx,P.sy,P.sz);
                const auto Extent=FBox(-R,R).TransformBy(FTransform(FRotator(P.pitch,P.yaw,P.roll),
                    FVector(P.x,P.y,P.z)));
                // Room for the moving tools and the gap under the counter.
                Workers &= Extent.Max.X<-.5 || Extent.Min.Z>2.12 ||
                           Extent.Min.Y>1.73 || Extent.Max.Y< -1.73;
            }
        }
        Total+=int32(House.pieces.size());
        for(const auto& P:House.pieces)
        {
            const FVector R=.5*FVector(P.sx,P.sy,P.sz);
            Valid &= P.kind>=0 && P.kind<=3 && P.sx>0 && P.sy>0 && P.sz>0 &&
                FMath::IsFinite(P.x+P.y+P.z+P.pitch+P.yaw+P.roll+P.sx+P.sy+P.sz);
            const auto Bounds=FBox(-R,R).TransformBy(FTransform(FRotator(P.pitch,P.yaw,P.roll),
                FVector(P.x,P.y,P.z)));
            Outside &= Bounds.Max.X< -6 || Bounds.Min.Y>11 || Bounds.Max.Y< -11;
        }
    }
    TestTrue(TEXT("Every shop has a partial silhouette and a clear view half a metre behind the sash"),Depth);
    TestEqual(TEXT("Separate stock silhouettes in all six openings"),Profiles.Num(),6);
    TestTrue(TEXT("All eight buildings stay outside the player rectangle"),Outside);
    TestTrue(TEXT("Apron ties, drying shelves and torn valances leave the counters clear"),Workers);
    TestTrue(TEXT("Static house kit stays under 3250 reusable pieces"),Valid && Total<3250);
    Watch::Brush Parts[People::Count];
    People::build(Parts);
    bool Mended=true;
    int32 Blinds=0;
    for(int I:{People::Fly,People::CookBlind,People::ShopBlind})
    {
        bool Fold=false,Gap=false;
        for(const auto& P:Parts[I].pieces)
        {
            ++Blinds;
            Fold |= FMath::Abs(P.yaw)>4;
            Gap |= P.glow && P.sy<.041f && P.sx<.056f;
        }
        Mended &= Fold && Gap;
    }
    TestTrue(TEXT("Three folding screens each retain a narrow lit seam"),Mended && Blinds<=62);
    // TownWorks hangs a row of chisels below Bram's bench. Allow for the
    // deepest fold of the blind at the highest, outermost steel corner.
    People::Frame Evening;
    People::sample(Evening,{},false,0,1.f,17.f,FVector::ZeroVector);
    const auto Carpenter=People::Detail::at(FVector(12.063,15.829,0),0,-96);
    const FVector Blade=Carpenter.TransformPosition(FVector(244,130,90));
    TestTrue(TEXT("Folded canvas clears the chisels when Bram closes his stall"),
        Evening.Show[People::ShopBlind] &&
        Evening.Poses[People::ShopBlind].InverseTransformPosition(Blade).X< -7.6);
    AddInfo(FString::Printf(TEXT("Eight buildings %d pieces, three dynamic shutters %d"),Total,Blinds));
    return true;
}
#endif
