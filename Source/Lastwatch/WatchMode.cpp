#include "WatchMode.h"
#include "WatchController.h"
#include "WatchState.h"
#include "WatchParty.h"
#include "WatchHUD.h"
#include "WatchGuestGate.h"
#include "Camera/CameraComponent.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#if PLATFORM_WINDOWS
#include "SteamSocketsNetDriver.h"
#include "IPAddress.h"
#endif

namespace
{
    bool SteamListener(UWorld* World)
    {
#if PLATFORM_WINDOWS
        const auto* Party=World ? World->GetGameInstance<UWatchParty>() : nullptr;
        auto* Driver=World ? World->GetNetDriver() : nullptr;
        if(!World || World->bIsTearingDown || !Party || !Party->IsHosting() || Party->IsTestingRoom() || !Driver ||
            !Driver->IsA<USteamSocketsNetDriver>() || World->GetNetMode()!=NM_ListenServer) return false;
        // The plugin also supports IP. Only the P2P listener qualifies.
        const auto Bound=Driver->GetLocalAddr();
        return Bound && Bound->IsValid() && Bound->GetProtocolType()==FName(TEXT("SteamSocketsP2P"));
#else
        return false;
#endif
    }

    Watch::GuestGate::Status GuestStatus(UWorld* World,const FUniqueNetIdWrapper& Guest,
                                        const AWatchController* Ignore=nullptr)
    {
        Watch::GuestGate::Check Gate(Guest,SteamListener(World));
        if (Gate.status()!=Watch::GuestGate::Status::Free) return Gate.status();
        for(auto It=World->GetPlayerControllerIterator();It;++It)
        {
            const auto* Other=Cast<AWatchController>(It->Get());
            if(!Other || Other==Ignore) continue;
            const auto* Existing=Other->GetPlayerState<APlayerState>();
            if(Existing) Gate.observe(Other->GetSlot(),Existing->GetUniqueId());
        }
        return Gate.status();
    }

    const FUniqueNetIdWrapper* ReturningGuest(AWatchController& Controller)
    {
        const auto* State=Controller.GetPlayerState<APlayerState>();
        if (Controller.IsLocalController() || !State) return nullptr;
        const auto& Guest=State->GetUniqueId();
        return GuestStatus(Controller.GetWorld(),Guest,&Controller)==Watch::GuestGate::Status::Free ? &Guest:nullptr;
    }
}

AWatchPawn::AWatchPawn()
{
    bReplicates = true;
    bOnlyRelevantToOwner = true;
    SetReplicateMovement(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Eye->SetupAttachment(RootComponent);
    Eye->SetRelativeLocation(FVector(0,0,165));
    Eye->SetFieldOfView(88.f);
    // Keep the reticle projection and socket positions identical to world
    // space, but reserve a smaller depth range for the first-person rig.
    Eye->SetEnableFirstPersonScale(true);
    Eye->SetFirstPersonScale(.43f);
    Gun = CreateDefaultSubobject<USceneComponent>(TEXT("Grip"));
    Gun->SetupAttachment(Eye);
    SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
}

AWatchMode::AWatchMode()
{
    DefaultPawnClass = AWatchPawn::StaticClass();
    PlayerControllerClass = AWatchController::StaticClass();
    GameStateClass = AWatchState::StaticClass();
    HUDClass = AWatchHUD::StaticClass();
}

AActor* AWatchMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (!IsValid(StartPoint))
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        StartPoint = GetWorld()->SpawnActor<APlayerStart>(FVector(170,0,0), FRotator::ZeroRotator, Params);
    }
    return StartPoint;
}

void AWatchMode::PreLogin(const FString& Options, const FString& Address,
                           const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (!ErrorMessage.IsEmpty()) return;
    const UWatchParty* Party = GetGameInstance<UWatchParty>();
    const AWatchState* State = GetGameState<AWatchState>();
    if (!Party || !Party->AcceptPeer(Address, UniqueId))
        ErrorMessage = Party && Party->IsHosting() && !Party->Online() && !Party->IsTestingRoom()
            ? TEXT("Host Steam link unavailable.")
            : TEXT("This watch is open to Steam friends of the host only.");
    else if (GuestStatus(GetWorld(),UniqueId)==Watch::GuestGate::Status::Occupied)
        ErrorMessage = Watch::GuestGate::Closing;
    else if (!State || State->Read().count() >= Watch::PlayerCount)
        ErrorMessage = TEXT("All ten watch posts are occupied.");
}

APlayerController* AWatchMode::Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
                                      const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    // Two connections may both pass PreLogin before either finishes loading.
    // Recheck at NMT_Join, before spawning a controller or consuming a kit.
    if (Cast<UNetConnection>(NewPlayer) && GuestStatus(GetWorld(),UniqueId)==Watch::GuestGate::Status::Occupied)
    {
        ErrorMessage=Watch::GuestGate::Closing;
        return nullptr;
    }
    return Super::Login(NewPlayer,InRemoteRole,Portal,Options,UniqueId,ErrorMessage);
}

void AWatchMode::PostLogin(APlayerController* NewPlayer)
{
    AWatchController* PC = CastChecked<AWatchController>(NewPlayer);
    PC->AssignSlot(GetWorld()->GetGameState<AWatchState>()->AddWatcher(ReturningGuest(*PC)));
    Super::PostLogin(NewPlayer);
    if (PC->GetSlot() == INDEX_NONE && GameSession)
        GameSession->KickPlayer(PC, FText::FromString(TEXT("All ten watch posts are occupied.")));
}

void AWatchMode::Logout(AController* Exiting)
{
    AWatchController* PC = Cast<AWatchController>(Exiting);
    UWorld* World = GetWorld();
    AWatchState* State = World ? World->GetGameState<AWatchState>() : nullptr;
    if (PC && IsValid(State) && PC->GetSlot()!=INDEX_NONE)
    {
        State->RemoveWatcher(PC->GetSlot(),ReturningGuest(*PC));
        PC->AssignSlot(INDEX_NONE);
    }
    Super::Logout(Exiting);
}
