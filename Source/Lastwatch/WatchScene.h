#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WatchAudio.h"
#include "FoeMotion.h"
#include "HunterFeet.h"
#include "OrraReach.h"
#include "TicketMotion.h"
#include "GateMotion.h"
#include "PipMotion.h"
#include "MarketRoute.h"
#include "VillagerMotion.h"
#include "WatchWeather.h"
#include "BrassMotion.h"
#include "WatchScene.generated.h"

namespace Watch
{
    struct Brush;
    struct Match;
    struct Piece;
    struct Player;
}

namespace Valley { struct FStream; }
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class USkeletalMesh;
class UPoseableMeshComponent;
class UAnimSequence;
class UStaticMeshComponent;
class UTexture2D;
class UCameraComponent;
struct FRifleMotion;

// Local presentation only. The shared match owns positions, damage and interaction rules.
UCLASS()
class LASTWATCH_API AWatchScene : public AActor
{
    GENERATED_BODY()

public:
    AWatchScene();
    void Present(const Watch::Match& State, float DeltaSeconds, int32 Slot, bool bFront = false, uint32 PreviewSeed = 1048u);
    void Opening(UCameraComponent* Camera,float Seconds);
    void CloseOpening();
    void ReportMaterials() const;
    void Touch(FWatchAudio::ETouch Gesture) { Audio.Touch(Gesture); }
    bool StageValley(unsigned Seed,bool Journey,bool Relief,float DeltaSeconds);
    bool TerrainReady() const { return !Terrain && TownAdds.IsEmpty() && TownDrops.IsEmpty(); }
    bool CanPlay(unsigned Seed,bool Relief) const
    {
        return RegionRoot && RegionSeed==Seed && bRoad==(Seed!=0) && bOutpost==Relief && ValleyOpacity<=0.f;
    }
    float TerrainFade() const { return ValleyOpacity; }
    // A keeper loaded at sunrise has no active fire, shot or prayer.
    void ResumeAtDawn() { FeedbackSeed=0; BrassShots=SeenShots=SeenCast=INDEX_NONE; }
    static void Dispose(USceneComponent* Group);
    void LocalFeedback(const Watch::Match& Match, int32 Slot, const FVector& Eye, const FRotator& View);
    void BindRifle(USceneComponent* Camera, const FRifleMotion& Motion, const Watch::Player& Local,bool bCoil,bool bHasTicket,float Step);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class AWatchController;
#endif
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Profiles;
    UPROPERTY() TObjectPtr<UStaticMesh> WestBell;
    UPROPERTY() TObjectPtr<UStaticMesh> MercyGuard;
    UPROPERTY() TObjectPtr<USkeletalMesh> FoundryArms;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> FoundryRifle;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> FoundryActions;
    UPROPERTY(Transient) TMap<uint32,TObjectPtr<UMaterialInstanceDynamic>> GloveDyes;
    void LoadFoundry();
    // Each visual slot keeps its mesh across frames. The match is still the
    // authority for travel, contact, shot, reload and death timing.
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> WeaponActions;
    UPROPERTY() TArray<TObjectPtr<USkeletalMesh>> CastMeshes;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> CastActions;
    UPROPERTY(Transient) TArray<TObjectPtr<UPoseableMeshComponent>> ActorsOnStage;
    UPROPERTY(Transient) TMap<uint32,TObjectPtr<UMaterialInstanceDynamic>> CastDyes;
    struct FPerformance
    {
        int32 CastId=INDEX_NONE;
        bool bUsed=false;
        float Cycle=0, Running=0, Strike=0;
        struct FPlant
        {
            FVector Anchor=FVector::ZeroVector, Release=FVector::ZeroVector;
            FQuat Facing=FQuat::Identity;
            float CatchUp=0.f;
            bool bPlanted=false;
        };
        FPlant Steps[2];
        Watch::HunterFeet::FTrack Hunter;
        FVector Previous=FVector::ZeroVector;
        double HipSink=0.;
        float JumpClock=-1.f, JumpAge=0.f, JumpHeight=0.f, JumpSpeed=0.f, Flight=0.f;
    };
    TArray<FPerformance> Performances;
    void LoadCast();
    UPoseableMeshComponent* Performer(int32 Slot,int32 CastId,const FTransform& Origin);
    void SampleTake(int32 Slot,int32 Take,float Progress,float Weight=1.f);
    void FinishTake(int32 Slot);
    void HideCast();
    void KeepWork(int32 Index,int32 Who,const FTransform& Base,float Clock,float Speech);
    bool AnimateDefender(int32 Index,int32 CastId,const Watch::Player& Player,const FTransform& Base,
                         float Clock,float Distance,float Dt,float Loading,FTransform* Attachments);
    bool AnimateHunter(int32 Index,int32 Kind,const FTransform& Base,float Clock,float Travel,
                       float Dt,float Depth,bool bEngaged,FTransform* EffectBones);
    bool AnimateRemains(int32 Index,float Sink);
    void SaveLastPose(int32 Index);
    void AnimateArms(UPoseableMeshComponent& Arms,const FRifleMotion& Motion,int32 Weapon);
    UStaticMeshComponent* Mount(USceneComponent* Parent,UStaticMesh* Model,FVector Position);
    UStaticMesh* ShapeFor(uint32 Key) const;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<UMaterialInterface> SignPaint;
    void BuildLettering();
    static constexpr int32 PaperStudy=40;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Studies;
    UPROPERTY() TObjectPtr<UMaterialInterface> ValleyPaint;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> ValleyLayers;
    void PrepareValley();
    UPROPERTY(Transient) TObjectPtr<USceneComponent> RegionRoot;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> EchoTrain;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Depot;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Pump;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> SupplyTent;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> SupperSpoon;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Keepsakes;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> WorkSites;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> CofferLids;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> FieldChips;
    int32 WorkStage[3]={-1,-1,-1};
    float WorkTime[3]={};
    void BuildHarvest(unsigned Seed);
    void UpdateHarvest(const Watch::Match& State);
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Hearth;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Trades;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Market;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Gorge;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> MailSites;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> SignalLights;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> ShopLights;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> OpeningParts;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> OpeningLights;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GatePennies;
    UPROPERTY() TObjectPtr<UMaterialInterface> FirePaint;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> FireLayers;
    unsigned RegionSeed = 0;
    TSharedPtr<Valley::FStream> Terrain;
    struct FTownBatch
    {
        TWeakObjectPtr<USceneComponent> Parent;
        uint32 Key;
        bool Shadows;
        TArray<FTransform> Instances;
    };
    TArray<FTownBatch> TownAdds;
    TArray<TWeakObjectPtr<USceneComponent>> TownDrops;
    bool bQueueTown=false;
    double TownStart=0., TownPeak=0.;
    void AdvanceTown(double SliceStart);
    void AttachBatch(USceneComponent* Parent,uint32 Key,bool Shadows,const TArray<FTransform>& Instances);
    float ValleyOpacity=0;
    bool bRoad = false, bOutpost = false;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Landmark;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> RelaySites;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Delivery;
    int32 PumpType = -1, Viewer = 0;
    FVector Viewpoint = FVector::ZeroVector;
    FRotator ViewAngles = FRotator::ZeroRotator;
    void BuildValley(unsigned Seed, bool bJourney, bool bRelief);
    void UpdateValley(const Watch::Match& State);
    void ScatterChips(FVector Origin,FVector Normal,int32 Count);
    void AgeChips(float Dt,bool Clear);
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Chips;
    TArray<float> ChipLife;
    int32 NextChip=0;
    void PrepareSurfaces();
    void WarmMaterials();
    void CheckMaterials();
    TSharedPtr<struct FWatchMaterialWarmup> Warmup;
    void SetSurface(UMaterialInstanceDynamic* Material,uint32 Pigment,bool bBright,bool bEquipment);
    float ShotSpan = 0;
    int32 SeenCast = INDEX_NONE;
    uint32 FeedbackSeed = 0;
    float FeedbackClock = -1.f;
    UPROPERTY(Transient) TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Palette;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Grade;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Horizon;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SkyPaint;
    UPROPERTY() TObjectPtr<UTexture2D> SkyFields;
    UPROPERTY() TObjectPtr<UMaterialInterface> CanopyPaint;
    UPROPERTY() TObjectPtr<UTexture2D> CanopyField;
    void PaintSky(float Night,float Seconds,bool bFerry=false,int Bells=0);
    UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Lanterns;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> GateLamps;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Breach;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> BreachLight;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GateVariants;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> PlotVariants;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GateBait;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> TurnedBed;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GardenBeds;
    // Registered components belong to the local pawn. Weak references
    // automatically release them when that pawn leaves or the map changes.
    struct FWeaponView
    {
        TWeakObjectPtr<UPoseableMeshComponent> Arms;
        TWeakObjectPtr<UStaticMeshComponent> Shoe;
        int32 Id=INDEX_NONE, Parts=INDEX_NONE;
        TWeakObjectPtr<USceneComponent> Cartridges[6];
        TWeakObjectPtr<USceneComponent> FeedPointer;
        TWeakObjectPtr<USceneComponent> Root, Palm, Digits, Knuckles, Thumb, Trigger, Sleeve, RightSleeve, Magazine, Bolt, Lever;
        TWeakObjectPtr<USceneComponent> ReturnCoil, RestingDial, LiveDial, TicketHook, Ticket;
        Watch::SixTicket::Pendulum Charm;
        bool Matches(USceneComponent* Parent,int32 Model,int32 Code) const;
    };
    FWeaponView Equipped, Holstered;
    TWeakObjectPtr<USceneComponent> RifleRoot;
    void Assemble(FWeaponView& Rig,USceneComponent* Camera,int32 Weapon,int32 Code,bool bStored);
    float LastNight = -1.f, LastSun = -1.f, LastFog = -1.f, TitleSeconds = 0.f;
    Watch::Weather::FState Air;
    bool bTitle = false;

