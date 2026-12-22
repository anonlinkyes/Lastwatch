#include "../../WatchParty.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

// Pure checklist fixtures. No online subsystem, session, SDK, clipboard or
// network driver is started by this test. The two IDs are inert examples.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSteamReadinessTest, "Lastwatch.Gameplay.SteamReadiness",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSteamReadinessTest::RunTest(const FString&)
{
    using State=EWatchSteamStatus;
    using Status=FWatchSteamCheck::Availability;
    const FWatchInvite Host{TEXT("76561197960265729"),17777};
    const FWatchInvite Other{TEXT("76561197960265730"),17777};
    FWatchSteamCheck Check;
    TestTrue(TEXT("Missing service remains offline"),Check.Status()==State::Missing);
    Check.Account=Host.Account;
    Check.bCorrectApp=FWatchSteamCheck::AppMatches(480,TEXT("480"));
    Check.bCompatible=true;
    Check.bTransport=true;
    Check.bFriends=true;
    TestTrue(TEXT("A Steam identity alone cannot initiate a join"),Check.Status()==State::Account);
    Check.Login=Other.Account;
    TestTrue(TEXT("Preferred login cannot belong to a different user"),Check.Status()==State::Account);
    Check.Login=Host.Account;
    Check.bCompatible=false;
    TestTrue(TEXT("Wrong provider is rejected"),Check.Status()==State::Account);
    Check.bCompatible=true;
    Check.bTransport=false;
    TestTrue(TEXT("No IP fallback"),Check.Status()==State::Transport);
    Check.bTransport=true;
    Check.bFriends=false;
    TestTrue(TEXT("Friends service required"),Check.Status()==State::Transport);
    Check.bFriends=true;
    TestTrue(TEXT("Both Steam services are warming up"),Check.Status()==State::Starting);
    Check.Network=Status::Failed;
    TestTrue(TEXT("No relay"),Check.Status()==State::Unavailable);
    Check.Network=Status::Current;
    TestTrue(TEXT("Relay is up before certificate arrives"),Check.Status()==State::Starting);
    Check.Authentication=Status::Failed;
    TestTrue(TEXT("Unauthenticated transport must not offer a join"),Check.Status()==State::Unavailable);
    Check.Authentication=Status::Current;
    TestTrue(TEXT("Local login can now join"),Check.Status()==State::Ready);
    TestTrue(TEXT("Listener address required for hosting"),Check.Status(&Host)==State::Listener);
    Check.Bound=Other;
    TestTrue(TEXT("Wrong endpoint"),Check.Status(&Host)==State::Listener);
    Check.Bound=Host;
    Check.Bound.Port++;
    TestTrue(TEXT("Wrong virtual port"),Check.Status(&Host)==State::Listener);
    Check.Bound=Host;
    TestTrue(TEXT("Bound Steam locator may now be copied"),Check.Status(&Host)==State::Ready);
    TestTrue(TEXT("Never reuse an invite after switching accounts"),Check.Status(&Other)==State::Listener);
    Check.bCorrectApp=FWatchSteamCheck::AppMatches(480,TEXT("481"));
    TestTrue(TEXT("A different app blocks both a guest and a previously open host"),
        Check.Status()==State::WrongApp && Check.Status(&Host)==State::WrongApp);
    Check.bCorrectApp=FWatchSteamCheck::AppMatches(480,TEXT("480"));
    Check.Network=Status::Starting;
    TestTrue(TEXT("A previously ready host cannot publish during relay recovery"),Check.Status(&Host)==State::Starting);
    Check.Network=Status::Current;
    Check.Authentication=Status::Starting;
    TestTrue(TEXT("Signing certificate renewal in progress"),Check.Status(&Host)==State::Starting);
    Check.Authentication=Status::Failed;
    TestTrue(TEXT("A lost certificate disables copying an otherwise valid code"),
        Check.Status(&Host)==State::Unavailable);
    Check.Authentication=Status::Current;
    TestTrue(TEXT("Recovered signing and relay state restore the invitation"),Check.Status(&Host)==State::Ready);
    for (auto Value:{State::Missing,State::Disabled,State::Account,State::Transport,State::Starting,
                     State::Unavailable,State::Listener,State::Ready,State::WrongApp})
    {
        const FString Tip=FWatchSteamCheck::Advice(Value), Summary=FWatchSteamCheck::Summary(Value);
        TestTrue(TEXT("Short, actionable, account-free menu messages"),
            !Summary.IsEmpty() && Summary.Len()<=52 && Tip.Len()<=62 && (Value==State::Ready || !Tip.IsEmpty()) &&
            !Tip.Contains(Host.Account) && !Summary.Contains(Host.Account) && !Tip.Contains(TEXT("LW4-")));
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSteamRecoveryTest, "Lastwatch.Gameplay.SteamRecovery",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSteamRecoveryTest::RunTest(const FString&)
{
    using State=EWatchSteamStatus;
    using Status=FWatchSteamCheck::Availability;
    TestTrue(TEXT("Development app follows configuration"),FWatchSteamCheck::AppMatches(12345,TEXT("12345")));
    TestFalse(TEXT("Missing configuration cannot match an uninitialized app"),
        FWatchSteamCheck::AppMatches(0,TEXT("0")));
    TestFalse(TEXT("Do not accept an app number prefix"),FWatchSteamCheck::AppMatches(480,TEXT("4800")));
    TestFalse(TEXT("Do not accept an empty service app"),FWatchSteamCheck::AppMatches(480,TEXT("")));
    for (const auto Service:{Status::NeverTried,Status::Failed,Status::Starting,Status::Current})
    {
        TestFalse(TEXT("Polling only observes the SDK"),FWatchSteamCheck::Retry(Service,false));
        TestTrue(TEXT("A deliberate retry never restarts an in-flight or healthy service"),
            FWatchSteamCheck::Retry(Service,true)==(Service==Status::Failed || Service==Status::NeverTried));
    }

    const FWatchInvite Host{TEXT("76561197960265729"),17777};
    FWatchSteamCheck Check;
    Check.Bound=Host;
    Check.Account=Check.Login=Host.Account;
    Check.bCompatible=Check.bTransport=Check.bFriends=Check.bCorrectApp=true;
    const auto Both=[&](State Expected)
    {
        return Check.Status()==Expected && Check.Status(&Host)==Expected;
    };
    Check.Network=Status::NeverTried;
    Check.Authentication=Status::Current;
    TestTrue(TEXT("An idle relay offers an explicit retry"),Both(State::Unavailable));
    Check.Network=Check.Authentication=Status::Failed;
    TestTrue(TEXT("Both services can recover on the same click"),Both(State::Unavailable) &&
        FWatchSteamCheck::Retry(Check.Network,true) && FWatchSteamCheck::Retry(Check.Authentication,true));
    Check.Network=Check.Authentication=Status::Starting;
    TestTrue(TEXT("No copy or join while both services are restarting"),Both(State::Starting));
    Check.Authentication=Status::Current;
    TestTrue(TEXT("The certificate alone cannot reopen a watch"),Both(State::Starting));
    Check.Network=Status::Current;
    TestTrue(TEXT("Only a fully recovered link can host and join"),Both(State::Ready));
    ++Check.Bound.Port;
    TestTrue(TEXT("Recovery revalidates the original listener before restoring Copy"),
        Check.Status()==State::Ready && Check.Status(&Host)==State::Listener);
    return !HasAnyErrors();
}
#endif
