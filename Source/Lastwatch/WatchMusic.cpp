#include "WatchMusic.h"

#include "WatchScoreStudy.h"
#include "WatchGame.h"
#include "LandscapeRegions.h"
#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProperties.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Road.h"
#endif

#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogWatchMusic, Log, All);

namespace WatchMusicDetail
{
    using namespace Watch::Score;
    enum class Origin : uint8 { Score, Saved, Content };
    static const TCHAR* Directory(Origin From)
    {
        if (From == Origin::Saved) return TEXT("Saved/Music");
        if (From == Origin::Content) return TEXT("Content/Music");
        return TEXT("Original score");
    }
    static FString Description(Cue Scene, Origin From)
    {
        if (From == Origin::Score) return Directory(From);
        return FString(Directory(From)) / FWatchMusic::Filename(Scene);
    }

    struct Track
    {
        Wave Audio;
        std::atomic<Origin> From{Origin::Score};
#if WITH_DEV_AUTOMATION_TESTS
        uint32 FileCrc=0;
        int32 FileBytes=0;
#endif

        void Load(Cue Scene)
        {
            const TCHAR* File = FWatchMusic::Filename(Scene);
            for (Origin Type : {Origin::Saved,Origin::Content})
            {
                const FString Root = Type == Origin::Saved ? FPaths::ProjectSavedDir() : FPaths::ProjectContentDir();
                const FString Path = Root / TEXT("Music") / File;
                const int64 Bytes = IFileManager::Get().FileSize(*Path);
                if (Bytes < 0) continue;
                TArray<uint8> Data;
                if (Bytes > 0 && Bytes <= int64(Wave::MaxBytes) && FFileHelper::LoadFileToArray(Data,*Path)
                    && Audio.decode(Data.GetData(),std::size_t(Data.Num())))
                {
#if WITH_DEV_AUTOMATION_TESTS
                    if (FParse::Param(FCommandLine::Get(),TEXT("WatchScoreStudy")))
                    {
                        FileCrc=FCrc::MemCrc32(Data.GetData(),Data.Num());
                        FileBytes=Data.Num();
                    }
#endif
                    // The decoder and its backing vector stay immutable from
                    // here. The audio thread takes no mutex and does no I/O.
                    From.store(Type,std::memory_order_release);
                    return;
                }
                UE_LOG(LogWatchMusic, Warning, TEXT("Skipping unsupported music file %s/%s"),Directory(Type),File);
            }
        }
    };

    struct Library
    {
        Track Tracks[Count];
        std::atomic<bool> Loaded{false};

        // Single background job bounds peak decoding memory. Start with the
        // requested cue and the first scenes of the journey.
        void Load(Cue First)
        {
            Tracks[int32(First)].Load(First);
            constexpr Cue Order[] = {Cue::Journey,Cue::Combat,Cue::Relic,Cue::Village,Cue::Menu,
                                     Cue::Night,Cue::Dawn,Cue::Victory,Cue::Defeat};
            for (Cue Scene : Order)
                if (Scene!=First) Tracks[int32(Scene)].Load(Scene);
            Loaded.store(true,std::memory_order_release);
        }
    };
    using FBank = TSharedPtr<Library,ESPMode::ThreadSafe>;

