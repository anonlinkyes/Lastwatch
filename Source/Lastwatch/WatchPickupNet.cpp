#include "WatchPickupNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "MailRun.h"
#include "Road.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchPickupPair
{
    namespace Mail=Watch::MailRun;
    namespace Path=Watch::Road;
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

}

bool FWatchPickupNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchPickupNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

namespace WatchPickupPair
{
    static Point Shoulder(uint32 Seed,int32 Target)
    {
        const auto Stop=Mail::spot(Seed,Target);
        const float Center=Path::center(Stop.x);
        return {Stop.x,Center+(Stop.y>Center ? 1.f : -1.f)*(Path::width(Stop.x)-1.25f)};
    }

    // A walking bypass exists on both sides of the cart and the trunk. Bend
    // onto the verge before reaching either and follow the river elsewhere.
    static float Lane(float X)
    {
        auto Bypass=[X](float At) { return Path::ramp(FMath::Abs(X-At),6.1f,2.6f); };
        return Path::center(X)+2.32f*(Bypass(Path::DuckX)-Bypass(Path::JumpX));
    }

    static int32 Outside(const Watch::Match& W)
    {
        int32 Count=0;
        for (const auto& E:W.enemies) if (E.alive && E.x>11.f) ++Count;
        return Count;
    }
}

void FWatchPickupNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH PICKUPNET FAIL slot=%d step=%d reason=%s seed=%u mail=%d t=%.2f host=%.2f,%.2f guest=%.2f,%.2f sent=%d ready=%d,%d recall=%d night=%d horn=%d bands=%d checks=%d"),
        Slot,int32(Next),Reason,W.seed,W.mail,W.clock,H.x,H.y,G.x,G.y,int32(bSent),int32(H.ready),int32(G.ready),
        int32(W.recall),int32(W.phase),int32(W.hornUsed),Bands,Samples);
    ExitIn=0;
    FPlatformMisc::RequestExit(false);
}

void FWatchPickupNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH PICKUPNET %s slot=%d seed=%u age=%.3f peers=%d mail=%d hostX=%.3f guestX=%.3f hostVote=%d guestVote=%d recall=%d night=%d outer=%d horn=%d sent=%d bands=%d frames=%d rings=%d checks=%d maxBytes=%d"),
        Name,Slot,W.seed,W.clock-Start,W.count(),W.mail,H.x,G.x,int32(H.ready),int32(G.ready),int32(W.recall),
        int32(W.phase),WatchPickupPair::Outside(W),int32(W.hornUsed),int32(bSent),Bands,ReturnFrames,Rings,Samples,MaxBytes);
    Entered=W.clock;
    bSent=false;
    Next=Step(uint8(Next)+1);
}

