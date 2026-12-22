#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// Loopback, one ordinary keeper per process. Only server RPCs drive play.
// Neither peer alters the simulation or supplies a pre-earned fitting.
struct FWatchAnswerNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);
private:
    enum class ECheck : uint8
    {
        Mira, Book, Gauge, Locked, Positions, Blood, Vote, Fight, Build,
        Refuse, Wound, VoteAgain, Cast, Far, Close, Return, Complete
    };
    ECheck Next=ECheck::Mira;
    int32 Slot=INDEX_NONE, Leg=0, Samples=0, MaxBytes=0, BeforeShots=0, BeforeCasts=0;
    bool bSent=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f, LastNight=0, Retry=0;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
