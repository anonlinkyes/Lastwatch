#include "WatchSixStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "Mercy.h"
#include "SixArt.h"
#include "SixTicketStory.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchSixStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchSixStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchSupperStudy")) &&
        !FParse::Param(Args,TEXT("WatchAnswerStudy")) && !FParse::Param(Args,TEXT("WatchBootStudy")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchGardenStudy")) && !FParse::Param(Args,TEXT("WatchPracticeStudy")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchPennyStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchSixStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace Records=Watch::Mercy;
    namespace Ticket=Watch::SixTicket;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH SIX failed stage %d frame %d leg %d: %s | page %d xy %.2f %.2f day %d song %d memories %d light %d casts %d"),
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
    // Cross the outer field at x=21, between the two rolling relic sites.
    // Approach every piece from its open face, leaving room to look down.
    const FLeg Path[]={
        {1.70f,-4.58f},{-3.5f,-4.58f,Step::Chair},
        {1.70f,-4.58f},{1.70f,-1.58f},{6.85f,-1.58f,Step::Dispatch},
        {6.85f,0.f},{21.f,0.f},{21.f,-5.6f},{27.55f,-5.6f},{27.55f,-6.38f,Step::Case},
        {27.55f,-5.6f},{21.f,-5.6f},{21.f,0.f},{6.85f,0.f},{6.85f,1.58f,Step::Radio},
        {6.85f,0.f},{12.75f,0.f},{12.75f,5.1f},{17.f,5.1f,Step::CloseView}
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
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Six"));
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
    case Step::Chair:
    case Step::Dispatch:
    case Step::Case:
    case Step::Radio:
    {
        const int32 I=int32(Stage)-int32(Step::Chair);
        const TCHAR* Names[]={TEXT("01-Chair"),TEXT("02-Dispatch"),TEXT("03-Case"),TEXT("04-Radio")};
        const float Height[]={.63f,.84f,.56f,.94f};
        const auto& At=Watch::Wild::Stories[I];
        if(!Face(At.x,At.y,Height[I])) break;
        if(++Settled==8)
        {
            Require(P.memories==((1<<I)-1) && !Watch::Six::visible(*Game,0) &&
                Records::nearby(P.x,P.y)==I,TEXT("Reach the next find before Orra appears"));
            Require(!Ticket::earned(*Game,0) && !Ticket::inscription(*Game,0),
                TEXT("No early keepsake or journal inscription"));
            Hold(Key::Use);
        }
        if(Settled==23)
        {
            const bool Last=I==Records::Radio;
            Require(P.memories==((1<<(I+1))-1) && Watch::Six::visible(*Game,0)==Last &&
                !P.song && !Game->relics && !P.letters && !P.slate.upgrades,
                TEXT("Car Six appears only after four personal memories"));
            Require(Game->hud(0).notice==Records::site(I,P.memories).notice,
                TEXT("The keeper sees the next clue in the field"));
            Require(Ticket::earned(*Game,0)==Last && Ticket::equipped(*Game,0)==Last &&
                !Ticket::earned(*Game,1),TEXT("Only a keeper with all four finds receives the brass ticket"));
            if(Last) Require(Game->hud(0).notice.find("above gate C")!=std::string::npos,
                TEXT("Annie's reply names the landmark"));
            Photo(Names[I]);
        }
        if(Settled>=31) Go(I==Records::Radio ? Step::Sight : Step::Walk);
        break;
    }
    case Step::Sight:
    case Step::CloseView:
    {
        const bool First=Stage==Step::Sight;
        Require(Watch::Six::visible(*Game,0) && !Watch::Six::visible(*Game,1),
            TEXT("The sky opens only for the keeper who found the memories"));
        if(!Face(66.f,30.f,29.f)) break;
        if(++Settled==13)
        {
            Require(First ? FMath::Abs(P.x-6.85f)<.5f : FMath::Abs(P.x-17.f)<.5f,
                TEXT("See the carriage from both sides of the gate"));
            Photo(First ? TEXT("05-Carriage") : TEXT("05b-Lamps"));
        }
        if(Settled>=22) Go(First ? Step::Walk : Step::Read);
        break;
    }
    case Step::Read:
        if(Frames==4) Hold(Key::Slate);
        if(Frames==12) Raw(EKeys::Four);
        if(Frames==18 || Frames==24 || Frames==30) Raw(EKeys::Right);
        if(Frames==42)
        {
            Require(Party->Page==Page::Slate && Party->SlatePage==3 && Party->SlateEntry==Records::Radio &&
                P.memories==Records::All && !P.slate.upgrades,TEXT("Reread Annie's reply without crafting"));
            const std::string Text=Records::site(Party->SlateEntry,P.memories).text;
            Require(Text.find("Get a pencil")!=std::string::npos && Text.find("gate C")!=std::string::npos &&
                Text.find("three, then two")!=std::string::npos,TEXT("The journal remembers the signal and its direction"));
            Require(Ticket::inscription(*Game,0)!=nullptr,TEXT("Hal's note is available on the radio card"));
            Photo(TEXT("06-Reply"));
        }
        if(Frames==53) Raw(EKeys::Escape);
        if(Frames>=63)
        {
            Require(Party->Page==Page::Play && Watch::Six::visible(*Game,0),TEXT("Looking away keeps the sky open"));
            Require(Captures.Num()==7,TEXT("Expected seven carriage pictures"));
            Require(P.weapon==0 && P.other==12 && Ticket::equipped(*Game,0),TEXT("Start with the decorated repeater in hand"));
            Go(Step::Axe);
        }
        break;
    case Step::Axe:
    case Step::ReturnRifle:
    {
        const bool DrawingAxe=Stage==Step::Axe;
        Require(Party->Page==Page::Play && Ticket::earned(*Game,0),TEXT("Ownership persists while changing weapons"));
        if(Frames==4) Hold(Key::Swap);
        if(Frames<=7 || P.switching>0 || P.weapon!=(DrawingAxe ? 12:0)) break;
        Require(P.other==(DrawingAxe ? 0:12) && Ticket::equipped(*Game,0)==!DrawingAxe,
            TEXT("The brass ticket belongs to the repeater alone"));
        if(!Look(FRotator(-7,0,0))) break;
        if(++Settled==16) Photo(DrawingAxe ? TEXT("07-Axe") : TEXT("08-Ticket"));
        if(Settled>=27) Go(DrawingAxe ? Step::ReturnRifle : Step::Run);
        break;
    }
    case Step::Run:
        Hold(Key::Forward);
        Hold(Key::Sprint);
        if(!P.sprinting || Elapsed<.27f) break;
        Require(Ticket::equipped(*Game,0) && !P.aiming,TEXT("Carry the ticket at a run"));
        Photo(TEXT("09-Run"));
        Go(Step::Aim);
        break;
    case Step::Aim:
        Hold(Key::Aim);
        if(!Controller.Aiming() || !P.aiming || P.sprinting || Elapsed<.42f) break;
        Require(P.weapon==0 && Ticket::equipped(*Game,0) && !P.shots && !P.casts && P.ammo==P.capacity(),
            TEXT("Sighted on the repeater with no attack or added equipment"));
        if(++Settled==6) Photo(TEXT("10-Aim"));
        if(Settled>=16) Go(Step::Finish);
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==11 && Ticket::equipped(*Game,0) && !P.aiming,TEXT("Seven story pictures and four weapon views"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SIX PASS seed %u four personal memories, two views of Car Six, reread the call, ticket swap, sprint and aim, 11 screenshots"),Seed);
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
