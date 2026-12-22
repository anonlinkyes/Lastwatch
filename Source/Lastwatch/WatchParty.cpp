#include "WatchParty.h"
#include "WatchController.h"
#include "WatchDisplay.h"
#include "WatchTransport.h"
#include "WatchState.h"
#include "LandscapeRegions.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericApplication.h"
#include "Widgets/SWindow.h"

#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/LocalPlayer.h"
#include "Net/OnlineEngineInterface.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformApplicationMisc.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "OnlineSubsystem.h"
#if PLATFORM_WINDOWS
#include "SteamSocketsModule.h"
#include "SteamSocketsNetDriver.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
THIRD_PARTY_INCLUDES_START
#include <steam/steam_api.h>
THIRD_PARTY_INCLUDES_END
#endif

namespace
{
    constexpr TCHAR OpenWatchHint[]=TEXT("Watch open. Copy your code and send it privately.");
    // ClipboardCopy cannot confirm success. Never read the host's clipboard back.
    constexpr TCHAR CopiedWatchHint[]=TEXT("Check for LW4- before sending. C copies again.");
    constexpr TCHAR WatchTimeoutHint[]=TEXT("No reply. Check host is online. J then V retries.");

#if PLATFORM_WINDOWS
    FWatchSteamCheck::Availability WatchAvailability(ESteamNetworkingAvailability Value)
    {
        using Status=FWatchSteamCheck::Availability;
        if (Value==k_ESteamNetworkingAvailability_Current) return Status::Current;
        if (Value==k_ESteamNetworkingAvailability_NeverTried) return Status::NeverTried;
        if (Value<0 && Value!=k_ESteamNetworkingAvailability_Retrying) return Status::Failed;
        return Status::Starting;
    }

    void ReadSteamTransport(FWatchSteamCheck& Check, bool bRetry)
    {
        // The plugin starts these independently. Polling never initiates
        // work. Host, Paste or an existing host's Retry can revive a failed
        // service, including when both failed during the same outage.
        auto* Utils=SteamNetworkingUtils();
        auto* Sockets=SteamNetworkingSockets();
        Check.Network=WatchAvailability(Utils ? Utils->GetRelayNetworkStatus(nullptr) :
            k_ESteamNetworkingAvailability_CannotTry);
        if (Utils && FWatchSteamCheck::Retry(Check.Network,bRetry))
        {
            Utils->InitRelayNetworkAccess();
            Check.Network=WatchAvailability(Utils->GetRelayNetworkStatus(nullptr));
        }
        Check.Authentication=WatchAvailability(Sockets ? Sockets->GetAuthenticationStatus(nullptr) :
            k_ESteamNetworkingAvailability_CannotTry);
        if (Sockets && FWatchSteamCheck::Retry(Check.Authentication,bRetry))
            Check.Authentication=WatchAvailability(Sockets->InitAuthentication());
    }
#endif

    Watch::Display::Mode OnMonitor(FIntPoint Request)
    {
        FDisplayMetrics Metrics;
        FDisplayMetrics::RebuildDisplayMetrics(Metrics);
        FVector2D Origin(0,0);
        if (GEngine && GEngine->GameViewport)
            if (const auto Window = GEngine->GameViewport->GetWindow())
                Origin = Window->GetPositionInScreen()+FVector2D(32,32);
        auto Extent = [](const FPlatformRect& R) { return FIntPoint(R.Right-R.Left,R.Bottom-R.Top); };
        for (const auto& Monitor : Metrics.MonitorInfo)
        {
            const auto& R = Monitor.DisplayRect;
            if (Origin.X>=R.Left && Origin.X<R.Right && Origin.Y>=R.Top && Origin.Y<R.Bottom)
                return Watch::Display::fit(Request,Extent(R),Extent(Monitor.WorkArea),Monitor.DPI/96.f);
        }
        return Watch::Display::fit(Request,{Metrics.PrimaryDisplayWidth,Metrics.PrimaryDisplayHeight},
                                    Extent(Metrics.PrimaryDisplayWorkAreaRect),1);
    }

