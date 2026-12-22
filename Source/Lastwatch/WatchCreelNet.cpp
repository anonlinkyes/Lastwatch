#include "WatchCreelNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Creel.h"
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchCreelPair
{
    namespace Fish=Watch::Creel;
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
        return Connection && Connection->LowLevelGetRemoteAddress(false)==TEXT("127.0.0.1");
    }

    static bool BothPrompt(const Watch::Match& W,const char* Text)
    {
        return W.hud(0).prompt.find(Text)!=std::string::npos && W.hud(1).prompt.find(Text)!=std::string::npos;
    }
}

bool FWatchCreelNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchCreelNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

bool FWatchCreelNet::Observe(const Watch::Match& W)
{
    using namespace WatchCreelPair;
    const auto& A=W.players[0].creel;
    const auto& B=W.players[1].creel;
    const int32 Gate=W.gates[1];
    if (!Seed || W.seed!=Seed || W.clock<Entered || W.count()!=2 || W.day<1 || W.day>2 ||
        W.core<=0 || W.gates[0] || W.gates[2] || W.stores.pack() || W.relics ||
        (W.bait!=0 && W.bait!=2)) return false;
    if (W.phase==Phase::Day && W.day==1)
    {
        if (Gate!=0 && Gate!=60 && Gate!=120) return false;
        const int32 Cost=2*(Gate/60);
        if (W.wood!=(W.ripe ? 2:6)-Cost || (W.ripe && W.grubs) || W.core!=100 ||
            A.code==Fish::Spent || (B.code==Fish::Spent)!=(W.bait==2) ||
            (W.bait && (Gate!=120 || !A.held()))) return false;
    }
    else if (W.phase==Phase::Night)
    {
        if (W.day!=1 || W.wood!=2 || B.code!=Fish::Spent ||
            (!A.held() && A.code!=Fish::Spent) || (W.bait && Gate!=120)) return false;
    }
    else if (W.day!=2 || W.phase!=Phase::Day || A.rank!=1 || B.rank!=1 || A.code || B.code ||
             W.grubs || W.bait || W.wood!=4 || !W.ripe || W.nightLeft>0) return false;

    for (int32 I=0; I<2; ++I)
    {
        const auto& P=W.players[I];
        const auto& L=P.creel;
        if (!P.active || !P.armed() || P.weapon || P.casts || P.talked || !L.valid() ||
            L.rank>1 || (W.day==1 && L.rank!=int32(L.code>=Fish::Held)) ||
            (W.day==1 && W.phase==Phase::Day && (P.shots || P.hp!=100))) return false;
    }
    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.11f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.seed!=Seed || Copy.grubs!=W.grubs ||
        Copy.bait!=W.bait || Copy.gates[1]!=Gate || Copy.wood!=W.wood || Copy.day!=W.day ||
        Copy.phase!=W.phase) return false;
    for (int32 I=0; I<2; ++I)
    {
        const auto& P=W.players[I];
        const auto& Q=Copy.players[I];
        if (!Q.active || P.creel.code!=Q.creel.code || P.creel.rank!=Q.creel.rank ||
            P.ready!=Q.ready || P.kills!=Q.kills || P.shots!=Q.shots) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchCreelNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH CREELNET FAIL slot=%d step=%d reason=%s clock=%.3f sent=%d press=%d host=%.2f,%.2f,%.1f peer=%.2f,%.2f,%.1f codes=%d,%d ranks=%d,%d notes=%d,%d wood=%d gate=%d bait=%d phase=%d"),
        Slot,int32(Next),Reason,W.clock,int32(bSent),Press,H.x,H.y,H.yaw,G.x,G.y,G.yaw,
        H.creel.code,G.creel.code,H.creel.rank,G.creel.rank,H.notice,G.notice,
        W.wood,W.gates[1],W.bait,int32(W.phase));
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchCreelNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH CREELNET %s slot=%d age=%.3f day=%d night=%d sent=%d press=%d band=%d a=%d b=%d rankA=%d rankB=%d readyA=%d readyB=%d grubs=%d bait=%d wood=%d gate=%d xA=%.2f yA=%.2f xB=%.2f yB=%.2f"),
        Name,Slot,W.clock-Started,W.day,int32(W.phase==Watch::Phase::Night),int32(bSent),Press,int32(bBand),
        H.creel.code,G.creel.code,H.creel.rank,G.creel.rank,int32(H.ready),int32(G.ready),
        int32(W.grubs),W.bait,W.wood,W.gates[1],H.x,H.y,G.x,G.y);
    Entered=W.clock;
    Settled=-1.f;
    SampleAt=-1.f;
    bSent=bBand=false;
    Press=0;
    Next=ECheck(uint8(Next)+1);
}

void FWatchCreelNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchCreelPair;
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
    const auto& A=H.creel;
    const auto& B=G.creel;
    if (Slot==INDEX_NONE)
    {
        if (!Deadline && PC.GetNetMode()==NM_ListenServer && W.count()==1 && PC.GetSlot()==0 && W.seed)
        {
            Deadline=FPlatformTime::Seconds()+85.;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH CREEL STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (Slot!=(bHost ? 0 : 1) || !LocalPair(PC,bHost) || Party->Online() || !W.seed ||
            W.day!=1 || W.phase!=Phase::Day || A.code || B.code || A.rank || B.rank ||
            !W.ripe || W.grubs || W.bait || W.wood!=2 || W.gates[1])
        {
            Fail(W,TEXT("entry"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+123.;
        Seed=W.seed;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH CREELNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1"),
            Slot,int32(bHost),Seed);
    }
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if (FPlatformTime::Seconds()>Deadline || Age>(Next==ECheck::Night ? 56.f:12.f)) { Fail(W,TEXT("timeout")); return; }
    if (Next==ECheck::Complete)
    {
        if (!LocalPair(PC,Slot==0) || Samples<320 || W.day!=2 || W.phase!=Phase::Day ||
            !H.shots || !G.shots || !H.kills || !G.kills || W.remaining() || H.ready || G.ready ||
            H.hp!=100 || G.hp!=100 || H.ammo!=H.capacity() || G.ammo!=G.capacity())
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH CREELNET PASS slot=%d seed=%u checks=%d maxBytes=%d day=%d shotsA=%d shotsB=%d killsA=%d killsB=%d core=%.2f"),
            Slot,Seed,Samples,MaxBytes,W.day,H.shots,G.shots,H.kills,G.kills,W.core);
        ExitIn=Slot==0 ? 3.f : 1.f;
        return;
    }

    const auto& Me=W.players[Slot];
    if (Next==ECheck::Night)
    {
        // Same ordinary first night as AdventureNet. Defend from the home
        // side. Neither a particular spawn lane nor an actual breach is
        // required to prove who kept their supper and who spent theirs.
        if (W.phase!=Phase::Night)
        {
            PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
            if (W.day!=2 || LastNight>1.3f || Age<40.f) { Fail(W,TEXT("early-dawn")); return; }
            Mark(W,TEXT("CLEAR"));
            return;
        }
        if (W.nightLeft>LastNight+.01f) { Fail(W,TEXT("night-clock")); return; }
        LastNight=W.nightLeft;
        const Watch::Enemy* Target=nullptr;
        float Best=1.e6f;
        for (const auto& Foe:W.enemies)
        {
            if (!Foe.alive) continue;
            const float D2=FMath::Square(Foe.x-Me.x)+FMath::Square(Foe.y-Me.y);
            if (D2<Best) { Best=D2; Target=&Foe; }
        }
        if (!Target || Me.hp<=0 || LastNight<.5f)
        {
            PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
            return;
        }
        const int32 First=H.kills<G.kills ? 0:1;
        const bool bFire=Slot==First || Best<14.f*14.f || W.players[First].hp<=0;
        const auto& Weak=Watch::Weak[Target->kind];
        const FVector Offset=FRotator(0,Target->yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        const FRotator Aim=(FVector(Target->x-Me.x,Target->y-Me.y,-Me.eyeZ())+Offset).Rotation();
        PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),true,bFire,PC.TriggerSequence,0);
        return;
    }
    if (Age<.25f) return;
    constexpr auto Pier=Fish::Station;
    constexpr float Rail=Pier.y-1.52f;
    const auto Walk=[&](float X,float Y,const TCHAR* Event,bool bWater=false)
    {
        const bool bAlone=Next==ECheck::Abort || Next==ECheck::Return;
        const auto Distance=[&](int32 I)
        {
            const bool bDefense=Next==ECheck::Stand;
            const float Side=I ? 1.f:-1.f;
            const float AimX=X+(bDefense ? 0.f:.32f*Side);
            const float AimY=bDefense ? Side*1.45f : bAlone && I==1 ? Rail:Y;
            return FVector2f(AimX-W.players[I].x,AimY-W.players[I].y);
        };
        const auto Delta=Distance(Slot);
        const float D=Delta.Size();
        const bool bStop=D<.22f;
        // Back out with the float still in view. Movement must cancel
        // exactly one cast, independently of a timer or a change of facing.
        const float Forward=bWater ? Delta.Y:Delta.X;
        const float Across=bWater ? -Delta.X:Delta.Y;
        PC.ServerControls(bStop ? 0.f:Forward/D,bStop ? 0.f:Across/D,bWater ? 90.f:0.f,bWater ? -12.f:0.f,
            false,false,PC.TriggerSequence,D<1.3f && !bStop ? 2:0);
        bool bTogether=bStop && Distance(1-Slot).Size()<.32f;
        if (Next==ECheck::Plot) bTogether=bTogether && BothPrompt(W,"Harvest Sunreed");
        if (Next==ECheck::Bank) bTogether=bTogether && W.canFish(0) && W.canFish(1) && BothPrompt(W,"Cast with grubs");
        if (Next==ECheck::Abort) bTogether=bTogether && !Fish::inReach(H.x,H.y,Fish::Slack) && !A.code &&
            B.active() && !B.reeling() && W.canFish(1);
        if (Next==ECheck::Return) bTogether=bTogether && W.canFish(0) && W.canFish(1) && !A.code && B.held();
        if (Next==ECheck::Gate) bTogether=bTogether && BothPrompt(W,"Build barricade");
        if (!bTogether) Settled=-1.f;
        else if (Settled<0) Settled=W.clock;
        else if (W.clock-Settled>.15f) Mark(W,Event);
    };
    const auto Use=[&](int32 Worker)
    {
        if (!bSent && Slot==Worker)
        {
            PC.ServerAction(uint8(Act::Use));
            bSent=true;
        }
    };
    const auto Catch=[&](int32 Fisher,bool bReel,const TCHAR* Event)
    {
        const auto& Line=W.players[Fisher].creel;
        if (Line.active() && Line.reeling()==bReel)
        {
            // Drive the same visible float and pointer on either pull
            // direction. No local elapsed time or estimated arrival RPC.
            const auto Gauge=Fish::gauge(Line,W.fishing(Fisher));
            if (Gauge.bite)
            {
                bBand=true;
                if (Slot==Fisher && !bSent && FMath::Abs(Gauge.progress-.5f*(Gauge.low+Gauge.high))<.05f)
                {
                    Press=Line.code;
                    Use(Fisher);
                }
            }
        }
        if (bReel ? Line.held():Line.reeling())
        {
            if (!bBand || (Slot==Fisher && !Press)) { Fail(W,TEXT("unobserved-band")); return; }
            Mark(W,Event);
        }
        else if (!Line.active()) Fail(W,TEXT("missed-window"));
    };

    switch (Next)
    {
    case ECheck::Plot: Walk(2.92f,2.65f,TEXT("PLOT")); break;
    case ECheck::Harvest:
        Use(0);
        if (!W.ripe && W.wood==6 && BothPrompt(W,"Turn the soil")) Mark(W,TEXT("HARVEST"));
        break;
    case ECheck::Grubs:
        Use(1);
        // Both keepers are standing next to a freshly tilled plot. Following
        // the garden update its next interaction is to plant, not to wait
        // for dawn. Both avatars are looking down the path, away from the
        // two stakes. Require the shared outcome as well as the local prompt.
        if (W.grubs && !W.ripe && W.wood==6 && W.crop==Watch::KitchenGarden::Empty &&
            BothPrompt(W,"Face a stake") &&
            W.hud(0).notice==Watch::KitchenGarden::notice(Watch::KitchenGarden::Empty) &&
            W.hud(1).notice==Watch::KitchenGarden::notice(Watch::KitchenGarden::Empty))
            Mark(W,TEXT("GRUBS"));
        break;
    case ECheck::Corner: Walk(-2.58f,2.03f,TEXT("CORNER")); break;
    case ECheck::Bend: Walk(Pier.x,3.72f,TEXT("BEND")); break;
    case ECheck::Bank: Walk(Pier.x,Rail,TEXT("BANK"),true); break;
    case ECheck::First:
        Use(0);
        if (A.active() && !B.code) Mark(W,TEXT("FIRST"));
        break;
    case ECheck::Both:
        if (Age<.43f) return;
        Use(1);
        if (A.active() && B.active() && !A.reeling() && !B.reeling() && A.code>B.code+4)
            Mark(W,TEXT("BOTH"));
        break;
    case ECheck::Abort: Walk(Pier.x,Pier.y-3.32f,TEXT("ABORT"),true); break;
    case ECheck::GuestHook: Catch(1,false,TEXT("GHOOK")); break;
    case ECheck::GuestKeep: Catch(1,true,TEXT("GKEEP")); break;
    case ECheck::Return: Walk(Pier.x,Rail,TEXT("RETURN"),true); break;
    case ECheck::Fresh:
        Use(0);
        if (A.active() && !A.reeling() && B.held()) Mark(W,TEXT("FRESH"));
        break;
    case ECheck::HostHook: Catch(0,false,TEXT("HHOOK")); break;
    case ECheck::HostKeep: Catch(0,true,TEXT("HKEEP")); break;
    case ECheck::Back: Walk(Pier.x,3.72f,TEXT("BACK")); break;
    case ECheck::West: Walk(-2.58f,2.03f,TEXT("WEST")); break;
    case ECheck::Road: Walk(2.92f,2.03f,TEXT("ROAD")); break;
    case ECheck::Gate: Walk(8.56f,0,TEXT("GATE")); break;
    case ECheck::Build:
        Use(0);
        if (W.gates[1]==60 && BothPrompt(W,"Reinforce")) Mark(W,TEXT("BUILD"));
        break;
    case ECheck::Cap:
        Use(1);
        if (W.gates[1]==120 && BothPrompt(W,"Bait gate")) Mark(W,TEXT("CAP"));
        break;
    case ECheck::Hang:
        Use(1);
        if (W.bait==2 && A.held() && B.code==Fish::Spent && BothPrompt(W,"Bait hung")) Mark(W,TEXT("HANG"));
        break;
    case ECheck::Refuse:
        if (!Slot && !bSent)
        {
            // Reliable vote follows the host's second use of the same
            // line. Both observers must see that vote and a retained fish.
            Use(0);
            PC.ServerAction(uint8(Act::Ready));
        }
        if (H.ready && !G.ready && W.bait==2 && A.held() && B.code==Fish::Spent)
            Mark(W,TEXT("REFUSE"));
        break;
    case ECheck::Stand: Walk(3.2f,0,TEXT("STAND")); break;
    case ECheck::Dusk:
        if (Age<.5f) return;
        if (Slot && !bSent)
        {
            PC.ServerAction(uint8(Act::Ready));
            bSent=true;
        }
        if (W.phase==Phase::Night && W.nightLeft>40 && W.bait==2 && A.held() && B.code==Fish::Spent)
        {
            LastNight=W.nightLeft;
            Mark(W,TEXT("DUSK"));
        }
        break;
    case ECheck::Dawn:
        if (W.day==2 && !A.code && !B.code && A.rank==1 && B.rank==1 && !W.grubs && !W.bait)
            Mark(W,TEXT("RESET"));
        break;
    default: Fail(W,TEXT("route")); break;
    }
}
#endif
