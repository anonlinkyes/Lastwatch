#include "WatchState.h"
#include "WatchParty.h"
#include "WatchPacket.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool FWatchWorldFrame::NetSerialize(FArchive& Ar,UPackageMap*,bool& bOutSuccess)
{
    bOutSuccess=false;
    constexpr uint32 Max=Watch::Packet::MaxBytes;
    uint32 Count=Ar.IsLoading() ? 0u : uint32(Bytes.Num());
    if(Count>Max) { Ar.SetError(); return true; }
    Ar.SerializeInt(Count,Max+1);
    if(Ar.IsError() || Count>Max) { Ar.SetError(); return true; }
    if(Ar.IsLoading())
    {
        // A short archive must leave the previous snapshot untouched.
        TArray<uint8> Incoming;
        Incoming.SetNumUninitialized(Count);
        if(Count) Ar.Serialize(Incoming.GetData(),Count);
        if(!Ar.IsError()) Bytes=MoveTemp(Incoming);
    }
    else if(Count) Ar.Serialize(Bytes.GetData(),Count);
    bOutSuccess=!Ar.IsError();
    return true;
}

AWatchState::AWatchState()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = true;
    bAlwaysRelevant = true;
    SetNetUpdateFrequency(30.f);
    SetMinNetUpdateFrequency(15.f);
}

void AWatchState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWatchState, Frame);
}

void AWatchState::ReceiveFrame()
{
    if (!HasAuthority() && !Watch::decode(Frame.Bytes.GetData(), Frame.Bytes.Num(), Simulation))
        UE_LOG(LogTemp, Warning, TEXT("Lastwatch rejected an incomplete world update. bytes=%d"),Frame.Bytes.Num());
}

void AWatchState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Returns.clear();
    Super::EndPlay(EndPlayReason);
}

int32 AWatchState::AddWatcher(const FUniqueNetIdWrapper* Guest)
{
    if (!HasAuthority()) return INDEX_NONE;
    const int32 Slot=Returns.join(Simulation,Guest,FPlatformTime::Seconds());
    if(Slot!=INDEX_NONE)
    {
        PreviousView[Slot]={};
        Inputs[Slot] = {};
        Inertia[Slot] = {};
        BroadcastIn = 0.f;
        UE_LOG(LogTemp, Display, TEXT("Lastwatch joined slot %d. Roster %d."), Slot, Simulation.count());
    }
    return Slot;
}

void AWatchState::RemoveWatcher(int32 Slot,const FUniqueNetIdWrapper* Guest)
{
    if (!HasAuthority() || Slot < 0 || Slot >= Watch::PlayerCount) return;
    Inputs[Slot] = {};
    Inertia[Slot] = {};
    Returns.hold(Simulation,Slot,Guest,FPlatformTime::Seconds());
    const Watch::ReturnKit::WatchPoint Before(Simulation);
    Simulation.leave(Slot);
    if(Slot==0 || Before.changed(Simulation))
    {
        Returns.clear();
        for (int32 I=0; I<Watch::PlayerCount; ++I) { Inputs[I]={}; Inertia[I]={}; PreviousView[I]={}; }
    }
    BroadcastIn = 0.f;
}

void AWatchState::Lower(int32 Slot)
{
    if(!HasAuthority() || Slot<0 || Slot>=Watch::PlayerCount) return;
    Inputs[Slot]={};
    // No queued or held actions. Retain the actual direction of the weapon
    // for people who can still see this keeper while a menu is open.
    Inputs[Slot].Yaw=Simulation.players[Slot].yaw;
    Inputs[Slot].Pitch=Simulation.players[Slot].pitch;
}

