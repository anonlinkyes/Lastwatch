#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../BladeImpact.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"
namespace Watch::BladeProof
{
    static Match armed(int id)
    {
        Match M;
        M.setValley(1048); M.join(0); M.relics=7;
        auto& P=M.players[0];
        P.weapon=id; P.other=0; P.ammo=0; P.otherAmmo=12;
        P.owned|=1<<id;
        P.charges=50; P.rank=4; P.x=4.5f;
        return M;
    }

    static bool cut(Match& M,float Yaw=0.f)
    {
        auto& P=M.players[0];
        P.yaw=Yaw;
        if(!M.fire(0,Yaw,-14.f) || P.impact || P.bladeTarget!=-1) return false;
        for(int I=0;I<7;++I) M.tick(1.f/60.f);
        if(P.impact || P.windup<=0) return false;
        M.tick(1.f/60.f);
        return !P.windup;
    }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBladeSurface,"Lastwatch.Gameplay.Physics.HaftContact",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FBladeSurface::RunTest(const FString&)
{
    using namespace Watch;
    for(int Gate:{0,60,120})
    {
        Match M=BladeProof::armed(12);
        auto& P=M.players[0];
        M.gates[1]=Gate; P.x=8.55f;
        auto& Foe=M.enemies[7]; Foe.x=10.38f; Foe.y=0; Foe.hp=400; Foe.alive=true;
        TestTrue(TEXT("The strike takes time"),BladeProof::cut(M));
        if(!Gate)
        {
            TestTrue(TEXT("Open threshold gives a clean strike"),P.impact==2 && P.bladeTarget==7 && Foe.hp<400);
            continue;
        }
        const auto Mark=BladeImpact::obstacle(M,0);
        TestTrue(TEXT("Boards or plate meet the blade without friendly damage"),
            P.impact==1 && P.bladeTarget==-1 && Foe.hp==400 && M.gates[1]==Gate &&
            Mark.bValid && Mark.Point.X>968 && Mark.Point.X<994 && Mark.Normal.X<-.999 &&
            Mark.Surface==(Gate==60?Collision::Material::Wood:Collision::Material::Metal));
        P.yaw=90.f;
        TestFalse(TEXT("A changed surface cannot receive a late effect"),BladeImpact::obstacle(M,0).bValid);
    }
    Match M=BladeProof::armed(15);
    M.players[0].x=1.85f;
    TestTrue(TEXT("Hammer rings against the beacon, preserving 100 HP"),
        BladeProof::cut(M,180.f) && BladeImpact::obstacle(M,0).Surface==Collision::Material::Metal && M.core==100.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBladeTargets,"Lastwatch.Gameplay.Network.HaftTarget",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FBladeTargets::RunTest(const FString&)
{
    using namespace Watch;
    for(int Id=12;Id<16;++Id) for(int J=0;J<EnemyCount;++J)
    {
        Match M=BladeProof::armed(Id),Peer;
        auto& P=M.players[0]; auto& Foe=M.enemies[J];
        const float Angle=(J&1?1:-1)*P.gear().spread*.79f;
        Foe.x=P.x+1.64f*FMath::Cos(FMath::DegreesToRadians(Angle));
        Foe.y=P.y+1.64f*FMath::Sin(FMath::DegreesToRadians(Angle));
        Foe.kind=J%3; Foe.alive=true; Foe.hp=640.f;
        const auto Size=encode(M).size();
        TestTrue(TEXT("The nearest actually struck target is recorded"),
            BladeProof::cut(M) && P.bladeTarget==J && Foe.hp<640.f);
        const auto Data=encode(M);
        if(!TestTrue(TEXT("ID and range travel in the existing two bytes"),Size>0 && Data.size()==Size &&
            decode(Data.data(),int(Data.size()),Peer))) return false;
        const auto& Copy=Peer.players[0];
        const auto Confirm=BladeImpact::enemy(Peer,Copy,-1,FVector::ZeroVector);
        TestTrue(TEXT("The guest sees the hit on the correct side of the reticle"),
            Confirm.bValid && P.bladeTarget==Copy.bladeTarget && FMath::Abs(Copy.aimDistance-P.aimDistance)<.004f &&
            Confirm.Point.Y*Angle>0 && Confirm.Point.Z>80 && Confirm.Point.Z<154);
        const FVector Prior=FVector(Foe.x,Foe.y,0)*100;
        Peer.enemies[J].alive=false;
        TestTrue(TEXT("Use last pose for a lethal blow, rejecting a reused or missing pose"),
            BladeImpact::enemy(Peer,Copy,Foe.kind,Prior).bValid &&
            !BladeImpact::enemy(Peer,Copy,-1,Prior).bValid &&
            !BladeImpact::enemy(Peer,Copy,Foe.kind,FVector(7000,100,0)).bValid);
        P.bladeTarget=EnemyCount;
        TestTrue(TEXT("Reject overflow"),encode(M).empty());
    }
    return true;
}
#endif
