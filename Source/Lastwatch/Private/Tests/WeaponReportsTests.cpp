#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WeaponReports.h"
#include "../../RifleAudio.h"
#include "../../LandscapeRegions.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Watch::Reports::Checks
{
    using WatchRifleAudio::Rate;
    using Samples=TArray<int16>;
    int32 First(const Samples& data,int32 ear)
    {
        for(int32 i=ear;i<data.Num();i+=2) if(data[i]) return i/2;
        return -1;
    }
    int32 Peak(const Samples& data)
    {
        int32 peak=0;
        for(int16 x:data) peak=FMath::Max(peak,FMath::Abs(int32(x)));
        return peak;
    }
    double Energy(const Samples& data,int32 start,int32 length,int32 ear=1)
    {
        double sum=0;
        const int32 end=FMath::Min(2*(start+length),data.Num());
        for(int32 i=2*start+ear;i<end;i+=2) sum+=double(data[i])*data[i];
        return sum;
    }
    bool Export(const TCHAR* file,const Samples& data)
    {
        const FString folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
        TArray<uint8> bytes;
        SerializeWaveFile(bytes,reinterpret_cast<const uint8*>(data.GetData()),data.Num()*sizeof(int16),2,Rate);
        return IFileManager::Get().MakeDirectory(*folder,true) && FFileHelper::SaveArrayToFile(bytes,*(folder/file));
    }
    void Append(Samples& reel,const Samples& part)
    {
        const int32 start=reel.AddUninitialized(part.Num());
        for(int32 i=0;i<part.Num();++i) reel[start+i]=int16(part[i]*WatchRifleAudio::ShotLevel);
        reel.AddZeroed(2*Rate/7);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGunReports,"Lastwatch.Gameplay.Audio.GunReports",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGunReports::RunTest(const FString&)
{
    using namespace Watch::Reports::Checks;
    namespace G=Watch::Reports;
    namespace R=Watch::Regions;
    Watch::Match State;
    State.setValley(1048);
    State.join(0);
    auto& Local=State.players[0];
    G::Mixer Mix;
    Samples Town,Trees,Snow,Sand,Coast,Gorge,Second;
    const auto Capture=[&](R::Biome Region,float X,float Y,float Yaw,Samples& To)
    {
        State.seed=R::select(1048,Region);
        Local.x=X;
        Local.y=Y;
        ++Local.shots;
        State.clock+=1.f;
        return Mix.render(State,0,0,Yaw,1,0,To);
    };
    const auto Court=Capture(R::Autumn,1.7f,0,0,Town);
    const auto Side=Capture(R::Autumn,1.7f,2,180,Second);
    TestTrue(TEXT("A step toward the north timbers shortens the path, a turn swaps the loud ear"),
        Court.country==G::Country::Town && Court.returns>=4 && Side.taps[1].right<Court.taps[1].right-360 &&
        Court.taps[1].gainR>Court.taps[1].gainL && Side.taps[1].gainL>Side.taps[1].gainR);
    State.gates[1]=60;
    const auto Wood=Capture(R::Autumn,1.7f,0,0,Second);
    Samples Iron;
    State.gates[1]=120;
    const auto Cap=Capture(R::Autumn,1.7f,0,0,Iron);
    TestTrue(TEXT("An installed gate adds a path, iron changes its bandwidth"),
        Wood.returns==Court.returns+1 && Wood.taps[4].tone==G::Colour::Wood &&
        Cap.taps[4].tone==G::Colour::Hard && Second!=Town && Second!=Iron);
    State.gates[1]=0;
    const auto Grove=Capture(R::Autumn,26,0,0,Trees);
    const auto Frost=Capture(R::Boreal,26,0,0,Snow);
    const auto Flats=Capture(R::Desert,26,0,0,Sand);
    const auto Beach=Capture(R::Island,26,0,0,Coast);
    const auto Cut=Capture(R::Autumn,68,Watch::Road::center(68),0,Gorge);
    TestTrue(TEXT("The same shooter hears distinct open ground, shoreline and stone cut"),
        Grove.country==G::Country::Trees && Frost.country==G::Country::Snow &&
        Flats.country==G::Country::Sand && Beach.country==G::Country::Shore && Cut.country==G::Country::Gorge &&
        Cut.returns>Beach.returns && Beach.returns>Flats.returns && Snow!=Trees && Coast!=Sand);
    Samples Reel;
    for(const auto* Audio:{&Town,&Trees,&Snow,&Sand,&Coast,&Gorge})
    {
        TestTrue(TEXT("Room changes preserve the direct muzzle onset and headroom"),
            Audio->Num()==Town.Num() && Audio->Num()>Rate*2 &&
            !FMemory::Memcmp(Audio->GetData(),Town.GetData(),Rate/250*2*sizeof(int16)) &&
            Peak(*Audio)>8000 && Peak(*Audio)<=31200);
        Append(Reel,*Audio);
    }
    const double Dry=Energy(Sand,Rate/2,Rate/2);
    const double Wet=Energy(Gorge,Rate/2,Rate/2);
    TestTrue(TEXT("Hard ridges return appreciably more late energy than open sand"),
        Dry>0 && Wet>10*Dry && Energy(Coast,Rate/2,Rate/2)>2*Dry && Energy(Snow,Rate/2,Rate/2)<Energy(Trees,Rate/2,Rate/2));
    AddInfo(FString::Printf(TEXT("Repeater, late energy ratio gorge to sand %.2f, early paths %d vs %d"),
        Wet/FMath::Max(1.,Dry),Cut.returns,Flats.returns));
    TestTrue(TEXT("Native-rate location reel"),Export(TEXT("FieldReports.wav"),Reel));

    State.join(1);
    Local.x=1.7f; Local.y=0;
    auto& Friend=State.players[1];
    Friend.x=Local.x+4.f; Friend.y=0; Friend.weapon=10; Friend.shots=3;
    Samples Right,Left,Single,Charged;
    const auto Volley=Mix.render(State,1,0,-90,3,7,Right);
    Mix.reset();
    const auto Turn=Mix.render(State,1,0,90,3,7,Left);
    Mix.reset();
    Mix.render(State,1,0,-90,1,7,Single);
    const int32 Last=Volley.first+2*Volley.spacing;
    TestTrue(TEXT("Three Sleet rounds separated by the actual cyclic interval"),
        Volley.rounds==3 && Turn.rounds==3 && Volley.spacing==FMath::RoundToInt(Rate*.066f) &&
        Last<=int32(Rate*.22f) && Right.Num()>Single.Num() &&
        Energy(Right,Last,280)>4*Energy(Single,Last,280));
    TestTrue(TEXT("A quarter-turn either way flips the direct arrival and head shadow"),
        First(Right,0)-First(Right,1)>24 && First(Left,1)-First(Left,0)>24 &&
        Energy(Right,0,420,1)>3*Energy(Right,0,420,0) && Energy(Left,0,420,0)>3*Energy(Left,0,420,1));
    Mix.reset();
    Friend.lastRound=2;
    const auto Iced=Mix.render(State,1,0,-90,3,7,Charged);
    TestTrue(TEXT("The last observed infusion is never replayed on earlier rounds"),
        Iced.rounds==3 && Charged.Num()==Right.Num() && Charged!=Right &&
        !FMemory::Memcmp(Charged.GetData(),Right.GetData(),2*Last*sizeof(int16)));
    Samples Next;
    TestTrue(TEXT("Identical update cannot trigger a second volley"),
        Mix.render(State,1,0,-90,3,7,Next).rounds==0 && Next.IsEmpty());
    State.clock+=.066f; ++Friend.shots;
    const auto Follow=Mix.render(State,1,0,-90,1,10,Next);
    TestTrue(TEXT("The next packet does not stack an onset on a recovered round"),
        Volley.spacing+Follow.first-Last>.84f*Volley.spacing && Follow.first<=Rate*.22f);
    Friend.lastRound=0; Friend.shots+=18; State.clock+=2.f;
    TestTrue(TEXT("Stalled replication resumes on the latest trigger"),
        Mix.render(State,1,0,0,18,7,Next).rounds==1);
    Mix.reset();
    Friend.x=Local.x+137.2f;
    const auto Long=Mix.render(State,1,0,0,18,7,Next);
    TestTrue(TEXT("History bounded to four, last report at the full speed-of-sound delay"),
        Long.rounds==4 && FMath::Abs(Long.first+3*Long.spacing-19200)<=1 &&
        First(Next,0)>=Long.first && First(Next,0)<Long.first+12);
    Samples Bursts;
    Append(Bursts,Right); Append(Bursts,Left); Append(Bursts,Next);
    TestTrue(TEXT("Three remote bursts with real propagation"),Export(TEXT("FieldBursts.wav"),Bursts));
    Friend.weapon=12;
    ++Friend.shots;
    TestTrue(TEXT("A weapon switch and a melee swing never become an automatic burst"),
        Mix.render(State,1,0,0,9,1,Next).rounds==1);
    TestTrue(TEXT("Unassigned listener and empty snapshot remain silent"),
        !Mix.render(State,1,-1,0,1,0,Next).rounds && !Mix.render(State,1,0,0,0,0,Next).rounds && Next.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTeamReports,"Lastwatch.Gameplay.Audio.TeamReports",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTeamReports::RunTest(const FString&)
{
    using namespace Watch::Reports::Checks;
    namespace G=Watch::Reports;
    Watch::Match State;
    State.setValley(1048);
    G::Mixer Mix;
    G::Bus Bus;
    for(int32 i=0;i<Watch::PlayerCount;++i)
    {
        State.join(i);
        auto& P=State.players[i];
        P.x=i ? 138.9f:1.7f;
        P.y=(i-5)*.025f;
        P.weapon=10;
    }
    State.players[0].y=0.f;
    const int32 Gap=FMath::RoundToInt(Rate*.066f);
    const int32 Frames=10*Gap;
    Samples Block,Clip;
    Block.SetNumZeroed(2*Frames);
    int32 Received=0;
    for(int32 event=0; event<10; ++event)
    {
        const double Stamp=10.+.066*event;
        State.clock=float(Stamp);
        for(int32 i=1;i<Watch::PlayerCount;++i)
        {
            ++State.players[i].shots;
            const auto Plan=Mix.render(State,i,0,0,1,uint32(i*3+event),Clip);
            if(Plan.rounds==1 && Bus.send(Clip,Stamp)) ++Received;
        }
        Bus.receive(Stamp+.005);
        Bus.mix(Block.GetData()+2*event*Gap,Gap);
    }
    const auto Arrival=First(Block,0);
    TestTrue(TEXT("Nine firing teammates keep their first in-flight reports under sustained automatic fire"),
        Received==90 && Arrival>=19199 && Arrival<19232 &&
        Energy(Block,19200,850)>0 && Energy(Block,19200+3*Gap,850)>0 && Peak(Block)<29000);
    AddInfo(FString::Printf(TEXT("Team reports %d/90, 137.2 m first arrival %.2f ms, peak %.4f"),
        Received,Arrival*1000./Rate,Peak(Block)/32768.));

    // Old locations, suspended devices, malformed clips and a full queue.
    Bus.travel();
    Bus.receive(11.);
    Samples Silence;
    Silence.SetNumZeroed(2*Rate);
    Bus.mix(Silence.GetData(),Rate);
    TestTrue(TEXT("Travel clears tails and delayed arrivals"),Peak(Silence)==0);
    Clip.Init(8713,2);
    const bool Sent=Bus.send(Clip,11.);
    Bus.receive(11.27);
    Bus.mix(Silence.GetData(),Rate);
    TestTrue(TEXT("Muted or suspended device does not play stale shots on wake"),Sent && Peak(Silence)==0);
    Clip.Init(11,3);
    TestFalse(TEXT("Partial stereo frame rejected"),Bus.send(Clip,12.));
    int32 Accepted=0;
    for(int32 i=0;i<40;++i)
    {
        Clip.Init(32767,4);
        Clip[1]=Clip[3]=-32767;
        if(Bus.send(Clip,12.)) ++Accepted;
    }
    Bus.receive(12.);
    int16 Full[6]={3200,-3200,3200,-3200,917,-117};
    Bus.mix(Full,3);
    TestTrue(TEXT("A bounded queue saturates symmetrically, retaining unaffected ambience"),
        Accepted==31 && Full[0]>27000 && Full[0]<29000 && Full[0]==-Full[1] &&
        Full[0]==Full[2] && Full[1]==Full[3] && Full[4]==917 && Full[5]==-117);
    // Exercise a wrap through the preallocated timeline with irregular
    // reads; no stale voice, missing frame or left/right swap at the seam.
    bool Seamless=true;
    for(int32 i=0;i<4;++i)
    {
        Clip.Init(1000,2*Rate);
        Clip[0]=Clip.Last()=500;
        Seamless&=Bus.send(Clip,13.+i);
        Bus.receive(13.+i);
        for(int32 at=0;at<Rate;at+=283)
            Bus.mix(Silence.GetData()+2*at,FMath::Min(283,Rate-at));
        for(int32 j=0;j<2*Rate;++j)
            Seamless&=Silence[j]==(j==0 || j==2*Rate-1 ? 340 : 680);
        FMemory::Memzero(Silence.GetData(),Silence.Num()*sizeof(int16));
    }
    TestTrue(TEXT("A circular-buffer wrap never drops or repeats a frame"),Seamless);
    return true;
}
#endif
