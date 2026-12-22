#include "WatchAnswerStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "FerryMemories.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchAnswerStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchAnswerStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchGardenStudy")) && !FParse::Param(Args,TEXT("WatchPracticeStudy")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchAnswerStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if(bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Game=Controller.ViewMatch();
    if(!Party || !Game) return;
    const auto& P=Game->players[0];
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Step=EStep;
    using Phase=Watch::Phase;
    namespace Coil=Watch::Answer;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH ANSWER failed stage %d frame %d leg %d: %s | page %d xy %.2f %.2f time %.2f day %d health %.1f relics %d rank %d spell %d blood %d arc %d ready %d light %d gun %d notice %d"),
            int32(Stage),Frames,Waypoint,Why,int32(Party->Page),P.x,P.y,Game->clock,Game->day,P.hp,Game->relics,
            P.rank,P.spell,P.practice.marks[4],P.practice.marks[3],P.practice.ready,P.magic.energy,P.weapon,P.notice);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Step Next)
    {
        Stage=Next;
        Frames=Settled=0;
        Elapsed=0;
    };
    const auto Photo=[&](const TCHAR* Name)
    {
        Require(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Pending screenshot"));
        if(bDone) return;
        Captures.Add(Directory / (FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    TArray<FKey,TInlineAllocator<5>> Buttons;
    const auto Raw=[&](const FKey& Button){Buttons.AddUnique(Button);};
    const auto Hold=[&](Key K){Raw(Party->Keys[K]);};
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Look=[&](const FRotator& Desired)
    {
        const FRotator Now=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-Now.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-Now.Pitch));
        const auto Mouse=[&](const FKey& Axis,float Offset)
        {
            if(FMath::Abs(Offset)<.022f) return;
            const float Scale=(Controller.Aiming() ? .064f : .115f)*Party->LookScale();
            const float Amount=FMath::Clamp(.8f*Offset/Scale,-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Mouse(EKeys::MouseX,DX);
        Mouse(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.09f && FMath::Abs(DY)<.09f;
    };

    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed<(Stage==Step::Train?55.f:28.f),TEXT("Input stage deadline"));
    Require(Game->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("One offline keeper"));
    if(Stage>Step::Town && !(Stage==Step::Walk && Frames<=10))
    {
        Require(Game->seed==Seed && Seed && P.armed() && !P.quest && Game->core>0 && P.hp>0,
            TEXT("Keep the seeded watch alive"));
        if(Stage>=Step::Mounted && !(Stage==Step::Mounted && Frames<5))
            Require(Coil::fitted(*Game,0,P.weapon),TEXT("Keep the earned rifle in hand"));
    }
    if(bDone) return;
    // A real trip along the central lane, staying clear of the carriage,
    // letting the game place each relic according to the chosen seed.
    struct FLeg {float X,Y; int32 Task;};
    const auto& Book=Game->map.relics[0];
    const auto& Gauge=Game->map.relics[1];
    const float Side=Book.y<0 ? -1.f:1.f;
    const FLeg Path[]={
        {2.8f,0,0},{2.8f,-3.03f,1},{2.8f,0,0},{5.1f,0,0},{5.1f,Side*5.f,0},
        {Book.x,Side*6.4f,2},{5.1f,Side*5.f,0},{5.1f,0,0},{Gauge.x,0,0},
        {Gauge.x,Gauge.y<0?-1.66f:1.66f,3},{Gauge.x,0,0},{13.7f,0,0}
    };
    const auto Bind=[&](int32 Spell)
    {
        if(Frames==2) Hold(Key::Arts);
        if(Frames==7)
        {
            Require(Party->Page==Page::Arts && !Party->bReadingArt,TEXT("Open spellbook"));
            Raw(Spell==8 ? EKeys::Five:EKeys::Four);
        }
        if(Frames==12)
        {
            Require(Party->ChosenArt==Spell,TEXT("Select first spell of school"));
            Raw(EKeys::Enter);
        }
        if(Frames<18) return false;
        Require(Party->Page==Page::Play && P.spell==Spell,TEXT("Bind a spell"));
        return true;
    };
    const auto Nearest=[&](float Range)
    {
        const Watch::Enemy* Found=nullptr;
        float Best=Range*Range;
        for(const auto& Foe:Game->enemies)
        {
            if(!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y);
            if(D<Best) { Found=&Foe; Best=D; }
        }
        return Found;
    };
    const auto Track=[&](const Watch::Enemy& Foe)
    {
        const auto& Mark=Watch::Weak[Foe.kind];
        const float R=FMath::DegreesToRadians(Foe.yaw);
        const float S=FMath::Sin(R),C=FMath::Cos(R);
        return Look(FVector(Foe.x-P.x+C*Mark.x-S*Mark.y,Foe.y-P.y+S*Mark.x+C*Mark.y,Mark.z-P.eyeZ()).Rotation());
    };
    const bool Free=P.castLock<=0 && P.reload<=0 && P.cooldown<=0;
    const bool BloodKnown=Watch::FerryMemories::earned(P.practice,Coil::Blood);
    const bool ArcKnown=Watch::FerryMemories::earned(P.practice,Coil::Lightning);
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Answer"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Create capture directory"));
        }
        if(Frames==42)
        {
            Require(Party->Page==Page::Welcome,TEXT("Title screen"));
            Raw(EKeys::N);
            Go(Step::Town);
        }
        break;
    case Step::Town:
        if(Frames<6) break;
        Require(Party->Page==Page::NewGame,TEXT("New watch"));
        Seed=Party->WorldSeed;
        Raw(EKeys::D);
        Go(Step::Walk);
        break;
    case Step::Walk:
    {
        if(Frames<11) break;
        Require(Party->Page==Page::Play && Game->phase==Phase::Day,TEXT("Fresh morning"));
        if(Waypoint>=int32(UE_ARRAY_COUNT(Path))) {Go(Step::Blood);break;}
        const auto& Leg=Path[Waypoint];
        if(!Look(FRotator(-3,0,0))) break;
        const float D=FMath::Clamp(DeltaTime*6.f,.16f,.23f);
        if(FMath::Abs(P.x-Leg.X)>D) Hold(P.x<Leg.X?Key::Forward:Key::Backward);
        if(FMath::Abs(P.y-Leg.Y)>D) Hold(P.y<Leg.Y?Key::Right:Key::Left);
        if(!Buttons.IsEmpty()) break;
        if(Leg.Task) Go(Step::Collect);
        else ++Waypoint;
        break;
    }
    case Step::Collect:
    {
        const int32 Task=Path[Waypoint].Task;
        if(Task==3 && !Look(FVector(Gauge.x-P.x,Gauge.y-P.y,1.2f-P.eyeZ()).Rotation())) break;
        if(++Settled==5)
        {
            if(Task==3) Photo(TEXT("01-Regulator"));
            Hold(Key::Use);
        }
        if(Settled<13) break;
        if(Task==1) Require(P.charges==8 && P.talked==1,TEXT("Mira supplies the future rifle"));
        else Require(Game->relics==(Task==2?1:3),TEXT("Recover two relics in order"));
        ++Waypoint;
        Go(Step::Walk);
        break;
    }
    case Step::Blood:
        if(Bind(8)) Go(Step::FirstNight);
        break;
    case Step::FirstNight:
        if(Frames==2) Hold(Key::Ready);
        if(Game->phase==Phase::Night) Go(Step::Train);
        break;
    case Step::Train:
    {
        if(Game->phase==Phase::Day)
        {
            if(!Free) break;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWER dawn day=%d rank=%d casts=%d blood=%d lightning=%d kills=%d"),
                Game->day,P.rank,P.casts,P.practice.marks[4],P.practice.marks[3],P.kills);
            // A miss or an early kill can leave a school one mark short.
            // Play through the second watch if needed. Keep night three
            // available for the actual rescue with the completed rifle.
            if(Game->day==2 && (!BloodKnown || !ArcKnown || P.rank<2))
            {
                Go(Step::FirstNight);
                break;
            }
            Require(!Game->epilogue && P.rank>=2 && BloodKnown && ArcKnown && !Coil::earned(*Game,0),
                TEXT("Earn both memories and rank before the final night"));
            BeforeCharges=P.charges;
            Go(Step::Reader);
            break;
        }
        if(BloodKnown && P.spell==8) { Go(Step::Lightning);break; }
        const bool Training=!BloodKnown || !ArcKnown;
        const auto* Foe=Nearest(34.f);
        if(!Foe || !Track(*Foe) || !Free) break;
        const auto& Spell=Watch::Resonance::spell(P.spell);
        // Hold the open lane beyond the barricades. Reserve fresh targets
        // while light recharges, finish a wounded foe with the repeater,
        // and always use the rifle if one of them gets dangerously close.
        const float Distance=FVector2f(Foe->x-P.x,Foe->y-P.y).Size();
        const float Full=(Foe->kind==1?120.f:60.f)*(1.f+.1f*(Game->day-1));
        if(Training && Foe->hp>=Full-.1f && Distance>8.f)
        {
            if(P.magic.cooldown<=0 && P.magic.energy>=Spell.cost &&
               Distance<Spell.range-1.f && Frames%2==0) Hold(Key::Cast);
        }
        else Hold(Key::Shoot);
        break;
    }
    case Step::Lightning:
        if(Bind(3)) Go(Step::Train);
        break;
    case Step::Reader:
        if(Frames==2) Hold(Key::Arts);
        if(Frames==8) Raw(EKeys::Tab);
        if(Frames==15)
        {
            Require(Party->Page==Page::Arts && Party->bReadingArt && Party->ChosenArt==3,
                TEXT("Read the gun clue on the earned lightning ticket"));
            Photo(TEXT("02-Memories"));
        }
        if(Frames==23) Raw(EKeys::Tab);
        if(Frames==29) Hold(Key::Arts);
        if(Frames==35) {Require(Party->Page==Page::Play,TEXT("Return to yard"));Go(Step::Armory);}
        break;
    case Step::Armory:
        if(Frames==3) Hold(Key::Bench);
        if(Frames==10 || Frames==16) Raw(EKeys::Down);
        if(Frames==22)
        {
            Require(Party->Page==Page::Bench && Party->BenchIndex==Coil::Weapon && P.charges>=8,
                TEXT("Inspect Rail Lance before spending six charges"));
            Photo(TEXT("03-Armory"));
        }
        if(Frames==32) { Raw(EKeys::Enter);Go(Step::Mounted); }
        break;
    case Step::Mounted:
        if(Frames<5 || !Look(FRotator(-6,0,0))) break;
        if(++Settled==18)
        {
            Require(P.charges==BeforeCharges-6 && P.notice==Coil::Mounted && P.ammo==9,TEXT("Receive the return coil"));
            Photo(TEXT("04-Receiver"));
        }
        if(Settled>=28) Go(Step::DrawBlood);
        break;
    case Step::DrawBlood:
        if(Bind(8)) Go(Step::Spend);
        break;
    case Step::Spend:
        // A real missed Red thread pays the health cost without draining
        // an enemy. The next shot has a measurable six-point wound to mend.
        if(!Look(FRotator(32,0,0))) break;
        if(++Settled==4) Hold(Key::Cast);
        if(Settled>=12 && Free)
        {
            Require(P.hp==94.f && !P.castHit,TEXT("Pay blood for a miss"));
            Go(Step::BindArc);
        }
        break;
    case Step::BindArc:
        if(Bind(3)) Go(Step::Ready);
        break;
    case Step::Ready:
        if(!Look(FRotator(-3,0,0)) || P.magic.cooldown>0 || P.magic.energy<75) break;
        Require(P.hp==94.f && P.round==0,TEXT("Prepare the native enchantment"));
        Hold(Key::Ready);
        Go(Step::Discharge);
        break;
    case Step::Discharge:
        if(Game->phase!=Phase::Night || !Free || P.magic.cooldown>0) break;
        if(const auto* Foe=Nearest(29.f))
        {
            if(!Track(*Foe)) break;
            Hold(Key::Cast);
            Go(Step::Return);
        }
        break;
    case Step::Return:
        if(Frames<3) break;
        if(!P.castHit) {Go(Step::Discharge);break;}
        Require(P.practice.ready==3 && P.magic.energy>=11 && P.hp==94.f,TEXT("Live Wire now ready"));
        if(const auto* Foe=Nearest(32.f))
        {
            if(!Track(*Foe)) break;
            if(++Settled==3) Photo(TEXT("05-LiveWire"));
            if(Settled>=8 && Free)
            {
                BeforeShots=P.shots;
                Hold(Key::Shoot);
                Go(Step::Check);
            }
        }
        break;
    case Step::Check:
        if(P.shots<=BeforeShots) break;
        Require(P.lastRound==3 && P.crit && P.notice==Coil::Received && P.hp==100.f &&
            P.practice.ready==-1 && P.ammo==8 && !P.round && P.charges>=BeforeCharges-6,
            TEXT("One aimed shot returns health"));
        if(++Settled==4) {Photo(TEXT("06-Reply"));Go(Step::Finish);}
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==6,TEXT("Expected all answer pictures"));
        for(const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if(Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if(Elapsed<5.f) return;
            Require(false,*File);
            break;
        }
        if(bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWER PASS seed %u two personal memories, regulator, craft, Live Wire, six HP restored, 6 screenshots"),Seed);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(bDone) return;
    const auto Send=[&](const FKey& Button,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down ? IE_Pressed:IE_Released,
            Down ? 1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    for(const FKey& Button:Held) if(!Buttons.Contains(Button)) Send(Button,false);
    for(const FKey& Button:Buttons) if(!Held.Contains(Button)) Send(Button,true);
    Held.Reset();
    Held.Append(Buttons);
}
#endif
