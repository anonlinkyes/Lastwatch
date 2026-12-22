#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchTransport.h"
#include "../../JoChime.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTransportTest,"Lastwatch.Gameplay.Network.SteamEndpoint",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTransportTest::RunTest(const FString&)
{
    using namespace Watch::Transport;
    const FName Steam(TEXT("STEAM"));
    // Opaque test strings exercise equality only. The service separately
    // validates the real account, pending login, host and friend relation.
    const FString Host(TEXT("host")), Peer(TEXT("peer"));
    TestTrue(TEXT("Bare endpoint and login match"),remote(Peer,Peer,Host,Steam,true));
    for(const FString& Wrong : TArray<FString>{Host,TEXT("steam.peer"),TEXT("peer:13377"),TEXT("Peer"),TEXT("")})
        TestFalse(TEXT("Wrong identity or URL syntax"),remote(Wrong,Peer,Host,Steam,true));
    TestFalse(TEXT("Local ID cannot rejoin itself"),remote(Host,Host,Host,Steam,true));
    TestFalse(TEXT("Different provider"),remote(Peer,Peer,Host,FName(TEXT("NULL")),true));
    TestFalse(TEXT("Unrecognized login version"),remote(Peer,Peer,Host,Steam,false));
    TestTrue(TEXT("Game and pending callbacks reach the watch"),
        relevant(NAME_GameNetDriver,true) && relevant(NAME_PendingNetDriver,true) && relevant(NAME_None,false));
    TestFalse(TEXT("Other services leaving do not reset the game"),relevant(FName(TEXT("AuxDriver")),true));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchChimeTest,"Lastwatch.Gameplay.JoChime",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchChimeTest::RunTest(const FString&)
{
    namespace Bell=Watch::JoChime;
    Watch::Brush Shelf,Spoon;
    Bell::service(Shelf);
    Bell::spoon(Spoon);
    // The player can approach at x=2.65, directly in front of the plate.
    // Include the full outline of the pendulum during its downward swing.
    TestTrue(TEXT("Bell and swinging spoon clear the standing view of Jo"),
        Bell::BowlZ-Bell::Radius>1.83f && Bell::PegZ-Bell::Lever-.06f>1.83f);
    const float Centre=Bell::BowlX-Bell::Radius;
    const auto Tip=[](float Pitch)
    {
        return FVector(Bell::PegX,Bell::PegY,Bell::PegZ)+FRotator(Pitch,0,0).RotateVector(FVector(0,0,-Bell::Lever));
    };
    for(float Sec:Watch::JoRhythm::Tap)
    {
        const FVector Bowl=Tip(Bell::turn(10.f,Sec));
        TestTrue(TEXT("Spoon edge lands on rolled rim within 2 mm"),FMath::Abs(Bowl.X+.0395-Centre)<.002 &&
            FMath::Abs(Bowl.Z-Bell::BowlZ)<.009);
    }
    for(int I=0;I<1400;++I)
    {
        const float T=I*.001f;
        const auto Stem=Tip(Bell::turn(.3f+T,T));
        if(Stem.X+.0395>Centre+.002 || Stem.Z<1.455)
            return AddError(TEXT("Spoon intersects the bowl or counter")),false;
    }
    TestTrue(TEXT("Pendulum settles"),Bell::turn(.2f,1.45f)==Bell::turn(.2f,-1.f));
    TestTrue(TEXT("Two place settings stay behind the rail"),Shelf.pieces.size()<70);
    for(auto& P:Shelf.pieces) if(P.y> -11.36f || P.y< -12.15f || P.glow)
        return AddError(TEXT("Unexpected intrusion or luminous prop")),false;
    return true;
}
#endif
