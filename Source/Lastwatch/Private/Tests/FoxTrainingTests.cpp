#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FoxTraining.h"
#include "../../WatchPacket.h"
#include <string_view>

namespace FoxTrainingTests
{
    void Meet(Watch::Match& Game,int Index)
    {
        auto& Player=Game.players[Index];
        Player.x=3;
        Player.y=-4;
        Game.use(Index);
        Game.act(Index,Watch::Action::Bond);
    }

    Watch::Enemy& Intruder(Watch::Match& Game,float Distance,int Index=0)
    {
        auto& Foe=Game.enemies[Index];
        Foe=Watch::Enemy{};
        Foe.x=Distance;
        Foe.alive=true;
        Foe.hp=30;
        return Foe;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoxRanksTest, "Lastwatch.Gameplay.Fox.Ranks",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoxRanksTest::RunTest(const FString&)
{
    namespace Training=Watch::FoxTraining;
    using Action=Watch::Action;
    // All eight input sequences, including both attempts at a third
    // point in the same skill. Drive actual actions, votes and dawns.
    for (unsigned Path=0;Path<8;++Path)
    {
        Watch::Match Game;
        Game.setValley(1048u+Path);
        Game.join(0);
        FoxTrainingTests::Meet(Game,0);
        auto& Fox=Game.fox;
        TestTrue(TEXT("Pip trusts the visitor Mira introduced"),Fox.owner==0 && Fox.points==1);
        for (int Day=1;Day<=3;++Day)
        {
            TestTrue(TEXT("One new point per playable day"),Game.day==Day && Fox.points==1);
            bool Guard=(Path & (1u<<(Day-1)))!=0;
            const bool Capped=(Guard ? Fox.guard : Fox.scout)==2;
            Game.act(0,Guard ? Action::Guard : Action::Scout);
            if (Capped)
            {
                TestTrue(TEXT("An unavailable skill never spends the point"),Fox.points==1);
                Game.act(0,Guard ? Action::Scout : Action::Guard);
            }
            Game.act(0,Action::Scout);
            Game.act(0,Action::Guard);
            const auto Perks=Training::skills(Fox);
            TestTrue(TEXT("Quick keys cannot overspend"),Perks.rank==Day && !Fox.points);
            TestTrue(TEXT("Guard II also protects barricades"),Perks.beacon==3*Fox.guard && Perks.gate==(Fox.guard==2 ? 2 : 0));
            TestTrue(TEXT("Scout II also rewards weak-point kills"),Perks.charges==4*Fox.scout && Perks.refund==(Fox.scout==2 ? 1 : 0));
            TestTrue(TEXT("Trail Nose requires both paths"),Perks.trail==(Fox.guard>0 && Fox.scout>0));
            TestTrue(TEXT("Only the chosen third-rank perk activates"),
                Perks.delay==(Day==3 && Fox.guard==2 ? .5f : 0.f) &&
                Perks.energy==(Day==3 && Fox.scout==2 ? 8 : 0));
            const int Before=Game.players[0].charges;
            Game.ready(0);
            TestTrue(TEXT("Charges arrive once at dusk"),Game.phase==Watch::Phase::Night &&
                Game.players[0].charges==Before+Perks.charges);
            Game.nightLeft=.001f;
            Game.tick(.01f);
        }
        TestTrue(TEXT("No extra point or free bell in the epilogue"),Game.epilogue && !Fox.points && !Fox.bell);
        Game.join(1);
        Game.leave(0);
        const auto Away=Training::skills(Fox);
        TestTrue(TEXT("Unowned Pip retains ranks but perks are inactive"),
            Away.rank==3 && !Away.trail && !Away.beacon && !Away.charges && !Away.energy && !Away.delay);
        FoxTrainingTests::Meet(Game,1);
        TestTrue(TEXT("Bond transfer cannot farm a point"),Fox.owner==1 && Fox.points==0 && Fox.guard+Fox.scout==3);
        const auto Bytes=Watch::encode(Game);
        Watch::Match Copy;
        if (!TestTrue(TEXT("Existing snapshot carries the complete tree"),Watch::decode(Bytes.data(),int(Bytes.size()),Copy)))
            return false;
        const auto Received=Training::skills(Copy.fox);
        const auto Local=Training::skills(Fox);
        TestTrue(TEXT("Client reconstructs the same final perk"),Copy.fox.owner==1 && Received.rank==3 &&
            Received.delay==Local.delay && Received.energy==Local.energy && Received.trail);
    }
    Watch::Fox Invalid{0,2,2,1,true};
    TestFalse(TEXT("Out-of-budget allocation is inert"),Training::skills(Invalid).trail || Training::spend(Invalid,0,true));
    Watch::Fox Saved{0,0,0,3,false};
    TestTrue(TEXT("Only the owner may train, even with saved points"),!Training::spend(Saved,1,false) &&
        Training::spend(Saved,0,false) && Training::spend(Saved,0,true) && Training::spend(Saved,0,false) &&
        Training::skills(Saved).energy==8);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoxTrailTest, "Lastwatch.Gameplay.Fox.TrailNose",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoxTrailTest::RunTest(const FString&)
{
    using Watch::FoxTraining::scent;
    Watch::Match Game;
    Game.setValley(1049);
    Game.join(0);
    Game.join(1);
    Game.day=2;
    Game.fox={0,1,1,0,false};
    Game.relics=6;
    Game.map.relics[0]={12,0};
    auto& Keeper=Game.players[0];
    Keeper.x=2;
    const auto Bearing=[&](float Yaw)
    {
        Keeper.yaw=Yaw;
        const char* Hint=scent(Game,0);
        return std::string_view(Hint ? Hint : "");
    };
    TestTrue(TEXT("Exactly ten metres away, relative to aim"),Bearing(0)=="Straight ahead" &&
        Bearing(90)=="To your left" && Bearing(-90)=="To your right" && Bearing(180)=="Behind you");
    TestTrue(TEXT("Coarse diagonals"),Bearing(45)=="Ahead on the left" && Bearing(-135)=="Behind on the right");
    Keeper.x=1.99f;
    TestFalse(TEXT("Distant locations stay secret"),scent(Game,0)!=nullptr);
    Keeper.x=2;
    Game.map.relics[1]={2,-1};
    Game.relics=4;
    TestTrue(TEXT("Nearest missing piece wins"),Bearing(0)=="To your left");
    Game.relics=6;
    TestTrue(TEXT("A collected piece drops out immediately"),Bearing(0)=="Straight ahead");
    TestFalse(TEXT("Only the keeper receives a bearing"),scent(Game,1) || scent(Game,-1) || scent(Game,Watch::PlayerCount));
    Game.fox.guard=0;
    TestFalse(TEXT("Scout alone cannot trace a relic"),scent(Game,0)!=nullptr);
    Game.fox.guard=1;
    Keeper.quest=1;
    TestFalse(TEXT("Never interrupts the tutorial"),scent(Game,0)!=nullptr);
    Keeper.quest=0;
    Game.phase=Watch::Phase::Night;
    TestFalse(TEXT("Pip defends town after dark"),scent(Game,0)!=nullptr);
    Game.phase=Watch::Phase::Day;
    Game.relics=7;
    TestFalse(TEXT("No stale lead after recovery"),scent(Game,0)!=nullptr);
    Game.relics=0;
    Game.seed=0;
    TestFalse(TEXT("No trail in wave mode"),scent(Game,0)!=nullptr);
    TestTrue(TEXT("Hints do not buy a Slate or add memories"),!Keeper.slate.upgrades && !Keeper.memories && !Keeper.letters);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoxPrecisionTest, "Lastwatch.Gameplay.Fox.Quickstep",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoxPrecisionTest::RunTest(const FString&)
{
    // Direct weakness kills grant the bonus once per enemy. An ordinary
    // headshot keeps the base skeleton reward and cannot earn the bell.
    for (int Variant=0;Variant<4;++Variant)
    {
        const bool Head=Variant==1, Guest=Variant==2, Survives=Variant==3;
        Watch::Match Game;
        Game.setValley(1050u);
        Game.join(0);
        if (Guest) Game.join(1);
        Game.day=3;
        Game.fox={Guest ? 1 : 0,1,2,0,false};
        auto& Shooter=Game.players[0];
        Shooter.magic.energy=31;
        Game.ready(0);
        if (Guest) Game.ready(1);
        const int Start=Shooter.charges;
        TestTrue(TEXT("Only the bonded player receives dusk supplies"),Start==(Guest ? 0 : 8));
        auto& Target=FoxTrainingTests::Intruder(Game,14);
        if (Survives) Target.hp=500;
        const auto Aim=Head ? Watch::Head[0] : Watch::Weak[0];
        const float Pitch=std::atan2(Aim.z-Shooter.eyeZ(),Target.x-Aim.x-Shooter.x)*57.29577951f;
        TestTrue(TEXT("One accurate rifle shot"),Game.fire(0,0,Pitch) && Shooter.crit==!Head && Target.alive==Survives);
        TestTrue(TEXT("One charge and eight energy on a qualifying kill"),Shooter.charges==Start+(Variant==0 ? 1 : 0)
            && Shooter.magic.energy==31+(Survives ? 0 : 3)+(Variant==0 ? 8 : 0));
        Game.nightLeft=.001f;
        Game.tick(.01f);
        TestTrue(TEXT("Only the keeper's lethal weak-point shot earns the bell"),Game.fox.bell==(Variant==0));
    }
    Watch::Player Keeper;
    Keeper.active=true;
    Keeper.magic.energy=99;
    Keeper.charges=65535;
    Watch::FoxTraining::precision({0,1,2,0,true},0,Keeper);
    TestTrue(TEXT("Rewards stay inside the packet and energy limits"),Keeper.magic.energy==100 && Keeper.charges==65535);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoxGuardTest, "Lastwatch.Gameplay.Fox.Holdfast",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoxGuardTest::RunTest(const FString&)
{
    using FoxTrainingTests::Intruder;
    Watch::Match Game;
    Game.join(0);
    Game.day=3;
    Game.fox={0,2,1,0,true};
    Game.gates[1]=60;
    Game.players[0].x=4.3f;
    Game.players[0].y=-3;
    Game.ready(0);
    auto& GateFoe=Intruder(Game,10.4f);
    Game.tick(.016f);
    TestTrue(TEXT("Guard II reduces a gate strike, Holdfast slows the next"),Game.gates[1]==52 && GateFoe.chill==.5f);
    auto& BellFoe=Intruder(Game,1.30f,1);
    Game.tick(.016f);
    TestTrue(TEXT("The first beacon strike rings the trained bell"),Game.core==100 && BellFoe.chill==2.f);
    auto& Next=Intruder(Game,1.28f,2);
    Game.tick(.016f);
    TestTrue(TEXT("Guard still blocks six, the bell only rings once"),Game.core==96 && !Next.chill);
    auto& Frosted=Intruder(Game,10.5f,3);
    Frosted.chill=2.6f;
    Game.tick(.016f);
    TestTrue(TEXT("A better frost effect is preserved"),Game.gates[1]==44 && Frosted.chill>2.5f);
    return true;
}
#endif
