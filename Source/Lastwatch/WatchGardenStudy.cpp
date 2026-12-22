#include "WatchGardenStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "WatchGuide.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchGardenStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchGardenStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchGardenStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace Bed=Watch::KitchenGarden;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH GARDEN failed stage %d frame %d: %s | page %d xy %.3f %.3f yaw %.2f pitch %.2f timber %d ripe %d grubs %d crop %d light %d"),
            int32(Stage),Frames,Why,int32(Party->Page),P.x,P.y,P.yaw,P.pitch,Game->wood,int32(Game->ripe),
            int32(Game->grubs),Game->crop,P.magic.energy);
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
    if(Stage>Step::Guide)
    {
        Require(Party->Page==Page::Play && Game->seed==Seed && P.armed() && !P.quest,TEXT("Playable survival"));
        if(Stage>Step::Walk && Stage<Step::Dusk)
            Require(Game->phase==Phase::Day && Game->atBed(0),TEXT("Garden has interaction priority"));
        if(Stage>=Step::Signs)
            Require(!Game->ripe && Game->grubs && Game->wood==6,TEXT("One harvest and shared grubs"));
    }
    if(bDone) return;
    const auto Aim=[&](float X,float Z)
    {
        return Look(FVector(X-P.x,Bed::Y-P.y,Z-P.eyeZ()).Rotation());
    };
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Garden"));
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
        Go(Step::Guide);
        break;
    case Step::Guide:
        if(Frames==12)
        {
            Require(Seed && Game->seed==Seed && Party->Page==Page::Play,TEXT("Town start in survival"));
            Hold(Key::Guide);
        }
        if(Frames==18 || Frames==24) Raw(EKeys::Left);
        if(Frames==31)
        {
            Require(Party->Page==Page::Guide && Party->Codex==Watch::FieldGuide::Fishing,TEXT("Garden guide"));
            Photo(TEXT("01-Guide"));
        }
        if(Frames==38) Hold(Key::Guide);
        if(Frames==45) {Go(Step::Walk);}
        break;
    case Step::Walk:
    {
        if(!Look(FRotator(-4,0,0))) break;
        const float D=FMath::Clamp(DeltaTime*5.8f,.115f,.225f);
        if(FMath::Abs(P.x-Bed::X)>D) Hold(P.x<Bed::X?Key::Forward:Key::Backward);
        else if(FMath::Abs(P.y-2.05f)>D) Hold(P.y<2.05f?Key::Right:Key::Left);
        else Go(Step::Ripe);
        break;
    }
    case Step::Ripe:
        if(!Aim(Bed::X,.65f)) break;
        Require(Game->ripe && !Game->grubs && !Game->crop && Game->wood==2,TEXT("Fresh Sunreed"));
        if(++Settled==12) Photo(TEXT("02-Harvest"));
        if(Settled>=20) { Hold(Key::Use); Go(Step::Till); }
        break;
    case Step::Till:
        if(Frames<7) break;
        Require(!Game->ripe && !Game->grubs && !Game->crop && Game->wood==6,TEXT("Harvest before tilling"));
        Hold(Key::Use);
        Go(Step::Signs);
        break;
    case Step::Signs:
        if(!Aim(Bed::X,.76f)) break;
        Require(!Game->crop,TEXT("Tilling does not choose a crop"));
        if(++Settled==12) Photo(TEXT("03-Stakes"));
        if(Settled>=22) Go(Step::Rush);
        break;
    case Step::Rush:
    case Step::Mint:
    {
        const bool IsRush=Stage==Step::Rush;
        const int Crop=IsRush ? Bed::Rush : Bed::Mint;
        if(!Aim(Bed::signX(Crop),.8f)) break;
        if(++Settled==7)
        {
            Require(Bed::row(P.x,P.y,P.yaw)==Crop,TEXT("Look directly at stake"));
            Hold(Key::Use);
        }
        if(Settled==15)
        {
            Require(Game->crop==Crop,TEXT("Sow or switch rows"));
            Photo(IsRush ? TEXT("04-Rush") : TEXT("05-Mint"));
        }
        if(Settled>=24) Go(IsRush?Step::Mint:Step::Cast);
        break;
    }
    case Step::Cast:
        if(Frames==2) Hold(Key::Cast);
        if(Frames>=10 && P.casts==1)
        {
            Require(P.magic.energy<90,TEXT("Spent light before dusk"));
            Hold(Key::Ready);
            Go(Step::Dusk);
        }
        break;
    case Step::Dusk:
        if(Game->phase!=Phase::Night) break;
        StartLight=P.magic.energy;
        StartTime=Game->clock;
        Go(Step::Night);
        break;
    case Step::Night:
        Require(!Game->atBed(0) && Game->crop==Bed::Mint,TEXT("Dusk locks the choice"));
        if(Game->clock-StartTime<2.05f) break;
        Require(P.magic.energy>=StartLight+6 && !P.kills,TEXT("Lamp mint restores three light per second"));
        Photo(TEXT("06-MintNight"));
        Go(Step::Finish);
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==6,TEXT("Expected all garden pictures"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GARDEN PASS seed %u harvest, till, sow, switch rows, extra light at dusk, 6 screenshots"),Seed);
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
