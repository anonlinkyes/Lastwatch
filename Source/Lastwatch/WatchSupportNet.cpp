#include "WatchSupportNet.h"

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

namespace WatchSupportPair
{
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
            (bHost || Connection->LowLevelGetRemoteAddress(true)==TEXT("127.0.0.1:18886"));
    }

    constexpr uint32 WorldSeed=1048;
    static constexpr bool ExpectedRoom(int32 Owner,bool bHost,int32 Players,uint32 Seed)
    {
        return Owner==(bHost?0:1) && Players==2 && Seed==WorldSeed;
    }
    static_assert(ExpectedRoom(1,false,2,1048) && !ExpectedRoom(0,false,2,1048) &&
        !ExpectedRoom(0,true,3,1048) && !ExpectedRoom(1,false,2,1049));

    static int32 Nearest(const Watch::Match& W,const Watch::Player& Keeper)
    {
        int32 Index=INDEX_NONE;
        float Best=1.e6f;
        for(int32 I=0; I<Watch::EnemyCount; ++I)
        {
            const auto& Foe=W.enemies[I];
            if(!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-Keeper.x)+FMath::Square(Foe.y-Keeper.y);
            if(D<Best) { Best=D; Index=I; }
        }
        return Index;
    }

    static FRotator AimAt(const Watch::Player& Keeper,const Watch::Enemy& Foe,bool bBody)
    {
        const auto& Weak=Watch::Weak[Foe.kind];
        const FVector Offset=bBody ? FVector(0,0,.96) :
            FRotator(0,Foe.yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        return (FVector(Foe.x-Keeper.x,Foe.y-Keeper.y,-Keeper.eyeZ())+Offset).Rotation();
    }
}

bool FWatchSupportNet::Enabled()
{
    static const bool bEnabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString BindAddress;
        int32 Port=0;
        return FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchSupportNet")) &&
            FParse::Param(Args,TEXT("WatchRoomProbe")) && FParse::Param(Args,TEXT("WatchSeededNet")) &&
            FParse::Param(Args,TEXT("NoSteam")) && FParse::Param(Args,TEXT("NoMessaging")) &&
            FParse::Param(Args,TEXT("nullrhi")) && FParse::Param(Args,TEXT("NoSound")) &&
            !FParse::Param(Args,TEXT("WatchSupperNet")) &&
            !FParse::Param(Args,TEXT("WatchAnswerNet")) && !FParse::Param(Args,TEXT("WatchYardNet")) && !FParse::Param(Args,TEXT("WatchGardenNet")) &&
            !FParse::Param(Args,TEXT("WatchArtsNet")) && !FParse::Param(Args,TEXT("WatchNetProbe")) &&
            !FParse::Param(Args,TEXT("WatchCreelNet")) && !FParse::Param(Args,TEXT("WatchPickupNet")) &&
            !FParse::Param(Args,TEXT("WatchHarvestNet")) && !FParse::Param(Args,TEXT("WatchTitle")) &&
            FParse::Value(Args,TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1") &&
            FParse::Value(Args,TEXT("WatchPort="),Port) && Port==18886;
    }();
    return bEnabled;
}

bool FWatchSupportNet::Observe(const Watch::Match& W)
{
    using namespace WatchSupportPair;
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    // No demons appear in these two watches. Every kill here is worth one.
    // Guest accounting is deliberately independent of the hidden server ledger.
    if(!ExpectedRoom(Slot,Slot==0,W.count(),W.seed) || W.clock<Entered || W.core<=0 ||
        W.relics || W.choice || W.wayline || W.day<1 || W.day>3 ||
        (W.phase!=Phase::Day && W.phase!=Phase::Night) ||
        (H.rank-1)*5+H.xp!=H.kills || G.rank!=1 || G.kills || G.xp!=(W.day==1?0:1) ||
        (TaggedShots && G.shots!=TaggedShots)) return false;
    for(int32 I=0; I<2; ++I)
    {
        const auto& P=W.players[I];
        if(!P.active || P.hp<=0 || !P.armed() || P.weapon || P.round || P.casts || P.quest || P.power || P.speed ||
           P.owned!=Watch::Arsenal::Starter || P.practice.packed() || P.practice.ready!=-1) return false;
    }
    if(W.clock<SampleAt) return true;
    SampleAt=W.clock+.20f;
    const auto Packet=Watch::encode(W);
    const int32 Size=int32(Packet.size());
    Watch::Match Copy;
    if(!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Packet.data(),Size,Copy) ||
        Watch::encode(Copy)!=Packet || Copy.count()!=2 || Copy.day!=W.day ||
        Copy.phase!=W.phase || Copy.seed!=W.seed) return false;
    for(int32 I=0; I<2; ++I)
    {
        const auto& A=W.players[I];
        const auto& B=Copy.players[I];
        if(!B.active || A.kills!=B.kills || A.rank!=B.rank || A.xp!=B.xp ||
            A.shots!=B.shots || A.impact!=B.impact || A.casts!=B.casts) return false;
    }
    ++Samples;
    MaxBytes=FMath::Max(MaxBytes,Size);
    return true;
}

