#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../Creel.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchCreelEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::instances;
    namespace Fish=Watch::Creel;

    static void Bank(Watch::Player& P)
    {
        P.x=Fish::Station.x;
        P.y=9.82f;
        P.yaw=90;
    }

    // Listen only to the new stem, with the exact levels, spatialization
    // and delivery times supplied by the normal director.
    static Frame Hear(Director& Ear,const Watch::Match& World,int32 Slot)
    {
        const auto& P=World.players[Slot];
        const auto All=Ear.live(World.clock,{P.x,P.y,P.yaw},World,Slot,false);
        Frame Out;
        for (int32 I=0;I<All.count;++I)
        {
            const auto& E=All.calls[I];
            if (E.sound>=Sound::TurnSoil && E.sound<=Sound::Snare) Out.calls[Out.count++]=E;
        }
        return Out;
    }

    struct Tally
    {
        static constexpr int32 First=int32(Sound::TurnSoil);
        std::array<int32,int32(Sound::Snare)-First+1> Count{};
        int32 NibbleAt=-1,DiveAt=-1;

        bool Observe(const Frame& Events,const Watch::Match& World,int32 At,bool bBystander)
        {
            const int32 Slot=bBystander ? 0:1;
            const auto& Line=World.players[Slot].creel;
            const auto Gauge=Fish::gauge(Line,World.fishing(Slot));
            for (int32 I=0;I<Events.count;++I)
            {
                const auto& E=Events.calls[I];
                ++Count[int32(E.sound)-First];
                if (bBystander && E.sound>=Sound::LineCast && E.sound<=Sound::FishLift) return false;
                if (E.sound==Sound::FloatSet && (Gauge.reel || Gauge.progress<.125f || Gauge.progress>.19f))
                    return false;
                if (E.sound==Sound::Nibble)
                {
                    if (Gauge.reel || Gauge.bite || Gauge.dip<=0) return false;
                    NibbleAt=At;
                }
                if (E.sound==Sound::FloatDive)
                {
                    if (Gauge.reel || !Gauge.bite) return false;
                    DiveAt=At;
                }
                if (E.sound==Sound::ReelCatch && (!Gauge.reel || !Gauge.bite ||
                    (E.pan<0)!=Gauge.reverse)) return false;
                if (E.sound==Sound::HookPull && !Line.reeling()) return false;
                if (E.sound==Sound::FishLift && !Line.held()) return false;
                if (E.sound==Sound::TieBait && (World.bait!=2 || E.pan<.3f)) return false;
                if (E.sound==Sound::Snare && (E.pan<.3f || World.bait || World.phase!=Watch::Phase::Night ||
                    World.gates[1]!=120 || World.enemies[0].chill<=0)) return false;
            }
            return true;
        }

        bool Complete(int32 Nibbles) const
        {
            for (int32 I=0;I<int32(Count.size());++I)
            {
                const auto Cue=Sound(I+First);
                if (Cue>=Sound::LineCast && Cue<=Sound::FishLift && !Nibbles)
                {
                    if (Count[I]) return false;
                }
                else if (Count[I]!=(Cue==Sound::Nibble ? Nibbles:1)) return false;
            }
            return true;
        }
    };

    // Fixture positions isolate the plot, rail and gate. Every line change
    // comes from the actual interaction and clock. The client drops three
    // out of four updates, then renders the same snapshot twice.
    static bool Trip(unsigned Seed,Samples* Reel,Tally& Heard)
    {
        constexpr int32 Hz=40,Stride=4,Block=Stride*Rate/Hz;
        Watch::Match Host,Client;
        Host.setValley(Seed);
        Host.join(0); Host.join(1);
        auto& P=Host.players[1];
        auto& Q=Host.players[0];
        P.x=Q.x=2.92f;
        P.y=Q.y=2.65f;
        Director Local,Remote,Observer;
        Watch::Foley::Engine Mixer;
        Tally Near,Shared;
        for (int32 I=0;I<10*Hz;++I)
        {
            if (I==4) Host.use(0);
            if (I==8) Host.use(1);
            if (I==32) { Bank(P); Bank(Q); }
            if (I==40) Host.use(1);
            if (I>40 && P.creel.active())
            {
                const auto G=Fish::gauge(P.creel,Host.fishing(1));
                if (G.bite && std::abs(G.progress-.5f*(G.low+G.high))<.02f) Host.use(1);
            }
            if (I==280)
            {
                if (!P.creel.held() || !Host.grubs) return false;
                P.x=Q.x=8.56f;
                P.y=Q.y=0;
                P.yaw=Q.yaw=0;
            }
            if (I==281 || I==285) Host.use(0);
            if (I==292 || I==298) Host.use(1);
            if (I==308)
            {
                if (Host.bait!=2 || P.creel.code!=Fish::Spent) return false;
                Host.ready(0); Host.ready(1);
                Host.spawnTimer=20;
                Host.spawned=1;
                auto& Foe=Host.enemies[0];
                Foe.alive=true;
                Foe.x=11; Foe.y=0; Foe.lane=1;
            }
            if (I==368) Host.nightLeft=.01f;
            Host.tick(1.f/Hz);
            if (!Near.Observe(Hear(Local,Host,1),Host,I*Rate/Hz,false)) return false;
            if (I%Stride) continue;
            const auto Packet=Watch::encode(Host);
            if (!Watch::decode(Packet.data(),int32(Packet.size()),Client) ||
                Client.players[1].creel.code!=P.creel.code || Client.players[1].creel.elapsed!=0) return false;
            const Frame Events=Hear(Remote,Client,1);
            if (!Heard.Observe(Events,Client,I*Rate/Hz,false) ||
                !Shared.Observe(Hear(Observer,Client,0),Client,I*Rate/Hz,true) ||
                Hear(Remote,Client,1).count!=0) return false;
            if (Reel)
            {
                const auto Offset=Reel->size();
                Reel->resize(Offset+2*Block);
                Mixer.feed(Events);
                Mixer.render(Reel->data()+Offset,Block);
            }
        }
        const int32 Nibbles=Fish::window({Seed,1,1,true},0,false).start>2.4f ? 2:1;
        return Host.day==2 && !P.creel.code && P.creel.rank==1 && !Host.grubs &&
            Near.Complete(Nibbles) && Heard.Complete(Nibbles) && Shared.Complete(0);
    }

    static bool Quiet()
    {
        Watch::Match World;
        World.setValley(1048);
        World.join(0);
        auto& P=World.players[0];
        Bank(P);
        Director Ear,Late;
        Hear(Ear,World,0);
        World.use(0);
        if (instances(Hear(Ear,World,0),Sound::LineCast)!=1) return false;
        World.tick(.1f);
        World.use(0); // too early
        if (P.creel.active() || Hear(Ear,World,0).count) return false;
        World.use(0);
        World.tick(.8f); // miss the cast and the beginning of a nibble
        if (!P.creel.active() || Hear(Ear,World,0).count || Hear(Late,World,0).count) return false;
        World.move(0,0,-2.f);
        if (P.creel.active() || Hear(Ear,World,0).count) return false;
        Bank(P);
        World.use(0);
        if (instances(Hear(Ear,World,0),Sound::LineCast)!=1) return false;
        P.hp=0; P.down=.05f;
        for (int32 I=0;I<8;++I)
        {
            World.tick(.025f);
            if (Hear(Ear,World,0).count) return false;
        }
        if (P.hp!=100 || P.creel.active()) return false;
        // The bait was never touched. A day reset must not sound like a
        // successful snare even if the listener is right beside the gate.
        P.x=8.56f; P.y=0;
        World.gates[1]=120; World.bait=2;
        World.ready(0);
        if (Hear(Ear,World,0).count) return false;
        World.nightLeft=.01f;
        World.tick(.025f);
        return World.day==2 && !World.bait && !Hear(Ear,World,0).count;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelAudio, "Lastwatch.Gameplay.CreelAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCreelAudio::RunTest(const FString&)
{
    using namespace WatchCreelEar;
    TestTrue(TEXT("Early pull, late join, stale line, step away, respawn and unused bait remain quiet"),Quiet());
    Tally Heard,Straight;
    Samples Reel;
    if (!TestTrue(TEXT("Server and 10 Hz decoded client hear each cue once through the first gate strike"),
        Trip(1048,&Reel,Heard))) return false;
    TestTrue(TEXT("Alternate reel direction, one nibble and a nearby non-fisher"),Trip(1052,nullptr,Straight));
    const Levels Whole(Reel);
    const Levels Twitch(Reel,Heard.NibbleAt,Rate/5);
    const Levels Plunge(Reel,Heard.DiveAt,Rate/5);
    AddInfo(FString::Printf(TEXT("Creel.wav, 10 s, peak %d, RMS %.4f, nibble %.4f, dip %.4f"),
        Whole.peak,Whole.rms,Twitch.rms,Plunge.rms));
    TestTrue(TEXT("Plunge is unambiguous beside a gentle nibble with headroom left for combat"),
        Plunge.rms>2*Twitch.rms && Twitch.rms>.0003 && Whole.peak>900 && Whole.peak<18000);
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TestTrue(TEXT("Save the decoded client's soil, cast, nibble, plunge, hook, reel, lift, bait and snare"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Creel.wav"))));
    return !HasAnyErrors();
}
#endif