    void SetDisplay(UGameUserSettings& Settings, const Watch::Display::Mode& Mode)
    {
        Settings.SetFullscreenMode(Mode.borderless ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        Settings.SetScreenResolution(Mode.size);
        Settings.ApplyResolutionSettings(false);
        Settings.ConfirmVideoMode();
    }

    bool DigitsOnly(const FString& Text)
    {
        for (TCHAR C : Text)
            if (C < '0' || C > '9') return false;
        return !Text.IsEmpty();
    }

    IOnlineSubsystem* ActiveSteam()
    {
        // Never initialize a second provider after Steam has failed or is disabled.
        IOnlineSubsystem* Service = IOnlineSubsystem::Get();
        return Service && Service->GetSubsystemName() == FName(TEXT("STEAM")) ? Service : nullptr;
    }

    bool IsSteamFriend(const FString& Account)
    {
        if (!FWatchInvite::IsAccount(Account)) return false;
        IOnlineSubsystem* Service = ActiveSteam();
        if (!Service) return false;
        const IOnlineIdentityPtr Identity = Service->GetIdentityInterface();
        const IOnlineFriendsPtr Friends = Service->GetFriendsInterface();
        if (!Identity || !Friends || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn) return false;
        const FUniqueNetIdPtr Peer = Identity->CreateUniquePlayerId(Account);
        return Peer && Peer->IsValid() && Peer->GetSize() == sizeof(uint64) &&
            Friends->IsFriend(0, *Peer, EFriendsLists::ToString(EFriendsLists::Default));
    }
}

bool FWatchInvite::IsAccount(const FString& Value)
{
    if (Value.Len() != 17 || !DigitsOnly(Value)) return false;
    // Steam public universe, individual account, desktop instance.
    const uint64 Id = FCString::Strtoui64(*Value, nullptr, 10);
    return (Id >> 32) == 0x01100001 && (Id & 0xffffffffu) != 0;
}

bool FWatchInvite::Parse(const FString& Text, FWatchInvite& Out)
{
    if (Text.Len() > 80) return false;
    const FString Trimmed = Text.TrimStartAndEnd();
    if (Trimmed.Len() != 27 || !Trimmed.StartsWith(TEXT("LW4-")) || Trimmed[21] != '-') return false;
    const FString Id = Trimmed.Mid(4,17);
    const FString Digits = Trimmed.Right(5);
    if (!IsAccount(Id) || !DigitsOnly(Digits)) return false;
    const int32 PortNumber = FCString::Atoi(*Digits);
    if (PortNumber < 10000 || PortNumber > 29999) return false;
    Out = {Id, PortNumber};
    return true;
}

FString FWatchInvite::Code() const
{
    return FString::Printf(TEXT("LW4-%s-%05d"), *Account, Port);
}

FString FWatchInvite::Destination() const
{
    // Only reconstructed, validated values ever reach ClientTravel.
    return FString::Printf(TEXT("steam.%s:%d"), *Account, Port);
}

void UWatchParty::Init()
{
    Super::Init();
    Dawn=FWatchDawnFile::Inspect();
    const TCHAR* Args = FCommandLine::Get();
    bOffline = FParse::Param(Args, TEXT("NoSteam"));
    if (!FApp::IsUnattended())
    {
        Keys.Load(FPaths::ProjectSavedDir()/TEXT("LastwatchControls.ini"),Sensitivity,Volume,&MusicLevel,&Overlay);
        MusicLevel=FMath::Clamp(MusicLevel,0,100);
        Sensitivity = FMath::Clamp(Sensitivity, 25, 200);
        Volume = FMath::Clamp(Volume, 0, 100);
    }
    if (bOffline)
    {
        // Explicit offline mode retains the original IP driver for LAN and
        // local test instances. A Steam failure must never start an IP host.
        for (FNetDriverDefinition& Def : GEngine->NetDriverDefinitions)
            if (Def.DefName == NAME_GameNetDriver)
                Def.DriverClassName = Def.DriverClassNameFallback = FName(TEXT("/Script/OnlineSubsystemUtils.IpNetDriver"));
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (FApp::IsUnattended() && !bOffline && FParse::Param(Args,TEXT("WatchSteamProbe")))
        SteamProbeUntil = FPlatformTime::Seconds()+45;
    FString Bind;
    bTestRoom = bOffline && FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        FParse::Value(Args,TEXT("MULTIHOME="),Bind) && Bind == TEXT("127.0.0.1");
    if (FApp::IsUnattended() && !bTestRoom && !FParse::Param(Args,TEXT("WatchTitle"))) Page = EWatchPage::Play;
#endif
    GEngine->OnNetworkFailure().AddUObject(this, &UWatchParty::NetworkError);
    GEngine->OnTravelFailure().AddUObject(this, &UWatchParty::TravelError);
}

void UWatchParty::Shutdown()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Super::Shutdown();
}

bool FWatchSteamCheck::AppMatches(int32 Configured, const FString& Active)
{
    // Check the app actually assigned by Steam. A different app can have
    // a valid login too.
    return Configured>0 && Active==FString::FromInt(Configured);
}

bool FWatchSteamCheck::Retry(Availability Service, bool bExplicit)
{
    return bExplicit && (Service==Availability::Failed || Service==Availability::NeverTried);
}

EWatchSteamStatus FWatchSteamCheck::Status(const FWatchInvite* Hosting) const
{
    using State = EWatchSteamStatus;
    if (Account.IsEmpty()) return State::Missing;
    if (!bCorrectApp) return State::WrongApp;
    if (!FWatchInvite::IsAccount(Account) || Login!=Account || !bCompatible) return State::Account;
    if (!bFriends || !bTransport) return State::Transport;
    if (Network==Availability::Failed || Network==Availability::NeverTried ||
        Authentication==Availability::Failed || Authentication==Availability::NeverTried) return State::Unavailable;
    if (Network!=Availability::Current || Authentication!=Availability::Current) return State::Starting;
    if (Hosting && (Hosting->Account!=Account || Hosting->Port<10000 || Hosting->Port>29999 ||
                    Bound.Account!=Account || Bound.Port!=Hosting->Port)) return State::Listener;
    return State::Ready;
}

const TCHAR* FWatchSteamCheck::Summary(EWatchSteamStatus State)
{
    switch (State)
    {
    case EWatchSteamStatus::Disabled: return TEXT("Steam disabled    /    Solo available");
    case EWatchSteamStatus::WrongApp: return TEXT("Steam app mismatch    /    Solo available");
    case EWatchSteamStatus::Account: return TEXT("Steam login changed    /    Solo available");
    case EWatchSteamStatus::Transport: return TEXT("Steam co-op unavailable    /    Solo available");
    case EWatchSteamStatus::Starting: return TEXT("Steam connecting    /    Solo available");
    case EWatchSteamStatus::Unavailable: return TEXT("Steam connection failed    /    Solo available");
    case EWatchSteamStatus::Listener: return TEXT("Watch address unavailable");
    case EWatchSteamStatus::Ready: return TEXT("Steam online    /    Friends only");
    default: return TEXT("Steam offline    /    Solo available");
    }
}

const TCHAR* FWatchSteamCheck::Advice(EWatchSteamStatus State)
{
    switch (State)
    {
    case EWatchSteamStatus::Disabled: return TEXT("Relaunch without -NoSteam for co-op.");
    case EWatchSteamStatus::WrongApp: return TEXT("Start Lastwatch.exe directly with Steam open.");
    case EWatchSteamStatus::Account: return TEXT("Check your Steam account and restart Lastwatch.");
    case EWatchSteamStatus::Transport: return TEXT("Steam co-op is unavailable. Restart Steam and Lastwatch.");
    case EWatchSteamStatus::Starting: return TEXT("Connecting to Steam. Try again in a moment.");
    case EWatchSteamStatus::Unavailable: return TEXT("Steam link failed. Select again to retry.");
    case EWatchSteamStatus::Listener: return TEXT("Watch address changed. Open a new watch.");
    case EWatchSteamStatus::Ready: return TEXT("");
    default: return TEXT("Sign in to Steam and restart Lastwatch.");
    }
}

void UWatchParty::RefreshSteam(APlayerController& PC, bool bRetryTransport)
{
    // Keep the local test path and explicit -NoSteam launches out of the SDK.
    LocalAccount.Reset();
    if (bOffline)
    {
        SteamState=EWatchSteamStatus::Disabled;
        return;
    }
    FWatchSteamCheck Check;
#if PLATFORM_WINDOWS
    if (IOnlineSubsystem* Service=ActiveSteam())
    {
        const auto Identity=Service->GetIdentityInterface();
        if (Identity && Identity->GetLoginStatus(0)==ELoginStatus::LoggedIn)
        {
            const FUniqueNetIdPtr Id=Identity->GetUniquePlayerId(0);
            if (Id && Id->IsValid()) Check.Account=Id->ToString();
        }
#if !UE_BUILD_SHIPPING && !UE_BUILD_SHIPPING_WITH_EDITOR
        int32 ExpectedApp=0;
        Check.bCorrectApp=GConfig &&
            GConfig->GetInt(TEXT("OnlineSubsystemSteam"),TEXT("SteamDevAppId"),ExpectedApp,GEngineIni) &&
            FWatchSteamCheck::AppMatches(ExpectedApp,Service->GetAppId());
#else
        // Shipping obtains its app from Steam, independently of SteamDevAppId.
        Check.bCorrectApp=true;
#endif
        if (Check.bCorrectApp && !Check.Account.IsEmpty() && PC.GetLocalPlayer())
        {
            // UPendingNetGame sends the preferred local ID in NMT_Login.
            // OSS can have a valid account before that login is usable.
            const auto Preferred=PC.GetLocalPlayer()->GetPreferredUniqueNetId();
            if (Preferred.IsValid())
            {
                Check.Login=Preferred.ToString();
                Check.bCompatible=UOnlineEngineInterface::Get()->IsCompatibleUniqueNetId(Preferred);
            }
            Check.bFriends=Service->GetFriendsInterface().IsValid();
            bool bRelay=false;
            GConfig->GetBool(TEXT("OnlineSubsystemSteam"),TEXT("bAllowP2PPacketRelay"),bRelay,GEngineIni);
            FParse::Bool(FCommandLine::Get(),TEXT("SteamSocketsRelays"),bRelay);
            Check.bTransport=bRelay && FSteamSocketsModule::IsAvailable() &&
                FSteamSocketsModule::Get().IsSteamSocketsEnabled() && GetDefault<USteamSocketsNetDriver>()->IsAvailable();
            if (Check.bTransport && Check.Login==Check.Account && Check.bCompatible && Check.bFriends)
                ReadSteamTransport(Check,bRetryTransport);
            if (bHosting)
            {
                auto* Driver=PC.GetWorld() ? PC.GetWorld()->GetNetDriver() : nullptr;
                if (Driver && Driver->NetDriverName==NAME_GameNetDriver && !Driver->ServerConnection &&
                    Driver->IsA<USteamSocketsNetDriver>())
                {
                    const auto Address=Driver->GetLocalAddr();
                    if (Address && Address->IsValid() && Address->GetProtocolType()==FName(TEXT("SteamSocketsP2P")))
                        Check.Bound={Address->ToString(false),Address->GetPort()};
                }
            }
        }
    }
#endif
    const auto Status=Check.Status(bHosting ? &Invite : nullptr);
    // A stale warm-up hint must never hide the newly ready state. Preserve
    // explicit network, version and travel errors until the player acts.
    if (bRetryTransport) CheckAt=FPlatformTime::Seconds()+.5;
    if (SteamState!=Status && !Message.IsEmpty() && Message==FWatchSteamCheck::Advice(SteamState))
        Message=FWatchSteamCheck::Advice(Status);
    if (bHosting && Page==EWatchPage::Party && Status!=EWatchSteamStatus::Ready &&
        (Message.IsEmpty() || Message==OpenWatchHint || Message==CopiedWatchHint))
        Message=FWatchSteamCheck::Advice(Status);
    SteamState=Status;
    if (SteamState==EWatchSteamStatus::Ready) LocalAccount=Check.Account;
}

void UWatchParty::CancelJoin(const FString& Reason)
{
    const bool bAlreadyConnected = GetWorld()->GetNetMode() == NM_Client;
    GEngine->CancelPending(GetWorld());
    ResetParty(Reason);
    if (bAlreadyConnected) UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true);
}

