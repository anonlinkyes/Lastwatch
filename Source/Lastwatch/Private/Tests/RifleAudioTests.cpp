#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../RifleAudio.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchAudioChecks
{
    using namespace WatchRifleAudio;

    struct FWindow
    {
        double L = 0, R = 0, Side = 0, Delta = 0;
        int32 Frames = 0, Peak = 0;
        double Power() const { return (L + R) / FMath::Max(Frames, 1); }
        // First difference weights the high end independently of volume.
        double Brightness() const { return Delta / FMath::Max(1.0, L + R); }
    };

    static FWindow Measure(const TArray<int16>& PCM, int32 StartMS, int32 EndMS)
    {
        FWindow W;
        const int32 Stop = FMath::Min(EndMS * (Rate / 1000), PCM.Num() / 2);
        for (int32 I = StartMS * (Rate / 1000); I < Stop; ++I)
        {
            const int32 J = I * 2;
            const double L = PCM[J], R = PCM[J + 1];
            W.L += L * L;
            W.R += R * R;
            W.Side += FMath::Square(L - R);
            if (I > 0) W.Delta += FMath::Square(L - PCM[J - 2]) + FMath::Square(R - PCM[J - 1]);
            W.Peak = FMath::Max3(W.Peak, FMath::Abs(int32(PCM[J])), FMath::Abs(int32(PCM[J + 1])));
            ++W.Frames;
        }
        return W;
    }

    static bool WriteTake(const FString& Folder, const FString& Filename, TArray<int16> PCM, float Gain)
    {
        for (int16& Sample : PCM) Sample = int16(Sample * Gain);
        TArray<uint8> Wav;
        const int32 Length = PCM.Num() * int32(sizeof(int16));
        SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), Length, Channels, Rate);
        return Wav.Num() == Length + 44 && Wav[22] == 2 && Wav[34] == 16 &&
               FMemory::Memcmp(Wav.GetData() + 44, PCM.GetData(), Length) == 0 &&
               FFileHelper::SaveArrayToFile(Wav, *(Folder / Filename));
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRifleAudioTest, "Lastwatch.Gameplay.RifleAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRifleAudioTest::RunTest(const FString&)
{
    using namespace WatchRifleAudio;
    using namespace WatchAudioChecks;
    static_assert(Rate == 48000 && Channels == 2 && Variations >= 3);
    const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Checks/Audio"));
    if (!IFileManager::Get().MakeDirectory(*Folder, true)) return false;
    double Body[2] = {}, Bright[3] = {};
    const TCHAR* Tubes[] = {TEXT("Standard"), TEXT("Long"), TEXT("Short")};
    for (int32 C = 0; C < 2; ++C)
    {
        for (int32 B = 0; B < 3; ++B)
        {
            const FString Model = FString(C ? TEXT("762x39-") : TEXT("308Win-")) + Tubes[B];
            for (int32 V = 0; V < Variations; ++V)
            {
                const auto& PCM = Report(C, B, V);
                const FString Clip = FString::Printf(TEXT("%s take %d "), *Model, V + 1);
                const auto Attack = Measure(PCM, 0, 15), Early = Measure(PCM, 45, 180);
                const auto Late = Measure(PCM, 325, 590), End = Measure(PCM, 1180, 1690);
                TestTrue(Clip + TEXT("transient and headroom"), Attack.Peak > 16000 &&
                    Measure(PCM, 0, 1700).Peak <= 30000 && PCM.Num() == 2 * Rate * 17 / 10);
                TestTrue(Clip + TEXT("falling energy"), Attack.Power() > Early.Power() &&
                    Early.Power() > Late.Power() && Late.Power() > End.Power() && Late.Power() > 25.0);
                TestTrue(Clip + TEXT("dark stereo return"), Late.Side > .05 * (Late.L + Late.R) &&
                    Late.Brightness() < Attack.Brightness());
                for (int32 Older = 0; Older < V; ++Older)
                    TestTrue(Clip + TEXT("independent attack"), PCM.Num() >= Rate / 10 &&
                        Report(C, B, Older).Num() == PCM.Num() &&
                        FMemory::Memcmp(PCM.GetData(), Report(C, B, Older).GetData(), sizeof(int16) * Rate / 10) != 0);
                Body[C] += Measure(PCM, 12, 48).Power();
                Bright[B] += Attack.Brightness();
            }
            TestTrue(Model + TEXT(" WAV"), WriteTake(Folder, Model + TEXT(".wav"), Report(C, B, 0), ShotLevel));
        }
        for (int32 Stage = 0; Stage < 3; ++Stage)
        {
            const auto& PCM = Mechanism(C, Stage);
            TestTrue(TEXT("Audible mechanical event with headroom"), Measure(PCM, 0, 130).Peak > 5000 &&
                     Measure(PCM, 0, 250).Peak <= 30000 && PCM != Mechanism(C, (Stage + 1) % 3));
        }
    }
    TestTrue(TEXT("More sustained .308 body"), Body[0] > Body[1]);
    TestTrue(TEXT("Short barrel has a brighter attack than long"), Bright[2] > Bright[1]);
    TestTrue(TEXT("Reload thresholds only fire on crossings"), Crossings(0.f, .099f) == 0 &&
        Crossings(.099f, .10f) == 1 && Crossings(.10f, .54f) == 2 && Crossings(.54f, .75f) == 4 &&
        Crossings(.75f, 1.f) == 0 && Crossings(.95f, 0.f) == 0 && Crossings(.09f, .98f) == 7);

    TArray<int16> Take;
    FullReload(0, 1.65f, Take);
    TestTrue(TEXT("Three spaced events"), Measure(Take, 0, 160).Peak == 0 &&
        Measure(Take, 165, 295).Peak > 5000 && Measure(Take, 450, 880).Peak == 0 &&
        Measure(Take, 891, 1020).Peak > 5000 && Measure(Take, 1237, 1390).Peak > 5000);
    TestTrue(TEXT("Reload WAV"), WriteTake(Folder, TEXT("Reload.wav"), Take, ReloadLevel));

    Distant(Report(0, 0, 0), 17.15f, .85f, Take);
    const auto Right = Measure(Take, 50, 100);
    TestTrue(TEXT("Travel delay, distance loss and right-ear dominance"), Measure(Take, 0, 50).Peak == 0 &&
        Right.R > Right.L * 2.0 && Right.Peak < Measure(Report(0, 0, 0), 0, 50).Peak);
    TestTrue(TEXT("Distant WAV"), WriteTake(Folder, TEXT("DistantRight.wav"), Take, ShotLevel));
    Distant(Report(0, 0, 0), 5.f, -.85f, Take);
    const auto Left = Measure(Take, 14, 64);
    TestTrue(TEXT("Closer and left of listener"), Left.L > Left.R * 2.0 && Left.Power() > Right.Power());

    constexpr int32 Interval = 155 * (Rate / 1000) * Channels;
    Take.Reset();
    Take.SetNumZeroed(Report(0, 0, 0).Num() + 2 * Interval);
    for (int32 V = 0; V < 3; ++V)
    {
        const auto& ShotPCM = Report(0, 0, V);
        for (int32 J = 0; J < ShotPCM.Num(); ++J)
        {
            int16& Sample = Take[V * Interval + J];
            Sample = int16(FMath::Clamp(Sample + ShotPCM[J] * ShotLevel, -32767.f, 32767.f));
        }
    }
    TestTrue(TEXT("Rapid fire has headroom"), Measure(Take, 0, 2050).Peak < 32767);
    TestTrue(TEXT("Three-shot WAV"), WriteTake(Folder, TEXT("RapidFire.wav"), Take, 1.f));
    return true;
}
#endif
