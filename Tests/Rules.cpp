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
#include <cstdio>

int main()
{
    struct Scenario
    {
        const char* Name;
        const char* (*Run)();
    };
    using namespace LastwatchTests;
    const Scenario Suite[] = {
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
