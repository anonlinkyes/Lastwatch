#pragma once

#include "CoreMinimal.h"

namespace FoeMotion { struct FState; }
class AActor;
class UAudioComponent;
struct FWatchFieldStream;
namespace Watch::Collision { enum class Material : int; }
namespace Watch { struct Match; namespace Foley { struct Frame; } }

// Components belong to the scene. Local reports have their own voice budget so
// a volley from the rest of the party cannot cut off the player's rifle.
struct FWatchAudio
{
    enum ECue { RifleA, RifleB, Impact, Critical, Reload, CueCount };
    enum class ETouch : uint8 { Tab, Open, Fold, Grip, Turn, Return, Count };
    void Touch(ETouch Gesture);
    static const TArray<int16>& TouchPCM(ETouch Gesture);
    static bool HasRecordings();
    void Initialize(AActor* Owner);
    void Play(ECue Cue);
    void Shot(int32 Caliber, int32 Barrel);
    void RemoteShot(int32 Caliber, int32 Barrel, float DistanceMeters, float Pan);
    void Weapon(int32 Id, int32 Caliber, int32 Barrel, int32 Element, float Gain = 1.f);
    void RemoteWeapon(int32 Id, int32 Caliber, int32 Barrel, int32 Element, float DistanceMeters, float Pan);
    void FieldReport(const Watch::Match& World,int32 Source,int32 Listener,float Yaw,int32 Recent);
    void Cast(int32 Spell, float Gain = 1.f);
    void RemoteCast(int32 Spell, const FVector& Origin, const FVector& Target, bool bHit,
                    const FVector& Listener, float ViewYaw, float CastAge);
    // Forward one verified surface contact, never a muzzle flash or miss.
    // Spatial inputs in cm. A blade is already at contact when called.
    void SurfaceHit(int32 WeaponId, Watch::Collision::Material Surface, const FVector& StartCm,
                    const FVector& EndCm, const FVector& Normal, const FVector& ListenerCm,
                    float ViewYaw, bool bLocal, const Watch::Match& World);
    // A local ejected case strikes a surface. Positions are in world cm.
    void CaseLand(int32 WeaponId, const FVector& WorldPoint, const FVector& Listener, float ViewYaw,
                  float Gain, Watch::Collision::Material Surface, float Slide);
    void FoeStep(int32 Index, const FoeMotion::FState& Pose, float OrraCm=0.f);
    void Opening(float Clock, const FVector& ViewCm, float Yaw);
    void Ambience(float Clock, const FVector& ViewCm, float Yaw, const Watch::Match& Match, int32 Slot, bool bOnRoad = false);
    void ReloadProgress(float Previous, float Current, int32 Caliber, int32 Id = 0, int32 Barrel = 0,
                        float Duration = 0.f, bool bEmpty = false);
    void CancelReload();

private:
    static constexpr int32 LocalVoices = 12;
    static constexpr int32 RemoteVoices = 12;
    static constexpr int32 ActionStart = LocalVoices + RemoteVoices;
    static constexpr int32 TouchStart = ActionStart + 8;
    TWeakObjectPtr<UAudioComponent> Voices[TouchStart + 2];
    float Levels[TouchStart + 2]{};
    float LastVolume = -1.f;
    TWeakObjectPtr<UAudioComponent> FieldVoice;
    TSharedPtr<FWatchFieldStream,ESPMode::ThreadSafe> Field;
    uint32 LocalCount = 0, RemoteCount = 0, MagicCount = 0;
    TArray<int16> RemoteBuffer, WeaponBuffer;
    void Start(int32 Index, const TArray<int16>& PCM, float Level);
    void SendField(const Watch::Foley::Frame& Frame);
};