    static FBank GetLibrary(Cue First)
    {
        // Game thread only. Concurrent controllers and seamless world travel
        // can share decoded tracks without retaining them after the last user.
        static TWeakPtr<Library,ESPMode::ThreadSafe> Existing;
        FBank Result = Existing.Pin();
        if (!Result)
        {
            Result = MakeShared<Library,ESPMode::ThreadSafe>();
            Existing = Result;
            AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Result,First]() { Result->Load(First); });
        }
        return Result;
    }

    static Situation Observe(const Watch::Match* MatchPtr, int32 Slot, bool bMenu, bool bOnRoad, float Intro)
    {
        Situation Info;
        Info.title = bMenu || !MatchPtr;
        Info.road = bOnRoad;
        Info.prologueSeconds = Intro;
        if (Info.title) return Info;
        const auto& Match = *MatchPtr;
        Info.won = Match.phase == Watch::Phase::Won;
        Info.lost = Match.phase == Watch::Phase::Lost;
        Info.night = Match.phase == Watch::Phase::Night;
        Info.epilogue = Match.epilogue;
        Info.day = Match.worldDay();
        Info.seed = Match.seed;
        if (Slot<0 || Slot>=Watch::PlayerCount || !Match.players[Slot].active) return Info;
        const auto& Player = Match.players[Slot];
        Info.shots = Player.shots;
        Info.x = Player.x;
        // The third letter tells how Ivo saved Mira. Only the reader hears
        // the memory, even when the whole party is standing at the object.
        // Shared Mercy relics stay collected. At the next outpost the
        // three relays supply the new discoveries, in party-chosen order.
        Info.discoveries = Match.fieldMask() | (Player.memories<<3) | ((Player.letters&4)<<7);
        auto Close = [&Player](float X, float Y, float Radius)
        {
            const float DX = Player.x-X, DY = Player.y-Y;
            return DX*DX+DY*DY < Radius*Radius;
        };
        if (Info.night)
        {
            // A ranged spell can land before a threat is within earshot.
            // Use the acknowledged cast animation, not the currently selected
            // school. Failed attempts and both defensive wards remain quiet.
            const bool Attacking=Player.castLock>0 && Watch::Resonance::spell(Player.lastSpell).element!=0;
            Info.danger = Player.hurt>0 || Player.hp<=0 || Attacking;
            // Nearby keepers can start a skirmish before the listener
            // fires. Use current attacks, never a remote join's old tally.
            static_assert(Situation::Slots==Watch::PlayerCount);
            for (int32 I=0; I<Watch::PlayerCount; ++I)
            {
                const auto& Other=Match.players[I];
                if (I==Slot || !Other.active || !Close(Other.x,Other.y,14.f)) continue;
                if (Other.castLock>0 && Watch::Resonance::spell(Other.lastSpell).element &&
                    Close(Other.x,Other.y,9.f)) Info.danger=true;
                if (Other.hurt>0 && Close(Other.x,Other.y,5.f)) Info.danger=true;
                if (Other.melee())
                {
                    // A tool swing alone can be gathering work.
                    if (Other.hit>0 && Other.impact==2 && Close(Other.x,Other.y,4.f)) Info.danger=true;
                    continue;
                }
                if (!Close(Other.x,Other.y,.45f*Other.gear().noise)) continue;
                Info.nearby|=1u<<I;
                Info.shotsHeard[I]=Other.shots;
                if (Other.cooldown>0 && Other.shots>0) Info.danger=true;
            }
            for (const auto& Foe : Match.enemies)
                if (Foe.alive && (Close(Foe.x,Foe.y,8.5f) || Foe.x*Foe.x+Foe.y*Foe.y<25.f))
                {
                    Info.danger = true;
                    break;
                }
        }
        else if (Match.seed && !Info.road && (!Match.wayline || Match.mustLight()))
        {
            // Match the interaction radius. Music must not reveal hidden
            // discoveries across the valley before the player reaches them.
            for (int32 I=0; I<3; ++I)
                if (!(Match.fieldMask()&(1<<I)) && Close(Match.map.relics[I].x,Match.map.relics[I].y,2.45f))
                    Info.closeRelic = true;
        }
        return Info;
    }
}

struct FWatchScoreStream
{
    using Cue = Watch::Score::Cue;

    explicit FWatchScoreStream(Cue First) : Bank(WatchMusicDetail::GetLibrary(First)), Wanted(First) {}

    WatchMusicDetail::FBank Bank;
    std::atomic<Cue> Wanted;
    std::atomic<float> Gain{0.f};
    std::atomic<int32> Region{0};
    Watch::Score::Renderer Renderer;
    int16 Scratch[2048]{};