void FWatchSupportNet::Fail(const Watch::Match& W,const TCHAR* Reason)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    UE_LOG(LogTemp,Error,TEXT("LASTWATCH SUPPORTNET FAIL slot=%d step=%d reason=%s day=%d left=%.2f foe=%d shots=%d,%d impact=%d,%d kills=%d,%d rank=%d,%d xp=%d,%d"),
        Slot,int32(Next),Reason,W.day,W.nightLeft,Tagged,H.shots,G.shots,H.impact,G.impact,H.kills,G.kills,H.rank,G.rank,H.xp,G.xp);
    ExitIn=0.f;
    FPlatformMisc::RequestExit(false);
}

void FWatchSupportNet::Mark(const Watch::Match& W,const TCHAR* Name)
{
    const auto& H=W.players[0];
    const auto& G=W.players[1];
    const float Wounded=Next==ECheck::Tag ? W.enemies[Tagged].hp : 0.f;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPORTNET %s slot=%d day=%d night=%d age=%.3f left=%.3f voted=%d target=%d wounded=%.2f hitsG=%d shotsG=%d shotsH=%d killsG=%d killsH=%d rankG=%d rankH=%d xpG=%d xpH=%d"),
        Name,Slot,W.day,int32(W.phase==Watch::Phase::Night),W.clock-Started,W.nightLeft,int32(bVoted),
        Tagged,Wounded,int32(G.impact==2),G.shots,H.shots,G.kills,H.kills,G.rank,H.rank,G.xp,H.xp);
    Entered=W.clock;
    SampleAt=-1.f;
    bVoted=false;
    Next=ECheck(uint8(Next)+1);
}

