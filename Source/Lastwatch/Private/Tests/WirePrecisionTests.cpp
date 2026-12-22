#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWirePrecision,"Lastwatch.Gameplay.Network.TimerRoundTrip",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWirePrecision::RunTest(const FString&)
{
    // Late joiners can sample the first frame of any effect. The maximum
    // must stay exactly representable even if compiled with reciprocal math.
    using namespace Watch;
    for (const float Max:{.15f,.2f,.5f,Match::ChangeSeconds,.63f,1.f,1.05f,3.f,3.5f,5.f,6.f,10.f,
                          Arsenal::MaxReload,Arsenal::MaxDelay})
    {
        for(int Value=0;Value<=255;++Value)
        {
            const unsigned char Original=static_cast<unsigned char>(Value);
            Packet::Stream R,W;
            R.input=&Original; R.remaining=1;
            float Time=0;
            R.timer(Time,Max);
            const float Before=Time;
            W.timer(Time,Max);
            if(!W.good || !R.good || R.remaining!=0 || Before<0 || Before>Max ||
               (Value==255 && Before!=Max) || (Value==0)!=(Before==0) ||
               W.output.size()!=1 || W.output[0]!=Original)
            {
                AddError(FString::Printf(TEXT("Timer %d/255, limit %.10f, decoded %.10f"),Value,Max,Before));
                break;
            }
        }
    }
    Match M;
    M.join(0); M.join(1);
    M.ready(0); M.ready(1);
    M.players[1].hurt=.48f;
    M.players[1].hp=75;
    M.players[0].magic.ward=.88f;
    M.enemies[0].alive=true;
    M.enemies[0].attack=1.05f;
    const auto A=encode(M);
    Match B;
    TestTrue(TEXT("First hit under a ward decodes"),decode(A.data(),int(A.size()),B));
    TestTrue(TEXT("Maximum attack timer re-encodes exactly"),B.enemies[0].attack==1.05f && encode(B)==A);
    return true;
}
#endif
