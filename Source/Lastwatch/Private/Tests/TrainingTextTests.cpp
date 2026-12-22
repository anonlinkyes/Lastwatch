#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchGame.h"
#include "../../WatchKeys.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTrainingTextTest, "Lastwatch.Gameplay.TrainingText",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTrainingTextTest::RunTest(const FString&)
{
    Watch::Match Game;
    Game.setValley(1048);
    Game.join(0);
    Game.players[0].rank=3;
    FWatchKeys Bindings;
    Bindings.Rebind(int32(EWatchKey::Speed),EKeys::I);
    TestTrue(TEXT("The perk prompt follows the remapped Handling key"),
        Bindings.Format(Game.hud(0).skill).Contains(TEXT("Z Power   I Handling")) &&
        FString(FWatchKeys::Label(int32(EWatchKey::Speed))).Contains(TEXT("Handling")));
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks/TrainingBindings.ini"));
    if (!TestTrue(TEXT("Write isolated test controls"),Bindings.Save(File,100,100))) return false;
    FConfigFile Stored;
    Stored.Read(File);
    FString StoredKey;
    TestTrue(TEXT("Older profiles keep the original name"),
        Stored.GetString(TEXT("Lastwatch.Keys"),TEXT("Reload perk"),StoredKey) && StoredKey==TEXT("I"));
    int32 Look=0,Volume=0;
    FWatchKeys Restored;
    TestTrue(TEXT("The legacy key still loads as Handling"),
        Restored.Load(File,Look,Volume) && Restored[EWatchKey::Speed]==EKeys::I);
    Game.act(0,Watch::Action::Power);
    Game.act(0,Watch::Action::Speed);
    TestTrue(TEXT("Weapon training reports both resulting levels"),
        Game.hud(0).notice.find("Power 1   Handling 1")!=std::string::npos);

    Game.day=3;
    Game.players[0].boot=1;
    Game.fox.owner=0;
    Game.fox.points=1;
    Game.act(0,Watch::Action::Guard);
    TestTrue(TEXT("Late Mercy bond points to the first outpost night"),
        Game.hud(0).notice.find("after night 4")!=std::string::npos);
    Game.wayline=true;
    Game.day=1;
    Game.fox.points=1;
    Game.act(0,Watch::Action::Scout);
    TestTrue(TEXT("A third point can still be earned"),
        Game.hud(0).notice.find("point at dawn")!=std::string::npos);
    Game.day=2;
    Game.fox.points=1;
    Game.act(0,Watch::Action::Guard);
    const auto AtCap=Game.hud(0);
    TestTrue(TEXT("No fourth point promised after training at the outpost"),
        AtCap.notice.find("Pip blocks 6")!=std::string::npos && AtCap.notice.find("dawn")==std::string::npos);
    return !HasAnyErrors();
}
#endif
