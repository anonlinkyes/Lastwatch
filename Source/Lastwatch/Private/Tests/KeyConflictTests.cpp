#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchKeys.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPageShortcutTest,"Lastwatch.Gameplay.Keys.PageShortcuts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPageShortcutTest::RunTest(const FString&)
{
    using Key=EWatchKey;
    const FWatchKeys Defaults;
    for(const Key Panel:{Key::Arts,Key::Guide,Key::Slate,Key::Bench,Key::Bond})
    {
        TestFalse(TEXT("Default openers also close the page"),FWatchKeys::PageControl(Panel,Defaults[Panel]));
        TestTrue(TEXT("Escape always cancels"),FWatchKeys::PageControl(Panel,EKeys::Escape));
        TestTrue(TEXT("Click always targets the visible button"),FWatchKeys::PageControl(Panel,EKeys::LeftMouseButton));
    }
    for(const FKey& Button:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
            EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Enter,EKeys::Tab,EKeys::LeftMouseButton})
    {
        FWatchKeys Keys;
        TestTrue(TEXT("Opening the book with a fixed control is allowed"),Keys.Rebind(int32(Key::Arts),Button));
        TestTrue(TEXT("Inside the book, preview or equip wins"),FWatchKeys::PageControl(Key::Arts,Keys[Key::Arts]));
        if(Button==EKeys::Enter)
            TestTrue(TEXT("Vote to restart receives the former book shortcut"),Keys[Key::Restart]==EKeys::P);
    }
    for(const FKey& Button:{EKeys::Left,EKeys::Right,EKeys::Enter})
        TestTrue(TEXT("Guide navigation remains available"),FWatchKeys::PageControl(Key::Guide,Button));
    for(const FKey& Button:{EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down,EKeys::Enter,EKeys::L,EKeys::R,EKeys::C})
        TestTrue(TEXT("Bench fittings remain available"),FWatchKeys::PageControl(Key::Bench,Button));
    for(const FKey& Button:{EKeys::Left,EKeys::Right,EKeys::Tab,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                             EKeys::Q,EKeys::W,EKeys::E,EKeys::R})
        TestTrue(TEXT("Slate navigation and crafting remain available"),FWatchKeys::PageControl(Key::Slate,Button));
    TestFalse(TEXT("Only reserve fixed controls on pages that use them"),FWatchKeys::PageControl(Key::Guide,EKeys::Five));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRelayBindingsTest,"Lastwatch.Gameplay.Keys.RelaySigns",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRelayBindingsTest::RunTest(const FString&)
{
    using Key=EWatchKey;
    FWatchKeys Keys;
    TestTrue(TEXT("Swap bond and bench"),Keys.Rebind(int32(Key::Bond),EKeys::B));
    TestTrue(TEXT("Swap use and deadline vote"),Keys.Rebind(int32(Key::Use),EKeys::N));
    TestTrue(TEXT("Swap book and restart"),Keys.Rebind(int32(Key::Arts),EKeys::Enter));
    TestEqual(TEXT("Interact changes but physical relay identifiers stay intact"),
        Keys.Format("E   Connect Windmill   /   Gate C"),FString(TEXT("N   Connect Windmill   /   Gate C")));
    TestEqual(TEXT("Protect a second lane and tolerate prompt spacing"),
        Keys.Format("E   Inspect   /   gate   B   /   Connected"),FString(TEXT("N   Inspect   /   gate   B   /   Connected")));
    TestEqual(TEXT("Prompt swaps execute once even in running text"),
        Keys.Format("Talk to Mira, then C near Pip.   B   Bench   N to vote"),
        FString(TEXT("Talk to Mira, then B near Pip.   C   Bench   E to vote")));
    TestEqual(TEXT("A lane sign only protects the following letter"),
        Keys.Format("Gate B   /   C   Bond   /   ENTER   Restart"),FString(TEXT("Gate B   /   B   Bond   /   P   Restart")));
    return true;
}
#endif