    void Publish(Cue Scene,float MusicVolume01,const Watch::Match* MatchPtr)
    {
        Region.store(MatchPtr ? int32(Watch::Regions::biome(MatchPtr->seed)) : 0,std::memory_order_relaxed);
        Gain.store(FMath::Clamp(MusicVolume01,0.f,1.f)*.57f,std::memory_order_relaxed);
        Wanted.store(Scene,std::memory_order_release);
    }

    // The device callback and the silent development meter both consume
    // the same stereo blocks, through two separate sinks.
    template<class Consumer>
    void Render(int32 Samples, Consumer&& Sink)
    {
        const Cue Scene = Wanted.load(std::memory_order_acquire);
        const auto& Track = Bank->Tracks[int32(Scene)];
        const auto From = Track.From.load(std::memory_order_acquire);
        Renderer.select(Scene,From == WatchMusicDetail::Origin::Score ? nullptr : &Track.Audio);
        Renderer.region(Region.load(std::memory_order_relaxed));
        Renderer.volume(Gain.load(std::memory_order_relaxed));
        while (Samples>0)
        {
            const int32 Frames = FMath::Min(1024,(Samples+1)/2);
            Renderer.render(Scratch,Frames);
            Sink(Scratch,Frames*2);
            Samples -= Frames*2;
        }
    }

    void Supply(USoundWaveProcedural* Wave, int32 Samples)
    {
        Render(Samples,[Wave](const int16* PCM,int32 Count)
        {
            Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM),Count*int32(sizeof(int16)));
        });
    }
};

const TCHAR* FWatchMusic::Label(Cue Scene)
{
    constexpr const TCHAR* Names[] = {
        TEXT("Main menu"), TEXT("Road to town"), TEXT("Village"), TEXT("Relic"),
        TEXT("Night watch"), TEXT("Combat"), TEXT("Dawn"), TEXT("Victory"), TEXT("Defeat")
    };
    static_assert(UE_ARRAY_COUNT(Names)==Watch::Score::Count);
    return int32(Scene)>=0 && Scene<Cue::Count ? Names[int32(Scene)] : TEXT("Music");
}

const TCHAR* FWatchMusic::Filename(Cue Scene)
{
    constexpr const TCHAR* Files[] = {
        TEXT("Menu.wav"), TEXT("Journey.wav"), TEXT("Village.wav"), TEXT("Relic.wav"),
        TEXT("Night.wav"), TEXT("Combat.wav"), TEXT("Dawn.wav"), TEXT("Victory.wav"), TEXT("Defeat.wav")
    };
    static_assert(UE_ARRAY_COUNT(Files)==Watch::Score::Count);
    return int32(Scene)>=0 && Scene<Cue::Count ? Files[int32(Scene)] : TEXT("");
}

const TCHAR* FWatchMusic::Source() const
{
    const auto From = Stream ? Stream->Bank->Tracks[int32(Current())].From.load(std::memory_order_acquire)
                             : WatchMusicDetail::Origin::Score;
    return WatchMusicDetail::Directory(From);
}

FString FWatchMusic::SourceFile() const
{
    const auto From = Stream ? Stream->Bank->Tracks[int32(Current())].From.load(std::memory_order_acquire)
                             : WatchMusicDetail::Origin::Score;
    return WatchMusicDetail::Description(Current(),From);
}


