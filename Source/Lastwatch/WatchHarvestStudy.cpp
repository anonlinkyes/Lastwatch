#include "WatchHarvestStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "Reclamation.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchHarvestStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchHarvestStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("nullrhi")) &&
        !FParse::Param(Args,TEXT("WatchPracticeStudy")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchSurvival")) && !FParse::Param(Args,TEXT("WatchControls")) &&
        !FParse::Param(Args,TEXT("WatchJourneyStudy")) && !FParse::Param(Args,TEXT("WatchBondStudy")) &&
        !FParse::Param(Args,TEXT("WatchMotionStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchBenchmark")) &&
        !FParse::Param(Args,TEXT("WatchGallery")) && !FParse::Param(Args,TEXT("WatchGaitFilm")) &&
        !FParse::Param(Args,TEXT("WatchScoreStudy"));
    return Run;
}

void FWatchHarvestStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* M=Controller.ViewMatch();
    if (!Party || !M) return;
    namespace Job=Watch::Reclaim;
    using Stage=EStep;
    using Key=EWatchKey;
    using Page=EWatchPage;
    const auto& P=M->players[0];
    const auto& Goods=M->stores;
    const auto& Tool=Controller.PickTurn;
    constexpr int32 Pass=-1, Gate=Job::Board+1;
    const int32 Site=Route.IsValidIndex(Leg) ? Route[Leg].Site : Pass;
    const bool Pine=Site==Job::Pine, Iron=Site==Job::Vein;
    const auto Need=[&](bool Good,const TCHAR* Why)
    {
        if (Good || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH HARVEST failed step=%d leg=%d expected=%d site=%d frame=%d reason=%s seed=%u xy=%.2f,%.2f yaw=%.1f gear=%d pick=%.2f shots=%d windup=%.3f stages=%d,%d,%d order=%d wood=%d iron=%d charges=%d gate=%d"),
            int32(Step),Leg,Site,M->worksite(0),Frames,Why,M->seed,P.x,P.y,P.yaw,P.weapon,Tool.Turn,
            P.shots,P.windup,Goods.stage[0],Goods.stage[1],Goods.stage[2],Goods.order,M->wood,Goods.iron,P.charges,M->gates[2]);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Stage Next) { Step=Next; Frames=0; Age=HeldStill=0; };
    const auto Advance=[&]()
    {
        ++Leg;
        Uses=0;
        Go(Leg==Route.Num() ? Stage::Finish : Stage::Walk);
    };
    const auto Showing=[&](Page Desired)
    { return Party->Page==Desired && bool(Controller.bShowMouseCursor)==(Desired!=Page::Play); };
    const auto Photo=[&](const TCHAR* Name)
    {
        Need(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous capture still pending"));
        if (bDone) return;
        Captures.Add(Directory/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    // Exercise the actual travel, binding, view and interaction paths. The
    // sites are observations of this seed, not destinations for a teleport.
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
    Need(Age<25.f,TEXT("Input step timed out"));
    Need(M->count()==1 && P.active && !Party->Online() && !Party->InStory() &&
        M->day==1 && M->phase==Watch::Phase::Day && P.hp==100 && !P.quest &&
        M->ripe && !P.talked && !P.casts && !P.letters && !P.memories && !M->relics &&
        Goods.valid() && Goods.delivered==Job::Rest,TEXT("Expected one offline worker and no other sources of supplies"));
    if (Step>=Stage::Walk)
    {
        Need(Showing(Page::Play) && Seed && Seed==M->seed,TEXT("Stay in the selected town"));
        Need(M->wood==2+3*int32(Goods.stage[Job::Pine]==2)-2*int32(M->gates[2]>0) &&
            Goods.iron==2*int32(Goods.stage[Job::Vein]==2)+int32(Goods.stage[Job::Coffer]==2)-int32(M->gates[2]==120) &&
            P.charges==4*int32(Goods.stage[Job::Coffer]==2) && !M->gates[0] && !M->gates[1],
            TEXT("Timber, iron and charges must balance at every step"));
        if (P.weapon==Job::Tool)
            Need(!P.other && P.otherAmmo==Watch::Magazine,TEXT("Stowed rifle remains loaded"));
    }
    if (Iron && Tool.Turn>.01f && Tool.Turn<.99f) bTurning=true;
    if (bDone) return;

    switch (Step)
    {
    case Stage::Title:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Harvest"));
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
        Need(Showing(Page::Play) && !P.weapon && !P.shots && P.other==Job::Tool &&
            !Goods.pack() && !P.charges && M->wood==2,TEXT("Unworked daylight start"));
        const auto Tree=Job::spot(M->map,Job::Pine), Seam=Job::spot(M->map,Job::Vein);
        const auto Chest=Job::spot(M->map,Job::Coffer), Bram=Job::spot(M->map,Job::Board);
        const auto Bank=[](float Y) { return Y+(Y>0 ? -1.46f:1.46f); };
        // Cross the open central road, work along the bank, then return
        // down the east lane. Stay on the field side of the timber line.
        Route={{Tree.x,0,Pass},{Tree.x,Bank(Tree.y),Job::Pine},
            {Seam.x,Bank(Seam.y),Job::Vein},{Seam.x,0,Pass},
            {Chest.x,0,Pass},{Chest.x,Bank(Chest.y),Job::Coffer},
            {Bram.x+.5f,Bank(Chest.y),Pass},{Bram.x+.5f,Bram.y-1.54f,Job::Board},
            {11.7f,6.f,Gate}};
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVEST BEGIN seed=%u tool=%d wood=%d"),Seed,P.other,M->wood);
        Go(Stage::Walk);
        break;
    }
    case Stage::Walk:
    {
        if (!Route.IsValidIndex(Leg)) { Need(false,TEXT("Unknown route leg")); break; }
        if (FScreenshotRequest::IsScreenshotRequested() || !Look(FRotator(-3,0,0))) break;
        const auto& To=Route[Leg];
        const float DX=To.X-P.x,DY=To.Y-P.y;
        const float Tolerance=FMath::Clamp(Dt*3.1f,.145f,.215f);
        if (FMath::Abs(DX)>Tolerance) Press(DX>0 ? Key::Forward:Key::Backward);
        if (FMath::Abs(DY)>Tolerance) Press(DY>0 ? Key::Right:Key::Left);
        if (!Buttons.IsEmpty())
        {
            if (DX*DX+DY*DY<1.2f) Press(Key::Crouch);
        }
        else if (Site==Pass) Advance();
        else Go(Stage::Settle);
        break;
    }
    case Stage::Settle:
        if (Age<.34f || P.crouch>0 || Tool.Turn>.01f) break;
        Need(Site==Gate ? M->worksite(0)<0 : M->worksite(0)==Site,TEXT("Unobstructed access to the selected worksite"));
        if (Pine || Iron)
        {
            // The first probe lacks a tool. At the second, the tool is in
            // hand but the player still faces down the road, past the seam.
            Need(!M->pickReady(0) && (Pine ? P.weapon==0 : P.weapon==Job::Tool &&
                !Job::facing(M->map,Site,P.x,P.y,P.yaw)),TEXT("Initial tool or facing condition"));
            Press(Key::Use);
            Go(Stage::Refuse);
        }
        else Go(Stage::Look);
        break;
    case Stage::Refuse:
        if (Frames<4) break;
        Need(!Goods.stage[Site] && P.shots==Contacts && !P.windup && P.noticeTime>0,
            TEXT("Wrong tool or facing must not start work"));
        if (Pine) { Press(Key::Swap); Go(Stage::Draw); }
        else Go(Stage::Look);
        break;
    case Stage::Draw:
        if (P.switching>0 || P.weapon!=Job::Tool) break;
        Need(P.melee() && P.alternate,TEXT("Q draws the Wood Axe"));
        Go(Stage::Look);
        break;
    case Stage::Look:
    {
        const auto Where=Site==Gate ? Watch::Wild::Point{10.f,6.f}:Job::spot(M->map,Site);
        const float Height=Pine ? 1.06f : Iron ? .62f : Site==Job::Board ? .95f : .54f;
        const auto Ray=FVector(Where.x-P.x,Where.y-P.y,Height-P.eyeZ());
        if (!Look(Ray.Rotation())) { HeldStill=0; break; }
        HeldStill+=Dt;
        if (HeldStill<.36f) break;
        Need(M->pickReady(0)==Iron && Tool.bPick==Iron && (Iron ? Tool.Turn>.99f : Tool.Turn<.01f),
            TEXT("Show the correct side of the tool at rest"));
        if (Pine || Iron)
        {
            Need(Job::facing(M->map,Site,P.x,P.y,P.yaw),TEXT("Face the mark"));
            Photo(Pine ? TEXT("01-Pine"):TEXT("04-Pick"));
            Go(Stage::Pose);
        }
        else Go(Stage::Read);
        break;
    }
    case Stage::Pose:
        if (Frames>=4 && !FScreenshotRequest::IsScreenshotRequested()) Go(Stage::Swing);
        break;
    case Stage::Swing:
        if (P.cooldown>0 || P.windup>0) break;
        Need(M->worksite(0)==Site && Goods.stage[Site]==Uses && P.shots==Contacts,
            TEXT("No extra contact between swings"));
        // Use both paths on each site: E, LMB at the pine, LMB, E at the vein.
        Press(Pine==(Uses==0) ? Key::Use:Key::Shoot);
        bWindup=false;
        Go(Stage::Impact);
        break;
    case Stage::Impact:
    {
        if (P.shots==Contacts) break;
        Need(P.shots==Contacts+1 && P.weapon==Job::Tool && M->worksite(0)==Site,
            TEXT("One normal melee swing"));
        if (P.windup>0)
        {
            Need(Goods.stage[Site]==Uses && !P.impact,TEXT("No supplies before blade contact"));
            bWindup=true;
            break;
        }
        const float HitTime=P.shotDelay()-P.cooldown;
        Need(P.impact==1 && Goods.stage[Site]==Uses+1 && P.aimDistance<=Job::Reach &&
            HitTime>=.129f && HitTime<.13f+FMath::Max(.05f,Dt+.022f),TEXT("Material changes on contact at 130 ms"));
        Need(Tool.bPick==Iron && (Iron ? Tool.Turn>.99f : Tool.Turn<.01f) && M->pickReady(0)==Iron,
            TEXT("Tool face latched through contact"));
        if (bDone) return;
        ++Contacts;
        ++Uses;
        Windups+=int32(bWindup);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVEST CONTACT number=%d site=%d stage=%d age=%.3f pick=%.2f windup=%d timber=%d iron=%d"),
            Contacts,Site,Uses,HitTime,Tool.Turn,int32(bWindup),M->wood,Goods.iron);
        if (Uses==1) Photo(Pine ? TEXT("02-Axe-Contact"):TEXT("05-Pick-Contact"));
        Go(Stage::Recover);
        break;
    }
    case Stage::Recover:
        if (P.cooldown>0 || Age<.57f || FScreenshotRequest::IsScreenshotRequested()) break;
        if (Uses==1) { Go(Stage::Swing); break; }
        Need(Goods.stage[Site]==2 && M->wood==5 && Goods.iron==(Iron ? 2 : 0),TEXT("Finished site receipt"));
        Photo(Pine ? TEXT("03-Timber"):TEXT("06-Iron"));
        Advance();
        break;
    case Stage::Read:
        if (Age<.16f || FScreenshotRequest::IsScreenshotRequested()) break;
        Need(Contacts==4 && P.shots==4 && !M->pickReady(0),TEXT("Axe is no longer turned for mining"));
        if (Site==Gate)
            Need(M->hud(0).prompt.find(Uses ? "Plate":"Build")!=std::string::npos,
                TEXT("Gate prompt switches from timber to iron"));
        else Need(Site==M->worksite(0),TEXT("Target worksite still selected"));
        Press(Key::Use);
        Go(Stage::Receipt);
        break;
    case Stage::Receipt:
    {
        if (Age<.36f || Frames<4) break;
        ++Uses;
        Need(P.noticeTime>0 && P.shots==4,TEXT("Use gave feedback without another swing"));
        const bool Chest=Site==Job::Coffer, Shop=Site==Job::Board;
        if (Chest)
        {
            Need(Goods.stage[Job::Coffer]==FMath::Min(Uses,2) && (Uses==1 ?
                (P.charges==0 && Goods.iron==2) : (P.charges==4 && Goods.iron==3)),
                TEXT("Pry, collect once, read without a second payout"));
            if (Uses==3) Need(M->hud(0).notice.find("tally")!=std::string::npos,TEXT("Read the tally under the tray"));
            Photo(Uses==1 ? TEXT("07-Pry") : Uses==2 ? TEXT("08-Coffer"):TEXT("09-Tally"));
        }
        else if (Shop)
        {
            Need(Goods.order==(Uses==1 ? Job::Cut:Job::Mine) && Goods.iron==3 && M->wood==5,
                TEXT("Change Bram's order from timber to iron without an early delivery"));
            Photo(Uses==1 ? TEXT("10-Timber-Order"):TEXT("11-Iron-Order"));
        }
        else
        {
            Need(Site==Gate && M->gates[2]==60*Uses && Goods.iron==4-Uses && M->wood==3 &&
                Goods.order==Job::Mine,TEXT("Build with two wood, then plate with one iron"));
            Photo(Uses==1 ? TEXT("12-Barricade"):TEXT("13-Plated"));
        }
        if (bDone) return;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVEST USE site=%d interaction=%d wood=%d iron=%d charges=%d order=%d gate=%d"),
            Site,Uses,M->wood,Goods.iron,P.charges,Goods.order,M->gates[2]);
        if (Uses==(Chest ? 3:2)) Advance(); else Go(Stage::Read);
        break;
    }
    case Stage::Finish:
        if (Frames<6 || FScreenshotRequest::IsScreenshotRequested()) break;
        Need(Contacts==4 && Windups>=2 && bTurning && P.shots==4 && Goods.order==Job::Mine &&
            M->gates[2]==120 && M->wood==3 && Goods.iron==2 && P.charges==4 && Captures.Num()==13,
            TEXT("All tool transitions, materials, orders and photographs"));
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
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVEST PASS seed=%u contacts=%d windups=%d pick=1 tally=1 wood=%d iron=%d charges=%d gate=%d order=%d screenshots=%d"),
            Seed,Contacts,Windups,M->wood,Goods.iron,P.charges,M->gates[2],Goods.order,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bDone) return;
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
