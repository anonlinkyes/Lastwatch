#include "WatchController.h"
#include "WatchMode.h"
#include "ArsenalRig.h"
#include "GunCycle.h"
#include "RuthsAnswer.h"
#include "FallOfHome.h"
#include "WatchState.h"
#include "WatchScene.h"
#include "SixTicketStory.h"
#include "WatchParty.h"
#include "WatchHUD.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "InputKeyEventArgs.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#endif

void AWatchController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWatchController, Slot);
}

float AWatchController::TerrainFade() const
{
    return IsValid(Scene) ? Scene->TerrainFade() : 0.f;
}

const Watch::Match* AWatchController::ViewMatch() const
{
#if WITH_DEV_AUTOMATION_TESTS
    if (LastStage!=INDEX_NONE) return &Bench;
#endif
    const auto* State = GetWorld()->GetGameState<AWatchState>();
    return State ? &State->Read() : nullptr;
}

void AWatchController::ServerControls_Implementation(float Ahead, float Across, float Yaw, float Pitch,
                                                      bool bAds, bool bTrigger, uint8 Sequence, uint8 Stance)
{
    if (AWatchState* State = GetWorld()->GetGameState<AWatchState>())
    {
        // Send the press count with every move, so one dropped packet cannot lose a quick tap.
        const bool bPressed = Sequence != SeenTrigger;
        SeenTrigger = Sequence;
        State->Control(Slot, {Ahead, Across, Yaw, Pitch, bAds, bTrigger, bPressed, 0.f, bool(Stance&1), bool(Stance&2)});
    }
}

void AWatchController::ServerLower_Implementation(uint8 LastTrigger)
{
    SeenTrigger=LastTrigger;
    if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->Lower(Slot);
}

void AWatchController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    InspectWeapon=INDEX_NONE;
    bFiring=bSight=false;
    bSuppressFire=true;
    // Do not deliver a trigger that was queued just before focus moved.
    if(IsLocalController() && Slot>=0 && GetWorld() && !GetWorld()->bIsTearingDown)
        ServerLower(TriggerSequence);
}

void AWatchController::ServerAction_Implementation(uint8 Action)
{
    if (Action >= static_cast<uint8>(Watch::Action::Count)) return;
    if (AWatchState* State = GetWorld()->GetGameState<AWatchState>())
        State->Command(Slot, static_cast<Watch::Action>(Action));
}

void AWatchController::ServerCast_Implementation(float Yaw,float Pitch)
{
    if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->CastSpell(Slot,Yaw,Pitch);
}

bool AWatchController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Params.Event == IE_Pressed)
        if (auto* Party = GetGameInstance<UWatchParty>(); Party && Party->Capture(Params.Key)) return true;
    return Super::InputKey(Params);
}

