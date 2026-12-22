// Headless checks for the same authoritative rules used in the Unreal module.
// Does not depend on Unreal headers, graphics drivers, input or audio devices.
#include "../Source/Lastwatch/Private/Tests/WatchScenarios.h"
#include "../Source/Lastwatch/Private/Tests/FootworkScenarios.h"
#include "../Source/Lastwatch/Private/Tests/SlateScenarios.h"
#include "../Source/Lastwatch/Private/Tests/MercyScenarios.h"
#include "../Source/Lastwatch/Private/Tests/SurvivalScenarios.h"
#include "../Source/Lastwatch/Private/Tests/FieldScenarios.h"
#include "../Source/Lastwatch/Private/Tests/ContactScenarios.h"
#include "../Source/Lastwatch/Private/Tests/ReliefScenarios.h"
#include "../Source/Lastwatch/Private/Tests/MarketScenarios.h"
#include <cstdio>
#include "../Source/Lastwatch/CarryPace.h"

static const char* CarryCadence()
{
    for (int hz : {24,30,60,120,144,240})
    for (bool peer : {false,true})
    {
        Watch::CarryPace pace;
        double previous=0;
        for (int frame=0; frame<=hz*2; ++frame)
        {
            const float clock=peer ? float(frame*30/hz)/30 : float(frame*60/hz)/60;
            const double x=850.*(peer ? double(frame)/hz : double(clock));
            pace.sample(x-previous,0,1.f/hz,clock,peer);
            previous=x;
            if (clock>0 && std::abs(pace.stride()-850.f/540.f)>.001f)
                return "Render cadence changed sprint amplitude";
        }
        pace.sample(0,-9,1.f/60,2.f+1.f/60,peer);
        if (pace.x!=0 || std::abs(pace.y+540.)>.02) return "Side step retained forward effort";
        pace.sample(0,0,.05f,pace.stamp,peer);
        if (pace.stride()!=0) return "Stalled movement continued to drive the arms";
    }
    return nullptr;
}

int main()
{
    struct Scenario
    {
        const char* Name;
        const char* (*Run)();
    };
    using namespace LastwatchTests;
    const Scenario Suite[] = {
        {"MarketInteriors", MarketInteriors},
        {"MarketBook", MarketBook},
        {"MarketPeers", MarketPeers},
        {"CarryCadence", CarryCadence},
        {"Cooperation", Cooperation},
        {"Marksmanship", Marksmanship},
        {"Locations", Locations},
        {"Movement", Movement},
        {"Elements", Elements},
        {"SkillChoice", SkillChoice},
        {"Barricade", Barricade},
        {"Campaign", Campaign},
        {"FullRoster", FullRoster},
        {"ChangingRoster", ChangingRoster},
        {"FoxBond", FoxBond},
        {"FoxTraining", FoxTraining},
        {"FoxBell", FoxBell},
        {"Snapshot", Snapshot},
        {"SnapshotValidation", SnapshotValidation},
        {"FootworkGround", FootworkGround},
        {"FootworkAir", FootworkAir},
        {"MercyDiscoveries", MercyDiscoveries},
        {"SlateCraft", SlateCraft},
        {"SlateDiscovery", SlateDiscovery},
        {"SurvivalWatch", SurvivalWatch},
        {"SurvivalThreats", SurvivalThreats},
        {"SurvivalMemories", SurvivalMemories},
        {"SurvivalCouncil", SurvivalCouncil},
        {"Carry", Carry},
        {"ArsenalCombat", ArsenalCombat},
        {"SpellCombat", SpellCombat},
        {"FieldPacket", FieldPacket},
        {"ElementalContacts", ElementalContacts},
        {"WardContact", WardContact},
        {"ContactPacket", ContactPacket},
        {"FirstRoad", FirstRoad},
        {"ReliefVote", ReliefVote},
        {"ReliefSupply", ReliefSupply},
        {"ReliefRoutes", ReliefRoutes},
        {"ReliefWire", ReliefWire},
        {"Defeat", Defeat}
    };
    int Failures = 0;
    for (const Scenario& Test : Suite)
    {
        const char* Reason = Test.Run();
        std::printf("%s  %-16s %s\n", Reason ? "FAIL" : "PASS", Test.Name, Reason ? Reason : "");
        if (Reason) ++Failures;
    }
    Watch::Match Roster;
    for (int Slot = 0; Slot < Watch::PlayerCount; ++Slot) Roster.join(Slot);
    for (auto& Enemy : Roster.enemies) Enemy.alive = true;
    std::printf("Full snapshot: %u bytes (%d players, %d enemies)\n",
        unsigned(Watch::encode(Roster).size()), Watch::PlayerCount, Watch::EnemyCount);
    Roster.setValley(31);
    std::printf("Survival snapshot: %u bytes\n",unsigned(Watch::encode(Roster).size()));
    return Failures == 0 ? 0 : 1;
}
