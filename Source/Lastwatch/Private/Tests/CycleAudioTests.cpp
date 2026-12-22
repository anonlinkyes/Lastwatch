#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../GunCycle.h"
#include "../../RifleAudio.h"
#include "../../WeaponAudio.h"
#include "../../WeaponReports.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchCycleSound
{
    using namespace WatchRifleAudio;
    using FClip=TArray<int16>;

    static int32 Index(float Seconds) { return Channels*FMath::RoundToInt(Seconds*Rate); }

    struct FBandMeter
    {
        double Bass=0,Edge=0,Sum=0;
        int32 Peak=0;
        FBandMeter(const FClip& PCM,float From,float To)
        {
            double Body=0,Air=0;
            const int32 End=FMath::Min(PCM.Num(),Index(To));
            for(int32 I=Index(From);I+1<End;I+=2)
            {
                const double L=PCM[I],R=PCM[I+1];
                const double Mid=(L+R)*.5;
                // Mono here catches a side jet that disappears on a single
                // speaker, even if the headphone recording is bright.
                Body+=.0233*(Mid-Body);
                Air+=.3248*(Mid-Air);
                Bass+=Body*Body;
                Edge+=FMath::Square(Mid-Air);
                Sum+=L*L+R*R;
                Peak=FMath::Max3(Peak,FMath::Abs(int32(L)),FMath::Abs(int32(R)));
            }
        }
    };

    static void Add(FClip& To,const FClip& From,float At,float Gain)
    {
        const int32 Start=Index(At);
        if(To.Num()<Start+From.Num()) To.SetNumZeroed(Start+From.Num());
        for(int32 I=0;I<From.Num();++I)
            To[Start+I]=int16(FMath::Clamp(To[Start+I]+From[I]*Gain,-32767.f,32767.f));
    }

    static bool Export(const TCHAR* File,const FClip& PCM)
    {
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
        TArray<uint8> Bytes;
        SerializeWaveFile(Bytes,reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16),Channels,Rate);
        return !PCM.IsEmpty() && FBandMeter(PCM,0,20).Peak<32767 &&
            IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Bytes,*(Folder/File));
    }

    // Use the actual ammo debit, auto-reload, environment returns and
    // remote filter. Keep the take constant to isolate the action.
    static Watch::Reports::Plan Fire(int32 Id,int32 Count,FClip& Clip,bool bRemote=false,
                                     int32 Chamber=0,int32 Barrel=0,uint32 Variation=0)
    {
        Watch::Match World;
        World.setValley(1048);
        World.join(0);
        auto& P=World.players[0];
        P.weapon=Id;
        P.owned|=1<<Id;
        P.caliber=Chamber;
        P.barrel=Barrel;
        P.ammo=Count;
        P.magic.energy=0;
        if(bRemote)
        {
            World.join(1);
            World.players[1].x=P.x-5.f;
            P.shots=1;
        }
        if(!World.fire(0,0,0) || (P.reload>0)!=(Count==1)) return {};
        Watch::Reports::Mixer Bus;
        return Bus.render(World,0,bRemote ? 1:0,-90,bRemote ? 2:1,Variation,Clip);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReloadInterruption,"Lastwatch.Gameplay.Audio.ReloadInterruption",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReloadInterruption::RunTest(const FString&)
{
    // Exercise the same voice selection without requiring an audio device.
    struct FTestVoice
    {
        bool bValid=true, bPlaying=true;
        float Seconds=0.f, Target=1.f;
        FTestVoice* Get() { return bValid ? this : nullptr; }
        bool IsPlaying() const { return bPlaying; }
        void FadeOut(float Time,float Gain) { Seconds=Time; Target=Gain; }
    };
    FTestVoice ChannelsUnderTest[5];
    auto* Stages=ChannelsUnderTest+1;
    WatchRifleAudio::FadeReload(Stages);
    for(int32 I=0; I<3; ++I)
        TestTrue(TEXT("Overlapping mechanisms fade promptly to silence"),
            Stages[I].Seconds>0.f && Stages[I].Seconds<=.01f && Stages[I].Target==0.f);
    TestTrue(TEXT("Shot and hit channels remain audible"),
        ChannelsUnderTest[0].Target==1.f && ChannelsUnderTest[4].Target==1.f);
    Stages[0]=FTestVoice{};
    Stages[0].bValid=false;
    Stages[1]=FTestVoice{};
    Stages[1].bPlaying=false;
    WatchRifleAudio::FadeReload(Stages);
    TestTrue(TEXT("Missing and idle components are skipped"),Stages[0].Seconds==0.f && Stages[1].Seconds==0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReceiverSound,"Lastwatch.Gameplay.Audio.Receiver",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchReceiverSound::RunTest(const FString&)
{
    using namespace WatchCycleSound;
    namespace W=WatchWeaponAudio;
    FClip Bolt,Slide,Exchange;
    float Offset=0;
    for(int32 Id=0;Id<12;++Id)
    {
        const FString Label=FString::Printf(TEXT("Receiver %d "),Id);
        const auto Timing=Watch::GunCycle::timing(Id);
        const bool Stops=Id==1 || Id==3 || Id==4;
        FClip Cycling,Last;
        if(!TestTrue(Label+TEXT("real trigger and immediate empty reload"),
            Fire(Id,2,Cycling).rounds==1 && Fire(Id,1,Last).rounds==1 &&
            Last.Num()==Cycling.Num() && Last.Num()>Index(.62f))) return false;
        TestTrue(Label+TEXT("only the manual bolt and two slides hold on empty"),(Last!=Cycling)==Stops);
        if(Stops)
        {
            const int32 Before=Index(Timing.rear),After=Index(.52f);
            TestTrue(Label+TEXT("same ignition, ejection stroke and outdoor tail"),
                !FMemory::Memcmp(Last.GetData(),Cycling.GetData(),Before*sizeof(int16)) &&
                !FMemory::Memcmp(Last.GetData()+After,Cycling.GetData()+After,(Last.Num()-After)*sizeof(int16)));
            const float A=Timing.lock-Timing.jitter-.002f,B=Timing.lock+Timing.jitter+.014f;
            const auto Held=FBandMeter(Last,A,B),Closed=FBandMeter(Cycling,A,B);
            AddInfo(FString::Printf(TEXT("%s forward-stroke energy on empty %.3f of loaded"),
                *Label,Held.Sum/FMath::Max(1.,Closed.Sum)));
            TestTrue(Label+TEXT("no false chambering under the decaying report"),Held.Sum<Closed.Sum);
        }

        for(int32 Speed:{0,6,254})
        {
            const float Seconds=Watch::Arsenal::stats(Id,0,0,0,0,Speed).reload;
            FClip Reload;
            const FString Caption=Label+FString::Printf(TEXT("Handling %d "),Speed);
            for(int32 Stage=0;Stage<3;++Stage)
            {
                FClip Part;
                W::Motion(Id,0,0,Stage,Seconds,true,2,ReloadTimes[Stage],Part);
                if(!TestTrue(Caption+TEXT("clean end of each gesture"),
                    !Part.IsEmpty() && Part.Last()==0 && Part[Part.Num()-2]==0)) return false;
                Add(Reload,Part,Seconds*ReloadTimes[Stage],ReloadLevel);
                if(Stage==1)
                {
                    FClip Tactical,Delayed;
                    W::Motion(Id,0,0,Stage,Seconds,false,2,ReloadTimes[Stage],Tactical);
                    TestTrue(Caption+TEXT("rack only once when held open"),(Tactical!=Part)==Stops);
                    W::Motion(Id,0,0,Stage,Seconds,true,2,ReloadTimes[Stage]+.021f,Delayed);
                    const int32 Skip=Part.Num()-Delayed.Num();
                    TestTrue(Caption+TEXT("a late snapshot trims travel and keeps latch time"),
                        Delayed.Num()>48 && Delayed[0]==0 && FMath::Abs(Skip-Index(Seconds*.021f))<=2 &&
                        !FMemory::Memcmp(Delayed.GetData()+48,Part.GetData()+Skip+48,(Delayed.Num()-48)*sizeof(int16)));
                }
            }
            const bool Hinged=Watch::GunCycle::retained(Id);
            const auto Impact=[&](float Phase)
            {
                return FBandMeter(Reload,Seconds*Phase-.001f,Seconds*Phase+.008f).Peak;
            };
            TestTrue(Caption+TEXT("opening or draw, seat, and forward lock follow the visible rig"),
                Impact(Hinged ? .172f : Id==0 ? .295f : Id==1 ? .289f:.272f)>2400 &&
                Impact(Id==0 ? .62f:.59f)>3500 &&
                Impact(Hinged ? .838f : Id==0 ? .784f:.817f)>3500);
            if(Hinged) TestTrue(Caption+TEXT("extractor at case release"),Impact(Watch::GunCycle::OpenAction)>1600);
            TestTrue(Caption+TEXT("pouch moves under the main contacts"),
                FBandMeter(Reload,.36f*Seconds,.49f*Seconds).Peak>450 &&
                FBandMeter(Reload,0,Seconds).Peak<17200);
            if(Speed==0 && (Id==1 || Id==3))
            {
                auto& Reel=Id==1 ? Bolt:Slide;
                const float Second=Watch::Arsenal::get(Id).delay+.095f;
                Add(Reel,Cycling,0,ShotLevel);
                Add(Reel,Last,Second,ShotLevel);
                Add(Reel,Reload,Second,1.f);
            }
            if((Id==0 && Speed==0) || (Id==5 && Speed==6) || (Id==6 && Speed==0))
            {
                Add(Exchange,Reload,Offset,1.f);
                Offset+=Seconds+.08f;
            }
        }
    }

    FClip Pair,Empty;
    const auto LastPair=Fire(3,1,Empty,true);
    const auto NormalPair=Fire(3,2,Pair,true);
    const int32 Rear=2*(LastPair.first+LastPair.spacing)+Index(Watch::GunCycle::timing(3).rear);
    TestTrue(TEXT("Only the second of two recovered teammate shots locks open"),
        LastPair.rounds==2 && NormalPair.rounds==2 && Pair.Num()==Empty.Num() && Pair.Num()>Rear &&
        Pair!=Empty && !FMemory::Memcmp(Pair.GetData(),Empty.GetData(),Rear*sizeof(int16)));
    W::Motion(1,0,0,0,2.25f,false,0,.85f,Pair);
    TestTrue(TEXT("A fully missed gesture cannot replay on catch-up"),Pair.IsEmpty());
    W::Motion(12,0,0,0,1.6f,false,0,.1f,Empty);
    TestTrue(TEXT("Axe remains silent"),Empty.IsEmpty());
    TestTrue(TEXT("Loaded then final Saltglass round through bolt return"),Export(TEXT("SaltglassLock.wav"),Bolt));
    TestTrue(TEXT("Bellman pair and slide release"),Export(TEXT("BellmanLock.wav"),Slide));
    TestTrue(TEXT("Mercy, practiced cylinder and coach gun"),Export(TEXT("HandsAtWork.wav"),Exchange));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBarrelSound,"Lastwatch.Gameplay.Audio.Barrel",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchBarrelSound::RunTest(const FString&)
{
    using namespace WatchCycleSound;
    FClip Reel;
    for(int32 Id=0;Id<3;++Id)
    {
        double Weight[2]={},Treble[2][3]={};
        for(int32 Tube=0;Tube<3;++Tube)
            for(int32 Chamber=0;Chamber<2;++Chamber)
                for(int32 V=0;V<Variations;++V)
                {
                    FClip Shot;
                    const auto Capture=Fire(Id,2,Shot,false,Chamber,Tube,uint32(V));
                    if(!TestTrue(TEXT("Direct rifle and town paths"),Capture.rounds==1 && Capture.returns>=4 &&
                        Shot.Num()>Index(1.f) && FBandMeter(Shot,0,1.7f).Peak<=31200)) return false;
                    const FBandMeter Front(Shot,0,.017f),Body(Shot,.014f,.055f);
                    Weight[Chamber]+=Body.Bass;
                    Treble[Chamber][Tube]+=Front.Edge;
                    if(Id==0 && V==0) Add(Reel,Shot,.65f*(2*Tube+Chamber),ShotLevel);
                }
        AddInfo(FString::Printf(TEXT("Rifle %d .308 to 7.62 low-mid energy %.2f, mono short/long edge %.2f / %.2f"),Id,
            Weight[0]/FMath::Max(1.,Weight[1]),
            Treble[0][2]/FMath::Max(1.,Treble[0][1]),Treble[1][2]/FMath::Max(1.,Treble[1][1])));
        TestTrue(TEXT("The heavier chamber sustains more body through its first reflections"),Weight[0]>1.1*Weight[1]);
        for(const auto& Spectrum:Treble)
            TestTrue(TEXT("Short muzzle retains its edge on a mono speaker"),
                Spectrum[2]>1.15*Spectrum[1] && Spectrum[2]>Spectrum[0] && Spectrum[0]>Spectrum[1]);
    }
    TestTrue(TEXT("Paired chamberings on standard, long, short barrels in Mercy"),
        Export(TEXT("TownRifles.wav"),Reel));
    return true;
}

#endif
