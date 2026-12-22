#include "WatchController.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchMode.h"
#include "WatchScene.h"
#include "WatchParty.h"
#include "WatchScoreStudy.h"
#include "WatchGaitFilm.h"
#include "WatchRosterGallery.h"
#include "MarketLedger.h"
#include "TestHouseViews.h"
#include "MercyWalkthrough.h"
#include "WatchTreadStudy.h"
#include "WatchHUD.h"
#include "LetterCache.h"
#include "SixArt.h"
#include "ArtPrimer.h"
#include "JoSong.h"
#include "FerryLink.h"
#include "Road.h"
#include "Oilskin.h"
#include "Components/SceneComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// Rendering fixtures are only reachable in a hidden, unattended, standalone
// process with Steam disabled. The fixture is owned by the local controller
// and can neither inject state into the active simulation nor send an RPC.
struct FWatchVisualPass
{
    FWatchScoreStudy Score;
    FWatchGaitFilm Film;
    FWatchTreadStudy Treads;
    bool bScore=false,bFilm=false,bGallery=false,bDone=false,bFail=false,bExtended=false;
    int32 Test=0,Frame=0,Shots=0,Casts=0,ScoreState=0,Total=0;
    int32 GearHits=0,MagicHits=0,Letters=0;
    struct FGaitSample
    {
        FVector Last[2]={};
        double MinZ[2]={1000.,1000.},MaxZ[2]={-1000.,-1000.};
        double Distance[2]={},PlantError[2]={},Jump=0;
        int32 Pinned[2]={};
        bool bHeld[2]={};
    } Walk;
    uint32 Seed=1048;
    FString Set,Out;
    TArray<int32> Order;
    TArray<FString> Files;

    FWatchVisualPass()
    {
        const TCHAR* Args=FCommandLine::Get();
        bScore=FParse::Param(Args,TEXT("WatchScoreStudy"));
        bExtended=FParse::Param(Args,TEXT("ExtraPoses"));
        bFilm=FParse::Param(Args,TEXT("WatchGaitFilm"));
        bGallery=FParse::Param(Args,TEXT("WatchGallery"));
        FParse::Value(Args,TEXT("GallerySet="),Set);
        FParse::Value(Args,TEXT("GallerySeed="),Seed);
        if(!Seed) Seed=1048;
        auto Block=[&](const TCHAR* Name,int32 First,int32 Count)
        {
            if(Set.IsEmpty() || Set.Equals(Name,ESearchCase::IgnoreCase))
                for(int32 I=0;I<Count;++I) Order.Add(First+I);
        };
        if(Set.Equals(TEXT("Mail"),ESearchCase::IgnoreCase)) Block(TEXT("Mail"),170,12);
        Block(TEXT("Land"),0,8);
        Block(TEXT("Spells"),10,10);
        Block(TEXT("Arms"),20,16);
        if(Set.Equals(TEXT("Cylinder"),ESearchCase::IgnoreCase)) Block(TEXT("Cylinder"),25,1);
        if(Set.Equals(TEXT("Hatch"),ESearchCase::IgnoreCase)) Block(TEXT("Hatch"),Watch::Walkthrough::Hatch,6);
        if(Set.Equals(TEXT("Doors"),ESearchCase::IgnoreCase)) Block(TEXT("Doors"),Watch::Walkthrough::Door,Watch::Market::Count);
        if(Set.Equals(TEXT("Showers"),ESearchCase::IgnoreCase))
            Block(TEXT("Showers"),Watch::Walkthrough::WeatherDoor,UE_ARRAY_COUNT(Watch::Walkthrough::RainShops));
        if(Set.Equals(TEXT("Treads"),ESearchCase::IgnoreCase))
        {
            Treads.Injury=FParse::Param(Args,TEXT("TreadInjury"));
            Block(TEXT("Treads"),FWatchTreadStudy::First+(Treads.Injury?6:0),
                  Treads.Injury?3:FWatchTreadStudy::Count);
            int32 Rate=60;
            FParse::Value(Args,TEXT("TreadRate="),Rate);
            if(Rate==30 || Rate==120) Treads.Rate=Rate;
            Treads.Stop=!Treads.Injury && FParse::Param(Args,TEXT("TreadStop"));
        }
        if(Set.Equals(TEXT("Edges"),ESearchCase::IgnoreCase)) Block(TEXT("Edges"),32,4);
        Block(TEXT("Journal"),40,12);
        Block(TEXT("Field"),60,9);
        Block(TEXT("Company"),70,6);
        Block(TEXT("Arts"),80,12);
        Block(TEXT("Places"),92,8);
        if(Set.Equals(TEXT("Vista"),ESearchCase::IgnoreCase)) Block(TEXT("Vista"),100,10);
        Block(TEXT("Living"),110,15);
        if(Set.Equals(TEXT("Wayline"),ESearchCase::IgnoreCase)) Block(TEXT("Wayline"),190,31);
        if(Set.Equals(TEXT("Creel"),ESearchCase::IgnoreCase)) Block(TEXT("Creel"),230,16);
        if(Set.Equals(TEXT("Recollections"),ESearchCase::IgnoreCase)) Block(TEXT("Recollections"),250,11);
        if(Set.Equals(TEXT("Impacts"),ESearchCase::IgnoreCase)) Block(TEXT("Impacts"),270,8);
        if(Set.Equals(TEXT("Causeway"),ESearchCase::IgnoreCase)) Block(TEXT("Causeway"),280,24);
        if(Set.Equals(TEXT("Conjunction"),ESearchCase::IgnoreCase)) Block(TEXT("Conjunction"),310,12);
        if(Set.Equals(TEXT("Answer"),ESearchCase::IgnoreCase)) Block(TEXT("Answer"),330,12);
        if(Set.Equals(TEXT("Workshop"),ESearchCase::IgnoreCase)) Block(TEXT("Workshop"),520,23);
        if(Set.Equals(TEXT("Keepsake"),ESearchCase::IgnoreCase)) Block(TEXT("Keepsake"),550,10);
        if(Set.Equals(TEXT("Inlay"),ESearchCase::IgnoreCase)) Block(TEXT("Inlay"),560,15);
        if(Set.Equals(TEXT("Optics"),ESearchCase::IgnoreCase)) Block(TEXT("Optics"),580,19);
        if(Set.Equals(TEXT("Gatefall"),ESearchCase::IgnoreCase)) Block(TEXT("Gatefall"),600,6);
        if(Set.Equals(TEXT("Arrival"),ESearchCase::IgnoreCase)) Block(TEXT("Arrival"),610,10);
        if(Set.Equals(TEXT("Reactions"),ESearchCase::IgnoreCase)) Block(TEXT("Reactions"),630,10);
        if(Set.Equals(TEXT("Trials"),ESearchCase::IgnoreCase)) Block(TEXT("Trials"),640,9);
        if(Set.Equals(TEXT("FeedPlate"),ESearchCase::IgnoreCase)) Block(TEXT("FeedPlate"),650,13);
        if(Set.Equals(TEXT("FirstArts"),ESearchCase::IgnoreCase)) Block(TEXT("FirstArts"),670,5);
        if(Set.Equals(TEXT("Mercy"),ESearchCase::IgnoreCase)) Block(TEXT("Mercy"),680,16);
        if(Set.Equals(TEXT("Counters"),ESearchCase::IgnoreCase)) Block(TEXT("Counters"),700,Watch::Market::Places);
        if(Set.Equals(TEXT("Stitcher"),ESearchCase::IgnoreCase)) Block(TEXT("Stitcher"),732,1);
        if(Set.Equals(TEXT("TeamKit"),ESearchCase::IgnoreCase)) Block(TEXT("TeamKit"),740,Watch::Arsenal::Count);
        if(Set.Equals(TEXT("Carry"),ESearchCase::IgnoreCase)) Block(TEXT("Carry"),760,5);
        if(Set.Equals(TEXT("Footwork"),ESearchCase::IgnoreCase)) Block(TEXT("Footwork"),770,5);
        if(Set.Equals(TEXT("Wheels"),ESearchCase::IgnoreCase)) Block(TEXT("Wheels"),680,4);
        if(Set.Equals(TEXT("Advice"),ESearchCase::IgnoreCase)) Block(TEXT("Advice"),500,16);
        if(Set.Equals(TEXT("Grasp"),ESearchCase::IgnoreCase)) Block(TEXT("Grasp"),480,15);
        if(Set.Equals(TEXT("Overpass"),ESearchCase::IgnoreCase)) Block(TEXT("Overpass"),460,12);
        if(Set.Equals(TEXT("Conversation"),ESearchCase::IgnoreCase)) Block(TEXT("Conversation"),420,8);
        if(Set.Equals(TEXT("Hewn"),ESearchCase::IgnoreCase)) Block(TEXT("Hewn"),430,9);
        if(Set.Equals(TEXT("Houses"),ESearchCase::IgnoreCase)) Block(TEXT("Houses"),400,16);
        if(Set.Equals(TEXT("Willow"),ESearchCase::IgnoreCase)) Block(TEXT("Willow"),370,12);
        if(Set.Equals(TEXT("Keepers"),ESearchCase::IgnoreCase)) Block(TEXT("Keepers"),350,20);
        if(Set.Equals(TEXT("Shore"),ESearchCase::IgnoreCase)) Block(TEXT("Shore"),126,4);
        if(Set.Equals(TEXT("Roster"),ESearchCase::IgnoreCase))
            Block(TEXT("Roster"),Watch::Roster::Gallery::First,Watch::Roster::Gallery::Count);
        if(Set.Equals(TEXT("Work"),ESearchCase::IgnoreCase)) Block(TEXT("Work"),140,13);
        if(Set.Equals(TEXT("Gifts"),ESearchCase::IgnoreCase)) Block(TEXT("Gifts"),160,5);
        Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Gallery"));
        bFail=!IFileManager::Get().MakeDirectory(*Out,true) || Order.IsEmpty();
    }

    void Verify(bool Ok, const TCHAR* Reason)
    {
        if(Ok) return;
        bFail=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH GALLERY FAIL %s at scene %d frame %d"),Reason,Test,Frame);
    }
    void Save(const TCHAR* Caption)
    {
        const FString File=Out/FString::Printf(TEXT("%02d-%s.png"),Order[Test],Caption);
        Files.Add(File);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }

