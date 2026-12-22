#include "WatchArtsNet.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WatchArtsStudyNet
{
    static void Input(AWatchController& PC,const FKey& Key,bool bDown)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    }

    // First classic wave for two players. The undamaged skeletons have 66 HP.
    // The centre one is left alive for a pair of strikes. The left one is
    // untouched until the final arc, so splash has a measurable control.
    static const Watch::Enemy* Skeleton(const Watch::Match& W,int32 Lane,float Health)
    {
        const Watch::Enemy* Closest=nullptr;
        for (const auto& E:W.enemies)
            if (E.alive && E.kind==0 && E.lane==Lane && FMath::Abs(E.hp-Health)<.09f &&
                (!Closest || E.x<Closest->x)) Closest=&E;
        return Closest;
    }

    static float Gap(const Watch::Player& A,const Watch::Player& B)
    {
        return FMath::Sqrt(FMath::Square(A.x-B.x)+FMath::Square(A.y-B.y));
    }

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

bool FWatchArtsNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchArtsNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("NoSteam")) &&
            FParse::Param(Args,TEXT("NoMessaging")) && FParse::Param(Args,TEXT("nullrhi")) &&
            FParse::Param(Args,TEXT("NoSound")) && !FParse::Param(Args,TEXT("WatchSeededNet")) &&
            !FParse::Param(Args,TEXT("WatchNetProbe")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port>=10000 && Port<=29999;
    }();
    return bEnabled;
}

void FWatchArtsNet::Tap(AWatchController& PC,const FKey& Button)
{
    Held=Button;
    WatchArtsStudyNet::Input(PC,Button,true);
    ++Panel;
}

// Exercise the production field menus with actual UPlayerInput button edges.
// Only their Enter handlers may submit ServerFit and ServerChooseArt.
void FWatchArtsNet::Fit(AWatchController& PC,const UWatchParty& Party,bool bRifle)
{
    if (Panel==0 && Party.Page==EWatchPage::Play) { Tap(PC,Party.Keys[EWatchKey::Bench]); return; }
    if (Party.Page!=EWatchPage::Bench || !PC.bShowMouseCursor) return;
    if (Panel>=1 && Panel<=3) { Tap(PC,bRifle ? EKeys::Up : EKeys::Down); return; }
    if (Party.BenchIndex!=(bRifle ? 0 : 3)) return;
    if (Panel==4) Tap(PC,EKeys::L);
    else if (Panel==5) Tap(PC,bRifle ? EKeys::R : EKeys::L);
    else if (Panel==6) Tap(PC,bRifle ? EKeys::C : EKeys::R);
    else if (Panel==7 && Party.Fittings==(bRifle ? 7 : 10))
    {
        Tap(PC,EKeys::Enter);
        ++Benches;
    }
}

void FWatchArtsNet::Bind(AWatchController& PC,const UWatchParty& Party,int32 Spell)
{
    if (Panel==0 && Party.Page==EWatchPage::Play) { Tap(PC,Party.Keys[EWatchKey::Arts]); return; }
    if (Party.Page!=EWatchPage::Arts || !PC.bShowMouseCursor) return;
    const int32 School=Watch::Resonance::spell(Spell).element;
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    if (Panel==1) { Tap(PC,Digits[School]); return; }
    if (Spell==8)
    {
        if (Panel==2 && Party.ChosenArt==8) { Tap(PC,EKeys::Down); return; }
        if (Panel==3 && Party.ChosenArt==9) { Tap(PC,EKeys::Enter); return; }
        if (Panel==4 && Party.ChosenArt==9)
        {
            bRefused=true;
            Tap(PC,EKeys::Up);
            return;
        }
    }
    if (Panel==(Spell==8 ? 5 : 2) && Party.ChosenArt==Spell)
    {
        Tap(PC,EKeys::Enter);
        Books|=1<<School;
    }
}

