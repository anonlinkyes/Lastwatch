#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../GateMotion.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

namespace WatchGateEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::instances;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;

    static bool Crossings()
    {
        Watch::Match Authority,Peer;
        Authority.setValley(1048);
        Authority.join(0);
        Authority.join(1);
        Authority.ready(0);
        Authority.ready(1);
        if(Authority.phase!=Watch::Phase::Night) return false;
        Director Near,Remote;
        const auto Hit=[&](int Health,int Attack,int Metal,int Wood,float Dt=.05f)
        {
            Authority.gates[0]=Health;
            Authority.clock+=Dt;
            const auto Bytes=Watch::encode(Authority);
            if(!Watch::decode(Bytes.data(),int(Bytes.size()),Peer)) return false;
            const auto Local=Near.live(Authority.clock,{7,0,0},Authority,0,false);
            const auto Guest=Remote.live(Peer.clock,{7,0,180},Peer,1,false);
            const auto Check=[&](const Frame& Mix,float Side)
            {
                if(instances(Mix,Sound::Gate)!=Attack || instances(Mix,Sound::CapShear)!=Metal ||
                   instances(Mix,Sound::PlankFall)!=Wood) return false;
                for(int I=0;I<Mix.count;++I)
                {
                    const auto& E=Mix.calls[I];
                    if(E.sound!=Sound::CapShear && E.sound!=Sound::PlankFall) continue;
                    if(E.pan*Side<.75f || E.delay<.018f || E.delay>.021f) return false;
                }
                return true;
            };
            return Check(Local,-1) && Check(Guest,1);
        };
        // Same-frame duplicates, a fresh repair, a skipped intermediate
        // state, and a stale connection must all agree across the wire.
        return Hit(120,0,0,0) && Hit(61,1,0,0) && Hit(60,1,1,0) && Hit(60,0,0,0,0) &&
               Hit(9,1,0,0) && Hit(0,1,0,1) && Hit(0,0,0,0) && Hit(120,0,0,0) &&
               Hit(0,1,1,1) && Hit(60,0,0,0) && Hit(0,1,0,1) && Hit(120,0,0,0) &&
               Hit(0,0,0,0,1.f);
    }

    static Samples Render(Sound Cue)
    {
        Frame Isolated;
        Isolated.add(Cue,.62f,-.61f);
        Watch::Foley::Engine Mixer;
        Mixer.feed(Isolated);
        Samples PCM(Rate*2);
        Mixer.render(PCM.data(),Rate);
        return PCM;
    }

    // GateMotion clamps Z as individual corners sweep the curb, including
    // BEFORE the landing. Detect the first crossing of its authored impact
    // pitch instead. The overshoot and rebound only begin after this pose.
    static bool InTime(int Lane,const Samples& Metal,const Samples& Wood,FString& Detail)
    {
        namespace G=Watch::GateMotion;
        G::State Gate;
        Gate.advance(120,0,true);
        Gate.advance(0,0,true);
        FTransform Bones[G::Count];
        constexpr int Index[]={G::InnerL,G::CrownR};
        constexpr double ImpactPitch[]={-81.,-50.};
        int Landing[2]{};
        for(int T=1;T<=96 && (!Landing[0] || !Landing[1]);++T)
        {
            Gate.advance(0,1.f/240.f,true);
            if(!G::pose(Bones,Lane,Gate))
            {
                Detail=FString::Printf(TEXT("No debris at tick %d"),T);
                return false;
            }
            for(int J=0;J<2;++J)
            {
                if(!Landing[J] && Bones[Index[J]].GetRotation().Rotator().Pitch<=ImpactPitch[J])
                    Landing[J]=T;
            }
        }
        constexpr int Step=Rate/240;
        const Levels Post(Wood,FMath::Max(0,Landing[0]-4)*Step,9*Step);
        const Levels Rack(Metal,FMath::Max(0,Landing[1]-4)*Step,9*Step);
        Detail=FString::Printf(TEXT("post %.1f ms RMS %.5f width %.3f, rack %.1f ms RMS %.5f width %.3f"),
            Landing[0]*1000./240.,Post.rms,Post.width,Landing[1]*1000./240.,Rack.rms,Rack.width);
        return FMath::Abs(Landing[0]/240.-.166)<.025 && FMath::Abs(Landing[1]/240.-.279)<.025 &&
               Post.rms>.003 && Rack.rms>.003 && Post.width>.10 && Rack.width>.10;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGateEar,"Lastwatch.Gameplay.Audio.Barricade",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGateEar::RunTest(const FString&)
{
    using namespace WatchGateEar;
    TestTrue(TEXT("Host and guest hear one accent per crossing on opposite sides"),Crossings());
    const Samples Metal=Render(Sound::CapShear),Wood=Render(Sound::PlankFall);
    TestTrue(TEXT("Leave room for the strike before the strap tears and boards roll"),
        Levels(Metal,0,Rate/70).peak==0 && Levels(Wood,0,Rate/13).peak==0);
    for(int Lane=0;Lane<3;++Lane)
    {
        FString Detail;
        const bool bAligned=InTime(Lane,Metal,Wood,Detail);
        TestTrue(FString::Printf(TEXT("Lane %d landing audio (%s)"),Lane,*Detail),bAligned);
    }
    TestTrue(TEXT("Both returns are audible, distinct and decay"),
        Metal!=Wood && Levels(Metal).peak<16000 && Levels(Wood).peak<16000 &&
        Levels(Metal,Rate*39/100,Rate/30).rms>.001 && Levels(Wood,Rate*41/100,Rate/20).rms>.001 &&
        Levels(Metal,Rate*9/10).rms<.0001 && Levels(Wood,Rate*9/10).rms<.0001);
    return !HasAnyErrors();
}
#endif
