#include "WatchFirstWatchStudy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "WatchGuide.h"
#include "FerryMemories.h"
#include "FerryLink.h"
#include "Road.h"
#include "Wayline.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchFirstWatchStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchFirstWatch")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy"));
    return Run;
}

void FWatchFirstWatchStudy::Plan(const AWatchController& Controller,int32 Day)
{
    const auto* Match=Controller.ViewMatch();
    if (!Match) return;
    using Stop=EStop;
    Route.Reset();
    At=0;
    auto Leg=[&](float X,float Y,Stop Task=Stop::Pass,int32 Id=0)
    { Route.Add(FLeg{X,Y,Task,Id}); };
    if (bContinue && Match->wayline)
    {
        // Connect the lines in reverse order. Both distant stops are
        // reachable before the centre barricade is built on night five.
        // The mirror is inside the gates and remains accessible on day six.
        const int32 Lane=3-Day;
        const auto& Relay=Match->map.relics[Lane];
        Leg(2.8f,0);
        Leg(2.8f,-3.02f,Stop::Briefing);
        Leg(2.8f,0);
        Leg(3,3.33f,Stop::Grove);
        if (Day==1)
        {
            Leg(1.8f,1.96f);
            Leg(-2.6f,1.96f);
            Leg(-2.6f,3.52f,Stop::Wagon);
            Leg(-2.6f,1.96f);
            Leg(1.8f,1.96f);
        }
        Leg(3,0);
        Leg(Relay.x,0);
        Leg(Relay.x,Relay.y+(Relay.y<0 ? 1.98f:-1.98f),Stop::Relay,Lane);
        Leg(Relay.x,0);
        Leg(8.64f,0);
        Leg(8.64f,(Lane-1)*6.f,Stop::Gate,Lane);
        Leg(8.64f,0);
        Leg(2.83f,0,Stop::Stand);
        return;
    }
    // Always use the open central lane for the long walks. Approach the
    // letter props from within the fence, avoiding the other fixed sites.
    Leg(2.8f,0);
    Leg(2.8f,-3.02f,Day==1 ? Stop::Mira : Stop::Resupply);
    Leg(1.85f,0,Day==1 ? Stop::Slate : Stop::Pass);
    Leg(3,3.33f,Stop::Grove);
    if (Day==1)
    {
        const auto* D=Match->map.decor;
        Leg(1.7f,1.86f);
        Leg(-3.55f,1.86f);
        Leg(D[4].x+1.13f,D[4].y,Stop::Letter,0);
        Leg(-3.55f,1.86f);
        Leg(1.7f,1.86f);
        Leg(1.7f,-8.72f);
        Leg(D[1].x,D[1].y+1.12f,Stop::Letter,1);
        Leg(1.7f,-8.72f);
        Leg(1.7f,0);
        Leg(D[2].x,0);
        Leg(D[2].x,D[2].y+1.12f,Stop::Letter,2);
        Leg(D[2].x,0);
        Leg(30.52f,0);
        Leg(30.52f,8.72f);
        Leg(D[7].x,D[7].y-1.12f,Stop::Letter,3);
        Leg(30.52f,8.72f);
        Leg(30.52f,0);
        Leg(2.8f,0);
        Leg(2.8f,-3.02f,Stop::Ask);
        Leg(2.8f,0);
        Leg(6.85f,0);
        Leg(6.85f,1.54f,Stop::Radio);
        Leg(6.85f,0);
        Leg(2.8f,0);
        Leg(2.8f,-3.02f,Stop::Brass);
        Leg(2.8f,0,Stop::Notes);
        for (int32 I=0;I<3;++I)
        {
            const auto& Find=Match->map.relics[I];
            const float X=I ? Find.x : 5.25f;
            Leg(X,0);
            Leg(X,(Find.y<0 ? -1.f : 1.f)*(I ? 1.66f : 6.48f),Stop::Relic,I);
            Leg(X,0);
        }
        Leg(1.8f,0);
        Leg(1.8f,1.96f);
        Leg(-2.6f,1.96f);
        Leg(-2.6f,3.54f,Stop::Well);
        Leg(-2.6f,1.96f);
        Leg(1.8f,1.96f);
    }
    const int32 Lane=Day==1 ? 1 : Day==2 ? 0 : 2;
    Leg(3,0);
    Leg(8.64f,0);
    Leg(8.64f,(Lane-1)*6.f,Stop::Gate,Lane);
    Leg(8.64f,0);
    Leg(2.83f,0,Stop::Stand);
}

void FWatchFirstWatchStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority() ||
        !Controller.IsLocalController() || Controller.GetSlot()!=0) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Match=Controller.ViewMatch();
    if (!Party || !Match) return;
    using Step=EStage;
    using Stop=EStop;
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Phase=Watch::Phase;
    namespace Thread=Watch::FerryLink;
    namespace Road=Watch::Road;
    namespace RouteRules=Watch::Wayline;
    const auto& P=Match->players[0];
    const auto& Pip=Match->fox;
    const auto Need=[&](bool Good,const TCHAR* Why)
    {
        if (Good || bDone) return;
        bDone=true;
        if (bContinue)
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH CONTINUE WATCH failed: %s | day %d away %d relays %d lane %d wagon %d journal %d/%d shots %d captures %d"),
                Why,Match->worldDay(),int32(Match->wayline),Match->relays,Match->relayLane,int32(Match->wagon),
                Party->SlatePage,Party->SlateEntry,P.shots,Captures.Num());
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH FIRST WATCH failed stage %d leg %d frame %d: %s | page %d day %d clock %.1f seed %u phase %d quest %d lessons %d xy %.2f %.2f yaw %.2f hp %.0f core %.0f letters %d link %d relics %d kills %d"),
            int32(Stage),At,Frames,Why,int32(Party->Page),Match->day,Match->clock,Match->seed,
            int32(Match->phase),P.quest,P.lessons,P.x,P.y,P.yaw,P.hp,Match->core,P.letters,P.link,
            Match->relics,P.kills);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Step Next)
    {
        if (Stage!=Step::Walk && Next!=Step::Walk)
            UE_LOG(LogTemp,Display,TEXT("First watch %d -> %d at %.1f, day %d, seed %u"),
                int32(Stage),int32(Next),Match->clock,Match->day,Match->seed);
        Stage=Next;
        Frames=Composed=0;
        Elapsed=0;
    };
    const auto Photo=[&](const TCHAR* Name)
    {
        Need(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous capture still pending"));
        if (bDone) return;
        Captures.Add(Directory / (FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    const auto Showing=[&](Page Desired)
    { return Party->Page==Desired && bool(Controller.bShowMouseCursor)==(Desired!=Page::Play); };

    // Accumulate actual, currently bound controls and send edge events once.
    TArray<FKey,TInlineAllocator<6>> Buttons;
    const auto Raw=[&](const FKey& K){ Buttons.AddUnique(K); };
    const auto Hold=[&](Key Action){ Raw(Party->Keys[Action]); };
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Look=[&](FRotator Desired)
    {
        const FRotator From=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-From.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-From.Pitch));
        const float Scale=(Controller.Aiming() ? .064f : .115f)*Party->LookScale();
        const auto Move=[&](const FKey& Axis,float Difference)
        {
            if (FMath::Abs(Difference)<.022f) return;
            const float Amount=FMath::Clamp(.8f*Difference/Scale,-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Move(EKeys::MouseX,DX);
        Move(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.2f && FMath::Abs(DY)<.2f;
    };
    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Need(Elapsed<(Stage==Step::Fight ? 88.f : Stage==Step::Road ? 45.f : 25.f),TEXT("Input stage stalled"));
    Need(Match->count()==1 && P.active && !Party->Online(),TEXT("Expected one offline watcher"));
    Need(Match->phase!=Phase::Lost && P.hp>0,TEXT("The watcher or beacon fell"));
    if (Stage>Step::Film)
    {
        const bool Away=bContinue && Match->wayline;
        Need(Match->seed==(Away ? OutpostSeed:Seed) && !Party->InStory() &&
            (!Match->wayline || (Away && Match->homeSeed==Seed)),TEXT("Story continuity"));
    }
    if (bDone) return;

    switch (Stage)
    {
    case Step::Title:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            bContinue=FParse::Param(FCommandLine::Get(),TEXT("WatchContinue"));
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
                (bContinue ? TEXT("Screenshots/ContinueWatch"):TEXT("Screenshots/FirstWatch")));
            Need(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Make screenshot directory"));
        }
        if (Frames==46)
        {
            Need(Showing(Page::Welcome),TEXT("Title screen"));
            Raw(EKeys::N);
            Go(Step::NewWorld);
        }
        break;
    case Step::NewWorld:
        if (Frames<6) break;
        Need(Showing(Page::NewGame),TEXT("New world page"));
        Seed=Party->WorldSeed;
        Raw(EKeys::S);
        Go(Step::Film);
        break;
    case Step::Film:
        if (Party->InStory())
        {
            bEntered=true;
            if (Party->Intro>3.38f && Frames%3==0) Raw(EKeys::Enter);
        }
        else if (bEntered)
        {
            Need(P.onRoad() && !P.armed() && P.x>140,TEXT("Opening to road"));
            Go(Step::Road);
        }
        break;
    case Step::Road:
    {
        if (Frames<9) break;
        if (!P.onRoad())
        {
            Need((P.lessons&7)==7 && P.quest==2,TEXT("Satchel, magic and arrival"));
            Go(Step::Locker);
            break;
        }
        if (!(P.lessons&1) && P.x<Road::SatchelX+1.16f)
        {
            if (Frames%4==0) Hold(Key::Use);
            break;
        }
        if ((P.lessons&2) && !(P.lessons&4) && Frames%4==0) Hold(Key::Cast);
        // Take the bank around the broken cart, then duck under the logs.
        const bool Bank=P.x<Road::JumpX+7.f && P.x>Road::JumpX-2.f;
        const bool Under=P.x<Road::DuckX+3.1f && P.x>Road::DuckX-1.74f;
        const float Lane=Road::center(P.x-.54f)+(Bank ? 2.45f : 0.f);
        Hold(Key::Forward);
        if (P.y<Lane-.18f) Hold(Key::Left);
        if (P.y>Lane+.18f) Hold(Key::Right);
        if (Under) Hold(Key::Crouch);
        else if (P.x<Road::SatchelX-1.f && !Bank && P.x>50) Hold(Key::Sprint);
        break;
    }
    case Step::Locker:
        if (P.armed())
        {
            Need(P.charges==8 && P.ammo==Watch::Magazine,TEXT("Collect starter weapons"));
            Go(Step::Practice);
        }
        else if (P.x>Watch::Match::CacheX+1.41f) Hold(Key::Forward);
        else if (Frames%4==0) Hold(Key::Use);
        break;
    case Step::Practice:
        if (P.shots>0)
        {
            Need(bAimed && P.ammo<Watch::Magazine,TEXT("Aim and shoot"));
            Go(Step::Load);
        }
        else if (Look(FRotator(-3,0,0)))
        {
            Hold(Key::Aim);
            if (P.aiming && Controller.Aiming()) { bAimed=true; Hold(Key::Shoot); }
        }
        break;
    case Step::Load:
        if (P.lessons&32) { Hold(Key::Swap); Go(Step::Swap); }
        else if (P.cooldown<=0 && P.reload<=0 && Frames%4==0) Hold(Key::Reload);
        break;
    case Step::Swap:
        if (P.melee() && P.switching<=0)
        {
            Hold(Key::Swap);
            Go(Step::Return);
        }
        break;
    case Step::Return:
        if (!P.melee() && P.switching<=0)
        {
            Need((P.lessons&63)==63 && P.ammo==Watch::Magazine,TEXT("All lessons and rifle restored"));
            Plan(Controller,1);
            Go(Step::Walk);
        }
        break;
    case Step::Arrival:
    {
        if (Frames<10) break;
        Need(bContinue && Match->wayline && Match->phase==Phase::Day && Match->worldDay()==4 &&
            Match->seed==OutpostSeed && Watch::Regions::biome(Seed)!=Watch::Regions::biome(OutpostSeed) &&
            P.armed() && !P.quest && !Match->wagon && Match->mustLight() && !Match->relays &&
            Match->relayLane==-1 && !P.ready && !P.depart,TEXT("Leave Mercy and enter a different climate"));
        Need(P.kills==HomeKills && P.rank==HomeRank && P.power==HomePower && P.charges==FMath::Min(HomeCharges,16) &&
            P.practice.packed()==HomeMarks && P.spell==3 && P.ammo==P.capacity() &&
            Pip.owner==0 && Pip.guard==2 && Pip.scout==1 && Pip.bell==bBell,
            TEXT("Keep earned skills, gear and Pip's training on the journey"));
        Need(Match->choice==1 && Match->relics==7 && !Match->fieldMask() && P.slate.upgrades==15 &&
            !P.slate.rumors && !(P.slate.sites&(7<<Watch::FieldSlate::Relic0)) &&
            P.letters==Watch::Letters::All && P.memories==Thread::RadioBit && P.link==Thread::FrostUsed,
            TEXT("Keep the archive and spent link while beginning a fresh chart"));
        if (bDone) break;
        if (!Composed && !Look(FRotator(-4,-19,0))) break;
        ++Composed;
        if (Composed==25) Photo(TEXT("11-Outpost"));
        if (Composed==31)
        {
            Need(Watch::FerryMemories::earned(P.practice,3),TEXT("Three real lightning hits in Mercy"));
            Hold(Key::Arts);
        }
        if (Composed==36)
        {
            Need(Showing(Page::Arts) && Party->ChosenArt==3 && !Party->bReadingArt,TEXT("Lightning preview after travel"));
            Raw(EKeys::Tab);
        }
        if (Composed==41)
        {
            Need(Showing(Page::Arts) && Party->bReadingArt,TEXT("Read the ferry bell memory"));
            Raw(EKeys::Tab);
        }
        if (Composed==46)
        {
            Need(Showing(Page::Arts) && !Party->bReadingArt && Party->ChosenArt==3,TEXT("Return to the same binding"));
            Raw(EKeys::Escape);
        }
        if (Composed==51)
        {
            Need(Showing(Page::Play),TEXT("Close spellbook after reading"));
            Hold(Key::Guide);
        }
        if (Composed==59)
        {
            Need(Showing(Page::Guide) && Party->Codex==0,TEXT("Read the outpost field guide"));
            Photo(TEXT("12-Guide"));
        }
        if (Composed==64) Raw(EKeys::Left);
        if (Composed==69)
        {
            Need(Showing(Page::Guide) && Party->Codex==Watch::FieldGuide::Pickup,TEXT("Read letters from home"));
            Raw(EKeys::Right);
        }
        if (Composed==74) Hold(Key::Guide);
        if (Composed==80)
        {
            Need(Showing(Page::Play),TEXT("Close guide to continue on foot"));
            // The same key used for the journey must not skip the relay.
            Hold(Key::Ready);
        }
        if (Composed==87)
        {
            Need(Match->mustLight() && !P.ready,TEXT("Dusk waits for the first connection"));
            Plan(Controller,1);
            Go(Step::Walk);
        }
        break;
    }
    case Step::Walk:
    {
        if (!Route.IsValidIndex(At)) { Need(false,TEXT("Missing destination")); break; }
        const auto& Leg=Route[At];
        Need(Showing(Page::Play) && Match->phase==Phase::Day,TEXT("Free movement in daylight"));
        if (!Look(FRotator(-3,0,0))) break;
        const float DX=Leg.X-P.x,DY=Leg.Y-P.y;
        const float Tolerance=FMath::Clamp(DeltaTime*6.f,.165f,.232f);
        if (FMath::Abs(DX)>Tolerance) Hold(DX>0 ? Key::Forward : Key::Backward);
        if (FMath::Abs(DY)>Tolerance) Hold(DY>0 ? Key::Right : Key::Left);
        if (!Buttons.IsEmpty()) break;
        if (Leg.Stop==Stop::Pass) { ++At; Go(Step::Walk); }
        else Go(Step::Interact);
        break;
    }
    case Step::Interact:
    {
        const auto& Leg=Route[At];
        const auto Continue=[&](){++At;Go(Step::Walk);};
        if (Leg.Stop==Stop::Wagon || Leg.Stop==Stop::Relay)
        {
            const bool Wagon=Leg.Stop==Stop::Wagon;
            const auto& Point=Wagon ? Watch::Wild::Well:Match->map.relics[Leg.Id];
            const FVector Ray(Point.x-P.x,Point.y-P.y,(Wagon ? 1.04f:1.24f)-P.eyeZ());
            if (!Composed && !Look(Ray.Rotation())) break;
            ++Composed;
            if (Wagon)
            {
                if (Composed==10)
                {
                    Need(Match->atWell(0) && !Match->wagon && !Match->stores.iron,
                        TEXT("Locate the wagon behind the beacon"));
                    Hold(Key::Use);
                }
                if (Composed==23)
                {
                    Need(Match->wagon && Match->stores.iron==2,TEXT("A shared spring supplies two iron"));
                    Photo(TEXT("13-Wagon"));
                }
                if (Composed==29) Hold(Key::Use);
                if (Composed==36)
                {
                    Need(Match->stores.iron==2,TEXT("A second look cannot unpack a second delivery"));
                    Continue();
                }
                break;
            }
            const int32 Day=Match->day;
            const int32 Lane=Leg.Id;
            const int32 Bit=1<<Lane;
            if (Composed==14)
            {
                Need(Match->mustLight() && RouteRules::canLight(Match->relays,Day,Lane) &&
                    (P.slate.sites&(1<<(Watch::FieldSlate::Relic0+Lane))),TEXT("Approach and chart a dark relay"));
                const TCHAR* Before[]={TEXT("20-Mirror"),TEXT("18-Chimes"),TEXT("14-Windmill")};
                Photo(Before[Lane]);
            }
            if (Composed==21) Hold(Key::Use);
            if (Composed==39)
            {
                Need(Showing(Page::Play) && !Match->mustLight() && Match->relayLane==Lane &&
                    Match->relays==(RouteRules::All&~(Bit-1)) && Match->fieldMask()==Match->relays &&
                    Match->hud(0).notice==RouteRules::broadcast(OutpostSeed,Day),
                    TEXT("A relay speaks in discovery order and selects its own gate"));
                const TCHAR* After[]={TEXT("21-Light"),TEXT("19-Strike"),TEXT("15-Sails")};
                Photo(After[Lane]);
            }
            if (Composed==46)
            {
                if (Day==2) { Continue(); break; }
                Hold(Key::Slate);
            }
            if (Composed==52)
            {
                Need(Showing(Page::Slate),TEXT("Open the carried slate"));
                Raw(Day==1 ? EKeys::Two:EKeys::Four);
            }
            if (Composed==58 && Day==3) Raw(EKeys::Left);
            if (Composed==65)
            {
                if (Day==1)
                {
                    Need(Showing(Page::Slate) && Party->SlatePage==1 && P.slate.visited!=0 &&
                        Match->relays==4,TEXT("Chart shows the first outpost connection"));
                    Photo(TEXT("16-Chart"));
                }
                else
                {
                    Need(Showing(Page::Slate) && Party->SlatePage==3 && Party->SlateEntry==12 &&
                        Match->relays==RouteRules::All,TEXT("Reread all three broadcasts"));
                    Photo(TEXT("22-Dispatches"));
                }
            }
            if (Composed==72) Hold(Key::Slate);
            if (Composed==79)
            {
                Need(Showing(Page::Play),TEXT("Return from outpost chart or dispatches"));
                Continue();
            }
            break;
        }
        // Space taps by several whole input frames so edge-triggered
        // actions remain independent even with accelerated off-screen play.
        if (Frames%5) break;
        const int32 Tap=Frames/5;
        if (Tap==1 && Leg.Stop!=Stop::Stand && Leg.Stop!=Stop::Slate && Leg.Stop!=Stop::Notes)
        {
            if (Leg.Stop==Stop::Brass) Need(Match->canChooseLink(0),TEXT("Return to Mira with Kit's tape"));
            Hold(Key::Use);
            break;
        }
        switch (Leg.Stop)
        {
        case Stop::Mira:
            if (Tap==2)
            {
                Need(P.talked==1 && P.charges==16,TEXT("Mira's first shift"));
                Hold(Key::Bond);
            }
            if (Tap==3) { Need(Pip.owner==0,TEXT("Meet Pip")); Hold(Key::Bond); }
            if (Tap==4) { Need(Showing(Page::Pip),TEXT("Open Pip training")); Hold(Key::Guard); }
            if (Tap==5)
            {
                Need(Pip.guard==1 && !Pip.points,TEXT("Spend on Guard"));
                Photo(TEXT("01-Guard"));
            }
            if (Tap==6) Hold(Key::Bond);
            if (Tap==7) Continue();
            break;
        case Stop::Slate:
            if (Tap==1) Hold(Key::Slate);
            if (Tap==2) { Need(Showing(Page::Slate),TEXT("Slate workbench")); Raw(EKeys::Q); }
            if (Tap==3) Raw(EKeys::W);
            if (Tap==4) Raw(EKeys::E);
            if (Tap==5) Raw(EKeys::R);
            if (Tap==6)
            {
                Need(P.slate.upgrades==15 && P.charges==8,TEXT("Build all four Slate parts"));
                Photo(TEXT("02-Slate"));
            }
            if (Tap==7) Hold(Key::Slate);
            if (Tap==8) Continue();
            break;
        case Stop::Grove:
            Need(!Match->ripe && Match->wood>=4,TEXT("Harvest Sunreed"));
            Continue();
            break;
        case Stop::Letter:
            Need(P.letters==((2<<Leg.Id)-1) && !P.link,TEXT("Inspect the next sealed letter"));
            if (Leg.Id==3) Photo(TEXT("03-Report"));
            Continue();
            break;
        case Stop::Ask:
            Need(P.link==Thread::Asked && P.slate.rumors==1,TEXT("Revisit Mira and record the first rumor"));
            Continue();
            break;
        case Stop::Radio:
            if (Tap==2)
            {
                Need(P.memories==Thread::RadioBit && P.link==Thread::Asked,TEXT("Annie's transmission"));
                Hold(Key::Use);
            }
            if (Tap==3)
            {
                Need(P.link==Thread::Heard,TEXT("Listen to Kit's tape"));
                Photo(TEXT("04-Kit"));
                Continue();
            }
            break;
        case Stop::Brass:
            if (Tap==2) {Need(Showing(Page::Link),TEXT("Choose the fate of the brass link")); Photo(TEXT("05-Link"));}
            if (Tap==3) Raw(EKeys::Escape);
            if (Tap==4)
            {
                Need(Showing(Page::Play) && P.link==Thread::Heard && Match->canChooseLink(0),
                    TEXT("Leaving the choice open preserves both options"));
                Hold(Key::Use);
            }
            if (Tap==5) {Need(Showing(Page::Link),TEXT("Reopen the choice")); Raw(EKeys::One);}
            if (Tap==6)
            {
                Need(Showing(Page::Play) && P.link==Thread::Lent && !Match->canChooseLink(0),
                    TEXT("Bind the link to Ivo's switch"));
                Continue();
            }
            break;
        case Stop::Notes:
            if (Tap==1) Hold(Key::Slate);
            if (Tap==2) Raw(EKeys::Four);
            if (Tap>=3 && Tap<=5) Raw(EKeys::Left);
            if (Tap==6)
            {
                Need(Showing(Page::Slate) && Party->SlatePage==3 && Party->SlateEntry==9 &&
                     Thread::margin(2,P.link)==Thread::Heard,TEXT("Reopen the radio transcript in the margins"));
                Photo(TEXT("06-Journal"));
            }
            if (Tap==7) Hold(Key::Slate);
            if (Tap==8) Continue();
            break;
        case Stop::Relic:
            Need(Match->relics==((2<<Leg.Id)-1),TEXT("Recover the next relic"));
            Continue();
            break;
        case Stop::Well:
            if (Tap==2) {Need(Showing(Page::Well),TEXT("Well vote")); Photo(TEXT("07-Pump"));}
            if (Tap==3) Raw(EKeys::Escape);
            if (Tap==4)
            {
                Need(Showing(Page::Play) && !Match->choice && Match->wood==6,TEXT("Leave well undecided"));
                Hold(Key::Use);
            }
            if (Tap==5) Raw(EKeys::One);
            if (Tap==6)
            {
                Need(Showing(Page::Play) && Match->choice==1 && Match->wood==4,TEXT("Share the water"));
                Continue();
            }
            break;
        case Stop::Gate:
            Need(Match->stage(Leg.Id)>0,TEXT("Build a new barricade before sunset"));
            if (Match->wayline)
            {
                Need(Match->relayLane==Leg.Id,TEXT("Fortify the line selected by today's relay"));
                if (Tap==2) { Hold(Key::Use); break; }
                Need(Match->stage(Leg.Id)==2,TEXT("Reinforce the broadcast gate"));
            }
            Continue();
            break;
        case Stop::Stand:
            if (P.spell!=3) Hold(Key::NextSpell);
            else Go(Step::Dusk);
            break;
        case Stop::Resupply:
            if (Tap==2)
            {
                Need(P.talked==Match->day && Pip.points==1,TEXT("Dawn resupply and a training point"));
                Hold(Match->day==2 ? Key::Scout : Key::Guard);
            }
            if (Tap==3)
            {
                Need(Pip.scout==1 && !Pip.points && Pip.guard==Match->day-1,TEXT("Spend the new point"));
                if (Match->day==2) Photo(TEXT("09-Dawn"));
                Continue();
            }
            break;
        case Stop::Briefing:
            Need(Match->wayline && P.talked==Match->day && P.slate.rumors==((1<<Match->day)-1) &&
                Match->hud(0).notice==RouteRules::rumor(OutpostSeed,Match->day-1),
                TEXT("Hear and record Mira's outpost tip"));
            Continue();
            break;
        case Stop::Wagon:
        case Stop::Relay:
        case Stop::Pass:
            Need(false,TEXT("Unexpected interaction on path"));
            break;
        }
        break;
    }
    case Step::Dusk:
        if (Frames<6) break;
        Need(Showing(Page::Play) && Match->phase==Phase::Day && P.armed() && P.spell==3 &&
            Match->choice==1 && P.slate.upgrades==15,TEXT("Ready the defended village"));
        if (Match->wayline)
            Need(RouteRules::ready(Match->relays,Match->day) && Match->relayLane==3-Match->day &&
                Match->stage(Match->relayLane)==2 && Match->wagon,TEXT("Activate one line before each expedition night"));
        bCombatShot=false;
        BeforeKills=P.kills;
        Night=Match->day;
        Hold(Key::Ready);
        Go(Step::Fight);
        break;
    case Step::Fight:
    {
        if (Frames<3) break;
        if (P.link==Thread::FrostUsed && !bSpent)
        {
            bSpent=true;
            Photo(TEXT("08-Frost"));
        }
        if (Match->phase==Phase::Won)
        {
            Need(Night==3 && Match->day==3 && P.kills>BeforeKills && Match->choice==1 &&
                P.link==Thread::FrostUsed && Pip.guard==2 && Pip.scout==1 && P.power>0,
                TEXT("Three nights and a restored spring"));
            if (Match->wayline)
                Need(Match->worldDay()==6 && Match->relays==RouteRules::All && Match->wagon &&
                    Match->core>0 && !Match->canDepart() && bCombatShot && P.kills>HomeKills &&
                    Match->hud(0).notice==RouteRules::reply(OutpostSeed),TEXT("Recover the outpost after six nights"));
            Go(Step::Victory);
            break;
        }
        if (Match->phase==Phase::Day)
        {
            Need(Match->day==Night+1 && P.kills>BeforeKills && bSpent,TEXT("Survive to the next dawn"));
            if (Match->wayline)
                Need(Match->mustLight() && Match->relayLane==-1 && RouteRules::lit(Match->relays)==Night &&
                    (Night!=1 || bCombatShot),TEXT("Keep previous connections and unlock one new line at dawn"));
            Plan(Controller,Match->day);
            Go(Step::Walk);
            break;
        }
        if (P.rank>P.power+P.speed+1 && Frames%3==0) Hold(Key::Power);
        const Watch::Enemy* Target=nullptr;
        float Best=34.f*34.f;
        for (const auto& Foe:Match->enemies)
        {
            if (!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y);
            if (D<Best) {Best=D; Target=&Foe;}
        }
        if (!Target) break;
        // The six-night route keeps casting until real contacts unlock a
        // memory. The short Mercy route still stops after spending the link.
        const bool Training=bContinue && !Match->wayline && !Watch::FerryMemories::earned(P.practice,3);
        const bool Cast=(!bSpent || Training) && P.magic.cooldown<=0 && P.magic.energy>=29;
        const auto Mark=Watch::Weak[Target->kind];
        const float Angle=FMath::DegreesToRadians(Target->yaw);
        const float C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        const FVector Ray(Target->x-P.x+C*Mark.x-S*Mark.y,
            Target->y-P.y+S*Mark.x+C*Mark.y,Mark.z-P.eyeZ());
        const bool OnTarget=Look(Ray.Rotation());
        // Take one deliberate sight picture on the new watch's first
        // and last nights. Let the leading attacker enter effective range.
        if (Match->wayline && Night!=2 && !bCombatShot)
        {
            Hold(Key::Aim);
            if (!Controller.Aiming() || !P.aiming || (Best>12.75f*12.75f && Elapsed<9.5f)) break;
            Photo(Night==1 ? TEXT("17-First-Signal"):TEXT("23-Hold"));
            bCombatShot=true;
            break;
        }
        if (OnTarget && P.castLock<=0 && P.cooldown<=0 && P.reload<=0)
        {
            if (Cast)
            {
                if (Best<27.f*27.f && Frames%2==0) Hold(Key::Cast);
            }
            else Hold(Key::Shoot);
        }
        break;
    }
    case Step::Victory:
        if (Frames==7) Photo(Match->wayline ? TEXT("24-Victory"):TEXT("10-Victory"));
        if (Frames>=16)
        {
            if (bContinue && !Match->wayline)
            {
                Need(Match->canDepart() && Captures.Num()==10,TEXT("Original ending offers an onward journey"));
                OutpostSeed=RouteRules::nextSeed(Seed);
                HomeKills=P.kills;
                HomeRank=P.rank;
                HomePower=P.power;
                HomeCharges=P.charges;
                HomeMarks=P.practice.packed();
                bBell=Pip.bell;
                Hold(Key::Ready);
                Go(Step::Arrival);
                break;
            }
            BeforeKills=P.kills;
            Hold(Key::Restart);
            Go(Step::Finish);
        }
        break;
    case Step::Finish:
        if (Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Need(Match->phase==Phase::Day && Match->day==1 && !Match->choice && !Match->relics && !P.letters &&
            !P.link && !P.kills && !P.slate.upgrades && Pip.owner==-1 && Captures.Num()==(bContinue ? 24:10),
            TEXT("New watch on the same seed with cleared choices"));
        if (bContinue)
            Need(Match->seed==Seed && !Match->wayline && Match->homeSeed==Seed && !Match->relays &&
                !Match->wagon && Match->relayLane==-1 && !P.memories && P.rank==1 && !P.depart,
                TEXT("Restart the original watch after answering the outpost"));
        for (const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if (Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if (Elapsed<6.f) return;
            Need(false,*File);
            break;
        }
        if (bDone) return;
        bDone=true;
        if (bContinue)
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH CONTINUE WATCH PASS seed %u outpost %u, road, Mercy victory, carryover, guide, wagon, C-B-A, chart, dispatches, six nights, %d kills in Mercy and %d beyond, victory and restart, %d screenshots"),
                Seed,OutpostSeed,HomeKills,BeforeKills-HomeKills,Captures.Num());
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH FIRST WATCH PASS seed %u, road, training, Pip, Slate, four letters, radio, link cancel and bind, frost, three relics, well vote, three dawns, %d kills, victory and restart, %d screenshots"),Seed,BeforeKills,Captures.Num());
        }
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bDone) return;
    const auto Send=[&](const FKey& Button,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    for (const FKey& Button:Held) if (!Buttons.Contains(Button)) Send(Button,false);
    for (const FKey& Button:Buttons) if (!Held.Contains(Button)) Send(Button,true);
    Held.Reset();
    Held.Append(Buttons);
}
#endif
