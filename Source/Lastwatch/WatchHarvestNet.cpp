#include "WatchHarvestNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchHarvestPair
{
    namespace Job=Watch::Reclaim;
    using Point=Watch::Wild::Point;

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

    static bool Notice(const Watch::Match& W,int32 I,const char* Text)
    {
        return W.hud(I).notice.find(Text)!=std::string::npos;
    }

    static bool Dressed(const Watch::Player& P,bool bTool)
    {
        return P.alternate==bTool && !P.switching && (bTool ?
            P.weapon==Job::Tool && !P.other && P.otherAmmo==Watch::Magazine :
            !P.weapon && P.other==Job::Tool && P.ammo==Watch::Magazine);
    }
}

bool FWatchHarvestNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchHarvestNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

bool FWatchHarvestNet::Observe(const Watch::Match& W)
{
    using namespace WatchHarvestPair;
    const auto& S=W.stores;
    const int32 Gate=W.gates[2];
    if (W.seed!=Seed || W.day!=1 || W.phase!=Watch::Phase::Day || W.clock<Entered ||
        W.count()!=2 || !W.ripe || W.relics || W.core!=100 || W.gates[0] || W.gates[1] ||
        (Gate!=0 && Gate!=60 && Gate!=120) || !S.valid() || S.delivered!=Job::Rest) return false;
    // Balance the actual supplies on every observed frame, not only at the
    // end. A delayed debit must never hide a duplicate harvest or payout.
    if (W.wood!=2+3*int32(S.stage[Job::Pine]==2)-2*int32(Gate>0) ||
        S.iron!=2*int32(S.stage[Job::Vein]==2)+int32(S.stage[Job::Coffer]==2)-int32(Gate==120)) return false;
    for (int32 I=0; I<2; ++I)
    {
        const auto& P=W.players[I];
        if (!P.active || !P.armed() || P.hp!=100 || P.talked || P.casts || P.letters || P.memories ||
            P.shots>3 || P.charges!=4*int32(S.stage[Job::Coffer]==2) ||
            (Next>ECheck::Axes && Next<ECheck::Stow && !Dressed(P,true))) return false;
    }
    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.11f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.seed!=Seed || Copy.wood!=W.wood ||
        Copy.stores.pack()!=S.pack() || Copy.gates[2]!=Gate) return false;
    for (int32 I=0; I<2; ++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if (!B.active || A.weapon!=B.weapon || A.other!=B.other || A.shots!=B.shots ||
            A.impact!=B.impact || A.charges!=B.charges || A.ammo!=B.ammo ||
            A.otherAmmo!=B.otherAmmo || A.notice!=B.notice) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchHarvestNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH HARVESTNET FAIL slot=%d step=%d reason=%s clock=%.3f sent=%d overlap=%d host=%.2f,%.2f,%.1f peer=%.2f,%.2f,%.1f sites=%d,%d shots=%d,%d hits=%d,%d notes=%d,%d stores=%d wood=%d gate=%d"),
        Slot,int32(Next),Reason,W.clock,int32(bSent),Overlap,H.x,H.y,H.yaw,G.x,G.y,G.yaw,W.worksite(0),W.worksite(1),
        H.shots,G.shots,H.impact,G.impact,H.notice,G.notice,W.stores.pack(),W.wood,W.gates[2]);
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchHarvestNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    const auto& S=W.stores;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVESTNET %s slot=%d age=%.3f sent=%d pine=%d vein=%d chest=%d order=%d delivered=%d wood=%d iron=%d gate=%d hostTool=%d guestTool=%d hostShots=%d guestShots=%d hostHit=%d guestHit=%d hostCharges=%d guestCharges=%d overlap=%d recipient=%d"),
        Name,Slot,W.clock-Started,int32(bSent),S.stage[0],S.stage[1],S.stage[2],S.order,S.delivered,W.wood,S.iron,
        W.gates[2],H.weapon,G.weapon,H.shots,G.shots,H.impact,G.impact,H.charges,G.charges,Overlap,Recipient);
    Entered=W.clock;
    Settled=-1.f;
    SampleAt=-1.f;
    bSent=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchHarvestNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchHarvestPair;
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
    const auto& S=W.stores;
    if (Slot==INDEX_NONE)
    {
        if (!Deadline && PC.GetNetMode()==NM_ListenServer && W.count()==1 && PC.GetSlot()==0 && W.seed)
        {
            Deadline=FPlatformTime::Seconds()+85.;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVEST STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (Slot!=(bHost ? 0 : 1) || !LocalPair(PC,bHost) || Party->Online() || !W.seed ||
            !Dressed(H,false) || !Dressed(G,false) || H.shots || G.shots || S.pack() || W.wood!=2)
        {
            Fail(W,TEXT("entry"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+65.;
        Seed=W.seed;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVESTNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1"),
            Slot,int32(bHost),Seed);
    }
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if (FPlatformTime::Seconds()>Deadline || Age>12.f) { Fail(W,TEXT("timeout")); return; }
    if (Next==ECheck::Complete)
    {
        if (!LocalPair(PC,Slot==0) || Samples<60 || (!Slot && Overlap!=3) || Recipient<0 ||
            H.shots!=3 || G.shots!=3 || !Dressed(H,false) || !Dressed(G,false) ||
            S.order!=Job::Mine || W.wood!=3 || S.iron!=2 || H.charges!=4 || G.charges!=4 || W.gates[2]!=120)
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH HARVESTNET PASS slot=%d seed=%u checks=%d maxBytes=%d hostAmmo=%d guestAmmo=%d overlap=%d recipient=%d"),
            Slot,Seed,Samples,MaxBytes,H.ammo,G.ammo,Overlap,Recipient);
        ExitIn=Slot==0 ? 3.f : 1.f;
        return;
    }

    // Give the other observer several snapshots of each result before
    // moving again. Movement is world-aligned until we stop and face a site.
    if (Age<.25f) return;
    const auto& Me=W.players[Slot];
    const Point Tree=Job::spot(W.map,Job::Pine), Seam=Job::spot(W.map,Job::Vein);
    const Point Chest=Job::spot(W.map,Job::Coffer), Desk=Job::spot(W.map,Job::Board);
    const auto Bank=[](float Y) { return Y+(Y>0 ? -1.46f : 1.46f); };
    const auto Look=[&](int32 Site)
    {
        const Point Target=Site<0 ? Point{10.f,6.f} : Job::spot(W.map,Site);
        const float Height=Site==Job::Pine ? 1.06f : Site==Job::Vein ? .62f : .84f;
        return FVector(Target.x-Me.x,Target.y-Me.y,Height-Me.eyeZ()).Rotation();
    };
    const auto Walk=[&](float X,float Y,const TCHAR* Event,int32 Site=-1)
    {
        const auto Distance=[&](int32 I)
        {
            const float Offset=I==0 ? -.38f : .38f;
            return FVector2f(X+Offset-W.players[I].x,Y-W.players[I].y);
        };
        const auto Delta=Distance(Slot);
        const float D=Delta.Size();
        const bool bStop=D<.23f;
        const auto Aim=bStop ? Look(Site) : FRotator::ZeroRotator;
        PC.ServerControls(bStop ? 0.f : Delta.X/D,bStop ? 0.f : Delta.Y/D,float(Aim.Yaw),float(Aim.Pitch),
            false,false,PC.TriggerSequence,D<1.3f && !bStop ? 2 : 0);
        bool bTogether=bStop && Distance(1-Slot).Size()<.32f;
        if (bTogether && Site>=0)
            for (int32 I=0; I<2; ++I)
            {
                const auto& P=W.players[I];
                if (W.worksite(I)!=Site || !Job::facing(W.map,Site,P.x,P.y,P.yaw) ||
                    W.pickReady(I)!=(Site==Job::Vein)) bTogether=false;
            }
        if (bTogether && Next==ECheck::Gate) bTogether=BothPrompt(W,"Build barricade");
        if (!bTogether) Settled=-1.f;
        else if (Settled<0) Settled=W.clock;
        else if (W.clock-Settled>=.16f) Mark(W,Event);
    };
    const auto Use=[&](int32 Worker)
    {
        if (!bSent && (Worker==Slot || Worker==INDEX_NONE))
        {
            PC.ServerAction(uint8(Watch::Action::Use));
            bSent=true;
        }
    };
    const auto Compete=[&](int32 Site,int32 HostShots,int32 GuestShots,const TCHAR* Event)
    {
        // Two real taps during the same remaining piece of material. Repeat
        // the press counter on unreliable moves, never a held trigger.
        if (!bSent && (Me.cooldown>0 || Age<(Slot==0 ? .83f : .78f))) return;
        if (!bSent) { ++PC.TriggerSequence; bSent=true; }
        const auto Aim=Look(Site);
        PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),false,false,PC.TriggerSequence,0);
        if (H.shots!=HostShots || G.shots!=GuestShots) return;
        // A replicated frame can skip the 130 ms windup. The authority
        // must witness both swings in flight before either can finish it.
        const int32 Bit=1<<Site;
        if (S.stage[Site]==1 && !H.impact && !G.impact) Overlap|=Bit;
        if (H.cooldown || G.cooldown) return;
        if ((!Slot && !(Overlap&Bit)) || S.stage[Site]!=2 || H.impact+G.impact!=1)
        {
            Fail(W,TEXT("contested-contact"));
            return;
        }
        Mark(W,Event);
    };
    const auto Order=[&](int32 Worker,int32 What,const TCHAR* Event)
    {
        Use(Worker);
        const char* Prompt=What==Job::Cut ? "Change order" : What==Job::Mine ? "Cancel" : "Ask Bram";
        if (S.order==What && BothPrompt(W,Prompt)) Mark(W,Event);
    };

    switch (Next)
    {
    case ECheck::Axes:
    case ECheck::Stow:
    {
        const bool bDraw=Next==ECheck::Axes;
        if (!bSent)
        {
            // A second guest use on the full gate must leave the town's
            // stock intact. Its reliable swap follows on the same channel.
            if (!bDraw && Slot==1) PC.ServerAction(uint8(Watch::Action::Use));
            PC.ServerAction(uint8(Watch::Action::Swap));
            bSent=true;
        }
        if (Dressed(H,bDraw) && Dressed(G,bDraw))
            Mark(W,bDraw ? TEXT("AXES") : TEXT("STOW"));
        break;
    }
    case ECheck::Road: Walk(Tree.x,0,TEXT("ROAD")); break;
    case ECheck::Pine: Walk(Tree.x,Bank(Tree.y),TEXT("PINE"),Job::Pine); break;
    case ECheck::Nick:
        Use(1);
        if (S.stage[Job::Pine]==1 && !H.shots && G.shots==1 && G.impact==1)
            Mark(W,TEXT("NICK"));
        break;
    case ECheck::Timber: Compete(Job::Pine,1,2,TEXT("TIMBER")); break;
    case ECheck::Vein: Walk(Seam.x,Bank(Seam.y),TEXT("VEIN"),Job::Vein); break;
    case ECheck::Chip:
        Use(0);
        if (S.stage[Job::Vein]==1 && H.shots==2 && G.shots==2 && H.impact==1)
            Mark(W,TEXT("CHIP"));
        break;
    case ECheck::Ore: Compete(Job::Vein,3,3,TEXT("ORE")); break;
    case ECheck::Return: Walk(Seam.x,0,TEXT("RETURN")); break;
    case ECheck::East: Walk(Chest.x,0,TEXT("EAST")); break;
    case ECheck::Cache: Walk(Chest.x,Bank(Chest.y),TEXT("CACHE"),Job::Coffer); break;
    case ECheck::Pry:
        Use(1);
        if (S.stage[Job::Coffer]==1 && BothPrompt(W,"Take iron")) Mark(W,TEXT("PRY"));
        break;
    case ECheck::Hoard:
        // Both use the open tray, even if the other's request got there
        // first. One receives the payout notice, the other reads the tally.
        Use(INDEX_NONE);
        if (S.stage[Job::Coffer]==2 && BothPrompt(W,"Read the invaders"))
        {
            for (int32 I=0; I<2; ++I)
                if (Notice(W,I,"four charges") && Notice(W,1-I,"furnace tally")) Recipient=I;
            if (Recipient!=INDEX_NONE) Mark(W,TEXT("HOARD"));
        }
        break;
    case ECheck::Tally:
        Use(Recipient);
        if (Notice(W,0,"furnace tally") && Notice(W,1,"furnace tally")) Mark(W,TEXT("TALLY"));
        break;
    case ECheck::West: Walk(Desk.x+.52f,Bank(Chest.y),TEXT("WEST")); break;
    case ECheck::Bram: Walk(Desk.x+.52f,Desk.y-1.45f,TEXT("BRAM"),Job::Board); break;
    case ECheck::Cut: Order(0,Job::Cut,TEXT("CUT")); break;
    case ECheck::Mine: Order(1,Job::Mine,TEXT("MINE")); break;
    case ECheck::Cancel: Order(0,Job::Rest,TEXT("CANCEL")); break;
    case ECheck::Recut: Order(1,Job::Cut,TEXT("RECUT")); break;
    case ECheck::Remine: Order(0,Job::Mine,TEXT("REMINE")); break;
    case ECheck::Gate: Walk(11.55f,6.f,TEXT("GATE")); break;
    case ECheck::Build:
        Use(1);
        if (W.gates[2]==60 && BothPrompt(W,"Plate barricade")) Mark(W,TEXT("BUILD"));
        break;
    case ECheck::Plate:
        Use(0);
        if (W.gates[2]==120 && BothPrompt(W,"full strength")) Mark(W,TEXT("PLATE"));
        break;
    default: Fail(W,TEXT("route")); break;
    }
}
#endif
