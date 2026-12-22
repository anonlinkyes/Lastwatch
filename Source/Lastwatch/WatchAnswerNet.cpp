#include "WatchAnswerNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "RuthsAnswer.h"
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchAnswerPair
{
    namespace Coil=Watch::Answer;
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
            (bHost || Connection->LowLevelGetRemoteAddress(true)==TEXT("127.0.0.1:18883"));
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

    static const Watch::Enemy* Nearest(const Watch::Match& W)
    {
        const auto& G=W.players[1];
        const Watch::Enemy* Target=nullptr;
        float Best=1.e6f;
        for(const auto& Foe:W.enemies)
        {
            if(!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-G.x)+FMath::Square(Foe.y-G.y);
            if(D<Best) {Best=D;Target=&Foe;}
        }
        return Target;
    }

    static FRotator AimAt(const Watch::Player& G,const Watch::Enemy& Target)
    {
        const auto& Weak=Watch::Weak[Target.kind];
        const FVector Offset=FRotator(0,Target.yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        return (FVector(Target.x-G.x,Target.y-G.y,-G.eyeZ())+Offset).Rotation();
    }
}

bool FWatchAnswerNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchAnswerNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchYardNet")) && !FParse::Param(Args,TEXT("WatchGardenNet")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchCreelNet")) && !FParse::Param(Args,TEXT("WatchPickupNet")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port==18883;
    }();
    return bEnabled;
}