    void Prepare(Watch::Match& M,UWatchParty& Party,int32 SceneNo,float& Yaw,float& Pitch)
    {
        M=Watch::Match{};
        M.join(0);
        const int32 Region=SceneNo>=480 ? 0:SceneNo>=460 ? (SceneNo-460)%4 : SceneNo>=310 ? int(Seed&3) : SceneNo>=280 ? (SceneNo-280)/6 :
            SceneNo>=270 ? (SceneNo>=274 && SceneNo<277 ? SceneNo-274 : 0) :
            SceneNo>=230 ? (SceneNo-230)%4 : (SceneNo==126 || SceneNo==127) ? SceneNo-124 : (SceneNo>=171 && SceneNo<=174) ? SceneNo-171 :
            SceneNo<8 || (SceneNo>=92 && SceneNo<100) ? SceneNo%4 : int(Seed&3);
        const uint32 Land=Watch::Regions::select(Seed,Watch::Regions::Biome(Region));
        M.begin(Land,false);
        auto& P=M.players[0];
        P.casts=Casts;
        P.shots=Shots;
        P.rank=4; P.charges=80; P.x=4.3f; P.y=0;
        Yaw=0.f; Pitch=-4.f;
        M.clock=27;
        Party.Page=EWatchPage::Play;
        Party.bReadingArt=false;
        Party.PrimerPreview=INDEX_NONE;
        Party.Message.Reset();
        Party.SlateEntry=Party.SlatePage=0;
        if(SceneNo<8)
        {
            P.x=SceneNo>=4?2.1f:23.65f;
            Yaw=SceneNo>=4?0:180;
            Pitch=SceneNo>=4?6.f:2.f;
            M.phase=SceneNo>=4?Watch::Phase::Night:Watch::Phase::Day;
            M.twilight=SceneNo>=4?1.f:0.f; M.nightLeft=28.f;
            M.clock=0;
            for(int32 I=0;I<336;++I)
            {
                const auto Air=Watch::Weather::sample(M.seed,float(I),Region,M.twilight);
                if((SceneNo>=4 && Air.Clear>.67f) || (SceneNo<4 && (Region==0 ? Air.Clear>.91f :
                    Region==1?Air.Snow>.6f:Region==2?Air.Dust>.33f:Air.Clear>.67f)))
                {M.clock=float(I);break;}
            }
        }
        else if(SceneNo<36)
        {
            const bool Magic=SceneNo<20;
            const int Id=Magic ? SceneNo-10 : SceneNo-20;
            M.relics=7;
            if(Magic)
            {
                Verify(M.learn(0,Id),TEXT("Spell unlock"));
                P.hp=56.f;
                M.join(1);
                auto& Other=M.players[1];
                Other.x=6.8f; Other.y=-1.7f; Other.hp=54.f;
            }
            else
            {
                if(Id==P.other)
                {
                    Verify(M.swap(0),TEXT("Swap to axe"));
                    for(int32 I=0;I<30;++I) M.tick(1.f/60.f);
                }
                Verify(M.equip(0,Id,Id%3==0?0:Id%3==1?6:8),TEXT("Craft or fit"));
                Verify(P.weapon==Id,TEXT("One active weapon"));
                P.noticeTime=0;
            }
            const float Range=P.melee()?1.19f:7.1f;
            Pitch=FMath::RadiansToDegrees(FMath::Atan2(-.51f,Range));
            for(int I=0;I<3;++I)
            {
                auto& Foe=M.enemies[I];
                Foe.alive=true; Foe.kind=(1+I)%3; Foe.yaw=180;
                Foe.x=P.x+Range+I*1.6f; Foe.y=I==0?0.f:I==1?2.1f:-2.27f;
                Foe.hp=400.f;
            }
        }
        else if(SceneNo<52)
        {
            const int32 Index=(SceneNo-40)%4;
            const auto At=M.map.decor[Watch::Letters::Decor[Index]];
            const float Facing=Watch::Letters::yaw(Index);
            const float Angle=FMath::DegreesToRadians(Facing);
            P.x=At.x+1.44f*FMath::Cos(Angle); P.y=At.y+1.44f*FMath::Sin(Angle);
            Yaw=float(FRotator::NormalizeAxis(Facing+180.f)); Pitch=-32.f;
            P.letters=SceneNo<44 ? 0 : SceneNo<48 ? (1<<Index)-1 : Watch::Letters::All;
            Verify(!M.hud(0).prompt.empty(),TEXT("Find label"));
            if(SceneNo>=44)
            {
                M.use(0);
                Verify((P.letters&(1<<Index))!=0,TEXT("Personal letter"));
                ++Letters;
                if(SceneNo>=48)
                {
                    Party.Page=EWatchPage::Slate;
                    Party.SlatePage=3;
                    Party.SlateEntry=7+Index;
                    P.slate.upgrades=15;
                }
            }
        }
        else if(Watch::Walkthrough::includes(SceneNo)) Watch::Walkthrough::start(M,SceneNo,Yaw,Pitch);
        else if(FWatchTreadStudy::Includes(SceneNo)) Treads.Start(M,SceneNo,Yaw,Pitch);
        else if(SceneNo>=700 && SceneNo<700+Watch::Market::Places)
        {
            const int32 Visit=SceneNo-700;
            const auto& Site=Watch::Market::frame(Visit);
            const auto& Lot=Watch::Market::place(Visit);
            const auto Pos=Site.world(Visit<Watch::Market::Count?-.64f:2.92f,0.f);
            P.x=Pos.x; P.y=Pos.y; P.hp=36; P.magic.energy=30; P.ammo=1;
            M.wood=9; M.stores.iron=5; M.core=40; M.gates[1]=45;
            P.slate.upgrades=15;
            M.move(0,0,0);
            Yaw=Lot.Yaw+180;
            Pitch=Visit<Watch::Market::Count?-24.f:-12.f;
            Verify(Watch::Market::stall(M,P)==Visit && M.hud(0).prompt.find(Lot.Name)!=std::string::npos,
                TEXT("Correct service on approach"));
        }
        else if(SceneNo>=740 && SceneNo<740+Watch::Arsenal::Count)
        {
            // Render the shared character and equipment path up close
            // without relying on a second PC or a live Steam connection.
            const int32 Id=SceneNo-740;
            M.join(1);
            auto& Friend=M.players[1];
            Friend.x=8.74f; Friend.y=1.44f; Friend.yaw=117.f;
            Friend.rank=4; Friend.charges=80;
            M.relics=7;
            if(Friend.other==Id)
            {
                Verify(M.swap(1),TEXT("Equip teammate tool"));
                for(int32 I=0;I<30;++I)M.tick(1.f/60.f);
            }
            Verify(M.equip(1,Id,Id%3==0?0:Id%3==1?6:8),TEXT("Equip teammate kit"));
            Verify(Friend.weapon==Id,TEXT("Selected teammate gear"));
            P.x=7.68f; P.y=1.66f; P.quest=1;
            Yaw=6; Pitch=-14;
        }
        else if(SceneNo>=760 && SceneNo<765)
        {
            P.weapon=SceneNo==760 ? 0 : SceneNo-749;
            P.owned|=1<<P.weapon;
            P.ammo=P.capacity(); P.setParts(0);
            P.other=P.melee()?0:12;
            P.otherAmmo=Watch::Arsenal::get(P.other).magazine;
        }
        else if(SceneNo>=770 && SceneNo<775)
        {
            Walk=FGaitSample{};
            M.join(1);
            auto& Friend=M.players[1];
            Friend.x=8.1f; Friend.y=-1.5f; Friend.yaw=90;
            P.x=5.6f; P.y=-.22f; Yaw=0; Pitch=-16;
            if(SceneNo==771 || SceneNo==772) Friend.yaw=SceneNo==771 ? 180:0;
            if(SceneNo==774)
            {
                const auto& Site=Watch::Market::frame(Watch::Market::Bakery);
                const auto Start=Site.world(4.3f,Watch::Market::DoorY);
                const auto Eye=Site.world(6.63f,Watch::Market::DoorY+.38f);
                Friend.x=Start.x; Friend.y=Start.y;
                P.x=Eye.x; P.y=Eye.y;
                Friend.yaw=Yaw=Watch::Market::place(Watch::Market::Bakery).Yaw+180;
                Pitch=-11;
            }
            P.quest=1;
        }
        else if(SceneNo==732)
        {
            P.weapon=9; P.owned|=1<<P.weapon; P.ammo=7;
            P.other=12; P.otherAmmo=0; P.setParts(0);
            P.y=2.4f; Yaw=15; Pitch=-6;
        }
        else if(SceneNo>=680 && SceneNo<696)
        {
            const int32 SceneIndex=SceneNo-680;
            constexpr float Views[][4]={
                {-16.1f,6.6f,90,23},{-7.55f,-6.f,-90,21},{-12.65f,7.34f,129,21},
                {15.65f,-15.7f,-56,39},{-4.5f,-3.25f,181,10},{-19.25f,-5.4f,-172,6},
                {1.61f,-19.44f,-89,6},{-8.5f,21.f,152,10},{-9.f,-5.04f,129,5},
                {3.2f,-8.6f,-90,0},{-21.45f,1.6f,142,2},{-19.6f,-20.f,-87,10}};
            if(SceneIndex<12)
            {
                P.x=Views[SceneIndex][0]; P.y=Views[SceneIndex][1]; Yaw=Views[SceneIndex][2]; Pitch=Views[SceneIndex][3];
            }
            else
            {
                const int32 Shops[]={Watch::Market::Gunsmith,Watch::Market::Chapel,Watch::Market::Relics,Watch::Market::Inn};
                const int32 Shop=Shops[SceneIndex-12];
                const auto At=Watch::Market::frame(Shop).world(SceneIndex==15 ? -.47f:1.45f,-.79f);
                P.x=At.x; P.y=At.y;
                Yaw=Watch::Market::place(Shop).Yaw+163; Pitch=-8;
            }
            P.floorZ=Watch::Market::support(P.x,P.y).ground;
            if(SceneIndex==10 || SceneIndex==14)
            {
                M.twilight=1.f; M.phase=Watch::Phase::Night; M.nightLeft=26;
            }
            if(SceneIndex==15) M.use(0);
        }
        else if(SceneNo>=670 && SceneNo<675)
        {
            if(SceneNo<673)
            {
                P.quest=1; P.lessons=3; P.rank=1;
                P.x=Watch::Road::SparkX-2.f;
                P.y=Watch::Road::center(P.x);
                Yaw=180;
                const int32 Spell=SceneNo==670 ? 0 : SceneNo==671 ? 1 : 8;
                Verify(M.learn(0,Spell) && P.onRoad(),TEXT("First spell hint"));
            }
            else if(SceneNo==673)
            {
                P.x=Watch::Oilskin::X; P.y=Watch::Oilskin::LineY;
                Yaw=-90;
                Verify(M.yardActive() && M.learn(0,8),TEXT("Blood at practice"));
            }
            else
            {
                M.relics=7;
                Party.Page=EWatchPage::Arts;
                Party.ChosenArt=6;
            }
        }
        else if(SceneNo>=650 && SceneNo<663)
        {
            // Isolate the moving follower at exactly the same pose and
            // time for every count. No HUD or ammunition text to compare.
            Verify(P.weapon==0 && P.capacity()==12,TEXT("Mercy cassette"));
            P.ammo=SceneNo-650;
            Party.Overlay=2;
        }
        else if(SceneNo>=640 && SceneNo<649)
        {
            constexpr int32 Signs[]={1,4,9,7,2,8,5,6,0};
            constexpr int32 Loads[]={2,3,1,2,0,0,3,1,0};
            const int32 Sample=SceneNo-640;
            M.relics=7;
            if(Sample==4 || Sample==5 || Sample==6)
                Verify(M.equip(0,Sample==4?4:Sample==5?14:6,0),TEXT("Comparison arm selected"));
            if(Sample==7) { P.rank=1; M.relics=0; P.charges=0; }
            if(Sample==2) P.hp=7;
            Party.Page=EWatchPage::Arts;
            Party.ChosenArt=Signs[Sample];
            Party.PrimerPreview=Watch::ArtPrimer::preview(Signs[Sample],Loads[Sample]);
            Verify(Party.PrimerPreview!=INDEX_NONE,TEXT("Trial example selected"));
        }
        else if(SceneNo>=630)
        {
            // Same target, range, direction and light for each comparison.
            // Priming conditions are staged. Final contacts use Match actions.
            constexpr int32 Signs[]={1,2,3,1,2,3,3,0,0,0};
            constexpr int32 Prior[]={0,0,0,2,1,1,2,2,1,2};
            const int32 Sample=SceneNo-630;
            M.relics=7;
            if(Sample<7) Verify(M.learn(0,Signs[Sample]),TEXT("Select reaction spell"));
            else if(Sample==7) Verify(M.equip(0,13,0),TEXT("Draw heated blade"));
            else M.select(0,Sample==8?2:3);
            P.noticeTime=0.f;
            const float Range=Sample==7?1.75f:7.1f;
            Pitch=FMath::RadiansToDegrees(FMath::Atan2(-.51f,Range));
            for(int32 I=0;I<3;++I)
            {
                auto& Foe=M.enemies[I];
                Foe.alive=true; Foe.kind=(1+I)%3; Foe.yaw=180;
                Foe.x=P.x+Range+I*1.6f; Foe.y=I==0?0.f:I==1?2.1f:-2.27f;
                Foe.hp=500.f;
            }
            auto& Centre=M.enemies[0];
            if(Prior[Sample]==1) Centre.burn=3;
            if(Prior[Sample]==2) Centre.chill=3;
        }
        else if(SceneNo>=610)
        {
            const int32 I=SceneNo-610;
            P.rank=1;
            P.charges=0; P.x=1.7f;
            Party.Overlay=I==7 ? 2 : I<4 || I==6 || I==9 ? 1 : 0;
            if(I<4)
            {
                P.quest=I==0?2:I==1?3:4;
                P.lessons=I>=2 ? 63:7;
                M.day=I>=2?2:1;
                if(I==0) P.x=17.46f;
            }
            else
            {
                M.join(1);
                M.day=2;
                M.players[1].x=6; M.players[1].y=1;
                if(I==5 || I==8) { M.wayline=true; M.homeSeed=1049; M.relays=1; M.relayLane=-1; }
            }
            if(I==3 || I==4 || I==6 || I==7 || I==8 || I==9)
            {
                M.phase=Watch::Phase::Night; M.twilight=1; M.nightLeft=25.f;
                M.gates[1]=84;
            }
        }
        else if(SceneNo>=600)
        {
            const int32 I=SceneNo-600;
            const int32 Lane=I==5?1:I%3;
            const float Y=(Lane-1)*6.f;
            P.x=5.27f; P.y=Y+(I==3?-1.5f:.55f);
            Yaw=I==3?17.f:-6.2f; Pitch=-9.f;
            M.gates[Lane]=I==0 || I==5 ? 120:I==1 ? 80:24;
            M.clock=41.f;
            M.phase=Watch::Phase::Night; M.twilight=I%2?.39f:.67f;
            M.nightLeft=38.f; M.spawnTimer=17.f;
            auto& Invader=M.enemies[0];
            Invader.alive=true; Invader.hp=400; Invader.kind=2; Invader.lane=Lane;
            Invader.x=11.1f; Invader.y=Y; Invader.yaw=180.f;
        }
        else if(SceneNo>=580)
        {
            const int32 I=SceneNo-580;
            Party.Overlay=I==16 ? 0 : I==17 ? 1 : 2;
            P.weapon=I<12 ? I : 0;
            P.owned|=1<<P.weapon;
            P.topUp();
            P.setParts(I==12 ? 0 : I<12 ? (I%3)*4+2 : 2);
            if(I==14) P.reload=.55f;
            if(I==15) P.sprinting=true;
            if(I==18) P.switching=.13f;
        }
        else if(SceneNo>=560)
        {
            const int32 I=SceneNo-560;
            const int32 Spell=I<10?I:3;
            const int32 School=Watch::Resonance::spell(Spell).element;
            M.relics=7;
            Verify(M.learn(0,Spell),TEXT("Trained school fixture"));
            P.practice.marks[School]=I<10 ? 3:FMath::Min(I-10,3);
            P.practice.ready=I<10 || I==14 ? School:-1;
            P.hp=65;
            Pitch=-4.05f;
            auto& Target=M.enemies[0];
            Target.alive=true; Target.kind=1; Target.yaw=180;
            Target.x=P.x+7.1f; Target.y=0.f; Target.hp=400;
        }
        else if(SceneNo>=550)
        {
            const int32 I=SceneNo-550;
            P.memories=I==9 ? 7 : Watch::Mercy::All;
            P.slate.upgrades=15;
            P.setParts(I==2 ? 6:0);
            if(I==3 || I==4 || I==5)
            {
                P.ammo=1;
                P.reload=P.reloadSeconds()*(I==3?.69f:I==4?.42f:.24f);
            }
            if(I>=6 && I<=8)
            {
                M.join(1);
                auto& Companion=M.players[1];
                Companion.memories=I==8 ? 7:Watch::Mercy::All;
                P.x=I==7?7.61f:8.47f; P.y=I==7?1.8f:2.06f;
                Companion.x=8.38f; Companion.y=1.08f;
                Companion.yaw=179.f;
                Yaw=I==7?-56.f:-106.f; Pitch=-15;
                M.gates[1]=120;
            }
        }
        else if(SceneNo>=520)
        {
            const int32 I=SceneNo-520;
            Party.Page=EWatchPage::Bench;
            Party.BenchIndex=I<16 ? I:I>=21 ? 2:0;
            Party.Fittings=I<12 ? (I%3)*4+(I%2)*2 : I==16 ? 4:I==17 ? 8:I==18 ? 2:I==19 ? 1:I>=21 ? 6:0;
            M.relics=7;
            if(I==20) P.memories=Watch::Mercy::All;
            if(I>=21)
            {
                namespace A=Watch::Answer;
                P.practice.marks[A::Lightning]=3;
                P.practice.marks[A::Blood]=3;
                if(I==22) P.practice.ready=A::Lightning;
                Verify(M.equip(0,A::Weapon,Party.Fittings),TEXT("Preview earned regulator"));
                Verify(A::fitted(M,0,A::Weapon),TEXT("Earned coil attached"));
            }
        }
        else if(SceneNo>=500)
        {
            const int32 I=SceneNo-500;
            P.x=5.4f; P.y=-.22f;
            P.talked=1; P.charges=10; P.rank=1;
            M.clock=30.f;
            if(I<6)
            {
                M.phase=Watch::Phase::Night;
                M.twilight=1; M.nightLeft=23;
                M.core=53;
                P.hp=36;
                if(I==0) { Party.Page=EWatchPage::Guide; Party.Codex=4; }
                if(I==1) { Party.Page=EWatchPage::Arts; Party.ChosenArt=3; }
                if(I==2) { Party.Page=EWatchPage::Bench; Party.BenchIndex=6; P.reload=.7f; }
                if(I==3) { Party.Page=EWatchPage::Pip; M.fox.owner=0; M.fox.points=1; }
                if(I==4) Party.Page=EWatchPage::Party;
                if(I==5) { Party.Page=EWatchPage::Slate; Party.SlatePage=1; P.slate.upgrades=15; }
            }
            if(I>=6 && I<=11)
            {
                M.ripe=I==6;
                P.x=I<=7 ? 3.75f:8.46f; P.y=I<=7 ? 3.f:(I==9 ? 6.22f:0);
                M.wood=I==6 || I==10 ? 2:I==11 ? 0:I<=8 ? 6:4;
                if(I>=9) M.gates[1]=60;
                if(I>=10) M.gates[2]=60;
                if(I==11) M.gates[0]=60;
                if(I>=9) M.day=P.talked=2;
                Yaw=I<=7?125.f:0.f;
                Pitch=I<=7?-30.f:-16.f;
            }
            if(I>=12)
            {
                P.memories=I<=13 ? 1:Watch::Mercy::All;
                P.x=I<=13 ? -3.5f:6.85f; P.y=I<=13 ? -4.65f:1.48f;
                Yaw=I<=13?-90.f:90.f;
                Pitch=-38.f;
                if(I==13 || I==15)
                {
                    Party.Page=EWatchPage::Slate;
                    Party.SlatePage=3;
                    Party.SlateEntry=I==13 ? 0:3;
                }
            }
        }
        else if(SceneNo>=480)
        {
            const int32 View=(SceneNo-480)/3, Kind=SceneNo%3;
            if(View!=2) M.join(1);
            auto& Victim=M.players[View==2?0:1];
            auto& Attacker=M.enemies[Kind];
            Attacker.alive=true; Attacker.hp=150; Attacker.x=18.9f; Attacker.y=.12f;
            Attacker.kind=Kind; Attacker.lane=1; Attacker.yaw=180.f;
            const float Gap=Kind==2 ? 2.56f:1.41f;
            Victim.x=Attacker.x-Gap; Victim.y=Attacker.y; Victim.yaw=0;
            Victim.duck=View==1; Victim.crouch=Victim.duck ? 1.f:0.f;
            M.phase=Watch::Phase::Night;
            M.nightLeft=26.f; M.spawnTimer=13.f;
            M.clock=16.72f;
            M.twilight=View%2==0?.54f:1.f;
            if(View==2) { Yaw=0.f; Pitch=Kind==2?7.f:-11.f; }
            else
            {
                P.x=Attacker.x-Gap*.53f; P.y=Kind==2 ? -4.21f : -3.16f;
                Yaw=90.f; Pitch=Kind==2?-5.5f:-11.f;
            }
            if(View==4)
            {
                M.gates[1]=120; Attacker.x=11.1f; Attacker.y=0;
                Victim.x=8.14f; Victim.y=0;
                P.x=10.89f; P.y=-3.81f; Yaw=95; Pitch=-8.7f;
            }
        }
        else if(SceneNo>=460)
        {
            const int Band=(SceneNo-460)/4;
            P.x=Band==0 ? 6.85f : Band==1 ? 17.f:27.25f;
            P.y=Band==0 ? 0.f : Band==1 ? 5.1f:2.31f;
            Yaw=FMath::RadiansToDegrees(FMath::Atan2(30.f-P.y,66.f-P.x));
            Pitch=FMath::RadiansToDegrees(FMath::Atan2(29.f-P.eyeZ(),FMath::Sqrt(
                FMath::Square(66.f-P.x)+FMath::Square(30.f-P.y))));
            P.memories=Watch::Mercy::All;
            M.twilight=Band==0 ? 0.f:Band==1?.59f:1.f;
            M.phase=Band==2 ? Watch::Phase::Night:Watch::Phase::Day;
            M.nightLeft=26.f;
            M.clock=33.6f;
            Verify(Watch::Six::visible(M,0),TEXT("Annie's reply"));
        }
        else if(SceneNo>=430)
        {
            const int View=SceneNo-430;
            if(View<6)
            {
                const int Weapon=12+(View%4);
                P.other=0; P.otherAmmo=12; P.weapon=Weapon; P.ammo=0;
                P.owned|=1<<Weapon;
                M.relics=7; P.x=4.26f; Pitch=-18;
                if(View<4)
                {
                    auto& Target=M.enemies[19];
                    Target.alive=true; Target.kind=View%3; Target.yaw=180;
                    Target.hp=View==3 ? 20.f : 400.f;
                    Target.x=P.x+(View==2 ? 2.8f:1.53f);
                    Target.y=(View&1 ? 1.f:-1.f)*(View==2?.38f:.51f);
                }
                else { M.gates[1]=View==4 ? 60:120; P.x=8.46f; Pitch=-31; }
            }
            else
            {
                M.phase=Watch::Phase::Night;
                M.nightLeft=30; M.spawnTimer=10;
                P.x=8.12f; P.y=-2.61f; Yaw=43.2f; Pitch=-9.2f;
                M.gates[1]=View==6 ? 60 : 120;
                auto& Attacker=M.enemies[0];
                Attacker.alive=true; Attacker.hp=200; Attacker.x=11.08f; Attacker.y=0;
                Attacker.kind=View-6; Attacker.lane=1;
            }
        }
        else if(SceneNo>=420)
        {
            const int32 At=(SceneNo-420)/2;
            M.clock=24.f;
            float LookX=3,LookY=-4;
            if(At==0) { P.x=2.21f; P.y=-3.09f; }
            if(At==1)
            {
                LookX=M.map.camp.x; LookY=M.map.camp.y;
                P.x=LookX+.18f; P.y=LookY+(LookY>0 ? -1.37f:1.37f);
            }
            if(At==2)
            {
                P.x=Watch::JoSong::X; P.y=-10.8f; LookX=2.88f; LookY=-15.37f;
                P.song=Watch::JoSong::Asked;
                P.memories=Watch::JoSong::Chair|Watch::JoSong::Radio;
            }
            if(At==3)
            {
                const auto Site=Watch::Reclaim::spot(M.map,Watch::Reclaim::Board);
                P.x=Site.x+1.31f; P.y=Site.y-.97f; LookX=12.48f; LookY=15.31f;
            }
            Yaw=FMath::RadiansToDegrees(FMath::Atan2(LookY-P.y,LookX-P.x));
            Pitch=At==1 ? -19.f:At==0 ? -6.f:At==3 ? 1.4f:-2.f;
            P.yaw=Yaw;
            M.move(0,0,0);
            if(SceneNo%2==1) M.act(0,Watch::Action::Use);
            const Watch::Speaker Who[]={Watch::Speaker::Mira,Watch::Speaker::Ada,Watch::Speaker::Jo,Watch::Speaker::Bram};
            Verify(Watch::dialogue(P,M.day).actor==(SceneNo%2 ? Who[At]:Watch::Speaker::Nobody),
                TEXT("Visitor met the correct speaker"));
        }
        else if(SceneNo>=400) Watch::HouseViews::stage(M,SceneNo-400,Yaw,Pitch);
        else if(SceneNo>=370)
        {
            const int32 Case=SceneNo-370;
            if(Case<6)
            {
                const bool Side=Case==1 || Case==3;
                const bool Wide=Case==4;
                P.x=Side ? 3.41f : Wide ? 5.95f:5.49f;
                P.y=Side ? -1.58f : Wide?-4.4f:-3.12f;
                Yaw=Side ? -58.f : Wide ? 140.f:174.f;
                Pitch=Side ? -37.f : Wide ? -26.f:-41.f;
                M.fox.bell=Case==3 || Case==2;
                M.clock=Case!=1?3.f:11.f;
            }
            else if(Case<10)
            {
                P.x=Case==9 ? 12.03f:12.27f; P.y=Case==9 ? 11.59f:10.90f;
                Yaw=84.f; Pitch=Case==6 ? -11.f:-16.f;
                P.crouch=Case==9?1.f:0.f;
            }
            else
            {
                M.fox.owner=0;
                M.fox.guard=1;
                M.fox.bell=true;
                const auto& Trail=M.map.decor[Case==10?5:3];
                P.x=Trail.x-2.6f;
                P.y=Trail.y+1.04f;
                Yaw=-19.f; Pitch=-29.f;
                P.yaw=0.f;
            }
            if(Case==5 || Case==8)
            {
                M.phase=Watch::Phase::Night;
                M.nightLeft=23;
                M.twilight=1.f;
            }
        }
        else if(SceneNo>=350)
        {
            const int32 Portrait=SceneNo-350;
            M.clock=24.f;
            if(Portrait<4)
            {
                P.x=Portrait==3 ? 3.71f:2.21f; P.y=Portrait==3 ? -2.61f:-3.09f;
                Yaw=FMath::RadiansToDegrees(FMath::Atan2(-4.f-P.y,3.f-P.x));
                Pitch=Portrait==3 ? -13.f:-6.f;
            }
            else if(Portrait<16)
            {
                const int32 Slot=1+(Portrait%4);
                const bool Back=Portrait>=12;
                M.join(Slot);
                auto& Friend=M.players[Slot];
                Friend.x=8.74f; Friend.y=1.44f;
                Friend.yaw=Back ? 18.f : 162.f;
                Friend.rank=3; Friend.charges=20;
                M.gates[1]=120;
                M.relics=7;
                Verify(M.equip(Slot,Slot-1,0),TEXT("Defender in the glow of the gate lamp"));
                P.x=Back ? 6.99f : 7.26f; P.y=1.35f;
                Yaw=3.35f; Pitch=Back?-12.f:-6.3f;
            }
            else if(Portrait<18)
            {
                const float Sign=M.map.camp.y>0 ? 1.f:-1.f;
                P.x=M.map.camp.x+(Portrait==16 ? .28f:-.51f);
                P.y=M.map.camp.y-2.05f*Sign;
                Yaw=FMath::RadiansToDegrees(FMath::Atan2(M.map.camp.y-P.y,M.map.camp.x-P.x));
                Pitch=Portrait==16?-22.f:-17.f;
            }
            else
            {
                const bool Kitchen=Portrait==18;
                P.x=Kitchen ? 2.65f : 12.8f; P.y=Kitchen ? -11.39f:11.04f;
                Yaw=Kitchen ? -85.f:98.5f; Pitch=-4.f;
            }
            // Fit the weapon in daylight before the defender takes night watch.
            M.twilight=Portrait<4 ? .48f*(Portrait%3) : Portrait>=8 && Portrait<=11 ? 1.f:0.f;
            M.phase=M.twilight>.9f ? Watch::Phase::Night : Watch::Phase::Day;
            M.nightLeft=30;
        }
        else if(SceneNo>=330)
        {
            // Staged comparisons complement the full input-driven route.
            // Include the unearned lance, the unlit and primed dials,
            // both sights, open action, dry gun, alternative rounds and menus.
            namespace A=Watch::Answer;
            const int32 Sample=SceneNo-330;
            const bool Earned=Sample!=0 && Sample!=9;
            const int32 Parts=Sample==4 ? 6 : 0;
            M.relics=3;
            P.rank=2;
            P.practice.marks[A::Lightning]=3;
            P.practice.marks[A::Blood]=Earned ? 3 : 2;
            P.practice.ready=Sample==1 || !Earned ? -1 : A::Lightning;
            Verify(M.equip(0,A::Weapon,Parts),TEXT("Rail Lance built with two recovered relics"));
            Verify(A::fitted(M,0,A::Weapon)==Earned,TEXT("Independent fit state"));
            P.noticeTime=0.f;
            P.switching=0.f;
            P.ammo=9;
            if(Sample==5 || Sample==6)
            {
                P.ammo=2;
                P.reload=P.reloadSeconds()*(Sample==5 ? .59f:.25f);
            }
            if(Sample==7) P.magic.energy=3;
            if(Sample==8) P.round=2;
            if(Sample==9 || Sample==10)
            {
                Party.Page=EWatchPage::Bench;
                Party.BenchIndex=A::Weapon;
                Party.Fittings=Parts;
            }
            if(Sample==11)
            {
                Party.Page=EWatchPage::Arts;
                Party.ChosenArt=A::Lightning;
                Party.bReadingArt=true;
            }
        }
        else if(SceneNo>=310)
        {
            // First-person view from Mercy, one constant clock per set.
            // Only the count of relics changes across each row.
            const int32 Shift=(SceneNo-310)/4;
            P.x=5; P.y=0;
            Yaw=-8.2f;
            Pitch=16.5f;
            M.twilight=.5f*Shift;
            M.phase=Shift==2 ? Watch::Phase::Night : Watch::Phase::Day;
            M.relics=(1<<((SceneNo-310)%4))-1;
            M.nightLeft=38;
            for(int32 I=0;I<336;++I)
            {
                const auto Air=Watch::Weather::sample(M.seed,float(I),Region,M.twilight);
                if(Air.Clear>.97f) { M.clock=float(I); break; }
            }
        }
        else if(SceneNo>=280)
        {
            const int32 Shot=(SceneNo-280)%6;
            const bool Night=Shot==5;
            P.x=Shot==0 ? 3.7f : Shot==1 ? 20.f : Shot==2 ? 23.f : Shot==3 ? 5.74f : Shot==4 ? 3.f : 3.4f;
            P.y=Shot==1 ? -4.f : Shot==2 ? 2.43f : Shot==3 ? -5.46f : Shot==4 ? 1.4f : 0.f;
            Yaw=Shot==1 ? 14.f : Shot==2 ? -174.f : Shot==3 ? -6.f : Shot==4 ? 90.f : 0.f;
            Pitch=Shot==0 ? -5.6f : Shot==1 ? 4.f : Shot==2 ? -5.f : Shot==3 ? -10.f : Shot==4 ? -23.f : 3.2f;
            if(Shot>=2) { M.gates[0]=120; M.gates[1]=60; M.gates[2]=120; }
            if(Shot==3) M.bait=1;
            if(Shot==4 && Region)
            {
                M.ripe=false;
                M.grubs=true;
                M.crop=Region-1;
            }
            M.twilight=Night ? 1.f:0.f;
            M.nightLeft=38;
            M.phase=Night ? Watch::Phase::Night : Watch::Phase::Day;
            for(int32 I=0;I<336;++I)
            {
                const auto Air=Watch::Weather::sample(M.seed,float(I),Region,M.twilight);
                if(Air.Clear>.86f) { M.clock=float(I); break; }
            }
        }
        else if(SceneNo>=270)
        {
            const int32 CaseId=SceneNo-270;
            if(CaseId<=1)
            {
                P.x=7.33f; P.y=0; M.gates[1]=CaseId?120:60;
                Pitch=CaseId?-19.96f:-24.3f;
            }
            else if(CaseId==2)
            {
                P.x=.2f; P.y=Watch::Wild::Well.y; Yaw=180; Pitch=-28;
            }
            else if(CaseId==3 || CaseId==7)
            {
                const auto Site=M.map.works[Watch::Reclaim::Pine];
                P.x=Site.x-2.76f; P.y=Site.y; Yaw=0; Pitch=-2;
                P.barrel=1;
            }
            else
            {
                P.x=4.61f; P.y=0; Yaw=0; Pitch=-36;
            }
        }
        else if(SceneNo>=250)
        {
            const int32 School=(SceneNo-250)%Watch::Resonance::Schools;
            const bool Complete=SceneNo>=255 && SceneNo!=260;
            M.relics=7;
            M.choice=1;
            Party.Page=EWatchPage::Arts;
            Party.ChosenArt=Watch::Resonance::atPage(School,Complete?1:0);
            Verify(M.learn(0,Party.ChosenArt),TEXT("Select practiced binding"));
            for(int32 I=0;I<Watch::Resonance::Schools;++I)
                P.practice.marks[I]=Complete || (SceneNo<255 && I==School) ? Watch::SpellPractice::Needed : 1;
            Party.bReadingArt=SceneNo!=260;
        }
        else if(SceneNo>=230)
        {
            const int32 Stage=(SceneNo-230)/4;
            P.x=-5.03f; P.y=9.77f;
            P.yaw=Yaw=90.f; Pitch=-11.f;
            M.ripe=Region==0 || Stage==0;
            M.grubs=!M.ripe;
            Verify(M.canFish(0),TEXT("Approach the casting rail"));
            M.use(0);
            Verify(P.creel.active(),TEXT("Drop line"));
            if(Stage>0)
            {
                const auto Plan=M.fishing(0);
                auto WaitFor=[&](bool Reel)
                {
                    const auto Target=Watch::Creel::window(Plan,0,Reel);
                    const float At=(Target.start+Target.end)*.5f;
                    P.creel.tick(Plan,At);
                    Verify(Watch::Creel::gauge(P.creel,Plan).bite,TEXT("Deep bite or reel inside band"));
                };
                WaitFor(false);
                if(Stage>=2)
                {
                    M.use(0);
                    Verify(P.creel.reeling(),TEXT("Set hook"));
                    WaitFor(true);
                }
                if(Stage>=3)
                {
                    M.use(0);
                    Verify(P.creel.held(),TEXT("Landing"));
                    if(Region==3)
                    {
                        M.ripe=true; M.grubs=false;
                        P.x=1.1f; P.y=3.7f; Yaw=7; Pitch=-32;
                        M.use(0); M.use(0);
                        Verify(!M.ripe && M.grubs && P.creel.held(),TEXT("Turn the sunreed bed"));
                    }
                    else
                    {
                        M.gates[Region]=120;
                        P.x=7.66f; P.y=6.f*(Region-1); Yaw=8.f*(Region-1); Pitch=-22;
                        M.use(0);
                        Verify(M.bait==(1<<Region) && P.creel.code==Watch::Creel::Spent,TEXT("Dressed barricade"));
                    }
                }
            }
            else
            {
                P.creel.cancel();
                P.noticeTime=0.f;
            }
        }
        else if(SceneNo>=190)
        {
            namespace Line=Watch::Wayline;
            const int32 Landscape=SceneNo<198 ? (SceneNo-190)%4 : SceneNo<204 ? 0 :
                SceneNo<208 ? SceneNo-204 : SceneNo==208 ? 1 : (SceneNo-209)%4;
            unsigned From=Seed ? Seed : 1u;
            for(int N=0;N<128 && (Line::nextSeed(From)&3u)!=unsigned(Landscape);++N) ++From;
            M.begin(From,false);
            M.day=3; M.phase=Watch::Phase::Won; M.epilogue=true;
            M.choice=(SceneNo>=201 && SceneNo<=203 ? SceneNo-200 : (Landscape%3)+1);
            M.relics=7; M.mail=Watch::MailRun::Delivered;
            P.charges=23; P.slate.upgrades=15; P.x=1.7f;
            if(SceneNo==208) { M.join(1); M.ready(1); M.restart(0); }
            else M.ready(0);
            Verify(SceneNo==208 ? M.departures()==1 && M.players[0].ready :
                M.wayline && (M.seed&3u)==unsigned(Landscape),TEXT("Route to relief post"));
            M.clock=29.f;
            P.noticeTime=0;
            const float Side=Landscape==2 ? 1.f:-1.f;
            if(SceneNo<198)
            {
                P.x=0.f; P.y=Side*3.f;
                Yaw=Side*(Landscape==0 ? 142.f:137.f);
                Pitch=Landscape==3 ? 18.5f : Landscape==0 ? 16.5f : 13.f;
                if(SceneNo>=194)
                {
                    M.day=3;
                    M.relays=7; M.relayLane=1; M.phase=Watch::Phase::Night;
                    M.nightLeft=28.f; M.twilight=1.f;
                }
            }
            else if(SceneNo<204)
            {
                const bool Cart=SceneNo>=201;
                const int32 Node=Cart ? 0 : SceneNo-198;
                const auto Place=Cart ? Watch::Wild::Well : M.map.relics[Node];
                if(Cart)
                {
                    P.x=Place.x+1.38f; P.y=Place.y-1.74f;
                    Yaw=128.f; Pitch=-19.f;
                }
                else
                {
                    P.x=Place.x; P.y=Place.y+(Place.y>0?-2.05f:2.05f);
                    Yaw=Place.y>0?90.f:-90.f; Pitch=-9.f;
                }
                Watch::Wild::pushOut(M.map,P.x,P.y);
            }
            else if(SceneNo>=204 && SceneNo<208)
            {
                M.day=3; M.relays=7; M.relayLane=1;
                M.phase=Watch::Phase::Won; M.epilogue=true;
            }
            else if(SceneNo>=209 && SceneNo<217)
            {
                M.day=3; M.relays=7; M.relayLane=1;
                Party.Page=EWatchPage::Slate;
                Party.SlatePage=SceneNo<213 ? 3:1;
                Party.SlateEntry=SceneNo<213 ? 12:0;
                for(const auto& Place:M.map.relics) P.slate.visit(Place.x,Place.y,M.map);
                P.slate.visit(P.x,P.y,M.map);
                P.slate.visit(Watch::Wild::Well.x,Watch::Wild::Well.y,M.map);
            }
            else if(SceneNo>=217)
            {
                M.day=2; M.relays=5; M.relayLane=0;
                P.x=13.75f; P.y=0; P.z=.81f;
                Yaw=180.f; Pitch=5.f;
            }
        }
        else if(SceneNo>=170)
        {
            namespace Post=Watch::MailRun;
            const int32 Step=SceneNo==170 ? Post::Offered : SceneNo<=174 ? Post::First :
                SceneNo==175 ? Post::Second : SceneNo==176 ? Post::Pouch : SceneNo==177 ? Post::Return : Post::Delivered;
            M.mail=Step;
            P.talked=1;
            const auto Point=Post::spot(M.seed,Step);
            const float Face=Post::yaw(M.seed,Step);
            const float Origin=Watch::Road::center(Point.x);
            if (Step==Post::Delivered)
            {
                P.x=1.42f; P.y=2.46f; Yaw=-120.f; Pitch=-18.f;
            }
            else if (Step==Post::Offered || Step==Post::Return)
            {
                P.x=30.54f; P.y=-.78f; Yaw=-60.f; Pitch=-16.f;
            }
            else
            {
                P.x=Point.x+2.12f*FMath::Cos(FMath::DegreesToRadians(Face));
                P.y=Point.y+2.12f*FMath::Sin(FMath::DegreesToRadians(Face));
                Yaw=float(FRotator::NormalizeAxis(Face+180.f)); Pitch=-17.f;
            }
            if (SceneNo==179 || SceneNo==180)
            {
                Party.Page=EWatchPage::Slate;
                Party.SlatePage=SceneNo==179 ? 1 : 3;
                Party.SlateEntry=SceneNo==179 ? 0 : 11;
                P.slate.upgrades=15;
                if(SceneNo==179)
                {
                    M.mail=Post::Pouch;
                    P.x=112; P.y=Watch::Road::center(P.x);
                }
            }
            else if(SceneNo==181)
            {
                M.mail=Post::Second;
                P.x=70.f; P.y=Watch::Road::center(P.x);
                Yaw=0; Pitch=-7;
                M.ready(0);
            }
            else if(Step!=Post::Delivered)
                Verify(M.postNearby(0) && FMath::Abs(Origin-P.y)<Watch::Road::width(P.x)+.025f,TEXT("Mail reach"));
        }
        else if(SceneNo>=160)
        {
            const int32 School=SceneNo-160;
            P.x=13; P.hp=58; P.magic.energy=30;
            P.spell=Watch::Resonance::atPage(School,0);
            P.practice.marks[School]=3; P.practice.ready=School;
            M.phase=Watch::Phase::Night; M.twilight=.94f; M.nightLeft=32; M.spawnTimer=8;
            Pitch=-2.f;
            for(int32 I=0;I<2;++I)
            {
                auto& Foe=M.enemies[I];
                Foe.alive=true; Foe.kind=I; Foe.x=22.f+I; Foe.y=I*2.3f;
                Foe.hp=270.f;
            }
        }
        else if(SceneNo>=140)
        {
            const int32 Site=(SceneNo-140)/3, Stage=(SceneNo-140)%3;
            if(Site==4)
            {
                Party.Page=EWatchPage::Guide;
                Party.Codex=6;
            }
            else
            {
                const auto Pos=Watch::Reclaim::spot(M.map,Site);
                const float Sign=Pos.y>0.f?1.f:-1.f;
                const float Range=Site==0?4.7f:Site==3?1.75f:1.54f;
                P.x=Pos.x+(Site==0?-2.f:Site==3?-.73f:.31f);
                P.y=Pos.y-Range*Sign;
                Yaw=FMath::RadiansToDegrees(FMath::Atan2(Pos.y-P.y,Pos.x-P.x));
                Pitch=Site==0?9.f:Site==3?-14.f:-34.f;
                if(Site==3) M.stores.order=Stage;
                else M.stores.stage[Site]=Stage;
            }
        }
        else if(Watch::Roster::Gallery::contains(SceneNo))
        {
            Watch::Roster::Gallery::prepare(M,SceneNo);
            if(Watch::Roster::Gallery::menu(SceneNo)) Party.Page=EWatchPage::Party;
            Pitch=-2.f;
        }
        else if(SceneNo>=126)
        {
            if(SceneNo<=127)
            {
                const float Side=SceneNo==127 ? 1.f : -1.f;
                P.x=-3.7f; P.y=8.1f*Side; P.z=1.73f;
                Yaw=149.f*Side; Pitch=-19.f;
            }
            else
            {
                P.x=SceneNo==128 ? 6.9f : 2.6f;
                P.y=SceneNo==128 ? .56f : -.43f;
                Yaw=SceneNo==128 ? 15.f : 3.f; Pitch=SceneNo==128 ? -6.f : 4.f;
                M.phase=Watch::Phase::Night; M.twilight=1; M.nightLeft=28;
                M.gates[0]=120; M.gates[1]=SceneNo==128 ? 60:120; M.gates[2]=60;
                for(int I=0;I<3;++I)
                {
                    auto& E=M.enemies[I]; E.alive=true; E.kind=I; E.hp=320;
                    E.x=11.5f+I*.6f; E.lane=I; E.y=(I-1)*5.6f; E.yaw=180;
                }
            }
        }
        else if(SceneNo>=110)
        {
            const int Id=SceneNo-110;
            const bool Dark=Id==3 || Id==4 || Id==5 || Id>=11;
            M.twilight=Dark ? 1.f:0.f;
            M.phase=Dark ? Watch::Phase::Night:Watch::Phase::Day;
            M.nightLeft=20;
            if(Id>=9)
            {
                P.x=Id==14 ? 7.7f:4.2f; P.y=0;
                Yaw=180; Pitch=Id==14 ? 5:7;
                M.relics=Id==9 ? 0:Id==10 ? 1:7; M.core=Id==12 ? 11.f:100.f;
                if(Id==13 || Id==14) M.choice=1;
            }
            else if(Id<6 && Id%3<2)
            {
                const bool Kitchen=Id%3==0;
                P.x=Kitchen ? 2.12f:13.41f; P.y=Kitchen ? -9.1f:9.1f;
                Yaw=Kitchen ? -76.f:98.f; Pitch=-3;
            }
            else
            {
                const float S=M.map.camp.y>0 ? 1.f:-1.f;
                P.x=M.map.camp.x; P.y=M.map.camp.y-S*2.24f;
                Yaw=S*90; Pitch=Id==7?-28:-21;
                if(Id>=6) { M.choice=Id-5; M.relics=7; }
                if(!Dark) M.use(0);
            }
        }
        else if(SceneNo>=100)
        {
            static const float Angles[10][5]={
                {9,2.4f,1.8f,179,7},{9,-2.4f,2.35f,146,7},{8,2.8f,4.6f,176,-9},
                {16.1f,-3.4f,3.45f,153,1},{17.3f,3.3f,3.62f,171,-1},
                {24.f,-2.4f,3.7f,162,-4},{5.f,1.f,1.85f,-18,9},
                {7.f,-2.5f,3.1f,22,0},{15.f,2.2f,2.3f,10,4},{29,5.4f,2.86f,171,1}
            };
            const float* View=Angles[SceneNo-100];
            P.x=View[0]; P.y=View[1]; P.z=View[2]-1.65f;
            Yaw=View[3]; Pitch=View[4]; M.twilight=.45f;
        }
        else if(SceneNo>=92)
        {
            const bool Close=SceneNo>=96;
            P.x=Close ? 2.64f:21.5f;
            P.y=Close ? 4.9f:9.3f;
            Yaw=Close ? 89.f:68.f;
            Pitch=Close ? -7.f: -2.f;
            for(int32 I=5;I<308;++I)
            {
                const auto Air=Watch::Weather::sample(M.seed,float(I),Region,0);
                if(Air.Clear>.82f) {M.clock=float(I); break;}
            }
        }
        else if(SceneNo>=90)
        {
            P.x=3.f; P.y=-4.f; P.letters=15; P.memories=15;
            P.slate.upgrades=15; P.talked=M.day;
            P.link=SceneNo==90 ? Watch::FerryLink::Heard : Watch::FerryLink::MendUsed;
            if(SceneNo==90)
            {
                Verify(M.canChooseLink(0),TEXT("Recovered Kit's link"));
                Party.Page=EWatchPage::Link;
            }
            else
            {
                Party.Page=EWatchPage::Slate;
                Party.SlatePage=3; Party.SlateEntry=10;
                M.relics=7; M.choice=2;
            }
        }
        else if(SceneNo>=80)
        {
            Party.Page=EWatchPage::Arts;
            M.relics=7;
            M.choice=1+(SceneNo-80)%3;
            Party.ChosenArt=SceneNo-80;
            Verify(M.learn(0,Party.ChosenArt),TEXT("Advanced binding"));
            const int32 PracticeSchool=Watch::Resonance::spell(Party.ChosenArt).element;
            P.practice.marks[PracticeSchool]=2+SceneNo%2;
            if(SceneNo%2) P.practice.ready=PracticeSchool;
            P.hp=SceneNo==89 ? 9.f:100.f;
        }
        else if(SceneNo>=70)
        {
            if(SceneNo<=71)
            {
                P.x=SceneNo==70 ? 2.2f : 1.32f;
                P.y=SceneNo==70 ? -2.76f : -1.42f;
                Yaw=-57.f; Pitch=SceneNo==70 ? -8.f : -12.f;
            }
            else
            {
                P.x=6; P.y=0;
                const int32 Slot=SceneNo-71;
                M.join(Slot);
                auto& Friend=M.players[Slot];
                Friend.x=P.x+2.25f; Friend.y=-.1f; Friend.yaw=150;
                Friend.rank=4; Friend.charges=80; M.relics=7;
                Verify(M.equip(Slot,Slot-1,0),TEXT("Defender carries gear"));
                Pitch=-10;
            }
        }
        else
        {
            P.x=1.6f; P.y=0.f;
            if(SceneNo<=64)
            {
                M.act(0,Watch::Action::MakeSlate);
                M.act(0,Watch::Action::MakeLog);
                M.act(0,Watch::Action::MakeChart);
                M.act(0,Watch::Action::MakeDetector);
                Verify(P.slate.upgrades==15,TEXT("Slate hardware"));
                P.x=3.f; P.y=-4.f;
                M.use(0); P.slate.visit(P.x,P.y,M.map);
                Verify(P.slate.rumors==1,TEXT("Rumor saved"));
                if(SceneNo<64)
                {
                    Party.Page=EWatchPage::Slate;
                    Party.SlatePage=SceneNo-60;
                    P.memories=15;
                    Party.SlateEntry=0;
                }
                else
                {
                    P.x=M.map.relics[0].x-2.66f; P.y=M.map.relics[0].y;
                    P.noticeTime=0;
                    Verify(P.slate.signal(P.x,P.y,M.map,M.relics)>.2f,TEXT("Relic signal"));
                }
            }
            else if(SceneNo==65)
            {
                P.x=Watch::Wild::Well.x; P.y=Watch::Wild::Well.y;
                M.relics=7; Party.Page=EWatchPage::Well;
            }
            else if(SceneNo==66)
            {
                Party.Page=EWatchPage::Guide; Party.Codex=4;
            }
            else if(SceneNo==67)
            {
                Party.Page=EWatchPage::Bench; Party.BenchIndex=13;
            }
            else
            {
                M.join(1);
                auto& Friend=M.players[1];
                Friend.x=P.x+3.7f; Friend.y=1.24f; Friend.yaw=170;
                Verify(M.equip(1,0,6),TEXT("Teammate's red dot and barrel"));
                M.join(2); M.swap(2);
                M.players[2].x=P.x+3.7f; M.players[2].y=-.3f; M.players[2].yaw=-162;
                Pitch=-9.f;
            }
        }
        P.yaw=Yaw; P.pitch=Pitch;
    }

