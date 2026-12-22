#include "WatchBootStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "LastBoot.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchBootStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchBootStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchYardStudy")) && !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi")) &&
        !FParse::Param(Args,TEXT("WatchGardenStudy")) && !FParse::Param(Args,TEXT("WatchAnswerStudy"));
    return Run;
}

void FWatchBootStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace Boot=Watch::LastBoot;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH BOOT failed stage %d frame %d: %s | page %d xy %.3f %.3f yaw %.2f pitch %.2f leg %d owner %d guard %d boot %d order %d"),
            int32(Stage),Frames,Why,int32(Party->Page),P.x,P.y,P.yaw,P.pitch,Leg,Game->fox.owner,
            Game->fox.guard,P.boot,Game->stores.order);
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
    if(Stage>Step::Town && Frames>=6)
        Require(Game->seed==Seed && P.armed() && !P.quest && Game->phase==Phase::Day,TEXT("Daylight town continuity"));
    if(bDone) return;
    struct FLeg { float X,Y; Step Stop=Step::Walk; };
    const auto& Rack=Game->map.decor[Boot::RackSite];
    const auto& Beam=Game->map.decor[Boot::BeamSite];
    const auto& Board=Game->map.decor[6];
    // The centre road and outer verge stay walkable on every village roll.
    const FLeg Route[]={
        {2.86f,-3.02f,Step::Meet},{1.82f,-2.84f},{1.82f,7.29f},{Rack.x,Rack.y-1.28f,Step::Inspect},
        {1.82f,7.29f},{1.82f,0},{30.64f,0},{30.64f,-8.59f},{Beam.x+.99f,Beam.y+.82f,Step::Inspect},
        {30.64f,-8.59f},{30.64f,0},{Board.x,0},{Board.x,Board.y-1.51f,Step::Board}
    };
    const auto Story=[&](){return Party->Page==Page::Pip && Party->bPipStory;};
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Boot"));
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
        bSole=FParse::Param(FCommandLine::Get(),TEXT("WatchBootSole"));
        Raw(EKeys::D);
        Go(Step::Walk);
        break;
    case Step::Walk:
    {
        if(Frames<3 || !Look(FRotator(-5,0,0))) break;
        Require(Party->Page==Page::Play && Leg>=0 && Leg<int32(UE_ARRAY_COUNT(Route)),TEXT("Walking between finds"));
        if(bDone) break;
        const auto& Goal=Route[Leg];
        const float DX=Goal.X-P.x,DY=Goal.Y-P.y;
        const float Margin=FMath::Clamp(DeltaTime*5.9f,.15f,.225f);
        if(FMath::Abs(DX)>Margin) Hold(DX>0 ? Key::Forward:Key::Backward);
        if(FMath::Abs(DY)>Margin) Hold(DY>0 ? Key::Right:Key::Left);
        if(!Buttons.IsEmpty()) break;
        if(Goal.Stop==Step::Walk) ++Leg;
        Go(Goal.Stop);
        break;
    }
    case Step::Meet:
        if(Frames==9) Hold(Key::Use);
        if(Frames==16)
        {
            Require(P.talked==1 && P.charges==8,TEXT("Mira introduction"));
            Hold(Key::Bond);
        }
        if(Frames==23)
        {
            Require(Game->fox.owner==0 && Game->fox.points==1,TEXT("First input bonds"));
            Hold(Key::Bond);
        }
        if(Frames==31)
        {
            Require(Party->Page==Page::Pip && !Party->bPipStory,TEXT("Training opens first"));
            Hold(Key::Guard);
        }
        if(Frames==40)
        {
            Require(Game->fox.guard==1 && !Game->fox.points && !P.boot,TEXT("First lesson, no free finds"));
            Photo(TEXT("01-Lesson"));
        }
        if(Frames==48) Raw(Party->Keys.PipTrailKey());
        if(Frames==56)
        {
            Require(Story() && !P.boot,TEXT("Pip's trail from training"));
            Photo(TEXT("02-Trail"));
        }
        if(Frames==64) Raw(Party->Keys.PipTrailKey());
        if(Frames==71)
        {
            Require(Party->Page==Page::Pip && !Party->bPipStory,TEXT("Return to lessons"));
            Raw(EKeys::Escape);
        }
        if(Frames==80) { ++Leg; Go(Step::Walk); }
        break;
    case Step::Inspect:
    {
        const bool First=Leg==3;
        const auto& At=First ? Rack:Beam;
        if(!Settled && !Look(FVector(At.x-P.x,At.y-P.y,(First ? .84f:.51f)-P.eyeZ()).Rotation())) break;
        ++Settled;
        if(Settled==15)
        {
            Require(Boot::site(*Game,P)==(First ? Boot::Patterns:Boot::Beam) &&
                Game->hud(0).prompt.find("Follow Pip")!=std::string::npos,TEXT("Inspection prompt at the right site"));
            Photo(First ? TEXT("03-Rack"):TEXT("05-Beam"));
        }
        if(Settled==22) Hold(Key::Use);
        if(Settled==30)
        {
            Require(P.boot==(First ? Boot::Patterns:Boot::Both) && !Game->relics && !P.memories && !P.letters,
                TEXT("Both inspection paths stay independent from relics and the other journals"));
            Hold(Key::Use);
        }
        if(Settled==38)
        {
            Require(P.boot==(First ? Boot::Patterns:Boot::Both),TEXT("Rereading is safe"));
            if(First) Hold(Key::Bond);
            else { ++Leg; Go(Step::Walk); }
        }
        if(First && Settled==46) Raw(Party->Keys.PipTrailKey());
        if(First && Settled==54)
        {
            Require(Story() && P.boot==Boot::Patterns,TEXT("One discovery, one hidden page"));
            Photo(TEXT("04-FirstFind"));
        }
        if(First && Settled==61) Raw(EKeys::Escape);
        if(First && Settled==68) { ++Leg; Go(Step::Walk); }
        break;
    }
    case Step::Board:
        if(!Settled && !Look(FVector(Board.x-P.x,Board.y-P.y,1.26f-P.eyeZ()).Rotation())) break;
        ++Settled;
        if(Settled==16)
        {
            Require(Boot::canFit(*Game,P) && Game->worksite(0)==Watch::Reclaim::Board &&
                Game->hud(0).prompt.find("C   Ask Bram about the child's boot")!=std::string::npos &&
                Game->hud(0).prompt.find("E   Ask Bram for timber")!=std::string::npos,TEXT("Both board actions remain available"));
            Photo(TEXT("06-Board"));
        }
        if(Settled==24) Hold(Key::Bond);
        if(Settled==32)
        {
            Require(Story() && Game->stores.order==Watch::Reclaim::Rest,TEXT("Hear Bram without changing orders"));
            Photo(TEXT("07-Bram"));
        }
        if(Settled==40) Raw(EKeys::Escape);
        if(Settled==48)
        {
            Require(Party->Page==Page::Play && Boot::canFit(*Game,P),TEXT("Escape leaves the fitting open"));
            Hold(Key::Use);
        }
        if(Settled==56)
        {
            Require(Game->stores.order==Watch::Reclaim::Cut && Boot::canFit(*Game,P),TEXT("Ordinary order stays independent"));
            Hold(Key::Bond);
        }
        if(Settled==64) Raw(Party->Keys.PipChoiceKey(!bSole));
        if(Settled==72)
        {
            Require(Story() && P.boot==(bSole ? Boot::Sole:Boot::Splint),TEXT("Receive the chosen fitting"));
            Raw(Party->Keys.PipChoiceKey(bSole));
        }
        if(Settled==81)
        {
            Require(Story() && P.boot==(bSole ? Boot::Sole:Boot::Splint) && P.charges==8 &&
                !Game->relics && Game->stores.order== Watch::Reclaim::Cut,TEXT("No second reward or changed order"));
            Photo(bSole ? TEXT("08-Sole"):TEXT("08-Splint"));
        }
        if(Settled==90) { Raw(EKeys::Escape); Go(Step::Finish); }
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==8 && Party->Page==Page::Play,TEXT("Eight captures and return to play"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH BOOT PASS seed %u bond, lesson, both finds, cancel choice, order, fitting %d, lock and return, 8 screenshots"),Seed,P.boot);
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
