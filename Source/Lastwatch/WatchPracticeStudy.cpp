#include "WatchPracticeStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchPracticeStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchPracticeStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("nullrhi")) &&
        !FParse::Param(Args,TEXT("WatchRoomProbe")) && !FParse::Param(Args,TEXT("WatchControls")) &&
        !FParse::Param(Args,TEXT("WatchSurvival")) && !FParse::Param(Args,TEXT("WatchJourneyStudy")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchMotionStudy")) &&
        !FParse::Param(Args,TEXT("WatchArtsStudy")) && !FParse::Param(Args,TEXT("WatchFirstWatch")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchGaitFilm")) && !FParse::Param(Args,TEXT("WatchScoreStudy"));
    return Run;
}

void FWatchPracticeStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Match=Controller.ViewMatch();
    if (!Party || !Match) return;
    const auto& P=Match->players[0];
    const auto& Record=P.practice;
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Stage=EStep;
    constexpr int32 Frost=2;
    const auto Need=[&](bool Good,const TCHAR* Why)
    {
        if (Good || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH PRACTICE failed step %d frame %d: %s | page %d t=%.2f enemies=%d target=%d casts=%d marks=%d ready=%d shots=%d kills=%d impact=%d"),
            int32(Step),Frames,Why,int32(Party->Page),Match->clock,Match->spawned,Target,
            P.casts,Record.marks[Frost],Record.ready,P.shots,P.kills,P.impact);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Stage Next) { Step=Next; Frames=0; Age=0; };
    const auto At=[&](Page Expected)
    { return Party->Page==Expected && bool(Controller.bShowMouseCursor)==(Expected!=Page::Play); };
    const auto Photo=[&](const TCHAR* Name)
    {
        Need(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous screenshot pending"));
        if (bDone) return;
        Captures.Add(Directory/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };

    // Use the same sensitivity and device route as a real first-person input.
    // The match, control rotation, key bindings and UI stay read-only.
    FKey Button;
    const auto Press=[&](Key Action) { Button=Party->Keys[Action]; };
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Look=[&](FRotator Desired)
    {
        const FRotator From=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-From.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-From.Pitch));
        const float Scale=.115f*Party->LookScale();
        const auto Move=[&](const FKey& Axis,float Degrees)
        {
            if (FMath::Abs(Degrees)<.022f) return;
            const float Amount=FMath::Clamp(.8f*Degrees/Scale,-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Move(EKeys::MouseX,DX);
        Move(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.12f && FMath::Abs(DY)<.12f;
    };
    const auto Aim=[&]()
    {
        const auto& E=Match->enemies[Target];
        // Centre mass, clear of the rib weak spot and both legs.
        return Look(FVector(E.x-P.x,E.y-P.y,.92-P.eyeZ()).Rotation());
    };
    const auto Fresh=[&](int32 Lane)
    {
        // Follow the frontmost actor in a lane, even when a dead slot is reused.
        Target=INDEX_NONE;
        for (int32 I=0; I<Watch::EnemyCount; ++I)
        {
            const auto& E=Match->enemies[I];
            if (E.alive && E.lane==Lane && (Target==INDEX_NONE || E.x<Match->enemies[Target].x)) Target=I;
        }
        if (Target==INDEX_NONE) return false;
        const auto& E=Match->enemies[Target];
        return E.kind==0 && E.hp==60 && !E.chill && !E.burn && !E.crippled;
    };

    ++Frames;
    Age+=FMath::Clamp(DeltaTime,0.f,.25f);
    Need(Age<20.f,TEXT("Input step timed out"));
    Need(Match->count()==1 && !Party->Online() && P.active && !Party->InStory() &&
        P.hp==100 && !P.quest && Match->day==1 && Record.valid() && P.magic.valid(),
        TEXT("Single offline watcher on the first watch"));
    Need(!P.round && !P.lastRound && !P.weapon && !P.charges && !P.power &&
        P.ammo==Watch::Magazine-P.shots,TEXT("Only ordinary starter ammunition"));
    Need(!Record.marks[0] && !Record.marks[1] && !Record.marks[3] && !Record.marks[4],
        TEXT("A different school gained practice"));
    if (Step>=Stage::Town)
        Need(!Match->seed && Match->phase==(Step<=Stage::Vote ? Watch::Phase::Day : Watch::Phase::Night),
            TEXT("Expected the first legacy wave"));
    if (Step>Stage::Vote) Need(P.spell==Frost,TEXT("Rime needle binding lost"));
    if (Step<=Stage::CheckMiss)
        Need(!Record.marks[Frost] && Record.ready==-1 && !P.shots,TEXT("Practice before a useful cast"));
    if (Step>=Stage::ReadyHud)
        Need(Record.marks[Frost]==3 && P.casts==4 && P.kills==2,TEXT("Earned marks and cast count"));
    if (Step>=Stage::ReadyHud && Step<Stage::Spent)
        Need(Record.ready==Frost,TEXT("Deep frost spent before a weapon hit"));
    if (Step>Stage::Spent)
        Need(Record.ready==-1,TEXT("Deep frost rearmed without another useful cast"));
    if (bDone) return;

    switch (Step)
    {
    case Stage::Title:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Practice"));
            Need(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Screenshot directory"));
        }
        if (Frames<42) break;
        Need(At(Page::Welcome),TEXT("Welcome screen"));
        Button=EKeys::N;
        Go(Stage::NewGame);
        break;
    case Stage::NewGame:
        if (Frames<5) break;
        Need(At(Page::NewGame),TEXT("New game menu"));
        Button=EKeys::W;
        Go(Stage::Town);
        break;
    case Stage::Town:
        if (Frames<10) break;
        Need(At(Page::Play) && !P.spell && !P.casts,TEXT("A new watcher starts with Lamplight"));
        Press(Key::Arts);
        Go(Stage::OpenBook);
        break;
    case Stage::OpenBook:
        if (Frames<4) break;
        Need(At(Page::Arts) && !Party->ChosenArt,TEXT("Open Spellbook"));
        Button=EKeys::Three;
        Go(Stage::Bind);
        break;
    case Stage::Bind:
        if (Frames<4) break;
        Need(At(Page::Arts) && Party->ChosenArt==Frost && !P.spell,TEXT("Select Rime needle"));
        Button=EKeys::Enter;
        Go(Stage::Vote);
        break;
    case Stage::Vote:
        if (Frames<4) break;
        Need(At(Page::Play) && P.spell==Frost && !P.casts,TEXT("Bind then return to play"));
        Press(Key::Ready);
        Go(Stage::MissCast);
        break;
    case Stage::MissCast:
        if (!Look(FRotator(12,0,0))) break;
        Press(Key::Cast);
        Go(Stage::CheckMiss);
        break;
    case Stage::CheckMiss:
        Need(P.casts==1 && P.lastSpell==Frost && !P.castHit && P.magic.cooldown>0 &&
            P.magic.energy<100,TEXT("A missed cast spends light and earns no mark"));
        Go(Stage::Train);
        break;
    case Stage::Train:
    {
        // Finish the first two wounded skeletons to clear both lanes for two
        // later control shots. Neither shot may prime or spend an effect.
        constexpr int32 Lanes[]={1,0,2};
        Need(Record.marks[Frost]==Hits && Record.ready==-1 && P.shots==Hits && P.kills==Hits,
            TEXT("Practice must persist between direct hits"));
        if (!Fresh(Lanes[Hits]) || !Aim() || P.castLock>0 || P.cooldown>0 || P.magic.cooldown>0) break;
        Press(Key::Cast);
        Go(Stage::CheckCast);
        break;
    }
    case Stage::CheckCast:
    {
        const auto& E=Match->enemies[Target];
        ++Hits;
        Need(P.casts==Hits+1 && P.castHit && P.lastSpell==Frost && P.magic.cooldown>0 &&
            E.alive && E.hp<60 && E.chill>3 && Record.marks[Frost]==Hits &&
            Record.ready==(Hits==3 ? Frost : -1),TEXT("One useful cast must grant exactly one mark"));
        if (bDone) return;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH PRACTICE CAST lane=%d marks=%d ready=%d light=%d"),
            E.lane,Hits,Record.ready,P.magic.energy);
        Go(Hits==3 ? Stage::ReadyHud : Stage::FinishFoe);
        break;
    }
    case Stage::FinishFoe:
        if (!Aim() || P.castLock>0 || P.cooldown>0) break;
        Press(Key::Shoot);
        Go(Stage::ConfirmKill);
        break;
    case Stage::ConfirmKill:
        if (P.shots<Hits) break;
        Need(P.shots==Hits && P.kills==Hits && P.impact==2,TEXT("Clear the wounded skeleton"));
        Go(Stage::Train);
        break;
    case Stage::ReadyHud:
        if (P.castLock>0 || Frames<4) break;
        Need(At(Page::Play),TEXT("Ready HUD"));
        Photo(TEXT("01-Ready"));
        Go(Stage::OpenAgain);
        break;
    case Stage::OpenAgain:
        if (FScreenshotRequest::IsScreenshotRequested() || Frames<4) break;
        Press(Key::Arts);
        Go(Stage::ReadyBook);
        break;
    case Stage::ReadyBook:
        if (Frames<5) break;
        Need(At(Page::Arts) && Party->ChosenArt==Frost,TEXT("Spellbook reopens at the mastered school"));
        Photo(TEXT("02-Spellbook"));
        Go(Stage::CloseBook);
        break;
    case Stage::CloseBook:
        if (FScreenshotRequest::IsScreenshotRequested() || Frames<4) break;
        Button=EKeys::Escape;
        Go(Stage::MissShot);
        break;
    case Stage::MissShot:
        if (Frames<3) break;
        Need(At(Page::Play) && P.shots==2,TEXT("Closing the book preserves Deep frost"));
        if (!Look(FRotator(12,0,0))) break;
        Press(Key::Shoot);
        Go(Stage::Kept);
        break;
    case Stage::Kept:
        if (P.shots<3) break;
        Need(P.shots==3 && !P.impact,TEXT("An FMJ miss spends a round but keeps Deep frost"));
        if (bDone) return;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH PRACTICE MISS ammo=%d marks=3 ready=%d"),P.ammo,Record.ready);
        Go(Stage::FreshFoe);
        break;
    case Stage::FreshFoe:
        if (!Fresh(1)) break;
        FromX=Match->enemies[Target].x;
        FromTime=Match->clock;
        Go(Stage::Track);
        break;
    case Stage::Track:
    {
        const auto& E=Match->enemies[Target];
        Need(E.alive && E.hp==60 && !E.chill && !E.burn,TEXT("Untouched rifle target"));
        const float Sample=Match->clock-FromTime;
        if (!Aim() || Sample<.45f || P.cooldown>0) break;
        NormalSpeed=(FromX-E.x)/Sample;
        Need(NormalSpeed>2 && NormalSpeed<3,TEXT("Unimpeded skeleton gait"));
        Press(Key::Shoot);
        Go(Stage::Spent);
        break;
    }
    case Stage::Spent:
    {
        if (P.shots<4) break;
        const auto& E=Match->enemies[Target];
        Need(P.shots==4 && P.impact==2 && !P.crit && E.alive && E.hp<60 && !E.crippled &&
            E.chill>3 && E.chill<=3.5f && Record.ready==-1,TEXT("Ordinary torso hit spends Deep frost"));
        Go(Stage::Settle);
        break;
    }
    case Stage::Settle:
    {
        const auto& E=Match->enemies[Target];
        // Ignore the instantaneous shove. Measure the continuing gait once it
        // has settled, using simulation seconds even if PNG readback stalls.
        if (E.recoil.size()>.001f || Frames<3) break;
        Need(At(Page::Play) && E.chill>0,TEXT("Spent HUD while the skeleton is chilled"));
        Photo(TEXT("03-Spent"));
        FromX=E.x;
        FromTime=Match->clock;
        Go(Stage::Measure);
        break;
    }
    case Stage::Measure:
    {
        const auto& E=Match->enemies[Target];
        const float Sample=Match->clock-FromTime;
        if (Sample<.55f) break;
        SlowedSpeed=(FromX-E.x)/Sample;
        Need(E.alive && !E.crippled && E.chill>0 && SlowedSpeed>0 && SlowedSpeed<NormalSpeed*.5f,
            TEXT("Frost must slow actual movement after recoil ends"));
        Go(Stage::ControlShot);
        break;
    }
    case Stage::ControlShot:
        if (!Fresh(0) || !Aim() || P.cooldown>0) break;
        Press(Key::Shoot);
        Go(Stage::ControlHit);
        break;
    case Stage::ControlHit:
    {
        if (P.shots<5) break;
        const auto& E=Match->enemies[Target];
        Need(P.shots==5 && P.impact==2 && E.alive && E.hp<60 && !E.chill && !E.crippled,
            TEXT("An uncharged follow-up must not slow a different fresh skeleton"));
        Go(Stage::Finish);
        break;
    }
    case Stage::Finish:
        if (Frames<6 || FScreenshotRequest::IsScreenshotRequested()) break;
        Need(At(Page::Play) && Captures.Num()==3 && P.shots==5,TEXT("Complete input and photo sequence"));
        for (const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if (Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if (Age<6.f) return;
            Need(false,TEXT("Missing or stale screenshot"));
            break;
        }
        if (bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH PRACTICE PASS casts=%d misses=1 marks=%d readyBefore=2 keptOnMiss=1 spent=1 shots=%d normal=%.3f chilled=%.3f control=1 screenshots=%d"),
            P.casts,Record.marks[Frost],P.shots,NormalSpeed,SlowedSpeed,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bDone || Held==Button) return;
    const auto Send=[&](const FKey& KeyCode,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,KeyCode,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    if (Held.IsValid()) Send(Held,false);
    if (Button.IsValid()) Send(Button,true);
    Held=Button;
}
#endif
