#include "WatchSupperStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "JoSong.h"
#include "JoChime.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchSupperStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchSupperStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchAnswerStudy")) && !FParse::Param(Args,TEXT("WatchBootStudy")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchGardenStudy")) && !FParse::Param(Args,TEXT("WatchPracticeStudy")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchPennyStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchSupperStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace Jo=Watch::JoSong;
    namespace Bell=Watch::JoChime;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH SUPPER failed stage %d frame %d leg %d: %s | page %d xy %.2f %.2f day %d song %d memories %d light %d casts %d"),
            int32(Stage),Frames,Waypoint,Why,int32(Party->Page),P.x,P.y,Game->day,
            P.song,P.memories,P.magic.energy,P.casts);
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
    Require(Elapsed<25.f,TEXT("Input stage deadline"));
    Require(Game->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("One offline keeper"));
    if(Stage>Step::Town && !(Stage==Step::Walk && Frames<=10))
        Require(Game->seed==Seed && Seed && P.armed() && !P.quest && Game->core>0 && P.hp>0,
            TEXT("Keep the seeded watch alive"));
    if(bDone) return;
    struct FLeg { float X,Y; Step Stop=Step::Walk; };
    const FLeg Path[]={
        {1.7f,-6.41f},{Jo::X,-6.41f},{Jo::X,-11.f,Step::Ask},
        {Jo::X,-6.41f},{-2.42f,-6.41f,Step::Chair},
        {1.72f,-6.41f},{1.72f,2.80f},{5.76f,2.80f,Step::Radio},
        {1.72f,2.80f},{1.72f,-6.41f},{Jo::X,-6.41f},{Jo::X,-11.f,Step::Answer}
    };
    const auto Face=[&](float X,float Y,float Z)
    {
        return Look(FVector(X-P.x,Y-P.y,Z-P.eyeZ()).Rotation());
    };
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Supper"));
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
        if(Frames<12 || !Look(FRotator(-4,0,0))) break;
        Require(Party->Page==Page::Play && Game->phase==Phase::Day &&
            Waypoint>=0 && Waypoint<int32(UE_ARRAY_COUNT(Path)),TEXT("Village route"));
        if(bDone) break;
        const auto& Leg=Path[Waypoint];
        const float D=FMath::Clamp(DeltaTime*6.f,.155f,.213f);
        if(FMath::Abs(P.x-Leg.X)>D) Hold(P.x<Leg.X?Key::Forward:Key::Backward);
        if(FMath::Abs(P.y-Leg.Y)>D) Hold(P.y<Leg.Y?Key::Right:Key::Left);
        if(!Buttons.IsEmpty()) break;
        ++Waypoint;
        Go(Leg.Stop);
        break;
    }
    case Step::Ask:
    case Step::Answer:
    {
        const bool First=Stage==Step::Ask;
        if(!Face(3.42f,-13.6f,1.51f)) break;
        if(++Settled==8)
        {
            Require(Jo::hatch(*Game,P) && P.song==(First?Jo::Stranger:Jo::Asked),TEXT("Reach the serving window"));
            Hold(Key::Use);
        }
        if(Settled==24)
        {
            Require(P.song==(First?Jo::Asked:Jo::Learned) && P.notice==(First?Jo::Question:Jo::Reply),
                TEXT("Read the question and then sing the reply"));
            Photo(First ? TEXT("01-Jo"):TEXT("04-Reply"));
        }
        if(Settled>=36) Go(First ? Step::Bowl : Step::Read);
        break;
    }
    case Step::Bowl:
        if(!Face(Bell::BowlX,Bell::MarksY,Bell::BowlZ)) break;
        if(++Settled==4)
        {
            Require(P.notice==Jo::Question && P.noticeTime>0,TEXT("The question stays visible while examining the blue bowl"));
            // A successful conversation alone does not guarantee that
            // the player can see the four marks while reading the clue.
            int32 Width=0,Height=0;
            Controller.GetViewportSize(Width,Height);
            for(float Side:{-1.f,1.f})
            {
                FVector2D Edge;
                const FVector Rim(Bell::BowlX,Bell::MarksY,Bell::BowlZ+Side*Bell::Radius);
                Require(Controller.ProjectWorldLocationToScreen(Rim*100.,Edge) &&
                    Edge.X>Width*.2 && Edge.X<Width*.8 && Edge.Y>Height*.1 && Edge.Y<Height*.71,
                    TEXT("Keep the enamel rim clear of the HUD and frame edges"));
            }
            Photo(TEXT("01b-Bowl"));
        }
        if(Settled>=15) Go(Step::Walk);
        break;
    case Step::Chair:
    case Step::Radio:
    {
        const bool First=Stage==Step::Chair;
        const auto& At=Watch::Wild::Stories[First?Watch::Mercy::Chair:Watch::Mercy::Radio];
        if(!Face(At.x,At.y,First?.63f:.94f)) break;
        if(++Settled==8) Hold(Key::Use);
        if(Settled==23)
        {
            Require(P.song==Jo::Asked && P.memories==(First ? Jo::Chair:Jo::Chair|Jo::Radio) &&
                !Game->relics && !P.letters && !P.slate.upgrades,TEXT("Independent clues without a crafted Slate"));
            Require(Game->hud(0).notice==Jo::clue(First?Watch::Mercy::Chair:Watch::Mercy::Radio),
                TEXT("The spoon marks and the unfinished verse appear in the world"));
            Photo(First ? TEXT("02-Chair"):TEXT("03-Radio"));
        }
        if(Settled>=35) Go(Step::Walk);
        break;
    }
    case Step::Read:
        if(Frames==4) Hold(Key::Slate);
        if(Frames==12) Raw(EKeys::Four);
        if(Frames==23)
        {
            Require(Party->Page==Page::Slate && Party->SlatePage==3 && Party->SlateEntry==0,
                TEXT("Jo's reply is kept with the chair"));
            Photo(TEXT("05-Journal"));
        }
        if(Frames==31) Raw(EKeys::Escape);
        if(Frames>40) Go(Step::Book);
        break;
    case Step::Book:
        if(Frames==3) Hold(Key::Arts);
        if(Frames==12) Raw(EKeys::Four);
        if(Frames==20)
        {
            Require(Party->Page==Page::Arts && Party->ChosenArt==3,TEXT("Select signal arc"));
            Raw(EKeys::Enter);
        }
        if(Frames==31)
        {
            Require(Party->Page==Page::Play && P.spell==3,TEXT("Equip signal arc"));
            Hold(Key::Ready);
        }
        if(Game->phase==Phase::Night) Go(Step::Cast);
        break;
    case Step::Cast:
        if(P.song==Jo::Spent)
        {
            if(++Settled==8)
            {
                Require(P.notice==Jo::Receive && P.casts==4 && P.magic.energy<7 && P.practice.marks[3]==0,
                    TEXT("Four full-cost arcs. No practice credit for misses."));
                Photo(TEXT("06-Helping"));
                Go(Step::Finish);
            }
            break;
        }
        // Aim over the roofs. The fourth arc normally costs more light
        // than remains. A missed spell earns no mastery or kill refunds.
        if(Look(FRotator(24,0,0)) && P.magic.cooldown<=0 && !(Frames%2)) Hold(Key::Cast);
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==7,TEXT("Expected seven supper pictures"));
        for(const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if(Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if(Elapsed<5.f) return;
            Require(false,TEXT("Capture missing"));
            break;
        }
        if(bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPER PASS seed %u spoke to Jo twice, kept the verse, shared the light, 7 screenshots"),Seed);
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
