#include "WatchMailStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "MailRun.h"
#include "WatchGuide.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchMailStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchMailStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("nullrhi")) &&
        !FParse::Param(Args,TEXT("WatchPracticeStudy")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchSurvival")) && !FParse::Param(Args,TEXT("WatchControls")) &&
        !FParse::Param(Args,TEXT("WatchJourneyStudy")) && !FParse::Param(Args,TEXT("WatchBondStudy")) &&
        !FParse::Param(Args,TEXT("WatchMotionStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchBenchmark")) &&
        !FParse::Param(Args,TEXT("WatchGallery")) && !FParse::Param(Args,TEXT("WatchGaitFilm")) &&
        !FParse::Param(Args,TEXT("WatchScoreStudy")) && !FParse::Param(Args,TEXT("WatchHarvestStudy"));
    return Run;
}

void FWatchMailStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* M=Controller.ViewMatch();
    if (!Party || !M) return;
    namespace Mail=Watch::MailRun;
    namespace Road=Watch::Road;
    using Point=Watch::Wild::Point;
    using Kit=Watch::FieldSlate;
    using Stage=EStep;
    using Key=EWatchKey;
    using Page=EWatchPage;
    constexpr int32 Bench=-1, ThroughTown=-2, Uphill=-3, Downhill=-4, Reward=-5;
    const auto& P=M->players[0];
    const auto* Stop=Route.IsValidIndex(Leg) ? &Route[Leg] : nullptr;
    const int32 Task=Stop ? Stop->Task : INDEX_NONE;
    const bool Inbound=Task==Downhill || Task==Mail::Return || Task==Reward;
    const bool InGuide=Task==Mail::Closed;
    const bool InChart=Task==Mail::First || Task==Mail::Pouch;
    const auto Need=[&](bool Good,const TCHAR* Why)
    {
        if (Good || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH MAIL failed step=%d leg=%d task=%d mail=%d frame=%d reason=%s seed=%u xyz=%.2f,%.2f,%.2f yaw=%.1f posture=%.2f page=%d guide=%d slate=%d entry=%d parts=%d charges=%d shots=%d"),
            int32(Step),Leg,Task,M->mail,Frames,Why,M->seed,P.x,P.y,P.z,P.yaw,P.crouch,
            int32(Party->Page),Party->Codex,Party->SlatePage,Party->SlateEntry,P.slate.upgrades,P.charges,P.shots);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Stage Next) { Step=Next; Frames=0; Age=HeldStill=0; };
    const auto Advance=[&]() { ++Leg; Go(Leg==Route.Num() ? Stage::Finish : Stage::Walk); };
    const auto Showing=[&](Page Desired)
    { return Party->Page==Desired && bool(Controller.bShowMouseCursor)==(Desired!=Page::Play); };
    const auto Photo=[&](const TCHAR* Name)
    {
        Need(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous capture still pending"));
        if (bDone) return;
        Captures.Add(Directory/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    TArray<FKey,TInlineAllocator<4>> Buttons;
    const auto Press=[&](Key Action) { Buttons.AddUnique(Party->Keys[Action]); };
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Look=[&](FRotator Desired)
    {
        const FRotator From=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-From.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-From.Pitch));
        const auto Move=[&](const FKey& Axis,float Degrees)
        {
            if (FMath::Abs(Degrees)<.022f) return;
            const float Amount=FMath::Clamp(.8f*Degrees/(.115f*Party->LookScale()),-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Move(EKeys::MouseX,DX);
        Move(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.2f && FMath::Abs(DY)<.2f;
    };

    ++Frames;
    const float Dt=FMath::Clamp(DeltaTime,0.f,.25f);
    Age+=Dt;
    Need(Age<28.f,TEXT("Input step timed out"));
    Need(M->count()==1 && P.active && !Party->Online() && !Party->InStory() &&
        M->day==1 && M->phase==Watch::Phase::Day && P.hp==100 && !P.quest && P.armed() &&
        !P.shots && !P.casts && !P.letters && !P.memories && !M->relics && !M->hornUsed && !M->recall,
        TEXT("Solo daylight trip without voting, combat or tutorial rewards"));
    if (Step>=Stage::Walk)
    {
        Need(Seed && Seed==M->seed && M->wood==2 && M->ripe && !M->stores.pack() && !P.weapon &&
            P.ammo==Watch::Magazine && P.slate.valid() && P.charges==8*int32(P.talked>0)-
            2*int32(P.slate.has(Kit::Device))-2*int32(P.slate.has(Kit::Chart)),
            TEXT("Only Mira's allowance and the parts bought at the beacon"));
        if (Step<Stage::Open || Step>=Stage::Finish) Need(Showing(Page::Play),TEXT("Return to first person"));
        if (Step!=Stage::Finish) Need(Stop!=nullptr,TEXT("Route exhausted"));
        if (P.outside())
        {
            FarX=FMath::Max(FarX,P.x);
            Need(M->mail>=Mail::First && FMath::Abs(P.y-Road::center(P.x))<=Road::width(P.x)+.002f,
                TEXT("Stay on the open road"));
            if (P.sprinting) bRunning=true;
            const float Offset=FMath::Abs(P.y-Road::center(P.x));
            if (FMath::Abs(P.x-Road::DuckX)<.58f)
            {
                if (Inbound && Offset>=Road::LogHalfWidth) bPastLog=true;
                if (!Inbound && P.crouch>.82f && Offset<1.f) bUnder=true;
            }
            if (FMath::Abs(P.x-Road::JumpX)<.56f)
            {
                if (Inbound && Offset>=Road::CartHalfWidth) bPastCart=true;
                if (!Inbound && P.z>=Road::CartHeight && Offset<1.f) bOver=true;
            }
        }
    }
    if (bDone) return;
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    const auto Focus=[&](Point At,float Z)
    {
        const bool bReady=Look(FVector(At.x-P.x,At.y-P.y,Z-P.eyeZ()).Rotation());
        HeldStill=bReady ? HeldStill+Dt : 0.f;
        return HeldStill>.15f;
    };
    const auto Target=[&](int32 Site)
    {
        if (Site==Mail::Closed) return Focus({3,-4},1.41f);
        if (Site==Reward) return Focus({.388f,.67f},1.03f);
        if (Site==ThroughTown) return Focus(Mail::Post,1.32f);
        if (Site==Uphill || Site==Downhill)
        {
            const float X=P.x+(Inbound ? -21.f : 14.f);
            return Focus({X,Road::center(X)},.57f);
        }
        const float Height=Site==Mail::First ? 1.12f : Site==Mail::Second ? 1.14f :
                           Site==Mail::Pouch ? 1.18f : 1.2f;
        return Focus(Mail::spot(Seed,Site),Height);
    };

    switch (Step)
    {
    case Stage::Title:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Mail"));
            Need(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Screenshot directory"));
        }
        if (Frames<42) break;
        Need(Showing(Page::Welcome),TEXT("Title screen"));
        Buttons.Add(EKeys::N);
        Go(Stage::NewGame);
        break;
    case Stage::NewGame:
        if (Frames<5) break;
        Need(Showing(Page::NewGame),TEXT("New game menu"));
        Seed=Party->WorldSeed;
        Buttons.Add(EKeys::D);
        Go(Stage::Town);
        break;
    case Stage::Town:
    {
        if (Frames<12) break;
        Need(Showing(Page::Play) && !P.talked && !P.slate.upgrades && !M->mail,TEXT("Fresh seeded start"));
        const auto Shoulder=[&](int32 Site)
        {
            const auto Mark=Mail::spot(Seed,Site);
            const float Center=Road::center(Mark.x);
            return FLeg{Mark.x,Center+(Mark.y>Center ? 1.f : -1.f)*(Road::width(Mark.x)-1.25f),Site};
        };
        Route={{2.34f,-2.51f,Mail::Closed},{1.78f,-.19f,Bench},{22.6f,0,ThroughTown},
            {30.67f,-1.14f,Mail::Offered},{54.6f,Road::center(54.6f),Uphill},
            Shoulder(Mail::First),Shoulder(Mail::Second),Shoulder(Mail::Pouch),
            {51.5f,Road::center(51.5f),Downhill},{30.67f,-1.14f,Mail::Return},{2.17f,.22f,Reward}};
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MAIL BEGIN seed=%u route=%.2f,%.2f,%.2f"),
            Seed,Route[5].X,Route[6].X,Route[7].X);
        Go(Stage::Walk);
        break;
    }
    case Stage::Walk:
    {
        if (!Look(FRotator(-4,Inbound ? 180.f : 0.f,0))) break;
        const float Sign=Inbound ? -1.f : 1.f;
        const float DX=Stop->X-P.x;
        const float Remaining=FMath::Abs(DX);
        const float LookX=P.x+Sign*FMath::Clamp(Dt*8.5f+.51f,.82f,1.52f);
        const float Tol=FMath::Clamp(Dt*3.1f,.14f,.209f);
        float AimY=Stop->Y;
        if (Remaining>4.8f)
        {
            AimY=Road::center(LookX);
            if (Inbound)
            {
                // Return along the high shoulder of both barriers. On the
                // way out we actually duck under the log and vault the cart.
                const float Verge=Road::ramp(LookX,81.f,87.f)*(1.f-Road::ramp(LookX,119.f,126.f));
                AimY+=2.21f*Verge;
            }
        }
        const float DY=AimY-P.y;
        if (FMath::Abs(DX)>Tol) Press(DX*Sign>0 ? Key::Forward : Key::Backward);
        if (FMath::Abs(DY)>Tol) Press(DY*Sign>0 ? Key::Right : Key::Left);
        if (Buttons.IsEmpty())
        {
            Go(Stage::Settle);
            break;
        }
        const bool Crawl=Task==Mail::Second && P.x>Road::DuckX-2.86f && P.x<Road::DuckX+1.35f;
        const bool Vault=Task==Mail::Pouch && P.x>Road::JumpX-5.2f && P.x<Road::JumpX+1.8f;
        if (Crawl || (Remaining<1.28f && FMath::Abs(DY)<1.34f)) Press(Key::Crouch);
        else if (!Vault && Remaining>4.9f) Press(Key::Sprint);
        if (Vault)
        {
            const float Gap=Road::JumpX-P.x;
            if (JumpAt<0 && Gap<=1.81f)
            {
                if (Gap<1.25f || FMath::Abs(P.y-Road::center(P.x))>.95f) Go(Stage::BackUp);
                else { Press(Key::Jump); JumpAt=M->clock; }
            }
            if (JumpAt>=0)
            {
                Peak=FMath::Max(Peak,P.z);
                if (Gap>-.75f && M->clock-JumpAt>1.14f) Go(Stage::BackUp);
            }
        }
        break;
    }
    case Stage::BackUp:
        // A long offscreen render frame can straddle the whole takeoff
        // window. Back up with the normal movement key and take another run.
        if (P.x>Road::JumpX-4.1f) Press(Key::Backward);
        else
        {
            Need(++Retries<=2,TEXT("Could not clear the tailgate"));
            Peak=0; JumpAt=-1.f;
            Go(Stage::Walk);
        }
        break;
    case Stage::Settle:
        if (Age<.29f || P.crouch>.01f || P.sprinting || P.z>0) break;
        if (Task==Bench)
        {
            Need(Kit::atBeacon(P.x,P.y) && P.charges==8,TEXT("Back at the beacon with Mira's charges"));
            Go(Stage::Open);
            break;
        }
        if (!Target(Task)) break;
        if (Task<0)
        {
            if (Task==ThroughTown)
                Need(M->mail==Mail::Offered && !P.outside(),TEXT("Optional job before the striped poles"));
            if (Task==Uphill || Task==Downhill)
                Need(P.outside() && M->mail==(Inbound ? Mail::Return : Mail::First),
                    TEXT("Road unlocked in both directions"));
            if (Task==Reward)
                Need(M->mail==Mail::Delivered && Kit::atBeacon(P.x,P.y),TEXT("Posthorn at the beacon"));
            Photo(Task==ThroughTown ? TEXT("04-Striped-Posts") : Task==Uphill ? TEXT("07-Gorge") :
                  Task==Downhill ? TEXT("16-Way-Home") : TEXT("20-Posthorn"));
            Advance();
            break;
        }
        Need(Task==M->mail && P.armed(),TEXT("Approach stops in the assigned order"));
        if (Task>Mail::Closed)
        {
            Need(M->postNearby(0) && M->hud(0).prompt==Mail::prompt(Task),TEXT("Correct E prompt at this stop"));
            Need((Task>=Mail::First && Task<=Mail::Pouch)==P.outside(),TEXT("Postbox in Mercy, stops in the gorge"));
            const TCHAR* Views[]={TEXT("05-Postbox"),TEXT("08-Letter"),TEXT("11-Wire-Reel"),
                                  TEXT("13-Pouch"),TEXT("17-Hand-In")};
            Photo(Views[Task-1]);
        }
        Go(Stage::Interact);
        break;
    case Stage::Interact:
        if (Frames<3) break;
        Need(M->mail==Task && (Task==Mail::Closed ? !P.talked : M->postNearby(0)),TEXT("Unchanged stop before E"));
        Press(Key::Use);
        Go(Stage::Receipt);
        break;
    case Stage::Receipt:
    {
        if (Age<.2f || Frames<4) break;
        Need(M->mail==Task+1 && P.noticeTime>0 && P.talked==1,TEXT("A single use moves to the next stop"));
        if (Task>Mail::Closed)
        {
            Need(M->hud(0).notice==Mail::discovery(Seed,M->mail) && !M->postNearby(0),
                TEXT("The new shared letter is visible and cannot be collected twice"));
            const float Ahead=P.x+(Task>=Mail::Pouch ? -10.f : 10.f);
            if (!Focus({Ahead,Road::center(Ahead)},.94f)) break;
        }
        else Need(P.charges==8 && !M->hud(0).notice.empty(),TEXT("Mira keeps her normal gift and dialogue"));
        const TCHAR* Receipts[]={TEXT("01-Mira"),TEXT("06-Junes-Note"),TEXT("09-Childs-Letter"),
            TEXT("12-Orra"),TEXT("14-Junes-Log"),TEXT("18-Call-And-Answer")};
        ++Uses;
        Photo(Receipts[Task]);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MAIL STOP mail=%d x=%.2f y=%.2f prompt=%d charges=%d"),
            M->mail,P.x,P.y,int32(Task>Mail::Closed),P.charges);
        if (InGuide || InChart || Task==Mail::Return) Go(Stage::Open); else Advance();
        break;
    }
    case Stage::Open:
        if (Frames<4) break;
        Need(Showing(Page::Play),TEXT("Open a page from the field"));
        Press(InGuide ? Key::Guide : Key::Slate);
        Go(Stage::Select);
        break;
    case Stage::Select:
        if (Frames<4) break;
        Need(Showing(InGuide ? Page::Guide : Page::Slate),TEXT("Bound field menu key"));
        if (InGuide)
        {
            Need(Party->Codex==Watch::FieldGuide::Approach,TEXT("First field guide page"));
            Buttons.Add(EKeys::Left);
            Go(Stage::Page);
        }
        else if (Task==Bench)
        {
            Need(!P.slate.upgrades && !Party->SlatePage,TEXT("Unfitted slate workbench"));
            Buttons.Add(EKeys::Q);
            Go(Stage::Fit);
        }
        else
        {
            Buttons.Add(InChart ? EKeys::Two : EKeys::Four);
            Go(InChart ? Stage::Page : Stage::NextEntry);
        }
        break;
    case Stage::Fit:
        if (Frames<4) break;
        Need(Showing(Page::Slate) && P.slate.upgrades==Kit::Device && P.charges==6,
            TEXT("Paid two charges for the body"));
        Buttons.Add(EKeys::E);
        Go(Stage::Page);
        break;
    case Stage::NextEntry:
        if (Frames<4) break;
        Need(Showing(Page::Slate) && Party->SlatePage==3 && !Party->SlateEntry,TEXT("Keyboard journal tab"));
        Buttons.Add(EKeys::Left);
        Go(Stage::Page);
        break;
    case Stage::Page:
        if (Frames<5) break;
        Need(Showing(InGuide ? Page::Guide : Page::Slate),TEXT("Field page remains visible"));
        if (InGuide)
        {
            Need(Party->Codex==Watch::FieldGuide::Pickup,TEXT("Guide left wraps to The Last Pickup"));
            bGuide=true;
            Photo(TEXT("02-Guide"));
        }
        else
        {
            Need(P.slate.upgrades==(Kit::Device|Kit::Chart) && P.charges==4 && P.slate.visited,
                TEXT("Chart fitted with no extra supplies"));
            if (Task==Bench) Photo(TEXT("03-Fitted-Chart"));
            else if (InChart)
            {
                Need(Party->SlatePage==1 && P.outside() && M->mail==Task+1,
                    TEXT("Off-grid chart at an opened stop"));
                ++Charts;
                Photo(Task==Mail::First ? TEXT("10-One-Postmark") : TEXT("15-Three-Postmarks"));
            }
            else
            {
                Need(M->mail==Mail::Delivered && Party->SlatePage==3 && Party->SlateEntry==11,
                    TEXT("Handwritten mail history after delivery"));
                bJournal=true;
                Photo(TEXT("19-Journal"));
            }
        }
        Go(Stage::Close);
        break;
    case Stage::Close:
        if (Frames<4) break;
        Buttons.Add(EKeys::Escape);
        Go(Stage::Resume);
        break;
    case Stage::Resume:
        if (Frames<4) break;
        Need(Showing(Page::Play),TEXT("Escape returns to the same day"));
        Advance();
        break;
    case Stage::Finish:
        if (Frames<6) break;
        Need(Uses==6 && M->mail==Mail::Delivered && FarX>121.f && P.x<3.f && bRunning &&
            bUnder && bOver && Peak>=Road::CartHeight && bPastCart && bPastLog &&
            bGuide && bJournal && Charts==2 && Captures.Num()==20,
            TEXT("Full road, both barrier techniques, guide, journal and charts"));
        for (const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if (Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if (Age<6.f) return;
            Need(false,TEXT("Missing or stale mail screenshot"));
            break;
        }
        if (bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MAIL PASS seed=%u interactions=%d far=%.2f jump=%.3f crouch=1 bypass=2 guide=1 charts=%d journal=11 charges=%d screenshots=%d"),
            Seed,Uses,FarX,Peak,Charts,P.charges,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Send=[&](const FKey& Button,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    for (const auto& K:Held) if (!Buttons.Contains(K)) Send(K,false);
    for (const auto& K:Buttons) if (!Held.Contains(K)) Send(K,true);
    Held.Reset();
    Held.Append(Buttons);
}
#endif