bool AWatchController::UpdateParty(UWatchParty& Party)
{
    Party.Update(*this);
    const auto Before=Party.Page;
    bool bRow=false;
    const bool bMenu = Party.InMenu();
    if (WasInputKeyJustPressed(EKeys::Escape)) Party.Click(*this,EWatchButton::Back);
    else if (!FieldInput(Party) && bMenu && !Party.Capturing())
    {
        const auto Rows = Party.Choices();
        const AWatchHUD* HUD = Cast<AWatchHUD>(GetHUD());
        const int32 Hit = HUD && WasInputKeyJustPressed(EKeys::LeftMouseButton) ?
            HUD->HoveredRow(*this,Party) : INDEX_NONE;
        for (int32 I=0; I<Rows.Num(); ++I)
        {
            const auto& Row = Rows[I];
            const FKey Numbers[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
            const FKey Hotkey = Row.Binding != INDEX_NONE && I < 8 ? Numbers[I] :
                Row.Key == TEXT("Esc") ? EKeys::Escape : Row.Key == TEXT("Del") ? EKeys::Delete : FKey(FName(*Row.Key));
            if (I == Hit || WasInputKeyJustPressed(Hotkey))
            {
                Party.Click(*this,Row.Action,Row.Binding);
                bRow=true;
                break;
            }
        }
    }
    const bool bOpen = Party.InMenu();
    if(Scene && (Party.Page!=Before || bRow))
    {
        using E=FWatchAudio::ETouch;
        Scene->Touch(Party.Page==Before ? E::Tab:!bOpen || WasInputKeyJustPressed(EKeys::Escape) ? E::Fold:E::Open);
    }
    if (bOpen != bool(bShowMouseCursor))
    {
        bShowMouseCursor = bOpen;
        bSight = bFiring = false;
        bSuppressFire = IsInputKeyDown(Party.Keys[EWatchKey::Shoot]);
        if (bOpen) ServerLower(TriggerSequence);
        if (!FApp::IsUnattended())
        {
            if (bOpen) SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
                                   .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
            else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
    }
    return bMenu || bOpen;
}

void AWatchController::ReadControls(float DeltaTime)
{
    const auto* Party = GetGameInstance<UWatchParty>();
    if (!Party) return;
    const FWatchKeys& Bindings = Party->Keys;
    bSight = IsInputKeyDown(Bindings[EWatchKey::Aim]);
    float MX = 0.f, MY = 0.f;
    GetInputMouseDelta(MX, MY);
    const float Sensitivity = (bSight ? .064f : .115f) * Party->LookScale();
    LookYaw = float(FRotator::NormalizeAxis(LookYaw + MX*Sensitivity));
    LookPitch = FMath::Clamp(LookPitch + MY*Sensitivity, -85.f, 85.f);
    SetControlRotation(FRotator(LookPitch, LookYaw, 0));

    const float Ahead = float(IsInputKeyDown(Bindings[EWatchKey::Forward])) - float(IsInputKeyDown(Bindings[EWatchKey::Backward]));
    const float Across = float(IsInputKeyDown(Bindings[EWatchKey::Right])) - float(IsInputKeyDown(Bindings[EWatchKey::Left]));
    if (!IsInputKeyDown(Bindings[EWatchKey::Shoot])) bSuppressFire = false;
    const bool bHeld = !bSuppressFire && IsInputKeyDown(Bindings[EWatchKey::Shoot]);
    const bool bTap = !bSuppressFire && WasInputKeyJustPressed(Bindings[EWatchKey::Shoot]);
    SendIn -= DeltaTime;
    if (SendIn <= 0 || bTap || bFiring != bHeld || HasAuthority())
    {
        if (bTap) ++TriggerSequence;
        const uint8 Stance = (IsInputKeyDown(Bindings[EWatchKey::Sprint]) ? 1 : 0) |
                             (IsInputKeyDown(Bindings[EWatchKey::Crouch]) ? 2 : 0);
        ServerControls(Ahead, Across, LookYaw, LookPitch, bSight, bHeld, TriggerSequence,Stance);
        bFiring = bHeld;
        SendIn = FMath::Clamp(SendIn + 1.f/50.f, 0.f, 1.f/50.f);
    }

    const auto Key = [this](FKey Button, Watch::Action Action)
    {
        if (WasInputKeyJustPressed(Button)) ServerAction(static_cast<uint8>(Action));
    };
    Key(Bindings[EWatchKey::Jump], Watch::Action::Jump);
    Key(Bindings[EWatchKey::Use], Watch::Action::Use);
    Key(Bindings[EWatchKey::Ready], Watch::Action::Ready);
    Key(Bindings[EWatchKey::Reload], Watch::Action::Reload);
    Key(Bindings[EWatchKey::Normal], Watch::Action::Normal);
    Key(Bindings[EWatchKey::Fire], Watch::Action::Fire);
    Key(Bindings[EWatchKey::Ice], Watch::Action::Ice);
    Key(Bindings[EWatchKey::Thunder], Watch::Action::Thunder);
    Key(Bindings[EWatchKey::Power], Watch::Action::Power);
    Key(Bindings[EWatchKey::Speed], Watch::Action::Speed);
    Key(Bindings[EWatchKey::Restart], Watch::Action::Restart);
    Key(Bindings[EWatchKey::Bond], Watch::Action::Bond);
    Key(Bindings[EWatchKey::Guard], Watch::Action::Guard);
    Key(Bindings[EWatchKey::Scout], Watch::Action::Scout);
    // Either wheel direction reaches the other slot. A single frame of
    // wheel pulses and the key combined still produces only one request.
    const bool SwapNow=WasInputKeyJustPressed(Bindings[EWatchKey::Swap]) ||
        WasInputKeyJustPressed(EKeys::MouseScrollUp) || WasInputKeyJustPressed(EKeys::MouseScrollDown);
    if(SwapNow) ServerAction(uint8(Watch::Action::Swap));
    if(SwapNow || bHeld || bTap || bSight || WasInputKeyJustPressed(Bindings[EWatchKey::Reload]) ||
        WasInputKeyJustPressed(Bindings[EWatchKey::Cast]) || IsInputKeyDown(Bindings[EWatchKey::Sprint]))
        InspectWeapon=INDEX_NONE;
    else if(WasInputKeyJustPressed(Bindings[EWatchKey::Inspect]))
    {
        InspectWeapon=InspectWeapon==INDEX_NONE ? ViewMatch()->players[Slot].weapon : INDEX_NONE;
        InspectTime=0.f;
    }
    if(WasInputKeyJustPressed(Bindings[EWatchKey::Cast])) ServerCast(LookYaw,LookPitch);
    Key(Bindings[EWatchKey::NextSpell],Watch::Action::NextSpell);
}

void AWatchController::ShowWorld(AWatchPawn* Body, const Watch::Match& Match, float DeltaTime)
{
    const Watch::Player& Local = Match.players[Slot];
    const auto* State=GetWorld()->GetGameState<AWatchState>();
    const bool bLive=State && &State->Read()==&Match;
    auto View=Watch::View::FPose::Read(Local);
    float FractionalTime=0;
    if(bLive && HasAuthority())
    {
        View=State->LocalPose(Slot);
        FractionalTime=State->ViewRemainder();
    }
    else if(bLive) View=PeerView.Sample(View,Match.clock,DeltaTime);
    Body->SetActorLocation(View.Position);

    const bool bReady = Local.hp > 0 && Local.reload <= 0 &&
        (Match.phase == Watch::Phase::Day || Match.phase == Watch::Phase::Night);
    const FRotator Look(LookPitch, LookYaw, 0);
    Rifle.Weapon=Local.weapon;
    Rifle.bEmpty=Local.ammo==0;
    Rifle.bStowing=Local.switching>Watch::Match::ChangeSeconds*.5f && Local.hp>0;
    Rifle.bReplicated=!HasAuthority();
    Rifle.bRenderPace=bLive;
    Rifle.SwingDelay=Local.melee()?Local.shotDelay():0.f;
    Rifle.SwingLeft=Local.cooldown;
    Body->Eye->SetWorldRotation(Look);
    Rifle.AimSeconds = Local.raiseTime();
    Rifle.RecoilScale = Local.kick();
    Rifle.Zoom = Local.optic ? 48.f : 52.f;
    // Only advance a live timer within its current tick. Completion, the
    // hidden swap and permission to fire still belong to the simulation.
    const float Load=Local.reload>0 ? FMath::Max(.0001f,Local.reload-FractionalTime) : 0.f;
    Rifle.Update(DeltaTime,Match.clock,View.Position,Look,bSight && bReady && !Local.melee() && Local.switching<=0 && Local.castLock<=0,Local.shots,Load,
                 Local.reloadSeconds(),Local.sprinting,Local.landing,Local.z,Local.vertical,View.Crouch);
    Body->Eye->SetRelativeLocation(FVector(0,0,165.f-57.f*View.Crouch)+Rifle.EyeShift);
    const float Swap=FMath::Max(Rifle.bStowing ? Watch::Match::ChangeSeconds*.5f : 0.f,Local.switching-FractionalTime);
    const bool ArmedNow=Local.armed() && Local.hp>0 && !bWaitingForWorld;
    if(!ArmedNow) Rifle.DrawPhase=1;
    else if(!Rifle.bPreviouslyArmed) Rifle.DrawPhase=0;
    else if(Swap>0)
        Rifle.DrawPhase=Rifle.bStowing ? 1.f : FMath::Clamp(1.f-2.f*Swap/Watch::Match::ChangeSeconds,0.f,1.f);
    else Rifle.DrawPhase=FMath::Min(1.f,Rifle.DrawPhase+DeltaTime/.47f);
    if(Local.reload>0 || Local.cooldown>0 || bFiring || bSight) Rifle.DrawPhase=1;
    Rifle.bPreviouslyArmed=ArmedNow;
    const float SwapWeight=Rifle.bStowing ?
        FRifleMotion::Ease(0.f,1.f,2.f-2.f*Swap/Watch::Match::ChangeSeconds) : 0.f;
    const float ArtWeight=FRifleMotion::Ease(0,.22f,Local.castLock)*(1.f-FRifleMotion::Ease(.5f,.63f,Local.castLock));
    Rifle.CastPhase=ArtWeight;
    Rifle.InspectPhase=0;
    RodLower=FMath::FInterpConstantTo(RodLower,Local.creel.active()?1.f:0.f,DeltaTime,4.9f);
    const float Dip=FMath::Max(SwapWeight+.48f*ArtWeight,FRifleMotion::Ease(0.f,1.f,RodLower));
    if(Dip>0)
        Rifle.Grip*=FRifleMotion::Around(FVector(21,16,-14),FRotator(-50*Dip,14*Dip,-12*Dip),FVector(0,8*Dip,-29*Dip));
    if(Rifle.DrawPhase<1.f && !Rifle.bStowing)
    {
        // Lead the barrel out of the sling. The stock settles after the
        // support hand seats, with a small damped check at the shoulder.
        const float T=Rifle.DrawPhase;
        const float Up=1.f-FRifleMotion::Ease(.015f,.76f,T);
        const float Fold=1.f-FRifleMotion::Ease(.12f,.92f,T);
        const float Catch=FRifleMotion::Ease(.54f,.765f,T)*(1.f-FRifleMotion::Ease(.765f,1.f,T));
        Rifle.Grip*=FRifleMotion::Around(FVector(21,16,-14),FRotator(-46*Up+2.8f*Catch,
            17*Fold-2*Catch,-29*Fold+2.3f*Catch),FVector(-8*Fold+1.4f*Catch,9*Up,-32*Up+1.6f*Catch));
    }
    if(InspectWeapon!=INDEX_NONE)
    {
        if(!bLive || Local.weapon!=InspectWeapon || !bReady || !Local.armed() || Local.sprinting ||
            Local.cooldown>0 || Local.switching>0 || Local.castLock>0 || Local.creel.active() || bShowMouseCursor ||
            bWaitingForWorld || bSight || bFiring || Local.z>0)
            InspectWeapon=INDEX_NONE;
        else
        {
            using E=FWatchAudio::ETouch;
            const float Earlier=InspectTime;
            InspectTime+=DeltaTime;
            if(Earlier==0.f) Scene->Touch(E::Grip);
            else if(Earlier<.83f && InspectTime>=.83f) Scene->Touch(E::Turn);
            else if(Earlier<2.01f && InspectTime>=2.01f) Scene->Touch(E::Return);
            Rifle.Grip*=FRifleMotion::Inspect(InspectWeapon,InspectTime);
            Rifle.InspectPhase=InspectTime/FRifleMotion::InspectDuration;
            if(InspectTime>=FRifleMotion::InspectDuration) InspectWeapon=INDEX_NONE;
        }
    }
    if(!Local.melee())
    {
        const FVector Barrel=Watch::ArsenalArt::sockets(Local.weapon,Local.barrel).muzzle;
        const FVector Reach=Rifle.Grip.TransformPosition(Barrel);
        const float Contact=Watch::FStockClearance::obstruction(Match,Local,Look,Reach);
        if(CoverPose.advance(DeltaTime,Contact)>0.f)
            Rifle.Grip*=CoverPose.offset(Rifle.Aim,(1.f-Rifle.Run)*(1.f-FMath::Min(1.f,Dip)));
    }
    else CoverPose={};
    Rifle.PickBlend=0.f;
    if(!Local.weapon) PickTurn={};
    if(Local.weapon)
    {
        const float Delay=Local.shotDelay();
        const float Swing=Local.melee() ? Rifle.Swing : 0.f;
        const bool EquippedPick=Local.weapon==Watch::Reclaim::Tool;
        const float PickBlend=PickTurn.Update(DeltaTime,EquippedPick,EquippedPick && Match.pickReady(Slot),Swing,Delay);
        Rifle.PickBlend=PickBlend;
        const auto Pose=Watch::ArsenalArt::pose(Local.weapon,Local.barrel,Rifle.Reload,
            Rifle.Action,Swing,Match.clock,Rifle.Grip,Delay,PickBlend,
            Watch::GunCycle::action(Local.weapon,Rifle.ShotAge),Rifle.ContactResponse(Local.impact,DeltaTime),
            Rifle.ShotAge,Rifle.Run,Local.ammo==0,Local.capacity()-Local.ammo);
        Rifle.Palm=Pose.Palm; Rifle.Sleeve=Pose.Sleeve; Rifle.Pack=Pose.Pack;
        Rifle.Digits=Pose.Digits; Rifle.Knuckles=Pose.Knuckles;
        Rifle.Thumb=Pose.Thumb; Rifle.Trigger=Pose.Trigger;
        Rifle.Bolt=Pose.Bolt; Rifle.Loop=Pose.Loop; Rifle.bCartridge=Pose.bCartridge;
        Rifle.Grip=Pose.Swing*Rifle.Grip;
    }
    Body->Eye->SetFieldOfView(Rifle.Fov);
    Body->Gun->SetRelativeTransform(Rifle.Grip);
    Scene->BindRifle(Body->Gun,Rifle,Local,Watch::Answer::fitted(Match,Slot,Local.weapon),
        Watch::SixTicket::equipped(Match,Slot),DeltaTime);
#if WITH_DEV_AUTOMATION_TESTS
    if (StudyFrame > 0 && TerrainFade()<=0.f) SampleMotion(Local);
#endif
    const UWatchParty* Party = GetGameInstance<UWatchParty>();
    const bool Front=Party && Party->FrontEnd();
    // A slow move across the rail line reveals the chosen town at dusk.
    // Keep the real pawn and control rotation untouched behind the title.
    if(Front)
    {
        FrontSeconds+=FMath::Min(.1f,DeltaTime);
        const float Glide=FMath::Sin(FrontSeconds*.094f);
        const FVector Where(1455.f+68.f*Glide,-312.f+86.f*FMath::Sin(FrontSeconds*.11f),
            311.f+22.f*FMath::Sin(FrontSeconds*.16f));
        const FRotator Bearing(1.34f,151.25f+2.76f*Glide,0);
        Body->Eye->SetWorldLocationAndRotation(Where,Bearing);
        Body->Eye->SetFieldOfView(74.f);
        Scene->LocalFeedback(Match,Slot,Where,Bearing);
    }
    else
    {
        FrontSeconds=0.f;
        Scene->LocalFeedback(Match,Slot,Body->Eye->GetComponentLocation(),Look);
    }
    Scene->Present(Match, DeltaTime, Slot, Front,Front?Party->WorldSeed:0u);
}

void AWatchController::PlayerTick(float DeltaTime)
{
#if WITH_DEV_AUTOMATION_TESTS
    static const bool bPacing = FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WatchPacing")) &&
        FParse::Param(FCommandLine::Get(),TEXT("NoSteam")) && FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen"));
    if (bReceived && bPacing && Slot==0 && GetNetMode()==NM_Standalone)
    {
        DeltaTime=1.f/144.f;
        DrivePacing();
    }
    else if (bReceived && FApp::IsUnattended() && FParse::Param(FCommandLine::Get(), TEXT("WatchMotionStudy")))
    {
        DeltaTime = 1.f/60.f;
        MotionStudy();
    }
    else if (bReceived && FWatchBootStudy::Enabled()) BootStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchPennyStudy::Enabled()) PennyStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchDawnStudy::Enabled()) DawnStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchSixStudy::Enabled()) SixStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchSupperStudy::Enabled()) SupperStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchJourneyStudy::Enabled()) JourneyStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchBondStudy::Enabled()) BondStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchArtsStudy::Enabled()) ArtsStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchFirstWatchStudy::Enabled()) FirstWatchStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchPracticeStudy::Enabled()) PracticeStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchCreelStudy::Enabled()) CreelStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchYardStudy::Enabled()) YardStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchGardenStudy::Enabled()) GardenStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchAnswerStudy::Enabled()) AnswerStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchHarvestStudy::Enabled()) HarvestStudy.Update(*this,DeltaTime);
    else if (bReceived && FWatchMailStudy::Enabled()) MailStudy.Update(*this,DeltaTime);
    else if (bReceived && FParse::Param(FCommandLine::Get(), TEXT("WatchTitle"))) MenuProbe();
    else if (bReceived && FParse::Param(FCommandLine::Get(), TEXT("WatchControls"))) ControlProbe(DeltaTime);
