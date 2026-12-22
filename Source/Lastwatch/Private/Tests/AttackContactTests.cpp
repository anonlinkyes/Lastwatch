#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchPacket.h"
#include "../../FoeMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAttackContact,"Lastwatch.Gameplay.Network.Contact",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchAttackContact::RunTest(const FString&)
{
    using namespace Watch;
    Match Source,Client;
    Source.join(0);
    Source.begin(1048,false);
    Source.phase=Phase::Night;
    Source.nightLeft=40;
    Enemy& Foe=Source.enemies[0];
    Foe.alive=true;
    Foe.attack=.092f;
    Foe.hp=54;
    int Cases=0;
    for(int Kind=0;Kind<3;++Kind)
    for(int Gate=0;Gate<3;++Gate)
    for(int Owner=-1;Owner<PlayerCount;++Owner)
    for(int Contact=0;Contact<=1;++Contact)
    {
        Foe.kind=Kind;
        Foe.lane=Gate;
        Foe.source=Owner;
        Foe.engaged=Contact!=0;
        const auto Data=encode(Source);
        if(Data.empty() || !decode(Data.data(),int(Data.size()),Client)) { AddError(TEXT("Enemy failed decoding")); return false; }
        const auto& Copy=Client.enemies[0];
        if(Copy.engaged!=Foe.engaged || !Copy.alive || Copy.kind!=Kind || Copy.lane!=Gate ||
            Copy.source!=Owner || Copy.attack<=.08f || Copy.attack>=.10f)
        { AddError(TEXT("Enemy contact or identity changed across the wire")); return false; }
        ++Cases;
    }
    TestEqual(TEXT("Every enemy, lane, burn owner and windup state"),Cases,198);
    const auto Size=encode(Source).size();
    Foe.source=10;
    TestTrue(TEXT("Reject invalid burn owner"),encode(Source).empty());
    Foe.source=-1;
    Foe.kind=3;
    TestTrue(TEXT("Reject invalid species aliasing a lane"),encode(Source).empty());
    Foe.kind=0;
    Foe.lane=3;
    TestTrue(TEXT("Reject invalid lane aliasing a burn owner"),encode(Source).empty());
    Foe.lane=0;
    Foe.alive=false;
    TestTrue(TEXT("Enemy stays inside the original 12 bytes"),encode(Source).size()+12==Size);

    for(int Species=0;Species<3;++Species)
    for(int Rate:{30,60,144})
    {
        namespace Motion=FoeMotion;
        Motion::FState Miss,Hit;
        FTransform Bones[Motion::JointCount];
        const float Dt=1.f/Rate;
        for(int N=0;N<Rate;++N)
            Motion::Update(Miss,Species,Dt,Dt*N,0,.20f,0,false,0,Bones);
        Hit=Miss;
        const float Held=Miss.Backswing;
        float MaxReach=0;
        for(int I=1;I<=Rate/4;++I)
        {
            const float Remaining=.20f-I*Dt;
            Motion::Update(Miss,Species,Dt,I*Dt,0,FMath::Max(0.f,Remaining),0,false,0,Bones,nullptr,false);
            Motion::Update(Hit,Species,Dt,I*Dt,0,Remaining>0 ? Remaining : Remaining+1.05f,0,false,0,Bones,nullptr,true);
            if(I==1) TestTrue(TEXT("Cancelled arm eases toward rest"),Miss.Backswing>0 && Miss.Backswing<Held);
            MaxReach=FMath::Max(MaxReach,Miss.Reach);
        }
        TestTrue(TEXT("No phantom strike after dodging"),MaxReach<.01f && Miss.Backswing<.05f && Hit.Reach>.68f);
    }
    return true;
}
#endif