void UWatchParty::Update(APlayerController& PC, bool bPlayReady)
{
    if (!bDisplayChecked && GEngine && GEngine->GameViewport)
    {
        bDisplayChecked = true;
        if (auto* Settings = GEngine->GetGameUserSettings())
        {
            const auto Screen = OnMonitor({0,0});
            const auto Requested = Settings->GetScreenResolution();
            const TCHAR* Flags = FCommandLine::Get();
            FVector2D ViewSize(0,0);
            GEngine->GameViewport->GetViewportSize(ViewSize);
            const bool Offscreen=FParse::Param(Flags,TEXT("RenderOffScreen"));
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DISPLAY %s %dx%d, requested %dx%d mode %d, viewport %dx%d"),
                Offscreen ? TEXT("virtual work area") : TEXT("current monitor"),
                Screen.size.X,Screen.size.Y,Requested.X,Requested.Y,int32(Settings->GetFullscreenMode()),
                int32(ViewSize.X),int32(ViewSize.Y));
            if (!FApp::IsUnattended() && !GIsEditor && !FParse::Param(Flags,TEXT("ForceRes")) &&
                !FParse::Param(Flags,TEXT("windowed")) && !FParse::Param(Flags,TEXT("fullscreen")) &&
                !Offscreen && !FCString::Strifind(Flags,TEXT("ResX=")) &&
                !FCString::Strifind(Flags,TEXT("ResY=")) && !FCString::Strifind(Flags,TEXT("Res=")) &&
                Settings->GetFullscreenMode() == EWindowMode::Windowed && OnMonitor(Requested).borderless)
            {
                SetDisplay(*Settings,Screen);
                Settings->SaveSettings();
            }
        }
    }
    const double Now = FPlatformTime::Seconds();
    if (Now >= CheckAt)
    {
        RefreshSteam(PC);
        CheckAt = Now + (SteamState==EWatchSteamStatus::Starting ? .5 : 2.0);
    }