#endif
    Super::PlayerTick(DeltaTime);
    if (!IsLocalController() || !GetLocalPlayer() || GetNetMode() == NM_DedicatedServer) return;
    AWatchPawn* Body = Cast<AWatchPawn>(GetPawn());
    const Watch::Match* Match = ViewMatch();
    if (!Body || !Match || Slot < 0 || Slot >= Watch::PlayerCount || !Match->players[Slot].active)
    {
        if (UWatchParty* Pending = GetGameInstance<UWatchParty>(); Pending && Pending->Page == EWatchPage::Connecting)
        {
            if (WasInputKeyJustPressed(EKeys::Escape)) Pending->CancelJoin(TEXT("Join cancelled."));
            else Pending->Update(*this,false);
        }
        return;
    }
    if (!IsValid(Scene))
    {
        Scene = GetWorld()->SpawnActor<AWatchScene>();
        if (!IsValid(Scene)) return;
        bReceived = false;
    }
    if (!bReceived)
    {
        bReceived = true;
        bShowMouseCursor = false;
        if (!FApp::IsUnattended()) SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        SetViewTarget(Body);
        UE_LOG(LogTemp, Display, TEXT("Lastwatch first person ready. Slot %d of %d."), Slot, Match->count());
    }
    UWatchParty* Party = GetGameInstance<UWatchParty>();
