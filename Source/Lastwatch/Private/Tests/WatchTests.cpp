#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WatchScenarios.h"
#include "FieldScenarios.h"
#include "ContactScenarios.h"
#include "ReliefScenarios.h"
#include "FootworkScenarios.h"
#include "SlateScenarios.h"
#include "MercyScenarios.h"
#include "SurvivalScenarios.h"

#define LASTWATCH_TEST(Name) \
    IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLastwatch##Name, TEXT("Lastwatch.Gameplay." #Name), \
        EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
    bool FLastwatch##Name::RunTest(const FString&) \
    { \
        if (const char* Error = LastwatchTests::Name()) \
        { \
            AddError(FString(UTF8_TO_TCHAR(Error))); \
            return false; \
        } \
        return true; \
    }

LASTWATCH_TEST(Cooperation)
LASTWATCH_TEST(Marksmanship)
LASTWATCH_TEST(Locations)
LASTWATCH_TEST(Movement)
LASTWATCH_TEST(Elements)
LASTWATCH_TEST(SkillChoice)
LASTWATCH_TEST(Barricade)
LASTWATCH_TEST(Campaign)
LASTWATCH_TEST(FullRoster)
LASTWATCH_TEST(ChangingRoster)
LASTWATCH_TEST(FoxBond)
LASTWATCH_TEST(FoxTraining)
LASTWATCH_TEST(FoxBell)
LASTWATCH_TEST(Snapshot)
LASTWATCH_TEST(SnapshotValidation)
LASTWATCH_TEST(Defeat)
LASTWATCH_TEST(FootworkGround)
LASTWATCH_TEST(FootworkAir)
LASTWATCH_TEST(MercyDiscoveries)
LASTWATCH_TEST(SlateCraft)
LASTWATCH_TEST(SlateDiscovery)
LASTWATCH_TEST(SurvivalWatch)
LASTWATCH_TEST(SurvivalThreats)
LASTWATCH_TEST(SurvivalMemories)
LASTWATCH_TEST(SurvivalCouncil)

LASTWATCH_TEST(Carry)
LASTWATCH_TEST(ArsenalCombat)
LASTWATCH_TEST(SpellCombat)
LASTWATCH_TEST(FieldPacket)
LASTWATCH_TEST(ElementalContacts)
LASTWATCH_TEST(WardContact)
LASTWATCH_TEST(ContactPacket)
LASTWATCH_TEST(FirstRoad)
LASTWATCH_TEST(ReliefVote)
LASTWATCH_TEST(ReliefSupply)
LASTWATCH_TEST(ReliefRoutes)
LASTWATCH_TEST(ReliefWire)

#undef LASTWATCH_TEST

#endif // WITH_DEV_AUTOMATION_TESTS
