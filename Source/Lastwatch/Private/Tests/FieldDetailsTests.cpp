#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "FoleyScenarios.h"
#include "../../RifleAudio.h"
#include "../../WeaponAudio.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFieldDetailsTest,"Lastwatch.Gameplay.FieldDetails",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFieldDetailsTest::RunTest(const FString&)
{
    namespace Foley=Watch::Foley;
    using Foley::Sound;
    using Foley::Tests::instances;
    Watch::Match World;
    auto& Local=World.players[0];
    Local.active=true;
    Foley::Director Direction;
    auto At=[&](float T,Foley::WeatherMix Weather=Foley::WeatherMix{})
    {
        return Direction.live(T,{Local.x,Local.y,0},World,0,false,Weather);
    };
    At(0);
    int32 Bench=0,Kitchen=0;
    for (int32 I=1; I<=240; ++I)
    {
        const auto Ambient=At(I/60.f);
        Bench+=instances(Ambient,Sound::FrameWork);
        Kitchen+=instances(Ambient,Sound::Kettle);
    }
    TestTrue(TEXT("Both workshop pads audible from the beacon by day"),Bench==1 && Kitchen==1);
    Local.switching=.24f;
    TestEqual(TEXT("Sling moves on first draw"),instances(At(4.05f),Sound::Sling),1);
    TestEqual(TEXT("No repeated draw"),instances(At(4.11f),Sound::Sling),0);
    Local.switching=0;
    Local.weapon=5;
    TestEqual(TEXT("New weapon seats"),instances(At(4.22f),Sound::Latch),1);
    ++Local.shots;
    const auto Cylinder=At(4.27f);
    TestTrue(TEXT("A cylinder gives a facade return but keeps spent cases"),
             instances(Cylinder,Sound::Slap)==1 && !instances(Cylinder,Sound::Brass));
    Local.weapon=6;
    ++Local.shots;
    TestEqual(TEXT("Break action keeps spent cases"),instances(At(4.48f),Sound::Brass),0);
    Local.weapon=0;
    ++Local.shots;
    const auto Rifle=At(4.76f);
    TestTrue(TEXT("A shot cannot predict the case hitting the ground"),instances(Rifle,Sound::Brass)==0 &&
             instances(Rifle,Sound::Slap)==1 && !instances(At(4.82f),Sound::Brass));
    Local.letters=1;
    TestTrue(TEXT("Reading a new record once"),instances(At(5.f),Sound::Paper)==1 &&
             !instances(At(5.03f),Sound::Paper));
    Local.memories=8;
    TestEqual(TEXT("Receiver contact"),instances(At(5.12f),Sound::Receiver),1);
    World.map.relics[0]={20,0};
    World.map.relics[1]={Local.x,Local.y};
    World.relics=1;
    TestEqual(TEXT("Remote finds do not sound nearby"),instances(At(5.23f),Sound::Recollection),0);
    World.relics=3;
    TestEqual(TEXT("Local recovery answers the theme"),instances(At(5.38f),Sound::Recollection),1);
    // A large one-frame correction must not fabricate a landing or footfall.
    Local.x+=1.6f;
    const auto Warp=At(5.4f,{.91f,.63f});
    TestTrue(TEXT("Teleport resets gait silently"),
             !instances(Warp,Foley::surface(Local.x,Local.y,false)) &&
             !instances(Warp,Sound::Landing) && !instances(Warp,Sound::WetStep) && !instances(Warp,Sound::Strap));
    // Walk 95 cm at 4.75 m/s. Exactly one left foot plants during these
    // twelve frames. Its wet sole and buckle should start on that contact.
    int32 Contacts=0;
    bool bAligned=true;
    for (int32 I=1; I<=12; ++I)
    {
        Local.x+=.95f/12.f;
        const auto Step=At(5.4f+I/60.f,{.91f,.63f});
        const int32 Ground=instances(Step,Foley::surface(Local.x,Local.y,false));
        Contacts+=Ground;
        bAligned &= instances(Step,Sound::WetStep)==Ground && instances(Step,Sound::Strap)==Ground;
    }
    TestTrue(TEXT("Rain on the sole and a moving buckle"),Contacts==1 && bAligned);
    World.phase=Watch::Phase::Night;
    int32 Work=0;
    for (int32 I=0; I<22*4; ++I)
    {
        const auto Dark=At(5.8f+I*.25f);
        Work+=instances(Dark,Sound::FrameWork)+instances(Dark,Sound::Kettle);
    }
    TestEqual(TEXT("The workshop closes during the siege"),Work,0);
    for (uint32 I=0; I<36; ++I)
        TestTrue(TEXT("No repeated pressure trace"),WatchRifleAudio::TakeIndex(I)!=WatchRifleAudio::TakeIndex(I+1));

    // A continuous, device-free mix. Listen for the sheltered work pads,
    // wet footsteps, first-hand lore, a local volley and the passing storm.
    constexpr int32 Seconds=14, Hz=60, Frames=Foley::Rate/Hz;
    Foley::Tests::Samples Audio(Seconds*Foley::Rate*2);
    Foley::Engine Engine;
    Foley::Director Listener;
    World=Watch::Match{};
    Local.active=true;
    Local.x=5.7f;
    for (int32 I=0; I<Seconds*Hz; ++I)
    {
        const float T=I/float(Hz);
        Local.y=FMath::Clamp(7.f-T*4.65f,-7.f,7.f);
        Local.x=FMath::Clamp(5.7f-(T-5.f)*2.f,1.7f,5.7f);
        if (T>=4.45f) Local.letters=1;
        if (T>=5.5f) Local.memories=8;
        Local.aiming=T>=7.28f && T<9.58f;
        if (I==456 || I==471 || I==496) ++Local.shots;
        if (I==494 || I==509 || I==534)
            Listener.caseLand(0,{Local.x,Local.y,0},Local.x+.2f,Local.y+1.3f,-1.62f);
        Foley::WeatherMix Air;
        Air.rain=FMath::Clamp((T-5.85f)*.39f,0.f,1.f);
        Air.thunder=T>=10.f && T<11.2f ? 1.f : 0.f;
        Air.wind=.36f+.58f*Air.rain;
        Engine.feed(Listener.live(T,{Local.x,Local.y,0},World,0,false,Air));
        Engine.render(Audio.data()+I*Frames*2,Frames);
    }
    TArray<int16> Scratch;
    const int32 Onsets[]={456,471,496};
    for (int32 I=0; I<3; ++I)
    {
        const auto& PCM=WatchWeaponAudio::Take(0,0,0,0,WatchRifleAudio::TakeIndex(I),Scratch);
        const int32 Start=Onsets[I]*Frames*2;
        for (int32 J=0; J<PCM.Num(); ++J)
            Audio[Start+J]=int16(FMath::Clamp(Audio[Start+J]+PCM[J]*WatchRifleAudio::ShotLevel,-32767.f,32767.f));
    }
    const Foley::Tests::Levels Full(Audio), Storm(Audio,Foley::Rate*10,Foley::Rate*2);
    TestTrue(TEXT("Mixed scene has energy, stereo spread and headroom"),Full.peak<32767 &&
             Full.width>.06 && Full.rms>.006 && Storm.rms>.01);
    const FString Out=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Audio.data()),int32(Audio.size()*sizeof(int16)),2,Foley::Rate);
    TestTrue(TEXT("Continuous field preview"),IFileManager::Get().MakeDirectory(*Out,true) &&
             FFileHelper::SaveArrayToFile(Wave,*(Out/TEXT("WorkshopAndStorm.wav"))));
    AddInfo(FString::Printf(TEXT("WorkshopAndStorm.wav | RMS %.4f | peak %.4f"),Full.rms,Full.peak/32768.));
    return !HasAnyErrors();
}
#endif
