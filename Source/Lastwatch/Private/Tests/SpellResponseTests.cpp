#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../WatchPacket.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchSpellEar
{
    using Watch::Foley::Director;
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::instances;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;
    using Watch::Match;

    static void Night(Match& M,bool Valley=true)
    {
        if(Valley) M.setValley(1048);
        M.join(0); M.join(1);
        M.ready(0); M.ready(1);
        M.spawnTimer=55.f;
        M.players[0].x=M.players[1].x=14;
        M.players[1].y=3;
        auto& Foe=M.enemies[0];
        Foe.alive=true; Foe.hp=740; Foe.x=19; Foe.y=0;
    }

    static bool Snapshot(const Match& M,Match& Peer)
    {
        const auto Packet=Watch::encode(M);
        return !Packet.empty() && Watch::decode(Packet.data(),int(Packet.size()),Peer);
    }

    static Frame Hear(Director& Ear,const Match& M,int Slot=0,float Yaw=0,bool IncludeHurt=false)
    {
        const auto& P=M.players[Slot];
        const auto All=Ear.live(M.clock,{P.x,P.y,Yaw},M,Slot,false);
        Frame Out;
        for(int I=0;I<All.count;++I)
        {
            const auto& E=All.calls[I];
            if((E.sound>=Sound::Scald && E.sound<=Sound::WardCatch) || (IncludeHurt && E.sound==Sound::Hurt))
                Out.calls[Out.count++]=E;
        }
        return Out;
    }

    static bool Combine(int Id,bool Gun,Frame& Sample)
    {
        constexpr int Elements[]={1,2,3,3};
        constexpr Sound Sounds[]={Sound::Scald,Sound::ColdSplit,Sound::FlashFlame,Sound::IceWire};
        Match M,Peer;
        Night(M);
        auto& P=M.players[0];
        P.casts=255; P.charges=3;
        if(Id==0 || Id==3) M.enemies[0].chill=2.f;
        else M.enemies[0].burn=2.f;
        if(Gun) M.select(0,Elements[Id]);
        else if(!M.learn(0,Elements[Id])) return false;

        Director Owner,Remote,Reverse,Guest,Stale;
        Hear(Owner,M); Hear(Remote,M,1); Hear(Reverse,M,1,180); Hear(Guest,M); Hear(Stale,M);
        if(!(Gun ? M.fire(0,0,0) : M.cast(0,0,0)) || P.combo!=Id+1 || !Snapshot(M,Peer)) return false;
        const auto Local=Hear(Owner,M),Client=Hear(Guest,Peer),Other=Hear(Remote,Peer,1);
        const auto Turn=Hear(Reverse,Peer,1,180);
        for(const auto* Mix:{&Local,&Client,&Other,&Turn})
            if(Mix->count!=1 || Mix->calls[0].sound!=Sounds[Id]) return false;
        const auto& C=Client.calls[0];
        const float Lead=Gun ? .017f:Id>=2 ? .126f:.186f;
        if(C.delay<Lead-.003f || C.delay>Lead+.023f || Other.calls[0].pan>-.34f ||
           Turn.calls[0].pan<.34f || Other.calls[0].gain>=C.gain || Hear(Guest,Peer).count) return false;
        if(!Gun) Sample=Client;
        Director Joined;
        if(Hear(Joined,Peer).count) return false;
        Peer.clock+=.72f;
        if(Hear(Stale,Peer).count) return false;
        // The HUD still holds the last combination. Ordinary lead should
        // clear the contact regardless of that lingering notice.
        M.tick(.73f);
        Hear(Owner,M);
        M.select(0,0);
        return M.fire(0,0,0) && P.impact==2 && P.combo==0 && P.reaction==Id+1 && !Hear(Owner,M).count;
    }

    static bool Blade()
    {
        Match M,Peer;
        Night(M);
        auto& P=M.players[0];
        P.weapon=13; P.owned|=1<<P.weapon; P.topUp();
        M.enemies[0].chill=2; M.enemies[0].x=15.6f;
        Director Guest;
        Hear(Guest,M);
        if(!M.fire(0,0,0)) return false;
        M.tick(.10f);
        if(!Snapshot(M,Peer) || Hear(Guest,Peer).count) return false;
        M.tick(.05f);
        return Snapshot(M,Peer) && instances(Hear(Guest,Peer),Sound::Scald)==1 && !Hear(Guest,Peer).count;
    }

    static bool Blood(Frame& Direct,Frame& Oath)
    {
        Match M,Peer;
        Night(M);
        auto& P=M.players[0];
        P.rank=3; M.relics=3; P.hp=66;
        M.players[1].hp=51;
        Director Owner,Helped;
        Hear(Owner,M); Hear(Helped,M,1);
        if(!M.learn(0,9) || !M.cast(0,0,0) || !Snapshot(M,Peer)) return false;
        Direct=Hear(Owner,Peer);
        Oath=Hear(Helped,Peer,1);
        if(Direct.count!=1 || Oath.count!=1 || Direct.calls[0].sound!=Sound::BloodDraw ||
           Oath.calls[0].sound!=Sound::BloodMend || Oath.calls[0].pan>-.86f ||
           Hear(Helped,Peer,1).count || Hear(Owner,Peer).count) return false;
        const auto& A=Direct.calls[0];
        const auto& B=Oath.calls[0];
        if(FMath::Abs(A.delay+A.secondary-.353f)>.005f || FMath::Abs(B.delay+B.secondary-.615f)>.005f)
            return false;

        for(int CaseId=0;CaseId<5;++CaseId)
        {
            Match Trial;
            Night(Trial);
            auto& User=Trial.players[0];
            User.hp=64; User.rank=3; Trial.relics=3;
            if(CaseId==1) Trial.enemies[0].hp=4; // recovery smaller than the price
            if(CaseId==2)
            {
                User.practice.marks[4]=Watch::SpellPractice::Needed;
                User.practice.ready=4;
            }
            Director Here,Full;
            Hear(Here,Trial); Hear(Full,Trial,1);
            const bool Miss=CaseId==0 || CaseId==4;
            if(CaseId==2)
            {
                if(!Trial.fire(0,0,0)) return false;
            }
            else if(!Trial.learn(0,CaseId==3 ? 9:8) || !Trial.cast(0,Miss ? 90.f:0.f,0)) return false;
            if(CaseId==4)
            {
                // A real enemy injury in the same snapshot as a missed
                // cast must still grunt. The blood price alone must not.
                auto& Foe=Trial.enemies[0];
                Foe.x=15; Foe.engaged=true; Foe.attack=0;
                Trial.tick(.02f);
                if(User.hurt<=0) return false;
            }
            if(!Snapshot(Trial,Peer)) return false;
            const auto Mix=Hear(Here,Peer,0,0,true);
            if(instances(Mix,Sound::BloodDraw)!=int(!Miss) || instances(Mix,Sound::Hurt)!=int(CaseId==4) ||
               Hear(Full,Peer,1).count) return false;
        }
        return true;
    }

    static bool Guard(Frame& Sample)
    {
        for(int Mode=0;Mode<4;++Mode)
        {
            const bool Beacon=Mode==1;
            Match M,Peer;
            Night(M,false);
            M.players[0].x=Beacon ? 2.75f:14;
            auto& Friend=M.players[1];
            Friend.x=Beacon ? -4.f:16.f; Friend.y=0;
            M.enemies[0].x=Beacon ? .3f:16.6f;
            Friend.parries=M.coreParries=3;
            if(Mode==2) Friend.hp=3;
            Director Owner,Ally;
            Hear(Owner,M,0,90); Hear(Ally,M,1);
            if(Mode!=3 && !M.cast(0,0,0)) return false;
            if(Hear(Owner,M,0,90).count) return false;
            M.tick(.02f);
            if(!Snapshot(M,Peer)) return false;
            const auto A=Hear(Owner,Peer,0,90),B=Hear(Ally,Peer,1);
            if(Hear(Owner,Peer,0,90).count || Hear(Ally,Peer,1).count) return false;
            if(Mode>=2)
            {
                if(A.count || B.count || Friend.hurt<=0) return false;
                continue;
            }
            if(A.count!=1 || A.calls[0].sound!=Sound::WardCatch || B.count!=1) return false;
            if(Beacon)
            {
                if(M.coreParries || A.calls[0].pan<.8f || A.calls[0].pitch>.9f) return false;
            }
            else
            {
                if(Friend.parries || A.calls[0].pan>-.8f || B.calls[0].pan!=0.f) return false;
                Sample=A;
            }
        }
        return true;
    }

    // Rehearse the worst synchronized snapshot at 10 Hz. Render all
    // contacts selected by the director, without music or device output.
    static bool Volley(double& Milliseconds,double& Peak)
    {
        Match M;
        Night(M);
        for(int I=2;I<Watch::PlayerCount;++I) M.join(I);
        Director Ear;
        Hear(Ear,M);
        Watch::Foley::Engine Bus;
        Samples PCM(4*Rate);
        const double StartTime=FPlatformTime::Seconds();
        for(int N=0;N<120;++N)
        {
            M.clock=(N+1)/60.f;
            if(!(N%6))
                for(auto& P:M.players)
                {
                    P.combo=1+P.shots%4; P.impact=2; P.aimDistance=4;
                    P.parries=(P.parries+1)&3; P.hurt=.48f;
                    ++P.shots;
                }
            const Frame Heard=Hear(Ear,M);
            if(Heard.count!=(N%6 ? 0:2)) return false;
            Bus.feed(Heard);
            Bus.render(PCM.data()+N*2*(Rate/60),Rate/60);
        }
        Milliseconds=(FPlatformTime::Seconds()-StartTime)*1000.;
        const Levels Stats(PCM);
        Peak=Stats.peak/32768.;
        return Stats.rms>.003 && Peak<.63;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSpellEar,"Lastwatch.Gameplay.Audio.SpellContacts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSpellEar::RunTest(const FString&)
{
    using namespace WatchSpellEar;
    Frame Cues[7];
    constexpr const TCHAR* Names[]={TEXT("Steam burst"),TEXT("Thermal fracture"),TEXT("Flashover"),
        TEXT("Ice conduction"),TEXT("Blood return"),TEXT("Shared oath"),TEXT("Ward deflection")};
    for(int I=0;I<4;++I)
    {
        const FString Label(Names[I]);
        TestTrue(Label+TEXT(" on contact, remote stereo and stale guard"),Combine(I,false,Cues[I]));
        TestTrue(Label+TEXT(" from rounds, no lingering notice replay"),Combine(I,true,Cues[I]));
    }
    TestTrue(TEXT("Saber contact after the windup"),Blade());
    TestTrue(TEXT("True drain, hurt versus cost, weapon gift, only a healed ally hears the answer"),
             Blood(Cues[4],Cues[5]));
    TestTrue(TEXT("A real hit within a ward, ally versus beacon, rollover, downed and ordinary hits"),Guard(Cues[6]));
    if(HasAnyErrors()) return false;

    constexpr int Frames=Rate*6/5;
    Samples Reel,Last;
    for(int I=0;I<7;++I)
    {
        Watch::Foley::Engine Bus;
        Bus.feed(Cues[I]);
        Samples PCM(2*Frames);
        Bus.render(PCM.data(),Frames);
        const auto& E=Cues[I].calls[0];
        const int StartAt=int(E.delay*Rate);
        const Levels All(PCM),Body(PCM,StartAt,Rate/2),Tail(PCM,Rate,Rate/5);
        AddInfo(FString::Printf(TEXT("%s  delay %.3f  peak %.3f  RMS %.5f  tail %.5f"),
            Names[I],E.delay,All.peak/32768.,Body.rms,Tail.rms));
        TestTrue(FString(Names[I])+TEXT("  clean onset, audible, distinct, decay"),
            Levels(PCM,0,StartAt).peak==0 && All.peak>600 && All.peak<17000 &&
            Body.rms>.003 && Tail.rms<.001 && Last!=PCM);
        if(I==5)
        {
            const Levels From(PCM,StartAt,Rate/5),Home(PCM,int(.62f*Rate),Rate/10);
            TestTrue(TEXT("The thread closes from the caster's side into the listener"),
                From.width>.21 && Home.width<From.width*.5 && Home.rms>.005);
        }
        Reel.insert(Reel.end(),PCM.begin(),PCM.end());
        Last.swap(PCM);
    }
    double Milliseconds=0,Peak=0;
    TestTrue(TEXT("Ten keepers, one response and one shield per volley, no duplicate tails"),Volley(Milliseconds,Peak));
    AddInfo(FString::Printf(TEXT("Ten keepers / 20 volleys: 2 s of isolated Foley mixed in %.2f ms, peak %.3f"),
                            Milliseconds,Peak));
    TArray<uint8> Bytes;
    SerializeWaveFile(Bytes,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TestTrue(TEXT("Save seven isolated contacts"),IFileManager::Get().MakeDirectory(*Folder,true) &&
             FFileHelper::SaveArrayToFile(Bytes,*(Folder/TEXT("SpellContacts.wav"))));
    return !HasAnyErrors();
}
#endif