bool FWatchPickupNet::Observe(const Watch::Match& W)
{
    using namespace WatchPickupPair;
    if (W.seed!=Seed || W.day!=1 || W.clock<LastTime || !W.players[0].active ||
        W.count()<1 || W.count()>2 || (W.count()==1 && Next>Step::Guest) ||
        W.wood!=2 || !W.ripe || W.stores.pack() || W.relics || W.mail>Mail::Delivered ||
        (Next<Step::Recall && W.recall) || (Next<Step::Night && W.phase!=Watch::Phase::Day) ||
        (Next>Step::Deliver && W.mail!=Mail::Delivered)) return false;
    const float X=W.players[0].x;
    if (Next==Step::Night && W.clock>LastTime)
    {
        // Bound progress by elapsed server time, even if a client skipped
        // snapshots. A jump straight back to the gate cannot pass this.
        if (X>LastX+.02f || LastX-X>12.f*(W.clock-LastTime)+.20f) return false;
        if (W.recall)
        {
            if (W.phase!=Watch::Phase::Day || X<Path::Finish-.01f) return false;
            ++ReturnFrames;
            if (X>119.f && X<127.f) Bands|=1;
            if (X>97.f && X<105.f) Bands|=2;
            if (X>66.f && X<74.f) Bands|=4;
            if (X>41.f && X<49.f) Bands|=8;
        }
    }
    if (W.hornUsed && !Rings)
    {
        if (Next!=Step::Horn || W.phase!=Watch::Phase::Night || Outside(W)<3) return false;
        ++Rings;
    }
    if (Rings && !W.hornUsed) return false;
    LastTime=W.clock;
    LastX=X;
    for (int32 I=0; I<W.count(); ++I)
    {
        const auto& P=W.players[I];
        if (!P.active || !P.armed() || P.onRoad() || P.weapon || P.ammo!=Watch::Magazine ||
            P.shots || P.casts || P.charges!=(I==0 && P.talked ? 8 : 0) ||
            (P.x>Path::Finish && (P.x>Path::End || W.phase!=Watch::Phase::Day ||
             FMath::Abs(P.y-Path::center(P.x))>Path::width(P.x)+.02f))) return false;
    }
    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.14f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.seed!=Seed || Copy.count()!=W.count() ||
        Copy.phase!=W.phase || Copy.mail!=W.mail || Copy.recall!=W.recall ||
        Copy.hornUsed!=W.hornUsed) return false;
    for (int32 I=0; I<W.count(); ++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if (!B.active || FMath::Abs(A.x-B.x)>.0041f || FMath::Abs(A.y-B.y)>.0041f ||
            A.ready!=B.ready || A.charges!=B.charges || A.talked!=B.talked) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchPickupNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchPickupPair;
    if (!Enabled() || !PC.IsLocalController()) return;
    if (ExitIn>=0.f)
    {
        ExitIn-=FMath::Clamp(DeltaTime,0.f,.25f);
        if (ExitIn<=0.f) FPlatformMisc::RequestExit(false);
        return;
    }
    const UWatchParty* Party=PC.GetGameInstance<UWatchParty>();
    if (!Party || !Party->IsTestingRoom() || PC.GetNetMode()==NM_Standalone ||
        Party->Page!=EWatchPage::Play) return;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    if (Slot==INDEX_NONE)
    {
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (!W.seed || PC.GetSlot()==INDEX_NONE || (!bHost && W.count()!=2)) return;
        Slot=PC.GetSlot();
        const auto* Driver=PC.GetWorld()->GetNetDriver();
        if (Slot!=(bHost ? 0 : 1) || Party->Online() || !Driver || Driver->NetDriverName!=NAME_GameNetDriver ||
            (bHost && (PC.GetNetMode()!=NM_ListenServer || !PC.HasAuthority() || Driver->ClientConnections.Num() ||
                W.count()!=1 || W.mail!=Mail::Closed || H.talked)) || (!bHost && !LocalPair(PC,false)))
        {
            Fail(W,TEXT("entry"));
            return;
        }
        Start=Entered=LastTime=W.clock;
        Deadline=FPlatformTime::Seconds()+165.;
        Seed=W.seed;
        if (!bHost) Next=Step::Guest;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH PICKUP STUDY started slot=%d seed=%u loopback=1"),Slot,Seed);
    }
    const float Age=W.clock-Entered;
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || !Observe(W) || FPlatformTime::Seconds()>Deadline ||
        Age>(Next==Step::Guest ? 85.f : 36.f))
    {
        Fail(W,TEXT("state-or-timeout"));
        return;
    }
    const auto& Me=W.players[Slot];
    const auto Go=[&](Point Target)
    {
        const float DX=Target.x-Me.x, DY=Target.y-Me.y;
        const float D=FMath::Sqrt(DX*DX+DY*DY);
        const bool bStop=D<.25f;
        const float Ahead=FMath::Clamp(DX,-2.3f,2.3f);
        // Come in centrally at the stripes to avoid the old dispatch desk.
        // Ease down for the shoulder, especially on a delayed client.
        const float LaneY=Me.x+Ahead>Path::Finish ? Lane(Me.x+Ahead) : 0.f;
        const float LookY=FMath::Lerp(Target.y,LaneY,Path::ramp(FMath::Abs(DX),2.3f,5.3f));
        const float Yaw=float(FMath::RadiansToDegrees(FMath::Atan2(LookY-Me.y,Ahead)));
        PC.ServerControls(bStop ? 0.f : 1.f,0,Yaw,0,false,false,PC.TriggerSequence,
            D>3.f ? 1 : D<1.15f && !bStop ? 2 : 0);
        return bStop;
    };
    const auto Act=[&](int32 Actor,Watch::Action What)
    {
        if (Slot==Actor && !bSent) { PC.ServerAction(uint8(What)); bSent=true; }
    };
    // Keep the stop tolerance entirely on the village side of x=31.
    const Point Box{30.67f,-1.14f};
    const auto Read=[&](int32 Actor,int32 Task,Point Target,const TCHAR* Event)
    {
        if (W.mail==Task)
        {
            if (Go(Target) && Mail::nearStep(Seed,Task,Me.x,Me.y)) Act(Actor,Watch::Action::Use);
        }
        else if (W.mail==Task+1)
        {
            if (Slot==Actor && !bSent) { Fail(W,TEXT("unrequested-transition")); return; }
            Mark(W,Event);
        }
    };
    if (Age<.32f && Next!=Step::Night && Next!=Step::Horn) return;
    switch (Next)
    {
    case Step::Offer:
        if (W.mail==Mail::Offered && H.talked==1 && H.charges==8) Mark(W,TEXT("OFFER"));
        else if (Go({2.38f,-2.55f})) Act(0,Watch::Action::Use);
        break;
    case Step::Post:
        Read(0,Mail::Offered,Box,TEXT("POST"));
        break;
    case Step::First:
        Read(0,Mail::First,Shoulder(Seed,Mail::First),TEXT("FIRST"));
        break;
    case Step::Guest:
        // The launcher waits for FIRST before it even starts the second
        // process. The late guest must see the host already at that stop.
        if (W.count()<2) break;
        if (!LocalPair(PC,Slot==0) || W.mail!=Mail::Second || !Mail::nearStep(Seed,Mail::First,H.x,H.y) ||
            G.x>2.1f || G.talked || G.charges || G.slate.visited || H.ready || G.ready)
        {
            Fail(W,TEXT("late-join"));
            return;
        }
        Mark(W,TEXT("GUEST"));
        break;
    case Step::Vote:
        Act(1,Watch::Action::Ready);
        if (G.ready && !H.ready && W.mail==Mail::Second) Mark(W,TEXT("VOTE"));
        break;
    case Step::Withdraw:
        Act(1,Watch::Action::Ready);
        if (!G.ready && !H.ready && W.mail==Mail::Second) Mark(W,TEXT("WITHDRAW"));
        break;
    case Step::Second:
        Read(1,Mail::Second,Shoulder(Seed,Mail::Second),TEXT("SECOND"));
        break;
    case Step::Pouch:
        Read(0,Mail::Pouch,Shoulder(Seed,Mail::Pouch),TEXT("POUCH"));
        break;
    case Step::Split:
        // Probe the upper signed 16-bit coordinate boundary. One participant
        // stays beyond x=128 while the other follows the road back on foot.
        if (Go(Slot==0 ? Point{139.4f,Path::center(139.4f)} : Box) && H.x>139.f &&
            G.x<=Path::Finish && Mail::nearStep(Seed,Mail::Return,G.x,G.y) && W.mail==Mail::Return)
            Mark(W,TEXT("SPLIT"));
        break;
    case Step::Deliver:
        if (W.mail==Mail::Delivered) Mark(W,TEXT("DELIVER"));
        else Act(1,Watch::Action::Use);
        break;
    case Step::Petition:
        Act(1,Watch::Action::Ready);
        if (G.ready && !H.ready && H.x>138.f) Mark(W,TEXT("PETITION"));
        break;
    case Step::Recall:
        Act(0,Watch::Action::Ready);
        if (W.recall && H.x>132.f && W.phase==Watch::Phase::Day) Mark(W,TEXT("RECALL"));
        break;
    case Step::Night:
        // Intentionally send no movement. The normal vote must bring the
        // host all the way back, without skipping the obstacles or daylight.
        if (W.phase==Watch::Phase::Night)
        {
            if (H.x>Path::Finish || G.x>Path::Finish || W.recall || H.ready || G.ready ||
                Bands!=15 || ReturnFrames<60 || Age<8.f || W.hornUsed)
            {
                Fail(W,TEXT("unsafe-dusk"));
                return;
            }
            Mark(W,TEXT("NIGHT"));
        }
        break;
    case Step::Horn:
        if (W.hornUsed && Rings==1 && Outside(W)>=3) Mark(W,TEXT("HORN"));
        break;
    case Step::Complete:
        if (Age<1.35f) break;
        if (!LocalPair(PC,Slot==0) || W.phase!=Watch::Phase::Night || !W.hornUsed || Rings!=1 ||
            W.recall || Samples<100 || W.mail!=Mail::Delivered)
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        Mark(W,TEXT("PASS"));
        ExitIn=Slot==0 ? 3.f : 1.f;
        break;
    default: Fail(W,TEXT("route")); break;
    }
}
#endif
