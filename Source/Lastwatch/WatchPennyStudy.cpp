#include "WatchPennyStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "FerryMemories.h"
#include "PennyArt.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchPennyStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchPennyStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchAnswerStudy")) && !FParse::Param(Args,TEXT("WatchBootStudy")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchGardenStudy")) && !FParse::Param(Args,TEXT("WatchPracticeStudy")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchPennyStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace Coin=Watch::Penny;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH PENNY failed stage %d frame %d leg %d: %s | page %d xy %.2f %.2f time %.2f day %d health %.1f relics %d rank %d spell %d marks %d charges %d ready %d light %d gate %d penny %d"),
            int32(Stage),Frames,Waypoint,Why,int32(Party->Page),P.x,P.y,Game->clock,Game->day,P.hp,Game->relics,
            P.rank,P.spell,P.practice.marks[2],P.charges,P.practice.ready,P.magic.energy,Game->gates[1],Game->pennies[1]);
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
    Require(Elapsed<(Stage==Step::Train || Stage==Step::Wait ? 56.f:25.f),TEXT("Input stage deadline"));
    Require(Game->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("One offline keeper"));
    if(Stage>Step::Town && !(Stage==Step::Walk && Frames<=10))
    {
        Require(Game->seed==Seed && Seed && P.armed() && !P.quest && Game->core>0 && P.hp>0,
            TEXT("Keep the seeded watch alive"));
    }
    if(bDone) return;
    const bool Trained=Watch::FerryMemories::earned(P.practice,Coin::Ice);
    const auto CoinView=[&]()
    {
        // Focus just above the coin so the reticle misses its enamel.
        return Look(FVector(10.f+Watch::PennyArt::X-P.x,-P.y,Watch::PennyArt::Z+.187f-P.eyeZ()).Rotation());
    };
    const bool Free=P.castLock<=0 && P.reload<=0 && P.cooldown<=0;
    const FVector2f Path[]={{2.8f,0},{2.8f,-3.03f},{2.8f,0},{8.69f,0}};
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
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Pennies"));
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
        if(Waypoint>=int32(UE_ARRAY_COUNT(Path))) { Go(Step::Build); break; }
        if(!Look(FRotator(-4,0,0))) break;
        const auto& Leg=Path[Waypoint];
        const float D=FMath::Clamp(DeltaTime*6.f,.155f,.213f);
        if(FMath::Abs(P.x-Leg.X)>D) Hold(P.x<Leg.X?Key::Forward:Key::Backward);
        if(FMath::Abs(P.y-Leg.Y)>D) Hold(P.y<Leg.Y?Key::Right:Key::Left);
        if(!Buttons.IsEmpty()) break;
        if(Waypoint==1) Go(Step::Supply);
        ++Waypoint;
        break;
    }
    case Step::Supply:
        if(Frames==2) Hold(Key::Use);
        if(Frames>=9)
        {
            Require(P.charges==8 && P.talked==1,TEXT("Mira supplies eight charges"));
            Go(Step::Walk);
        }
        break;
    case Step::Build:
        if(Frames==2) Hold(Key::Use);
        if(Frames>=10)
        {
            Require(Game->pennyGate(0)==1 && Game->gates[1]==60,TEXT("Build gate B with two timber"));
            Go(Step::Refuse);
        }
        break;
    case Step::Refuse:
        if(Frames==2) Hold(Key::Arts);
        if(Frames==9) Raw(EKeys::Three);
        if(Frames==16)
        {
            Require(Party->Page==Page::Arts && Party->ChosenArt==2 && !Trained,TEXT("Inspect the untrained school"));
            Photo(TEXT("01-Untrained"));
            Raw(Party->Keys.PennyKey());
        }
        if(Frames==24)
        {
            Require(P.charges==8 && !Game->pennies[1] && !P.casts,TEXT("No hanging, casting or charge spent yet"));
            Raw(EKeys::Enter);
        }
        if(Frames==32)
        {
            Require(Party->Page==Page::Play && P.spell==2,TEXT("Ordinary spell equip is unchanged"));
            Hold(Key::Ready);
        }
        if(Game->phase==Phase::Night) Go(Step::Train);
        break;
    case Step::Train:
    {
        if(Game->phase==Phase::Day)
        {
            Require(Game->day==2 && Trained && P.casts>=3 && P.charges==8,TEXT("Earn the ice memory over one watch"));
            BeforeGift=P.practice.ready;
            BeforeCharges=P.charges;
            Go(Step::Open);
            break;
        }
        const auto* Foe=Nearest(34.f);
        if(!Foe || !Track(*Foe) || !Free) break;
        if(!Trained && P.magic.cooldown<=0 && P.magic.energy>=17 && Frames%2==0)
            Hold(Key::Cast);
        else if(Trained || Foe->hp<40.f || Foe->x-P.x<7.f) Hold(Key::Shoot);
        break;
    }
    case Step::Open:
        if(!Free || !CoinView()) break;
        if(++Settled==3 && Game->gates[1]<120) Hold(Key::Use);
        if(Settled==12)
        {
            Require(Game->pennyGate(0)==1 && Game->gates[1]>0,TEXT("Repair or rebuild before hanging"));
            BeforeGate=Game->gates[1];
            Hold(Key::Arts);
        }
        if(Settled==20)
        {
            Require(Party->Page==Page::Arts && Party->ChosenArt==2,TEXT("View ice beside the gate"));
            Photo(TEXT("02-Trained"));
        }
        if(Settled==23) Raw(EKeys::Tab);
        if(Settled==26)
        {
            Require(Party->bReadingArt,TEXT("Memory still opens at the gate"));
            Raw(EKeys::Tab);
        }
        if(Settled>=33) Go(Step::Spend);
        break;
    case Step::Spend:
        if(Frames==3 || Frames==10) Raw(Party->Keys.PennyKey());
        if(Frames==19)
        {
            Require(Party->Page==Page::Arts && !Party->bReadingArt && P.charges==BeforeCharges-2 &&
                Game->pennies[1]==Coin::coin(Coin::Ice) && P.practice.ready==BeforeGift && P.spell==2 &&
                Game->gates[1]==BeforeGate,TEXT("One personal payment, no duplicated coin or change of gift"));
            Photo(TEXT("03-Thread"));
        }
        if(Frames==26) Raw(EKeys::Escape);
        if(Frames>32) Go(Step::Heads);
        break;
    case Step::Heads:
        if(!CoinView()) break;
        if(++Settled==9)
        {
            Require(Party->Page==Page::Play,TEXT("Back at the gate"));
            Photo(TEXT("04-Heads"));
        }
        if(Settled==17) Hold(Key::Ready);
        if(Game->phase==Phase::Night) Go(Step::Wait);
        break;
    case Step::Wait:
    {
        if(Game->pennies[1]==Coin::coin(Coin::Ice,true))
        {
            bool Found=false;
            for(const auto& Foe:Game->enemies)
                if(Foe.alive && Foe.chill>2.5f && Foe.lane==1) Found=true;
            Require(Found && Game->gates[1]<BeforeGate && Game->phase==Phase::Night &&
                P.charges==BeforeCharges-2 && P.practice.ready==BeforeGift,TEXT("Ice activates on a real unbaited strike"));
            Photo(TEXT("06-FirstStrike"));
            Go(Step::Tails);
            break;
        }
        Require(Game->phase==Phase::Night && Game->pennies[1]==Coin::coin(Coin::Ice),TEXT("Await gate B at night"));
        if(Elapsed<2.4f)
        {
            if(Elapsed>1.95f && Captures.Num()==4) Photo(TEXT("05-Lit"));
            break;
        }
        // Shots at the sky carry farther than footsteps. Let the watch
        // approach normally and see the gate taking the blow over its lip.
        const bool Signal=FMath::Fmod(Elapsed-2.4f,4.f)<.91f;
        if(Look(FRotator(Signal?22.f:-13.f,0,0)) && Signal && Free && !Settled)
        {
            Hold(Key::Shoot);
            Settled=1;
        }
        if(!Signal) Settled=0;
        break;
    }
    case Step::Tails:
        if(!CoinView()) break;
        if(++Settled==6)
        {
            Require(Game->pennies[1]==Coin::coin(Coin::Ice,true),TEXT("The copper stays spent"));
            Photo(TEXT("07-Tails"));
            Go(Step::Finish);
        }
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==7,TEXT("Expected all penny pictures"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH PENNY PASS seed %u trained Ice, hung copper, paid once, witnessed a real strike and frost, 7 screenshots"),Seed);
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
