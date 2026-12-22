#include "WatchBondStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "FoxTraining.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchBondStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchBondStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchGaitFilm")) && !FParse::Param(Args,TEXT("WatchScoreStudy"));
    return Run;
}

void FWatchBondStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Match=Controller.ViewMatch();
    if (!Party || !Match) return;
    const auto& P=Match->players[0];
    const auto& Fox=Match->fox;
    const auto Perks=Watch::FoxTraining::skills(Fox);
    using Step=EStage;
    using Key=EWatchKey;
    using Page=EWatchPage;
    using Phase=Watch::Phase;
    const auto Require=[&](bool Good,const TCHAR* Why)
    {
        if (Good || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH BOND failed stage %d frame %d: %s | page %d seed %u day %d phase %d hp %.0f beacon %.0f xy %.2f %.2f kills %d shots %d owner %d guard %d scout %d points %d bell %d"),
            int32(Stage),Frames,Why,int32(Party->Page),Match->seed,Match->day,int32(Match->phase),
            P.hp,Match->core,P.x,P.y,P.kills,P.shots,Fox.owner,Fox.guard,Fox.scout,Fox.points,int32(Fox.bell));
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Step To)
    {
        UE_LOG(LogTemp,Display,TEXT("Lastwatch bond %d -> %d at %.1f, rank %d, seed %u"),
            int32(Stage),int32(To),Match->clock,Perks.rank,Match->seed);
        Stage=To;
        Frames=0;
        Elapsed=0;
    };
    const auto Photo=[&](const TCHAR* Name)
    {
        Require(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous photo did not drain"));
        if (bDone) return;
        Captures.Add(Directory / (FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    const auto At=[&](Page Desired)
    {
        return Party->Page==Desired && bool(Controller.bShowMouseCursor)==(Desired!=Page::Play);
    };
    TArray<FKey,TInlineAllocator<5>> Keys;
    const auto Raw=[&](const FKey& Button){ Keys.AddUnique(Button); };
    const auto Hold=[&](Key Action){ Raw(Party->Keys[Action]); };
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Aim=[&](const FVector& Vector)
    {
        const FRotator Desired=Vector.Rotation(), Now=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-Now.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-Now.Pitch));
        const auto Mouse=[&](const FKey& Axis,float Offset)
        {
            if (FMath::Abs(Offset)<.025f) return;
            const float Amount=FMath::Clamp(.78f*Offset/(.115f*Party->LookScale()),-180.f,180.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Mouse(EKeys::MouseX,DX);
        Mouse(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.18f && FMath::Abs(DY)<.18f;
    };

    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed<(Stage==Step::Night ? 75.f : 25.f),TEXT("Stage deadline exceeded"));
    Require(Match->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("Expected one offline watcher"));
    Require(Match->phase!=Phase::Lost && Match->phase!=Phase::Won && P.hp>0,TEXT("The watcher or beacon fell"));
    if (Stage>Step::Town) Require(Match->seed && Match->seed==Party->WorldSeed && !P.quest,TEXT("Seeded town continuity"));
    if (Stage>Step::Open) Require(Fox.owner==0 && Watch::FoxTraining::valid(Fox),TEXT("Training persisted"));
    if (bDone) return;

    switch (Stage)
    {
    case Step::Welcome:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Bond"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Create screenshot directory"));
            Require(Party->Keys[Key::Bond]==EKeys::C && Party->Keys[Key::Guard]==EKeys::G &&
                Party->Keys[Key::Scout]==EKeys::H,TEXT("Expected isolated default controls"));
        }
        if (Frames==42)
        {
            Require(At(Page::Welcome),TEXT("Title screen"));
            Raw(EKeys::N);
            Go(Step::Town);
        }
        break;
    case Step::Town:
        if (Frames<5) break;
        Require(At(Page::NewGame),TEXT("New game"));
        Raw(EKeys::D);
        Go(Step::Approach);
        break;
    case Step::Approach:
        if (Frames<8) break;
        Require(At(Page::Play),TEXT("Town start"));
        if (P.x<2.85f) Hold(Key::Forward);
        if (P.y>-3.15f) Hold(Key::Left);
        if (Keys.IsEmpty()) Go(Step::Refuse);
        break;
    case Step::Refuse:
        if (Frames<9) break;
        Require(FMath::Square(P.x-4.3f)+FMath::Square(P.y+3.f)<5.9f && !P.talked,TEXT("Reached Pip before talking"));
        Raw(EKeys::C);
        Go(Step::Talk);
        break;
    case Step::Talk:
        if (Frames<5) break;
        Require(At(Page::Play) && Fox.owner==-1 && !Fox.points,TEXT("Mira must introduce Pip"));
        Hold(Key::Use);
        Go(Step::Bond);
        break;
    case Step::Bond:
        if (Frames<5) break;
        Require(P.talked==1 && P.charges>=8 && At(Page::Play),TEXT("Mira conversation"));
        Raw(EKeys::C);
        Go(Step::Open);
        break;
    case Step::Open:
        if (Frames<5) break;
        Require(At(Page::Play) && Fox.owner==0 && Fox.points==1 && !Perks.rank,TEXT("First C bonds without opening"));
        Raw(EKeys::C);
        Go(Step::First);
        break;
    case Step::First:
        if (Frames==5)
        {
            Require(At(Page::Pip) && Fox.points==1,TEXT("Second C opens training"));
            Photo(TEXT("01-Bond"));
        }
        if (Frames==12) { Raw(EKeys::G); Go(Step::Guard); }
        break;
    case Step::Guard:
        if (Frames==5)
        {
            Require(At(Page::Pip) && Perks.beacon==3 && Fox.guard==1 && !Fox.scout && !Fox.points,
                TEXT("Guard I for one point"));
            Photo(TEXT("02-Guard"));
        }
        if (Frames==12) { Raw(EKeys::H); Go(Step::Close); }
        break;
    case Step::Close:
        if (Frames<5) break;
        Require(At(Page::Pip) && !Fox.scout && !Fox.points,TEXT("A second key cannot overspend"));
        Raw(EKeys::C);
        Go(Step::Beacon);
        break;
    case Step::Beacon:
        if (Frames<5) break;
        Require(At(Page::Play),TEXT("C closes training"));
        if (P.y<-.25f) Hold(Key::Right);
        else Go(Step::Stand);
        break;
    case Step::Stand:
    case Step::Dusk:
        if (Frames<9 || P.reload>0) break;
        Require(At(Page::Play) && !Fox.points && Match->phase==Phase::Day,TEXT("Ready for night"));
        WatchDay=Match->day;
        BeforeKills=P.kills;
        BeforeCharges=P.charges;
        Hold(Key::Ready);
        Go(Step::Night);
        break;
    case Step::Night:
    {
        if (Frames==1) Require(Match->phase==Phase::Night && P.charges==BeforeCharges+Perks.charges,
            TEXT("One dusk supply for the keeper"));
        if (Match->phase==Phase::Day)
        {
            Require(Match->day==WatchDay+1 && Fox.points==1 && Perks.rank==WatchDay &&
                Fox.bell && P.kills>BeforeKills && Match->core==100,TEXT("Real dawn, one point, clean defense and bell"));
            Go(WatchDay==1 ? Step::Remap : Step::Dawn);
            break;
        }
        Require(!Watch::FoxTraining::scent(*Match,0),TEXT("No daytime scent during combat"));
        if (P.rank>P.power+P.speed+1) Hold(Key::Power);
        // Track each weak point in the foe's own facing. Only mouse events
        // steer the rifle. Ammo, firing cadence and hits run in the game.
        const Watch::Enemy* Target=nullptr;
        float Best=34.f*34.f;
        for (const auto& Foe : Match->enemies)
        {
            if (!Foe.alive) continue;
            const float Range=FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y);
            if (Range<Best) { Best=Range; Target=&Foe; }
        }
        if (!Target) break;
        const auto Mark=Watch::Weak[Target->kind];
        const float Radians=FMath::DegreesToRadians(Target->yaw);
        const float C=FMath::Cos(Radians),S=FMath::Sin(Radians);
        const FVector Ray(Target->x-P.x+C*Mark.x-S*Mark.y,Target->y-P.y+S*Mark.x+C*Mark.y,Mark.z-P.eyeZ());
        if (Aim(Ray) && P.cooldown<=0 && P.reload<=0) Hold(Key::Shoot);
        break;
    }
    case Step::Remap:
    {
        // Use the actual key capture UI. ApplyOptions in unattended mode
        // only changes the current instance and never saves user settings.
        static const FKey Events[]={EKeys::Escape,EKeys::O,EKeys::K,EKeys::Tab,EKeys::Tab,
            EKeys::Five,EKeys::J,EKeys::Six,EKeys::K,EKeys::Seven,EKeys::L,EKeys::Escape,EKeys::Enter,EKeys::Escape};
        if (Frames<8 || (Frames-8)%5) break;
        const int32 Event=(Frames-8)/5;
        if (Event<UE_ARRAY_COUNT(Events))
        {
            if (Event==6 || Event==8 || Event==10)
                Require(Party->Capturing() && At(Page::Keys),TEXT("Capture companion binding"));
            Raw(Events[Event]);
            break;
        }
        Require(At(Page::Play) && Party->Keys[Key::Bond]==EKeys::J && Party->Keys[Key::Guard]==EKeys::K &&
            Party->Keys[Key::Scout]==EKeys::L && Party->Keys.Format("G   Guard  H   Scout")==TEXT("K   Guard  L   Scout"),
            TEXT("Applied remapping and dynamic HUD prompts"));
        Raw(EKeys::C);
        Go(Step::OldBond);
        break;
    }
    case Step::OldBond:
        if (Frames<5) break;
        Require(At(Page::Play) && Fox.points==1,TEXT("Old bond key released"));
        Hold(Key::Bond);
        Go(Step::NewBond);
        break;
    case Step::NewBond:
        if (Frames==5)
        {
            Require(At(Page::Pip) && Fox.points==1 && Perks.chill==2,TEXT("Dawn page shows learned bell perk"));
            Photo(TEXT("03-Remapped"));
        }
        if (Frames==12) { Raw(EKeys::H); Go(Step::OldScout); }
        break;
    case Step::OldScout:
        if (Frames<5) break;
        Require(Fox.points==1 && !Fox.scout,TEXT("Old Scout key cannot spend"));
        Hold(Key::Scout);
        Go(Step::Scout);
        break;
    case Step::Scout:
        if (Frames==5)
        {
            Require(At(Page::Pip) && !Fox.points && Fox.scout==1 && Perks.trail && Perks.charges==4 &&
                Watch::FoxTraining::scent(*Match,0),TEXT("Scout I and Trail Nose at the first dawn"));
            Photo(TEXT("04-Trail"));
        }
        if (Frames==12) { Raw(EKeys::Escape); Go(Step::Trail); }
        break;
    case Step::Trail:
    {
        if (Frames<4) break;
        const auto To=Match->map.relics[0];
        if (Aim(FVector(To.x-P.x,To.y-P.y,.68f-P.eyeZ()))) Go(Step::Field);
        break;
    }
    case Step::Field:
        if (Frames<12 || P.noticeTime>0) break;
        Require(At(Page::Play) && !P.slate.upgrades && !Match->relics &&
            Match->hud(0).training.find("Straight ahead")!=std::string::npos,
            TEXT("The in-world bearing tracks the camera without revealing the chart"));
        Photo(TEXT("05-Field"));
        Go(Step::Dusk);
        break;
    case Step::Dawn:
        if (Frames<8) break;
        Require(At(Page::Play) && Fox.points==1 && Perks.rank==2,TEXT("Final point earned"));
        Raw(EKeys::G);
        Go(Step::LastPoint);
        break;
    case Step::LastPoint:
        if (Frames<5) break;
        Require(Fox.points==1 && Fox.guard==1,TEXT("Old Guard key released outside menus"));
        Hold(Key::Guard);
        Go(Step::Holdfast);
        break;
    case Step::Holdfast:
        if (Frames<5) break;
        Require(At(Page::Play) && !Fox.points && Fox.guard==2 && Perks.gate==2 && Perks.delay==.5f &&
            Perks.trail && !Perks.energy,TEXT("Remapped quick key unlocked only Holdfast"));
        Hold(Key::Bond);
        Go(Step::Return);
        break;
    case Step::Return:
        if (Frames==5)
        {
            Require(At(Page::Pip) && Perks.rank==3 && Fox.bell,TEXT("Completed tree and unique item"));
            Photo(TEXT("06-Holdfast"));
        }
        if (Frames==12) Hold(Key::Scout);
        if (Frames==17) { Hold(Key::Bond); Go(Step::Finish); }
        break;
    case Step::Finish:
        if (Frames<12 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(At(Page::Play) && !Fox.points && Fox.scout==1 && Fox.guard==2 && Captures.Num()==6,
            TEXT("Final-page close, retained choice and all six screenshots"));
        for (const auto& File : Captures)
        {
            auto& Files=IFileManager::Get();
            if (Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if (Elapsed<6.f) return;
            Require(false,*File);
            break;
        }
        if (bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH BOND PASS seed %u, quick bond, Guard, two defended nights, bell, rebind, Scout, Trail Nose, Holdfast, spend limits, %d kills and %d screenshots"),
            Match->seed,P.kills,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bDone) return;
    const auto Send=[&](const FKey& Button,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    for (const FKey& Button : Held) if (!Keys.Contains(Button)) Send(Button,false);
    for (const FKey& Button : Keys) if (!Held.Contains(Button)) Send(Button,true);
    Held.Reset();
    Held.Append(Keys);
}
#endif
