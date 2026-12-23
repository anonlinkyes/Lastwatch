#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../FoeMotion.h"
#include "../../HunterFeet.h"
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

    // Feed the leg solver a deliberately imperfect local blend. Detect
    // landings by measuring the resulting sole, independently of its
    // stored contact state and the fallback rig's simulated event.
    static bool CastFeet(int32 Kind,int32 Hz,int32 Mode)
    {
        namespace M=FoeMotion;
        namespace H=Watch::HunterFeet;
        // Walk, limp, sprint, pivot and a running hit on either lead.
        const bool Injury=Mode>=4, Limp=Mode==1 || Injury, Pivot=Mode==3;
        const float Stride=M::Gaits[Kind].Cycle*(Limp ? .36f:Mode==2 ? 1.f:.28f);
        const int32 Period=2*FMath::RoundToInt(Hz*(Limp ? .62f:Mode==2 ? .26f:.42f));
        const float Dt=1.f/Hz;
        Watch::Match World;
        World.join(0);
        World.phase=Watch::Phase::Night;
        auto& Foe=World.enemies[0];
        Foe.alive=true; Foe.kind=Kind; Foe.crippled=Limp;
        Director Here;
        constexpr Listener Ear{5,0,0};
        H::FTrack Track;
        M::FState Pose;
        Pose.Limp=Limp ? 1.f:0.f;
        Pose.Effort=Pivot ? 0.f:1.f;
        Pose.LastAttack=.395f;
        int32 Sounds=0, Drags=0;
        FVector Prior[2]={};
        bool Down[2]={};
        float HitPhase=.035f+(Mode==5 ? .5f:0.f);
        for(int32 I=0;I<3*Hz;++I)
        {
            // A hit just after landing reduces speed immediately. The
            // stance still carries the full stride laid down at a run.
            if(Injury)Pose.Limp=1.f-FMath::Exp(-15.f*I*Dt);
            const float Length=Injury ? M::Gaits[Kind].Cycle*(1.f-.64f*Pose.Limp):Stride;
            if(Injury && I)HitPhase=FMath::Frac(HitPhase+42.f*Dt/Length);
            const float Phase=Injury ? HitPhase:float(I%Period)/Period;
            const double X=200.+(Pivot ? 0.:Injury ? 42.*Dt*I:double(Stride)*I/Period);
            const double Yaw=Pivot ? 73.*FMath::Clamp(I*Dt-.3f,0.f,1.9f):0.;
            const FTransform Root(FRotator(0,Yaw,0),FVector(X,-200.,0.));
            FTransform Bones[M::JointCount];
            for(int32 Side=0;Side<2;++Side)
            {
                const auto Rig=M::Landmarks(Kind,Side);
                const float P=FMath::Frac(Phase+.5f*Side);
                const float Contact=M::Gaits[Kind].Stance+(Kind==1 ? .035f*(2*Side-1):0.f);
                const float Release=Contact-.085f*Pose.Limp*Side;
                const float U=FMath::Max(0.f,(P-Release)/(1.f-Release));
                const float Lead=Pivot ? 0.f:Length*(.5f*Contact-P+M::Smooth(U));
                const FVector At(Rig.Boot.X-Rig.Ankle.X+Lead,Rig.Boot.Y,Rig.SoleHeight-1.25);
                Bones[M::FootL+Side]=M::Pivot(Rig.Boot,At,FQuat::Identity);
            }
            Pose.StepSide=I%2;
            H::settle(Track,Pose,Kind,Phase,0.f,Root,Dt,Bones);
            int32 Land=INDEX_NONE;
            for(int32 Side=0;Side<2;++Side)
            {
                const auto Rig=M::Landmarks(Kind,Side);
                const auto Foot=Bones[M::FootL+Side]*Root;
                FVector Sole=Foot.TransformPosition(Rig.Boot);
                Sole.Z-=M::RestHeight(Kind,Side ? 1.:-1.,Rig.SoleHeight,Foot.GetRotation());
                const bool Floor=Sole.Z<.00001;
                if(!Foot.IsValid() || Sole.Z<-.00001 || (Down[Side] && Floor && !Sole.Equals(Prior[Side],.001)))return false;
                if(Pivot && I && FVector::Dist(Prior[Side],Sole)>320.*Dt)return false;
                if(I && !Down[Side] && Floor)
                {
                    Land=Side;
                    if(!Pose.StepPoint.Equals(Sole,.001))return false;
                }
                Down[Side]=Floor;
                Prior[Side]=Sole;
            }
            if((!Down[0] && !Down[1]) || Pose.StepSide!=Land || Pose.LastAttack!=.395f)return false;
            if(!Pivot && H::start(Track,Pose,Kind,Phase)!=Phase)return false;
            Foe.x=float(X*.01); Foe.y=-2;
            Here.plant(0,Pose.StepSide,float(Pose.StepPoint.X*.01),float(Pose.StepPoint.Y*.01),false,false);
            const auto Mix=Close(Here.live(float(I*20/Hz)/20.f,Ear,World,0,false));
            if(Mix.count)
            {
                const bool Drag=Land==1 && Limp;
                if(Land<0 || Mix.count!=1 || Mix.calls[0].sound!=(Drag ? Sound::ToeDrag:Steps[Kind]))return false;
                ++Sounds;
                Drags+=int32(Drag);
            }
            else if(!Pivot && Land>=0)return false;
        }
        // A long pause re-establishes contact silently.
        FTransform Rest[M::JointCount];
        Pose.Effort=0;
        H::settle(Track,Pose,Kind,.32f,0.f,FTransform::Identity,.32f,Rest);
        if(Pose.StepSide!=INDEX_NONE || Sounds<3 || (Limp && !Drags))return false;
        // Either foot may lead from rest. Support must start under the
        // hip, midway through the corresponding authored stance.
        Pose.Effort=1.f;
        for(int32 Side=0;Side<2;++Side)
        {
            const float Start=H::start(Track,Pose,Kind,.14f+.5f*Side);
            const float Centre=.5f*(M::Gaits[Kind].Stance+(Kind==1 ? .035f*(2*Side-1):0.f));
            if(FMath::Abs((Start-.5f*Side-Centre)*Stride)>.001f)return false;
        }
        return true;
    }

    // A sprint halts with one foot well ahead of the hip. Bring the
    // trailing foot down before taking the final step back to neutral.
    static bool StopCast(int32 Kind,int32 Hz,int32 Lead)
    {
        namespace M=FoeMotion;
        namespace H=Watch::HunterFeet;
        H::FTrack Track;
        M::FState Pose;
        const float Dt=1.f/Hz;
        // Halt just after the trailing toe leaves the road, before the
        // take itself has accumulated enough height to clear the return.
        const float Phase=.5f*Lead+M::StanceEnd(Kind,1-Lead,0.f)-.5f+.008f;
        int32 Lands=0;
        FVector Prior=FVector::ZeroVector;
        double PeakLift=0.;
        for(int32 I=0;I<Hz;++I)
        {
            Pose.Still=.07f+I*Dt;
            Pose.Effort=FMath::Exp(-15.f*I*Dt);
            FTransform Bones[M::JointCount];
            for(int32 Side=0;Side<2;++Side)
            {
                const auto Rig=M::Landmarks(Kind,Side);
                const double Reach=(Side==Lead ? .22:-.20)*M::Gaits[Kind].Cycle*Pose.Effort;
                const FVector At(Rig.Boot.X-Rig.Ankle.X+Reach,Rig.Boot.Y,Rig.SoleHeight);
                Bones[M::FootL+Side]=M::Pivot(Rig.Boot,At,FQuat::Identity);
            }
            H::settle(Track,Pose,Kind,Phase,0.f,FTransform::Identity,Dt,Bones);
            if(!Track.Boots[0].bDown && !Track.Boots[1].bDown)return false;
            const auto Trail=M::Landmarks(Kind,1-Lead);
            const FVector Back=Bones[M::FootL+1-Lead].TransformPosition(Trail.Boot);
            PeakLift=FMath::Max(PeakLift,Back.Z-Trail.SoleHeight);
            const FVector At=Bones[M::FootL+Lead].TransformPosition(M::Landmarks(Kind,Lead).Boot);
            if(I && FVector::Dist(Prior,At)>420.*Dt)return false;
            Prior=At;
            if(Pose.StepSide!=INDEX_NONE)
            {
                if(Pose.StepSide!=(Lands==0 ? 1-Lead:Lead))return false;
                ++Lands;
            }
        }
        return Lands==2 && PeakLift>1. && Track.Boots[0].bDown && Track.Boots[1].bDown;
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
        for(int32 Hz:{30,60,144})
        {
            for(int32 Mode=0;Mode<6;++Mode)
                TestTrue(FString::Printf(TEXT("Cast %d at %d Hz gait %d matches its audible sole"),Kind,Hz,Mode),
                    CastFeet(Kind,Hz,Mode));
            TestTrue(FString::Printf(TEXT("Cast %d at %d Hz stops on either foot without floating"),Kind,Hz),
                StopCast(Kind,Hz,0) && StopCast(Kind,Hz,1));
        }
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
