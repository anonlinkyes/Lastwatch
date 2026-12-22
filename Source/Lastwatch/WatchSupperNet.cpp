#include "WatchSupperNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "JoSong.h"
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchSupperPair
{
    namespace Song=Watch::JoSong;
    using Act=Watch::Action;
    using Phase=Watch::Phase;

    static bool LocalPair(AWatchController& PC,bool bHost)
    {
        const auto* Driver=PC.GetWorld() ? PC.GetWorld()->GetNetDriver() : nullptr;
        if (!Driver || Driver->NetDriverName!=NAME_GameNetDriver || bHost!=PC.HasAuthority()) return false;
        UNetConnection* Connection=nullptr;
        if (bHost)
        {
            if (PC.GetNetMode()!=NM_ListenServer || Driver->ServerConnection || Driver->ClientConnections.Num()!=1)
                return false;
            Connection=Driver->ClientConnections[0];
        }
        else
        {
            if (PC.GetNetMode()!=NM_Client) return false;
            Connection=Driver->ServerConnection;
        }
        return Connection && Connection->LowLevelGetRemoteAddress(false)==TEXT("127.0.0.1") &&
            (bHost || Connection->LowLevelGetRemoteAddress(true)==TEXT("127.0.0.1:18885"));
    }

    constexpr uint32 WorldSeed=1048;
    static constexpr bool ExpectedRoom(int32 Owner,bool bHost,int32 Players,uint32 Seed)
    {
        return Owner==(bHost?0:1) && Players==2 && Seed==WorldSeed;
    }
    static_assert(ExpectedRoom(1,false,2,1048) && !ExpectedRoom(0,false,2,1048) &&
        !ExpectedRoom(0,true,3,1048) && !ExpectedRoom(1,false,2,1049));

    static float Gap(const Watch::Match& W)
    {
        return FVector2f(W.players[0].x-W.players[1].x,W.players[0].y-W.players[1].y).Size();
    }

}

bool FWatchSupperNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchSupperNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchAnswerNet")) && !FParse::Param(Args,TEXT("WatchYardNet")) && !FParse::Param(Args,TEXT("WatchGardenNet")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchCreelNet")) && !FParse::Param(Args,TEXT("WatchPickupNet")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port==18885;
    }();
    return bEnabled;
}

