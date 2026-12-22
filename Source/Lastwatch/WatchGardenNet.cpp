#include "WatchGardenNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "KitchenGarden.h"
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchGardenPair
{
    namespace Bed=Watch::KitchenGarden;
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
    static bool BothTold(const Watch::Match& W)
    {
        const auto* Note=Bed::notice(W.crop);
        return W.hud(0).notice==Note && W.hud(1).notice==Note;
    }
}

bool FWatchGardenNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchGardenNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchYardNet")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchCreelNet")) && !FParse::Param(Args,TEXT("WatchPickupNet")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

bool FWatchGardenNet::Observe(const Watch::Match& W)
{
    using namespace WatchGardenPair;
    if (!Seed || W.seed!=Seed || W.clock<Entered || W.count()!=2 || W.day<1 || W.day>2 ||
        W.core<=0 || W.bait || W.relics || W.choice || W.stores.pack() || W.fox.owner!=-1 ||
        (W.phase!=Phase::Day && W.phase!=Phase::Night) || (W.grubs && W.ripe) ||
        W.crop<Bed::Empty || W.crop>Bed::Mint || (W.crop && !W.grubs)) return false;
    int32 Built=0;
    for(int32 HP:W.gates)
    {
        if(HP<0 || HP>60 || (W.phase==Phase::Day && HP!=0 && HP!=60)) return false;
        Built+=int32(HP>0);
    }
    // One harvest per day, +2 on the first dawn, -2 for each barricade.
    if(W.wood!=2+(W.day-1)*6+(W.ripe ? 0:4)-2*Built || (W.day==1 && Built)) return false;
    if(W.phase==Phase::Night)
    {
        if(!W.grubs || W.crop!=(W.day==1 ? Bed::Mint:Bed::Rush) ||
           (W.day==2 && Built!=3)) return false;
    }
    else if(W.remaining() || W.nightLeft>0) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& P=W.players[I];
        if(!P.active || !P.armed() || P.weapon || P.talked || P.creel.code || P.spell ||
            P.casts>W.day || (W.day==1 && Next<=ECheck::Light && (P.kills || P.shots))) return false;
    }

    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.11f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.seed!=Seed || Copy.day!=W.day ||
        Copy.phase!=W.phase || Copy.wood!=W.wood || Copy.grubs!=W.grubs ||
        Copy.ripe!=W.ripe || Copy.crop!=W.crop) return false;
    for(int32 I=0;I<3;++I) if(Copy.gates[I]!=W.gates[I]) return false;
    for(int32 I=0;I<2;++I)
    {
        const auto& P=W.players[I];
        const auto& Q=Copy.players[I];
        if (!Q.active || P.notice!=Q.notice || P.casts!=Q.casts || P.magic.energy!=Q.magic.energy ||
            P.ready!=Q.ready || P.kills!=Q.kills || P.shots!=Q.shots) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchGardenNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH GARDENNET FAIL slot=%d step=%d reason=%s clock=%.3f sent=%d host=%.2f,%.2f,%.1f peer=%.2f,%.2f,%.1f notes=%d,%d wood=%d crop=%d grubs=%d gates=%d,%d,%d casts=%d,%d light=%d,%d day=%d phase=%d"),
        Slot,int32(Next),Reason,W.clock,int32(bSent),H.x,H.y,H.yaw,G.x,G.y,G.yaw,H.notice,G.notice,
        W.wood,W.crop,int32(W.grubs),W.gates[0],W.gates[1],W.gates[2],H.casts,G.casts,H.magic.energy,
        G.magic.energy,W.day,int32(W.phase));
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchGardenNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    using namespace WatchGardenPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH GARDENNET %s slot=%d age=%.3f day=%d night=%d sent=%d ripe=%d grubs=%d crop=%d wood=%d gateA=%d gateB=%d gateC=%d rowH=%d rowG=%d castsH=%d castsG=%d lightH=%d lightG=%d shotsH=%d shotsG=%d killsH=%d killsG=%d noticeH=%.2f noticeG=%.2f xH=%.2f yH=%.2f xG=%.2f yG=%.2f"),
        Name,Slot,W.clock-Started,W.day,int32(W.phase==Phase::Night),int32(bSent),
        int32(W.ripe),int32(W.grubs),W.crop,W.wood,W.gates[0],W.gates[1],W.gates[2],
        Bed::row(H.x,H.y,H.yaw),Bed::row(G.x,G.y,G.yaw),H.casts,G.casts,H.magic.energy,G.magic.energy,
        H.shots,G.shots,H.kills,G.kills,H.noticeTime,G.noticeTime,H.x,H.y,G.x,G.y);
    Entered=W.clock;
    Settled=-1.f;
    SampleAt=-1.f;
    bSent=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchGardenNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchGardenPair;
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
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH GARDEN STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (Slot!=(bHost ? 0 : 1) || !LocalPair(PC,bHost) || Party->Online() || !W.seed ||
            W.day!=1 || W.phase!=Phase::Day || W.crop || H.casts || G.casts ||
            !W.ripe || W.grubs || W.bait || W.wood!=2 || W.gates[1])
        {
            Fail(W,TEXT("entry"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+156.;
        Seed=W.seed;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GARDENNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1"),
            Slot,int32(bHost),Seed);
    }
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    const float Limit=Next==ECheck::Fight ? 48.f : Next==ECheck::Hit ? 34.f:12.f;
    if(FPlatformTime::Seconds()>Deadline || Age>Limit) { Fail(W,TEXT("timeout")); return; }
    if(Next==ECheck::Complete)
    {
        if(!LocalPair(PC,Slot==0) || Samples<440 || W.day!=2 || W.phase!=Phase::Night ||
            Lane<0 || MintSeconds<=0 || BasicSeconds<=MintSeconds+1.f || !H.kills || !G.kills)
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GARDENNET PASS slot=%d seed=%u checks=%d maxBytes=%d day=%d mint=%.3f basic=%.3f lane=%d kind=%d damage=%d crop=%d"),
            Slot,Seed,Samples,MaxBytes,W.day,MintSeconds,BasicSeconds,Lane,Kind,Lost,W.crop);
        ExitIn=Slot==0 ? 3.f : 1.f;
        return;
    }
    const auto& Me=W.players[Slot];
    if(Age<.27f) return;
    if(Next==ECheck::Fight)
    {
        if(W.phase!=Phase::Night)
        {
            PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
            if(W.day!=2 || LastNight>1.3f || W.crop || W.grubs || !W.ripe || W.wood!=8 ||
               !H.kills || !G.kills || H.hp!=100 || G.hp!=100)
            {
                Fail(W,TEXT("dawn-reset"));
                return;
            }
            Mark(W,TEXT("DAWN"));
            return;
        }
        if(W.nightLeft>LastNight+.01f) { Fail(W,TEXT("night-clock")); return; }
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

    const auto Walk=[&](const TCHAR* Event,float X,float Y,float SideX,float SideY,bool bBed)
    {
        const auto Difference=[&](int32 I)
        {
            const float Side=I ? 1.f:-1.f;
            return FVector2f(X+Side*SideX-W.players[I].x,Y+Side*SideY-W.players[I].y);
        };
        const auto D=Difference(Slot);
        const float M=D.Size();
        const bool bStop=M<.19f;
        PC.ServerControls(bStop ? 0.f:D.X/M,bStop ? 0.f:D.Y/M,0,0,false,false,PC.TriggerSequence,
            M<1.3f && !bStop ? 2:0);
        const bool bPrompt=bBed ? W.atBed(0) && W.atBed(1) && BothPrompt(W,"Harvest Sunreed") :
            BothPrompt(W,"Build barricade");
        if(!bStop || Difference(1-Slot).Size()>.27f || !bPrompt) Settled=-1.f;
        else if(Settled<0) Settled=W.clock;
        else if(W.clock-Settled>.18f) Mark(W,Event);
    };
    const auto Use=[&](int32 Who)
    {
        if(!bSent && Slot==Who)
        {
            PC.ServerAction(uint8(Act::Use));
            bSent=true;
        }
    };
    const auto Plant=[&](int32 Who,int32 Row)
    {
        const auto& P=W.players[Who];
        if(Slot==Who)
        {
            const FRotator Aim=FVector(Bed::signX(Row)-P.x,Bed::Y-P.y,.85f-P.eyeZ()).Rotation();
            PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),false,false,PC.TriggerSequence,0);
        }
        // Don't race a reliable Use ahead of the unreliable look packet.
        // Both roles wait for the replicated aim and ordinary row prompt.
        if(!W.atBed(Who) || Bed::row(P.x,P.y,P.yaw)!=Row ||
            W.hud(Who).prompt!=Bed::prompt(W.crop,Row)) return;
        if(Settled<0) Settled=W.clock;
        else if(W.clock-Settled>.16f) Use(Who);
    };
    switch(Next)
    {
        case ECheck::Plot:
        case ECheck::Return:
            Walk(Next==ECheck::Plot ? TEXT("PLOT"):TEXT("RETURN"),Bed::X,Bed::Y-1.9f,.32f,0,true);
            break;
        case ECheck::Harvest:
        case ECheck::Reap:
            Use(W.day-1);
            if(!W.ripe && !W.grubs && !W.crop && BothPrompt(W,"Turn the soil"))
                Mark(W,W.day==1 ? TEXT("HARVEST"):TEXT("REAP"));
            break;
        case ECheck::Grubs:
        case ECheck::Till:
            Use(2-W.day);
            if(W.grubs && !W.crop && BothTold(W))
                Mark(W,W.day==1 ? TEXT("GRUBS"):TEXT("TILL"));
            break;
        case ECheck::Rush:
        case ECheck::Guard:
            Plant(W.day-1,Bed::Rush);
            if(W.crop==Bed::Rush && BothTold(W))
                Mark(W,W.day==1 ? TEXT("RUSH"):TEXT("GUARD"));
            break;
        case ECheck::Repeat:
            // Repeating the same stake refreshes only the requesting
            // keeper's confirmation. It cannot add resources or stack.
            Plant(1,Bed::Rush);
            if(W.crop==Bed::Rush && G.noticeTime>H.noticeTime+.25f && BothTold(W) &&
               BothPrompt(W,"Binding rush planted")) Mark(W,TEXT("REPEAT"));
            break;
        case ECheck::Mint:
            Plant(1,Bed::Mint);
            if(W.crop==Bed::Mint && BothTold(W) &&
               W.hud(0).prompt==Bed::prompt(Bed::Mint,Bed::Rush) &&
               W.hud(1).prompt==Bed::prompt(Bed::Mint,Bed::Mint)) Mark(W,TEXT("MINT"));
            break;
        case ECheck::Dusk:
        case ECheck::Second:
            if(!bSent && W.phase==Phase::Day)
            {
                PC.ServerAction(uint8(Act::Ready));
                bSent=true;
            }
            if(W.phase==Phase::Night && !H.ready && !G.ready && H.magic.energy==100 && G.magic.energy==100)
            {
                LastNight=W.nightLeft;
                Mark(W,W.day==1 ? TEXT("DUSK"):TEXT("SECOND"));
            }
            break;
        case ECheck::Spend:
        case ECheck::SpendAgain:
            // The same ward spends 30 on both nights. Wait to shoot until
            // the measurement ends so no kill rewards can alter either rate.
            if(!bSent)
            {
                PC.ServerCast(0,0);
                bSent=true;
            }
            if(H.casts==W.day && G.casts==W.day && H.magic.ward>2.f && G.magic.ward>2.f &&
               H.magic.energy==70 && G.magic.energy==70)
                Mark(W,W.day==1 ? TEXT("SPEND"):TEXT("CONTROL"));
            break;
        case ECheck::Light:
        case ECheck::Baseline:
            if(H.magic.energy>=80 && G.magic.energy>=80)
            {
                const float Expected=W.day==1 ? 10.f/3.f:5.f;
                if(H.magic.energy!=80 || G.magic.energy!=80 || FMath::Abs(Age-Expected)>.32f)
                {
                    Fail(W,TEXT("regeneration"));
                    return;
                }
                if(W.day==1) MintSeconds=Age; else BasicSeconds=Age;
                Mark(W,W.day==1 ? TEXT("LIGHT"):TEXT("BASELINE"));
            }
            break;
        case ECheck::Divide:
            Walk(TEXT("DIVIDE"),8.43f,0,0,6.f,false);
            break;
        case ECheck::Outer:
            Use(Slot);
            if(W.gates[0]==60 && W.gates[2]==60 && !W.gates[1] && W.wood==8) Mark(W,TEXT("OUTER"));
            break;
        case ECheck::Centre:
            Walk(TEXT("CENTRE"),8.43f,0,0,.42f,false);
            break;
        case ECheck::Build:
            Use(1);
            if(W.gates[0]==60 && W.gates[1]==60 && W.gates[2]==60 && W.wood==6) Mark(W,TEXT("BUILD"));
            break;
        case ECheck::Hit:
            // No bait, talents, village bargain or ward. Verify the
            // attacker's actual lane, species and recovery on both peers.
            for(const auto& E:W.enemies)
            {
                if(!E.alive || !E.engaged || E.attack<.72f || E.kind>1 || E.x<10.8f || E.x>11.2f) continue;
                const int32 Expected=E.kind==0 ? 9:14;
                if(W.gates[E.lane]!=60-Expected) continue;
                Lane=E.lane;
                Kind=E.kind;
                Lost=Expected;
                Mark(W,TEXT("HIT"));
                return;
            }
            for(int32 HP:W.gates)
                if(HP!=60 && HP!=51 && HP!=46) { Fail(W,TEXT("unmitigated-hit")); return; }
            break;
        default: Fail(W,TEXT("stage")); break;
    }
}
#endif
