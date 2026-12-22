#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../RifleMotion.h"
#include "../../WatchPacket.h"
#include "../../WatchReticle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOpticWindow,"Lastwatch.Gameplay.Optic.HiddenWindow",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOpticWindow::RunTest(const FString&)
{
    using Watch::Reticle::hiddenDot;
    Watch::Match World;
    World.join(0);
    World.begin(1048,false);
    auto& P=World.players[0];
    TestFalse(TEXT("Iron sights leave a hidden display clear"),hiddenDot(P,true,48));
    TestTrue(TEXT("Fit a red dot in the solo village"),World.configure(0,0,0,1));
    TestFalse(TEXT("Never project over the hip"),hiddenDot(P,true,88));
    TestFalse(TEXT("Lowering the rifle clears the point immediately"),hiddenDot(P,false,48));
    for(int32 Hz : {30,60,144})
    {
        FRifleMotion Motion;
        Motion.Zoom=48.f;
        Motion.AimSeconds=P.raiseTime();
        bool bRaised=false, bEarly=false;
        const float Dt=1.f/float(Hz);
        for(int32 Frame=0; Frame<Hz/2; ++Frame)
        {
            Motion.Update(Dt,Frame*Dt,FVector::ZeroVector,FRotator::ZeroRotator,true,0,0.f,P.reloadSeconds());
            const bool bDot=hiddenDot(P,true,Motion.Fov);
            bEarly|=bDot && Motion.Aim<.94f;
            bRaised|=bDot && Motion.Aim>=.999f;
        }
        TestTrue(FString::Printf(TEXT("%d Hz, the dot waits until the glass is aligned"),Hz),bRaised && !bEarly);
    }
    const auto Visible=[&](){return hiddenDot(P,true,48);};
    P.hit=.13f; TestTrue(TEXT("Confirmed hit keeps the aiming point"),Visible());
    P.reload=.1f; TestFalse(TEXT("No point while loading"),Visible()); P.reload=0;
    P.sprinting=true; TestFalse(TEXT("No point at a sprint"),Visible()); P.sprinting=false;
    P.castLock=.1f; TestFalse(TEXT("No point while casting"),Visible()); P.castLock=0;
    P.switching=.1f; TestFalse(TEXT("No point mid-swap"),Visible()); P.switching=0;
    P.creel.code=1; TestFalse(TEXT("A fishing rod has no sight"),Visible()); P.creel.code=0;
    P.down=1.f; TestFalse(TEXT("No point while returning"),Visible()); P.down=0;
    P.quest=2; TestFalse(TEXT("No point before collecting the weapon"),Visible()); P.quest=0;
    P.weapon=12; TestFalse(TEXT("No dot on the axe"),Visible());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOpticGuest,"Lastwatch.Gameplay.Optic.Guest",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOpticGuest::RunTest(const FString&)
{
    using Watch::Reticle::hiddenDot;
    Watch::Match World;
    World.join(0); World.join(1);
    World.begin(1048,false);
    TestTrue(TEXT("Only keeper two fits the optic"),World.configure(1,0,0,1));
    const auto Bytes=Watch::encode(World);
    Watch::Match View;
    if(!TestTrue(TEXT("Guest receives fitted loadout"),Watch::decode(Bytes.data(),int(Bytes.size()),View))) return false;
    TestFalse(TEXT("Do not borrow a teammate's optic"),hiddenDot(View.players[0],true,48));
    TestTrue(TEXT("Local sight works before the guest aim packet returns"),
        !View.players[1].aiming && hiddenDot(View.players[1],true,48));
    World.pace(1,false,false,true,false);
    const auto Raised=Watch::encode(World);
    if(!TestTrue(TEXT("Replicate raised rifle"),Watch::decode(Raised.data(),int(Raised.size()),View))) return false;
    TestTrue(TEXT("Local release wins over a delayed aiming flag"),
        View.players[1].aiming && !hiddenDot(View.players[1],false,48));
    return true;
}
#endif