    void Act(Watch::Match& M)
    {
        constexpr float Dt=1.f/60.f;
        const int32 N=Order[Test];
        auto& P=M.players[0];
        if(Watch::Walkthrough::includes(N)) return Watch::Walkthrough::walk(M,N,Frame);
        if(FWatchTreadStudy::Includes(N)) return Treads.Move(M,Frame);
        if(N>=700 && N<700+Watch::Market::Places)
        {
            M.clock+=Dt;
            if(Frame==51)
            {
                M.use(0);
                Verify((M.marketBook&Watch::Market::Mark(N-700)) && Watch::Market::receipt(P.notice)
                    && !M.hud(0).notice.empty(),TEXT("Counter action awarded once"));
            }
            return;
        }
        if(N>=740 && N<740+Watch::Arsenal::Count)
        {
            M.clock+=Dt;
            auto& Friend=M.players[1];
            if(Frame>=48)
            {
                if(Friend.melee())Friend.cooldown=FMath::Max(0.f,Friend.shotDelay()-(Frame-48)*Dt);
                else Friend.reload=Friend.reloadSeconds()*(1.f-(Frame-48)/60.f);
            }
            return;
        }
        if(N>=760 && N<765)
        {
            M.clock+=Dt;
            if(Frame>=32)
            {
                const float Pace=M.pace(0,Frame<93,false,false,false);
                M.move(0,Pace*Dt,0);
            }
            return;
        }
        if(N>=770 && N<775)
        {
            if(Frame<4)return;
            auto& Peer=M.players[1];
            if(N==773)Peer.yaw=90.f+FMath::SmoothStep(43.f,61.f,float(Frame))*180.f;
            M.pace(1,false,N==770,N==771 || N==772,false);
            if(N==774 && Frame==28) M.act(1,Watch::Action::Jump);
            if(Frame>=19 && Frame<100)
            {
                const float Shift=(N==770 ? 2.25f:2.6f)*Dt;
                if(N==774)
                {
                    const auto& Site=Watch::Market::frame(Watch::Market::Bakery);
                    M.move(1,-Site.c*Shift,-Site.s*Shift);
                    Walk.Jump=FMath::Max(Walk.Jump,double(Peer.z));
                }
                else M.move(1,0,Shift);
            }
            M.tick(Dt);
            return;
        }
        if(N==732)
        {
            M.clock+=Dt;
            const float T=FMath::Clamp((Frame-64)/240.f,0.f,1.f);
            P.reload=Frame>64?P.reloadSeconds()*(1.f-T):0.f;
            return;
        }
        if(N>=630 && N<640)
        {
            const int32 I=N-630;
            constexpr int32 Expected[]={0,0,0,1,2,3,4,1,2,4};
            M.tick(Dt);
            if(Frame==30)
            {
                if(I<7)
                {
                    Verify(M.cast(0,P.yaw,P.pitch) && P.castHit,TEXT("Spell against live foe"));
                    Casts=P.casts;
                    ++MagicHits;
                }
                else
                {
                    Verify(M.fire(0,P.yaw,P.pitch),TEXT("Physical follow-up"));
                    Verify(P.melee()?P.windup>0 && P.combo==0:P.impact==2,TEXT("No contact before windup"));
                    Shots=P.shots;
                    ++GearHits;
                }
            }
            if(Frame==43)
            {
                Verify(P.combo==Expected[I] && M.enemies[0].hp<490.f,TEXT("Primary contact reaction"));
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH REACTION scene=%d result=%d target=%.1f neighbour=%.1f"),
                    N,P.combo,M.enemies[0].hp,M.enemies[1].hp);
            }
            return;
        }
        if(N>=600 && N<606)
        {
            const int32 Lane=N==605?1:N%3;
            if(N==605)
            {
                // Deliberately skip intermediate states, as a guest could.
                M.clock+=Dt;
                if(Frame==26) M.gates[Lane]=0;
            }
            else
            {
                M.tick(Dt);
                if(Frame==43) M.enemies[0].attack=4.5f;
            }
            if(Frame==42) Verify(M.gates[Lane]==(N==600 ? 88 : N==601 ? 48:0),TEXT("Gate damage before motion"));
            return;
        }
        if(N>=560 && N<575)
        {
            M.tick(Dt);
            if(Frame==20)
            {
                Verify(M.cast(0,P.yaw,P.pitch),TEXT("Cast from the stamped cuff"));
                Casts=P.casts;
                const int32 Family=Watch::Resonance::spell(P.spell).element;
                Verify(Family ? P.castHit : P.magic.ward>0,TEXT("Cast effect during cuff study"));
                // This daylight fixture fixes training at the authored
                // mark count, allowing comparisons at identical poses.
                Verify(P.practice.marks[Family]==(N<570 ? 3:FMath::Min(N-570,3)),TEXT("Unchanged training"));
            }
            return;
        }
        if(N>=500) { M.clock+=Dt; return; }
        if(N>=480)
        {
            const int32 View=(N-480)/3,Kind=N%3;
            // Only the escaping keeper leaves the arc before the damage step.
            if(View==3 && Frame>=15 && Frame<24) M.move(1,-.114f,0);
            M.tick(Dt);
            if(Frame==41)
            {
                const auto& Victim=M.players[View==2?0:1];
                const int32 Amount=Kind==0 ? 10:Kind==1 ? 15:32;
                Verify(Victim.hp==(View<3?100.f-Amount:100.f),TEXT("Strike or successful evasion at reach"));
                if(View==4) Verify(M.gates[1]==120-Amount,TEXT("Impact stopped against gate"));
            }
            return;
        }
        if(N>=430 && N<460)
        {
            M.tick(Dt);
            if(N<436 && Frame==35)
            {
                Verify(M.fire(0,P.yaw,P.pitch) && P.windup>0 && !P.impact,TEXT("No early blade contact"));
                Shots=P.shots;
            }
            if(Frame==45)
            {
                if(N<434) Verify(P.impact==2 && P.bladeTarget==19 && M.enemies[19].hp<400,TEXT("Offset blade hit"));
                else if(N<436) Verify(P.impact==1 && P.bladeTarget<0 && P.aimDistance<1.62f &&
                    M.gates[1]==(N==434?60:120),TEXT("Solid threshold, no friendly damage"));
                else Verify(M.gates[1]<(N==436?60:120),TEXT("Invader catches the rail"));
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH HEWN %d impact=%d actor=%d range=%.3f gate=%d"),
                    N,P.impact,P.bladeTarget,P.aimDistance,M.gates[1]);
            }
            return;
        }
        if(N>=420 && N<430) { M.tick(Dt); return; }
        if(N>=280) { M.clock+=Dt; return; }
        if(N>=270)
        {
            M.tick(Dt);
            if(N==277 && Frame<29) M.move(0,.076f,0);
            if(N==277 && Frame>=63 && Frame<88) M.move(0,-.076f,0);
            if(Frame==43)
            {
                Verify(M.fire(0,P.yaw,P.pitch) && P.impact==1 && P.aimDistance<4,TEXT("Stopped at the solid surface"));
                Shots=P.shots;
                const FVector D=FRotator(P.pitch,P.yaw,0).Vector();
                const auto Hit=Watch::Collision::sweep(M,P.x,P.y,P.eyeZ(),D.X*5.f,D.Y*5.f,D.Z*5.f);
                using Mat=Watch::Collision::Material;
                const Mat Expect[]={Mat::Wood,Mat::Metal,Mat::Stone,Mat::Wood,Mat::Ground,Mat::Ice,Mat::Sand,Mat::Wood};
                Verify(Hit.material==Expect[N-270] && FMath::Abs(Hit.fraction*5.f-P.aimDistance)<.001f,TEXT("Surface and range"));
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH SURFACE HIT scene=%d depth=%.3f material=%d"),N,P.aimDistance,int32(Hit.material));
            }
            return;
        }
        if(N>=190)
        {
            M.clock+=Dt;
            if(N>=198 && N<204 && Frame==43) M.use(0);
            return;
        }
        if(N>=170)
        {
            if((N<=177 && Frame==34)) M.use(0);
            M.tick(Dt);
            return;
        }
        if(N>=160)
        {
            M.tick(Dt);
            if(Frame==32)
            {
                Verify(M.fire(0,P.yaw,P.pitch) && P.impact==2 && P.practice.ready<0,TEXT("Gift discharge"));
                Shots=P.shots;
            }
            return;
        }
        if(N<8 || N>=100) { M.clock+=Dt; return; }
        M.tick(Dt);
        if(N>=10 && N<20)
        {
            const int32 Id=N-10;
            const auto& Art=Watch::Resonance::spell(Id);
            if(Frame==20)
            {
                const int Before=P.magic.energy;
                Verify(M.cast(0,P.yaw,P.pitch),TEXT("cast committed"));
                Verify(P.lastSpell==Id && ++Casts==P.casts && P.magic.energy==Before-Art.cost,TEXT("cast receipt"));
                Verify(P.magic.cooldown>0.f && !M.cast(0,P.yaw,P.pitch),TEXT("shared cooldown"));
                if(!Art.element)
                    Verify(P.magic.ward>=Art.ward-.01f,TEXT("ward duration"));
                else
                {
                    const auto& E=M.enemies[0];
                    Verify(P.castHit && E.hp<400.f,TEXT("spell contact"));
                    if(Art.element==1) Verify(E.burn>0,TEXT("fire"));
                    if(Art.element==2) Verify(E.chill>0,TEXT("ice"));
                    if(Art.element==3) Verify(M.enemies[1].hp<400,TEXT("lightning chain"));
                    if(Art.element==4) Verify(P.hp>56 && (Id==9 ? M.players[1].hp>54 : M.players[1].hp==54),TEXT("blood transfer"));
                    ++MagicHits;
                }
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH GALLERY spell=%d energy=%d cooldown=%.2f target=%.1f link=%.1f caster=%.1f ally=%.1f ward=%.2f"),
                    Id,P.magic.energy,P.magic.cooldown,M.enemies[0].hp,M.enemies[1].hp,P.hp,M.players[1].hp,P.magic.ward);
            }
        }
        else if(N>=20 && N<36)
        {
            if(Frame==40)
            {
                Verify(M.fire(0,P.yaw,P.pitch),TEXT("weapon activation"));
                Verify(P.shots==++Shots && (P.melee() ? P.windup>0 : P.ammo==P.capacity()-1),TEXT("magazine and windup"));
                if(P.melee()) Verify(M.enemies[0].hp==400,TEXT("early melee"));
            }
            if(P.melee() && Frame==47)
                Verify(P.windup>0 && M.enemies[0].hp==400,TEXT("Melee waits for the edge"));
            if(P.melee() && Frame==48)
                Verify(P.windup==0 && P.impact==2 && P.bladeTarget==0 && M.enemies[0].hp<400,
                    TEXT("First physical contact at 130 ms"));
            if(Frame==54)
            {
                Verify(P.impact==2 && M.enemies[0].hp<400.f,TEXT("weapon hit"));
                ++GearHits;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH GALLERY weapon=%d hit=%d base=%.1f applied=%.1f element=%d ranged=%d"),
                    P.weapon,P.impact,P.shotDamage(),400-M.enemies[0].hp,P.lastRound,int32(!P.melee()));
                if(!P.melee()) M.reload(0);
            }
            if(Frame==73 && !P.melee()) Verify(P.reload>0.f,TEXT("weapon reload"));
        }
    }

    void Photograph(const Watch::Match& M)
    {
        const int32 N=Order[Test];
        int32 Limit=35;
        if(N<8)
        {
            Limit=100;
            if(Frame==95) Save(N<4 ? TEXT("Land") : TEXT("Night"));
        }
        else if(N>=10 && N<20)
        {
            Limit=86;
            if(Frame==29) Save(TEXT("A-Hand"));
            if(Frame==39) Save(TEXT("B-Impact"));
            if(bExtended && Frame==31) Save(TEXT("A-Release"));
            if(bExtended && Frame==48) Save(TEXT("C-Afterglow"));
        }
        else if(N>=20 && N<36)
        {
            const auto& P=M.players[0];
            const bool bTrack=P.melee() && Set.Equals(TEXT("Edges"),ESearchCase::IgnoreCase);
            Limit=P.melee() ? (bTrack ? 55+FMath::CeilToInt(P.shotDelay()*60):81) :
                                 63+FMath::RoundToInt(P.reloadSeconds()*60);
            if(bTrack && Frame>=35 && Frame<Limit-2 && Frame!=50)
                Save(*FString::Printf(TEXT("Swing%03d"),Frame-35));
            if(bTrack && Frame==Limit-2)
                Verify(P.shots==Shots && !P.windup && P.cooldown<=0.f && !P.reload,TEXT("Single strike fully recovers"));
            if(Frame==19) Save(TEXT("A-Ready"));
            if(Frame==39 && !P.melee()) Save(TEXT("B-Aim"));
            if(Frame==(P.melee()?50:41)) Save(TEXT("C-Strike"));
            if(N==25 && Set.Equals(TEXT("Cylinder"),ESearchCase::IgnoreCase))
            {
                for(int32 Percent:{10,19,24,26,32,44,48,52,55,60,63,68,76,88,97})
                    if(Frame==54+FMath::RoundToInt(P.reloadSeconds()*Percent*.6f))
                        Save(*FString::Printf(TEXT("Load%02d"),Percent));
            }
            else if(!P.melee() && Frame==54+FMath::RoundToInt(P.reloadSeconds()*35)) Save(TEXT("D-Load"));
            if(bExtended && !P.melee() && Frame==54+FMath::RoundToInt(P.reloadSeconds()*15)) Save(TEXT("C-Unseat"));
            if(bExtended && !P.melee() && Frame==54+FMath::RoundToInt(P.reloadSeconds()*44)) Save(TEXT("E-Rack"));
            if(!P.melee() && Frame==Limit-2) Verify(P.ammo==P.capacity() && P.reload<=0,TEXT("restored magazine"));
        }
        else if(Watch::Walkthrough::includes(N))
        {
            const bool AtHatch=N<Watch::Walkthrough::Door;
            Limit=AtHatch ? 83:172;
            Verify(Watch::Walkthrough::passed(M,N,Frame),TEXT("Walk to counter and out through door"));
            if(Frame==23 && (AtHatch || N>=Watch::Walkthrough::WeatherDoor)) Save(TEXT("Approach"));
            if(AtHatch && Frame==76) Save(TEXT("Serve"));
            if(!AtHatch && Frame==54) Save(TEXT("Enter"));
            if(!AtHatch && Frame==94) Save(TEXT("Bench"));
        }
        else if(FWatchTreadStudy::Includes(N))
        {
            Limit=4*Treads.Rate;
            if(Frame==2*Treads.Rate)Save(TEXT("Stride"));
        }
        else if(N>=700 && N<700+Watch::Market::Places)
        {
            Limit=64;
            if(Frame==44)Save(TEXT("Desk"));
            if(Frame==60)Save(TEXT("Receipt"));
        }
        else if(N>=740 && N<740+Watch::Arsenal::Count)
        {
            Limit=101;
            if(Frame==45)Save(TEXT("Hold"));
            if(Frame==56)Save(TEXT("Start"));
            if(!M.players[1].melee() && Frame==75)Save(TEXT("Tray"));
            if(!M.players[1].melee() && Frame==90)Save(TEXT("Return"));
        }
        else if(N>=760 && N<765)
        {
            Limit=122;
            if(Frame>57 && Frame<=93 && (Frame-58)%5==0)
                Save(*FString::Printf(TEXT("Carry%03d"),Frame));
            if(Frame==118) Save(TEXT("Walk"));
        }
        else if(N>=770 && N<775)
        {
            Limit=139;
            if(Frame==22 || Frame==38 || Frame==54 || Frame==71 || Frame==85 || Frame==99 || Frame==133)
                Save(*FString::Printf(TEXT("Step%03d"),Frame));
            if(Frame==134)
            {
                const auto& Peer=M.players[1];
                if(N==774)Verify(Walk.Jump>.1 && Peer.z==0 && Peer.floorZ>.28f,TEXT("Landed on shop floor"));
                else Verify(Peer.y>1.4f && (N!=770 || Peer.crouch>.9f),TEXT("Keeper crossed lane"));
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH GAIT case=%d travel=%.2f,%.2f lift=%.2f,%.2f planted=%d,%d maxDriftCm=%.2f,%.2f jump=%.2f"),
                    N,Walk.Distance[0],Walk.Distance[1],Walk.MaxZ[0]-Walk.MinZ[0],Walk.MaxZ[1]-Walk.MinZ[1],
                    Walk.Pinned[0],Walk.Pinned[1],Walk.PlantError[0],Walk.PlantError[1],Walk.Jump);
            }
        }
        else if(N==732)
        {
            Limit=309;
            if(Frame>64 && (Frame%10==4 || (Frame>=223 && Frame<=238)))
                Save(*FString::Printf(TEXT("Seat-%03d"),Frame-64));
        }
        else if(N>=680 && N<696)
        {
            const int32 Warm=N==680 ? 140:0;
            Limit=Warm+(N<684 ? 103:46);
            if(Frame==Warm+37) Save(TEXT("Street"));
            if(N<684 && Frame==Warm+65) Save(TEXT("Spin"));
            if(N<684 && Frame==Warm+95) Save(TEXT("Gust"));
        }
        else if(N>=670 && N<675)
        {
            Limit=44;
            if(Frame==38) Save(TEXT("Lesson"));
        }
        else if(N>=650 && N<663)
        {
            Limit=64;
            if(Frame==59)
            {
                const auto& Keeper=M.players[0];
                Verify(Keeper.weapon==0 && Keeper.ammo==N-650,TEXT("Stable count before plate capture"));
                Save(TEXT("Plate"));
            }
        }
        else if(N>=640 && N<649)
        {
            Limit=26;
            if(Frame==21) Save(TEXT("Trial"));
        }
        else if(N>=630)
        {
            const int32 Contact=N==637 ? 38 : N>=638 ? 30 : N==632 || N==635 || N==636 ? 38:41;
            Limit=73;
            if(Frame==Contact+1) Save(TEXT("A-Impact"));
            if(Frame==Contact+5) Save(TEXT("B-Open"));
            if(Frame==Contact+12) Save(TEXT("C-Trail"));
            if(Frame==Contact+25) Save(TEXT("D-Fall"));
        }
        else if(N>=610)
        {
            Limit=76;
            if(Frame==70) Save(TEXT("Arrival"));
        }
        else if(N>=600)
        {
            Limit=167;
            if(Frame==18) Save(TEXT("A-Standing"));
            if(Frame==29) Save(TEXT("B-Hit"));
            if(Frame==38) Save(TEXT("C-Throw"));
            if(Frame==47) Save(TEXT("D-Drop"));
            if(Frame==60) Save(TEXT("E-Landing"));
            if(Frame==92) Save(TEXT("F-Settle"));
            if(Frame==137) Save(TEXT("G-Sink"));
            if(Frame==157) Save(TEXT("H-Road"));
        }
        else if(N>=580)
        {
            Limit=64;
            if(Frame==59) Save(TEXT("Lens"));
        }
        else if(N>=560)
        {
            Limit=62;
            if(Frame==31) Save(TEXT("Seal"));
            if(Frame==35) Save(TEXT("Turn"));
            if(Frame==42) Save(TEXT("Close"));
        }
        else if(N>=550)
        {
            Limit=102;
            if(Frame==95) Save(TEXT("Ticket"));
        }
        else if(N>=520)
        {
            Limit=18;
            if(Frame==15) Save(TEXT("Draft"));
        }
        else if(N>=500)
        {
            Limit=72;
            if(Frame==65) Save(TEXT("Advice"));
        }
        else if(N>=480)
        {
            Limit=58;
            if(Frame==18) Save(TEXT("Draw"));
            if(Frame==25) Save(TEXT("Wind"));
            if(Frame==27) Save(TEXT("Connect"));
            if(Frame==31) Save(TEXT("Fade"));
            if(Frame==44) Save(TEXT("Recover"));
        }
        else if(N>=460)
        {
            Limit=150;
            if(Frame==32) Save(TEXT("Three"));
            if(Frame==145) Save(TEXT("Five"));
        }
        else if(N>=430)
        {
            Limit=70;
            const int Step=Frame-(N<436?43:26);
            if(Step==-7) Save(TEXT("A-Drawing"));
            if(Step==1) Save(TEXT("B-Edge"));
            if(Step==4) Save(TEXT("C-Splinters"));
            if(Step==13) Save(TEXT("D-Recovery"));
        }
        else if(N>=420)
        {
            Limit=135;
            if(Frame==67) Save(TEXT("AtWork"));
            if(Frame==130) Save(TEXT("Look"));
        }
        else if(N>=400)
        {
            Limit=100;
            if(Frame==95) Save(TEXT("Homes"));
        }
        else if(N>=370)
        {
            Limit=158;
            if(Frame==153) Save(N<376?TEXT("Pip"):N<380?TEXT("Bram"):TEXT("Scent"));
        }
        else if(N>=350)
        {
            Limit=88;
            if(Frame==83) Save(N<354?TEXT("Mira"):N<358?TEXT("Watch"):N<362?TEXT("Lamp"):
                N<366?TEXT("Pack"):N<368?TEXT("Ada"):N==368?TEXT("Jo"):TEXT("Bram"));
        }
        else if(N>=330)
        {
            static const TCHAR* const Label[]={TEXT("Unwound"),TEXT("Idle"),TEXT("Charged"),
                TEXT("Sight"),TEXT("Dot"),TEXT("Mag"),TEXT("Lever"),TEXT("Dry"),
                TEXT("Ice"),TEXT("Plan"),TEXT("Earned"),TEXT("Recollection")};
            Limit=90;
            if(Frame==85) Save(Label[N-330]);
        }
        else if(N>=310)
        {
            Limit=92;
            if(Frame==87) Save(N<314 ? TEXT("Light") : N<318 ? TEXT("Haze") : TEXT("Dark"));
        }
        else if(N>=280)
        {
            static const TCHAR* const Label[]={TEXT("Square"),TEXT("Outside"),TEXT("Return"),
                TEXT("Sill"),TEXT("Bed"),TEXT("Twilight")};
            Limit=88;
            if(Frame==83) Save(Label[(N-280)%6]);
        }
        else if(N>=270)
        {
            Limit=N==277?107:67;
            if(Frame==40) Save(TEXT("A-Before"));
            if(Frame==47) Save(TEXT("B-Contact"));
            if(Frame==54) Save(TEXT("C-Scatter"));
            if(Frame==101) Save(TEXT("D-Recover"));
        }
        else if(N>=250)
        {
            Limit=35;
            if(Frame==31) Save(N<255 ? TEXT("Memory") : N<260 ? TEXT("Coda") : TEXT("Sealed"));
        }
        else if(N>=230)
        {
            Limit=64;
            if(Frame==60) Save(N<234 ? TEXT("Bank") : N<238 ? TEXT("Bite") : N<242 ? TEXT("Reel") : N<245 ? TEXT("Bait") : TEXT("Bed"));
        }
        else if(N>=190)
        {
            Limit=80;
            if(Frame==37 && N>=198 && N<204) Save(TEXT("A-Before"));
            if(Frame==74)
            {
                if (N>=198 && N<204)
                {
                    Verify(N<201 ? M.relayLane==N-198 : M.wagon,TEXT("Relay or shipment activation"));
                    Save(TEXT("B-After"));
                }
                else Save(N<194 ? TEXT("Landmark") : N<198 ? TEXT("AfterDark") :
                    N<208 ? TEXT("Answer") : N==208 ? TEXT("Votes") : N<213 ? TEXT("Journal") :
                    N<217 ? TEXT("Chart") : TEXT("Approach"));
            }
        }
        else if(N>=170)
        {
            Limit=66;
            if(Frame==29) Save(N==179 ? TEXT("Chart") : N==180 ? TEXT("Log") : N==181 ? TEXT("Recall") : TEXT("Mail"));
            if(N<=177 && Frame==55)
            {
                Verify(!M.hud(0).notice.empty(),TEXT("Mail text"));
                Save(TEXT("Read"));
            }
        }
        else if(N>=160)
        {
            Limit=74;
            if(Frame==27) Save(TEXT("A-Primed"));
            if(Frame==39) Save(TEXT("B-Transfer"));
            if(Frame==48) Save(TEXT("C-Contact"));
            if(Frame==70) Save(TEXT("D-Spent"));
        }
        else if(N>=126 && N<=129)
        {
            Limit=86;
            if(Frame==80) Save(N>=128 ? TEXT("GateLamp") : N==126 ? TEXT("Shelter") : TEXT("Skiff"));
        }
        else if(N>=140)
        {
            Limit=N==142?148:58;
            if((N==141 || N==144 || N==145) && Frame==8) Save(TEXT("Chips"));
            if(N==142 && (Frame==15 || Frame==34 || Frame==50 || Frame==62 || Frame==96))
                Save(*FString::Printf(TEXT("Fall%03d"),Frame));
            if((N==147 || N==148) && Frame==12) Save(TEXT("Hinge"));
            if(Frame==Limit-5) Save(N==152 ? TEXT("Guide"):N>=149 ? TEXT("Board"):
                N>=146 ? TEXT("Coffer"):N>=143 ? TEXT("Iron"):TEXT("Pine"));
        }
        else if(Watch::Roster::Gallery::contains(N))
        {
            Limit=96;
            if(Frame==Limit-5)
            {
                const auto Team=Watch::Roster::read(M,0,M.players[0].yaw,Watch::Roster::Gallery::sight(N));
                Verify(Team.total==(N==Watch::Roster::Gallery::First ? 2:10),TEXT("active posts"));
                Verify(Team.shown>0 && (!Watch::Roster::Gallery::sight(N) || Team.shown==1),TEXT("roster priority"));
                Save(Watch::Roster::Gallery::caption(N));
            }
        }
        else if(N>=80)
        {
            Limit=N>=92 ? 58:35;
            if(Frame==Limit-5) Save(N>=119?TEXT("Signal"):N>=110?TEXT("Trades"):
                N>=92?TEXT("Village"):N>=90?TEXT("Red-Coat"):TEXT("School"));
        }
        else if(N>=70)
        {
            Limit=70;
            if(Frame==58) Save(N<72?TEXT("Mira"):TEXT("Watcher"));
        }
        else if(Frame==31) Save(N<44?TEXT("A-Site"):N<48?TEXT("B-Pickup"):N<52?TEXT("C-Record"):TEXT("Field"));
        if(++Frame>=Limit) { ++Test; Frame=0; }
    }
};

