#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchParty.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/NetworkVersion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchInviteTest, "Lastwatch.Gameplay.Invite",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchInviteTest::RunTest(const FString&)
{
    const FWatchInvite Host{ TEXT("76561197960265729"), 17777 };
    FWatchInvite Out;
    TestTrue(TEXT("Pasted code"), FWatchInvite::Parse(TEXT("\r\n") + Host.Code() + TEXT(" "), Out));
    TestEqual(TEXT("Code round trip"), Out.Code(), Host.Code());
    FURL URL(nullptr, *Out.Destination(), TRAVEL_Absolute);
    TestTrue(TEXT("UE accepts Steam destination"), URL.Valid != 0);
    TestEqual(TEXT("Steam host"), URL.Host, FString(TEXT("steam.76561197960265729")));
    TestEqual(TEXT("Steam virtual port"), URL.Port, 17777);
    TestEqual(TEXT("No options from clipboard"), URL.Op.Num(), 0);
    for (const FString& Bad : TArray<FString>{TEXT(""),TEXT("127.0.0.1:7777"),TEXT("LW4-76561197960265728-17777"),
        TEXT("LW3-76561197960265729-17777"), TEXT("LW4-76561197960265729-00000"),TEXT("LW4-76561197960265729-30000"),
        TEXT("LW4-76561197960265729-1000X"), TEXT("LW4-99999999999999999-10000"),Host.Code()+TEXT("?listen")})
        TestFalse(TEXT("Reject invalid locator"), FWatchInvite::Parse(Bad,Out));
    TestEqual(TEXT("Failed parse preserves previous destination"), Out.Code(), Host.Code());
    TestNotNull(TEXT("SteamSockets driver included"),
        FindObject<UClass>(nullptr,TEXT("/Script/SteamSockets.SteamSocketsNetDriver")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOnboardingTest, "Lastwatch.Gameplay.PartyOnboarding",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOnboardingTest::RunTest(const FString&)
{
    FString ConfiguredVersion;
    TestTrue(TEXT("A project version is available for comparing builds"), GConfig &&
        GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),
            ConfiguredVersion,GGameIni) && !ConfiguredVersion.IsEmpty());
    TestEqual(TEXT("The display version matches the network handshake"),
        FNetworkVersion::GetProjectVersion(),ConfiguredVersion);

    // Exercise the actual menu and failure handlers without Init, a world,
    // a Steam session, or invoking any clipboard action.
    using Page = EWatchPage;
    using Button = EWatchButton;
    using Status = EWatchSteamStatus;
    UWatchParty* Party = NewObject<UWatchParty>(GEngine);
    const auto Offers = [Party](Button Action, const TCHAR* Key, const TCHAR* Hint = nullptr)
    {
        for (const FWatchRow& Row : Party->Choices())
            if (Row.Action == Action) return Row.Key == Key && (!Hint || Row.Detail.Contains(Hint));
        return false;
    };
    Party->SteamState = Status::Disabled;
    Party->bOffline = true;
    TestTrue(TEXT("Offline title explains how to enable Steam"), Offers(Button::Join,TEXT("J"),TEXT("-NoSteam")));
    Party->Page = Page::NewGame;
    TestTrue(TEXT("Offline players can still enter town"), Offers(Button::Solo,TEXT("D")));
    Party->bOffline = false;
    Party->SteamState = Status::Unavailable;
    TestTrue(TEXT("Host can retry from New Game"), Offers(Button::Host,TEXT("H"),TEXT("retry")));

    Party->Page = Page::Connecting;
    Party->NetworkError(nullptr,nullptr,ENetworkFailure::ConnectionTimeout,TEXT(""));
    Party->TravelError(nullptr,ETravelFailure::ClientTravelFailure,TEXT(""));
    TestTrue(TEXT("Travel cleanup preserves timeout advice and the actual retry keys"),
        Party->Page == Page::Welcome && Party->Message.Contains(TEXT("J then V")) &&
        Offers(Button::Join,TEXT("J")));
    Party->Page = Page::Join;
    TestTrue(TEXT("Guest can retry from Join"), Offers(Button::Paste,TEXT("V"),TEXT("retry")));
    for (const auto Mismatch : {ENetworkFailure::OutdatedClient,ENetworkFailure::OutdatedServer})
    {
        Party->Page = Page::Connecting;
        Party->NetworkError(nullptr,nullptr,Mismatch,TEXT(""));
        TestTrue(TEXT("Either side being outdated points to matching builds"),
            Party->Page == Page::Welcome && Party->Message.Contains(TEXT("same Lastwatch build")));
    }

    Party->Page = Page::Party;
    Party->bHosting = true;
    Party->Invite = {TEXT("76561197960265729"),29999};
    const FString OriginalCode = Party->Invite.Code();
    Party->NetworkError(nullptr,nullptr,ENetworkFailure::ConnectionTimeout,TEXT(""));
    TestTrue(TEXT("A guest timeout leaves the host able to retry instead of publishing a stale code"),
        Party->IsHosting() && Party->Page == Page::Party && Offers(Button::RetrySteam,TEXT("R")) &&
        !Offers(Button::Copy,TEXT("C")));
    Party->SteamState = Status::Ready;
    Party->LocalAccount = Party->Invite.Account;
    FWatchInvite Recovered;
    TestTrue(TEXT("Recovery restores Copy and keeps the original watch address"),
        Offers(Button::Copy,TEXT("C")) && !Offers(Button::RetrySteam,TEXT("R")) &&
        FWatchInvite::Parse(OriginalCode,Recovered) && Recovered.Account == Party->LocalAccount &&
        Recovered.Port == 29999 && Recovered.Code() == Party->Invite.Code());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchKeysTest, "Lastwatch.Gameplay.Keybinds",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchKeysTest::RunTest(const FString&)
{
    FWatchKeys A;
    TestTrue(TEXT("Default movement"), A[EWatchKey::Sprint] == EKeys::LeftShift &&
             A[EWatchKey::Crouch] == EKeys::LeftControl && A[EWatchKey::Jump] == EKeys::SpaceBar);
    for (const FKey& Key : A.Keys) TestTrue(Key.ToString(), FWatchKeys::Allowed(Key));
    TestTrue(TEXT("Move crouch onto sprint"), A.Rebind(int32(EWatchKey::Crouch),EKeys::LeftShift));
    TestTrue(TEXT("Conflicting actions swap"), A[EWatchKey::Sprint] == EKeys::LeftControl &&
             A[EWatchKey::Crouch] == EKeys::LeftShift);
    TestFalse(TEXT("Reserved menu key"), A.Rebind(int32(EWatchKey::Jump), EKeys::Escape));
    TestFalse(TEXT("Viewport fullscreen is reserved"), A.Rebind(int32(EWatchKey::Jump), EKeys::F11));
    TestFalse(TEXT("Scroll cannot be held"), A.Rebind(int32(EWatchKey::Sprint), EKeys::MouseScrollUp));
    TestTrue(TEXT("Mouse button binding"), A.Rebind(int32(EWatchKey::Jump), EKeys::ThumbMouseButton));
    TestTrue(TEXT("Swap village keys"), A.Rebind(int32(EWatchKey::Use),EKeys::N));
    TestEqual(TEXT("Prompt swap"),A.Format("E   Use   N ready"),FString(TEXT("N   Use   E ready")));
    const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Checks/KeybindTest.ini"));
    TestTrue(TEXT("Write controls to disk"), A.Save(File,125,70,80,1));
    FWatchKeys B;
    int32 Sensitivity = 0, Volume = 0;
    int32 Music=0, FieldDisplay=-1;
    TestTrue(TEXT("Reload stored controls"),B.Load(File,Sensitivity,Volume,&Music,&FieldDisplay));
    TestTrue(TEXT("Music and essential field display round trip"),Music==80 && FieldDisplay==1);
    TestTrue(TEXT("Hidden HUD survives a restart"),B.Save(File,125,70,70,2) &&
        B.Load(File,Sensitivity,Volume,&Music,&FieldDisplay) && FieldDisplay==2);
    TestTrue(TEXT("Invalid HUD modes recover the guide"),B.Save(File,125,70,70,8) &&
        B.Load(File,Sensitivity,Volume,&Music,&FieldDisplay) && FieldDisplay==0);
    TestTrue(TEXT("Loaded look and sound settings"),Sensitivity == 125 && Volume == 70);
    for (int32 I=0; I<FWatchKeys::Count; ++I)
        TestTrue(FWatchKeys::Label(I), A.Keys[I] == B.Keys[I]);
    return true;
}
#endif
