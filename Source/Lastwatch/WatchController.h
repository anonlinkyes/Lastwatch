#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WatchGame.h"
#include "RifleMotion.h"
#include "LocalView.h"
#include "StockClearance.h"
#include "ArsenalRig.h"
#include "WatchMusic.h"
#include "WatchPerformance.h"
#include "WatchJourneyStudy.h"
#include "WatchBondStudy.h"
#include "WatchArtsStudy.h"
#include "WatchFirstWatchStudy.h"
#include "WatchPracticeStudy.h"
#include "WatchHarvestStudy.h"
#include "WatchMailStudy.h"
#include "WatchArtsNet.h"
#include "WatchHarvestNet.h"
#include "WatchCreelStudy.h"
#include "WatchCreelNet.h"
#include "WatchYardStudy.h"
#include "WatchYardNet.h"
#include "WatchGardenStudy.h"
#include "WatchAnswerStudy.h"
#include "WatchGardenNet.h"
#include "WatchAnswerNet.h"
#include "WatchSupperNet.h"
#include "WatchSupportNet.h"
#include "WatchPickupNet.h"
#include "WatchBootStudy.h"
#include "WatchPennyStudy.h"
#include "WatchDawnStudy.h"
#include "WatchSixStudy.h"
#include "WatchSupperStudy.h"
#include "WatchController.generated.h"

class AWatchScene;
class AWatchPawn;
class AWatchState;
class UWatchParty;

UCLASS()
class LASTWATCH_API AWatchController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void FlushPressedKeys() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    int32 GetSlot() const { return Slot; }
    void AssignSlot(int32 Index) { Slot = Index; }
    const Watch::Match* ViewMatch() const;
    float TerrainFade() const;
    bool Aiming() const { return bSight; }

private:
    UPROPERTY(Replicated) int32 Slot = INDEX_NONE;
    UPROPERTY(Transient) TObjectPtr<AWatchScene> Scene;

    bool bSight = false;
    bool bFiring = false;
    bool bReceived = false;
    uint32 LastWorld = 0;
    float LastWorldTime = -1.f;
    bool bSuppressFire = false;
    bool bWaitingForWorld = false;
    uint8 TriggerSequence = 0;
    uint8 SeenTrigger = 0;
    float SendIn = 0.f;
    FRifleMotion Rifle;
    float InspectTime=0.f;
    int32 InspectWeapon=INDEX_NONE;
    Watch::View::FPeer PeerView;
    Watch::FStockClearance CoverPose;
    Watch::ArsenalArt::FPickTurn PickTurn;
    FWatchMusic Music;
    float LookYaw = 0.f;
    float LookPitch = 0.f;
    float FrontSeconds = 0.f;
    float RodLower = 0.f;

    UFUNCTION(Server, Unreliable)
    void ServerControls(float Ahead, float Across, float Yaw, float Pitch, bool bAds, bool bTrigger, uint8 Sequence, uint8 Stance);

    UFUNCTION(Server, Reliable)
    void ServerAction(uint8 Action);
    UFUNCTION(Server, Reliable)
    void ServerLower(uint8 LastTrigger);

    UFUNCTION(Server, Reliable)
    void ServerFit(uint8 Id,uint8 Parts);
    UFUNCTION(Server, Reliable)
    void ServerCast(float Yaw,float Pitch);
    UFUNCTION(Server, Reliable)
    void ServerChooseArt(uint8 Id);
    void ReadControls(float DeltaTime);
    bool FieldInput(UWatchParty& Party);
    bool UpdateParty(UWatchParty& Party);
    void ShowWorld(AWatchPawn* Body, const Watch::Match& Match, float DeltaTime);

#if WITH_DEV_AUTOMATION_TESTS
    FWatchJourneyStudy JourneyStudy;
    FWatchBondStudy BondStudy;
    friend struct FWatchBootStudy;
    FWatchBootStudy BootStudy;
    friend struct FWatchPennyStudy;
    FWatchPennyStudy PennyStudy;
    friend struct FWatchDawnStudy;
    FWatchDawnStudy DawnStudy;
    friend struct FWatchSixStudy;
    FWatchSixStudy SixStudy;
    friend struct FWatchSupperStudy;
    FWatchSupperStudy SupperStudy;
    FWatchArtsStudy ArtsStudy;
    FWatchFirstWatchStudy FirstWatchStudy;
    FWatchPracticeStudy PracticeStudy;
    friend struct FWatchHarvestStudy;
    FWatchHarvestStudy HarvestStudy;
    friend struct FWatchCreelStudy;
    FWatchCreelStudy CreelStudy;
    friend struct FWatchMailStudy;
    FWatchMailStudy MailStudy;
    friend struct FWatchArtsNet;
    FWatchArtsNet ArtsNet;
    friend struct FWatchHarvestNet;
    FWatchHarvestNet HarvestNet;
    friend struct FWatchCreelNet;
    FWatchCreelNet CreelNet;
    friend struct FWatchYardStudy;
    FWatchYardStudy YardStudy;
    friend struct FWatchYardNet;
    FWatchYardNet YardNet;
    friend struct FWatchGardenStudy;
    FWatchGardenStudy GardenStudy;
    friend struct FWatchAnswerStudy;
    FWatchAnswerStudy AnswerStudy;
    friend struct FWatchGardenNet;
    FWatchGardenNet GardenNet;
    friend struct FWatchAnswerNet;
    FWatchAnswerNet AnswerNet;
    friend struct FWatchSupperNet;
    FWatchSupperNet SupperNet;
    friend struct FWatchSupportNet;
    FWatchSupportNet SupportNet;
    friend struct FWatchPickupNet;
    FWatchPickupNet PickupNet;
    FWatchPerformance Performance;
    TSharedPtr<struct FWatchPacingStudy> Pacing;
    void DrivePacing();
    void MeasurePacing(AWatchPawn& Body, const Watch::Player& Local, double ShowMs);
    int32 LastStage = INDEX_NONE;
    Watch::Match Bench;
    void StageBenchmark(AWatchPawn* Body,float DeltaSeconds);
    TSharedPtr<struct FWatchVisualPass> VisualPass;
    void StageGallery(AWatchPawn* Body);
    bool bProbeVoted = false;
    bool bProbeHarvested = false;
    bool bProbeBonded = false;
    float ProbeShutdown = -1.f;
    TSharedPtr<struct FWatchDawnProbe> DawnProbe;
    TSharedPtr<struct FWatchNetMotion> NetMotion;
    void NetworkProbe(const Watch::Match& Match, float DeltaTime);
    int32 ProbeStep = 0;
    int32 ProbeFrames = 0;
    float ProbeElapsed = 0.f;
    void ControlProbe(float DeltaTime);
    void MenuProbe();
    void MotionStudy();
    void SampleMotion(const Watch::Player& Local);
    int32 StudyFrame = 0, CatchShot = 0;
    uint32 WorkshopChecks=0;
    int32 EntryFrames=0;
    double ChipPeak=0;
    int32 HandlingShot=0, HandlingChecks=0;
    float HandlingMin=0.f, HandlingMax=0.f;
    bool bCatchRan=false, bCatchError=false;
    int32 FeedShots=0,FeedFlash=0,FeedState=0,FeedMask=0;
    bool bFeedError=false;
    float LowestHand = 1.e4f, HighestHand = -1.e4f, LowestBarrel = 1.e4f, HighestBarrel = -1.e4f;
    int32 MenuFrames = 0;
    bool bSawAim = false, bSawKick = false, bSawFeed = false;
#endif
};