    FWatchAudio Audio;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> ShotLight;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> WatchLight;
    UPROPERTY() TObjectPtr<UMaterialInterface> PowderPaint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> PowderGas;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Flash;
    bool bFreshJet=false;
    float JetPower=1.f;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Tracer;
    FVector Muzzle = FVector::ZeroVector;
    FVector ShotDirection = FVector::ForwardVector;
    float ShotAge = 1.f;
    float LastHit = 0.f;
    int32 SeenShots = INDEX_NONE;
    int32 PreviousRound = 0;
    float ReloadPhase = -1.f;
    bool bReloadFromEmpty=false;
    TArray<int32> HeardShots;
    void PrepareFeedback();
    void UpdateShot(float DeltaSeconds);

    FTransform PieceTransform(const Watch::Piece& Piece,uint32 Key) const;
    UInstancedStaticMeshComponent* MakeBatch(USceneComponent* Parent, uint32 Key, bool bShadows);
    USceneComponent* Build(USceneComponent* Parent, const Watch::Brush& Art,
                           const FVector& Location = FVector::ZeroVector, float Yaw = 0.f, bool bShadows = true);
    UPointLightComponent* MakeLight(const FVector& Location, uint32 Rgb, float Radius);
    void SetNight(float Night);

    // A foe's pieces address shared draw batches by index. Only transforms change during play.
    struct FBodyPart
    {
        FTransform Rest;
        int32 Slot;
        int32 Joint;
    };
    TArray<FBodyPart> Bodies[3];
    struct FCapturedPose
    {
        FTransform Rest[FoeMotion::JointCount];
        TArray<FTransform> LastPose;
        FTransform Frame;
        FVector Impulse = FVector::ZeroVector;
        float Age = 0.f;
        int32 Kind = INDEX_NONE, Id = 0;
    };
    TArray<FCapturedPose> Living, Fallen;
    void DropFoe(int32 Index,const Watch::Match& State);
    void AnimateFalls(float DeltaSeconds);
    TArray<FBodyPart> People[1+Watch::Villager::AppearanceCount], CastingHand, TeamKits[16];
    TArray<FBodyPart> Townspeople, SignalParts, TeamTicket, Pennants;
    TArray<FBodyPart> GateRails[3];
    Watch::GateMotion::State GateResponse[3];
    float LastGateSample=-1.f;
    void PoseSignal(const Watch::Match& State);
    struct FRemotePose
    {
        Watch::Villager::State Gait;
        Watch::SixTicket::Pendulum Charm;
        FVector Position = FVector::ZeroVector;
        float Yaw = 0.f;
        bool bSeen = false;
    };
    TArray<FRemotePose> Defenders;
    TArray<int32> SpellSlots, WeatherSlots, StrikeSlots;
    struct FMiracle
    {
        int32 Casts = INDEX_NONE, Shots = INDEX_NONE, Id = 0, OwnerIndex = 0;
        int32 SeenImpact = 0, Element = 0, Gift = INDEX_NONE, Combo = 0;
        bool bHit = false, bGateStrike=false;
        int32 Surface = 0;
        FVector ContactNormal=FVector::ZeroVector;
        float Age = 3.f;
        FVector Start = FVector::ZeroVector, End = FVector::ZeroVector;
        TArray<FVector> Links;
    };
    TArray<FMiracle> Prayers, Impacts;
    Watch::CaseMotion::Rack Spent;
    TArray<Watch::CaseMotion::Case> Casings;
    int32 BrassShots=INDEX_NONE;
    float BrassClock=-1.f;
    FVector BrassLocation=FVector::ZeroVector, BrassCarry=FVector::ZeroVector;
    void PoseBrass(const Watch::Match& State,float DeltaSeconds);
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> RuneLight;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> ContactLights;
    void PosePeople(const Watch::Match& State,float DeltaSeconds);
    void PoseMagic(const Watch::Match& State,float DeltaSeconds);
    void Drift(float DeltaSeconds);
    // One shared companion. The owner and reward come from the match. Paw
    // placement and follow smoothing are strictly local presentation.
    TArray<FBodyPart> PipParts, LineParts, YardParts;
    void PoseYard(const Watch::Match& State);
    void PoseCreel(const Watch::Match& State);
    FVector PipPosition = FVector(430, -300, 3);
    FVector PipGoal = PipPosition;
    FVector PipAnchor = FVector::ZeroVector;
    int32 PipPartner = INDEX_NONE;
    float PipYaw = 155.f;
    PipMotion::FState PipGait;
    Watch::Market::Route::Trail PipTrail;
    bool AnimateFox(const FTransform& Base,float Clock,float Travel,float YawStep,bool Bonded,bool Bell);
    void PosePip(const Watch::Match& State, float DeltaSeconds);
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> MovingMeshes;
    TArray<TArray<FTransform>> Poses;
    TArray<FVector2D> DrawPositions;
    TArray<FoeMotion::FState> Gaits;
    TArray<Watch::Orra::Echo> Reaches;
    TArray<int32> ReachSlots;
    int32 MoteSlot = INDEX_NONE;
    int32 ShardSlot = INDEX_NONE;
    void PrepareBreach();
    void UpdateBreach(float Time);
    void PrepareFoes();
    void PoseFoes(const Watch::Match& State, float DeltaSeconds);
};
