#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "WatchKeys.h"
#include "WatchDawnFile.h"
#include "WatchParty.generated.h"

// A code is a locator, never proof of friendship. Only the Steam transport
// can supply the peer identity used at admission.
struct FWatchInvite
{
    FString Account;
    int32 Port = 0;

    static bool IsAccount(const FString& Value);
    static bool Parse(const FString& Text, FWatchInvite& Out);
    FString Code() const;
    FString Destination() const;
};

enum class EWatchSteamStatus : uint8
{
    Disabled, Missing, Account, Transport, Starting, Unavailable, Listener, Ready, WrongApp
};

// Inputs from the local subsystems. Evaluating the checklist never calls
// Steam, attempts a connection or exposes account numbers in menu strings.
struct FWatchSteamCheck
{
    enum class Availability : uint8 { Starting, Failed, Current, NeverTried };
    FString Account, Login;
    bool bCorrectApp = false, bCompatible = false, bFriends = false, bTransport = false;
    Availability Network = Availability::Starting, Authentication = Availability::Starting;
    FWatchInvite Bound;

    EWatchSteamStatus Status(const FWatchInvite* Hosting = nullptr) const;
    static bool AppMatches(int32 Configured, const FString& Active);
    static bool Retry(Availability Service, bool bExplicit);
    static const TCHAR* Summary(EWatchSteamStatus Status);
    static const TCHAR* Advice(EWatchSteamStatus Status);
};

enum class EWatchPage : uint8 { Welcome, NewGame, Join, Options, Keys, Play, Party, Connecting, ConfirmLeave, Slate, Well, Bench, Guide, Pip, Arts, Link };
enum class EWatchButton : uint8 { None, NewGame, Options, Paste, Resolution, Rate, Sensitivity, Volume,
                                  Keys, Rebind, NextKeys, Defaults, Apply, Solo, Host, Join, Back, Copy, Leave, Confirm, Quit, Story, Classic, Shuffle, SetSeed, Region, Music, RetrySteam, Continue, DisplayMode };

struct FWatchRow
{
    EWatchButton Action;
    FString Key, Label, Detail;
    int32 Binding = INDEX_NONE;
};

UCLASS()
class LASTWATCH_API UWatchParty : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void Shutdown() override;
    void Update(APlayerController& PC, bool bPlayReady = true);
    void CancelJoin(const FString& Reason);
    void Click(APlayerController& PC, EWatchButton Button, int32 Index = INDEX_NONE);
    bool Capture(const FKey& Key);
    FWatchKeys Keys;
    FWatchDawnInfo Dawn;
    bool bReturningToDawn=false;
    bool bDawnRecorded=false;
    FString DawnStatus;
    float DawnBannerUntil=-1.f;
    bool Capturing() const { return EditingKey != INDEX_NONE; }
    FString KeysHint() const;
    float RowStep() const { return Page==EWatchPage::Welcome && Dawn.bAvailable ? 76.f : Page == EWatchPage::Keys ? 37.f : Page==EWatchPage::Options ? 43.f : Page==EWatchPage::NewGame ? 49.f : 84.f; }
    bool AcceptPeer(const FString& Address, const FUniqueNetIdRepl& UniqueId) const;
    TArray<FWatchRow> Choices() const;
    EWatchPage Page = EWatchPage::Welcome;
    int32 SlatePage = 0, SlateEntry = 0, BenchIndex = 0, Fittings = 0, Codex = 0, ChosenArt = 0;
    bool bReadingArt = false;
    int32 PrimerPreview = INDEX_NONE;
    bool bPipStory = false;
    uint32 WorldSeed = 1048;
    float Intro = -1.f;
    bool InStory() const { return Intro >= 0; }
    void ToTown(bool bStory, bool bClassic = false);
    FString Message;
    bool IsHosting() const { return bHosting; }
    bool Online() const { return SteamState == EWatchSteamStatus::Ready && !LocalAccount.IsEmpty(); }
    const TCHAR* SteamSummary() const { return FWatchSteamCheck::Summary(SteamState); }
    bool FrontEnd() const
    {
        return Page==EWatchPage::Welcome || Page==EWatchPage::NewGame || Page==EWatchPage::Join ||
            Page==EWatchPage::Connecting || ((Page==EWatchPage::Options || Page==EWatchPage::Keys) && OptionsFrom==EWatchPage::Welcome);
    }
    float MusicScale() const { return SoundScale()*MusicLevel*.01f; }
    bool InMenu() const { return Page != EWatchPage::Play; }
    bool IsGuest() const { return bGuest; }
    bool IsTestingRoom() const { return bTestRoom; }
    float LookScale() const { return Sensitivity * .01f; }
    int32 FieldDisplay() const { return Overlay; }
    float SoundScale() const { return Volume * .01f; }

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend struct FWatchVisualPass;
    friend class FWatchOnboardingTest;
#endif
    bool bOffline = false;
    bool bHosting = false;
    bool bGuest = false;
    bool bTestRoom = false;
    bool bProbeStarted = false;
    bool bDisplayChecked = false;
    EWatchSteamStatus SteamState = EWatchSteamStatus::Missing;
    double SteamProbeUntil = 0;
    double CheckAt = 0;
    double Deadline = 0;
    FString LocalAccount;
    FWatchInvite Invite;
    EWatchPage OptionsFrom = EWatchPage::Welcome;
    int32 Sensitivity = 100, Volume = 100, MusicLevel = 70, EditMusic = 70;
    int32 Overlay = 0, EditOverlay = 0;
    int32 EditSensitivity = 100, EditVolume = 100;
    int32 EditRate = 0, EditResolution = 0;
    int32 KeysPage = 0;
    int32 EditingKey = INDEX_NONE;
    FWatchKeys EditedKeys;
    void ApplyOptions();

    void RefreshSteam(APlayerController& PC, bool bRetryTransport = false);
    void Host(APlayerController& PC, int32 Port);
    void Join(APlayerController& PC, const FString& Code);
    void ResetParty(const FString& Reason);
    void NetworkError(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Failure, const FString& Error);
    void TravelError(UWorld* World, ETravelFailure::Type Failure, const FString& Error);
};
