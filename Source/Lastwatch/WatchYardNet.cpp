#include "WatchYardNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Oilskin.h"
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchYardPair
{
    namespace Target=Watch::Oilskin;
    using Zone=Watch::Oilskin::Zone;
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

    static bool Readout(const Watch::Match& W,int32 Slot,Zone Hit,int32 Tenths)
    {
        const auto& P=W.players[Slot];
        return P.coat==Tenths && P.noticeTime>0 && Target::zone(P.notice)==Hit;
    }
    static int32 Experience(const Watch::Player& P)
    {
        return (P.rank-1)*5+P.xp;
    }
    static int32 ExpectedXP(const Watch::Match& W,int32 I)
    {
        // Only skeletons in this watch. The guest earns one assist at
        // dawn for the third frost hit, independently observed below.
        return W.players[I].kills+int32(I==1 && W.day==2);
    }
}

bool FWatchYardNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchYardNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchCreelNet")) && !FParse::Param(Args,TEXT("WatchPickupNet")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

bool FWatchYardNet::Observe(const Watch::Match& W)
{
    using namespace WatchYardPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    if (!Seed || W.seed!=Seed || W.clock<Entered || W.count()!=2 || W.day<1 || W.day>2 ||
        W.core<=0 || W.gates[0] || W.gates[1] || W.gates[2] || W.relics || W.stores.pack() ||
        (W.phase!=Phase::Day && W.phase!=Phase::Night) || H.weapon!=0 || H.casts ||
        (G.weapon!=0 && G.weapon!=12) || H.practice.packed() || H.practice.ready!=-1) return false;

    for(int32 I=0;I<2;++I)
    {
        const auto& P=W.players[I];
        if(!P.active || !P.armed() || P.charges || P.talked || !P.practice.valid() ||
           Experience(P)!=ExpectedXP(W,I)) return false;
        if(W.phase==Phase::Night)
        {
            if(P.coat || W.yard(I)) return false;
        }
        else if(W.remaining() || P.hp!=100 || (P.coat && !W.yard(I))) return false;
    }
    if (W.day==1 && W.phase==Phase::Day)
    {
        if (H.kills || G.kills || G.practice.packed() || G.practice.ready!=-1 || H.shots>2 || G.shots>2 ||
            G.casts>1 || G.castHit || H.crit || G.crit || H.impact==2 || G.impact==2 ||
            H.ammo!=H.capacity()-H.shots || G.ammo!=G.capacity()-G.shots) return false;
    }
    if(W.day==2)
    {
        if(G.practice.packed()!=(3<<4) || G.practice.ready!=2 || G.shots<2 || G.kills!=1) return false;
        if(Next>ECheck::Defense && (H.kills!=HostKills || G.kills!=NightKills ||
            H.shots>HostShots+1 || G.shots>NightShots+2)) return false;
    }

    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.11f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.seed!=Seed || Copy.day!=W.day ||
        Copy.phase!=W.phase) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& P=W.players[I];
        const auto& Q=Copy.players[I];
        if (!Q.active || P.coat!=Q.coat || P.notice!=Q.notice || W.yard(I)!=Copy.yard(I) ||
            P.practice.packed()!=Q.practice.packed() || P.practice.ready!=Q.practice.ready ||
            P.shots!=Q.shots || P.ammo!=Q.ammo || P.weapon!=Q.weapon || P.impact!=Q.impact ||
            P.casts!=Q.casts || P.castHit!=Q.castHit || P.kills!=Q.kills || P.xp!=Q.xp ||
            P.rank!=Q.rank || P.ready!=Q.ready) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchYardNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH YARDNET FAIL slot=%d step=%d reason=%s clock=%.3f sent=%d host=%.2f,%.2f,%.1f peer=%.2f,%.2f,%.1f coats=%d,%d shots=%d,%d gear=%d,%d notices=%d,%d casts=%d frost=%d held=%d phase=%d killsA=%d killsB=%d expectedA=%d expectedB=%d xpA=%d xpB=%d"),
        Slot,int32(Next),Reason,W.clock,int32(bSent),H.x,H.y,H.yaw,G.x,G.y,G.yaw,H.coat,G.coat,H.shots,G.shots,
        H.weapon,G.weapon,H.notice,G.notice,G.casts,G.practice.marks[2],G.practice.ready,int32(W.phase),
        H.kills,G.kills,WatchYardPair::ExpectedXP(W,0),WatchYardPair::ExpectedXP(W,1),
        WatchYardPair::Experience(H),WatchYardPair::Experience(G));
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchYardNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    using namespace WatchYardPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARDNET %s slot=%d age=%.3f day=%d night=%d sent=%d a=%d b=%d zoneA=%d zoneB=%d gearA=%d gearB=%d hitsA=%d hitsB=%d ammoA=%d ammoB=%d shotsA=%d shotsB=%d xpA=%d xpB=%d killsA=%d killsB=%d casts=%d hit=%d school=%d frost=%d held=%d marksA=%d marksB=%d xA=%.2f yA=%.2f xB=%.2f yB=%.2f"),
        Name,Slot,W.clock-Started,W.day,int32(W.phase==Phase::Night),int32(bSent),H.coat,G.coat,
        int32(Target::zone(H.notice)),int32(Target::zone(G.notice)),H.weapon,G.weapon,H.impact,G.impact,
        H.ammo,G.ammo,H.shots,G.shots,Experience(H),Experience(G),H.kills,G.kills,G.casts,int32(G.castHit),
        G.spell,G.practice.marks[2],G.practice.ready,H.practice.packed(),G.practice.packed(),H.x,H.y,G.x,G.y);
    Entered=W.clock;
    Settled=-1.f;
    SampleAt=-1.f;
    bSent=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchYardNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchYardPair;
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
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARD STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (Slot!=(bHost ? 0 : 1) || !LocalPair(PC,bHost) || Party->Online() || !W.seed ||
            W.day!=1 || W.phase!=Phase::Day || H.coat || G.coat || H.shots || G.shots ||
            !W.ripe || W.grubs || W.bait || W.wood!=2 || W.gates[1])
        {
            Fail(W,TEXT("entry"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+123.;
        Seed=W.seed;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARDNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1"),
            Slot,int32(bHost),Seed);
    }
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if(FPlatformTime::Seconds()>Deadline || Age>(Next==ECheck::Defense ? 56.f:12.f))
    {
        Fail(W,TEXT("timeout"));
        return;
    }
    if(Next==ECheck::Complete)
    {
        if(!LocalPair(PC,Slot==0) || Samples<320 || W.day!=2 || W.phase!=Phase::Night ||
            H.coat || G.coat || G.practice.ready!=2 || G.weapon!=12 || !HostKills ||
            H.shots!=HostShots+1 || G.shots!=NightShots+2)
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARDNET PASS slot=%d seed=%u checks=%d maxBytes=%d day=%d shotsA=%d shotsB=%d killsA=%d killsB=%d a=%d b=%d frost=%d held=%d xpA=%d xpB=%d"),
            Slot,Seed,Samples,MaxBytes,W.day,H.shots,G.shots,H.kills,G.kills,H.coat,G.coat,G.practice.marks[2],G.practice.ready,
            Experience(H),Experience(G));
        ExitIn=Slot==0 ? 3.f : 1.f;
        return;
    }

    const auto& Me=W.players[Slot];
    if(Next==ECheck::Defense)
    {
        if(W.phase!=Phase::Night)
        {
            PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
            if(W.day!=2 || LastNight>1.3f || Age<40.f || G.practice.ready!=2 || G.casts<4 ||
                !H.kills || HostKills!=1 || NightKills!=1 || G.shots!=2 || H.coat || G.coat)
            {
                Fail(W,TEXT("defense"));
                return;
            }
            HostKills=H.kills;
            HostShots=H.shots;
            NightKills=G.kills;
            NightShots=G.shots;
            Mark(W,TEXT("DAWN"));
            return;
        }
        if(W.nightLeft>LastNight+.01f) { Fail(W,TEXT("night-clock")); return; }
        LastNight=W.nightLeft;
        // A real held effect requires useful hits at night. The guest trains
        // frost from scratch, keeping the rifle holstered until daylight.
        const Watch::Enemy* Foe=nullptr;
        const Watch::Enemy* Tagged=nullptr;
        float Best=1.e6f;
        for(const auto& E:W.enemies)
        {
            if(!E.alive) continue;
            if(E.chill>0) Tagged=&E;
            const float D2=FMath::Square(E.x-Me.x)+FMath::Square(E.y-Me.y);
            if(D2<Best) { Best=D2; Foe=&E; }
        }
        // The guest alone lands the first three needles. Two kill the
        // first skeleton. The third leaves the next on 32 of 66 HP.
        // Let both peers observe this victim before the host fires.
        if(G.practice.ready==2 && Settled<0)
        {
            if(G.kills!=1 || G.shots!=2 || H.shots!=2 || H.kills || !Tagged ||
               Tagged->kind!=0 || FMath::Abs(Tagged->hp-32.f)>.01f || !G.castHit || G.lastSpell!=2)
            {
                Fail(W,TEXT("frost-tag"));
                return;
            }
            NightKills=G.kills;
            Settled=W.clock;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARD STUDY TAG slot=%d hp=%.1f killsA=%d killsB=%d xpA=%d xpB=%d"),
                Slot,Tagged->hp,H.kills,G.kills,Experience(H),Experience(G));
        }
        if(H.kills && !HostKills)
        {
            if(!NightKills || H.kills!=1 || H.shots<=2 || G.kills!=1 || G.shots!=2 || Tagged ||
                W.clock-Settled>3.f)
            {
                Fail(W,TEXT("host-finish"));
                return;
            }
            HostKills=H.kills;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH YARD STUDY FINISH slot=%d killsA=%d killsB=%d xpA=%d xpB=%d"),
                Slot,H.kills,G.kills,Experience(H),Experience(G));
        }
        if(!HostKills && Tagged) Foe=Tagged;
        if(Slot==1 && G.spell!=2 && !bSent)
        {
            PC.ServerChooseArt(2);
            bSent=true;
        }
        if(!Foe || Me.hp<=0 || LastNight<.55f)
        {
            PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
            return;
        }
        const FVector To(Foe->x-Me.x,Foe->y-Me.y,-Me.eyeZ());
        if(Slot==1)
        {
            if(G.spell==2 && G.practice.ready<0 && !G.magic.cooldown && !G.castLock &&
               Best<31.f*31.f && G.magic.energy>=17)
            {
                const FRotator Aim=(To+FVector(0,0,.97)).Rotation();
                PC.ServerCast(float(Aim.Yaw),float(Aim.Pitch));
            }
            return;
        }
        const auto& Weak=Watch::Weak[Foe->kind];
        const FVector Offset=FRotator(0,Foe->yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        const FRotator Aim=(To+Offset).Rotation();
        const bool bCover=G.practice.ready==2 && Settled>=0 && W.clock-Settled>=.28f;
        PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),true,bCover,PC.TriggerSequence,0);
        return;
    }

    if(Age<.28f) return;
    const auto Walk=[&](const TCHAR* Event,float Y,bool bBlade=false)
    {
        const auto Difference=[&](int32 I)
        {
            const float X=Target::X+(I==0 ? -.34f : bBlade ? 0.f : .34f);
            const float GoalY=bBlade && !I ? Target::LineY:Y;
            return FVector2f(X-W.players[I].x,GoalY-W.players[I].y);
        };
        const auto D=Difference(Slot);
        const float M=D.Size();
        const bool bStop=M<.16f;
        PC.ServerControls(bStop ? 0.f:D.X/M,bStop ? 0.f:D.Y/M,0,0,false,false,PC.TriggerSequence,
            M<1.3f && !bStop ? 2:0);
        if(!bStop || Difference(1-Slot).Size()>.24f) Settled=-1.f;
        else if(Settled<0) Settled=W.clock;
        else if(W.clock-Settled>.21f) Mark(W,Event);
    };
    const auto Shot=[&](int32 Shooter,float X,float Y,float Z)
    {
        if(Slot!=Shooter || Me.cooldown || Me.switching || Me.castLock || Me.reload) return;
        if(!bSent) { ++PC.TriggerSequence; bSent=true; }
        const FRotator Aim=FVector(Target::X+X-Me.x,Target::Y+Y-Me.y,Z-Me.eyeZ()).Rotation();
        PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),false,false,PC.TriggerSequence,0);
    };
    const auto Hit=[&](int32 I,Zone ZoneId,int32 Amount,int32 Count)
    {
        const auto& P=W.players[I];
        return P.shots==Count && P.impact==1 && Readout(W,I,ZoneId,Amount) && !P.crit;
    };
    switch(Next)
    {
        case ECheck::Approach: Walk(TEXT("APPROACH"),0); break;
        case ECheck::Line: Walk(TEXT("LINE"),Target::LineY); break;
        case ECheck::Bind:
            if(Slot==1 && !bSent) { PC.ServerChooseArt(1); bSent=true; }
            if(G.spell==1 && !H.spell) Mark(W,TEXT("BIND"));
            break;
        case ECheck::Body:
            Shot(0,0,0,1.04f);
            if(Hit(0,Zone::Body,320,1) && !G.coat && !G.shots) Mark(W,TEXT("BODY"));
            break;
        case ECheck::Head:
            Shot(1,.09f,.08f,1.79f);
            if(Hit(0,Zone::Body,320,1) && Hit(1,Zone::Head,480,1)) Mark(W,TEXT("HEAD"));
            break;
        case ECheck::Shoulder:
            Shot(0,-.33f,.10f,1.62f);
            if(Hit(0,Zone::Shoulder,640,2) && Hit(1,Zone::Head,480,1)) Mark(W,TEXT("SHOULDER"));
            break;
        case ECheck::Leg:
            Shot(1,-.25f,0,.36f);
            if(Hit(0,Zone::Shoulder,640,2) && Hit(1,Zone::Leg,320,2) &&
                W.hud(1).notice.find("Leg hits slow pursuit")!=std::string::npos &&
                W.hud(0).notice.find("Double impact")!=std::string::npos) Mark(W,TEXT("LEG"));
            break;
        case ECheck::Spark:
            if(Slot==1 && !bSent && !G.cooldown)
            {
                const FRotator Aim=FVector(Target::X-G.x,Target::Y-G.y,1.04f-G.eyeZ()).Rotation();
                PC.ServerCast(float(Aim.Yaw),float(Aim.Pitch));
                bSent=true;
            }
            if(G.casts==1 && G.lastSpell==1 && G.magic.energy<84 && !G.castHit &&
                Readout(W,1,Zone::Spell,400) && Hit(0,Zone::Shoulder,640,2)) Mark(W,TEXT("SPARK"));
            break;
        case ECheck::Dusk:
        case ECheck::Reset:
            if(!bSent && W.phase==Phase::Day)
            {
                PC.ServerAction(uint8(Act::Ready));
                bSent=true;
            }
            if(W.phase==Phase::Night && !W.yardActive() && !H.coat && !G.coat && !H.ready && !G.ready)
            {
                LastNight=W.nightLeft;
                Mark(W,Next==ECheck::Dusk ? TEXT("DUSK"):TEXT("RESET"));
            }
            break;
        case ECheck::Carry:
            Shot(1,-.33f,.10f,1.62f);
            if(Hit(1,Zone::Shoulder,640,NightShots+1) && !H.coat && H.shots==HostShots)
                Mark(W,TEXT("CARRY"));
            break;
        case ECheck::Draw:
            if(Slot==1 && !bSent && !G.cooldown)
            {
                PC.ServerAction(uint8(Act::Swap));
                bSent=true;
            }
            if(G.weapon==12 && !G.switching && G.other==0 && G.otherAmmo==11) Mark(W,TEXT("DRAW"));
            break;
        case ECheck::Close: Walk(TEXT("CLOSE"),Target::BladeY,true); break;
        case ECheck::Blade:
            Shot(1,0,0,1.04f);
            if(!G.windup && Hit(1,Zone::Blade,760,NightShots+2) && !H.coat)
                Mark(W,TEXT("BLADE"));
            break;
        case ECheck::Pair:
            Shot(0,.09f,.08f,1.79f);
            if(Hit(0,Zone::Head,480,HostShots+1) && Hit(1,Zone::Blade,760,NightShots+2))
                Mark(W,TEXT("PAIR"));
            break;
        default: Fail(W,TEXT("stage")); break;
    }
}
#endif
