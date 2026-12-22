#include "WatchYardStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchYardStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchYardStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchCreel")) &&
        !FParse::Param(Args,TEXT("WatchMail")) && !FParse::Param(Args,TEXT("nullrhi"));
    return Run;
}

void FWatchYardStudy::Update(AWatchController& Controller,float DeltaTime)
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
    namespace O=Watch::Oilskin;
    using Zone=O::Zone;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH YARD failed stage %d frame %d attempt %d: %s | page %d xy %.3f %.3f yaw %.2f pitch %.2f shots %d casts %d code %d score %d"),
            int32(Stage),Frames,Attempt,Why,int32(Party->Page),P.x,P.y,P.yaw,P.pitch,P.shots,P.casts,P.notice,P.coat);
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
    if(Stage>=Step::Cross && !(Stage==Step::Cross && Frames<10))
    {
        Require(Party->Page==Page::Play && Game->seed && Game->seed==Seed && P.armed() && !P.quest,
            TEXT("Seeded town start"));
        Require(!P.xp && !P.kills && !P.practice.packed() && P.practice.ready==-1 && P.rank==1 && !P.charges &&
            !P.memories && !P.letters && !P.link && P.hp==100,TEXT("No rewards or costs beyond ordinary inputs"));
        if(Stage<Step::Dusk) Require(Game->yardActive(),TEXT("Open daylight yard"));
    }
    if(bDone) return;
    const auto Aim=[&](float X,float Y,float Z)
    {
        return Look(FVector(X-P.x,Y-P.y,Z-P.eyeZ()).Rotation());
    };
    const auto Walk=[&](float Y)
    {
        if(!Look(FRotator(-4,0,0))) return false;
        const float D=FMath::Clamp(DeltaTime*5.8f,.115f,.225f);
        if(FMath::Abs(P.x-O::X)>D) Hold(P.x<O::X?Key::Forward:Key::Backward);
        else if(FMath::Abs(P.y-Y)>D) Hold(P.y<Y?Key::Right:Key::Left);
        return Buttons.IsEmpty();
    };
    struct FAttempt { float DX,DY,Z; Zone Expected; int32 Score; const TCHAR* PhotoName; };
    static constexpr FAttempt Hits[]={
        {0,0,1.04f,Zone::Body,320,TEXT("02-Body")},
        {.09f,.08f,1.79f,Zone::Head,480,TEXT("03-Head")},
        {-.33f,.10f,1.62f,Zone::Shoulder,640,TEXT("04-Shoulder")},
        {-.25f,0,.36f,Zone::Leg,320,TEXT("05-Leg")},
        {0,0,1.04f,Zone::Spell,400,TEXT("06-Coal")},
        {0,0,1.16f,Zone::Blade,760,TEXT("07-Axe")}
    };
    const auto& Mark=Hits[Attempt];
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Yard"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Capture directory"));
        }
        if(Frames==42)
        {
            Require(Party->Page==Page::Welcome,TEXT("Title"));
            Raw(EKeys::N);
            Go(Step::Town);
        }
        break;
    case Step::Town:
        if(Frames<6) break;
        Require(Party->Page==Page::NewGame,TEXT("New game"));
        Seed=Party->WorldSeed;
        Raw(EKeys::D);
        Go(Step::Cross);
        break;
    case Step::Cross:
        if(Frames>=10 && Walk(O::LineY)) Go(Step::Line);
        break;
    case Step::Line:
        if(!Aim(O::X,O::Y,1.1f)) break;
        if(++Settled==14) Photo(TEXT("01-Line"));
        if(Settled==22) Go(Step::Aim);
        break;
    case Step::Aim:
        if(Attempt<4) Hold(Key::Aim);
        if(!Aim(O::X+Mark.DX,O::Y+Mark.DY,Mark.Z) || P.cooldown>0 || P.castLock>0 || P.switching>0) break;
        if(Attempt<4 && !(Controller.Aiming() && P.aiming)) break;
        if(++Settled<8) break;
        Hold(Attempt==4?Key::Cast:Key::Shoot);
        Go(Step::Impact);
        break;
    case Step::Impact:
        if(Attempt<4) Hold(Key::Aim);
        if(Attempt<4 && P.shots<=Attempt) break;
        if(!Game->yard(0)) break;
        Require(O::zone(P.notice)==Mark.Expected && P.coat==Mark.Score &&
            !P.hit && !P.crit && !P.castHit,TEXT("Server measured direct contact without a hit marker"));
        if(Attempt==4) Require(P.casts==1 && P.lastSpell==1 && P.magic.energy<81,TEXT("Ordinary spell cost"));
        if(++Settled==3) Photo(Mark.PhotoName);
        if(Settled<8 || P.cooldown>0 || P.castLock>0 || FScreenshotRequest::IsScreenshotRequested()) break;
        if(Attempt==5)
        {
            Require(P.shots==5 && P.otherAmmo==8 && P.casts==1,TEXT("Four bullets, one swing and one cast"));
            Hold(Key::Ready);
            Go(Step::Dusk);
        }
        else if(++Attempt==4) { Hold(Key::NextSpell); Go(Step::Select); }
        else if(Attempt==5) { Hold(Key::Swap); Go(Step::Approach); }
        else Go(Step::Aim);
        break;
    case Step::Select:
        if(Frames<5) break;
        Require(P.spell==1 && !P.coat,TEXT("Binding Coal spark clears prior feedback"));
        Go(Step::Aim);
        break;
    case Step::Approach:
        if(P.switching>0 || Frames<6) break;
        Require(P.melee() && !P.coat,TEXT("Draw axe"));
        if(Walk(O::BladeY)) Go(Step::Aim);
        break;
    case Step::Dusk:
        if(Game->phase!=Phase::Night || Game->twilight<.72f) break;
        Require(!Game->yardActive() && !P.coat && !Game->yard(0),TEXT("Dusk ends target practice"));
        Photo(TEXT("08-Dusk"));
        Go(Step::Finish);
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==8,TEXT("Expected all practice pictures"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARD PASS seed %u rifle 32/48/64/32, spell 40, axe 76, no rewards, dusk, 8 screenshots"),Seed);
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