bool FWatchArtsNet::Snapshot(const Watch::Match& W)
{
    if (W.clock<SampleAt) return true;
    SampleAt=W.clock+.11f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    const bool bDecoded=Size && Size<=Watch::Packet::MaxBytes && Watch::decode(Packet.data(),Size,Copy);
    const auto Again=Watch::encode(Copy);
    if (!bDecoded || Again!=Packet || Copy.count()!=2 || Copy.phase!=W.phase)
    {
        int First=0;
        while(First<Size && First<int(Again.size()) && Again[First]==Packet[First]) ++First;
        UE_LOG(LogTemp,Error,TEXT("ARTS snapshot bytes=%d decoded=%d returned=%d firstDiff=%d"),Size,int(bDecoded),int(Again.size()),First);
        return false;
    }
    for (int32 I=0; I<2; ++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if (!A.active || !B.active || A.weapon!=B.weapon || A.other!=B.other || A.parts()!=B.parts() ||
            A.otherParts!=B.otherParts || A.ammo!=B.ammo || A.otherAmmo!=B.otherAmmo ||
            A.spell!=B.spell || A.lastSpell!=B.lastSpell || A.castHit!=B.castHit || A.casts!=B.casts ||
            A.magic.energy!=B.magic.energy || (A.magic.ward>0)!=(B.magic.ward>0) ||
            A.practice.ready!=B.practice.ready || A.practice.packed()!=B.practice.packed() ||
            FMath::Abs(A.hp-B.hp)>.004f)
        {
            UE_LOG(LogTemp,Error,TEXT("ARTS field mismatch player=%d hp=%.4f/%.4f energy=%d/%d"),I,A.hp,B.hp,A.magic.energy,B.magic.energy);
            return false;
        }
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchArtsNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& P=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH ARTSNET FAIL slot=%d step=%d panel=%d reason=%s time=%.2f host=%.2f,%.2f peer=%.2f,%.2f hp=%.2f gun=%d parts=%d shots=%d spell=%d last=%d casts=%d hit=%d energy=%d ward=%.2f kills=%d marks=%d ready=%d hostCasts=%d hostMarks=%d hostReady=%d hostShots=%d"),
        Slot,int32(Next),Panel,Reason,W.clock,H.x,H.y,P.x,P.y,P.hp,P.weapon,P.parts(),P.shots,
        P.spell,P.lastSpell,P.casts,int32(P.castHit),P.magic.energy,H.magic.ward,P.kills,
        P.practice.packed(),P.practice.ready,H.casts,H.practice.packed(),H.practice.ready,H.shots);
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

bool FWatchArtsNet::Observe(const Watch::Match& W)
{
    using namespace WatchArtsStudyNet;
    const auto& H=W.players[0];
    const auto& P=W.players[1];
    if (W.count()!=2 || !H.active || !P.active || W.seed || W.day!=1 || W.core<=0 ||
        H.hp!=100.f || H.shots>1 || H.kills || H.charges || H.weapon || H.parts() || H.spell ||
        H.owned!=Watch::Arsenal::Starter || H.casts>3 || P.magic.ward>0 || P.shots>3 || P.casts>7 ||
        P.spell==9 || P.hp<=0 || W.clock<Entered || !Snapshot(W)) return false;
    // The original sequence ends at Rebind. Keep its strict pristine-core,
    // exact shot, ward and cast checks until the extended co-op exercise.
    if (Next<=ECheck::Rebind && (W.core!=100.f || H.shots || H.casts>1 || P.shots>1 || P.casts>5))
        return false;
    if (H.ammo!=12-H.shots || H.round || P.round || H.lastRound || P.lastRound) return false;
    // Player one landed blood, fire, ice, arc, ice, ice in that order.
    // This also checks the original ally miss, cooldown refusal and kills.
    const auto& Peer=P.practice;
    const auto& Host=H.practice;
    if (!Peer.valid() || !Host.valid() || Peer.marks[0] ||
        Peer.marks[1]!=int32(P.casts>=3) || Peer.marks[3]!=int32(P.casts>=5) ||
        Peer.marks[4]!=int32(P.casts>=2) ||
        Peer.marks[2]!=int32(P.casts>=4)+int32(P.casts>=6)+int32(P.casts>=7) ||
        Host.packed()!=Host.marks[0] || Host.marks[0]>H.casts ||
        Peer.ready!=(P.casts==7 && P.shots<3 ? 2 : -1) ||
        Host.ready!=(Host.marks[0]==3 && H.shots==0 ? 0 : -1)) return false;
    const bool bDay=W.phase==Watch::Phase::Day;
    if ((Next<ECheck::Dusk && !bDay) || (Next>ECheck::Dusk && W.phase!=Watch::Phase::Night)) return false;
    if (Next>ECheck::Rifle && (P.weapon || P.parts()!=7 || P.other!=12 || P.alternate || P.charges!=6 ||
        P.shots<1 || P.ammo!=13-P.shots || !Watch::Arsenal::has(P.owned,3))) return false;
    const bool bPair=Gap(H,P)<3.f && P.x>H.x+.5f && FMath::Abs(P.y)<.6f;
    if (Next>ECheck::Price && !bPair) return false;
    const auto* Centre=Skeleton(W,1,27.f);
    const auto* Frozen=Skeleton(W,2,32.f);
    const auto* Chained=Skeleton(W,0,35.6f);
    const TCHAR* Name=nullptr;
    float TargetHP=0, Chill=0;
    switch (Next)
    {
    case ECheck::Gift:
        if (P.talked==1 && P.charges==8 && P.owned==Watch::Arsenal::Starter) Name=TEXT("GIFT");
        break;
    case ECheck::Pistol:
        if (P.weapon==3 && P.parts()==10 && P.charges==6 && P.ammo==11 && !P.shots &&
            Watch::Arsenal::has(P.owned,3)) Name=TEXT("PISTOL");
        break;
    case ECheck::Shot:
        if (P.weapon==3 && P.shots==1 && P.ammo==10 && !P.cooldown) Name=TEXT("SHOT");
        break;
    case ECheck::Stow:
        if (P.weapon==12 && P.alternate && !P.switching && P.other==3 && P.otherAmmo==10 &&
            P.otherParts==10 && !P.parts()) Name=TEXT("STOW");
        break;
    case ECheck::Draw:
        if (P.weapon==3 && P.parts()==10 && P.ammo==10 && !P.alternate && !P.switching) Name=TEXT("DRAW");
        break;
    case ECheck::Rifle:
        if (!P.weapon && P.parts()==7 && P.caliber==1 && P.barrel==1 && P.optic==1 &&
            P.ammo==12 && P.other==12) Name=TEXT("RIFLE");
        break;
    case ECheck::Book:
        if (P.spell==8 && !P.casts && P.hp==100.f && P.magic.energy==100) Name=TEXT("BOOK");
        break;
    case ECheck::Price:
        if (bPair && P.casts==1 && P.lastSpell==8 && !P.castHit && P.hp==94.f &&
            P.magic.cooldown>0 && P.magic.energy>=76 && P.magic.energy<=78) Name=TEXT("PRICE");
        break;
    case ECheck::Dusk:
        if (!bDay && W.phase==Watch::Phase::Night && W.remaining()==15 &&
            P.hp==94.f && P.casts==1 && !P.ready && !H.ready) Name=TEXT("DUSK");
        break;
    case ECheck::Mend:
        if (P.casts==2 && P.lastSpell==8 && P.castHit && P.hp==100.f && Centre)
        {
            Name=TEXT("MEND");
            TargetHP=Centre->hp;
        }
        break;
    case ECheck::Fire:
        bRecovery|=P.casts==2 && P.spell==1 && P.lastSpell==8 && P.magic.cooldown>0.f && Centre;
        if (P.casts==3 && P.lastSpell==1 && P.castHit && bRecovery)
        {
            for (const auto& E:W.enemies)
                if (E.alive && E.lane==2 && E.burn>0 && E.source==1 && E.hp<=26.1f)
                {
                    Name=TEXT("FIRE");
                    TargetHP=E.hp;
                }
        }
        break;
    case ECheck::Frost:
        if (P.casts==4 && P.lastSpell==2 && P.castHit && P.kills==1 && Frozen && Frozen->chill>0)
        {
            Name=TEXT("FROST");
            TargetHP=Frozen->hp;
        }
        break;
    case ECheck::Strike:
        if (P.hp==90.f && P.hurt>0 && P.casts==4 && !H.casts && !H.magic.ward && Centre)
            Name=TEXT("STRIKE");
        break;
    case ECheck::Ward:
        if (P.hp==90.f && H.casts==1 && !H.lastSpell && H.magic.ward>0 && Host.marks[0]==0 &&
            H.magic.energy>=70 && H.magic.energy<=72) Name=TEXT("WARD");
        break;
    case ECheck::Guard:
        if (P.hp==85.f && P.hurt>0 && H.magic.ward>0 && P.casts==4 && P.spell==3 &&
            Centre && Skeleton(W,0,66.f) && Host.marks[0]==1) Name=TEXT("GUARD");
        break;
    case ECheck::Arc:
        if (P.casts==5 && P.lastSpell==3 && P.castHit && P.kills==2 && !Centre && Chained)
        {
            Name=TEXT("ARC");
            TargetHP=Chained->hp;
        }
        break;
    case ECheck::Rebind:
        if (!P.spell && P.lastSpell==3 && P.castHit && P.magic.cooldown>0 &&
            P.casts==5 && P.kills==2 && P.hp==85.f && H.casts==1) Name=TEXT("REBIND");
        break;
    case ECheck::IceTwo:
        if (P.casts==6 && P.spell==2 && P.lastSpell==2 && P.castHit && P.kills==3 &&
            !Frozen && Chained && Peer.marks[2]==2 && Host.marks[0]==1) Name=TEXT("NEEDLE");
        break;
    case ECheck::IceReady:
        if (const auto* E=Skeleton(W,0,1.6f); E && E->chill>3 && P.casts==7 &&
            P.lastSpell==2 && P.castHit && P.kills==3 && Peer.ready==2)
        {
            Name=TEXT("DEEP");
            TargetHP=E->hp;
            Chill=E->chill;
        }
        break;
    case ECheck::Miss:
        if (P.shots==2 && !P.impact && Peer.ready==2) Name=TEXT("MISS");
        break;
    case ECheck::FrostProc:
        if (const auto* E=Skeleton(W,2,38.f); E && E->chill>3 && !E->crippled &&
            P.shots==3 && P.impact==2 && Peer.ready==-1)
        {
            Name=TEXT("CHILL");
            TargetHP=E->hp;
            Chill=E->chill;
        }
        break;
    case ECheck::WardAgain:
        if (H.casts==2 && H.magic.ward>0 && Host.marks[0]==1)
        {
            Name=TEXT("SECOND");
            WardHP=P.hp;
        }
        break;
    case ECheck::GuardAgain:
        if (P.hurt>0 && P.hp==WardHP-5 && H.magic.ward>0 && Host.marks[0]==2)
            Name=TEXT("BLOCK");
        break;
    case ECheck::Repeat:
        // Two hits under this one ward must leave the caster on two marks.
        if (P.hurt>0 && P.hp==WardHP-10 && H.casts==2 && H.magic.ward>0 && Host.marks[0]==2)
            Name=TEXT("ONCE");
        break;
    case ECheck::WardLast:
        if (H.casts==3 && H.magic.ward>0 && Host.marks[0]==2)
        {
            Name=TEXT("THIRD");
            WardHP=P.hp;
        }
        break;
    case ECheck::Lamp:
        if (P.hurt>0 && P.hp==WardHP-5 && H.magic.ward>0 && Host.ready==0)
        {
            Name=TEXT("LAMP");
            LightBefore=H.magic.energy;
        }
        break;
    case ECheck::HostProc:
        if (const auto* E=Skeleton(W,1,34.f); E && !E->crippled && H.shots==1 && H.impact==2 &&
            Host.ready==-1 && H.magic.energy>=LightBefore+14 && H.magic.energy<=LightBefore+16)
        {
            Name=TEXT("LIGHT");
            TargetHP=E->hp;
        }
        break;
    case ECheck::Complete: return true;
    }
    if (Name)
    {
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTSNET %s slot=%d age=%.3f hp=%.1f casts=%d bound=%d last=%d hit=%d energy=%d hostCasts=%d ward=%.2f gap=%.2f enemy=%.3f gun=%d parts=%d ammo=%d other=%d stowed=%d stored=%d charges=%d kills=%d shots=%d marks=%d ready=%d hostMarks=%d hostReady=%d hostShots=%d hostEnergy=%d chill=%.3f"),
            Name,Slot,W.clock-StartClock,P.hp,P.casts,P.spell,P.lastSpell,int32(P.castHit),P.magic.energy,
            H.casts,H.magic.ward,Gap(H,P),TargetHP,P.weapon,P.parts(),P.ammo,P.other,P.otherParts,P.otherAmmo,P.charges,P.kills,
            P.shots,Peer.packed(),Peer.ready,Host.packed(),Host.ready,H.shots,H.magic.energy,Chill);
        Next=ECheck(int32(Next)+1);
        Panel=0;
        Entered=W.clock;
        bSent=false;
    }
    return true;
}

void FWatchArtsNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchArtsStudyNet;
    if (!Enabled() || !PC.IsLocalController()) return;
    if (ExitIn>=0.f)
    {
        ExitIn-=FMath::Clamp(DeltaTime,0.f,.25f);
        if (ExitIn<=0.f) FPlatformMisc::RequestExit(false);
        return;
    }
    const UWatchParty* Party=PC.GetGameInstance<UWatchParty>();
    if (!Party || !Party->IsTestingRoom() || PC.GetNetMode()==NM_Standalone) return;
    if (Slot==INDEX_NONE)
    {
        if (!Deadline && PC.GetNetMode()==NM_ListenServer && W.count()==1 && PC.GetSlot()==0)
        {
            Deadline=FPlatformTime::Seconds()+85.;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if (Slot!=(bHost ? 0 : 1) || !LocalPair(PC,bHost) || Party->Online() || W.count()!=2 ||
            W.phase!=Watch::Phase::Day || W.players[1].casts || W.players[1].shots)
        {
            Fail(W,TEXT("entry"));
            return;
        }
        StartClock=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+85.;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTSNET BEGIN slot=%d host=%d peers=2 classic=1 loopback=1"),Slot,int32(bHost));
    }
    if (PC.GetSlot()!=Slot || !PC.GetPawn() || !Observe(W))
    {
        const auto& HostState=W.players[0];
        UE_LOG(LogTemp,Error,TEXT("ARTS invariant roster=%d day=%d phase=%d core=%.2f hosthp=%.2f hostKills=%d hostOwned=%d peerAmmo=%d peerCharges=%d dt=%.4f"),
            W.count(),W.day,int(W.phase),W.core,HostState.hp,HostState.kills,HostState.owned,W.players[1].ammo,W.players[1].charges,W.clock-Entered);
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Elapsed=W.clock-Entered;
    if (FPlatformTime::Seconds()>Deadline || Elapsed>12.f) { Fail(W,TEXT("timeout")); return; }
    if (Held.IsValid())
    {
        WatchArtsStudyNet::Input(PC,Held,false);
        Held=FKey{};
        return;
    }

    const auto& H=W.players[0];
    const auto& P=W.players[1];
    if (Next==ECheck::Complete)
    {
        if (!LocalPair(PC,Slot==0) || Samples<55 || !bRecovery || Party->Page!=EWatchPage::Play ||
            H.shots!=1 || H.practice.ready!=-1 || P.practice.ready!=-1 ||
            H.practice.marks[0]!=3 || P.practice.marks[2]!=3 ||
            (Slot==1 && (Books!=31 || Benches!=2 || !bRefused || !bEarly)))
        {
            Fail(W,TEXT("incomplete"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTSNET PASS slot=%d casts=%d hostCasts=%d shots=%d kills=%d hp=%.1f gun=%d parts=%d books=%d benches=%d locked=%d early=%d recovery=%d checks=%d maxBytes=%d hostShots=%d marks=%d ready=%d hostMarks=%d hostReady=%d"),
            Slot,P.casts,H.casts,P.shots,P.kills,P.hp,P.weapon,P.parts(),Books,Benches,
            int32(bRefused),int32(bEarly),int32(bRecovery),Samples,MaxBytes,
            H.shots,P.practice.packed(),P.practice.ready,H.practice.packed(),H.practice.ready);
        ExitIn=Slot==0 ? 3.f : 1.f;
        return;
    }

    // All changes below enter through standard owner controls or menu input.
    // Repeating the same trigger sequence acknowledges one tap even if an
    // unreliable input packet disappears between the two processes.
    const auto Move=[&](float X,float Y)
    {
        const float DX=X-W.players[Slot].x,DY=Y-W.players[Slot].y;
        const float Distance=FMath::Sqrt(DX*DX+DY*DY);
        const bool bThere=Distance<.27f;
        PC.ServerControls(bThere ? 0.f : DX/Distance,bThere ? 0.f : DY/Distance,0,0,
                          false,false,PC.TriggerSequence,Distance<1.2f && !bThere ? 2 : 0);
        return bThere;
    };
    const auto Act=[&](Watch::Action What)
    {
        if (!bSent) { PC.ServerAction(uint8(What)); bSent=true; }
    };
    const auto CastAt=[&](float X,float Y,float Z)
    {
        const FRotator Aim=FVector(X-P.x,Y-P.y,Z-P.eyeZ()).Rotation();
        PC.ServerCast(float(Aim.Yaw),float(Aim.Pitch));
        bSent=true;
    };
    const auto Shoot=[&](const Watch::Enemy* E)
    {
        const auto& Owner=W.players[Slot];
        const auto Look=E ? FVector(E->x-Owner.x,E->y-Owner.y,.92-Owner.eyeZ()).Rotation() : FRotator(24,0,0);
        if (!bSent) { ++PC.TriggerSequence; bSent=true; }
        PC.ServerControls(0,0,float(Look.Yaw),float(Look.Pitch),false,false,PC.TriggerSequence,0);
    };
    if (Slot==0)
    {
        if (!bPositioned) bPositioned=Move(13.75f,0.f);
        else if (Next==ECheck::Dusk && P.ready) Act(Watch::Action::Ready);
        // Leave the first full-strength hit visible in a number of snapshots.
        // The second strike must hit the other player inside this ward.
        else if (Next==ECheck::Ward && Elapsed>.26f && !bSent)
        {
            PC.ServerCast(0,0);
            bSent=true;
        }
        else if (Next==ECheck::WardAgain && Elapsed>.14f && !H.magic.cooldown && !bSent)
        {
            PC.ServerCast(0,0);
            bSent=true;
        }
        // Time the third ward just after a strike. The client must see
        // both the fresh ward at two marks and the actual absorption at three.
        else if (Next==ECheck::WardLast && !H.magic.cooldown && !H.magic.ward && P.hurt>.23f && !bSent)
        {
            PC.ServerCast(0,0);
            bSent=true;
        }
        else if (Next==ECheck::HostProc && !H.castLock && Elapsed>.32f)
        {
            if (const auto* E=Skeleton(W,1,66.f)) Shoot(E);
        }
        return;
    }

    if (Next==ECheck::Gift)
    {
        if (Move(2.94f,-3.04f)) Act(Watch::Action::Use);
    }
    else if (Next==ECheck::Pistol || Next==ECheck::Rifle) Fit(PC,*Party,Next==ECheck::Rifle);
    else if (Next==ECheck::Shot)
    {
        if (!bSent) { ++PC.TriggerSequence; bSent=true; }
        PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0);
    }
    else if (Next==ECheck::Stow || Next==ECheck::Draw) Act(Watch::Action::Swap);
    else if (Next==ECheck::Book) Bind(PC,*Party,8);
    else if (Next==ECheck::Price)
    {
        // Aim directly at the other player. An ally is not a drain target:
        // Red thread must still cost 6 HP and transfer nothing on this ray.
        if (!bPositioned) bPositioned=Move(15.55f,0.f);
        else if (!bSent && Gap(H,P)<2.8f && P.x>H.x+.5f && P.crouch==0)
            CastAt(H.x,H.y,1.04f);
    }
    // Let the 24-light miss recover naturally before both vote. This
    // leaves enough light for all six damaging casts without any grants.
    else if (Next==ECheck::Dusk && P.magic.energy>=93) Act(Watch::Action::Ready);
    else if (Next==ECheck::Mend)
    {
        const auto* E=Skeleton(W,1,66.f);
        if (!bSent && E && E->x-P.x<21.7f && !P.magic.cooldown) CastAt(E->x,E->y,.98f);
    }
    else if (Next==ECheck::Fire || Next==ECheck::Frost)
    {
        const bool bFire=Next==ECheck::Fire;
        const int32 Art=bFire ? 1 : 2;
        if (P.spell!=Art) { Bind(PC,*Party,Art); return; }
        if (bFire && !bEarly && bRecovery && !P.castLock && P.magic.cooldown>.7f)
        {
            // A new binding must not evade the common cooldown. The two
            // views still require exactly three casts after the real hit.
            PC.ServerCast(0,0);
            bEarly=true;
            return;
        }
        if (bSent || P.magic.cooldown || (!bFire && !P.kills)) return;
        if (const auto* E=Skeleton(W,2,66.f)) CastAt(E->x,E->y,.98f);
    }
    else if (Next==ECheck::Strike && P.spell!=3) Bind(PC,*Party,3);
    else if (Next==ECheck::Arc && !bSent && !P.magic.cooldown)
    {
        const auto* Centre=Skeleton(W,1,27.f);
        const auto* Left=Skeleton(W,0,66.f);
        if (Centre && Left && FMath::Square(Centre->x-Left->x)+FMath::Square(Centre->y-Left->y)<7.5f*7.5f)
            CastAt(Centre->x,Centre->y,.98f);
    }
    else if (Next==ECheck::Rebind) Bind(PC,*Party,0);
    else if (Next==ECheck::IceTwo || Next==ECheck::IceReady)
    {
        if (P.spell!=2) { Bind(PC,*Party,2); return; }
        if (bSent || P.magic.cooldown || P.magic.energy<17) return;
        const auto* E=Next==ECheck::IceTwo ? Skeleton(W,2,32.f) : Skeleton(W,0,35.6f);
        if (E) CastAt(E->x,E->y,.96f);
    }
    else if (Next==ECheck::Miss && !P.castLock) Shoot(nullptr);
    else if (Next==ECheck::FrostProc && Elapsed>.22f && !P.cooldown)
    {
        if (const auto* E=Skeleton(W,2,66.f); E && !E->chill && !E->burn) Shoot(E);
    }
}
#endif
