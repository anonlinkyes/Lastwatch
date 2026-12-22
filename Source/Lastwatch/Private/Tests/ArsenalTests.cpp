#if defined(LASTWATCH_ARSENAL_PORTABLE)
#include "ArsenalScenarios.h"
#include <cstdio>

int main()
{
    const struct Test { const char* label; const char* (*run)(); } tests[] = {
        {"Catalog",LastwatchTests::ArsenalCatalog}, {"Workshop",LastwatchTests::ArsenalWorkshop},
        {"Reach",LastwatchTests::ArsenalReach}, {"Mastery",LastwatchTests::ArsenalMastery},
        {"Elements",LastwatchTests::ArsenalElements}
    };
    int failures = 0;
    for (const auto& test : tests)
    {
        const char* reason = test.run();
        if (reason) ++failures;
        std::printf("%s  %s  %s\n",reason ? "FAIL" : "PASS",test.label,reason ? reason : "");
    }
    return failures ? 1 : 0;
}
#else
#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "ArsenalScenarios.h"

#define LASTWATCH_ARSENAL_TEST(Name) \
    IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArsenal##Name,TEXT("Lastwatch.Gameplay.Arsenal." #Name), \
        EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
    bool FWatchArsenal##Name::RunTest(const FString&) \
    { \
        if (const char* Issue = LastwatchTests::Arsenal##Name()) \
        { \
            AddError(FString(UTF8_TO_TCHAR(Issue))); \
            return false; \
        } \
        return true; \
    }
LASTWATCH_ARSENAL_TEST(Catalog)
LASTWATCH_ARSENAL_TEST(Workshop)
LASTWATCH_ARSENAL_TEST(Reach)
LASTWATCH_ARSENAL_TEST(Mastery)
LASTWATCH_ARSENAL_TEST(Elements)
#undef LASTWATCH_ARSENAL_TEST
#endif
#endif