#if WITH_DEV_AUTOMATION_TESTS
    static const bool bGallery = FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("NoSteam")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("WatchGallery")) ||
         FParse::Param(FCommandLine::Get(),TEXT("WatchGaitFilm")) ||
         FParse::Param(FCommandLine::Get(),TEXT("WatchScoreStudy")));
    if(bGallery && GetNetMode()==NM_Standalone && Slot==0)
    {
        StageGallery(Body);
        return;
    }
    if (Performance.Active() && FApp::IsUnattended() && GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("NoSteam")))
    {
        StageBenchmark(Body,DeltaTime);
        return;
    }
#endif
    if(LastWorldTime>=0 && (LastWorld!=Match->seed || LastWorldTime>Match->clock))
    {
        PeerView={};
        Rifle=FRifleMotion{};
        CoverPose={};
        RodLower=0.f;
        PickTurn={};
        LookYaw=Match->players[Slot].yaw;
        LookPitch=Match->players[Slot].pitch;
        bSight=bFiring=false;
        bSuppressFire=Party && IsInputKeyDown(Party->Keys[EWatchKey::Shoot]);
        SetControlRotation(FRotator(LookPitch,LookYaw,0));
    }
    LastWorld=Match->seed;
    LastWorldTime=Match->clock;
    const bool bMenu = Party && UpdateParty(*Party);
    if(Party && Party->bReturningToDawn)
    {
        Party->bReturningToDawn=false;
        PeerView={};
        Rifle=FRifleMotion{};
        CoverPose={};
        PickTurn={};
        RodLower=SendIn=0.f;
        LastWorld=Match->seed;
        LastWorldTime=Match->clock;
        LookYaw=Match->players[Slot].yaw;
        LookPitch=Match->players[Slot].pitch;
        bSight=bFiring=false;
        bSuppressFire=IsInputKeyDown(Party->Keys[EWatchKey::Shoot]);
        SetControlRotation(FRotator(LookPitch,LookYaw,0));
        Scene->ResumeAtDawn();
    }
    if(Party && Party->InStory())
    {
        if(Body->Gun->IsVisible()) Body->Gun->SetVisibility(false,true);
        if(!bMenu)
        {
            Party->Intro+=FMath::Min(.1f,DeltaTime);
            if(WasInputKeyJustPressed(EKeys::Enter)) Party->Intro=FallOfHome::Duration;
        }
        if(Party->Intro<FallOfHome::Duration)
        {
            // Use the crossing to prepare the road before the first playable frame.
            if(Party->Intro>.5f) Scene->StageValley(Match->seed,Match->seed!=0,Match->wayline,DeltaTime);
            Scene->Opening(Body->Eye,Party->Intro);
            Music.Update(this,Match,Slot,DeltaTime,false,Party->MusicScale(),false,Party->Intro);
            return;
        }
        Party->Intro=-1.f;
        Scene->CloseOpening();
        LookYaw=180; LookPitch=-3;
        SetControlRotation(FRotator(LookPitch,LookYaw,0));
        Rifle=FRifleMotion{};
        CoverPose={};
        PickTurn={};
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (Party && Party->IsTestingRoom() && FWatchArtsNet::Enabled()) ArtsNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchCreelNet::Enabled()) CreelNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchYardNet::Enabled()) YardNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchGardenNet::Enabled()) GardenNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchAnswerNet::Enabled()) AnswerNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchSupperNet::Enabled()) SupperNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchSupportNet::Enabled()) SupportNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchHarvestNet::Enabled()) HarvestNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FWatchPickupNet::Enabled()) PickupNet.Update(*this,*Match,DeltaTime);
    else if (Party && Party->IsTestingRoom() && FParse::Param(FCommandLine::Get(), TEXT("WatchNetProbe"))) NetworkProbe(*Match, DeltaTime);
    else