void AWatchState::Control(int32 Slot, const FWatchInput& Input)
{
    if (!HasAuthority() || Slot < 0 || Slot >= Watch::PlayerCount || !Simulation.players[Slot].active) return;
    if (!FMath::IsFinite(Input.Yaw) || !FMath::IsFinite(Input.Pitch) ||
        !FMath::IsFinite(Input.Forward) || !FMath::IsFinite(Input.Right)) return;
    FWatchInput& Current = Inputs[Slot];
    const bool bPending = Current.bTap;
    const auto Lift=Current.Lift;
    Current = Input;
    Current.Lift=Lift;
    Current.bTap |= bPending;
    Current.Yaw = FMath::Clamp(Input.Yaw, -180.f, 180.f);
    Current.Pitch = FMath::Clamp(Input.Pitch, -85.f, 85.f);
    Current.Forward = FMath::Clamp(Input.Forward, -1.f, 1.f);
    Current.Right = FMath::Clamp(Input.Right, -1.f, 1.f);
    Current.Lease = .30f;
}

void AWatchState::StartValley(uint32 Seed,bool bStory)
{
    if (!HasAuthority()) return;
    Returns.clear();
    for (int32 I=0; I<Watch::PlayerCount; ++I) { Inputs[I]={}; Inertia[I]={}; PreviousView[I]={}; }
    Simulation.begin(Seed,bStory);
    StepDebt=BroadcastIn=0;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH started seed %u story %d roster %d"),Seed,int(bStory),Simulation.count());
}

#if WITH_DEV_AUTOMATION_TESTS
bool AWatchState::PrepareHandling(int32 Weapon)
{
    const TCHAR* Args=FCommandLine::Get();
    if(!HasAuthority() || GetNetMode()!=NM_Standalone || Simulation.count()!=1 || !Simulation.players[0].active ||
        !FApp::IsUnattended() || !FParse::Param(Args,TEXT("WatchMotionStudy")) ||
        !FParse::Param(Args,TEXT("WatchHandling")) || !FParse::Param(Args,TEXT("NoSteam")) ||
        !FParse::Param(Args,TEXT("RenderOffScreen")) || Weapon<0 || Weapon>=12)
        return false;
    StartValley(1048,false);
    auto& Keeper=Simulation.players[0];
    Keeper.owned|=1<<Weapon;
    return Simulation.equip(0,Weapon,0);
}
#endif

bool AWatchState::LocalWatch() const
{
    const auto* Party=GetGameInstance<UWatchParty>();
    return HasAuthority() && GetNetMode()==NM_Standalone && Party && !Party->IsHosting() &&
        !Party->IsGuest() && !Party->IsTestingRoom() && Simulation.players[0].active &&
        Simulation.count()==1 && FWatchDawnFile::Enabled();
}

void AWatchState::RecordDawn()
{
    if(!Simulation.seed || !LocalWatch()) return;
    auto* Party=GetGameInstance<UWatchParty>();
    FString Detail;
    const bool Written=FWatchDawnFile::Save(Simulation,Detail);
    Party->Dawn=FWatchDawnFile::Inspect();
    Party->DawnStatus=Detail;
    Party->DawnBannerUntil=Simulation.clock+(Written ? 4.f : 9.f);
    Party->bDawnRecorded|=Written;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH sunrise stored=%d day=%d outpost=%d %s"),
        int32(Written),Simulation.worldDay(),int32(Simulation.wayline),*Detail);
}

bool AWatchState::RestoreDawn(FString& Message)
{
    const auto* Party=GetGameInstance<UWatchParty>();
    if(!LocalWatch() || !Party || Party->Page!=EWatchPage::Welcome)
    {
        Message=TEXT("Continue is only available at the solo title screen.");
        return false;
    }
    if(!FWatchDawnFile::Load(Simulation,Message)) return false;
    Returns.clear();
    for(int32 I=0;I<Watch::PlayerCount;++I) { Inputs[I]={}; Inertia[I]={}; PreviousView[I]={}; }
    Inputs[0].Yaw=Simulation.players[0].yaw;
    Inputs[0].Pitch=Simulation.players[0].pitch;
    StepDebt=BroadcastIn=0;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH sunrise resumed day=%d outpost=%d"),Simulation.worldDay(),int32(Simulation.wayline));
    return true;
}

