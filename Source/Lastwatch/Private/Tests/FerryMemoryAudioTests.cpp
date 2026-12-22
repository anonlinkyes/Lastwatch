#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../FerryMemories.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchFerryEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Event;
    using Watch::Foley::Frame;
    using Watch::Foley::Rate;
    using Watch::Foley::Sound;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::Samples;
    constexpr Sound Pages[]={Sound::FerryPenny,Sound::FerryList,Sound::FerryHeel,Sound::FerryWire,Sound::FerryThread};
    static_assert(UE_ARRAY_COUNT(Pages)==Watch::Resonance::Schools);

    static Frame Hear(Director& Ear,const Watch::Match& M,int Slot)
    {
        const auto& P=M.players[Slot];
        const auto All=Ear.live(M.clock,{P.x,P.y,P.yaw},M,Slot,false);
        Frame Isolated;
        for(int I=0;I<All.count;++I)
        {
            const Event& E=All.calls[I];
            if(E.sound>=Sound::FerryPenny && E.sound<=Sound::FerryThread)
                Isolated.calls[Isolated.count++]=E;
        }
        return Isolated;
    }

    static bool Discover(int School,Frame& AtThird)
    {
        Watch::Match Host,Peer;
        Host.setValley(1048);
        Host.join(0); Host.join(1);
        Host.ready(0); Host.ready(1);
        if(Host.phase!=Watch::Phase::Night) return false;
        Host.spawnTimer=55.f;
        auto& P=Host.players[1];
        P.x=14; P.y=0;
        if(School==4) P.hp=31.f;
        auto& Foe=Host.enemies[0];
        auto& Second=Host.enemies[1];
        const auto SetTarget=[&]()
        {
            Foe=Watch::Enemy{};
            Foe.alive=true; Foe.x=19; Foe.y=0; Foe.hp=1200;
        };
        if(!Host.learn(1,Watch::Resonance::atPage(School,0))) return false;

        Director Local,Remote,Friend;
        const auto Sample=[&](bool Expected)
        {
            const auto Data=Watch::encode(Host);
            if(!Watch::decode(Data.data(),int(Data.size()),Peer)) return false;
            const auto A=Hear(Local,Host,1),B=Hear(Remote,Peer,1);
            if(A.count!=int(Expected) || A.count!=B.count || Hear(Friend,Peer,0).count ||
               Hear(Remote,Peer,1).count || Hear(Local,Host,1).count) return false;
            if(Expected)
            {
                if(A.calls[0].sound!=Pages[School] || B.calls[0].sound!=Pages[School] ||
                   B.calls[0].delay<.17f || B.calls[0].pan!=0.f) return false;
                AtThird=B;
            }
            return true;
        };
        if(!Sample(false)) return false;
        for(int N=1;N<=4;++N)
        {
            // Let the shared cooldown and the light supply recover between
            // practice targets. Never grant a mark, a recharge or a hit.
            Foe.alive=Second.alive=false;
            while(P.magic.cooldown>0 || P.magic.energy<Watch::Resonance::spell(P.spell).cost ||
                  P.castLock>0 || P.cooldown>0)
            {
                Host.tick(.08f);
                if(Host.clock>24.f || !Sample(false)) return false;
            }
            SetTarget();
            if(!Host.cast(1,0.f,0.f)) return false;
            if(!School)
            {
                // Raising the ward cannot unlock the page. Take two hits
                // on the same shield, only the first earns practice.
                if(!Sample(false)) return false;
                Foe.x=15;
                for(int Strike=0;Strike<2;++Strike)
                {
                    Foe.engaged=true;
                    Foe.attack=0;
                    Host.tick(.02f);
                    if(Strike==0 && !Sample(N==3)) return false;
                }
                Foe.x=19;
            }
            if(P.practice.marks[School]!=FMath::Min(3,N) || !Sample(N==3 && School!=0)) return false;
            if(N==3)
            {
                Director Late;
                if(Hear(Late,Peer,1).count || Hear(Late,Peer,0).count || Hear(Late,Peer,1).count) return false;
                Foe.alive=false;
                for(int I=0;I<8;++I)
                {
                    Host.tick(.08f);
                    if(!Sample(false)) return false;
                }
                SetTarget();
                Second=Foe; Second.y=1.95f;
                if(!Host.fire(1,0,0) || P.practice.ready!=-1 || !Sample(false)) return false;
            }
        }
        return Watch::FerryMemories::read(P.practice,School)!=nullptr;
    }

    static bool Boundaries()
    {
        Watch::Match M;
        M.join(0); M.join(1); M.phase=Watch::Phase::Night;
        auto& P=M.players[0];
        Director Ear;
        P.practice.marks[1]=2;
        M.clock=8;
        if(Hear(Ear,M,0).count) return false;
        // Legacy and seeded watches share training. A lethal last hit may
        // coincide with the dawn transition in the received frame.
        M.clock+=.03f;
        M.phase=Watch::Phase::Day; ++M.day;
        P.practice.confirm(1);
        if(Hear(Ear,M,0).count!=1 || Hear(Ear,M,0).count) return false;

        M.phase=Watch::Phase::Night;
        P.practice.marks[2]=2; Hear(Ear,M,0);
        P.practice.confirm(2);
        M.clock=.1f; // restarted or restored watch, new baseline
        if(Hear(Ear,M,0).count) return false;
        P.practice.marks[3]=2; Hear(Ear,M,0);
        P.practice.confirm(3);
        M.clock+=2.f; // stale snapshot
        if(Hear(Ear,M,0).count) return false;
        P.practice.marks[4]=2; Hear(Ear,M,0);
        P.active=false; Hear(Ear,M,0);
        P.active=true; P.practice.confirm(4);
        if(Hear(Ear,M,0).count) return false;
        P.practice.marks[0]=2; Hear(Ear,M,0);
        P.hp=0; P.practice.confirm(0);
        if(Hear(Ear,M,0).count) return false;
        P.hp=100;
        return !Hear(Ear,M,0).count;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFerryEar,"Lastwatch.Gameplay.Audio.FerryMemories",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFerryEar::RunTest(const FString&)
{
    using namespace WatchFerryEar;
    TestTrue(TEXT("Dawn, reconnect, restore, long gaps and respawn respect the local baseline"),Boundaries());
    Samples Reel,Previous;
    constexpr int Frames=Rate*5/4;
    for(int School=0;School<Watch::Resonance::Schools;++School)
    {
        Frame Cues;
        const FString Label=UTF8_TO_TCHAR(Watch::FerryMemories::Pages[School].title);
        if(!TestTrue(Label+TEXT("  local unlock through authority and received snapshots, exactly once"),
            Discover(School,Cues))) return false;
        Watch::Foley::Engine Mix;
        Mix.feed(Cues);
        Samples PCM(2*Frames);
        const int Delayed=int(Cues.calls[0].delay*Rate);
        Mix.render(PCM.data(),Delayed);
        Mix.render(PCM.data()+2*Delayed,Frames-Delayed);
        const Levels Whole(PCM),Front(PCM,Delayed,Rate/2),Tail(PCM,Rate,Rate/4);
        TestTrue(Label+TEXT("  room for the cast, distinct spatial sound, soft release"),
            Levels(PCM,0,Delayed).peak==0 && Front.rms>.009 && Front.rms<.072 && Whole.width>.021 &&
            Whole.peak>1200 && Whole.peak<16000 && Tail.rms<Front.rms*.19 && Previous!=PCM);
        AddInfo(FString::Printf(TEXT("%s  peak %.3f  body RMS %.4f  tail %.5f"),
            *Label,Whole.peak/32768.,Front.rms,Tail.rms));
        Reel.insert(Reel.end(),PCM.begin(),PCM.end());
        Previous.swap(PCM);
    }
    TArray<uint8> AudioBytes;
    SerializeWaveFile(AudioBytes,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TestTrue(TEXT("Five objects in spellbook order"),IFileManager::Get().MakeDirectory(*Folder,true) &&
        FFileHelper::SaveArrayToFile(AudioBytes,*(Folder/TEXT("FerryMemories.wav"))));
    return !HasAnyErrors();
}
#endif
