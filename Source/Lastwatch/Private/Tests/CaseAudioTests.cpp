#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCaseAudioTest,"Lastwatch.Gameplay.CaseAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCaseAudioTest::RunTest(const FString&)
{
    using Watch::Foley::Rate;
    using Watch::Foley::Director;
    using Watch::Foley::Event;
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Listener;
    using Watch::Foley::Engine;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::Samples;
    Watch::Match World;
    World.seed=4; // Autumn. Paving at the beacon, compact soil outside it.
    World.players[0].active=true;
    Director Stage;
    const Listener Facing{0,0,0}, Turned{0,0,180};
    float T=0;
    Stage.live(T,Facing,World,0,false);
    auto Contacts=[&]()
    {
        T+=1.f/60.f;
        const auto All=Stage.live(T,Facing,World,0,false);
        Frame Out;
        for (int32 I=0; I<All.count; ++I)
        {
            const Event& E=All.calls[I];
            if (E.sound==Sound::Brass || E.sound==Sound::Shell || E.sound==Sound::SoftDrop)
                Out.calls[Out.count++]=E;
        }
        return Out;
    };
    auto Drop=[&](int32 Id,Listener Eye,float X=0.f,float Bounce=.30f)
    {
        Stage.caseLand(Id,Eye,X,1.3f,-1.6f,1.f,Bounce);
        return Contacts();
    };
    TestTrue(TEXT("Invalid, melee and distant cases remain silent"),
        !Drop(-1,Facing).count && !Drop(12,Facing).count && !Drop(0,Facing,19.f).count);
    Stage.caseLand(0,Facing,0,1.3f,-1.6f,0.f);
    TestEqual(TEXT("Muted landing"),Contacts().count,0);
    const Frame Rifle=Drop(0,Facing);
    TestTrue(TEXT("One contact, no duplicate on the following tick"),
        Rifle.count==1 && Rifle.calls[0].sound==Sound::Brass && !Contacts().count);
    const Frame Pistol=Drop(3,Turned), Hull=Drop(6,Facing,0.f,.21f), SMG=Drop(10,Facing);
    const Frame Next=Drop(0,Facing), Dirt=Drop(0,{4.f,0,0},4.f);
    const Frame Far=Drop(0,{-5.f,0,0});
    TestTrue(TEXT("Different case sizes and an empty plastic shell"),
        Pistol.calls[0].pitch>Rifle.calls[0].pitch && SMG.calls[0].gain<Rifle.calls[0].gain &&
        Hull.calls[0].sound==Sound::Shell && Dirt.calls[0].sound==Sound::SoftDrop);
    TestTrue(TEXT("Direction follows the head, distance delays and attenuates the contact"),
        Rifle.calls[0].pan>.5f && Pistol.calls[0].pan<-.5f && Far.calls[0].gain<Rifle.calls[0].gain &&
        Far.calls[0].delay>Rifle.calls[0].delay && Rifle.calls[0].delay>.005f && Rifle.calls[0].delay<.007f);
    auto Render=[](const Frame& F)
    {
        Engine Mixer;
        Mixer.feed(F);
        Samples PCM(Rate); // Half a second, stereo.
        Mixer.render(PCM.data(),Rate/2);
        return PCM;
    };
    const auto Right=Render(Rifle), Left=Render(Pistol), Plastic=Render(Hull), Muted=Render(Dirt);
    const Levels Reference(Right);
    auto Ear=[](const Samples& PCM,int32 Channel)
    {
        double Energy=0;
        for (int32 I=Channel; I<Rate/15; I+=2) Energy+=double(PCM[I])*PCM[I];
        return Energy;
    };
    TestTrue(TEXT("Actual stereo PCM respects the arrival delay and bearing"),
        Levels(Right,0,192).peak==0 && Levels(Right,192,600).peak>400 &&
        Ear(Right,1)>2.*Ear(Right,0) && Ear(Left,0)>2.*Ear(Left,1));
    const auto SkipPeak=[](const Samples& PCM,int32 AtMs)
    {
        return Levels(PCM,AtMs*(Rate/1000),Rate/70).peak;
    };
    const auto Jumped=Render(Drop(0,Facing,0.f,.44f));
    TestTrue(TEXT("Stone skips follow the visual flight time including a higher airborne release"),
        SkipPeak(Right,300)>100 && SkipPeak(Right,393)>50 && SkipPeak(Plastic,210)>70 &&
        SkipPeak(Jumped,300)<50 && SkipPeak(Jumped,440)>100 && Drop(0,Facing,0.f,100.f).calls[0].secondary==.75f);
    TestTrue(TEXT("Light metal skips decay while soft ground absorbs them"),
        Levels(Right,Rate*48/100).peak<100 && Reference.peak<6500 &&
        Levels(Muted).rms<Reference.rms && SkipPeak(Muted,300)<50);
    TestTrue(TEXT("Audible hull, varied taps and stable deterministic synthesis"),
        Levels(Plastic).peak>250 && Right!=Plastic && Render(Next)!=Right && Render(Rifle)==Right);
    for (int32 I=0; I<12; ++I) Stage.caseLand(6,Facing,0,1.3f,-1.6f);
    const Frame Cluster=Contacts();
    TestTrue(TEXT("Grouped ejection is bounded and shares headroom"),
        Cluster.count==6 && Cluster.calls[0].gain<Hull.calls[0].gain && Levels(Render(Cluster)).peak<12000);

    // Listen at gameplay levels. Same mix engine, no sound device required.
    Engine Reel;
    Samples Combined;
    for (const Frame* F:{&Rifle,&Pistol,&Hull,&SMG,&Dirt,&Cluster})
    {
        const auto Offset=Combined.size();
        Combined.resize(Offset+Rate);
        Reel.feed(*F);
        Reel.render(Combined.data()+Offset,Rate/2);
    }
    const FString Out=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Combined.data()),int32(Combined.size()*sizeof(int16)),2,Rate);
    TestTrue(TEXT("Local contact preview"),IFileManager::Get().MakeDirectory(*Out,true) &&
             FFileHelper::SaveArrayToFile(Wave,*(Out/TEXT("SpentCases.wav"))));
    AddInfo(FString::Printf(TEXT("SpentCases.wav | rifle peak %.4f | grouped peak %.4f"),
        Reference.peak/32768.,Levels(Combined).peak/32768.));
    return !HasAnyErrors();
}
#endif
