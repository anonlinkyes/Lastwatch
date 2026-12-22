#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../FoeContact.h"
#include "../../OrraReach.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchOrraEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Event;
    using Watch::Foley::Frame;
    using Watch::Foley::Listener;
    using Watch::Foley::Rate;
    using Watch::Foley::Sound;
    using Watch::Foley::Tests::instances;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::Samples;
    constexpr Sound Arc[]={Sound::OrraBinding,Sound::OrraBrine,Sound::OrraShard};
    constexpr Sound Draw[]={Sound::HuskDraw,Sound::BrineDraw,Sound::WardenDraw};

    static bool Projected(Sound Cue)
    {
        return Cue==Arc[0] || Cue==Arc[1] || Cue==Arc[2];
    }

    // Isolate the strike without changing the live director's priorities.
    static Frame Contact(const Frame& Scene)
    {
        Frame Out;
        for (int I=0; I<Scene.count; ++I)
        {
            const auto& E=Scene.calls[I];
            if (Projected(E.sound) || E.sound==Sound::Claw) Out.calls[Out.count++]=E;
        }
        return Out;
    }

    static Frame CueAt(int Kind,Listener Ear,float Cm,bool bLanded=true,bool bDown=false)
    {
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        auto& Foe=World.enemies[0];
        Foe.alive=true;
        Foe.kind=Kind;
        Foe.x=6.f;
        Foe.y=2.f;
        Foe.attack=.053f;
        Director Local;
        Local.live(0,Ear,World,0,false);
        if (bDown)
        {
            World.players[0].hp=0;
            World.players[0].down=2;
        }
        // Deliberately provide a long span even on a non-impact pose.
        Foe.attack=1.05f;
        Local.plant(0,-1,Foe.x,Foe.y,false,bLanded,Cm,6.f,.3f);
        return Contact(Local.live(.05f,Ear,World,0,false));
    }

    static bool Crosscheck(int Kind)
    {
        constexpr Listener Ear{6,0,0};
        const auto Near=CueAt(Kind,Ear,84);
        const auto Turn=CueAt(Kind,{6,0,180},84);
        const auto Far=CueAt(Kind,{6,-4,0},84);
        const auto Just=CueAt(Kind,Ear,5);
        const auto Short=CueAt(Kind,Ear,4.99f);
        if (Near.count!=1 || Turn.count!=1 || Far.count!=1 || Just.count!=1 || Short.count!=1 ||
            Short.calls[0].sound!=Sound::Claw || Just.calls[0].sound!=Arc[Kind] ||
            CueAt(Kind,Ear,90,false).count || CueAt(Kind,Ear,90,true,true).count ||
            CueAt(Kind,{6,-12,0},84).count) return false;
        const auto& A=Near.calls[0];
        const auto& B=Far.calls[0];
        return A.sound==Arc[Kind] && A.pan>.65f && Turn.calls[0].pan<-.65f &&
            B.gain<A.gain*.55f && B.delay>A.delay+.011f &&
            A.gain>Just.calls[0].gain && A.secondary>Just.calls[0].secondary &&
            A.delay>0 && A.delay<Short.calls[0].delay;
    }

    static bool Simultaneous()
    {
        constexpr Listener Ear{6,0,0};
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        Director Local;
        for (int I=0; I<Watch::EnemyCount; ++I)
        {
            auto& Foe=World.enemies[I];
            Foe.alive=true;
            Foe.kind=I%3;
            Foe.attack=.04f;
            Foe.x=6.f;
            Foe.y=2.f+.18f*I;
        }
        Local.live(0,Ear,World,0,false);
        for (int I=0; I<Watch::EnemyCount; ++I)
        {
            auto& Foe=World.enemies[I];
            Foe.attack=1.05f;
            Local.plant(I,-1,Foe.x,Foe.y,false,true,74,6.f,Foe.y-1.35f);
        }
        const auto Heard=Contact(Local.live(.05f,Ear,World,0,false));
        return Heard.count==1 && Heard.calls[0].sound==Arc[0] &&
            !Contact(Local.live(.05f,Ear,World,0,false)).count &&
            !Contact(Local.live(.18f,Ear,World,0,false)).count;
    }

    static void Append(Watch::Foley::Engine& Audio,const Frame& Scene,int Frames,Samples& Reel)
    {
        const auto Offset=Reel.size();
        Reel.resize(Offset+2*Frames);
        Audio.feed(Scene);
        Audio.render(Reel.data()+Offset,Frames);
    }

    // Authoritative encounter at the edge of melee range. Decode at 24 Hz,
    // solve the actual claw and bridge at 120 Hz, then feed the same event
    // as the local scene. The evasion moves the keeper out of reach.
    static bool Encounter(int Kind,bool bDodge,Samples* Reel,Event& Recorded,float& MaxSpan)
    {
        namespace M=FoeMotion;
        constexpr int Hz=120;
        constexpr float Dt=1.f/Hz;
        Watch::Match Host,Peer;
        Host.setValley(1048);
        Host.join(0);
        Host.ready(0);
        Host.spawnTimer=20.f;
        Host.spawned=1;
        auto& Foe=Host.enemies[0];
        auto& Keeper=Host.players[0];
        Keeper.x=5.1f;
        Keeper.y=0;
        Foe.alive=true;
        Foe.kind=Kind;
        Foe.x=Keeper.x+(Kind==2 ? 2.58f:1.43f);
        Foe.y=0;
        M::FState Pose;
        FTransform Bones[M::JointCount];
        Watch::Orra::Echo Echo;
        Director Client;
        Watch::Foley::Engine Audio;
        int Hits=0;
        bool bWarned=false;
        MaxSpan=0;
        for (int I=0; I<Hz; ++I)
        {
            if (bDodge && I>=18 && I<70) Host.move(0,-.053f,0);
            if (I) Host.tick(Dt);
            if (I%5==0)
            {
                const auto Wire=Watch::encode(Host);
                if (!Watch::decode(Wire.data(),int(Wire.size()),Peer)) return false;
            }
            const auto& E=Peer.enemies[0];
            const auto& P=Peer.players[0];
            const FTransform Root(FRotator(0,E.yaw,0),FVector(E.x*100.,E.y*100.,0));
            M::Update(Pose,Kind,Dt,Peer.clock,0,E.attack,E.flash,E.crippled,0,
                      Bones,&Root,E.engaged,M::Focus(Peer,E,Root));
            const float Span=Echo.capture(Pose,Bones,Root,Kind,0,Dt);
            MaxSpan=FMath::Max(MaxSpan,Span);
            Client.plant(0,Pose.StepSide,float(.01*Pose.StepPoint.X),float(.01*Pose.StepPoint.Y),
                Pose.StepPoint.Z>4.,Pose.bImpact,Span,float(.01*Pose.Contact.X),float(.01*Pose.Contact.Y));
            const Listener Ear{P.x,P.y,Kind==1 ? -90.f:90.f};
            const auto Scene=Client.live(Peer.clock,Ear,Peer,0,false);
            bWarned|=instances(Scene,Draw[Kind])>0;
            const auto Heard=Contact(Scene);
            if (Heard.count!=int(Pose.bImpact) || Pose.bImpact!=(Span>=5.f)) return false;
            if (Pose.bImpact)
            {
                if (bDodge || !bWarned || P.hp>=100 || Heard.calls[0].sound!=Arc[Kind] ||
                    !instances(Scene,Sound::Hurt)) return false;
                Recorded=Heard.calls[0];
                ++Hits;
            }
            if (Reel)
            {
                Frame Stem;
                for (int J=0; J<Scene.count; ++J)
                {
                    const auto& C=Scene.calls[J];
                    if (C.sound==Draw[Kind] || C.sound==Sound::Hurt || Projected(C.sound))
                        Stem.calls[Stem.count++]=C;
                }
                Append(Audio,Stem,Rate/Hz,*Reel);
            }
        }
        return bWarned && (bDodge ? Hits==0 && Keeper.hp==100 : Hits==1 && Keeper.hp<100);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOrraAudioTest,"Lastwatch.Gameplay.OrraAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchOrraAudioTest::RunTest(const FString&)
{
    using namespace WatchOrraEar;
    TestTrue(TEXT("one foreground strike for a simultaneous crowd, no replay between snapshots"),Simultaneous());
    Samples Reel;
    Reel.reserve(12*Rate);
    for (int Kind=0; Kind<3; ++Kind)
    {
        const FString Label=FString::Printf(TEXT("Kind %d "),Kind);
        TestTrue(Label+TEXT("threshold, pan, propagation, reach and incapacity"),Crosscheck(Kind));
        Event Cue;
        float Span=0;
        TestTrue(Label+TEXT("an escaped swing has no contact"),Encounter(Kind,true,nullptr,Cue,Span));
        Samples Live;
        if (!TestTrue(Label+TEXT("one confirmed link per strike on a decoded client"),
                      Encounter(Kind,false,&Live,Cue,Span))) return false;
        Frame Solo;
        Solo.calls[Solo.count++]=Cue;
        Watch::Foley::Engine Audio;
        const int Offset=int(Reel.size()/2);
        Append(Audio,Solo,Rate,Reel);
        const Levels Note(Reel,Offset,Rate/4), Tail(Reel,Offset+Rate*3/4,Rate/4), Mix(Live);
        double Left=0,Right=0;
        for (int I=Offset; I<Offset+Rate/4; ++I)
        {
            Left+=double(Reel[2*I])*Reel[2*I];
            Right+=double(Reel[2*I+1])*Reel[2*I+1];
        }
        AddInfo(FString::Printf(TEXT("Orra %d %.1f cm, peak %d, RMS %.4f, L/R %.2f, full hit peak %d"),
            Kind,Span,Note.peak,Note.rms,Left/FMath::Max(1.,Right),Mix.peak));
        TestTrue(Label+TEXT("brief, audible, directional and below the impact mix ceiling"),
            Note.peak>280 && Note.peak<11000 && Note.rms>.00075 && Note.rms<.04 &&
            Tail.rms<Note.rms*.04 && Mix.peak<20000 && (Kind==1 ? Right>1.5*Left:Left>1.5*Right));
        Reel.insert(Reel.end(),Live.begin(),Live.end());
    }
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    AddInfo(TEXT("Orra.wav, 6 s. Filament, brine and shard at 0/2/4 s. Each alone then with draw and hurt."));
    TestTrue(TEXT("save the three contact pairs for listening"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Orra.wav"))));
    return !HasAnyErrors();
}
#endif
