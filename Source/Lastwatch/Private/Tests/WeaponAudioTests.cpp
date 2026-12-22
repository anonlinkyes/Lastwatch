#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Arsenal.h"
#include "../../RifleAudio.h"
#include "../../Road.h"
#include "../../WeaponAudio.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchArsenalAudioChecks
{
    struct FMeter
    {
        double Rms = 0, Width = 0;
        int32 Peak = 0;
        uint32 Fingerprint = 2166136261u;
        explicit FMeter(const TArray<int16>& PCM)
        {
            for (int32 I=0; I+1<PCM.Num(); I+=2)
            {
                const double L = PCM[I], R = PCM[I+1];
                Rms += L*L+R*R;
                Width += (L-R)*(L-R);
                Peak = FMath::Max3(Peak,FMath::Abs(int32(L)),FMath::Abs(int32(R)));
                Fingerprint = (Fingerprint ^ uint16(PCM[I])) * 16777619u;
            }
            Width = FMath::Sqrt(.5*Width/FMath::Max(1.,Rms));
            Rms = FMath::Sqrt(Rms/FMath::Max(1,PCM.Num()))/32768.;
        }

        bool IsClean(const TArray<int16>& PCM) const
        {
            return PCM.Num()>=WatchRifleAudio::Rate && PCM.Num()%2==0 &&
                   !PCM[0] && !PCM[1] && !PCM.Last() && !PCM[PCM.Num()-2] && Rms>.003 && Rms<.19 &&
                   Width>.01 && Peak>2500 && Peak<30000;
        }
    };

    static bool Export(const FString& Name, TArray<int16> Samples, float Gain)
    {
        for (auto& X:Samples) X = int16(Gain*X);
        TArray<uint8> Wav;
        SerializeWaveFile(Wav,reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2,
                          WatchRifleAudio::Channels,WatchRifleAudio::Rate);
        return FFileHelper::SaveArrayToFile(Wav,*Name);
    }

    struct FSlice
    {
        double L=0, R=0, Edge=0;
        double Brightness() const { return Edge/FMath::Max(1.,L+R); }
        explicit FSlice(const TArray<int16>& PCM,int32 FromMs,int32 ToMs)
        {
            const int32 Stop=FMath::Min(PCM.Num(),ToMs*(WatchRifleAudio::Rate/1000)*2);
            for (int32 I=FromMs*(WatchRifleAudio::Rate/1000)*2; I+1<Stop; I+=2)
            {
                L+=FMath::Square(double(PCM[I]));
                R+=FMath::Square(double(PCM[I+1]));
                if (I>1) Edge+=FMath::Square(double(PCM[I])-PCM[I-2])+FMath::Square(double(PCM[I+1])-PCM[I-1]);
            }
        }
    };

    // Comparison reels use the exact cache entries, blend levels and reload
    // timing of gameplay. Leave the decaying valley intact under the next cue.
    static void Place(TArray<int16>& Reel,float Start,const TArray<int16>& Cue,float Gain)
    {
        const int32 At=FMath::RoundToInt(Start*WatchRifleAudio::Rate)*2;
        if (Reel.Num()<At+Cue.Num()) Reel.SetNumZeroed(At+Cue.Num());
        for (int32 I=0; I<Cue.Num(); ++I)
            Reel[At+I]=int16(FMath::Clamp(Reel[At+I]+Gain*Cue[I],-32767.f,32767.f));
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchArsenalAudioTest, "Lastwatch.Gameplay.ArsenalAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchArsenalAudioTest::RunTest(const FString&)
{
    using namespace WatchArsenalAudioChecks;
    using WatchWeaponAudio::Take;
    const FString Folder = FPaths::ProjectSavedDir() / TEXT("Checks/Audio");
    if (!IFileManager::Get().MakeDirectory(*Folder,true)) return false;
    TArray<int16> Scratch;
    TSet<uint32> Voices;
    TSet<uint32> Actions;
    TArray<int16> Nearby, Distant, RangeReel, LoadReel, BoreReel;
    double LongEdge=0, ShortEdge=0;
    float RangeTime=.1f;
    for (int32 Id=0; Id<Watch::Arsenal::Count; ++Id)
    {
        const auto& Gun = Watch::Arsenal::get(Id);
        const auto& Dry = Take(Id,0,0,0,0,Scratch);
        const FMeter Meter(Dry);
        const FString Label = UTF8_TO_TCHAR(Gun.name);
        TestTrue(Label+TEXT(" stereo, gain and release"),Meter.IsClean(Dry));
        TestFalse(Label+TEXT(" unique attack"),Voices.Contains(Meter.Fingerprint));
        Voices.Add(Meter.Fingerprint);
        TestTrue(Label+TEXT(" varies between shots"),Dry!=Take(Id,0,0,0,1,Scratch) && Dry!=Take(Id,0,0,0,2,Scratch));
        TestTrue(Label+TEXT(" barrel only changes firearms"),(Dry!=Take(Id,0,2,0,0,Scratch))!=Watch::Arsenal::melee(Id));
        TestTrue(Label+TEXT(" alternate chambering only on rifles"),
                 (Dry!=Take(Id,1,0,0,0,Scratch))==(Gun.family==Watch::Arsenal::Family::Rifle));
        if (Id==0) TestTrue(TEXT("Starter retains original report"),Dry==WatchRifleAudio::Report(0,0,0));

        if (Watch::Arsenal::melee(Id))
        {
            TestTrue(Label+TEXT(" has no magazine"),WatchWeaponAudio::Reload(Id,0,0,0).IsEmpty());
        }
        else
        {
            for (int32 Stage=0; Stage<3; ++Stage)
            {
                const auto& Cue=WatchWeaponAudio::Reload(Id,0,0,Stage);
                const FMeter Action(Cue);
                TestTrue(Label+TEXT(" audible, finite mechanical cue"),!Cue.IsEmpty() && !Cue.Last() &&
                        Action.Peak>3800 && Action.Peak<=30000 && Action.Width>.005);
                TestFalse(Label+TEXT(" unique mechanism and contact"),Actions.Contains(Action.Fingerprint));
                Actions.Add(Action.Fingerprint);
                TestTrue(Label+TEXT(" chamber only changes rifle reload"),
                    (Cue!=WatchWeaponAudio::Reload(Id,1,0,Stage))==(Gun.family==Watch::Arsenal::Family::Rifle));
            }
            const auto& Long=Take(Id,0,1,0,0,Scratch);
            const auto& Short=Take(Id,0,2,0,0,Scratch);
            LongEdge+=FSlice(Long,0,15).Brightness();
            ShortEdge+=FSlice(Short,0,15).Brightness();
            // 3.43 and 27.44 metres correspond to 10 and 80 ms of travel.
            WatchWeaponAudio::Remote(Dry,Id,0,0,3.43f,-.79f,Nearby);
            WatchWeaponAudio::Remote(Dry,Id,0,0,27.44f,.79f,Distant);
            const FSlice Before(Distant,0,80), Close(Nearby,10,35), Far(Distant,80,105);
            TestTrue(Label+TEXT(" opposing direct arrivals and loss of treble with range"),
                Before.L+Before.R==0 && Close.L>2.*Close.R && Far.R>2.*Far.L &&
                Far.L+Far.R<Close.L+Close.R && Far.Brightness()<Close.Brightness());
            if (Id==3 || Id==6 || Id==9)
            {
                Place(RangeReel,RangeTime,Nearby,WatchRifleAudio::ShotLevel);
                Place(RangeReel,RangeTime+.91f,Distant,WatchRifleAudio::ShotLevel);
                RangeTime+=2.f;
            }
        }

        const auto& Charged = Take(Id,0,0,Gun.element,0,Scratch);
        TestTrue(Label+TEXT(" imbue follows the actual trigger"),(Dry!=Charged)==(Gun.element!=0));
        TestTrue(Label+TEXT(" mix headroom"),FMeter(Charged).IsClean(Charged));
        AddInfo(FString::Printf(TEXT("%s | RMS %.4f | peak %.4f"),*Label,Meter.Rms,Meter.Peak/32768.));
        TestTrue(Label+TEXT(" preview"),Export(Folder/FString::Printf(TEXT("Weapon-%02d.wav"),Id),
                                             Charged,WatchRifleAudio::ShotLevel));
    }
    // Reuse the same buffers in both directions, like the live scene.
    // Travel time and atmospheric loss must continue past the firing range.
    {
        const auto& Source=Take(0,0,0,0,0,Scratch);
        WatchWeaponAudio::Remote(Source,0,0,0,68.6f,-.8f,Nearby);
        WatchWeaponAudio::Remote(Source,0,0,0,137.2f,.8f,Distant);
        const FSlice Quiet(Distant,0,400), Mid(Nearby,200,235), Gorge(Distant,400,435);
        TestTrue(TEXT("A shot across the gorge takes 400 ms and loses level beyond 70 m"),
            Quiet.L+Quiet.R==0 && Mid.L>2.*Mid.R && Gorge.R>2.*Gorge.L &&
            Gorge.L+Gorge.R>0 && Gorge.L+Gorge.R<Mid.L+Mid.R);
        constexpr float Span=Watch::Road::End+6.f; // from the road limit to the west fence
        WatchWeaponAudio::Remote(Source,0,0,0,Span,0,Distant);
        const int32 Delay=FMath::RoundToInt(Span/343.f*WatchRifleAudio::Rate);
        TestEqual(TEXT("The complete path retains the full report and tail"),Distant.Num(),Source.Num()+2*Delay);
        WatchWeaponAudio::Remote(Source,0,0,0,-1.f,0,Distant);
        TestTrue(TEXT("Invalid positions leave no stale arrival"),Distant.IsEmpty());
    }
    for (int32 Id=0; Id<Watch::Resonance::SpellCount; ++Id)
    {
        const auto& PCM = WatchWeaponAudio::Spell(Id,0);
        const FMeter Meter(PCM);
        const FString Label = UTF8_TO_TCHAR(Watch::Resonance::spell(Id).name);
        TestTrue(Label+TEXT(" audible with headroom"),Meter.IsClean(PCM));
        TestFalse(Label+TEXT(" distinct spell"),Voices.Contains(Meter.Fingerprint));
        Voices.Add(Meter.Fingerprint);
        TestTrue(Label+TEXT(" independent cast"),PCM!=WatchWeaponAudio::Spell(Id,1));
        AddInfo(FString::Printf(TEXT("%s | RMS %.4f | peak %.4f"),*Label,Meter.Rms,Meter.Peak/32768.));
        TestTrue(Label+TEXT(" preview"),Export(Folder/FString::Printf(TEXT("Spell-%02d.wav"),Id),
                                             PCM,WatchWeaponAudio::CastLevel));
    }

    TestTrue(TEXT("Brighter short barrels across the arsenal"),ShortEdge>LongEdge);
    TestTrue(TEXT("Reject nonexistent reloads"),WatchWeaponAudio::Reload(-1,0,0,0).IsEmpty() &&
             WatchWeaponAudio::Reload(0,0,0,3).IsEmpty());
    for (int32 C=0; C<2; ++C)
        for (int32 B=0; B<3; ++B)
            Place(BoreReel,.1f+3.07f*C+.88f*B,Take(0,C,B,0,0,Scratch),WatchRifleAudio::ShotLevel);
    float LoadTime=0;
    for (int32 Id:{3,5,6,9})
    {
        const float Seconds=Watch::Arsenal::get(Id).reload;
        for (int32 Stage=0; Stage<3; ++Stage)
            Place(LoadReel,LoadTime+Seconds*WatchRifleAudio::ReloadTimes[Stage],
                  WatchWeaponAudio::Reload(Id,0,0,Stage),WatchRifleAudio::ReloadLevel);
        LoadTime+=Seconds+.09f;
    }
    TestTrue(TEXT("Comparison headroom"),FMeter(RangeReel).Peak<32767 && FMeter(LoadReel).Peak<32767 &&
             FMeter(BoreReel).Peak<32767);
    TestTrue(TEXT("Rifle chamber and barrel comparison"),Export(Folder/TEXT("BoreComparison.wav"),BoreReel,1.f));
    TestTrue(TEXT("Pistol, coach gun, SMG near and far"),Export(Folder/TEXT("YardPerspectives.wav"),RangeReel,1.f));
    TestTrue(TEXT("Box, cylinder, breech and SMG reloads"),Export(Folder/TEXT("ReloadActions.wav"),LoadReel,1.f));

    constexpr int32 Auto = 10;
    const auto& Rapid = Watch::Arsenal::get(Auto);
    const int32 Interval = FMath::RoundToInt(Rapid.delay*WatchRifleAudio::Rate)*2;
    const int32 Length = Take(Auto,0,0,0,0,Scratch).Num();
    TArray<int16> Burst;
    Burst.SetNumZeroed(7*Interval+Length);
    for (int32 I=0; I<8; ++I)
    {
        const auto& Shot = Take(Auto,0,0,Rapid.element,I%3,Scratch);
        for (int32 J=0; J<Shot.Num(); ++J)
        {
            auto& X = Burst[I*Interval+J];
            X = int16(FMath::Clamp(X+Shot[J]*WatchRifleAudio::ShotLevel,-32767.f,32767.f));
        }
    }
    TestTrue(TEXT("An eight-shot Sleet burst has headroom"),FMeter(Burst).Peak<32767);
    TestTrue(TEXT("Burst preview"),Export(Folder/TEXT("SleetBurst.wav"),Burst,1.f));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRemoteSpellAudioTest,"Lastwatch.Gameplay.RemoteSpellAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRemoteSpellAudioTest::RunTest(const FString&)
{
    using namespace WatchArsenalAudioChecks;
    using WatchWeaponAudio::SpatialCast;
    // An ally 3.43 m to our right strikes a target 3.43 m to our left.
    // The two leading paths each take 10 ms, but have opposite bearings.
    const FVector Eye=FVector::ZeroVector, Ally(0,343,0), Target(0,-343,0), Far(0,2744,0), Outside(0,3600,0);
    TArray<int16> Dry,Hit,Turned,Distant,Contact,Other,Reel;
    for (int32 Id=0;Id<Watch::Resonance::SpellCount;++Id)
    {
        const auto& Art=Watch::Resonance::spell(Id);
        const FString Label=UTF8_TO_TCHAR(Art.name);
        SpatialCast(Id,0,Ally,Target,false,Eye,0,0,Dry);
        SpatialCast(Id,0,Ally,Target,true,Eye,0,0,Hit);
        SpatialCast(Id,0,Ally,Target,false,Eye,180,0,Turned);
        SpatialCast(Id,0,Far,Target,false,Eye,0,0,Distant);
        SpatialCast(Id,1,Ally,Target,false,Eye,0,0,Other);
        const FSlice Before(Dry,0,10), Right(Dry,10,118), Left(Turned,10,118);
        const FMeter NearLevel(Dry),HitLevel(Hit),FarLevel(Distant);
        TestTrue(Label+TEXT(" hand delay and head rotation"),
            Before.L+Before.R==0 && Right.R>2*Right.L && Left.L>2*Left.R);
        TestTrue(Label+TEXT(" variations, distance loss, restrained peak"),
            Dry!=Other && NearLevel.Peak>500 && FarLevel.Rms>0 &&
            FarLevel.Rms<.42*NearLevel.Rms && HitLevel.Peak<26000);
        if (Art.element==0) TestTrue(Label+TEXT(" no impact for a ward"),Dry==Hit);
        else
        {
            const int32 ContactMs=Art.element==3 ? 126 : 186;
            if (!TestEqual(Label+TEXT(" single combined voice"),Hit.Num(),Dry.Num())) return false;
            Contact.SetNumUninitialized(Dry.Num());
            for (int32 I=0;I<Hit.Num();++I) Contact[I]=int16(int32(Hit[I])-int32(Dry[I]));
            const FSlice Quiet(Contact,0,ContactMs+10), Arrival(Contact,ContactMs+10,ContactMs+92);
            TestTrue(Label+TEXT(" impact at the victim after the visible travel"),
                Quiet.L+Quiet.R==0 && Arrival.L>2*Arrival.R && FMeter(Contact).Peak>300);

            // The observer may be close to the victim but far from the
            // caster. A partly elapsed visual event shortens only its wait.
            SpatialCast(Id,0,Outside,Target,true,Eye,0,.058f,Other);
            const FSlice Earlier(Other,0,ContactMs-48), Shifted(Other,ContactMs-48,ContactMs+16);
            TestTrue(Label+TEXT(" late snapshot retains a nearby impact"),
                Earlier.L+Earlier.R==0 && Shifted.L>2*Shifted.R);
        }
        SpatialCast(Id,0,Outside,Target,false,Eye,0,0,Other);
        TestTrue(Label+TEXT(" no distant response on a miss"),Other.IsEmpty());
        if (Id<4 || Id==8) Place(Reel,.08f+Art.element*1.84f,Hit,WatchWeaponAudio::CastLevel);
    }
    SpatialCast(-1,0,Ally,Target,true,Eye,0,0,Other);
    TestTrue(TEXT("Reject unknown spell"),Other.IsEmpty());
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TestTrue(TEXT("Remote casting and contact comparison"),IFileManager::Get().MakeDirectory(*Folder,true) &&
        Export(Folder/TEXT("RemoteCasts.wav"),Reel,1.f));
    return !HasAnyErrors();
}
#endif
