#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchGuestGate.h"
#include "../../ReturnKit.h"
#include "GameFramework/OnlineReplStructs.h"
#include "Misc/AutomationTest.h"
#include "OnlineSubsystemTypes.h"

namespace WatchAdmissionTests
{
    // Exercise UE's value comparisons without opening an online service.
    // These labels are intentionally unusable as accounts or locators.
    static FUniqueNetIdRepl Token(const TCHAR* Label,const TCHAR* Provider=TEXT("STEAM"))
    {
        const FUniqueNetIdRef Value=FUniqueNetIdString::Create(FString(Label),FName(Provider));
        return FUniqueNetIdRepl(Value);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGuestGateScope,"Lastwatch.Gameplay.GuestGate.Scope",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGuestGateScope::RunTest(const FString&)
{
    using WatchAdmissionTests::Token;
    using Watch::GuestGate::Check;
    using Watch::GuestGate::Status;
    const auto Guest=Token(TEXT("first"));
    const auto Same=Token(TEXT("first"));
    const auto Other=Token(TEXT("second"));
    const auto Foreign=Token(TEXT("first"),TEXT("NULL"));
    const FUniqueNetIdRepl Unset;

    Check Local(Guest,false);
    Local.observe(1,Same);
    TestTrue(TEXT("An offline room can share an initial identity"),Local.status()==Status::Untracked);
    TestTrue(TEXT("An absent or foreign identity has no claim on a Steam kit"),
        Check(Unset,true).status()==Status::Untracked && Check(Foreign,true).status()==Status::Untracked);

    Check Pending(Guest,true);
    Pending.observe(0,Same);
    Pending.observe(INDEX_NONE,Same);
    Pending.observe(1,Unset);
    Pending.observe(2,Foreign);
    Pending.observe(3,Other);
    TestTrue(TEXT("Host, pending controllers and unrelated identities do not occupy this seat"),
        Pending.status()==Status::Free);
    for (int32 I=1;I<Watch::PlayerCount;++I)
    {
        Check Seat(Guest,true);
        Seat.observe(I,Same);
        Seat.observe(1,Other);
        TestTrue(TEXT("Any assigned guest seat rejects a second instance of the same identity"),
            Seat.status()==Status::Occupied);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGuestGateOverlap,"Lastwatch.Gameplay.GuestGate.Overlap",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGuestGateOverlap::RunTest(const FString&)
{
    using WatchAdmissionTests::Token;
    using Watch::GuestGate::Check;
    using Watch::GuestGate::Status;
    const auto First=Token(TEXT("keeper"));
    const auto Retry=Token(TEXT("keeper"));
    Watch::Match Town;
    Town.setValley(1048);
    Town.join(0);
    Watch::ReturnKit::Locker<FUniqueNetIdWrapper> Kits;

    // Both connections can clear PreLogin while the map is loading.
    Check Early(Retry,true);
    Early.observe(INDEX_NONE,First);
    if (!TestTrue(TEXT("A pending controller has no seat to displace"),
                  Early.status()==Status::Free && Kits.join(Town,&First,1.)==1)) return false;
    auto& Keeper=Town.players[1];
    Keeper.x=3.f; Keeper.y=-4.f;
    Town.use(1);
    if (!TestTrue(TEXT("The incumbent earned Mira's daily supplies"),Keeper.charges==8 && Keeper.talked==1))
        return false;

    Check AtJoin(Retry,true);
    AtJoin.observe(1,First);
    if (!TestTrue(TEXT("NMT_Join recheck catches the overlap before a replacement can spawn"),
                  AtJoin.status()==Status::Occupied && Town.count()==2 && Keeper.active)) return false;
    Kits.hold(Town,1,&First,2.);
    Town.leave(1);
    Check Released(Retry,true);
    Released.observe(INDEX_NONE,First);
    TestTrue(TEXT("After normal logout a retry receives the original kit and daily progress"),
        Released.status()==Status::Free && Kits.join(Town,&Retry,3.)==1 && Keeper.active &&
        Keeper.charges==8 && Keeper.talked==1 && Town.count()==2);
    Keeper.x=3.f; Keeper.y=-4.f;
    Town.use(1);
    TestTrue(TEXT("A reconnect cannot claim a second daily supply"),Keeper.charges==8);
    return !HasAnyErrors();
}
#endif