#if WITH_DEV_AUTOMATION_TESTS
#if PLATFORM_WINDOWS
    if (SteamProbeUntil > 0)
    {
        // No lobby is created, no invite is sent and no peers are contacted.
        // Click rechecks both services and Host refreshes them again against
        // the real listener before allowing its join code to be copied.
        if (Online())
        {
            SteamProbeUntil = 0;
            Page = EWatchPage::NewGame;
            Click(PC,EWatchButton::Host);
            UNetDriver* Driver = GetWorld()->GetNetDriver();
            const auto Addr = Driver ? Driver->GetLocalAddr() : nullptr;
            const auto PlayerId = PC.GetLocalPlayer()->GetPreferredUniqueNetId();
            // Resolve the outgoing URL exactly as SteamSockets does before
            // Connect. No packet or invitation is sent by this probe.
            const FURL Target(nullptr,*Invite.Destination(),TRAVEL_Absolute);
            auto* Service=Driver && Driver->IsA<USteamSocketsNetDriver>() ? Driver->GetSocketSubsystem() : nullptr;
            TSharedPtr<FInternetAddr> Parsed;
            if(Service && Target.Valid)
            {
                Parsed=Service->GetAddressFromString(Target.Host);
                if(Parsed) Parsed->SetPort(Target.Port);
            }
            FWatchInvite Check;
            if (Online() && bHosting && Driver && Driver->IsA<USteamSocketsNetDriver>() &&
                Parsed && Parsed->IsValid() && Parsed->GetProtocolType()==FName(TEXT("SteamSocketsP2P")) &&
                Parsed->ToString(false)==LocalAccount && Parsed->GetPort()==Invite.Port &&
                PlayerId.IsValid() && PlayerId.IsV1() && PlayerId.GetType()==FName(TEXT("STEAM")) &&
                PlayerId.ToString() == LocalAccount &&
                UOnlineEngineInterface::Get()->IsCompatibleUniqueNetId(PlayerId) &&
                Addr && Addr->ToString(false) == LocalAccount && Addr->GetPort() == Invite.Port &&
                FWatchInvite::Parse(Invite.Code(), Check) && Check.Account == LocalAccount &&
                ActiveSteam() && ActiveSteam()->GetFriendsInterface().IsValid())
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH STEAM PASS identity, compatible login, friends interface, relay ready, transport authentication current, SteamSockets P2P listener, code and destination lookup"));
            }
            else UE_LOG(LogTemp,Error,TEXT("LASTWATCH STEAM failed listener or locator verification"));
            FPlatformMisc::RequestExit(false);
        }
        else if (Now > SteamProbeUntil)
        {
            SteamProbeUntil = 0;
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH STEAM timeout, %s"),SteamSummary());
            FPlatformMisc::RequestExit(false);
        }
    }
#endif
    if (bTestRoom && !bProbeStarted)
    {
        bProbeStarted = true;
        int32 Port = 0;
        if (!FParse::Value(FCommandLine::Get(),TEXT("WatchPort="),Port) || Port < 10000 || Port > 29999) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"))) Host(PC,Port);
        else Join(PC, FWatchInvite{TEXT("76561197960265729"), Port}.Code());
    }
#endif
    if (Page == EWatchPage::Connecting)
    {
        // During pending travel the original standalone controller can
        // already report NM_Client. Wait for the host's actual pawn, slot
        // and active-player snapshot before dismissing the joining screen.
        const auto* Watcher=Cast<AWatchController>(&PC);
        const auto* Driver=PC.GetWorld()->GetNetDriver();
        if (bPlayReady && Watcher && Watcher->GetSlot()>0 && !PC.HasAuthority() &&
            PC.GetNetMode()==NM_Client && Driver && Driver->ServerConnection)
        {
            bGuest = true;
            Page = EWatchPage::Play;
            Message.Reset();
            UE_LOG(LogTemp, Display, TEXT("Lastwatch party client ready. Assigned slot %d."),Watcher->GetSlot());
        }
        else if (Now > Deadline)
        {
            CancelJoin(WatchTimeoutHint);
        }
    }
    else if (bOffline && Page == EWatchPage::Welcome && PC.GetNetMode() != NM_Standalone &&
             Message.IsEmpty())
    {
        bHosting = PC.GetNetMode() == NM_ListenServer;
        bGuest = PC.GetNetMode() == NM_Client;
        Page = EWatchPage::Play;
    }
}

