#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../JoRhythm.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchJoEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Event;
    using Watch::Foley::Frame;
    using Watch::Foley::Rate;
    using Watch::Foley::Sound;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::Samples;
    using Score=std::array<Event,5>;
    namespace Jo=Watch::JoSong;
    namespace Rhythm=Watch::JoRhythm;

    static Frame Listen(Director& Ear,const Watch::Match& World,int32 Slot)
    {
        const auto& P=World.players[Slot];
        const Frame All=Ear.live(World.clock,{P.x,P.y,P.yaw},World,Slot,false);
        Frame Bowl;
        for (int32 I=0;I<All.count;++I)
        {
            const auto& E=All.calls[I];
            if (E.sound>=Sound::EnamelCall && E.sound<=Sound::LightTaken) Bowl.calls[Bowl.count++]=E;
        }
        return Bowl;
    }

    // Read both clues before the first visit, then press E fast enough
    // that the reply must wait. Both feeds present every snapshot twice.
    static bool Kitchen(Score& Cues)
    {
        Watch::Match Host,Client;
        Host.setValley(1048);
        Host.join(0);
        Host.join(1);
        auto& P=Host.players[1];
        auto& Q=Host.players[0];
        for (int32 Index : {Watch::Mercy::Chair,Watch::Mercy::Radio})
        {
            const auto Point=Watch::Wild::Stories[Index];
            P.x=Point.x; P.y=Point.y;
            Host.use(1);
        }
        if (!Jo::both(P.memories)) return false;
        P.x=Jo::X; P.y=-10.72f; P.yaw=0.f;
        const auto Snapshot=[&]()
        {
            const auto Packet=Watch::encode(Host);
            return Watch::decode(Packet.data(),int32(Packet.size()),Client);
        };
        Director Local,Guest,Observer;
        for (int32 I=0;I<49;++I)
        {
            if ((I>=1 && I<=4) || I==32 || I==33) Host.use(1);
            Host.tick(.1f);
            if (!Snapshot()) return false;
            const Frame A=Listen(Local,Host,1);
            const Frame B=Listen(Guest,Client,1);
            if (A.count!=B.count || Listen(Local,Host,1).count || Listen(Guest,Client,1).count ||
                Listen(Observer,Client,0).count) return false;
            const int32 Bar=I==1 ? 0:I==16 ? 1:I==32 ? 2:-1;
            if (Bar<0)
            {
                if (B.count) return false;
                continue;
            }
            const Sound Expected=Bar==0 ? Sound::EnamelCall:Bar==1 ? Sound::EnamelAnswer:Sound::EnamelRound;
            if (B.count!=1 || B.calls[0].sound!=Expected || A.calls[0].sound!=Expected ||
                B.calls[0].pan>-.5f || B.calls[0].gain<.55f) return false;
            Cues[Bar]=B.calls[0];
            Director Late;
            if (Listen(Late,Client,1).count) return false;
        }
        if (P.song!=Jo::Learned) return false;

        // A rejected cast must be quiet. At exactly the allowed shortfall
        // participant 1 lends to 0, with the other keeper on opposite sides.
        P.x=Q.x=4.f; P.y=-1.f; Q.y=1.f;
        Host.ready(0); Host.ready(1);
        if (Host.phase!=Watch::Phase::Night) return false;
        Q.magic.energy=Watch::Resonance::spell(Q.spell).cost-Jo::Light-1;
        if (Host.cast(0,0,0) || !Snapshot() || Listen(Guest,Client,1).count ||
            Listen(Observer,Client,0).count || Listen(Local,Host,1).count) return false;
        ++Q.magic.energy;
        if (!Host.cast(0,0,0) || !Snapshot()) return false;
        const auto Give=Listen(Guest,Client,1);
        const auto Take=Listen(Observer,Client,0);
        if (Give.count!=1 || Take.count!=1 || Give.calls[0].sound!=Sound::LightGiven ||
            Take.calls[0].sound!=Sound::LightTaken || Give.calls[0].pan<.45f || Take.calls[0].pan>-.45f ||
            Give.calls[0].delay<.1f || Take.calls[0].delay<.1f || Listen(Guest,Client,1).count ||
            Listen(Observer,Client,0).count) return false;
        Cues[3]=Give.calls[0]; Cues[4]=Take.calls[0];
        Host.nightLeft=.01f;
        Host.tick(.025f);
        if (Host.day!=2 || P.song!=Jo::Learned || !Snapshot() || Listen(Guest,Client,1).count ||
            Listen(Observer,Client,0).count) return false;

        // The next night a keeper can use their own helping. Neither a
        // duplicate donor cue nor a phantom helper direction is appropriate.
        Host.ready(0); Host.ready(1);
        P.magic.energy=Watch::Resonance::spell(P.spell).cost-1;
        if (!Host.cast(1,0,0) || !Snapshot()) return false;
        const auto Self=Listen(Guest,Client,1);
        return Self.count==1 && Self.calls[0].sound==Sound::LightTaken && Self.calls[0].pan==0.f &&
               !Listen(Observer,Client,0).count;
    }

    // Measure the ringing pitch after the spoon attack has subsided.
    static double PitchPower(const Samples& PCM,int32 Start,double Hz)
    {
        double A=0,B=0;
        for (int32 I=Rate/125;I<Rate/17;++I)
        {
            const double Phase=2.*UE_DOUBLE_PI*Hz*I/Rate;
            const double Sample=PCM[2*(Start+I)]+PCM[2*(Start+I)+1];
            A+=Sample*std::cos(Phase);
            B+=Sample*std::sin(Phase);
        }
        return A*A+B*B;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchJoAudio, "Lastwatch.Gameplay.JoAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchJoAudio::RunTest(const FString&)
{
    using namespace WatchJoEar;
    Score Cues;
    if (!TestTrue(TEXT("Jo's story and shared light reach host and decoded listener once, including the dawn refill"),
                  Kitchen(Cues))) return false;

    Samples Reel;
    constexpr int32 Frames=Rate*3/2;
    for (int32 Bar=0;Bar<int32(Cues.size());++Bar)
    {
        // Render the real spatialized events into a silent stream. Split a
        // block during the first attack to exercise continuous playback.
        Watch::Foley::Engine Mix;
        Frame Notes;
        Notes.calls[Notes.count++]=Cues[Bar];
        Mix.feed(Notes);
        Samples PCM(2*Frames);
        const int32 Split=int32((Cues[Bar].delay+Rhythm::Tap[0])*Rate)+26;
        Mix.render(PCM.data(),Split);
        Mix.render(PCM.data()+2*Split,Frames-Split);
        const Levels Whole(PCM);
        TestTrue(TEXT("Each phrase is audible, spatial and leaves room for other sounds"),
            Whole.peak>1200 && Whole.peak<17000 && Whole.width>.1 && Whole.rms>.002 && Whole.rms<.045);
        Reel.insert(Reel.end(),PCM.begin(),PCM.end());
        if (Bar>=3) continue;
        double Tails[4]={};
        for (int32 I=0;I<4;++I)
        {
            const int32 Hit=int32((Cues[Bar].delay+Rhythm::Tap[I])*Rate);
            const Levels Touch(PCM,Hit,Rate/48);
            TestTrue(TEXT("The rim sounds on each of the four visible spoon contacts"),Touch.rms>.009);
            Tails[I]=Levels(PCM,Hit+Rate/12,Rate/24).rms;
            if (I==3 && Bar<2)
            {
                const double D=PitchPower(PCM,Hit,587.33),B=PitchPower(PCM,Hit,987.77);
                TestTrue(TEXT("The question ends high on B and the reply resolves to D"),Bar ? D>4*B:B>4*D);
            }
        }
        TestTrue(TEXT("Only the third tap is held"),Tails[Rhythm::Held]>2.*std::max({Tails[0],Tails[1],Tails[3]}));
    }
    const Levels Total(Reel);
    AddInfo(FString::Printf(TEXT("Jo.wav, question, answer, chorus, lender and recipient. Peak %d, RMS %.4f"),
        Total.peak,Total.rms));
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TestTrue(TEXT("Save the five isolated phrases without playing them"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Jo.wav"))));
    return !HasAnyErrors();
}
#endif
