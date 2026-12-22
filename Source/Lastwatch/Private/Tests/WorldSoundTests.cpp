#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWorldSoundTest, "Lastwatch.Gameplay.WorldSound",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWorldSoundTest::RunTest(const FString&)
{
    namespace FieldChecks = Watch::Foley::Tests;
    TestTrue(TEXT("Ferry bell, roof and giant contact poses"),FieldChecks::performance());
    TestTrue(TEXT("Footfalls, cover, threats, dawn and weather"),FieldChecks::play());
    TestTrue(TEXT("Each spatial effect is audible and distinct"),FieldChecks::textures());
    const auto Intro = FieldChecks::render(true);
    const auto Travel = FieldChecks::render(false);
    TestTrue(TEXT("Sample stream independent of block size"),Intro==FieldChecks::render(true,true));
    TestTrue(TEXT("Dynamics, headroom and hush at the cut"),FieldChecks::balanced(Intro,Travel));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    if (!IFileManager::Get().MakeDirectory(*Folder,true)) return false;
    for (int32 I=0;I<2;++I)
    {
        const auto& Clip=I==0 ? Intro : Travel;
        const TCHAR* Name=I==0 ? TEXT("BrackenFerry.wav") : TEXT("VillageFoley.wav");
        const FieldChecks::Levels Meter(Clip);
        AddInfo(FString::Printf(TEXT("%s | RMS %.4f | peak %.4f"),Name,Meter.rms,Meter.peak/32768.));
        TArray<uint8> Wav;
        SerializeWaveFile(Wav,reinterpret_cast<const uint8*>(Clip.data()),int32(Clip.size()*sizeof(int16)),
                          2,Watch::Foley::Rate);
        TestTrue(Name,FFileHelper::SaveArrayToFile(Wav,*(Folder/Name)));
    }
    return !HasAnyErrors();
}
#endif