void FWatchSupportNet::Update(AWatchController& PC,const Watch::Match& W,float DeltaTime)
{
    using namespace WatchSupportPair;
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
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPORT STUDY listening for loopback client"));
        }
        if (Deadline>0 && FPlatformTime::Seconds()>Deadline) { Fail(W,TEXT("join-timeout")); return; }
        if (W.count()<2 || Party->Page!=EWatchPage::Play) return;
        Slot=PC.GetSlot();
        const bool bHost=FParse::Param(FCommandLine::Get(),TEXT("WatchRoomHost"));
        if(!ExpectedRoom(Slot,bHost,W.count(),W.seed) || !LocalPair(PC,bHost) || Party->Online() ||
            W.day!=1 || W.phase!=Phase::Day || H.shots || G.shots || H.kills || G.kills || H.xp || G.xp || H.rank!=1 || G.rank!=1)
        {
            Fail(W,TEXT("wrong-room-or-progress"));
            return;
        }
        Started=Entered=W.clock;
        Deadline=FPlatformTime::Seconds()+160.;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPORTNET BEGIN slot=%d host=%d peers=2 seed=%u loopback=1 port=18886"),
            Slot,int32(bHost),W.seed);
    }
    if(PC.GetSlot()!=Slot || !PC.GetPawn() || Party->Page!=EWatchPage::Play ||
        Party->Online() || !LocalPair(PC,Slot==0) || !Observe(W))
    {
        Fail(W,TEXT("roster-or-replication"));
        return;
    }
    const float Age=W.clock-Entered;
    if(FPlatformTime::Seconds()>Deadline || Age>56.f)
    {
        Fail(W,TEXT("stage-timeout")); return;
    }
    const auto Lower=[&](){ PC.ServerControls(0,0,0,0,false,false,PC.TriggerSequence,0); };
    const auto Fire=[&](int32 Index)
    {
        const FRotator Aim=AimAt(H,W.enemies[Index],false);
        PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),true,true,PC.TriggerSequence,0);
    };
    if(W.phase==Phase::Night && Next!=ECheck::FirstVote && Next!=ECheck::SecondVote)
    {
        if(W.nightLeft>LastNight+.01f) { Fail(W,TEXT("watch-clock")); return; }
        LastNight=W.nightLeft;
    }
    switch(Next)
    {
    case ECheck::FirstVote:
    case ECheck::SecondVote:
        if(Age<.75f) break;
        if(!bVoted && W.phase==Phase::Day)
        {
            PC.ServerAction(uint8(Act::Ready));
            bVoted=true;
        }
        if(W.phase==Phase::Night && !H.ready && !G.ready)
        {
            if(!bVoted || W.day!=(Next==ECheck::FirstVote?1:2) || W.nightLeft<W.duration()-1.f)
            {
                Fail(W,TEXT("unexpected-vote")); return;
            }
            LastNight=W.nightLeft;
            Mark(W,W.day==1 ? TEXT("FIRST") : TEXT("SECOND"));
        }
        break;
    case ECheck::Tag:
        if(W.phase!=Phase::Night || Age>18.f || H.shots)
        {
            Fail(W,TEXT("missing-guest-hit")); return;
        }
        if(G.impact==2)
        {
            // At two keepers every fresh night-one enemy starts at 66 HP.
            // Before the listener pulls the trigger exactly one can be hurt.
            for(int32 I=0; I<Watch::EnemyCount; ++I)
            {
                const auto& Foe=W.enemies[I];
                if(!Foe.alive || Foe.hp>=65.75f) continue;
                if(Tagged!=INDEX_NONE || Foe.kind || Foe.hp<=0.f) { Fail(W,TEXT("ambiguous-tag")); return; }
                Tagged=I;
            }
            if(Tagged==INDEX_NONE || !G.shots || (Slot==1 && TapAt!=G.shots-1))
            {
                Fail(W,TEXT("missing-wound")); return;
            }
            TaggedShots=G.shots;
            Mark(W,TEXT("TAG"));
            break;
        }
        if(Slot==1)
        {
            const int32 Index=Nearest(W,G);
            if(Index==INDEX_NONE) break;
            const auto& Foe=W.enemies[Index];
            const FRotator Aim=AimAt(G,Foe,true);
            // A tap is a sequence change. Repeat the same sequence until
            // a snapshot acknowledges the shot. Only a miss may be retried.
            if(!G.cooldown && !G.reload && (TapAt!=G.shots || W.clock>=RetryAt))
            {
                ++PC.TriggerSequence;
                TapAt=G.shots;
                RetryAt=W.clock+1.f;
            }
            PC.ServerControls(0,0,float(Aim.Yaw),float(Aim.Pitch),false,false,PC.TriggerSequence,0);
        }
        break;
    case ECheck::Finish:
        if(W.phase!=Phase::Night || Age>16.f) { Fail(W,TEXT("missing-finish")); return; }
        if(H.kills)
        {
            // A vacant enemy slot can be recycled on this very simulation tick.
            if(H.kills!=1 || !H.shots || H.xp!=1 || (W.enemies[Tagged].alive && W.enemies[Tagged].hp<65.75f))
            {
                Fail(W,TEXT("wrong-finish")); return;
            }
            Lower();
            Mark(W,TEXT("FINISH"));
            break;
        }
        if(!W.enemies[Tagged].alive) { Fail(W,TEXT("lost-target")); return; }
        if(Slot==1)
        {
            // A raised sight is a normal input acknowledging receipt of
            // the tagged target before the listener can fire the finisher.
            PC.ServerControls(0,0,G.yaw,G.pitch,true,false,PC.TriggerSequence,0);
        }
        else if(G.aiming && Age>.35f) Fire(Tagged);
        break;
    case ECheck::Defend:
    case ECheck::Idle:
    {
        const bool bIdle=Next==ECheck::Idle;
        if(W.phase==Phase::Day)
        {
            if(!Slot) Lower();
            if(W.day!=(bIdle?3:2) || LastNight>1.5f || H.kills-DawnKills<3 ||
                W.hud(1).skill.find("1 of 5 XP")==std::string::npos)
            {
                Fail(W,TEXT("dawn-ledger")); return;
            }
            DawnKills=H.kills;
            Mark(W,bIdle ? TEXT("IDLE") : TEXT("DAWN"));
            break;
        }
        if(Slot || Age<.35f) break;
        const int32 Index=Nearest(W,H);
        if(Index==INDEX_NONE || H.hp<=0 || W.nightLeft<.5f) Lower();
        else Fire(Index);
        break;
    }
    case ECheck::Confirm:
        if(Age<.75f) break;
        if(W.day!=3 || W.phase!=Phase::Day || Samples<150 || H.kills!=DawnKills ||
           W.hud(1).skill.find("1 of 5 XP")==std::string::npos)
        {
            Fail(W,TEXT("final-receipt")); return;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH SUPPORTNET PASS slot=%d seed=%u checks=%d maxBytes=%d killsH=%d killsG=%d shotsG=%d xpG=%d"),
            Slot,W.seed,Samples,MaxBytes,H.kills,G.kills,G.shots,G.xp);
        ExitIn=Slot==0 ? 3.f : 1.f;
        break;
    }
}
#endif