void AWatchState::Fit(int32 Slot,int32 Id,int32 Parts)
{
    if(HasAuthority()) Simulation.equip(Slot,Id,Parts);
}

void AWatchState::ChooseArt(int32 Slot,int32 Id)
{
    if(HasAuthority() && Simulation.learn(Slot,Id)) BroadcastIn=0.f;
}

void AWatchState::CastSpell(int32 Slot,float Yaw,float Pitch)
{
    if(!HasAuthority() || !FMath::IsFinite(Yaw) || !FMath::IsFinite(Pitch) ||
        FMath::Abs(Yaw)>180.f || FMath::Abs(Pitch)>85.f) return;
    // Aim belongs to the cast event, even if the unreliable look packet missed.
    if(Simulation.cast(Slot,Yaw,Pitch)) BroadcastIn=0.f;
}

void AWatchState::Command(int32 Slot, Watch::Action Action)
{
    if (!HasAuthority()) return;
    const Watch::ReturnKit::WatchPoint Before(Simulation);
    const bool bHeldMercy=Simulation.canDepart();
    const bool bLastVote=Simulation.epilogue && Simulation.phase==Watch::Phase::Day && !Simulation.wayline;
    Simulation.act(Slot, Action);
    if(Slot==0 && ((bHeldMercy && Simulation.wayline) || (bLastVote && Simulation.canDepart())))
        RecordDawn();
    if(Before.changed(Simulation))
    {
        // A restart rewinds the watch clock. The prior keeper is still on
        // disk until the first new dawn, but does not belong to this run.
        if(Action==Watch::Action::Restart)
        {
            if(auto* Party=GetGameInstance<UWatchParty>())
            {
                Party->bDawnRecorded=false;
                Party->DawnBannerUntil=-1.f;
                Party->DawnStatus.Reset();
            }
        }
        Returns.clear();
        for (int32 I=0; I<Watch::PlayerCount; ++I) { Inputs[I]={}; Inertia[I]={}; PreviousView[I]={}; }
        StepDebt=BroadcastIn=0;
    }
}

void AWatchState::Step(float Seconds)
{
    for (int32 Slot = 0; Slot < Watch::PlayerCount; ++Slot)
    {
        FWatchInput& Input = Inputs[Slot];
        Watch::Player& Body = Simulation.players[Slot];
        PreviousView[Slot]=Watch::View::FPose::Read(Body,Inertia[Slot].velocity());
        if (!Body.active) continue;
        if (Body.hp <= 0 || Simulation.phase == Watch::Phase::Lost || Simulation.phase == Watch::Phase::Won)
        {
            Inertia[Slot] = {};
            Body.sprinting=Body.duck=false;
            Lower(Slot);
            continue;
        }
        if (Input.Lease <= 0.f)
        {
            Input = {};
            Input.Yaw = Body.yaw;
            Input.Pitch = Body.pitch;
        }
        Input.Lease -= Seconds;
        Body.yaw = Input.Yaw;
        Body.pitch = Input.Pitch;
        // Let the hand follow the player's turn until the sweep actually meets its target.
        if(Body.windup>0) Body.swingYaw=Body.yaw;
        if (Simulation.recall && Body.outside())
        {
            // The watch leads the way home. Keep free look, drop held movement and fire.
            Inertia[Slot] = {};
            Input.bTrigger=Input.bTap=false;
            Input.Lift={};
            continue;
        }
        const FVector2D Wish = FVector2D(Input.Forward, Input.Right).GetSafeNormal();
        const bool Request=Input.bTrigger || Input.bTap;
        const bool CanLift=Body.armed() && Body.reload<=0 && Body.castLock<=0 && Body.switching<=0;
        // A new input packet overwrites movement, but the sprint catch lives
        // across packets until the muzzle is forward or the action is cancelled.
        const bool BreakTrigger=Input.Lift.step(Body.weapon,Body.sprinting,Request,CanLift);
        const float Speed = Simulation.pace(Slot,Input.bSprint && !Wish.IsNearlyZero(),Input.bCrouch,
                                            Input.bAiming,Request || Input.Lift.queued || BreakTrigger);
        const FVector2D Direction = Wish.GetRotated(Input.Yaw);
        const auto Delta = Inertia[Slot].step(float(Direction.X),float(Direction.Y),Speed,
                                              Body.z <= 0 && Body.vertical <= 0,Seconds);
        const float BeforeX = Body.x, BeforeY = Body.y;
        Simulation.move(Slot, Delta.x, Delta.y);
        Inertia[Slot].resolve(Body.x-BeforeX,Body.y-BeforeY);
        if (Inertia[Slot].speed() < .1f) Body.sprinting = false;
        if(BreakTrigger && Simulation.fire(Slot,Input.Yaw,Input.Pitch)) BroadcastIn=0.f;
        Input.bTap = false;
    }
    const bool bDark=Simulation.phase==Watch::Phase::Night;
    Simulation.tick(Seconds);
    // Do not replace the last playable checkpoint with a final victory page.
    if(bDark && (Simulation.phase==Watch::Phase::Day || Simulation.canDepart())) RecordDawn();
}

