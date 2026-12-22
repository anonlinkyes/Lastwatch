#include "WatchJourneyStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchMode.h"
#include "WatchParty.h"
#include "FallOfHome.h"
#include "Road.h"
#include "LandscapeRegions.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchJourneyStudy::Enabled()
{
    const TCHAR* Args = FCommandLine::Get();
    return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchSurvival")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen"));
}

void FWatchJourneyStudy::Update(AWatchController& Controller, float DeltaTime)
{
    if (bFailed || bDone || !Enabled() || Controller.GetNetMode() != NM_Standalone ||
        !Controller.IsLocalController() || Controller.GetSlot() != 0) return;
    const auto* Party = Controller.GetGameInstance<UWatchParty>();
    const auto* Match = Controller.ViewMatch();
    const auto* Pawn = Cast<AWatchPawn>(Controller.GetPawn());
    if (!Party || !Match || !Pawn || !Pawn->Eye || !Pawn->Gun) return;
    const Watch::Player& P = Match->players[0];
    using Step = EStage;
    using Key = EWatchKey;
    using Page = EWatchPage;
    namespace Road = Watch::Road;
    namespace Maps = Watch::Regions;
    struct FCue { float Time; const TCHAR* Name; };
    static constexpr FCue Film[] = {
        {1.29f,TEXT("02-Ferry")}, {4.71f,TEXT("03-Rafters")}, {6.81f,TEXT("04-Gate")},
        {8.05f,TEXT("05-Roof")}, {10.42f,TEXT("06-Breach")}, {14.64f,TEXT("07-Footfall")},
        {17.83f,TEXT("08-Kneel")}, {20.06f,TEXT("09-Eye")}, {23.93f,TEXT("10-Reach")},
        {25.09f,TEXT("11-Claw")}, {25.34f,TEXT("12-Flash")}
    };

    const auto Require = [&](bool bCondition, const TCHAR* What)
    {
        if (bCondition || bFailed) return;
        bFailed = true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH SURVIVAL failed stage %d frame %d: %s | page %d intro %.2f seed %u quest %d lessons %d xyz %.2f %.2f %.2f yaw %.2f pitch %.2f shots %d casts %d weapon %d"),
            int32(Stage),Frames,What,int32(Party->Page),Party->Intro,Match->seed,P.quest,P.lessons,
            P.x,P.y,P.z,P.yaw,P.pitch,P.shots,P.casts,P.weapon);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go = [&](Step To)
    {
        UE_LOG(LogTemp,Display,TEXT("Lastwatch survival stage %d -> %d at %.2f,%.2f game %.2f"),
            int32(Stage),int32(To),P.x,P.y,Match->clock);
        Stage = To;
        Frames = 0;
        Elapsed = 0;
    };
    const auto Photo = [&](const TCHAR* Name)
    {
        Require(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous screenshot did not drain"));
        if (bFailed) return;
        const FString File = Directory / (FString(Name)+TEXT(".png"));
        Captures.Add(File);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    };

    // Collect the complete desired key state, then release stale keys
    // before pressing new ones. Every event goes through PlayerInput.
    TArray<FKey, TInlineAllocator<5>> Buttons;
    const auto Raw = [&](const FKey& K) { Buttons.AddUnique(K); };
    const auto Hold = [&](Key K) { Raw(Party->Keys[K]); };
    const auto Walk = [&](float TargetY, bool bSprint = false)
    {
        Hold(Key::Forward);
        if (bSprint) Hold(Key::Sprint);
        // The traveler faces west. Strafe left to move toward positive Y.
        if (P.y < TargetY-.19f) Hold(Key::Left);
        else if (P.y > TargetY+.19f) Hold(Key::Right);
    };
    const auto Follow = [&](bool bSprint = false)
    {
        Walk(Road::center(P.x-.58f),bSprint);
    };
    const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(0);
    const auto Look = [&](float DesiredYaw, float DesiredPitch)
    {
        const FRotator Here = Controller.GetControlRotation();
        const float DX = float(FRotator::NormalizeAxis(DesiredYaw-Here.Yaw));
        const float DY = float(FRotator::NormalizeAxis(DesiredPitch-Here.Pitch));
        const float Sensitivity = (Controller.Aiming() ? .064f : .115f)*Party->LookScale();
        auto Mouse = [&](const FKey& Axis, float Difference)
        {
            if (FMath::Abs(Difference) < .036f) return;
            const float Delta = FMath::Clamp(.72f*Difference/Sensitivity,-160.f,160.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Delta,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Mouse(EKeys::MouseX,DX);
        Mouse(EKeys::MouseY,DY);
        return FMath::Abs(DX) < .31f && FMath::Abs(DY) < .47f;
    };

    ++Frames;
    Elapsed += FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed < (Stage == Step::Ferry ? 84.f : 22.f),TEXT("No progress before deadline"));
    Require(P.active && Match->count() == 1 && !Party->Online(),TEXT("Expected a single offline player"));
    if (Stage > Step::Ferry)
        Require(Match->seed == Seed && P.hp > 0 && !Party->InStory(),TEXT("Journey continuity"));
    if (bFailed) return;
    bRunning |= P.sprinting;
    switch (Stage)
    {
    case Step::Welcome:
        if (Frames == 1)
        {
            Started = FDateTime::UtcNow();
            Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Survival"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Screenshot directory"));
            FParse::Value(FCommandLine::Get(),TEXT("WatchRegion="),Region);
            Require(Region >= 0 && Region < Maps::BiomeCount,TEXT("WatchRegion must be in 0..3"));
        }
        if (Frames == 48)
        {
            Require(Party->Page == Page::Welcome,TEXT("Title screen"));
            Photo(TEXT("00-Title"));
        }
        if (Frames >= 54) { Raw(EKeys::N); Go(Step::SelectWorld); }
        break;
    case Step::SelectWorld:
        if (Party->Page != Page::NewGame || Frames%5) break;
        if (int32(Maps::biome(Party->WorldSeed)) != Region)
        {
            Raw(EKeys::T);
            break;
        }
        if (!Seed) { Seed = Party->WorldSeed; Photo(TEXT("01-World")); }
        else { Raw(EKeys::S); Go(Step::Ferry); }
        break;
    case Step::Ferry:
        if (Party->InStory())
        {
            Require(Party->Page == Page::Play && P.onRoad() && !P.armed() && !P.ammo &&
                !Pawn->Gun->IsVisible() && Match->seed == Seed && P.x == Road::Start,
                TEXT("The opening leaves the unarmed traveler at the scar"));
            if (Cue < UE_ARRAY_COUNT(Film) && Party->Intro >= Film[Cue].Time)
            {
                FallOfHome::FFrame Frame;
                FallOfHome::Sample(Party->Intro,Frame);
                const FVector Offset = Pawn->Eye->GetComponentLocation()-Frame.Eye;
                if (Cue == 0) Origin = Offset;
                Require(Offset.Equals(Origin,1.) && FMath::Abs(Pawn->Eye->FieldOfView-Frame.Fov) < .5f &&
                    FVector::DotProduct(Pawn->Eye->GetForwardVector(),Frame.View.Vector()) > .999,
                    TEXT("Opening camera departed from the animated shot"));
                Photo(Film[Cue++].Name);
            }
        }
        else if (Cue)
        {
            Require(Cue == UE_ARRAY_COUNT(Film),TEXT("Opening ended before displacement"));
            Go(Step::Wake);
        }
        break;
    case Step::Wake:
        if (Elapsed < .86f) break;
        Require(P.onRoad() && !P.armed() && !P.lessons && FMath::Abs(P.yaw) > 179.f &&
            FMath::Abs(Pawn->Eye->GetComponentLocation().X-100.*Road::Start) < 5.,
            TEXT("Eye restored to the awakening site"));
        Photo(TEXT("13-Wake"));
        Go(Step::RoadSign);
        break;
    case Step::RoadSign:
        Follow();
        if (P.x <= Road::SatchelX+4.96f)
        {
            Photo(TEXT("14-MercySign"));
            Go(Step::Satchel);
        }
        break;
    case Step::Satchel:
        if (P.lessons&1)
        {
            Require(P.charges == 4,TEXT("Satchel supplies"));
            Go(Step::Cart);
        }
        else if (P.x > Road::SatchelX+1.07f) Follow();
        else if (Frames%3 == 0) Hold(Key::Use);
        break;
    case Step::Cart:
        Follow(P.x > Road::JumpX+8.f);
        if (P.x <= Road::JumpX+5.75f)
        {
            Photo(TEXT("15-Cart"));
            Go(Step::Takeoff);
        }
        break;
    case Step::Takeoff:
        Follow();
        if (P.x < Road::JumpX+1.25f) Go(Step::Retry);
        else if (P.x <= Road::JumpX+1.76f)
        {
            Require(FMath::Abs(P.y-Road::center(P.x)) < 1.f,TEXT("Tailgate approach"));
            Hold(Key::Jump);
            Go(Step::Jump);
        }
        break;
    case Step::Retry:
        // Recover momentum after a long render fence on the takeoff frame.
        if (P.x < Road::JumpX+3.64f) Hold(Key::Backward);
        else
        {
            Require(++Attempts <= 2,TEXT("Unable to clear the tailgate"));
            Peak = 0;
            Go(Step::Takeoff);
        }
        break;
    case Step::Jump:
        Hold(Key::Forward);
        Peak = FMath::Max(Peak,P.z);
        if (P.x < Road::JumpX-.75f)
        {
            Require(Peak >= Road::CartHeight && bRunning,TEXT("Running approach and full jump"));
            Go(Step::Timber);
        }
        else if (Elapsed > 1.f) Go(Step::Retry);
        break;
    case Step::Timber:
        Follow();
        if (P.x <= Road::DuckX+5.74f)
        {
            Photo(TEXT("16-Timber"));
            Go(Step::Duck);
        }
        break;
    case Step::Duck:
        Follow();
        if (P.x < Road::DuckX+2.54f) Hold(Key::Crouch);
        if (FMath::Abs(P.x-Road::DuckX) < .58f)
            bCrouched |= P.crouch > .82f && FMath::Abs(P.y-Road::center(P.x)) < 1.f;
        if (P.x < Road::DuckX-1.27f)
        {
            Require(bCrouched,TEXT("Ducked beneath the hanging timber"));
            Go(Step::Spark);
        }
        break;
    case Step::Spark:
        Follow();
        if (P.x <= Road::SparkX+5.53f)
        {
            Require(!(P.lessons&2) && !P.casts,TEXT("Spark is still waiting"));
            Photo(TEXT("17-Spark"));
            Go(Step::Learn);
        }
        break;
    case Step::Learn:
        if (!(P.lessons&2)) Follow();
        else { Hold(Key::Cast); Go(Step::Ward); }
        break;
    case Step::Ward:
        if (P.casts == 1 && P.magic.ward > 0 && Elapsed > .18f)
        {
            Require(P.lastSpell == 0 && P.magic.energy < 100 && (P.lessons&7) == 7,
                TEXT("First protective cast consumes energy"));
            Photo(TEXT("18-Ward"));
            Go(Step::Vista);
        }
        break;
    case Step::Vista:
        Follow(P.x < 62.f && P.x > 54.f);
        if (P.x <= 51.2f)
        {
            Photo(TEXT("19-Vista"));
            Go(Step::Arrival);
        }
        break;
    case Step::Arrival:
        if (P.onRoad()) Follow();
        else
        {
            Require(P.quest == 2 && !P.armed() && P.x <= Road::Finish+.01f,TEXT("Arrival in Mercy"));
            Photo(TEXT("20-Arrival"));
            Go(Step::Locker);
        }
        break;
    case Step::Locker:
        Walk(.12f);
        if (P.x <= Watch::Match::CacheX+4.7f)
        {
            Photo(TEXT("21-Locker"));
            Go(Step::Equip);
        }
        break;
    case Step::Equip:
        if (P.armed())
        {
            Require(P.quest == 3 && P.ammo == Watch::Magazine && P.charges == 8 &&
                !P.shots && P.weapon == 0 && P.other == 12,TEXT("Starter loadout and charges"));
            Go(Step::Guide);
        }
        else if (P.x > Watch::Match::CacheX+1.47f) Walk(.12f);
        else if (Frames%3 == 0) Hold(Key::Use);
        break;
    case Step::Guide:
        if (Frames == 9)
        {
            Require(Pawn->Gun->IsVisible(),TEXT("Rifle visible after pickup"));
            Photo(TEXT("22-Repeater"));
        }
        if (Frames >= 14) { Hold(Key::Guide); Go(Step::GuidePage); }
        break;
    case Step::GuidePage:
        if (Frames == 3) Raw(EKeys::Right);
        if (Frames == 7)
        {
            Require(Party->Page == Page::Guide && Party->Codex == 1,TEXT("Field guide navigation"));
            Photo(TEXT("23-Guide"));
        }
        if (Frames >= 12) { Hold(Key::Guide); Go(Step::Bench); }
        break;
    case Step::Bench:
        if (Frames > 2 && Party->Page == Page::Play)
        {
            Hold(Key::Bench);
            Go(Step::Fit);
        }
        break;
    case Step::Fit:
        if (Frames == 3) Raw(EKeys::Down);
        if (Frames == 6)
        {
            Require(Party->Page == Page::Bench && Party->BenchIndex == 1,TEXT("Select next rifle"));
            Raw(EKeys::Up);
        }
        if (Frames == 9) Raw(EKeys::L);
        if (Frames == 12) Raw(EKeys::R);
        if (Frames == 15) Raw(EKeys::C);
        if (Frames == 18)
        {
            Require(Party->BenchIndex == 0 && Party->Fittings == 7,TEXT("Barrel, optic and caliber selected"));
            Photo(TEXT("24-Fittings"));
        }
        if (Frames >= 21) { Raw(EKeys::Enter); Go(Step::Turn); }
        break;
    case Step::Turn:
        if (Party->Page != Page::Play || Frames < 3) break;
        Require(P.parts() == 7 && P.weapon == 0 && P.charges == 8,TEXT("Bench applied all fittings"));
        if (Look(0,-3.f) && P.magic.cooldown <= 0)
        {
            Hold(Key::NextSpell);
            Go(Step::Spell);
        }
        break;
    case Step::Spell:
        if (P.spell == 1 && Frames >= 3)
        {
            Hold(Key::Cast);
            Go(Step::Cast);
        }
        break;
    case Step::Cast:
        if (P.casts == 2 && Elapsed > .09f)
        {
            Require(P.lastSpell == 1 && P.castDistance > 0 && P.magic.energy < 100,
                TEXT("Coal spark cast along the aim ray"));
            Photo(TEXT("25-CoalSpark"));
            Hold(Key::Ice);
            Go(Step::Sight);
        }
        break;
    case Step::Sight:
        if (P.castLock > 0) break;
        Hold(Key::Aim);
        if (Elapsed > 1.08f && P.aiming && Controller.Aiming())
        {
            Require(P.round == 2 && P.optic == 1,TEXT("Aimed frost round"));
            Photo(TEXT("26-Sight"));
            Go(Step::Trigger);
        }
        break;
    case Step::Trigger:
        Hold(Key::Aim);
        if (Frames >= 5) { Hold(Key::Shoot); Go(Step::Fire); }
        break;
    case Step::Fire:
        if (P.shots <= 0) break;
        if (!Shots)
        {
            Shots = P.shots;
            Require(P.lastRound == 2 && P.charges == 8-Shots && P.ammo == Watch::Magazine-Shots,
                TEXT("Ammunition and charges spent exactly once per shot"));
            Photo(TEXT("27-Fired"));
        }
        if (P.cooldown <= 0 && Frames > 4)
        {
            Hold(Key::Reload);
            Go(Step::Reload);
        }
        break;
    case Step::Reload:
        if (!bLoading && P.reload > 0 && P.reload < P.reloadSeconds()*.51f)
        {
            bLoading = true;
            Photo(TEXT("28-Reload"));
        }
        if (bLoading && P.reload <= 0)
        {
            Require(P.ammo == Watch::Magazine && (P.lessons&32),TEXT("Reload completed"));
            Hold(Key::Swap);
            Go(Step::Swap);
        }
        break;
    case Step::Swap:
        bSwapping |= P.switching > 0;
        if (P.alternate && P.switching <= 0)
        {
            Require(bSwapping && P.melee() && P.weapon == 12 && P.other == 0 &&
                P.otherAmmo == Watch::Magazine && P.otherParts == 7,TEXT("Holstered rifle preserved"));
            Go(Step::Axe);
        }
        break;
    case Step::Axe:
        if (Frames == 5) Photo(TEXT("29-Axe"));
        if (Frames >= 10) { Hold(Key::Shoot); Go(Step::Swing); }
        break;
    case Step::Swing:
        if (P.shots <= Shots) break;
        if (P.windup <= 0)
        {
            Require(P.ammo == 0 && P.otherAmmo == Watch::Magazine && P.cooldown > 0,
                TEXT("Melee contact leaves rifle ammunition untouched"));
            Photo(TEXT("30-Swing"));
            Go(Step::Return);
        }
        break;
    case Step::Return:
        if (P.cooldown > 0 || P.switching > 0) break;
        if (P.alternate)
        {
            if (Frames%4 == 0) Hold(Key::Swap);
        }
        else
        {
            Require(P.weapon == 0 && P.parts() == 7 && P.ammo == Watch::Magazine && (P.lessons&63) == 63,
                TEXT("All journey lessons completed with restored rifle"));
            Hold(Key::Bench);
            Go(Step::Craft);
        }
        break;
    case Step::Craft:
        if (Frames <= 12 && Frames%3 == 0) Raw(EKeys::Down);
        if (Frames == 16)
        {
            Require(Party->Page == Page::Bench && Party->BenchIndex == 4 &&
                !Watch::Arsenal::has(P.owned,4),TEXT("Hearthbrand recipe before purchase"));
            Photo(TEXT("31-Recipe"));
        }
        if (Frames >= 21) { Raw(EKeys::Enter); Go(Step::Purchase); }
        break;
    case Step::Purchase:
        if (Party->Page == Page::Play && P.weapon == 4 && Frames > 5)
        {
            Require(Watch::Arsenal::has(P.owned,4) && P.charges == 8-Shots-Watch::Arsenal::get(4).cost &&
                P.ammo == P.capacity(),TEXT("Crafted pistol debited the displayed price"));
            Shots = P.shots;
            Hold(Key::Normal);
            Photo(TEXT("32-Hearthbrand"));
            Go(Step::Night);
        }
        break;
    case Step::Night:
        if (Frames == 6) Hold(Key::Ready);
        if (Match->phase == Watch::Phase::Night && Match->spawned && Match->night() > .98f)
        {
            Require(P.round == 0 && Match->nightLeft > 0 && Match->core > 0,TEXT("Timed survival night"));
            Photo(TEXT("33-FirstNight"));
            Go(Step::Engage);
        }
        break;
    case Step::Engage:
        if (P.shots > Shots && (P.impact == 2 || P.kills > 0))
        {
            Require(P.lastRound == 1 && P.magic.energy < 100,TEXT("Enchanted shot struck a prowler"));
            Photo(TEXT("34-Contact"));
            Go(Step::Finish);
        }
        else
        {
            // Track the nearest attacker using ordinary mouse events.
            const Watch::Enemy* Target = nullptr;
            float Best = P.gear().range;
            for (const auto& Foe : Match->enemies)
            {
                if (!Foe.alive || Foe.x <= P.x) continue;
                const float D = FMath::Sqrt(FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y));
                if (D < Best) { Best = D; Target = &Foe; }
            }
            if (!Target || Frames < 4) break;
            const FRotator Aim = FVector(Target->x-P.x,Target->y-P.y,1.09-P.eyeZ()).Rotation();
            if (Look(float(Aim.Yaw),float(Aim.Pitch)) && P.cooldown <= 0 && P.reload <= 0)
                Hold(Key::Shoot);
        }
        break;
    case Step::Finish:
        if (Frames < 12 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num() == 35,TEXT("Expected all 35 views"));
        for (const FString& File : Captures)
        {
            auto& Files = IFileManager::Get();
            if (Files.FileSize(*File) > 1024 && Files.GetTimeStamp(*File) >= Started-FTimespan::FromSeconds(1)) continue;
            if (Elapsed < 5.f) return;
            Require(false,*File);
            break;
        }
        if (bFailed) return;
        bDone = true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SURVIVAL PASS seed %u, opening, road, jump, crouch, satchel, ward, locker, guide, fittings, cast, ADS, shooting, reload, swap, melee, craft, first-night hit, %d screenshots"),
            Seed,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bFailed) return;
    const auto Send = [&](const FKey& K, bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    for (const FKey& K : Held) if (!Buttons.Contains(K)) Send(K,false);
    for (const FKey& K : Buttons) if (!Held.Contains(K)) Send(K,true);
    Held.Reset();
    Held.Append(Buttons);
}
#endif
