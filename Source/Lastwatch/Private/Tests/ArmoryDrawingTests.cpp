#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "../../ArmoryDrawing.h"
#include "../../Arsenal.h"
#include "../../TicketMotion.h"
#include "../../SixTicket.h"

namespace Watch::DraftTests
{
    static constexpr auto Flags=EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext |
        EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDrawingRoster,"Lastwatch.Gameplay.Armory.Drawing.Roster",Watch::DraftTests::Flags)
bool FWatchDrawingRoster::RunTest(const FString&)
{
    using namespace Watch::ArmoryDrawing;
    TArray<FColor> Ink;
    Record Print;
    TSet<uint32> Seen;
    for(int32 I=0;I<Watch::Arsenal::Count;++I)
    {
        if(!TestTrue(TEXT("Working plate rendered"),make(I,0,None,false,false,Ink,Print))) return false;
        TestEqual(TEXT("Whole plate"),Ink.Num(),Width*Height);
        TestTrue(TEXT("Model clears the four edges"),
            Print.First>7 && Print.Top>7 && Print.Last<Width-8 && Print.Bottom<Height-8);
        TestTrue(TEXT("Visible silhouette with details"),Print.Pixels>5200 && Print.Pieces>=5);
        TestFalse(TEXT("No uninitialised pixels"),Ink.ContainsByPredicate([](const FColor& Pixel){return Pixel.A!=255;}));
        Seen.Add(FCrc::MemCrc32(Ink.GetData(),Ink.Num()*sizeof(FColor)));
    }
    TestEqual(TEXT("Individual drawings"),Seen.Num(),Watch::Arsenal::Count);
    TestFalse(TEXT("No plate for a missing pattern"),make(Watch::Arsenal::Count,0,None,false,false,Ink,Print));
    TestTrue(TEXT("Last plate removed"),Ink.IsEmpty() && !Print.Pixels);
    TestFalse(TEXT("Unknown barrel"),make(0,12,None,false,false,Ink,Print));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDrawingParts,"Lastwatch.Gameplay.Armory.Drawing.Parts",Watch::DraftTests::Flags)
bool FWatchDrawingParts::RunTest(const FString&)
{
    using namespace Watch::ArmoryDrawing;
    TArray<FColor> Ink;
    Record Print;
    const auto PrintId=[&](int32 Model,int32 Parts,Accent Which=None,bool Gift=false)
    {
        TestTrue(TEXT("Valid configuration"),make(Model,Parts,Which,Gift,Gift,Ink,Print));
        return FCrc::MemCrc32(Ink.GetData(),Ink.Num()*sizeof(FColor));
    };
    for(int32 I=0;I<12;++I)
    {
        PrintId(I,0);
        const Record Original=Print;
        PrintId(I,4);
        TestTrue(TEXT("Long barrel extends toward muzzle"),Print.Last>Original.Last && Print.First==Original.First);
        PrintId(I,8);
        TestTrue(TEXT("Short barrel retreats"),Print.Last<Original.Last && Print.First==Original.First);
        PrintId(I,2);
        TestTrue(TEXT("Dot housing above iron posts"),Print.Top<Original.Top && Print.Last==Original.Last);
    }
    TSet<uint32> Styles;
    Styles.Add(PrintId(0,0));
    Styles.Add(PrintId(0,0,Tube));
    Styles.Add(PrintId(0,0,Sight));
    Styles.Add(PrintId(0,0,Chamber));
    Styles.Add(PrintId(0,1));
    Styles.Add(PrintId(0,0,None,true));
    Styles.Add(PrintId(2,0));
    Styles.Add(PrintId(2,0,None,true));
    TestEqual(TEXT("Part emphasis, notches, ticket and coil read differently"),Styles.Num(),8);
    TestTrue(TEXT("Primed regulator visible"),make(2,0,None,false,true,Ink,Print,true));
    TestTrue(TEXT("The charged needle and wire are distinct, with room beyond the dial"),
        !Styles.Contains(FCrc::MemCrc32(Ink.GetData(),Ink.Num()*sizeof(FColor))) && Print.Last<Width-10);
    const auto NoGift=PrintId(4,0);
    TestTrue(TEXT("Personal gifts excluded from unrelated equipment"),PrintId(4,0,None,true)==NoGift);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchKeepsakeTravel,"Lastwatch.Gameplay.Six.Motion",Watch::DraftTests::Flags)
bool FWatchKeepsakeTravel::RunTest(const FString&)
{
    using namespace Watch::SixTicket;
    double Previous=0.;
    for(int32 Hz:{30,60,144})
    {
        const double Dt=1./Hz;
        Pendulum Charm;
        const FVector Pin=hinge();
        const FTransform Start(FRotator::ZeroRotator,FVector(108.,34.,210.));
        Charm.swing(Start,Pin,Dt);
        double Peak=0;
        bool Safe=true;
        for(int32 I=1;I<=Hz*3;++I)
        {
            const double T=FMath::Min(1.,I*Dt);
            const double X=FMath::Sin(UE_DOUBLE_PI*T);
            const FTransform Pose(FRotator(0,11.*X,0),Start.GetLocation()+FVector(9.*X,6.*X,0));
            const FTransform Bob=Charm.swing(Pose,Pin,Dt);
            Safe &= (Bob*Pose).GetLocation().Equals(Pose.TransformPosition(Pin),.00001) &&
                FMath::Abs(Charm.Angle.X)<=23. && FMath::Abs(Charm.Angle.Y)<=15. &&
                Charm.Angle.Z>=-8. && Charm.Angle.Z<=22.;
            Peak=FMath::Max(Peak,FMath::Abs(Charm.Angle.X));
        }
        TestTrue(TEXT("Hook remains fast and swing respects stock limits"),Safe);
        TestTrue(TEXT("Motion actually swings and settles"),Peak>4. && Charm.Angle.Equals(FVector(0,0,3),.03));
        TestTrue(TEXT("Travel at 30, 60 and 144 Hz is consistent"),!Previous || FMath::Abs(Peak-Previous)<2.4);
        AddInfo(FString::Printf(TEXT("Car Six swing %d Hz, %.3f degrees"),Hz,Peak));
        Previous=Peak;
        Charm.swing(FTransform(FRotator(0,0,0),FVector(3600.,0,0)),Pin,Dt);
        TestTrue(TEXT("Travel across the pass has no false kick"),Charm.Speed.IsNearlyZero() && Charm.Velocity.IsNearlyZero());
        Charm.release();
        TestFalse(TEXT("Off the weapon"),Charm.Attached);
        Charm.swing(Start,Pin,Dt);
        TestTrue(TEXT("Reattached without inherited motion"),Charm.Attached && Charm.Speed.IsNearlyZero());
    }
    return true;
}
#endif