void UWatchParty::Host(APlayerController& PC,int32 Port)
{
    UWorld* World = GetWorld();
    if (!World || World->GetNetMode() != NM_Standalone || (!Online() && !bTestRoom)) return;
    FURL URL = World->URL;
    URL.Port = Port;
    URL.Op.Reset();
    URL.AddOption(TEXT("listen"));
    bHosting = true;
    if (!World->Listen(URL))
    {
        ResetParty(TEXT("Could not open the watch. Check Steam and try again."));
        return;
    }
    Invite = {bTestRoom ? FString(TEXT("76561197960265729")) : LocalAccount, Port};
    if (!bTestRoom)
    {
        // A successful Listen alone does not prove that this invite resolves
        // to the requested Steam peer and virtual port. Never publish a guess.
        RefreshSteam(PC);
        if (!Online())
        {
            ResetParty(FWatchSteamCheck::Advice(SteamState));
            UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true);
            return;
        }
    }
    // A network watcher always enters at the beacon, including the host.
    if(!bTestRoom || FParse::Param(FCommandLine::Get(),TEXT("WatchSeededNet")))
        ToTown(false);
    Page = bTestRoom ? EWatchPage::Play : EWatchPage::Party;
    Message = OpenWatchHint;
    UE_LOG(LogTemp, Display, TEXT("Lastwatch party host ready"));
}

void UWatchParty::Join(APlayerController& PC, const FString& Code)
{
    FWatchInvite Remote;
    if (!FWatchInvite::Parse(Code,Remote))
    {
        Message = TEXT("Copy the complete LW4 code, then choose Join again.");
        return;
    }
    if (Remote.Account == LocalAccount)
    {
        Message = TEXT("That is your code. Copy the host's code instead.");
        return;
    }
    if (!bTestRoom && !Online())
    {
        Message=FWatchSteamCheck::Advice(SteamState);
        return;
    }
    if (!bTestRoom && !IsSteamFriend(Remote.Account))
    {
        Message = TEXT("You and the host must be friends on Steam.");
        return;
    }
    Page = EWatchPage::Connecting;
    Message.Reset();
    Deadline = FPlatformTime::Seconds() + 40;
    const FString Target = bTestRoom ? FString::Printf(TEXT("127.0.0.1:%d"), Remote.Port) : Remote.Destination();
    PC.ClientTravel(Target, TRAVEL_Absolute);
}

bool UWatchParty::AcceptPeer(const FString& Address, const FUniqueNetIdRepl& UniqueId) const
{
    if (bOffline) return !bTestRoom || (bHosting && Address == TEXT("127.0.0.1"));
    if (!bHosting || !Online() || Address == LocalAccount || !UniqueId.IsValid()) return false;
    // Check the actual SteamSockets remote endpoint, not an ID supplied in
    // the URL. No clients can get a slot simply by knowing the locator.
    return UniqueId.IsV1() &&
        Watch::Transport::remote(Address,UniqueId.ToString(),LocalAccount,UniqueId.GetType(),true) &&
        IsSteamFriend(Address);
}

void UWatchParty::ResetParty(const FString& Reason)
{
    Intro=-1;
    bHosting = bGuest = false;
    bReturningToDawn=bDawnRecorded=false;
    DawnBannerUntil=-1.f;
    DawnStatus.Reset();
    EditingKey = INDEX_NONE;
    Invite = {};
    Page = EWatchPage::Welcome;
    Message = Reason;
}

void UWatchParty::NetworkError(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Failure, const FString& Error)
{
    if (World && World->GetGameInstance() != this) return;
    if (!Watch::Transport::relevant(Driver ? Driver->NetDriverName : NAME_None,Driver!=nullptr)) return;
    if (bHosting && (Failure == ENetworkFailure::ConnectionLost || Failure == ENetworkFailure::ConnectionTimeout ||
        Failure == ENetworkFailure::NetGuidMismatch || Failure == ENetworkFailure::NetChecksumMismatch)) return;
    if (!bGuest && !bHosting && Page != EWatchPage::Connecting) return;
    if (Error.Contains(TEXT("ten watch posts")) || Error.Contains(TEXT("Server full")))
        ResetParty(TEXT("This watch is full. Ten defenders are already in."));
    else if (Error.Contains(TEXT("Previous connection is closing")))
        ResetParty(TEXT("Previous connection is closing. Try again shortly."));
    else if (Error.Contains(TEXT("Host Steam link unavailable")))
        ResetParty(TEXT("Ask the host to retry Steam, then join again."));
    else if (Error.Contains(TEXT("Steam friends")))
        ResetParty(TEXT("Add each other as Steam friends and try again."));
    else if (Failure == ENetworkFailure::OutdatedClient || Failure == ENetworkFailure::OutdatedServer ||
             Error.Contains(TEXT("incompatible")))
    {
        ResetParty(TEXT("Use the same Lastwatch build as your host."));
        UE_LOG(LogTemp, Display, TEXT("Lastwatch returned to the title for a version mismatch."));
    }
    else if(bGuest && !bOffline && !bTestRoom && (Failure==ENetworkFailure::ConnectionLost ||
        Failure==ENetworkFailure::ConnectionTimeout))
        ResetParty(TEXT("Watch still open? Try to rejoin within 2 minutes."));
    else if (Failure==ENetworkFailure::ConnectionTimeout)
        ResetParty(WatchTimeoutHint);
    else ResetParty(bGuest ? TEXT("Connection ended. The host may have left.") :
                              TEXT("Could not connect. Check Steam and the code."));
}

void UWatchParty::TravelError(UWorld* World, ETravelFailure::Type Failure, const FString& Error)
{
    if (World && World->GetGameInstance() != this) return;
    if(Page!=EWatchPage::Welcome || Message.IsEmpty())
        ResetParty(TEXT("Travel failed. Check your build and try again."));
}

