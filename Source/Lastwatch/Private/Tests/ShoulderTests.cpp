#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Shoulder.h"
#include "../../WatchGame.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBreakTest,"Lastwatch.Gameplay.Movement.SprintCatch",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchBreakTest::RunTest(const FString&)
{
    using namespace Watch;
    for(int32 Id=0;Id<Arsenal::Count;++Id)
    {
        const FString Label=FString::Printf(TEXT("Slot %d "),Id);
        const int32 Max=Arsenal::melee(Id) ? 0 : Shoulder::ticks(Id);
        bool Complete=true;
        for(int32 Offset=0;Offset<=12;++Offset)
        {
            Shoulder::Gate Tap;
            int32 First=-1,Shots=0;
            bool Sprint=true;
            for(int32 Step=0;Step<30;++Step)
            {
                const bool Press=Tap.step(Id,Sprint,Step==Offset,true);
                if(Press)
                {
                    if(First<0) First=Step;
                    ++Shots;
                }
                if(Tap.queued && Press) Complete=false;
                Sprint=false;
            }
            Complete&=Shots==1 && First==FMath::Max(Offset,Max);
        }
        TestTrue(Label+TEXT("single taps survive lift and pay only the remaining frames"),Complete);
        Shoulder::Gate Hold;
        Complete=true;
        for(int32 Step=0;Step<=12;++Step)
            Complete&=Hold.step(Id,Step==0,true,true)==(Step>=Max);
        TestTrue(Label+TEXT("hold feeds the normal weapon cooldown after lift"),Complete);
        Shoulder::Gate Ready;
        TestTrue(Label+TEXT("no delay at rest"),Ready.step(Id,false,true,true));
        if(Max)
        {
            Shoulder::Gate Interrupted;
            Interrupted.step(Id,true,true,true);
            TestTrue(Label+TEXT("latches once"),Interrupted.queued);
            Interrupted.step(Id,false,false,false);
            Complete=!Interrupted.queued;
            for(int32 Step=0;Step<15;++Step) Complete&=!Interrupted.step(Id,false,false,true);
            TestTrue(Label+TEXT("no stale shot after another action"),Complete);
            Interrupted.step(Id,true,true,true);
            TestFalse(Label+TEXT("cannot carry a queued press to a different slot"),Interrupted.step((Id+1)%12,false,false,true));
            TestFalse(Label+TEXT("slot change clears pending shot"),Interrupted.queued);
        }
    }

    // A daylight foot chase. Drive the same game rate and checks used by
    // the server and verify only the eventual muzzle event spends ammo.
    Match World;
    World.join(0);
    World.begin(1048,false);
    auto& P=World.players[0];
    Shoulder::Gate Gate;
    bool Valid=true;
    const int32 Full=P.ammo;
    for(int32 I=-20;I<=29;++I)
    {
        const bool Trigger=Gate.step(0,P.sprinting,I==0,P.armed());
        World.pace(0,true,false,false,I==0 || Gate.queued || Trigger);
        if(Trigger) Valid&=World.fire(0,0.f,0.f);
        if(I>=0 && I<Shoulder::ticks(0)) Valid&=!P.sprinting && P.shots==0 && P.ammo==Full;
        World.tick(1.f/60);
    }
    TestTrue(TEXT("The gun fires once and then sprint resumes"),Valid && P.shots==1 && P.ammo==Full-1 && P.sprinting);
    return true;
}
#endif