#endif
    if (!bMenu)
    {
        // Test the destination too. On travel the previous world may still
        // be fully visible until Present runs later in this very tick.
        const bool Waiting=!Scene->CanPlay(Match->seed,Match->wayline);
        if(Waiting)
        {
            if(!bWaitingForWorld) ServerLower(TriggerSequence);
            bFiring=bSight=false;
            bSuppressFire=Party && IsInputKeyDown(Party->Keys[EWatchKey::Shoot]);
            SendIn=0.f;
        }
        else ReadControls(DeltaTime);
        bWaitingForWorld=Waiting;
    }
    const auto& Local=Match->players[Slot];
    const bool ShowGun=!bMenu && Local.armed() && Local.hp>0;
    if(Body->Gun->IsVisible()!=ShowGun) Body->Gun->SetVisibility(ShowGun,true);
    Music.Update(this,Match,Slot,DeltaTime,Party && Party->FrontEnd(),Party ? Party->MusicScale() : .7f,Local.onRoad() || Local.outside());
#if WITH_DEV_AUTOMATION_TESTS
    const double StartShow=Pacing ? FPlatformTime::Seconds() : 0.;
#endif
    ShowWorld(Body, *Match, DeltaTime);
#if WITH_DEV_AUTOMATION_TESTS
    if(Pacing) MeasurePacing(*Body,Local,1000.*(FPlatformTime::Seconds()-StartShow));
