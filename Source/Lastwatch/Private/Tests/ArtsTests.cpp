#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../WatchGame.h"
#include "../../WatchKeys.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArtsBookTest,"Lastwatch.Gameplay.Spellbook",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchArtsBookTest::RunTest(const FString&)
{
    namespace R=Watch::Resonance;
    Watch::Match World;
    World.join(0);
    World.begin(1048,true);
    TestFalse(TEXT("The book cannot bind before awakening"),World.learn(0,1));
    TestFalse(TEXT("No cast before awakening"),World.cast(0,0,0));
    World.players[0].lessons|=2;
    TestTrue(TEXT("Awakened, still unarmed"),World.learn(0,1) && World.cast(0,180,0));
    TestTrue(TEXT("Invalid pages have no binding"),R::atPage(-1,1)<0 && R::atPage(5,0)<0 && R::atPage(2,2)<0);
    World.begin(1048,false);
    uint32 Seen=0;
    for(int School=0;School<5;++School)
    for(int Tier=0;Tier<2;++Tier)
    {
        const int Id=R::atPage(School,Tier);
        if(!TestTrue(TEXT("Unique card with the correct symbol"),R::validSpell(Id) &&
            R::spell(Id).element==School && !(Seen&(1u<<Id)))) return false;
        Seen|=1u<<Id;
        const auto& Card=R::spell(Id);
        for(int Rank:{1,2,3,6,8})
        for(int Relics=0;Relics<=3;++Relics)
        for(int Well=0;Well<4;++Well)
        {
            Watch::Match Trial=World;
            Trial.relics=(1<<Relics)-1;
            Trial.choice=Well;
            auto& P=Trial.players[0];
            P.rank=Rank;
            const bool Available=Rank>=Card.rank && Relics>=Card.relics;
            const bool Chose=Trial.learn(0,Id);
            if(!TestTrue(TEXT("Rank and relics gate binding"),Chose==Available && P.spell==(Available ? Id : 0))) return false;
            if(!Available) continue;
            const auto Actual=P.magic.cast(Id,Rank,Relics,Well);
            if(!TestTrue(TEXT("Damage prediction includes rank, relics and well"),Actual.ok &&
                FMath::IsNearlyEqual(Actual.damage,Card.damage*R::strength(Rank,Relics,Well)) &&
                Actual.range==Card.range && P.magic.cooldown==Card.cooldown)) return false;
            P.magic={};
            if(!TestTrue(TEXT("A miss spends the stated cost, even with blood"),Trial.cast(0,0,0) &&
                P.magic.energy==100-Card.cost && P.hp==100.f-R::bloodPrice(Id) && !P.castHit &&
                P.lastSpell==Id && !Trial.cast(0,0,0) && P.magic.valid())) return false;
        }
    }
    TestEqual(TEXT("All ten spells reachable"),Seen,1023u);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArtsKeyTest,"Lastwatch.Gameplay.SpellbookMigration",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchArtsKeyTest::RunTest(const FString&)
{
    using K=EWatchKey;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks");
    IFileManager::Get().MakeDirectory(*Folder,true);
    const FString File=FPaths::CreateTempFilename(*Folder,TEXT("LWLegacy"),TEXT(".ini"));
    FConfigFile Legacy;
    Legacy.bCanSaveAllSections=true;
    Legacy.SetString(TEXT("Lastwatch.Keys"),FWatchKeys::Label(int32(K::Use)),TEXT("P"));
    Legacy.SetString(TEXT("Lastwatch.Keys"),FWatchKeys::Label(int32(K::Ready)),TEXT("Y"));
    Legacy.SetString(TEXT("Lastwatch"),TEXT("Sensitivity"),TEXT("45"));
    TestTrue(TEXT("Write isolated legacy settings"),Legacy.Write(File,false));
    FWatchKeys Keys;
    int32 Sensitivity=0,Volume=70;
    TestTrue(TEXT("Default P"),Keys[K::Arts]==EKeys::P);
    TestTrue(TEXT("Keep old P and Y, bind spellbook to free U"),Keys.Load(File,Sensitivity,Volume) &&
        Keys[K::Use]==EKeys::P && Keys[K::Ready]==EKeys::Y && Keys[K::Arts]==EKeys::U && Sensitivity==45);
    TestTrue(TEXT("Collision swaps the two functions"),Keys.Rebind(int32(K::Arts),EKeys::P) &&
        Keys[K::Use]==EKeys::U && Keys[K::Arts]==EKeys::P);
    FWatchKeys Reloaded;
    TestTrue(TEXT("New profile round trip"),Keys.Save(File,Sensitivity,Volume) && Reloaded.Load(File,Sensitivity,Volume)
        && Reloaded[K::Use]==EKeys::U && Reloaded[K::Arts]==EKeys::P && Reloaded[K::Ready]==EKeys::Y);
    IFileManager::Get().Delete(*File);
    return true;
}

#endif