void FWatchMusic::Update(AActor* Owner, const Watch::Match* MatchPtr, int32 Slot, float DeltaSeconds,
                         bool bTitleMenu, float MusicVolume01, bool bOnRoad, float PrologueSeconds)
{
    const auto Situation = WatchMusicDetail::Observe(MatchPtr,Slot,bTitleMenu,bOnRoad,PrologueSeconds);
    const Cue Scene = Director.update(Situation,DeltaSeconds);
    if (!Owner || !Owner->GetWorld() || !Owner->GetWorld()->AllowAudioPlayback() || !FApp::CanEverRenderAudio()) return;
    auto* Component = Voice.Get();
    if (!Component)
    {
        Stream = MakeShared<FWatchScoreStream,ESPMode::ThreadSafe>(Scene);
        Stream->Publish(Scene,MusicVolume01,MatchPtr);
        Component = NewObject<UAudioComponent>(Owner);
        Component->SetupAttachment(Owner->GetRootComponent());
        Component->SetAutoActivate(false);
        Component->bStopWhenOwnerDestroyed = true;
        Component->bAllowSpatialization = false;
        Component->bAutoDestroy = false;
        Component->bIsUISound = true;
        Component->bIsMusic = true;
        Component->bReverb = false;
        Component->RegisterComponent();
        Voice = Component;

        auto* Sound = NewObject<USoundWaveProcedural>(Component);
        Sound->NumChannels = Watch::Score::Channels;
#if UE_VERSION_OLDER_THAN(5, 6, 0)
        Sound->SetSampleRate(Watch::Score::Rate);
#else
        Sound->SetSampleRate(Watch::Score::Rate,false);
#endif
        Sound->SoundGroup = SOUNDGROUP_Music;
        Sound->Duration = INDEFINITELY_LOOPING_DURATION;
        Sound->bLooping = true;
        Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
        Sound->OnSoundWaveProceduralUnderflow.BindLambda(
            [Shared=Stream](USoundWaveProcedural* Wave,int32 Needed){ Shared->Supply(Wave,Needed); });
        Component->SetSound(Sound);
        Component->Play();
        Retry = 1.f;
    }
    else
    {
        Stream->Publish(Scene,MusicVolume01,MatchPtr);
        Retry -= DeltaSeconds;
        if (Retry<=0)
        {
            if (!Component->IsPlaying()) Component->Play();
            Retry = 1.f;
        }
    }
    const auto From = Stream->Bank->Tracks[int32(Scene)].From.load(std::memory_order_acquire);
    const int32 Key = int32(Scene) + int32(From)*Watch::Score::Count;
    if (Key!=LastLog)
    {
        UE_LOG(LogWatchMusic,Display,TEXT("Playing %s (%s)"),Label(Scene),*WatchMusicDetail::Description(Scene,From));
        LastLog = Key;
    }
}

bool FWatchMusic::Probe(Cue Scene, FString& Report)
{
    if (int32(Scene)<0 || Scene>=Cue::Count) { Report = TEXT("Unknown cue"); return false; }
    WatchMusicDetail::Track Track;
    Track.Load(Scene);
    const auto From = Track.From.load(std::memory_order_acquire);
    const bool bGenerated = From == WatchMusicDetail::Origin::Score;
    Watch::Score::Renderer Player;
    Player.select(Scene,bGenerated ? nullptr : &Track.Audio);
    int16 PCM[2048]{};
    double Power = 0;
    int32 Peak = 0;
    constexpr int32 Frames = 4*Watch::Score::Rate;
    for (int32 Offset=0; Offset<Frames; Offset+=1024)
    {
        const int32 Block = FMath::Min(Frames-Offset,1024);
        Player.render(PCM,Block);
        for (int32 I=0; I<Block*2; ++I)
        {
            Power += double(PCM[I])*PCM[I];
            Peak = FMath::Max(Peak,FMath::Abs(int32(PCM[I])));
        }
    }
    const double Rms = FMath::Sqrt(Power/(Frames*2))/32768.;
    Report = FString::Printf(TEXT("%s | %s | RMS %.4f | peak %.4f | entry x%.3f"),
        Label(Scene), *WatchMusicDetail::Description(Scene,From), Rms, Peak/32768.,Track.Audio.entryAt(Track.Audio.first));
    return Rms>.0001 && Peak<28000;
}

#include "WatchScoreStudy.inl"
