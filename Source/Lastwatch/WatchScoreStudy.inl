// Included by WatchMusic.cpp so the study uses the production stream and
// library directly. No second wave decoder, acoustic model, or device.
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchPacket.h"

struct FWatchScoreStudySession
{
    using Cue=Watch::Score::Cue;
    enum class Place { Menu, Film, Road, Town, Relic, Watch, Shoot, Rest, Protect, Dawn, Victory, Defeat };
    struct Scene
    {
        Place Location;
        Cue Expected;
        int32 Ticks;
        int32 Biome;
        int32 IntroTick;
    };
    static constexpr int32 Hz=30;
    static constexpr int32 Frames=Watch::Score::Rate/Hz;
    static constexpr Scene Sequence[]={
        {Place::Menu,Cue::Menu,90,0,-1},
        {Place::Film,Cue::Journey,180,0,0},
        {Place::Film,Cue::Combat,540,0,180},
        {Place::Film,Cue::Relic,105,0,720},
        {Place::Film,Cue::Journey,15,0,825},
        {Place::Road,Cue::Journey,90,0,-1}, {Place::Town,Cue::Village,90,0,-1},
        {Place::Road,Cue::Journey,90,1,-1}, {Place::Town,Cue::Village,90,1,-1},
        {Place::Road,Cue::Journey,90,2,-1}, {Place::Town,Cue::Village,90,2,-1},
        {Place::Road,Cue::Journey,90,3,-1}, {Place::Town,Cue::Village,90,3,-1},
        {Place::Relic,Cue::Relic,90,3,-1},
        {Place::Watch,Cue::Night,90,3,-1},
        // The preceding watch sees a teammate's old tally. Local fire
        // now holds combat for 5.75 seconds before the next quiet scene.
        {Place::Shoot,Cue::Combat,173,3,-1},
        {Place::Rest,Cue::Night,90,3,-1},
        {Place::Protect,Cue::Combat,90,3,-1},
        {Place::Dawn,Cue::Dawn,330,3,-1},
        {Place::Victory,Cue::Victory,90,3,-1},
        {Place::Defeat,Cue::Defeat,90,3,-1}
    };

    TWeakObjectPtr<AActor> Controller;
    double Started=FPlatformTime::Seconds();
    Watch::Match Match;
    FWatchMusic Music;
    FWatchScoreStream Stream{Cue::Menu},Twin{Cue::Menu};
    Watch::Match Client;
    int16 Reference[2*Frames]{};
    int32 Prior[2]{},WorstDelta=0,Differences=0,Compared=0,EntryMask=0;
    int32 Extra=0,Packets=0,Handoff=-1,Return=-1,BeforeMute=0;
    bool bChecked=false,bMuted=false,bRestored=false;
    int32 Index=0,Tick=0,Total=0,Fades=0,ChangeAt=-1,Seen=0,Files=0,InPak=0;
    int32 Peak=0,ScenePeak=0,Samples=0;
    Cue Previous=Cue::Count;
    float PreviousBlend=1,ExpectedFade=0;
    double Energy=0;

    explicit FWatchScoreStudySession(AActor* Owner) : Controller(Owner)
    {
        Match.join(0);
        Match.join(1);
    }

    int32 Fail(const TCHAR* Detail) const
    {
        UE_LOG(LogWatchMusic,Error,TEXT("LASTWATCH SCORE FAIL reason=%s scene=%d tick=%d elapsed=%.3f"),
               Detail,Index,Tick,Total/double(Hz));
        return -1;
    }

    static bool Master(Cue Song)
    {
        return Song==Cue::Journey || Song==Cue::Village || Song==Cue::Relic || Song==Cue::Combat;
    }