bool FWatchAnswerNet::Observe(const Watch::Match& W)
{
    using namespace WatchAnswerPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    if(!ExpectedRoom(Slot,Slot==0,W.count(),W.seed) || W.clock<Entered || W.core<=0 ||
        !H.active || !G.active || !H.armed() || !G.armed() || W.choice || W.wayline || W.day>2 ||
        (W.phase!=Phase::Day && W.phase!=Phase::Night) || H.weapon || H.charges || H.kills ||
        H.owned!=Watch::Arsenal::Starter || H.practice.packed() || H.practice.ready!=-1 || H.shots ||
        Coil::earned(W,0) || H.casts>1 || (G.weapon!=0 && G.weapon!=Coil::Weapon) ||
        (Next<ECheck::Build && (G.weapon || Coil::earned(W,1))) ||
        (Next>ECheck::Build && !Coil::fitted(W,1,G.weapon))) return false;
    if(W.clock<SampleAt) return true;
    SampleAt=W.clock+.10f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if(!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.relics!=W.relics || Copy.day!=W.day ||
        Copy.seed!=W.seed || Copy.phase!=W.phase) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if(A.weapon!=B.weapon || A.owned!=B.owned || A.notice!=B.notice || A.casts!=B.casts ||
            A.rank!=B.rank || A.shots!=B.shots || A.practice.ready!=B.practice.ready ||
            A.practice.packed()!=B.practice.packed() || FMath::Abs(A.hp-B.hp)>.004f ||
            Coil::earned(W,I)!=Coil::earned(Copy,I)) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchAnswerNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH ANSWERNET FAIL slot=%d step=%d leg=%d reason=%s time=%.3f sent=%d host=%.2f,%.2f peer=%.2f,%.2f hp=%.1f,%.1f notices=%d,%d day=%d relics=%d rank=%d casts=%d,%d energy=%d spell=%d marks=%d,%d ready=%d weapon=%d charges=%d shots=%d kills=%d crit=%d"),
        Slot,int32(Next),Leg,Reason,W.clock,int32(bSent),H.x,H.y,G.x,G.y,H.hp,G.hp,H.notice,G.notice,W.day,
        W.relics,G.rank,H.casts,G.casts,G.magic.energy,G.spell,G.practice.marks[4],G.practice.marks[3],
        G.practice.ready,G.weapon,G.charges,G.shots,G.kills,int32(G.crit));
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchAnswerNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    using namespace WatchAnswerPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWERNET %s slot=%d age=%.3f day=%d night=%d sent=%d relics=%d gap=%.2f hpH=%.2f hpG=%.2f noteH=%d noteG=%d rifleH=%d rifleG=%d coilH=%d coilG=%d rankG=%d blood=%d arc=%d ready=%d castsH=%d castsG=%d ammo=%d charges=%d shots=%d kills=%d element=%d crit=%d"),
        Name,Slot,W.clock-Started,W.day,int32(W.phase==Phase::Night),int32(bSent),W.relics,Gap(W),H.hp,G.hp,
        H.notice,G.notice,int32(Watch::Arsenal::has(H.owned,Coil::Weapon)),int32(Watch::Arsenal::has(G.owned,Coil::Weapon)),
        int32(Coil::earned(W,0)),int32(Coil::earned(W,1)),G.rank,G.practice.marks[4],G.practice.marks[3],
        G.practice.ready,H.casts,G.casts,G.ammo,G.charges,G.shots,G.kills,G.lastRound,int32(G.crit));
    Entered=W.clock;
    Settled=SampleAt=-1.f;
    Retry=0;
    Leg=0;
    bSent=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchAnswerNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchAnswerPair;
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
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWER STUDY listening for loopback client"));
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
        Deadline=FPlatformTime::Seconds()+154.;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWERNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1 port=18883"),
            Slot,int32(bHost),W.seed);
    }
    if(PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play ||
        Party->Online() || !LocalPair(PC,Slot==0) || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if(FPlatformTime::Seconds()>Deadline || Age>(Next==ECheck::Fight?48.f:22.f))
    {
        Fail(W,TEXT("timeout"));return;
    }
    if(Next==ECheck::Complete)
    {
        if(Samples<325 || H.hp!=100 || G.notice!=Coil::Sent || H.notice!=Coil::Received ||
            G.shots!=BeforeShots+2 || G.practice.ready!=-1 || G.ammo!=7 || !Coil::earned(W,1))
        {
            Fail(W,TEXT("missing-receipt"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ANSWERNET PASS slot=%d seed=%u checks=%d maxBytes=%d day=%d sent=%d received=%d hp=%.2f shots=%d"),
            Slot,W.seed,Samples,MaxBytes,W.day,G.notice,H.notice,H.hp,G.shots-BeforeShots);
        ExitIn=Slot==0 ? 3.f:1.f;
        return;
    }

    // Leave each replicated result on screen long enough for both roles to
    // observe it before the next request. The combat pair needs only a tick.
    const bool Quick=Next==ECheck::Far || Next==ECheck::Close || Next==ECheck::Return;
    if(Age<(Quick?.085f:.30f)) return;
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
    const auto Fit=[&](int32 Who)
    {
        if(Slot==Who && !bSent) {PC.ServerFit(Coil::Weapon,0); bSent=true;}
    };
    const auto& Book=W.map.relics[0];
    const auto& Regulator=W.map.relics[1];
    const float Side=Book.y<0 ? -1.f:1.f;
    switch(Next)
    {
        case ECheck::Mira:
            if(Slot==1 && Walk({2.8f,-3.f})) Use();
            if(G.talked==1 && G.charges==8 && !H.talked) Mark(W,TEXT("MIRA"));
            break;
        case ECheck::Book:
        {
            const FVector2f Path[]={{5.1f,0},{5.1f,Side*5.f},{Book.x,Side*6.4f}};
            if(!Slot && Follow(Path,UE_ARRAY_COUNT(Path))) Use();
            if(W.relics==1) Mark(W,TEXT("BOOK"));
            break;
        }
        case ECheck::Gauge:
        {
            const FVector2f Path[]={{5.1f,Side*5.f},{5.1f,0},{Regulator.x,0},
                {Regulator.x,Regulator.y<0?-1.63f:1.63f}};
            if(!Slot && Follow(Path,UE_ARRAY_COUNT(Path))) Use();
            if(W.relics==3 && W.hud(0).notice==W.hud(1).notice) Mark(W,TEXT("REGULATOR"));
            break;
        }
        case ECheck::Locked:
            Fit(1);
            if(G.rank==1 && !G.weapon && G.charges==8 && W.hud(1).notice.find("Check the rank")!=std::string::npos)
                Mark(W,TEXT("LOCKED"));
            break;
        case ECheck::Positions:
        {
            const FVector2f Path[]={{Slot?2.8f:Regulator.x,0},{Slot?13.7f:8.f,0}};
            if(Follow(Path,UE_ARRAY_COUNT(Path)) && FMath::Abs(H.x-8)<.30f && FMath::Abs(G.x-13.7f)<.30f &&
                FMath::Abs(H.y)<.30f && FMath::Abs(G.y)<.30f && Gap(W)>5.2f)
                Mark(W,TEXT("POSITIONS"));
            break;
        }
        case ECheck::Blood:
            if(!bSent) {PC.ServerChooseArt(8); bSent=true;}
            if(H.spell==8 && G.spell==8) Mark(W,TEXT("BLOOD"));
            break;
        case ECheck::Vote:
        case ECheck::VoteAgain:
            if(!bSent && W.phase==Phase::Day && G.magic.energy>=75)
            {
                PC.ServerAction(uint8(Act::Ready)); bSent=true;
            }
            if(W.phase==Phase::Night && !H.ready && !G.ready)
            {
                LastNight=W.nightLeft;
                BeforeShots=G.shots; BeforeCasts=G.casts;
                Mark(W,W.day==1?TEXT("DUSK"):TEXT("SECOND"));
            }
            break;
        case ECheck::Fight:
        {
            if(W.phase!=Phase::Night)
            {
                PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
                if(W.day!=2 || LastNight>1.4f || H.hp!=100 || G.hp!=100 || G.kills<5 ||
                    G.rank<2 || G.practice.marks[4]!=3 || G.practice.marks[3]!=3 || G.charges!=8)
                {
                    Fail(W,TEXT("night-progress"));return;
                }
                Mark(W,TEXT("DAWN"));
                break;
            }
            if(W.nightLeft>LastNight+.01f) {Fail(W,TEXT("night-clock"));return;}
            LastNight=W.nightLeft;
            if(!Slot) break;
            const bool SwitchSchool=G.practice.marks[4]==3 && G.spell==8;
            if(SwitchSchool && W.clock>=Retry) {PC.ServerChooseArt(3); Retry=W.clock+.25f;}
            const auto* Target=Nearest(W);
            if(!Target || SwitchSchool || G.hp<=0 || LastNight<.5f)
            {
                PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
                break;
            }
            const auto& Spell=Watch::Resonance::spell(G.spell);
            const float Distance=FVector2f(Target->x-G.x,Target->y-G.y).Size();
            // A night-one skeleton with two keepers starts with 66 HP.
            // Save an untouched foe for magic while it remains at range.
            const bool Train=G.practice.marks[Spell.element]<3 && Target->hp>=65.75f && Distance>8.f;
            const FRotator Aim=AimAt(G,*Target);
            PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),true,!Train,PC.TriggerSequence,0);
            if(Train && W.clock>=Retry && G.magic.energy>=Spell.cost && G.magic.cooldown<=0 &&
                !G.cooldown && !G.reload && !G.castLock && Distance<Spell.range-1.f)
            {
                PC.ServerCast(float(Aim.Yaw),float(Aim.Pitch));
                Retry=W.clock+.24f;
            }
            break;
        }
        case ECheck::Build:
            Fit(1);
            if(Coil::fitted(W,1,G.weapon) && G.notice==Coil::Mounted && G.charges==2 && G.ammo==9 &&
                W.hud(1).notice.find("Ruth's Answer")!=std::string::npos) Mark(W,TEXT("BUILT"));
            break;
        case ECheck::Refuse:
            Fit(0);
            if(!H.weapon && W.hud(0).notice.find("Check the rank")!=std::string::npos)
                Mark(W,TEXT("DENIED"));
            break;
        case ECheck::Wound:
            if(!Slot && !bSent) {PC.ServerCast(0,36.f); bSent=true;}
            if(H.hp==94 && H.casts==1 && !H.castHit && Gap(W)>Coil::Reach && G.hp==100)
                Mark(W,TEXT("WOUND"));
            break;
        case ECheck::Cast:
        {
            const auto* Target=Nearest(W);
            if(Slot==1 && !bSent && Target && Target->kind==1 &&
                FVector2f(Target->x-G.x,Target->y-G.y).Size()<29.f)
            {
                const auto Aim=AimAt(G,*Target);
                PC.ServerCast(float(Aim.Yaw),float(Aim.Pitch));
                bSent=true;
            }
            if(G.casts==BeforeCasts+1 && G.castHit && G.practice.ready==Coil::Lightning &&
                H.hp==94 && Gap(W)>Coil::Reach) Mark(W,TEXT("PRIMED"));
            break;
        }
        case ECheck::Far:
        case ECheck::Return:
        {
            const bool Far=Next==ECheck::Far;
            const int32 Expected=BeforeShots+(Far?1:2);
            if(G.shots<Expected)
            {
                const auto* Target=Nearest(W);
                if(Slot==1 && Target && G.castLock<=0 && G.cooldown<=0)
                {
                    const auto Aim=AimAt(G,*Target);
                    if(!bSent) {++PC.TriggerSequence; bSent=true;}
                    PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),true,false,PC.TriggerSequence,0);
                }
                break;
            }
            if(G.shots!=Expected || !G.crit || G.lastRound!=Coil::Lightning || G.hp!=100)
            {
                Fail(W,TEXT("precision"));return;
            }
            if(Far)
            {
                if(Gap(W)<=Coil::Reach || H.hp!=94 || G.practice.ready!=3 || G.ammo!=8)
                { Fail(W,TEXT("out-of-range"));return; }
                Mark(W,TEXT("OUTSIDE"));
            }
            else
            {
                if(Gap(W)>Coil::Reach || H.hp!=100 || G.practice.ready!=-1 || H.notice!=Coil::Received ||
                    G.notice!=Coil::Sent || W.hud(0).notice.find("wound")==std::string::npos ||
                    W.hud(1).notice.find("nearby keeper")==std::string::npos)
                { Fail(W,TEXT("no-transfer"));return; }
                Mark(W,TEXT("HEALED"));
            }
            break;
        }
        case ECheck::Close:
            // The host turns across the lane once stopped. That visible
            // movement acknowledges arrival before the peer spends its shot.
            if(!Slot)
            {
                if(!Walk({10.6f,0})) break;
                PC.ServerControls(0,0,90,0,false,false,PC.TriggerSequence,0);
            }
            if((!Slot || FMath::Abs(H.yaw-90.f)<1.f) && H.x>10.34f && Gap(W)<4.f &&
                H.hp==94 && G.practice.ready==3) Mark(W,TEXT("INSIDE"));
            break;
        default:
            Fail(W,TEXT("step"));break;
    }
}
#endif