void AWatchController::StageGallery(AWatchPawn* Body)
{
    if(!VisualPass) VisualPass=MakeShared<FWatchVisualPass>();
    auto& Run=*VisualPass;
    if(Run.bDone) return;
    ++Run.Total;
    auto* Party=GetGameInstance<UWatchParty>();
    if(!Party || !IsValid(Scene) || Run.Total>20000)
    {
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH GALLERY FAIL no scene or timeout"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(!Bench.players[0].active) Bench.join(0);
    LastStage=20;
    if(Run.bScore && Run.ScoreState==0)
    {
        Run.ScoreState=Run.Score.Update(this);
        if(Run.ScoreState<0) Run.bFail=true;
    }
    if(!Run.bFail && Run.bFilm)
    {
        constexpr float Dt=1.f/60.f;
        Party->Page=EWatchPage::Play;
        if(auto* HUD=GetHUD()) HUD->bShowHUD=false;
        Body->Gun->SetVisibility(false,true);
        if(Run.Film.Step(Bench,Slot,Dt,LookYaw,LookPitch))
        {
            SetControlRotation(FRotator(LookPitch,LookYaw,0));
            ShowWorld(Body,Bench,Dt);
            Run.Film.Capture();
            return;
        }
        Run.bFilm=false;
        if(auto* HUD=GetHUD()) HUD->bShowHUD=true;
    }
    if(!Run.bFail && Run.bGallery && Run.Test<Run.Order.Num())
    {
        if(FScreenshotRequest::IsScreenshotRequested()) return;
        const int32 Id=Run.Order[Run.Test];
        if(!Run.Frame)
        {
            Run.Prepare(Bench,*Party,Id,LookYaw,LookPitch);
            if(Id>=610)
                if(auto* Screen=Cast<AWatchHUD>(GetHUD())) Screen->FirstBattle=-1.f;
            Rifle=FRifleMotion{};
            CoverPose={};
            SetControlRotation(FRotator(LookPitch,LookYaw,0));
        }
        Run.Act(Bench);
        const bool bRoster=Watch::Roster::Gallery::contains(Id);
        bSight=(Id>=20 && Id<32 && Run.Frame>=21 && Run.Frame<=42) || Watch::Roster::Gallery::sight(Id) ||
            Id==333 || Id==334 || Id==551 || Id==552 || (Id>=580 && Id<599 && Id!=593 && Id!=595) ||
            (Id>=650 && Id<663);
        const bool bInspect=(Id>=230 && Id<310) || (Id>=330 && Id<350) || (Id>=430 && Id<436) ||
            (Id>=500 && Id<600) || Id>=610;
        const bool Show=Party->Page==EWatchPage::Play && Bench.players[0].armed() && (Id<100 || bRoster || (Id>=160 && Id<190) || (Id>=198 && Id<204) || bInspect);
        if(auto* HUD=GetHUD()) HUD->bShowHUD=Id<100 || (Id>=110 && Id<119) || bRoster || Id==152 || (Id>=160 && Id<190) || (Id>=198 && Id<217) || (bInspect && Id<740);
        if(Body->Gun->IsVisible()!=Show) Body->Gun->SetVisibility(Show,true);
        const bool Treading=FWatchTreadStudy::Includes(Id);
        Watch::HunterStudy::FSample Probe;
        Watch::Foley::Frame Audio;
        Probe.Audio=&Audio;
        {
            TGuardValue<Watch::HunterStudy::FSample*> Guard(Watch::HunterStudy::Capture,Treading ? &Probe:nullptr);
            ShowWorld(Body,Bench,Treading ? 1.f/Run.Treads.Rate : 1.f/60.f);
        }
        // Boot cost varies with a cold shader cache. Do not spend the
        // first weapon's draw and sight frames behind the travel curtain.
        if(((Id>=20 && Id<36) || Id>=700) && Run.Frame==1 && (!Scene->TerrainReady() || Scene->TerrainFade()>0.f))return;
        // A-Ready must show the settled grip. Draw timing depends on
        // the weapon, and a warm shader cache can expose a mid-draw pose.
        if(Id>=20 && Id<36 && Run.Frame==1 && Rifle.DrawPhase<.999f)return;
        if(Treading && Run.Frame>0)
            Run.Verify(Run.Treads.Record(Run.Frame,Probe,Run.Out),TEXT("Rendered sole and mixed footstep"));
        if(Id>=760 && Id<765)
        {
            if(Run.Frame==74)
                Run.Verify(Rifle.Run>.9f && Bench.players[0].sprinting,TEXT("Full sprint carry"));
            if(Run.Frame==118)
                Run.Verify(Rifle.Run<.01f && !Bench.players[0].sprinting,TEXT("Walk after release"));
        }
        if(Id>=770 && Id<775 && Run.Frame>=22 && Run.Frame<100)
        {
            auto* Mesh=Scene->ActorsOnStage.IsValidIndex(1)?Scene->ActorsOnStage[1].Get():nullptr;
            Run.Verify(Mesh && Mesh->IsVisible(),TEXT("Loaded teammate skin"));
            if(!Mesh)return;
            auto& Check=Run.Walk;
            for(int32 Side=0;Side<2;++Side)
            {
                const auto Foot=Mesh->GetBoneLocationByName(Side?TEXT("FootR"):TEXT("FootL"),EBoneSpaces::WorldSpace);
                const auto& Plant=Scene->Performances[1].Steps[Side];
                const double Step=FVector::Dist2D(Check.Last[Side],Foot);
                Check.MaxZ[Side]=FMath::Max(Check.MaxZ[Side],Foot.Z);
                Check.MinZ[Side]=FMath::Min(Check.MinZ[Side],Foot.Z);
                if(Run.Frame>22) Check.Distance[Side]+=Step;
                if(Plant.bPlanted && Check.bHeld[Side])
                {
                    ++Check.Pinned[Side];
                    Check.PlantError[Side]=FMath::Max(Check.PlantError[Side],Step);
                }
                Check.bHeld[Side]=Plant.bPlanted;
                Check.Last[Side]=Foot;
            }
        }
        if(Id>=610 && Id<620 && Run.Frame==70)
            Run.Verify(Body->Gun->IsVisible()==(Id!=610),TEXT("Arrival follows the crate handoff"));
        if(Id>=600 && Id<=605)
        {
            const auto& Hit=Scene->GateResponse[Id==605?1:Id%3];
            if(Run.Frame==32)
            {
                Run.Verify(Hit.debris()==(Id!=600),TEXT("Only lost gate pieces are released"));
                Run.Verify(Hit.recoil()==(Id<=601),TEXT("Surviving barricades absorb impact"));
            }
            if(Run.Frame==157)
                Run.Verify(!Hit.debris() && !Hit.recoil(),TEXT("Road is clear after the fall"));
        }
        if(Id==277 && (Run.Frame==40 || Run.Frame==102))
        {
            const bool AtTree=Run.Frame==40;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH STOCK at tree=%d pull=%.3f"),int32(AtTree),CoverPose.pull);
            Run.Verify(AtTree?CoverPose.pull>.66f:CoverPose.pull<.08f,TEXT("Draw stock in and release on leaving cover"));
        }
        Run.Photograph(Bench);
        return;
    }
    if(!Run.bFail && ((Run.bScore && Run.ScoreState==0) || FScreenshotRequest::IsScreenshotRequested())) return;
    for(const auto& File:Run.Files) Run.Verify(IFileManager::Get().FileSize(*File)>1000,TEXT("missing rendered frame"));
    Scene->ReportMaterials();
    if(!Run.bFail)
    {
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GALLERY PASS seed=%u cases=%d frames=%d screenshots=%d casts=%d spell_hits=%d weapons=%d letters=%d score=%d"),
            Run.Seed,Run.Test,Run.Total,Run.Files.Num(),Run.Casts,Run.MagicHits,Run.GearHits,Run.Letters,Run.ScoreState);
    }
    else { UE_LOG(LogTemp,Error,TEXT("LASTWATCH GALLERY FAIL")); }
    Run.bDone=true;
    FPlatformMisc::RequestExit(false);
}
#endif