void UWatchParty::ApplyOptions()
{
    Sensitivity = EditSensitivity;
    Volume = EditVolume;
    MusicLevel=EditMusic;
    Overlay=EditOverlay;
    Keys = EditedKeys;
    if (FApp::IsUnattended()) return;
    if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
    {
        Settings->SetFrameRateLimit(float(EditRate));
        if (EditResolution != 0)
        {
            const int32 Height = EditResolution;
            SetDisplay(*Settings,OnMonitor({Height*16/9,Height}));
        }
        Settings->ApplyNonResolutionSettings();
        Settings->SaveSettings();
    }
    if (!Keys.Save(FPaths::ProjectSavedDir()/TEXT("LastwatchControls.ini"),Sensitivity,Volume,MusicLevel,Overlay))
        Message = TEXT("Controls applied for this session. Save failed.");
}

FString UWatchParty::KeysHint() const
{
    if (Capturing()) return TEXT("Press a key or mouse button. Esc cancels.");
    if (!Message.IsEmpty()) return Message;
    return FString::Printf(TEXT("%s    /    %d of 4    /    Shared keys swap"),
        KeysPage == 0 ? TEXT("Movement") : KeysPage == 1 ? TEXT("Weapons") : KeysPage==2 ? TEXT("Village") : TEXT("Field kit"), KeysPage+1);
}

bool UWatchParty::Capture(const FKey& Key)
{
    if (!Capturing()) return false;
    const bool bCancel = Key == EKeys::Escape;
    Message = bCancel ? TEXT("Change cancelled.") :
        EditedKeys.Rebind(EditingKey,Key) ? TEXT("Key updated. Apply in Options to save.") :
        TEXT("Reserved input. Choose another key.");
    EditingKey = INDEX_NONE;
    return true;
}

void UWatchParty::Click(APlayerController& PC, EWatchButton Button, int32 Index)
{
    if (Button == EWatchButton::Back)
    {
        if(Page==EWatchPage::Slate || Page==EWatchPage::Bench || Page==EWatchPage::Well || Page==EWatchPage::Guide || Page==EWatchPage::Pip || Page==EWatchPage::Arts || Page==EWatchPage::Link)
        { Page=EWatchPage::Play; Message.Reset(); return; }
        Message.Reset();
        if (Page == EWatchPage::Connecting)
        {
            CancelJoin(TEXT("Join cancelled."));
        }
        else if (Page == EWatchPage::Party) Page = EWatchPage::Play;
        else if (Page == EWatchPage::ConfirmLeave || Page == EWatchPage::Play) Page = EWatchPage::Party;
        else if (Page == EWatchPage::Options) Page = OptionsFrom;
        else if (Page == EWatchPage::Keys) { EditingKey = INDEX_NONE; Page = EWatchPage::Options; }
        else Page = EWatchPage::Welcome;
        return;
    }
    if (Button == EWatchButton::Options && (Page == EWatchPage::Welcome || Page == EWatchPage::Party))
    {
        OptionsFrom = Page;
        Page = EWatchPage::Options;
        EditResolution = 0;
        EditSensitivity = Sensitivity;
        EditVolume = Volume;
        EditMusic=MusicLevel;
        EditOverlay=Overlay;
        EditedKeys = Keys;
        const UGameUserSettings* Settings = GEngine->GetGameUserSettings();
        EditRate = Settings ? FMath::RoundToInt(Settings->GetFrameRateLimit()) : 0;
        Message.Reset();
        return;
    }
    if (Page == EWatchPage::Keys)
    {
        Message.Reset();
        if (Button == EWatchButton::NextKeys) KeysPage = (KeysPage+1)%4;
        if (Button == EWatchButton::Defaults)
        {
            EditedKeys = FWatchKeys{};
            Message = TEXT("Defaults restored. Apply in Options to save.");
        }
        if (Button == EWatchButton::Rebind && Index >= 0 && Index < FWatchKeys::Count) EditingKey = Index;
        return;
    }
    if (Page == EWatchPage::Options)
    {
        switch (Button)
        {
        case EWatchButton::Resolution:
            EditResolution = EditResolution == 0 ? -1 : EditResolution == -1 ? 720 : EditResolution == 720 ? 1080 :
                             EditResolution == 1080 ? 1440 : EditResolution == 1440 ? 2160 : 0;
            break;
        case EWatchButton::Rate: EditRate = EditRate == 0 ? 60 : EditRate == 60 ? 120 : 0; break;
        case EWatchButton::Sensitivity: EditSensitivity = EditSensitivity >= 200 ? 25 : EditSensitivity + 25; break;
        case EWatchButton::Volume: EditVolume = EditVolume <= 0 ? 100 : EditVolume - 10; break;
        case EWatchButton::DisplayMode: EditOverlay=(EditOverlay+1)%3; break;
        case EWatchButton::Music: EditMusic=EditMusic<=0 ? 100 : EditMusic-10; break;
        case EWatchButton::Keys:
            Page = EWatchPage::Keys;
            KeysPage = 0;
            break;
        case EWatchButton::Apply:
            Message = TEXT("Settings applied.");
            ApplyOptions();
            Page = OptionsFrom;
            break;
        default: break;
        }
        return;
    }
    if (Page == EWatchPage::Party)
    {
        if (Button == EWatchButton::Leave) { Page = EWatchPage::ConfirmLeave; Message.Reset(); }
        if (Button==EWatchButton::RetrySteam && bHosting && !bOffline && SteamState==EWatchSteamStatus::Unavailable)
        {
            RefreshSteam(PC,true);
            Message=Online() ? OpenWatchHint : FWatchSteamCheck::Advice(SteamState);
        }
        if (Button == EWatchButton::Copy && bHosting && !bOffline)
        {
            RefreshSteam(PC);
            if (!Online()) { Message=FWatchSteamCheck::Advice(SteamState); return; }
            FPlatformApplicationMisc::ClipboardCopy(*Invite.Code());
            Message = CopiedWatchHint;
        }
        return;
    }
    if (Page == EWatchPage::ConfirmLeave && Button == EWatchButton::Confirm)
    {
        ResetParty(TEXT(""));
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true);
        return;
    }
    if (Page == EWatchPage::Welcome)
    {
        Message.Reset();
        if(Button==EWatchButton::Continue)
        {
            auto* State=GetWorld()->GetGameState<AWatchState>();
            if(!State || !State->RestoreDawn(Message))
            {
                Dawn=FWatchDawnFile::Inspect();
                if(Message.IsEmpty()) Message=TEXT("The keeper's book could not be opened.");
                return;
            }
            const auto& World=State->Read();
            WorldSeed=World.homeSeed;
            Dawn=FWatchDawnFile::Inspect();
            DawnStatus=Dawn.Message.IsEmpty() ? FString::Printf(TEXT("Resumed day %d at the beacon."),World.worldDay()) : Dawn.Message;
            DawnBannerUntil=World.clock+4.f;
            bReturningToDawn=bDawnRecorded=true;
            Intro=-1.f;
            Page=EWatchPage::Play;
            SlatePage=SlateEntry=Codex=Fittings=0;
            BenchIndex=World.players[0].weapon;
            ChosenArt=World.players[0].spell;
            bReadingArt=bPipStory=false;
            PrimerPreview=INDEX_NONE;
            Message.Reset();
            return;
        }
        if (Button == EWatchButton::NewGame) Page = EWatchPage::NewGame;
        if (Button == EWatchButton::Join) Page = EWatchPage::Join;
        if (Button == EWatchButton::Quit) FPlatformMisc::RequestExit(false);
        return;
    }
    if (Page==EWatchPage::NewGame)
    {
        Message.Reset();
        if(Button==EWatchButton::Solo || Button==EWatchButton::Story || Button==EWatchButton::Classic)
        {
            ToTown(Button==EWatchButton::Story,Button==EWatchButton::Classic);
            return;
        }
        if(Button==EWatchButton::Shuffle) { WorldSeed=uint32(FMath::RandRange(1,999999)); return; }
        if(Button==EWatchButton::Region)
        {
            WorldSeed=Watch::Regions::select(WorldSeed,Watch::Regions::Biome((WorldSeed+1)&3u));
            return;
        }
        if(Button==EWatchButton::SetSeed)
        {
            FString Value;
            FPlatformApplicationMisc::ClipboardPaste(Value);
            Value.TrimStartAndEndInline();
            if(Value.Len()>9 || !DigitsOnly(Value) || FCString::Atoi(*Value)<1)
                Message=TEXT("Copy a positive seed of up to nine digits first.");
            else WorldSeed=uint32(FCString::Atoi(*Value));
            return;
        }
    }
    if (!(Page == EWatchPage::NewGame && Button == EWatchButton::Host) &&
        !(Page == EWatchPage::Join && Button == EWatchButton::Paste)) return;
    RefreshSteam(PC,true);
    if (!Online())
    {
        Message = FWatchSteamCheck::Advice(SteamState);
        return;
    }
    if (Button == EWatchButton::Host) Host(PC,FMath::RandRange(10000,29999));
    else
    {
        FString Code;
        FPlatformApplicationMisc::ClipboardPaste(Code);
        Join(PC, Code);
    }
}