    bool VerifySources()
    {
        const bool bCooked=FPlatformProperties::RequiresCookedData();
        IPlatformFile* Pak=FPlatformFileManager::Get().FindPlatformFile(TEXT("PakFile"));
        TSet<uint32> Identifiers;
        for (int32 I=0; I<Watch::Score::Count; ++I)
        {
            const Cue Song=Cue(I);
            const auto& Track=Stream.Bank->Tracks[I];
            const auto From=Track.From.load(std::memory_order_acquire);
            if (!Master(Song))
            {
                if (From!=WatchMusicDetail::Origin::Score) return false;
                continue;
            }
            const TCHAR* Name=FWatchMusic::Filename(Song);
            const FString Path=FPaths::ProjectContentDir()/TEXT("Music")/Name;
            // UE's PakFile layer checks FindFileInPakFiles before returning
            // "Pak: <mounted archive>/<entry>". A loose fallback cannot pass
            // this assertion just because a different archive is mounted.
            const FString Resolved=Pak ? Pak->ConvertToAbsolutePathForExternalAppForRead(*Path) : FString{};
            const bool bEntry=Resolved.StartsWith(TEXT("Pak: ")) && Resolved.EndsWith(Name);
            const float Seconds=(Track.Audio.end-Track.Audio.first)/float(Watch::Score::Rate);
            UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE SOURCE title=\"%s\" file=%s source=\"%s\" bytes=%d crc=%08X activeSeconds=%.2f cooked=%d inPak=%d archive=\"%s\""),
                FWatchMusic::Label(Song),Name,*WatchMusicDetail::Description(Song,From),Track.FileBytes,
                Track.FileCrc,Seconds,int32(bCooked),int32(bEntry),bEntry ? *Resolved : TEXT("loose"));
            if (From!=WatchMusicDetail::Origin::Content || (bCooked && !bEntry) ||
                Track.FileBytes<=44 || Seconds<4.f || Track.Audio.splice<=0 || Identifiers.Contains(Track.FileCrc))
                return false;
            Identifiers.Add(Track.FileCrc);
            ++Files;
            InPak+=int32(bEntry);
        }
        return Files==4;
    }

    // The test owns this fixture. The live world, player position, user
    // settings and real audio component remain untouched.
    void Enter(const Scene& Step)
    {
        Match.setValley(1048u+Step.Biome);
        auto& Player=Match.players[0];
        Player.x=1.7f;
        Player.y=0.f;
        Player.quest=3;
        auto& Enemy=Match.enemies[0];
        Enemy.alive=false;
        Match.phase=Watch::Phase::Day;
        switch (Step.Location)
        {
            case Place::Road:
                Player.quest=1; Player.x=Watch::Road::Start; Player.y=Watch::Road::center(Player.x);
                break;
            case Place::Relic:
                Player.x=Match.map.relics[0].x; Player.y=Match.map.relics[0].y;
                break;
            case Place::Watch:
            case Place::Shoot:
            case Place::Rest:
            case Place::Protect:
                Match.phase=Watch::Phase::Night;
                Enemy.alive=true;
                Enemy.x=30.f; Enemy.y=0;
                if (Step.Location==Place::Watch) ++Match.players[1].shots;
                if (Step.Location==Place::Shoot) ++Player.shots;
                if (Step.Location==Place::Protect) { Player.x=18.f; Enemy.x=3.5f; }
                break;
            case Place::Dawn: Match.day=2; break;
            case Place::Victory: Match.phase=Watch::Phase::Won; break;
            case Place::Defeat: Match.phase=Watch::Phase::Lost; break;
            default: break;
        }
    }

    // Compare the production stream against the same score consumed with
    // different callback boundaries. Both share immutable source data only.
    template<class Meter>
    bool Block(Cue Active,float Gain,const Watch::Match& World,Meter&& Read)
    {
        Stream.Publish(Active,Gain,&World);
        Twin.Publish(Active,Gain,&World);
        int32 Count=0;
        Stream.Render(Frames*2,[&](const int16* Data,int32 N)
        {
            Read(Data,N);
            FMemory::Memcpy(Reference+Count,Data,N*sizeof(int16));
            Count+=N;
        });
        if(Count!=Frames*2) return false;
        Count=0;
        for(int32 Length:{211,607,71,711})
        {
            Twin.Render(Length*2,[&](const int16* Data,int32 N)
            {
                for(int32 I=0;I<N;++I)
                {
                    const int32 Value=Data[I];
                    const int32 Channel=I&1;
                    WorstDelta=FMath::Max(WorstDelta,FMath::Abs(Value-Prior[Channel]));
                    Prior[Channel]=Value;
                    if(Reference[Count++]!=Value) ++Differences;
                }
            });
        }
        Compared+=Count;
        return Count==2*Frames && !Differences && WorstDelta<18022;
    }

    int32 Team(AActor* Owner)
    {
        constexpr int32 Shot=90,Rest=Shot+173,Attack=Rest+90,Dawn=Attack+90;
        constexpr int32 Finish=Dawn+14*Hz;
        const int32 T=Extra;
        const int32 Morning=T-Dawn;
        bool Changed=true;
        auto& Peer=Match.players[1];
        const auto Step=[&](int32 N)
        {
            for(int32 I=0;I<N;++I) Match.tick(1.f/60.f);
        };
        // These two keepers exist only in this memory-owned fixture.
        // The score hears the decoded peer, never the source of the action.
        if(T==0)
        {
            Match=Watch::Match{};
            Match.setValley(1048);
            Match.join(0); Match.join(1);
            Match.ready(0); Match.ready(1);
            Peer.x=26.f;
            if(!Match.fire(1,0,12)) return Fail(TEXT("far-shot"));
        }
        else if(T==20)
        {
            Step(15);
            Peer.x=1.7f;
        }
        else if(T==43)
        {
            if(!Match.cast(1,0,0) || Peer.lastSpell) return Fail(TEXT("ward"));
        }
        else if(T==Shot)
        {
            Step(43);
            if(!Match.fire(1,0,12)) return Fail(TEXT("near-shot"));
            Step(15);
            if(Peer.cooldown>0 || Peer.shots!=2) return Fail(TEXT("snapshot-gap"));
        }
        else if(T==Attack)
        {
            Step(265);
            Match.act(1,Watch::Action::NextSpell);
            if(!Match.cast(1,0,0) || !Peer.lastSpell) return Fail(TEXT("peer-magic"));
        }
        else if(Morning==0)
        {
            Match=Watch::Match{};
            Match.setValley(1048);
            Match.join(0); Match.join(1);
            Match.day=2;
        }
        else if(Morning==15)
        {
            Peer.x=Match.map.relics[0].x;
            Peer.y=Match.map.relics[0].y;
            Match.use(1);
            if(Match.fieldMask()!=1) return Fail(TEXT("peer-relic"));
        }
        else Changed=false;
        if(Changed)
        {
            const auto Bytes=Watch::encode(Match);
            if(Bytes.empty() || !Watch::decode(Bytes.data(),int(Bytes.size()),Client))
                return Fail(TEXT("team-packet"));
            ++Packets;
        }

        // Mute while the combat master is playing. Its transport and
        // the same crossfade must keep advancing with the fader closed.
        const bool Muting=T>=Shot+55 && T<Shot+91;
        const float Gain=Muting ? 0.f : .64f;
        Music.Update(Owner,&Client,0,1.f/Hz,false,Gain);
        const Cue Active=Music.Current();
        if(Morning<0)
        {
            const bool Fighting=(T>=Shot && T<Rest) || T>=Attack;
            if(Active!=(Fighting ? Cue::Combat : Cue::Night)) return Fail(TEXT("peer-priority"));
        }
        else
        {
            if(Active==Cue::Relic && Handoff<0) Handoff=Morning;
            if(Active==Cue::Village && Return<0) Return=Morning;
            if(Active!=(Return>=0 ? Cue::Village : Handoff>=0 ? Cue::Relic:Cue::Dawn))
                return Fail(TEXT("dawn-priority"));
        }
        int32 Level=0;
        if(!Block(Active,Gain,Client,[&](const int16* Data,int32 N)
        {
            for(int32 I=0;I<N;++I) Level=FMath::Max(Level,FMath::Abs(int32(Data[I])));
        })) return Fail(TEXT("peer-pcm"));
        const auto Deck=Stream.Renderer.playback();
        if(Deck.cue!=Active || Deck.recorded!=Master(Active) || Level>=28000)
            return Fail(TEXT("peer-deck"));
        if(T==Shot+55) BeforeMute=Deck.cursor;
        if(T==Shot+88 && (Level>1 || Deck.gain>.0001f || Deck.cursor<=BeforeMute))
            return Fail(TEXT("recorded-mute"));
        if(T==Shot+132 && (Level<20 || FMath::Abs(Deck.gain-Gain*.57f)>.001f))
            return Fail(TEXT("recorded-restore"));
        if(++Extra<Finish) return 0;
        constexpr int32 Recordings=(1<<int32(Cue::Journey))|(1<<int32(Cue::Village))|
                                   (1<<int32(Cue::Relic))|(1<<int32(Cue::Combat));
        if(Packets!=7 || FMath::Abs(Handoff-3*Hz)>1 || FMath::Abs(Return-Handoff-8*Hz)>1 ||
            Compared!=(Total+Extra)*Frames*2 || EntryMask!=Recordings)
            return Fail(TEXT("team-coverage"));
        UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE TEAM packets=%d farQuiet=1 wardQuiet=1 gapShot=1 attack=1 dawn=%.3f discovery=%.3f recordedMute=1 resumed=1"),
            Packets,Handoff/double(Hz),(Return-Handoff)/double(Hz));
        UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE CONTINUITY samples=%d stereoRate=%d differences=%d maxStep=%.5f recordings=4"),
            Compared,Watch::Score::Rate,Differences,WorstDelta/32768.);
        UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE PASS scenes=%d cues=%d files=%d inPak=%d fades=%d seconds=%.3f peak=%.4f muted=1 restored=1 local=1 consumer=1 device=0"),
            Index,Watch::Score::Count,Files,InPak,Fades,Total/double(Hz),Peak/32768.);
        return 1;
    }

    int32 Sample(AActor* Owner)
    {
        const Scene& Step=Sequence[Index];
        if (!Tick) Enter(Step);
        const bool bDawn=Step.Location==Place::Dawn;
        const bool bMute=bDawn && Tick>=210 && Tick<246;
        const float Gain=bMute ? 0.f : bDawn && Tick>=246 ? .36f : .81f;
        const float Intro=Step.IntroTick<0 ? -1.f : float(Step.IntroTick+Tick)/Hz;
        Music.Update(Owner,&Match,0,1.f/Hz,Step.Location==Place::Menu,Gain,Match.players[0].onRoad(),Intro);
        const Cue Active=Music.Current();
        if (Active!=Step.Expected) return Fail(TEXT("selection"));
        int32 FramePeak=0;
        if(!Block(Active,Gain,Match,[&](const int16* Data,int32 Count)
        {
            Samples+=Count;
            for (int32 I=0; I<Count; ++I)
            {
                const int32 Value=Data[I];
                Energy+=double(Value)*Value;
                FramePeak=FMath::Max(FramePeak,FMath::Abs(Value));
            }
        })) return Fail(TEXT("pcm-continuity"));
        const auto Mix=Stream.Renderer.playback();
        if (Mix.cue!=Active || Mix.recorded!=Master(Active)) return Fail(TEXT("wrong-deck"));
        if (Mix.recorded)
        {
            const auto& Wave=Stream.Bank->Tracks[int32(Active)].Audio;
            if (Mix.cursor<Wave.first || Mix.cursor>=Wave.end) return Fail(TEXT("wave-cursor"));
            if(Active!=Previous)
            {
                const float Trim=Wave.entryAt(Mix.cursor-Frames);
                if(Wave.entry.empty() || !FMath::IsFinite(Trim) || Trim<.90f || Trim>1.30f)
                    return Fail(TEXT("entry-trim"));
                EntryMask|=1<<int32(Active);
                UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE ENTRY title=\"%s\" frame=%d trim=%.4f"),
                    FWatchMusic::Label(Active),Mix.cursor-Frames,Trim);
            }
        }
        if (FramePeak>=28000) return Fail(TEXT("peak"));
        Peak=FMath::Max(Peak,FramePeak);
        ScenePeak=FMath::Max(ScenePeak,FramePeak);
        if (Active!=Previous)
        {
            if (PreviousBlend!=1.f) return Fail(TEXT("unfinished-transition"));
            ChangeAt=Total;
            ExpectedFade=Previous==Cue::Count ? .055f :
                Active==Cue::Combat || Active==Cue::Defeat ? .71f :
                Active==Cue::Relic || Active==Cue::Dawn ? 1.24f : 1.93f;
            PreviousBlend=0;
            Previous=Active;
        }
        if (ChangeAt>=0)
        {
            const float Elapsed=(Total-ChangeAt+1)/float(Hz);
            if (!FMath::IsFinite(Mix.blend) || Mix.blend<=PreviousBlend ||
                FMath::Abs(Mix.blend-FMath::Min(1.f,Elapsed/ExpectedFade))>.024f)
                return Fail(TEXT("fade-envelope"));
            if (Mix.blend==1.f)
            {
                if (FMath::Abs(ExpectedFade-Elapsed)>.041f) return Fail(TEXT("fade-duration"));
                UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE FADE at=%.3f title=\"%s\" nominal=%.3f measured=%.3f"),
                    ChangeAt/double(Hz),FWatchMusic::Label(Active),ExpectedFade,Elapsed);
                ++Fades;
                ChangeAt=-1;
            }
        }
        PreviousBlend=Mix.blend;
        if (bDawn && Tick==241)
        {
            if (FramePeak>1 || Mix.gain>.0001f) return Fail(TEXT("mute"));
            bMuted=true;
        }
        if (bDawn && Tick==298)
        {
            if (FMath::Abs(Mix.gain-.36f*.57f)>.001f) return Fail(TEXT("gain-restore"));
            bRestored=true;
        }

        ++Total;
        if (++Tick<Step.Ticks) return 0;
        const double Rms=FMath::Sqrt(Energy/(double(Tick)*Frames*2))/32768.;
        const FString Region=UTF8_TO_TCHAR(Watch::Regions::name(Watch::Regions::biome(Match.seed)));
        UE_LOG(LogWatchMusic,Display,TEXT("LASTWATCH SCORE SCENE n=%d title=\"%s\" biome=\"%s\" story=%.3f road=%d recorded=%d gain=%.4f rms=%.5f peak=%.4f"),
            Index,FWatchMusic::Label(Active),*Region,Step.IntroTick<0 ? -1. : Step.IntroTick/double(Hz),
            int32(Match.players[0].onRoad()),int32(Mix.recorded),Mix.gain,Rms,ScenePeak/32768.);
        if (Rms<.0001 || Rms>.25 || !FMath::IsFinite(Rms)) return Fail(TEXT("energy"));
        Seen|=1<<int32(Active);
        Energy=0; ScenePeak=0; Tick=0;
        if (++Index<int32(UE_ARRAY_COUNT(Sequence))) return 0;
        TInlineComponentArray<UAudioComponent*> Components(Owner);
        for (const auto* Audio:Components)
            if (Audio && Audio->bIsMusic) return Fail(TEXT("unexpected-device-music"));
        if (Samples!=Total*Frames*2 || !bMuted || !bRestored || Fades!=Index-1 || Seen!=(1<<Watch::Score::Count)-1)
            return Fail(TEXT("coverage"));
        return 0;
    }

    int32 Run(AActor* Owner)
    {
        if (!Controller.IsValid() || Controller.Get()!=Owner) return Fail(TEXT("owner-changed"));
        if (!bChecked)
        {
            if (FPlatformTime::Seconds()-Started>60.) return Fail(TEXT("load-timeout"));
            if (!Stream.Bank->Loaded.load(std::memory_order_acquire)) return 0;
            if (!VerifySources()) return Fail(TEXT("missing-or-overridden-master"));
            bChecked=true;
        }
        // Fixed two seconds of score per call. GPU throughput, load stalls
        // and frame pacing cannot move a prologue cue relative to its shot.
        for (int32 I=0; I<2*Hz; ++I)
        {
            const int32 State=Index<int32(UE_ARRAY_COUNT(Sequence)) ? Sample(Owner):Team(Owner);
            if (State) return State;
        }
        return 0;
    }
};
#endif

int32 FWatchScoreStudy::Update(AActor* Owner)
{
#if WITH_DEV_AUTOMATION_TESTS
    if (Result) return Result;
    const TCHAR* Args=FCommandLine::Get();
    auto* Player=Cast<APlayerController>(Owner);
    if (!FApp::IsUnattended() || !FParse::Param(Args,TEXT("WatchScoreStudy")) ||
        !FParse::Param(Args,TEXT("NoSteam")) || !FParse::Param(Args,TEXT("RenderOffScreen")) ||
        !FParse::Param(Args,TEXT("NoSound")) || FApp::CanEverRenderAudio() || !IsValid(Player) ||
        Player->GetNetMode()!=NM_Standalone ||
        !Player->IsLocalController() || !Player->GetLocalPlayer() || !Player->GetWorld())
    {
        UE_LOG(LogWatchMusic,Error,TEXT("LASTWATCH SCORE FAIL reason=requires-unattended-silent-local-controller"));
        Result=-1;
    }
    else
    {
        if (!Session) Session=MakeShared<FWatchScoreStudySession>(Owner);
        Result=Session->Run(Owner);
    }
    if (Result) Session.Reset();
    return Result;
#else
    return -1;
#endif
}