#if WITH_DEV_AUTOMATION_TESTS
float AWatchState::PacingDelta()
{
    // Keep the drill's average cadence. Alternate short and long frames
    // so reusing the preceding frame's simulation time becomes observable.
    static const bool bUneven=FParse::Param(FCommandLine::Get(),TEXT("WatchUneven"));
    return (bUneven ? ((GFrameCounter&1) ? .6f : 1.4f) : 1.f)/144.f;
}
#endif

void AWatchState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !Simulation.count()) return;
    if(GetNetMode()==NM_ListenServer) Returns.expire(Simulation,FPlatformTime::Seconds());
    if (GetNetMode() == NM_Standalone)
        if (const auto* Party = GetGameInstance<UWatchParty>(); Party && (Party->InMenu() || Party->InStory())) return;
    constexpr float StepSize = Watch::View::Step;
#if WITH_DEV_AUTOMATION_TESTS
    // Screenshot readback stalls the wall clock. Sample exactly one tick
    // per study image, irrespective of file system or GPU timings.
    if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WatchMotionStudy")))
        DeltaSeconds = StepSize;
    static const bool bPacing=FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WatchPacing")) &&
        FParse::Param(FCommandLine::Get(),TEXT("NoSteam")) && FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen"));
    if (bPacing && GetNetMode()==NM_Standalone) DeltaSeconds=PacingDelta();
#endif
    StepDebt = FMath::Min(.25f, StepDebt + DeltaSeconds);
    while (StepDebt >= StepSize)
    {
        Step(StepSize);
        StepDebt -= StepSize;
    }
    if (GetNetMode() == NM_Standalone) return;
    BroadcastIn -= DeltaSeconds;
    if (BroadcastIn <= 0.f)
    {
        const auto Packet = Watch::encode(Simulation);
        if(Packet.empty())
        {
            UE_LOG(LogTemp,Error,TEXT("Lastwatch could not encode a valid snapshot. day=%d roster=%d enemies=%d"),
                Simulation.day,Simulation.count(),Simulation.remaining());
            BroadcastIn=1.f/30.f;
            return;
        }
        Frame.Bytes.Reset(static_cast<int32>(Packet.size()));
        Frame.Bytes.Append(Packet.data(), static_cast<int32>(Packet.size()));
        BroadcastIn = FMath::Max(0.f, BroadcastIn + 1.f/30.f);
        ForceNetUpdate();
    }
}
