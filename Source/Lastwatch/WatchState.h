#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "WatchGame.h"
#include "Footwork.h"
#include "LocalView.h"
#include "Shoulder.h"
#include "ReturnKit.h"
#include "Online/CoreOnline.h"
#include "WatchState.generated.h"

// A snapshot has a variable-length roster and enemy mask. One atomic
// property keeps every record and its offsets on the same simulation tick
// when a lost update coincides with a join, departure or a defeated enemy.
USTRUCT()
struct LASTWATCH_API FWatchWorldFrame
{
    GENERATED_BODY()

    UPROPERTY()
    TArray<uint8> Bytes;

    bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);
    bool operator==(const FWatchWorldFrame& Other) const { return Bytes==Other.Bytes; }
};

template<> struct TStructOpsTypeTraits<FWatchWorldFrame> : TStructOpsTypeTraitsBase2<FWatchWorldFrame>
{
    enum { WithNetSerializer=true, WithIdenticalViaEquality=true };
};

struct FWatchInput
{
    float Forward = 0.f;
    float Right = 0.f;
    float Yaw = 0.f;
    float Pitch = 0.f;
    bool bAiming = false;
    bool bTrigger = false;
    bool bTap = false;
    float Lease = 0.f;
    bool bSprint = false;
    bool bCrouch = false;
    Watch::Shoulder::Gate Lift{};
};

UCLASS()
class LASTWATCH_API AWatchState : public AGameStateBase
{
    GENERATED_BODY()

public:
    AWatchState();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    const Watch::Match& Read() const { return Simulation; }
    Watch::View::FPose LocalPose(int32 Slot) const
    {
        const auto Current=Watch::View::FPose::Read(Simulation.players[Slot],Inertia[Slot].velocity());
        return PreviousView[Slot].BetweenTicks(Current,StepDebt/Watch::View::Step);
    }
    float ViewRemainder() const { return StepDebt; }
    int32 AddWatcher(const FUniqueNetIdWrapper* Guest=nullptr);
    void RemoveWatcher(int32 Slot,const FUniqueNetIdWrapper* Guest=nullptr);
    void Control(int32 Slot, const FWatchInput& Input);
    void Lower(int32 Slot);
    void Command(int32 Slot, Watch::Action Action);
    void StartValley(uint32 Seed,bool bStory);
#if WITH_DEV_AUTOMATION_TESTS
    static float PacingDelta();
    bool PrepareHandling(int32 Weapon);
#endif
    bool RestoreDawn(FString& Message);
    void Fit(int32 Slot,int32 Id,int32 Parts);
    void CastSpell(int32 Slot,float Yaw,float Pitch);
    void ChooseArt(int32 Slot,int32 Id);

private:
    UPROPERTY(ReplicatedUsing=ReceiveFrame)
    FWatchWorldFrame Frame;

    UFUNCTION()
    void ReceiveFrame();

    Watch::Match Simulation;
    // Plain host memory only. Never serialized, saved, or replicated.
    Watch::ReturnKit::Locker<FUniqueNetIdWrapper> Returns;
    FWatchInput Inputs[Watch::PlayerCount];
    Watch::Footwork::State Inertia[Watch::PlayerCount];
    Watch::View::FPose PreviousView[Watch::PlayerCount];
    float StepDebt = 0.f;
    float BroadcastIn = 0.f;
    void Step(float Seconds);
    void RecordDawn();
    bool LocalWatch() const;
};
