#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../KitchenGardenArt.h"
#include "../../WatchPacket.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGardenPlantingTest,"Lastwatch.Gameplay.Garden.Planting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGardenPlantingTest::RunTest(const FString&)
{
    namespace Bed=Watch::KitchenGarden;
    TestTrue(TEXT("Two facing rows with a safe space between"),
        Bed::row(3,2,90)==Bed::Empty && Bed::row(3,2,106)==Bed::Rush && Bed::row(3,2,74)==Bed::Mint &&
        Bed::row(3,6,-106)==Bed::Rush && Bed::row(3,6,-74)==Bed::Mint &&
        Bed::row(1,4,0)==Bed::Rush && Bed::row(5,4,180)==Bed::Mint && Bed::row(5,4,0)==Bed::Empty);
    Watch::Match Town;
    Town.setValley(1048);
    Town.join(0);
    Town.join(1);
    auto& A=Town.players[0];
    auto& B=Town.players[1];
    A.x=B.x=3;
    A.y=B.y=2;
    A.yaw=106;
    B.yaw=74;
    Town.use(0);
    TestTrue(TEXT("Harvest still yields four timber"),!Town.ripe && !Town.grubs && !Town.crop && Town.wood==6);
    Town.use(1);
    TestTrue(TEXT("Second use is still the whole party's bait"),Town.grubs && !Town.crop && Town.wood==6);
    Town.use(0);
    Town.use(0);
    TestTrue(TEXT("Replanting rush does not spend or earn anything"),
        Town.crop==Bed::Rush && Town.grubs && Town.wood==6 && !A.charges && !B.charges);
    B.yaw=90;
    Town.use(1);
    TestTrue(TEXT("Looking between stakes leaves the selection intact"),Town.crop==Bed::Rush);
    B.yaw=74;
    Town.use(1);
    Town.join(2);
    TestTrue(TEXT("A second player can change the crop. A late joiner gets the same grubs."),
        Town.crop==Bed::Mint && Town.grubs && Town.wood==6 && Town.count()==3);
    A.magic.energy=B.magic.energy=20;
    for(int32 I=0;I<34;++I) Town.tick(.032f);
    TestTrue(TEXT("Mint cannot accelerate daylight practice"),A.magic.energy==22 && B.magic.energy==22);
    Town.ready(0);
    Town.ready(1);
    TestTrue(TEXT("Voting still starts the watch without another menu"),
        Town.phase==Watch::Phase::Night && !Town.atBed(0) && Town.crop==Bed::Mint);
    Town.use(0);
    for(int32 I=0;I<34;++I) Town.tick(.032f);
    TestTrue(TEXT("The night choice holds for both keepers"),
        Town.crop==Bed::Mint && A.magic.energy==25 && B.magic.energy==25);
    Town.nightLeft=.01f;
    Town.tick(.02f);
    TestTrue(TEXT("Dawn restores only the harvest"),Town.day==2 && Town.ripe && !Town.grubs && !Town.crop);
    A.x=3; A.y=2; A.yaw=106;
    Town.use(0); Town.use(0); Town.use(0);
    TestTrue(TEXT("A different crop is possible on day two"),Town.crop==Bed::Rush);
    Town.begin(1048,false);
    TestTrue(TEXT("Restart clears the bed"),Town.ripe && !Town.grubs && !Town.crop);
    Town.begin(0,false);
    A.x=3; A.y=2; A.yaw=106;
    Town.use(0); Town.use(0); Town.use(0);
    TestTrue(TEXT("The original watch keeps its harvest alone"),!Town.atBed(0) && !Town.ripe && !Town.grubs && !Town.crop);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGardenGuardTest,"Lastwatch.Gameplay.Garden.Guard",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGardenGuardTest::RunTest(const FString&)
{
    namespace Bed=Watch::KitchenGarden;
    const auto Gate=[](int Crop,bool WithBait,bool Shared)
    {
        Watch::Match Town;
        Town.setValley(1048);
        Town.join(0);
        Town.gates[1]=120;
        Town.bait=WithBait?2:0;
        Town.ripe=false;
        Town.grubs=true;
        Town.crop=Crop;
        if(Shared) {Town.choice=1; Town.relics=7;}
        Town.ready(0);
        Town.spawnTimer=20;
        Town.spawned=1;
        auto& Foe=Town.enemies[0];
        Foe.alive=true;
        Foe.x=11; Foe.y=0; Foe.lane=1;
        Town.tick(.8f);
        return Town.bait ? -1 : Town.gates[1];
    };
    TestTrue(TEXT("Rush alone cushions an actual strike"),
        Gate(Bed::Empty,false,false)==110 && Gate(Bed::Mint,false,false)==110 && Gate(Bed::Rush,false,false)==111);
    TestTrue(TEXT("The well's help stacks with rush"),Gate(Bed::Rush,false,true)==115);
    TestTrue(TEXT("A baited hit prevents damage without repairing past the cap"),Gate(Bed::Rush,true,true)==120);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGardenPacketTest,"Lastwatch.Gameplay.Garden.Snapshot",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGardenPacketTest::RunTest(const FString&)
{
    namespace Bed=Watch::KitchenGarden;
    Watch::Match Town,Guest;
    Town.setValley(Watch::Wayline::nextSeed(1048));
    Town.homeSeed=1048;
    Town.wayline=true;
    Town.choice=1;
    Town.relics=7;
    Town.ripe=false;
    Town.grubs=true;
    for(int32 I=0;I<Watch::PlayerCount;++I) Town.join(I);
    for(auto& Foe:Town.enemies) Foe.alive=true;
    const auto Plain=Watch::encode(Town);
    for(int32 Crop=Bed::Empty;Crop<=Bed::Mint;++Crop)
    {
        Town.crop=Crop;
        const auto Bytes=Watch::encode(Town);
        if(!TestTrue(TEXT("No extra bytes for a full roster at an outpost"),
            !Bytes.empty() && Bytes.size()==Plain.size() && Bytes.size()<=Watch::Packet::MaxBytes &&
            Watch::decode(Bytes.data(),int(Bytes.size()),Guest) && Guest.crop==Crop && Guest.grubs &&
            !Guest.ripe && Guest.count()==Watch::PlayerCount && Watch::encode(Guest)==Bytes)) return false;
    }
    auto Bad=Watch::encode(Town);
    int32 Fields=0;
    for(std::size_t I=0;I<Bad.size();++I)
        if(Bad[I]!=Plain[I]) {++Fields; Bad[I]|=0x80u;}
    Guest.core=17;
    TestTrue(TEXT("Ripe and sown together fail without overwriting the last view"),
        Fields==1 && !Watch::decode(Bad.data(),int(Bad.size()),Guest) && Guest.core==17);
    Town.grubs=false;
    TestTrue(TEXT("Seeds require a turned bed"),Watch::encode(Town).empty());
    Town.grubs=true;
    Town.crop=3;
    TestTrue(TEXT("Unknown seed cannot spill into the harvest bit"),Watch::encode(Town).empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGardenArtTest,"Lastwatch.Gameplay.Garden.Stakes",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGardenArtTest::RunTest(const FString&)
{
    namespace Bed=Watch::KitchenGarden;
    for(int32 Crop=Bed::Empty;Crop<=Bed::Mint;++Crop)
    {
        Watch::Brush B;
        Bed::build(B,Crop);
        bool Bounded=true;
        int32 West=0,East=0,Flowers=0;
        for(const auto& Item:B.pieces)
        {
            Bounded &= Item.sx>0 && Item.sy>0 && Item.sz>0 && FMath::Abs(Item.x)+Item.sx*.5f<=.94f &&
                Item.y>=-.76f && Item.y<=.56f && Item.z-Item.sz*.5f>=0 && Item.z+Item.sz*.5f<1.06f;
            if(Item.glow && Item.z<.6f) ++Flowers;
            if(Item.z>.73f && Item.y!=0 && FMath::Abs(Item.x+Bed::Row)<.2f) ++West;
            if(Item.z>.73f && Item.y!=0 && FMath::Abs(Item.x-Bed::Row)<.2f) ++East;
        }
        TestTrue(TEXT("Both painted stakes remain visible and clear of the watering can"),
            Bounded && B.pieces.size()<130 && East>=8 && West>=8);
        TestTrue(TEXT("Only a chosen mint crop blooms in blue at night"),Flowers==(Crop==Bed::Mint ? 6:0));
    }
    return true;
}
#endif
