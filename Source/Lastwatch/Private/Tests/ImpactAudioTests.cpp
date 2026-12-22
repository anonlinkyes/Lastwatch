#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "FoleyScenarios.h"
#include "../../ImpactAudio.h"
#include "../../RifleAudio.h"
#include "../../WeaponAudio.h"
#include "../../WatchCollision.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMaterialImpacts,"Lastwatch.Gameplay.Audio.MaterialImpacts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchMaterialImpacts::RunTest(const FString&)
{
    namespace A=Watch::ImpactAudio;
    using Surface=Watch::Collision::Material;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;
    constexpr int32 Hz=A::Rate;
    static_assert(Hz==WatchRifleAudio::Rate && Hz==Watch::Foley::Rate);
    Watch::Match World;
    World.setValley(1048);
    const FVector Centre=FVector::ZeroVector;
    const FVector Normal(-1,0,0);
    const auto Cue=[&](Surface Material, int32 Id=0,float Yaw=0,float Meters=4,bool bLocal=true)
    {
        const FVector At(100.*Meters,0,0);
        return A::locate(Id,Material,bLocal ? Centre:At-FVector(1600,0,0),At,Normal,Centre,Yaw,bLocal,World);
    };
    const auto One=[](const A::Strike& Input)
    {
        A::Batch Output;
        Output.add(Input);
        return Output;
    };
    const auto Render=[](const A::Batch& Input,int32 Block=1024)
    {
        A::Mixer Bank;
        Samples PCM(2*A::Rate);
        Bank.feed(Input);
        for(int32 Offset=0;Offset<A::Rate;Offset+=Block)
            Bank.mix(PCM.data()+2*Offset,FMath::Min(Block,A::Rate-Offset));
        return PCM;
    };
    const auto First=[](const Samples& PCM,int32 Ear)
    {
        for(int32 I=Ear;I<int32(PCM.size());I+=2) if(PCM[I]) return I/2;
        return -1;
    };
    const auto Energy=[](const Samples& PCM,int32 Ear)
    {
        double Sum=0;
        for(int32 I=Ear;I<int32(PCM.size());I+=2) Sum+=double(PCM[I])*PCM[I];
        return Sum;
    };
    const auto Wood=Cue(Surface::Wood);
    const auto Iron=Cue(Surface::Metal);
    const auto Rock=Cue(Surface::Stone);
    const auto Ice=Cue(Surface::Ice);
    const auto Earth=Cue(Surface::Ground);
    const auto Sand=Cue(Surface::Sand);
    const auto Cloth=Cue(Surface::Cloth);
    const auto Pin=Cue(Surface::Cloth,12,0,1.6f);
    const auto Vein=World.map.works[Watch::Reclaim::Vein];
    const FVector Ore(100.*Vein.x,100.*Vein.y,70.);
    const auto Shale=A::locate(0,Surface::Stone,Ore-FVector(400,0,0),Ore,Normal,Ore-FVector(400,0,0),0,true,World);
    TestTrue(TEXT("Local direct path includes flight and return, the axe has only a return"),
        FMath::Abs(Wood.delay-FMath::RoundToInt(Hz*(4.f/810.f+4.f/343.f)))<=1 &&
        FMath::Abs(Pin.delay-FMath::RoundToInt(Hz*1.6f/343.f))<=1);
    TestTrue(TEXT("A worked ore face and a masonry block are distinct"),
        Rock.material==A::Face::Masonry && Shale.material==A::Face::Shale);

    World.gates[1]=120;
    const auto Plank=Watch::Collision::sweep(World,6,0,.53f,5,0,0);
    const auto Lip=Watch::Collision::sweep(World,6,0,.76f,5,0,0);
    const auto SurfaceAt=[&](const Watch::Collision::Hit& Query,double Height)
    {
        const FVector Shot(600,0,Height);
        return A::locate(0,Query.material,Shot,Shot+FVector(500.*Query.fraction,0,0),
                         FVector(Query.nx,Query.ny,Query.nz),Shot,0,true,World);
    };
    TestTrue(TEXT("World sweep routes the gate face and reinforcement to separate material voices"),
        SurfaceAt(Plank,53).material==A::Face::Timber && SurfaceAt(Lip,76).material==A::Face::Iron);

    const auto Timber=Render(One(Wood));
    const auto Metal=Render(One(Iron));
    const auto Canvas=Render(One(Cloth));
    TestTrue(TEXT("No sound precedes the signal and a centered listener hears both ears together"),
        First(Timber,0)>=Wood.delay && First(Timber,0)<Wood.delay+8 && First(Timber,1)==First(Timber,0) &&
        Energy(Timber,0)==Energy(Timber,1));
    // Compare decay a quarter second after contact. Using trigger time
    // includes the flight and return delay in the plank's 246 ms tail.
    TestTrue(TEXT("Iron fitting rings past the last splinters"),
        Levels(Metal,Iron.delay+Hz/4).peak>8 && Levels(Timber,Wood.delay+Hz/4).peak==0);
    TestTrue(TEXT("Contact timing and timbre survive arbitrary audio block sizes"),
        Timber==Render(One(Wood),231) && Metal==Render(One(Iron),79));
    const auto Near=Cue(Surface::Metal,0,-90,2,false);
    const auto Far=Cue(Surface::Metal,0,-90,20,false);
    const auto Behind=Cue(Surface::Metal,0,180,2,false);
    const auto Right=Render(One(Near));
    const auto Left=Render(One(Cue(Surface::Metal,0,90,2,false)));
    const auto Distant=Render(One(Far));
    TestTrue(TEXT("A peer's report comes from the struck surface. Turning around reverses ear order and level"),
        Near.pan>.98f && First(Right,1)==First(Left,0) && First(Right,0)-First(Right,1)>=25 &&
        First(Left,1)-First(Left,0)>=25 && Energy(Right,1)>3*Energy(Right,0) &&
        Energy(Left,0)>3*Energy(Left,1));
    TestTrue(TEXT("Delay includes a remote 16 m flight and distance from contact to observer"),
        FMath::Abs(Near.delay-FMath::RoundToInt(Hz*(16.f/810.f+2.f/343.f)))<=1 &&
        FMath::Abs(First(Distant,1)-First(Right,1)-Hz*18.f/343.f)<5 &&
        Levels(Distant).rms<.5*Levels(Right).rms && Behind.brightness<Near.brightness);
    TestTrue(TEXT("Melee canvas cut, pistol, buckshot, SMG and repeater contacts differ"),
        Canvas!=Render(One(Cue(Surface::Cloth,12))) &&
        Timber!=Render(One(Cue(Surface::Wood,3))) && Timber!=Render(One(Cue(Surface::Wood,6))) &&
        Render(One(Cue(Surface::Wood,3)))!=Render(One(Cue(Surface::Wood,9))));

    A::Batch Empty;
    Empty.add(Cue(Surface::None));
    Empty.add(Cue(Surface::Wood,21));
    Empty.add(Cue(Surface::Metal,0,0,35));
    Empty.add(Cue(Surface::Cloth,0,0,0));
    TestTrue(TEXT("No material, nonexistent weapon, out of range and degenerate paths are silent"),
        !Empty.count && Levels(Render(Empty)).peak==0);
    A::Mixer Busy;
    A::Batch Volley;
    for(int32 I=0;I<10;++I) Volley.add(Near);
    for(int32 I=0;I<3;++I) Busy.feed(Volley);
    TestTrue(TEXT("Remote players leave room for the local attack"),Busy.active()==7);
    Volley.add(Wood);
    int32 Kept=0;
    for(const auto& Item:Volley.hits) if(Item.local) ++Kept;
    Busy.feed(Volley);
    Samples Burst(2*Hz);
    Busy.mix(Burst.data(),Hz);
    TestTrue(TEXT("Local attack survives crowding, voices retire and field peaks remain bounded"),
        Kept==1 && Volley.count==A::Batch::Limit && Busy.active()==0 &&
        Levels(Burst).peak>200 && Levels(Burst).peak<8000);
    Busy.feed(One(Wood));
    Busy.feed(Empty,true);
    const auto Control=Burst;
    Busy.mix(Burst.data(),Hz);
    TestTrue(TEXT("Travel discards old echoes, leaving existing field audio untouched"),Control==Burst);
    Busy.feed(One(Wood));
    Busy.mix(Burst.data(),Hz);
    TestTrue(TEXT("Existing ambience and new contacts share one stream"),Burst!=Control &&
        std::equal(Burst.begin(),Burst.begin()+Wood.delay*2,Control.begin()));

    // Two listening references. Keep native playback headroom on both.
    // First, separated strikes. Then known muzzle reports mixed at their
    // in-game gain, to check that the return sits behind the weapon.
    Samples Solo,Reports;
    A::Mixer Reel;
    for(const auto& Event:{Wood,Iron,Shale,Rock,Ice,Earth,Sand,Cloth,Pin,Near,Far})
    {
        const auto Offset=Solo.size();
        Solo.resize(Offset+2*Hz);
        Reel.feed(One(Event));
        Reel.mix(Solo.data()+Offset,Hz);
        const Levels Read(Solo,int32(Offset/2),Hz);
        TestTrue(TEXT("Audible isolated strike with remaining headroom"),Read.peak>40 && Read.peak<8000);
    }
    TArray<int16> Scratch;
    for(const auto& Event:{Cue(Surface::Wood,0,0,5),Cue(Surface::Metal,3,0,7),
                           Cue(Surface::Cloth,0,0,9),Pin,Cue(Surface::Stone,6,0,12)})
    {
        const auto& PCM=WatchWeaponAudio::Take(Event.weapon,0,0,0,0,Scratch);
        const auto Offset=Reports.size();
        Reports.resize(Offset+4*Hz);
        Reel.feed(One(Event));
        Reel.mix(Reports.data()+Offset,2*Hz);
        for(int32 I=0;I<FMath::Min(4*Hz,PCM.Num());++I)
        {
            const float Out=Reports[Offset+I]+PCM[I]*WatchRifleAudio::ShotLevel;
            Reports[Offset+I]=int16(FMath::Clamp(Out,-32767.f,32767.f));
        }
    }
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    const auto Save=[&](const Samples& Data,const TCHAR* Name)
    {
        TArray<uint8> Wav;
        SerializeWaveFile(Wav,reinterpret_cast<const uint8*>(Data.data()),int32(Data.size()*sizeof(int16)),2,Hz);
        return FFileHelper::SaveArrayToFile(Wav,*(Folder/Name));
    };
    TestTrue(TEXT("Two studio references, no output device"),
        IFileManager::Get().MakeDirectory(*Folder,true) &&
        Save(Solo,TEXT("YardSurfaces.wav")) && Save(Reports,TEXT("YardReports.wav")));
    AddInfo(FString::Printf(TEXT("YardSurfaces.wav peak %.3f, YardReports.wav peak %.3f. Remote iron near %.5f RMS, far %.5f."),
        Levels(Solo).peak/32768.,Levels(Reports).peak/32768.,Levels(Right).rms,Levels(Distant).rms));
    return !HasAnyErrors();
}
#endif