void UWatchParty::ToTown(bool bStory,bool bClassic)
{
    if(auto* State=GetWorld()->GetGameState<AWatchState>())
    {
        State->StartValley(bClassic ? 0u : WorldSeed,bStory);
        bReturningToDawn=bDawnRecorded=false;
        DawnBannerUntil=-1.f;
        DawnStatus=bClassic || !FWatchDawnFile::Enabled() ? FString() :
            Dawn.bBlocked ? Dawn.Message : FString(TEXT("Solo progress saves at dawn."));
        Intro=bStory ? 0.f : -1.f;
        Page=EWatchPage::Play;
        SlatePage=SlateEntry=Codex=0;
        Message.Reset();
    }
}

TArray<FWatchRow> UWatchParty::Choices() const
{
    using Button = EWatchButton;
    switch (Page)
    {
    case EWatchPage::Welcome:
    {
        TArray<FWatchRow> Rows;
        if(Dawn.bAvailable)
        {
            const TCHAR* Site=Dawn.bFinishedMercy ? TEXT("Road to the outpost") :
                Dawn.bEpilogue ? TEXT("The well") : Dawn.WorldDay>3 ? TEXT("Outpost") : TEXT("Mercy");
            Rows.Add({Button::Continue,TEXT("C"),TEXT("Continue at dawn"),
                FString::Printf(TEXT("Day %d    /    %s    /    Solo"),Dawn.WorldDay,Site)});
        }
        Rows.Append({
            {Button::NewGame, TEXT("N"), TEXT("New Game"), TEXT("Play solo or host a Steam watch")},
            {Button::Join, TEXT("J"), TEXT("Join a Friend"), Online() ? TEXT("Connect with a shared code") : FWatchSteamCheck::Advice(SteamState)},
            {Button::Options, TEXT("O"), TEXT("Options"), TEXT("Display, controls and sound")},
            {Button::Quit, TEXT("Q"), TEXT("Quit"), TEXT("Return to desktop")}
        });
        return Rows;
    }
    case EWatchPage::NewGame:
        return {
            {Button::Story,TEXT("S"),TEXT("Begin story"),TEXT("Solo · Bracken Ferry")},
            {Button::Solo,TEXT("D"),TEXT("Town start"),TEXT("Solo · skip the road")},
            {Button::Host,TEXT("H"),TEXT("Host on Steam"),Online() ? TEXT("Co-op · town start") :
                SteamState==EWatchSteamStatus::Unavailable ? TEXT("Select to retry") :
                SteamState==EWatchSteamStatus::Starting ? TEXT("Connecting...") : TEXT("Steam required")},
            {Button::Region,TEXT("T"),TEXT("Landscape"),UTF8_TO_TCHAR(Watch::Regions::name(Watch::Regions::biome(WorldSeed)))},
            {Button::Shuffle,TEXT("R"),TEXT("Roll new seed"),FString::Printf(TEXT("Seed  %u"),WorldSeed)},
            {Button::SetSeed,TEXT("P"),TEXT("Paste seed"),TEXT("Use copied number")},
            {Button::Classic,TEXT("W"),TEXT("Legacy waves"),TEXT("Solo · three nights")},
            {Button::Back,TEXT("Esc"),TEXT("Back"),TEXT("Main menu")}
        };
    case EWatchPage::Join:
        return {
            {Button::Paste, TEXT("V"), TEXT("Paste Code & Join"), Online() ? TEXT("Copy the host's LW4 code first") : FWatchSteamCheck::Advice(SteamState)},
            {Button::Back, TEXT("Esc"), TEXT("Back"), TEXT("Return to the main menu")}
        };
    case EWatchPage::Keys:
    {
        TArray<FWatchRow> Rows;
        const int32 First = KeysPage==3 ? 22 : KeysPage*7;
        for (int32 I=First; I<(KeysPage==3 ? FWatchKeys::Count : KeysPage==2 ? 22 : First+7); ++I)
            Rows.Add({Button::Rebind, FString::FromInt(I-First+1), FWatchKeys::Label(I),
                EditingKey == I ? FString(TEXT("Press a key...")) : FWatchKeys::ShortName(EditedKeys.Keys[I]), I});
        Rows.Add({Button::NextKeys,TEXT("Tab"),TEXT("Next page"), KeysPage==0 ? TEXT("Rifle") :
            KeysPage==1 ? TEXT("Village") : KeysPage==2 ? TEXT("Field kit") : TEXT("Movement")});
        Rows.Add({Button::Defaults,TEXT("Del"),TEXT("Reset all keys"),TEXT("Restore defaults")});
        Rows.Add({Button::Back,TEXT("Esc"),TEXT("Back to Options"),TEXT("Apply there to save")});
        return Rows;
    }
    case EWatchPage::Options:
    {
        const FString Display = EditResolution == 0 ? FString(TEXT("Keep current size")) :
            EditResolution < 0 ? FString(TEXT("Borderless desktop")) :
            FString::Printf(TEXT("%d x %d / fit screen"), EditResolution*16/9, EditResolution);
        return {
            {Button::Resolution, TEXT("R"), TEXT("Display"), Display},
            {Button::Rate, TEXT("F"), TEXT("Frame limit"), EditRate ? FString::Printf(TEXT("%d FPS"),EditRate) : FString(TEXT("Unlimited"))},
            {Button::Sensitivity, TEXT("M"), TEXT("Mouse sensitivity"), FString::Printf(TEXT("%d%%"), EditSensitivity)},
            {Button::Volume, TEXT("V"), TEXT("Volume"), FString::Printf(TEXT("%d%%"), EditVolume)},
            {Button::Music, TEXT("U"), TEXT("Music"),FString::Printf(TEXT("%d%%"),EditMusic)},
            {Button::DisplayMode, TEXT("H"), TEXT("Field display"), EditOverlay==1 ? TEXT("Essentials") :
                EditOverlay==2 ? TEXT("Hidden  /  Esc for menu") : TEXT("Full guide")},
            {Button::Keys, TEXT("K"), TEXT("Keybinds"), TEXT("Change controls")},
            {Button::Apply, TEXT("Enter"), TEXT("Apply"), TEXT("Save and return")},
            {Button::Back, TEXT("Esc"), TEXT("Cancel"), TEXT("Discard edits")}
        };
    }
    case EWatchPage::Party:
    {
        TArray<FWatchRow> Rows;
        if (bHosting && !bOffline)
        {
            if (Online()) Rows.Add({Button::Copy, TEXT("C"), TEXT("Copy join code"), TEXT("Friends can join throughout the watch")});
            else if (SteamState==EWatchSteamStatus::Unavailable)
                Rows.Add({Button::RetrySteam,TEXT("R"),TEXT("Retry Steam"),TEXT("Check access without ending this watch")});
        }
        Rows.Add({Button::Back, TEXT("Esc"), TEXT("Return to village"), TEXT("Continue the watch")});
        Rows.Add({Button::Options, TEXT("O"), TEXT("Options"), TEXT("Display, controls and sound")});
        Rows.Add({Button::Leave, TEXT("L"), bHosting ? TEXT("End watch") : TEXT("Leave watch"), TEXT("Return to the main menu")});
        return Rows;
    }
    case EWatchPage::ConfirmLeave:
        return {
            {Button::Back, TEXT("Esc"), TEXT("Go back"), TEXT("Keep playing")},
            {Button::Confirm, TEXT("Y"), TEXT("Confirm leave"), bHosting ? TEXT("End this session for everyone") :
                bGuest ? TEXT("Your spot won't be reserved") : bDawnRecorded ? TEXT("Keep the last recorded dawn") : TEXT("This run will be lost")}
        };
    case EWatchPage::Connecting:
        return {{Button::Back, TEXT("Esc"), TEXT("Cancel"), TEXT("Return to the main menu")}};
    default: return {};
    }
}
