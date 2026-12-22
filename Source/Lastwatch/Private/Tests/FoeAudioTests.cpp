#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../FoeMotion.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchFoeEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Frame;
    using Watch::Foley::Listener;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::instances;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;
    constexpr Sound Steps[]{Sound::HuskStep,Sound::BrineStep,Sound::WardenStep};
    constexpr Sound Draws[]{Sound::HuskDraw,Sound::BrineDraw,Sound::WardenDraw};

    // Strip the weather, the older distant calls, and the player's own
    // impacts. Every gain, placement and delay in this stem is from live().
    static Frame Close(const Frame& Mix)
    {
        Frame Out;
        for (int32 I=0; I<Mix.count; ++I)
        {
            const auto& E=Mix.calls[I];
            if (E.sound>=Sound::HuskStep && E.sound<=Sound::Claw)
                Out.calls[Out.count++]=E;
        }
        return Out;
    }

    static bool MatchesFeet(int32 Kind,int32 Hz,bool bLimp)
    {
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        const int32 Index=Kind*3;
        auto& Foe=World.enemies[Index];
        Foe.alive=true;
        Foe.kind=Kind;
        Foe.crippled=bLimp;
        Foe.x=8; Foe.y=-3;
        Director Here;
        constexpr Listener Ear{5,0,0};
        Here.live(0,Ear,World,0,false);
        FoeMotion::FState Pose;
        FTransform Bones[FoeMotion::JointCount];
        const float Dt=1.f/Hz;
        FoeMotion::Update(Pose,Kind,Dt,0,0,0,0,bLimp,Index,Bones);
        int32 Contacts=0, Drags=0;
        for (int32 I=1; I<=Hz*(bLimp ? 9:2); ++I)
        {
            const float Old=Foe.x;
            Foe.x-=Dt*(bLimp ? .37f:1.86f);
            const bool Right=Pose.Phase<.5;
            FoeMotion::Update(Pose,Kind,Dt,I*Dt,(Old-Foe.x)*100,0,0,bLimp,Index,Bones);
            const bool Plant=Right!=(Pose.Phase<.5);
            const auto Audio=Close(Here.live(I*Dt,Ear,World,0,false));
            if (Audio.count!=int32(Plant)) return false;
            if (!Plant) continue;
            ++Contacts;
            const bool Drag=bLimp && Right;
            Drags+=int32(Drag);
            if (Audio.calls[0].sound!=(Drag ? Sound::ToeDrag:Steps[Kind]) ||
                Audio.calls[0].pan>=0 || Close(Here.live(I*Dt,Ear,World,0,false)).count) return false;
        }
        return Contacts>=3 && (!bLimp || Drags>=1);
    }

    static bool RenderedFeet(int32 Kind)
    {
        // The render thread can see several poses for a single server
        // snapshot. A dragged foot lands on its own frame despite this.
        namespace M=FoeMotion;
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        auto& E=World.enemies[0];
        E.alive=true;
        E.kind=Kind; E.x=8; E.y=-3; E.crippled=true;
        Director Here;
        constexpr Listener Ear{5,0,0};
        constexpr float Dt=1.f/120.f;
        M::FState Pose;
        FTransform Bones[M::JointCount];
        int32 StepsHeard=0, Drags=0;
        for (int32 I=0; I<=960; ++I)
        {
            const float Time=(I/5)*5*Dt;
            E.x=8.f-(I/5)*5*Dt*.37f;
            const FTransform Root(FRotator(0,180,0),FVector(800.-I*Dt*37.,-300,0));
            const bool Before[2]={Pose.Contacts[0].bDown,Pose.Contacts[1].bDown};
            M::Update(Pose,Kind,Dt,Time,0,0,0,true,0,Bones,&Root,false);
            Here.plant(0,Pose.StepSide,float(Pose.StepPoint.X*.01),float(Pose.StepPoint.Y*.01),
                       false,false);
            const auto Heard=Close(Here.live(Time,Ear,World,0,false));
            if (I<180) continue;
            const int32 Foot=(!Before[0] && Pose.Contacts[0].bDown) ? 0 :
                             (!Before[1] && Pose.Contacts[1].bDown) ? 1 : -1;
            if (Heard.count!=int32(Foot>=0) || Foot!=Pose.StepSide) return false;
            if (Foot<0) continue;
            const auto At=(Bones[M::FootL+Foot]*Root).TransformPosition(M::Landmarks(Kind,Foot).Boot);
            const auto& Call=Heard.calls[0];
            const double Distance=FVector::Dist2D(At,FVector(500,0,0))*.01;
            if (Call.sound!=(Foot ? Sound::ToeDrag : Steps[Kind]) || Call.pan>=0 ||
                FMath::Abs(Call.delay-Distance/343.)>.00001) return false;
            if (Close(Here.live(Time,Ear,World,0,false)).count) return false;
            ++StepsHeard;
            Drags+=Foot;
        }
        return StepsHeard>=6 && Drags>=2;
    }

    static Frame FirstFoot(Listener Ear)
    {
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        auto& Foe=World.enemies[0];
        Foe.alive=true;
        Foe.x=6; Foe.y=3;
        Director Here;
        Here.live(0,Ear,World,0,false);
        for (int32 I=1; I<=14; ++I)
        {
            Foe.x-=.05f;
            const auto Mix=Close(Here.live(I*.025f,Ear,World,0,false));
            if (Mix.count) return Mix;
        }
        return {};
    }

    static bool Quiet()
    {
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        auto& Foe=World.enemies[1];
        Foe.alive=true; Foe.x=7;
        Director Here;
        constexpr Listener Ear{5,1,0};
        auto Hear=[&](float At){ return Here.live(At,Ear,World,0,false); };
        Hear(0);
        for (int32 I=1; I<=60; ++I)
        {
            if (I>20) Foe.x+=.04f; // recoil, away from the facing direction
            if (Close(Hear(I*.025f)).count) return false;
        }
        Foe.x=6; // snap to a new root inside hearing range
        if (Close(Hear(1.525f)).count) return false;
        World.players[0].hp=0;
        World.players[0].down=5;
        for (int32 I=62; I<=92; ++I)
        {
            Foe.x-=.05f;
            if (Close(Hear(I*.025f)).count) return false;
        }
        World.players[0].hp=100;
        World.players[0].down=0;
        Foe=Watch::Enemy{}; // dropped from the client packet
        const auto Gone=Hear(2.325f);
        const auto StillGone=Hear(2.35f);
        if (Close(Gone).count || instances(Gone,Sound::Fall)!=1 ||
            Close(StillGone).count || instances(StillGone,Sound::Fall)) return false;
        Foe.alive=true; Foe.kind=2; Foe.x=5;
        Foe.attack=1.05f;
        if (Close(Hear(2.375f)).count) return false;
        World.phase=Watch::Phase::Day;
        return !Close(Hear(2.4f)).count;
    }

    static bool Crowd()
    {
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        for (int32 I=0; I<Watch::EnemyCount; ++I)
        {
            auto& Foe=World.enemies[I];
            Foe.alive=true; Foe.kind=I%3; Foe.x=8; Foe.y=.18f*(I-16);
        }
        Director Here;
        constexpr Listener Ear{4,0,0};
        Here.live(0,Ear,World,0,false);
        int32 Count=0;
        for (int32 I=1; I<=120; ++I)
        {
            for (auto& Foe:World.enemies) Foe.x-=.033f;
            const auto Events=Close(Here.live(I/60.f,Ear,World,0,false));
            if (Events.count>1) return false;
            Count+=Events.count;
        }
        return Count>4 && Count<=15;
    }

    // Start on the middle road. The actual AI chooses the target, begins
    // its attack and applies damage. Hear it on a freshly decoded client.
    static bool Encounter(int32 Kind,bool bDodge,bool bIce,Samples* Reel)
    {
        constexpr int32 Hz=40, Block=Rate/Hz;
        Watch::Match Host,Client;
        Host.setValley(1048);
        Host.join(0);
        Host.ready(0);
        Host.spawnTimer=20; // isolate one enemy from unrelated arrivals
        Host.spawned=1;
        auto& Foe=Host.enemies[0];
        auto& P=Host.players[0];
        Foe.alive=true; Foe.kind=Kind;
        P.x=bDodge ? 5.4f:3.2f;
        Foe.x=P.x+(bDodge ? 1.30f:bIce ? 1.08f:5.15f);
        if (bIce) Foe.chill=3.5f;
        Director Local,Remote;
        Watch::Foley::Engine Audio;
        int32 Warning=-1,Impact=-1,FootCount=0;
        bool Released=false;
        for (int32 I=0; I<Hz*4; ++I)
        {
            const float OldHP=P.hp;
            if (bDodge && Warning>=0 && I-Warning<=16) Host.move(0,-.205f,0);
            if (I>0) Host.tick(1.f/Hz);
            const auto Bytes=Watch::encode(Host);
            if (!Watch::decode(Bytes.data(),int32(Bytes.size()),Client) ||
                Client.enemies[0].engaged!=Foe.engaged) return false;
            const Listener Ear{P.x,P.y,Kind==1 ? -45.f:45.f};
            const auto A=Close(Local.live(Host.clock,Ear,Host,0,false));
            const auto B=Close(Remote.live(Client.clock,Ear,Client,0,false));
            const int32 Draw=instances(B,Draws[Kind]), Cut=instances(B,Sound::Claw);
            if (Draw!=instances(A,Draws[Kind]) || Cut!=instances(A,Sound::Claw)) return false;
            FootCount+=instances(B,Steps[Kind]);
            if (Draw)
            {
                if (Warning>=0 || P.hp!=100 || !Foe.engaged || Foe.attack<=0) return false;
                Warning=I;
            }
            if (Warning>=0 && !Foe.engaged && Foe.attack>0) Released=true;
            if (Cut!=int32(P.hp<OldHP)) return false;
            if (Cut)
            {
                if (bDodge || Warning<0 || Impact>=0 || Foe.attack<1.f) return false;
                Impact=I;
                Foe=Watch::Enemy{}; // no further hits in this recording
            }
            if (Reel)
            {
                Audio.feed(B);
                const auto At=Reel->size();
                Reel->resize(At+2*Block);
                Audio.render(Reel->data()+At,Block);
            }
            if (bDodge && Warning>=0 && I-Warning>24) return Released && P.hp==100 && Impact<0;
            if (bIce && Impact>=0) break;
        }
        const int32 Lead=Impact-Warning;
        return !bDodge && Warning>0 && Impact>0 && (bIce ? Lead>=22 && Lead<=32 :
            FootCount>=2 && Lead>=15 && Lead<=19);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoeAudio, "Lastwatch.Gameplay.FoeAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFoeAudio::RunTest(const FString&)
{
    using namespace WatchFoeEar;
    TestTrue(TEXT("No steps at rest, under recoil, after a snap, while down or after despawn"),Quiet());
    TestTrue(TEXT("Foreground budget holds against 32 simultaneous walkers"),Crowd());
    const auto Near=FirstFoot({5,0,0});
    const auto Turn=FirstFoot({5,0,180});
    const auto Far=FirstFoot({5,-5,0});
    TestTrue(TEXT("Listener turn reverses bearing and distance lowers level and delays contact"),
        Near.count==1 && Far.count==1 && Turn.count==1 && Near.calls[0].pan>.72f &&
        Turn.calls[0].pan<-.72f && Far.calls[0].gain<Near.calls[0].gain*.48f &&
        Far.calls[0].delay>Near.calls[0].delay+.012f && !FirstFoot({5,-16,0}).count);
    TestTrue(TEXT("Escaping while the timer counts down cancels the contact on both peers"),
        Encounter(0,true,false,nullptr));
    TestTrue(TEXT("One slowed windup and one true strike under frost"),
        Encounter(1,false,true,nullptr));

    Samples Reel;
    Reel.reserve(24*Rate);
    for (int32 Kind=0; Kind<3; ++Kind)
    {
        TestTrue(TEXT("Both feet agree with animated plants at 25 and 90 Hz, including the injured toe"),
            MatchesFeet(Kind,25,false) && MatchesFeet(Kind,90,false) && MatchesFeet(Kind,30,true));
        TestTrue(TEXT("120 Hz foot plants reach the mixer between 24 Hz world packets"),RenderedFeet(Kind));
        const int32 Offset=int32(Reel.size()/2);
        if (!TestTrue(TEXT("One warning before the confirmed hit, local and decoded client"),
            Encounter(Kind,false,false,&Reel))) return false;
        const Levels Voice(Reel,Offset,4*Rate);
        double Left=0, Right=0;
        for (int32 I=Offset; I<Offset+4*Rate; ++I)
        {
            Left+=double(Reel[2*I])*Reel[2*I];
            Right+=double(Reel[2*I+1])*Reel[2*I+1];
        }
        AddInfo(FString::Printf(TEXT("Enemy %d, peak %d, RMS %.4f, L/R %.2f"),
            Kind,Voice.peak,Voice.rms,Left/FMath::Max(1.,Right)));
        TestTrue(TEXT("Directional approach under the foreground mix ceiling"),
            Voice.peak>650 && Voice.peak<20000 && Voice.rms>.001 && Voice.rms<.055 &&
            (Kind==1 ? Right>1.25*Left : Left>1.25*Right));
    }
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    AddInfo(TEXT("Foes.wav, 12 seconds. Husk at 0, Brine at 4, Warden at 8. Isolated client contacts."));
    TestTrue(TEXT("Save the three approaches for listening"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Foes.wav"))));
    return !HasAnyErrors();
}
#endif