bool FWatchSupperNet::Observe(const Watch::Match& W)
{
    using namespace WatchSupperPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    if(!ExpectedRoom(Slot,Slot==0,W.count(),W.seed) || W.clock<Entered || W.core<=0 ||
        W.choice || W.wayline || W.relics || W.day!=1 ||
        (W.phase!=Phase::Day && W.phase!=Phase::Night) ||
        H.song!=Song::Stranger || H.memories || H.casts>7 || G.casts || G.magic.energy!=100 ||
        (G.memories&~(Song::Radio|Song::Chair))!=0 ||
        (Next>ECheck::Reply && Next<ECheck::Help && G.song!=Song::Learned) ||
        (Next>ECheck::Help && G.song!=Song::Spent)) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& P=W.players[I];
        if(!P.active || P.hp<=0 || !P.armed() || P.weapon || P.charges || P.kills ||
            P.owned!=Watch::Arsenal::Starter || P.practice.packed() || P.practice.ready!=-1 ||
            P.shots || P.letters || P.slate.upgrades || P.rank!=1 || P.talked) return false;
    }
    if(W.clock<SampleAt) return true;
    SampleAt=W.clock+.10f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if(!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.seed!=W.seed || Copy.phase!=W.phase) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if(A.song!=B.song || A.memories!=B.memories || A.notice!=B.notice ||
            A.spell!=B.spell || A.casts!=B.casts || A.magic.energy!=B.magic.energy ||
            (A.noticeTime>.10f && W.hud(I).notice!=Copy.hud(I).notice)) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchSupperNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH SUPPERNET FAIL slot=%d step=%d leg=%d reason=%s time=%.3f sent=%d host=%.2f,%.2f guest=%.2f,%.2f notes=%d,%d night=%d casts=%d energy=%d spell=%d song=%d memories=%d"),
        Slot,int32(Next),Leg,Reason,W.clock,int32(bSent),H.x,H.y,G.x,G.y,H.notice,G.notice,
        int32(W.phase==Watch::Phase::Night),H.casts,H.magic.energy,H.spell,G.song,G.memories);
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchSupperNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    using namespace WatchSupperPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPERNET %s slot=%d age=%.3f day=%d night=%d sent=%d gap=%.2f songH=%d songG=%d memH=%d memG=%d noteH=%d noteG=%d lightH=%d lightG=%d spellH=%d castsH=%d castsG=%d ward=%d"),
        Name,Slot,W.clock-Started,W.day,int32(W.phase==Phase::Night),int32(bSent),Gap(W),H.song,G.song,
        H.memories,G.memories,H.notice,G.notice,H.magic.energy,G.magic.energy,H.spell,H.casts,G.casts,int32(H.magic.ward>0));
    Entered=W.clock;
    Settled=SampleAt=-1.f;
    Leg=0;
    bSent=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchSupperNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchSupperPair;
    if (!Enabled() || !PC.IsLocalController()) return;
    if (ExitIn>=0.f)
    {
        ExitIn-=FMath::Clamp(DeltaTime,0.f,.25f);
        if (ExitIn<=0.f) FPlatformMisc::RequestExit(false);
        return;
    }
    const UWatchParty* Party=PC.GetGameInstance<UWatchParty>();
    if (!Party || !Party->IsTestingRoom() || PC.GetNetMode()==NM_Standalone) return;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    if (Slot==INDEX_NONE)
    {
        if (!Deadline && PC.GetNetMode()==NM_ListenServer && W.count()==1 && PC.GetSlot()==0 && W.seed)
        {
            Deadline=FPlatformTime::Seconds()+85.;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPER STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if(!ExpectedRoom(Slot,bHost,W.count(),W.seed) || !LocalPair(PC,bHost) || Party->Online() ||
            W.day!=1 || W.phase!=Phase::Day || W.relics || H.casts || G.casts || G.talked || H.talked ||
            G.charges || G.kills || G.rank!=1 || G.practice.packed() || G.owned!=Watch::Arsenal::Starter)
        {
            Fail(W,TEXT("wrong-room-or-progress"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+105.;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPERNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1 port=18885"),
            Slot,int32(bHost),W.seed);
    }
    if(PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play ||
        Party->Online() || !LocalPair(PC,Slot==0) || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if(FPlatformTime::Seconds()>Deadline || Age>22.f)
    {
        Fail(W,TEXT("timeout"));return;
    }
    if(Next==ECheck::Complete)
    {
        if(Samples<85 || H.casts!=7 || G.song!=Song::Spent || H.song!=Song::Stranger ||
            G.notice!=Song::Share || W.hud(0).notice.find("light is spent")==std::string::npos)
        {
            Fail(W,TEXT("missing-receipt"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPERNET PASS slot=%d seed=%u checks=%d maxBytes=%d hostCasts=%d giver=%d guestLight=%d"),
            Slot,W.seed,Samples,MaxBytes,H.casts,G.song,G.magic.energy);
        ExitIn=Slot==0 ? 3.f:1.f;
        return;
    }
    if(Age<.28f) return;
    const auto& Me=W.players[Slot];
    const auto Walk=[&](FVector2f Point)
    {
        const auto D=Point-FVector2f(Me.x,Me.y);
        const float Distance=D.Size();
        const bool Stop=Distance<.19f;
        PC.ServerControls(Stop?0.f:D.X/Distance,Stop?0.f:D.Y/Distance,0,0,false,false,PC.TriggerSequence,
            Distance<1.15f && !Stop ? 2:0);
        if(!Stop) Settled=-1.f;
        else if(Settled<0) Settled=W.clock;
        return Settled>=0 && W.clock-Settled>.12f;
    };
    const auto Follow=[&](const FVector2f* Path,int32 Count)
    {
        if(Leg<Count && Walk(Path[Leg])) {++Leg; Settled=-1.f;}
        return Leg>=Count;
    };
    const auto Use=[&]()
    {
        if(!bSent) { PC.ServerAction(uint8(Act::Use)); bSent=true; }
    };
    const auto Request=[&]()
    {
        if(!Slot && !bSent && H.magic.cooldown<=0 && H.castLock<=0)
        {
            PC.ServerCast(0,38.f);
            bSent=true;
        }
    };
    const auto Refused=[&](){return W.hud(0).notice.find("light is spent")!=std::string::npos;};
    switch(Next)
    {
    case ECheck::Ask:
    {
        const FVector2f Route[]={{1.7f,-6.4f},{Song::X,-6.4f},{Song::X,-10.96f}};
        if(Slot && Follow(Route,UE_ARRAY_COUNT(Route))) Use();
        if(G.song==Song::Asked && G.notice==Song::Question && !G.memories) Mark(W,TEXT("ASK"));
        break;
    }
    case ECheck::Chair:
    {
        const FVector2f Route[]={{Song::X,-6.4f},{-2.45f,-6.4f}};
        if(Slot && Follow(Route,UE_ARRAY_COUNT(Route))) Use();
        if(G.song==Song::Asked && G.memories==Song::Chair &&
           W.hud(1).notice==Song::clue(Watch::Mercy::Chair)) Mark(W,TEXT("CHAIR"));
        break;
    }
    case ECheck::Radio:
    {
        const FVector2f Route[]={{1.71f,-6.4f},{1.71f,2.8f},{5.76f,2.8f}};
        if(Slot && Follow(Route,UE_ARRAY_COUNT(Route))) Use();
        if(G.song==Song::Asked && Song::both(G.memories) &&
           W.hud(1).notice==Song::clue(Watch::Mercy::Radio)) Mark(W,TEXT("RADIO"));
        break;
    }
    case ECheck::Reply:
    {
        const FVector2f Route[]={{1.71f,2.8f},{1.71f,-6.4f},{Song::X,-6.4f},{Song::X,-10.96f}};
        if(Slot && Follow(Route,UE_ARRAY_COUNT(Route))) Use();
        if(G.song==Song::Learned && G.notice==Song::Reply && W.hud(1).notice==Song::notice(G,0))
            Mark(W,TEXT("REPLY"));
        break;
    }
    case ECheck::Park:
    {
        const FVector2f Route[]={{Song::X,-6.4f},{1.7f,-6.4f},{1.7f,-5.42f}};
        if(Slot && !Follow(Route,UE_ARRAY_COUNT(Route))) break;
        if(FMath::Abs(G.x-1.7f)<.24f && FMath::Abs(G.y+5.42f)<.24f && Gap(W)>5.f)
            Mark(W,TEXT("PARK"));
        break;
    }
    case ECheck::Rime: case ECheck::Again:
        if(!Slot && !bSent) {PC.ServerChooseArt(2); bSent=true;}
        if(H.spell==2) Mark(W,Next==ECheck::Rime?TEXT("RIME"):TEXT("AGAIN"));
        break;
    case ECheck::Spend:
        // Six missed day casts use 102 light over seven ordinary seconds.
        // No kill, practice award or Jo's helping can subsidize them.
        if(!Slot && H.casts<6 && H.magic.cooldown<=0 && H.castLock<=0 && H.magic.energy>=17)
        {
            PC.ServerCast(0,38.f);
            bSent=true;
        }
        if(H.casts==6 && H.magic.energy<24 && H.spell==2) Mark(W,TEXT("SPEND"));
        break;
    case ECheck::Ward:
        if(!Slot && !bSent) {PC.ServerChooseArt(0); bSent=true;}
        if(!H.spell && H.casts==6) Mark(W,TEXT("WARD"));
        break;
    case ECheck::Vote:
        if(!bSent && W.phase==Phase::Day)
        {
            PC.ServerAction(uint8(Act::Ready));
            bSent=true;
        }
        if(W.phase==Phase::Night && !H.ready && !G.ready) Mark(W,TEXT("NIGHT"));
        break;
    case ECheck::Far:
        if(H.magic.energy>=18 && Gap(W)>Song::Help) Request();
        if(H.casts==6 && H.magic.energy>=18 && H.magic.energy<30 && Refused() &&
            Gap(W)>Song::Help && G.song==Song::Learned) Mark(W,TEXT("FAR"));
        break;
    case ECheck::Close:
        if(Slot && !Walk({1.7f,-3.29f})) break;
        if(Gap(W)<3.6f && H.casts==6 && H.magic.energy<30) Mark(W,TEXT("NEAR"));
        break;
    case ECheck::Help:
        if(Age>.60f && Gap(W)<=Song::Help && H.magic.energy<30) Request();
        if(H.casts==7 && G.song==Song::Spent && H.magic.energy<=2 && H.magic.ward>0 &&
           H.notice==Song::Receive && G.notice==Song::Share &&
           W.hud(1).notice==Song::notice(G,0) && W.hud(0).notice==Song::notice(H,0))
            Mark(W,TEXT("HELPED"));
        break;
    case ECheck::Empty:
        if(H.magic.energy>=5 && H.magic.energy<17) Request();
        if(H.casts==7 && G.song==Song::Spent && H.magic.energy>=5 && H.magic.energy<17 && Refused() &&
           Gap(W)<=Song::Help) Mark(W,TEXT("EMPTY"));
        break;
    default: Fail(W,TEXT("unknown-stage")); break;
    }
}
#endif