#endif
    if (bMenu && Body->Gun->IsVisible()) Body->Gun->SetVisibility(false,true);
}

#if WITH_DEV_AUTOMATION_TESTS
void AWatchController::MenuProbe()
{
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("NoSteam"))) return;
    UWatchParty* Party = GetGameInstance<UWatchParty>();
    if (!Party) return;
    using Page = EWatchPage;
    const Watch::Match* Match = ViewMatch();
    const auto Check = [&](bool bPass)
    {
        if (!bPass)
        {
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH MENU failed at frame %d page=%d cursor=%d shots=%d x=%.5f forward=%s use=%s prompt='%s'"),
                MenuFrames,int32(Party->Page),int32(bShowMouseCursor),Match ? Match->players[0].shots : -1,
                Match ? Match->players[0].x : -1.f,*Party->Keys[EWatchKey::Forward].ToString(),
                *Party->Keys[EWatchKey::Use].ToString(),*Party->Keys.Format("E   Use"));
            FPlatformMisc::RequestExit(false);
        }
    };
    const auto Capture = [](const TCHAR* Name)
    {
        if (!FApp::CanEverRender()) return;
        const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Watch"));
        IFileManager::Get().MakeDirectory(*Path,true);
        FScreenshotRequest::RequestScreenshot(Path / Name,false,false);
    };
    ++MenuFrames;
    static const FKey Sequence[] = {EKeys::O,EKeys::V,EKeys::M,EKeys::F,EKeys::R,EKeys::Enter,
        EKeys::J,EKeys::V,EKeys::Escape,EKeys::N,EKeys::H,EKeys::D,EKeys::Escape,EKeys::O,
        EKeys::V,EKeys::Escape,EKeys::L,EKeys::Escape,EKeys::Escape,
        EKeys::Escape,EKeys::O,EKeys::K,EKeys::One,EKeys::I,EKeys::Tab,EKeys::Tab,
        EKeys::One,EKeys::T,EKeys::Escape,EKeys::Enter,EKeys::Escape,EKeys::W,EKeys::I,
        // Reopen the actual menu without changing the user’s saved settings.
        EKeys::Escape,EKeys::O,EKeys::H,EKeys::Escape,EKeys::O,EKeys::H,EKeys::Enter,EKeys::Escape,
        EKeys::Escape,EKeys::O,EKeys::H,EKeys::Enter,EKeys::Escape,
        EKeys::Escape,EKeys::O,EKeys::H,EKeys::Enter,EKeys::Escape};
    if (MenuFrames == 50)
    {
        Check(Party->Page == Page::Welcome && !Party->Online());
        Capture(TEXT("Menu.png"));
    }
    if (MenuFrames < 60) return;
    if (!Match) { Check(false); return; }
    const int32 Step = (MenuFrames-60)/5;
    const int32 Tick = (MenuFrames-60)%5;
    if (Step >= UE_ARRAY_COUNT(Sequence))
    {
        Check(Party->Page == Page::Play && !bShowMouseCursor && !Match->players[0].shots);
        Check(Party->Keys[EWatchKey::Forward] == EKeys::I && Party->Keys[EWatchKey::Use] == EKeys::T &&
              Party->Keys.Format("E   Use") == TEXT("T   Use") && Match->players[0].x > 1.71f);
        if (IsEngineExitRequested()) return;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH OVERLAY PASS cancellation, essentials, hidden, restored"));
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH KEYBINDS PASS old key released, remapped movement and prompts"));
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH MENU PASS options, offline join and host, solo, Escape, cancel leave, resume"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    // One render frame can miss the fixed 60 Hz movement update entirely.
    // Give both the original and rebound keys six simulation steps, sending
    // a single press and release. Bound the wait if gameplay stops ticking.
    if (Step == 31 || Step == 32)
    {
        if (Tick == 0)
        {
            ProbeElapsed = Match->clock;
            ProbeFrames = 0;
        }
        else if (Tick == 1)
        {
            const float HeldSeconds = Match->clock - ProbeElapsed;
            constexpr float Hold = .1f - UE_KINDA_SMALL_NUMBER;
            if (HeldSeconds < Hold && Party->Page == Page::Play && ++ProbeFrames < 1024)
            {
                --MenuFrames; // Revisit only the release step.
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH MENU movement key=%s held=%.4fs x=%.5f"),
                *Sequence[Step].ToString(),HeldSeconds,Match->players[0].x);
            Check(HeldSeconds >= Hold && Party->Page == Page::Play);
        }
    }
    if (Tick <= 1)
        InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Sequence[Step],
                                   Tick == 0 ? IE_Pressed : IE_Released, Tick == 0 ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    if (Tick != 3) return;
    switch (Step)
    {
    case 0: Check(Party->Page == Page::Options); break;
    case 4: Capture(TEXT("Options.png")); break;
    case 5: Check(Party->Page == Page::Welcome && FMath::IsNearlyEqual(Party->SoundScale(),.9f) &&
                  FMath::IsNearlyEqual(Party->LookScale(),1.25f)); break;
    case 7: Check(Party->Page == Page::Join && !Party->Message.IsEmpty()); Capture(TEXT("Join.png")); break;
    case 10: Check(Party->Page == Page::NewGame && !Party->IsHosting() && !Party->Message.IsEmpty()); Capture(TEXT("NewGame.png")); break;
    case 11: Check(Party->Page == Page::Play && !bShowMouseCursor); break;
    case 12: Check(Party->Page == Page::Party && bShowMouseCursor); Capture(TEXT("Escape.png")); break;
    case 15: Check(Party->Page == Page::Party && FMath::IsNearlyEqual(Party->SoundScale(),.9f)); break;
    case 16: Check(Party->Page == Page::ConfirmLeave); Capture(TEXT("Stay.png")); break;
    case 17: Check(Party->Page == Page::Party); break;
    case 21: Check(Party->Page == Page::Keys); break;
    case 22: Check(Party->Capturing()); break;
    case 23: Check(!Party->Capturing()); Capture(TEXT("Keybinds.png")); break;
    case 28: Check(Party->Page == Page::Options); break;
    case 31: Check(FMath::IsNearlyEqual(Match->players[0].x,1.7f)); break;
    case 32: Check(Match->players[0].x > 1.71f); break;
    case 36: Check(Party->Page==Page::Party && Party->FieldDisplay()==0); break;
    case 40: Check(Party->Page==Page::Play && Party->FieldDisplay()==1); Capture(TEXT("Essentials.png")); break;
    case 45: Check(Party->Page==Page::Play && Party->FieldDisplay()==2); Capture(TEXT("Hidden.png")); break;
    case 50: Check(Party->Page==Page::Play && Party->FieldDisplay()==0); Capture(TEXT("Guided.png")); break;
    default: break;
    }
}

