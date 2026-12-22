#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;
class UWatchParty;
namespace Watch { struct Match; }

// Two local processes. Each controller may drive only its own player, and
// advances on the same observed gameplay results in its own view of the world.
struct FWatchArtsNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);

private:
    enum class ECheck : uint8
    {
        Gift, Pistol, Shot, Stow, Draw, Rifle, Book, Price, Dusk, Mend, Fire,
        Frost, Strike, Ward, Guard, Arc, Rebind, IceTwo, IceReady, Miss, FrostProc,
        WardAgain, GuardAgain, Repeat, WardLast, Lamp, HostProc, Complete
    };
    ECheck Next=ECheck::Gift;
    int32 Slot=INDEX_NONE, Panel=0, Books=0, Benches=0, Samples=0, MaxBytes=0;
    bool bSent=false, bPositioned=false, bRefused=false, bEarly=false, bRecovery=false;
    float StartClock=0, Entered=0, SampleAt=-1.f, ExitIn=-1.f, WardHP=0;
    int32 LightBefore=0;
    double Deadline=0;
    FKey Held;

    void Tap(AWatchController& PC,const FKey& Button);
    void Fit(AWatchController& PC,const UWatchParty& Party,bool bRifle);
    void Bind(AWatchController& PC,const UWatchParty& Party,int32 Spell);
    bool Observe(const Watch::Match& W);
    bool Snapshot(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
};
#endif
