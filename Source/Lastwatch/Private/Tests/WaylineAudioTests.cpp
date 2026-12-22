#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../WatchMusic.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchLineChecks
{
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::Samples;

    // Extract one production event with the director's gain, pitch, bearing
    // and propagation delay. Do not send the bed or wildlife to this reel.
    static Frame Solo(const Frame& Field,Sound Wanted)
    {
        Frame Result;
        for (int32 I=0; I<Field.count; ++I)
            if (Field.calls[I].sound==Wanted) Result.calls[Result.count++]=Field.calls[I];
        return Result;
    }

    static Samples Render(const Frame& Calls,int32 Seconds,bool bBlocks=false)
    {
        Watch::Foley::Engine Audio;
        Audio.feed(Calls);
        Samples PCM(2*Rate*Seconds);
        for (int32 I=0; I<Rate*Seconds;)
        {
            const int32 N=FMath::Min(Rate*Seconds-I,bBlocks ? 997 : Rate*Seconds);
            Audio.render(PCM.data()+2*I,N);
            if (bBlocks) Audio.feed({});
            I+=N;
        }
        return PCM;
    }

    // Fraction of the energy at a single frequency, measured on the actual
    // interleaved stream after reflections, filters and the output limiter.
    static double Note(const Samples& PCM,int32 AtMs,double Frequency)
    {
        const double K=2.*std::cos(6.283185307179586*Frequency/Rate);
        constexpr int32 Count=Rate/13;
        const int32 Start=Rate*AtMs/1000;
        double P=0,A=0,B=0;
        for (int32 I=Start; I<Start+Count; ++I)
        {
            const double S=PCM[2*I]+PCM[2*I+1];
            const double V=K*A-B+S;
            B=A; A=V;
            P+=S*S;
        }
        return 2.*(A*A+B*B-K*A*B)/(1.+P*Count);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylineAudio,"Lastwatch.Gameplay.WaylineAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchWaylineAudio::RunTest(const FString&)
{
    using Watch::Foley::Sound;
    using Watch::Foley::Director;
    using Watch::Foley::Frame;
    using Watch::Foley::Listener;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::instances;
    using WatchLineChecks::Solo;
    using WatchLineChecks::Render;
    using WatchLineChecks::Note;
    using Cue=Watch::Score::Cue;
    using Phase=Watch::Phase;

    Watch::Match World;
    World.setValley(1048u);
    World.join(0); World.join(1);
    World.day=3;
    World.phase=Phase::Won;
    World.epilogue=true;
    World.choice=3; World.relics=7;
    auto& Player=World.players[0];
    Director Here,Far;
    const Listener Beacon{2,0,0};
    FWatchMusic Music;
    const auto Score=[&](float Dt=.05f)
    {
        Music.Update(nullptr,&World,0,Dt,false,1.f,false);
        return Music.Current();
    };
    TestTrue(TEXT("Mercy's victory"),Score()==Cue::Victory);
    Here.live(0,Beacon,World,0,false);
    World.ready(1);
    World.ready(0);
    const auto Arrival=Here.live(0,Beacon,World,0,false);
    Far.live(0,Beacon,World,1,false);
    TestTrue(TEXT("A fresh valley has a quiet baseline and a new town score"),
        World.wayline && Arrival.relocate && !instances(Arrival,Sound::Recollection) &&
        !instances(Arrival,Sound::TownBell) && !instances(Arrival,Sound::OtherSide) && Score()==Cue::Village);

    constexpr auto Well=Watch::Wild::Well;
    Player.x=Well.x+1.8f; Player.y=Well.y;
    const Listener Cart{Player.x,Player.y,90};
    World.use(0);
    const auto Cargo=Solo(Here.live(.05f,Cart,World,0,false),Sound::LoadTimber);
    World.use(0);
    TestTrue(TEXT("One wagon unload for both visits. The sounds stay beside it"),
        World.wagon && Cargo.count==1 && Cargo.calls[0].pan>.7f &&
        !instances(Here.live(.09f,Cart,World,0,false),Sound::LoadTimber) &&
        !instances(Far.live(.09f,{26,0,90},World,1,false),Sound::LoadTimber));

    Frame Devices[3],Signals[3];
    constexpr Sound Parts[]{Sound::Mirror,Sound::Chimes,Sound::Windmill};
    float T=.10f;
    // Exercise the same order as the two-player test. Use the actual
    // connection, dusk, spawn timer and lane assignment for each signal.
    for (int32 Day=1; Day<=3; ++Day)
    {
        const int32 Lane=(Day+1)%3;
        World.day=Day;
        World.phase=Phase::Day;
        World.relayLane=-1;
        for (auto& Foe:World.enemies) Foe={};
        const auto At=World.map.relics[Lane];
        Player.x=At.x; Player.y=At.y-1.25f;
        const Listener Lever{Player.x,Player.y,0};
        Here.live(T,Lever,World,0,false);
        Far.live(T,Beacon,World,1,false);
        if (Day==1) TestTrue(TEXT("An unlit relay is a local discovery"),Score()==Cue::Relic);
        World.use(0);
        T+=.04f;
        auto& Device=Devices[Lane];
        Device=Solo(Here.live(T,Lever,World,0,false),Parts[Lane]);
        const auto Remote=Solo(Far.live(T,Beacon,World,1,false),Parts[Lane]);
        Director Join;
        const auto Late=Join.live(T,Lever,World,0,false);
        World.use(0);
        TestTrue(TEXT("Shared spatial signal, no replay for second use or late join"),
            World.relayLane==Lane && Device.count==1 && Remote.count==1 && Device.calls[0].pan>.52f &&
            Device.calls[0].gain>Remote.calls[0].gain && Device.calls[0].delay<Remote.calls[0].delay &&
            !instances(Late,Parts[Lane]) && !instances(Here.live(T,Lever,World,0,false),Parts[Lane]));
        if (Day==1)
        {
            TestTrue(TEXT("Relay activation holds the discovery"),Score()==Cue::Relic);
            Player.x=2; Player.y=0;
            TestTrue(TEXT("Closed relay lets the village track return"),Score(10.f)==Cue::Village);
        }
        World.ready(0); World.ready(1);
        T+=.04f;
        TestTrue(TEXT("Dusk waits for the first arrival"),
            World.phase==Phase::Night && !instances(Here.live(T,Beacon,World,0,false),Sound::GateSignal));
        int32 Count=0;
        for (int32 I=0; I<900 && World.spawned<4; ++I)
        {
            const int32 Old=World.spawned;
            World.tick(1.f/60.f);
            T+=1.f/60.f;
            const auto Pulse=Solo(Here.live(T,Beacon,World,0,false),Sound::GateSignal);
            const bool Expected=World.spawned>Old && World.spawned<=3;
            if (Pulse.count!=int32(Expected)) { AddError(TEXT("Missing or repeated gate pulse")); return false; }
            if (!Expected) continue;
            const float Side=Pulse.calls[0].pan;
            TestTrue(TEXT("The named gate, including the silent fourth arrival"),
                (Lane==0 ? Side<-.3f : Lane==1 ? FMath::Abs(Side)<.03f : Side>.3f) &&
                !instances(Here.live(T,Beacon,World,0,false),Sound::GateSignal));
            if (Day==1 && Count<3) Signals[Count]=Pulse;
            ++Count;
        }
        TestTrue(TEXT("Only the first three arrivals energize the gate"),Count==3 && World.spawned==4);
        T+=.04f;
    }
    World.phase=Phase::Won;
    World.epilogue=true;
    const auto Answer=Solo(Here.live(T,Beacon,World,0,false),Sound::OtherSide);
    Director Joined;
    TestTrue(TEXT("The answer occurs once, even when simulation time holds still"),
        Answer.count==1 && !instances(Here.live(T,Beacon,World,0,false),Sound::OtherSide) &&
        !instances(Joined.live(T,Beacon,World,1,false),Sound::OtherSide) && Score()==Cue::Victory);
    if (HasAnyErrors()) return false;

    // Render the exact events from above. Keep fixture-only alternative
    // cargo together at the start so the three material choices can be compared.
    Samples Reel;
    const auto Append=[&](const Frame& Event,int32 Seconds)
    {
        auto PCM=Render(Event,Seconds,true);
        const Levels Measured(PCM);
        TestTrue(TEXT("Audible output with mix headroom"),Measured.peak>450 && Measured.peak<19800 &&
            Measured.rms>.001 && Measured.rms<.085);
        Reel.insert(Reel.end(),PCM.begin(),PCM.end());
        return PCM;
    };
    auto Supplies=Cargo;
    Supplies.calls[0].sound=Sound::LoadIron;
    const auto Iron=Append(Supplies,1);
    Supplies.calls[0].sound=Sound::LoadGlass;
    const auto Glass=Append(Supplies,1);
    const auto Wood=Append(Cargo,1);
    TestTrue(TEXT("Only timber has a fourth plank"),Iron!=Glass && Wood!=Glass &&
        Levels(Wood,Rate*64/100,Rate/12).rms>Levels(Iron,Rate*64/100,Rate/12).rms);
    const auto Dish=Append(Devices[0],3);
    const auto Tubes=Append(Devices[1],3);
    const auto Rotor=Append(Devices[2],3);
    TestTrue(TEXT("Split glass, two pitches on the station chimes and a spinning vane"),
        Note(Dish,277,1174.66)>.04 && Note(Tubes,171,587.33)>.11 && Note(Tubes,383,880.)>.09 &&
        Levels(Rotor,Rate*11/10,Rate/4).rms>.005 && Rotor==Render(Devices[2],3));
    constexpr double Tune[]{146.832,220.,246.942};
    for (int32 I=0; I<3; ++I)
    {
        const auto Pulse=Append(Signals[I],1);
        const double Fraction=Note(Pulse,101,Tune[I]);
        AddInfo(FString::Printf(TEXT("Gate pulse %d, %.1f Hz, tone fraction %.3f"),I+1,Tune[I],Fraction));
        TestTrue(TEXT("Signal follows D, A, B"),Fraction>.15);
    }
    const auto Resolved=Append(Answer,5);
    TestTrue(TEXT("The other shore replies B, A, D and falls quiet"),
        Note(Resolved,435,493.883)>.1 && Note(Resolved,900,440.)>.08 &&
        Note(Resolved,1560,293.665)>.085 && Levels(Resolved,Rate*9/2).rms<.0006);

    Watch::Foley::Engine Reset;
    Reset.feed(Answer);
    Samples Block(Rate*2);
    Reset.render(Block.data(),Rate/2);
    Frame Travel;
    Travel.relocate=Arrival.relocate;
    Reset.feed(Travel);
    Reset.render(Block.data(),Rate);
    TestTrue(TEXT("Travel damps the old valley and drops outstanding replies"),
        Levels(Block,Rate*3/4).rms<.0004);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    const Levels Master(Reel);
    AddInfo(FString::Printf(TEXT("Wayline.wav 20 s, peak %d, RMS %.4f. Cargo 0/1/2, mirror 3, chimes 6, rotor 9, gate 12/13/14, reply 15."),Master.peak,Master.rms));
    TestTrue(TEXT("Save the production signal reel"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Wayline.wav"))));
    return !HasAnyErrors();
}
#endif