// Simulate device events inside this game controller only. No desktop input,
// windows, files outside the game's own screenshots folder, or external tools.
void AWatchController::ControlProbe(float DeltaTime)
{
    const Watch::Match* Match = ViewMatch();
    if (!Match || Slot != 0 || !FApp::IsUnattended() || TerrainFade()>0.f) return;
    const Watch::Player& P = Match->players[0];
    const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(0);
    auto Button = [&](const FKey& Key, bool bDown)
    {
        InputKey(FInputKeyEventArgs(nullptr,Device,Key,bDown ? IE_Pressed : IE_Released,
                                     bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    auto Mouse = [&](float DX, float DY = 0.f)
    {
        InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::MouseX,DX,DeltaTime,1,FPlatformTime::Cycles64()));
        if (DY) InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::MouseY,DY,DeltaTime,1,FPlatformTime::Cycles64()));
    };
    auto Frame = [](const TCHAR* Label)
    {
        if (!FApp::CanEverRender()) return;
        const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Watch"));
        IFileManager::Get().MakeDirectory(*Path,true);
        FScreenshotRequest::RequestScreenshot(Path / Label,false,false);
    };
    auto Next = [&]()
    {
        UE_LOG(LogTemp, Display, TEXT("Lastwatch controls stage %d  Y %.2f yaw %.2f"), ProbeStep, P.y, LookYaw);
        ++ProbeStep;
        ProbeFrames = 0;
        ProbeElapsed = 0;
    };
    ++ProbeFrames;
    ProbeElapsed += FMath::Min(DeltaTime,.25f);
    if (ProbeElapsed > 25.f && ProbeStep != 0)
    {
        UE_LOG(LogTemp, Error, TEXT("LASTWATCH CONTROLS FAILED at stage %d"),ProbeStep);
        FPlatformMisc::RequestExit(false);
        return;
    }
    switch (ProbeStep)
    {
        case 0:
            if (ProbeFrames < (FApp::CanEverRender() ? 90 : 12)) break;
            Frame(TEXT("Day.png"));
            Next();
            break;
        case 1:
            if (ProbeFrames < 3) break;
            Mouse(60.f);
            Button(EKeys::D,true);
            Next();
            break;
        case 2:
            if (LookYaw < .3f || P.y < 2.7f) break;
            Button(EKeys::D,false);
            Mouse(-60.f);
            Button(EKeys::E,true);
            Next();
            break;
        case 3:
            Button(EKeys::E,false);
            if (Match->ripe || Match->wood != 6) break;
            Button(EKeys::A,true);
            Button(EKeys::W,true);
            Next();
            break;
        case 4:
            if (P.x < 2.7f) break;
            Button(EKeys::W,false);
            Next();
            break;
        case 5:
            if (P.y > -2.8f) break;
            Button(EKeys::A,false);
            Button(EKeys::E,true);
            Next();
            break;
        case 6:
            Button(EKeys::E,false);
            if (!P.talked) break;
            Mouse(0.f,-290.f);
            Next();
            break;
        case 7:
            if (ProbeFrames < 10) break;
            Frame(TEXT("Pip.png"));
            Next();
            break;
        case 8:
            if (ProbeFrames < 3) break;
            Mouse(0.f,290.f);
            Button(EKeys::C,true);
            Next();
            break;
        case 9:
            Button(EKeys::C,false);
            if (Match->fox.owner != Slot || Match->fox.points != 1) break;
            Button(EKeys::G,true);
            Next();
            break;
        case 10:
            Button(EKeys::G,false);
            if (Match->fox.guard != 1 || Match->fox.points != 0) break;
            UE_LOG(LogTemp, Display, TEXT("LASTWATCH COMPANION PASS bond and Guard"));
            Button(EKeys::N,true);
            Next();
            break;
        case 11:
            Button(EKeys::N,false);
            if (Match->phase != Watch::Phase::Night || Match->spawned < 4) break;
            Frame(TEXT("Night.png"));
            Next();
            break;
        case 12:
            if (ProbeElapsed < .24f) break;
            Frame(TEXT("Stride.png"));
            if (ProbeFrames < 4) break;
            Button(EKeys::RightMouseButton,true);
            Next();
            break;
        case 13:
            if (!bSawAim && Rifle.Aim > .18f && Rifle.Aim < .92f)
            {
                Frame(TEXT("Raising.png"));
                bSawAim = true;
            }
            if (Rifle.Aim < .999f || ProbeFrames < 5) break;
            Frame(TEXT("Sight.png"));
            Next();
            break;
        case 14:
            if (ProbeFrames < 3) break;
            Button(EKeys::LeftMouseButton,true);
            Next();
            break;
        case 15:
            Button(EKeys::LeftMouseButton,false);
            Button(EKeys::RightMouseButton,false);
            if (!P.shots || P.ammo == Watch::Magazine) break;
            if (!bSawKick && Rifle.Spring > .22f)
            {
                bSawKick = true;
                Frame(TEXT("Firing.png"));
            }
            if (!bSawKick) break;
            Button(EKeys::R,true);
            Next();
            break;
        case 16:
            Button(EKeys::R,false);
            if (P.reload <= 0) break;
            Next();
            break;
        case 17:
            if (P.reload > 0 && !bSawFeed && Rifle.bCartridge && Rifle.Reload >= .46f)
            {
                bSawFeed = true;
                Frame(TEXT("Reloading.png"));
            }
            if (P.ammo != Watch::Magazine || P.reload > 0) break;
            if (!(bSawAim && bSawFeed && bSawKick))
            {
                UE_LOG(LogTemp, Error, TEXT("LASTWATCH MOTION failed raise=%d kick=%d reload=%d"),bSawAim,bSawKick,bSawFeed);
                FPlatformMisc::RequestExit(false);
                break;
            }
            UE_LOG(LogTemp, Display, TEXT("LASTWATCH MOTION PASS raise, recoil, feed and recovery"));
            Button(EKeys::W,true);
            Button(EKeys::LeftShift,true);
            Next();
            break;
        case 18:
            if (!P.sprinting || ProbeElapsed < .25f) break;
            Frame(TEXT("Sprint.png"));
            Button(EKeys::SpaceBar,true);
            Next();
            break;
        case 19:
            Button(EKeys::SpaceBar,false);
            if (P.z < .55f) break;
            Frame(TEXT("Jump.png"));
            Button(EKeys::LeftShift,false);
            Button(EKeys::W,false);
            Next();
            break;
        case 20:
            if (P.z > 0 || P.sprinting) break;
            Button(EKeys::LeftControl,true);
            Next();
            break;
        case 21:
            if (P.crouch < .99f || P.eyeZ() > 1.1f) break;
            Frame(TEXT("Crouch.png"));
            Button(EKeys::LeftControl,false);
            Next();
            break;
        default:
            if (P.crouch != 0) break;
            UE_LOG(LogTemp, Display, TEXT("LASTWATCH MOVEMENT PASS sprint, jump, land, crouch and stand"));
            UE_LOG(LogTemp, Display, TEXT("LASTWATCH CONTROLS PASS"));
            FPlatformMisc::RequestExit(false);
            break;
    }
}

// The headless test drives the same owner RPCs as human players. The host and
// the client must independently observe a kill by the remote slot to pass.
#endif
