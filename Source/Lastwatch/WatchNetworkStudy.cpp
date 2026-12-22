#include "WatchController.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchGame.h"
#include "WatchPacket.h"
#include "WatchParty.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Private/WatchPartyExercise.inl"
#include "Private/WatchAdventureExercise.inl"

// Both processes drive only their own controller. Progress is gated on
// replicated outcomes, never on a shared test clock or a direct simulation edit.
struct FWatchDawnProbe
{
    FWatchPartyExercise Stress;
    FWatchAdventureExercise Adventure;
    int32 Stage=0, Samples=0, MaxBytes=0;
    float NextSample=0.f, Age=0.f, LastCast=-1.f, FirstNight=-1.f;
    uint32 Seed=0;
    bool Harvest=false, Scout=false, Fit=false, Stowed=false, Reload=false, Restored=false;
    bool Chart=false, Ward=false, CastHit=false, Ice=false, Kill=false, ActiveEnemy=false;

    bool Observe(const Watch::Match& Match)
    {
        const auto& Peer=Match.players[1];
        Harvest |= !Match.ripe && Match.wood==6;
        Scout |= Match.fox.owner==1 && Match.fox.scout==1 && Peer.talked==1;
        Fit |= Peer.weapon==3 && Peer.parts()==10 && Peer.charges==6;
        Stowed |= Peer.weapon==12 && Peer.alternate && Peer.other==3 && Peer.otherAmmo==10 && Peer.otherParts==10;
        Reload |= Peer.weapon==3 && Peer.ammo==10 && Peer.reload>0 && !Peer.alternate;
        Restored |= Reload && Peer.weapon==0 && Peer.parts()==7 && Watch::Arsenal::has(Peer.owned,3);
        Chart |= Peer.slate.upgrades==5 && Peer.slate.visited!=0 && Peer.charges==2 && Match.players[0].slate.upgrades==0;
        Ward |= Peer.casts>=1 && Peer.magic.ward>0 && Peer.magic.energy<100;
        CastHit |= Peer.casts>=2 && Peer.lastSpell==1 && Peer.castHit;
        Ice |= Peer.lastRound==2 && Peer.shots>=2;
        Kill |= Peer.kills>0;
        if (Match.phase==Watch::Phase::Night)
        {
            if (FirstNight<0.f) FirstNight=Match.nightLeft;
            ActiveEnemy |= Match.remaining()>0;
        }

        if (Match.seed==0 || Match.seed!=Seed || !Peer.slate.valid() || !Peer.magic.valid()) return false;
        if (Match.clock<NextSample) return true;
        NextSample=Match.clock+.2f;
        const auto Wire=Watch::encode(Match);
        Watch::Match Copy;
        const int32 Size=int32(Wire.size());
        if (Size<=0 || Size>Watch::Packet::MaxBytes || !Watch::decode(Wire.data(),Size,Copy) ||
            Copy.count()!=2 || Copy.seed!=Seed || Copy.phase!=Match.phase || Copy.day!=Match.day ||
            Copy.players[1].weapon!=Peer.weapon || Copy.players[1].casts!=Peer.casts ||
            Copy.players[1].ammo!=Peer.ammo || Copy.players[1].shots!=Peer.shots ||
            Copy.players[1].kills!=Peer.kills || Copy.players[1].slate.visited!=Peer.slate.visited ||
            Watch::encode(Copy)!=Wire) return false;
        // Alter a local copy only. Never inject a bad package onto the wire.
        Copy.day=3;
        if (Watch::decode(Wire.data(),Size-1,Copy) || Copy.day!=3) return false;
        MaxBytes=FMath::Max(MaxBytes,Size);
        ++Samples;
        return true;
    }

    bool Ready() const { return Harvest && Scout && Fit && Stowed && Reload && Restored && Chart && Ward; }

    bool Won(const Watch::Match& State) const
    {
        const auto& Peer=State.players[1];
        return Ready() && FirstNight>=39.f && ActiveEnemy && CastHit && Ice && Kill &&
               Peer.shots>1 && State.ripe && State.wood==8 && State.core>0 && State.remaining()==0 &&
               State.fox.owner==1 && State.fox.points==1 && Peer.slate.upgrades==5 &&
               Peer.weapon==0 && Peer.parts()==7 && Peer.ammo==Peer.capacity() && Samples>=100;
    }
};

// The headless test drives the same owner RPCs as human players. The host and
// the client must independently observe a kill by the remote slot to pass.
struct FWatchNetMotion
{
    double LastX=0, PeakStep=0, PeakLead=0;
    int32 Samples=0, Holds=0, Reversals=0;
};

void AWatchController::NetworkProbe(const Watch::Match& Match, float DeltaTime)
{
    if (ProbeShutdown >= 0.f)
    {
        ProbeShutdown -= DeltaTime;
        if (ProbeShutdown <= 0.f)
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH NETWORK EXIT slot=%d players=%d"),Slot,Match.count());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("WatchAdventureNet")))
    {
        if (!DawnProbe) DawnProbe=MakeShared<FWatchDawnProbe>();
        const int32 Result=DawnProbe->Adventure.Run(*this,Match,
            [this](float Ahead,float Across,float Yaw,float Pitch,bool bAds,bool bTrigger)
            {
                LookYaw=Yaw;
                LookPitch=Pitch;
                ServerControls(Ahead,Across,Yaw,Pitch,bAds,bTrigger,TriggerSequence,0);
            },
            [this](Watch::Action Command){ ServerAction(uint8(Command)); });
        if (Result<0) ProbeShutdown=0.f;
        else if (Result==1) ProbeShutdown=HasAuthority() ? 4.f : 1.7f;
        return;
    }
    int32 StressSize=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("WatchPartyStress="),StressSize))
    {
        if (!DawnProbe) DawnProbe=MakeShared<FWatchDawnProbe>();
        const int32 State=DawnProbe->Stress.Run(*this,Match,StressSize,DeltaTime,
            [this](float Forward,float Across,float Yaw,float Pitch,int32 Trigger)
            {
                TriggerSequence=uint8(Trigger);
                LookYaw=Yaw;
                LookPitch=Pitch;
                ServerControls(Forward,Across,Yaw,Pitch,false,false,TriggerSequence,0);
            },
            [this](Watch::Action Command){ ServerAction(uint8(Command)); });
        if (State<0) ProbeShutdown=0.f;
        else if (State==2) ProbeShutdown=.35f;
        else if (State==1) ProbeShutdown=HasAuthority() ? 4.f : 1.7f;
        return;
    }
    if (Match.count() != 2 || Slot < 0 || Slot > 1) return;
    const auto& Local = Match.players[Slot];
    if(FParse::Param(FCommandLine::Get(),TEXT("WatchNetMotion")))
    {
        // Same straight stretch on each side of the connection. Sample
        // the rendered pawn, not just the newest replicated coordinates.
        if(TerrainFade()>0.f || !GetPawn()) return;
        if(!NetMotion) NetMotion=MakeShared<FWatchNetMotion>();
        auto& Run=*NetMotion;
        const double X=GetPawn()->GetActorLocation().X;
        if(X<800.)
        {
            ServerControls(1,0,0,0,false,false,TriggerSequence,1);
            if(Run.LastX>=300.)
            {
                const double Step=X-Run.LastX;
                ++Run.Samples;
                Run.Holds+=FMath::Abs(Step)<.005;
                Run.Reversals+=Step<-.005;
                Run.PeakLead=FMath::Max(Run.PeakLead,X-100.*Local.x);
                Run.PeakStep=FMath::Max(Run.PeakStep,Step);
            }
            Run.LastX=X;
            return;
        }
        ServerLower(TriggerSequence);
        const bool Good=Run.Samples>5 && !Run.Reversals && Run.PeakLead<.1;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH NET MOTION %s slot=%d samples=%d holds=%d reversals=%d peakStepCm=%.2f leadCm=%.2f"),
            Good ? TEXT("PASS") : TEXT("FAIL"),Slot,Run.Samples,Run.Holds,Run.Reversals,Run.PeakStep,Run.PeakLead);
        ProbeShutdown=HasAuthority() ? 5.f : 2.f;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("WatchSeededNet")))
    {
        // WatchRoomProbe additionally requires an unattended, NoSteam game
        // bound to 127.0.0.1 before this method can be reached.
        if (!DawnProbe)
        {
            DawnProbe=MakeShared<FWatchDawnProbe>();
            DawnProbe->Seed=Match.seed;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DAWN BEGIN slot=%d seed=%u"),Slot,Match.seed);
        }
        FWatchDawnProbe& Test=*DawnProbe;
        const auto& Peer=Match.players[1];
        auto Fail=[&](const TCHAR* Reason)
        {
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH DAWN FAIL slot=%d reason=%s stage=%d seed=%u day=%d phase=%d clock=%.2f x=%.2f y=%.2f gun=%d parts=%d ammo=%d charges=%d casts=%d shots=%d kills=%d steps=%d%d%d%d%d%d%d%d combat=%d%d%d%d"),
                Slot,Reason,Test.Stage,Match.seed,Match.day,int32(Match.phase),Match.clock,Peer.x,Peer.y,
                Peer.weapon,Peer.parts(),Peer.ammo,Peer.charges,Peer.casts,Peer.shots,Peer.kills,
                int32(Test.Harvest),int32(Test.Scout),int32(Test.Fit),int32(Test.Stowed),int32(Test.Reload),
                int32(Test.Restored),int32(Test.Chart),int32(Test.Ward),int32(Test.ActiveEnemy),
                int32(Test.CastHit),int32(Test.Ice),int32(Test.Kill));
            ProbeShutdown=0.f;
            FPlatformMisc::RequestExit(false);
        };
        Test.Age+=DeltaTime;
        if (!Test.Observe(Match)) { Fail(TEXT("snapshot")); return; }
        if (Test.Age>96.f) { Fail(TEXT("timeout")); return; }
        if (Match.phase==Watch::Phase::Lost) { Fail(TEXT("beacon")); return; }
        if (Match.day>=2)
        {
            if (Match.day!=2 || Match.phase!=Watch::Phase::Day || !Test.Won(Match))
            {
                Fail(TEXT("dawn"));
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DAWN PASS slot=%d seed=%u day=%d shots=%d kills=%d casts=%d gun=%d parts=%d chart=%d charges=%d core=%.2f snapshots=%d maxBytes=%d"),
                Slot,Match.seed,Match.day,Peer.shots,Peer.kills,Peer.casts,Peer.weapon,Peer.parts(),
                Peer.slate.upgrades,Peer.charges,Match.core,Test.Samples,Test.MaxBytes);
            ProbeShutdown=HasAuthority() ? 4.f : 1.5f;
            return;
        }

        using Action=Watch::Action;
        auto Act=[this](Action Command) { ServerAction(uint8(Command)); };
        auto Step=[&](const TCHAR* Label)
        {
            ++Test.Stage;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DAWN STEP slot=%d n=%d %s"),Slot,Test.Stage,Label);
        };
        auto Move=[this,&Local](float X,float Y)
        {
            const float DX=X-Local.x,DY=Y-Local.y;
            const float Length=FMath::Sqrt(DX*DX+DY*DY);
            const bool bClose=Length<.48f;
            ServerControls(bClose ? 0.f : DX/Length,bClose ? 0.f : DY/Length,0,0,false,false,TriggerSequence,0);
            return bClose;
        };

        if (Match.phase==Watch::Phase::Day)
        {
            if (Slot==0)
            {
                if (Peer.ready && !bProbeVoted && Test.Ready() && Peer.spell==1 && Peer.round==2)
                {
                    bProbeVoted=true;
                    Step(TEXT("confirmed remote harvest, bond, pistol, swap, reload, rifle, chart and ward"));
                    Act(Action::Ready);
                }
                return;
            }
            switch (Test.Stage)
            {
            case 0:
                if (Move(1.7f,3.61f)) { Act(Action::Use); Step(TEXT("harvest")); }
                break;
            case 1:
                if (Test.Harvest && Move(2.92f,-3.18f))
                {
                    Act(Action::Use);
                    Act(Action::Bond);
                    Act(Action::Scout);
                    Step(TEXT("Mira and Pip"));
                }
                break;
            case 2:
                if (Test.Scout && Peer.charges==8)
                {
                    ServerFit(3,10); // Bellman's Pistol, optic and short barrel
                    Step(TEXT("craft pistol"));
                }
                break;
            case 3:
                if (Test.Fit && Peer.ammo==11)
                {
                    ++TriggerSequence;
                    Step(TEXT("single trigger"));
                }
                break;
            case 4:
                // Repeat the same press sequence until the server acknowledges
                // the shot. A dropped unreliable move cannot lose the action.
                ServerControls(0,0,0,0,true,false,TriggerSequence,0);
                if (Peer.shots==1 && Peer.ammo==10 && Peer.cooldown==0)
                {
                    Act(Action::Swap);
                    Step(TEXT("holster pistol"));
                }
                break;
            case 5:
                if (Test.Stowed && Peer.switching==0)
                {
                    Act(Action::Swap);
                    Step(TEXT("restore magazine"));
                }
                break;
            case 6:
                if (Peer.weapon==3 && Peer.ammo==10 && Peer.switching==0)
                {
                    Act(Action::Reload);
                    Step(TEXT("reload"));
                }
                break;
            case 7:
                if (Test.Reload && Peer.reload==0 && Peer.ammo==11)
                {
                    ServerFit(0,7); // alternate chamber, optic and long barrel
                    Step(TEXT("fit repeater"));
                }
                break;
            case 8:
                if (Test.Restored && Move(1.78f,0))
                {
                    Act(Action::MakeSlate);
                    Act(Action::MakeChart);
                    Act(Action::MakeChart); // no duplicate charge
                    Step(TEXT("build personal chart"));
                }
                break;
            case 9:
                if (Test.Chart)
                {
                    ServerCast(LookYaw,LookPitch);
                    Step(TEXT("spend mana on ward"));
                }
                break;
            case 10:
                if (Test.Ward)
                {
                    Act(Action::NextSpell);
                    Act(Action::Ice);
                    Step(TEXT("select fire spell and frost rounds"));
                }
                break;
            case 11:
                if (Test.Ready() && Peer.spell==1 && Peer.round==2)
                {
                    Act(Action::Ready);
                    Step(TEXT("vote"));
                }
                break;
            }
            return;
        }
        if (Match.phase!=Watch::Phase::Night) return;
        if (Slot==0 && !Test.Kill) return; // leave the first contact to the peer

        const Watch::Enemy* Target=nullptr;
        float Best=1.e8f;
        for (const auto& Foe:Match.enemies)
        {
            if (!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-Local.x)+FMath::Square(Foe.y-Local.y);
            if (D<Best) { Best=D; Target=&Foe; }
        }
        if (!Target || Local.hp<=0 || Match.nightLeft<1.35f)
        {
            ServerControls(0,0,LookYaw,LookPitch,false,false,TriggerSequence,0);
            return;
        }
        const auto& Weak=Watch::Weak[Target->kind];
        const FVector Offset=FRotator(0,Target->yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        const FRotator Aim=(FVector(Target->x-Local.x,Target->y-Local.y,-Local.eyeZ())+Offset).Rotation();
        LookYaw=float(Aim.Yaw);
        LookPitch=float(Aim.Pitch);
        const bool bCasting=Slot==1 && !Test.CastHit;
        // Send the reliable cast first. The previous look vector may still
        // point at empty road while the player snaps to the first opponent.
        if (bCasting && Best<33.f*33.f && Local.magic.cooldown==0 && Local.castLock==0 &&
            Match.clock-Test.LastCast>.48f)
        {
            ServerCast(LookYaw,LookPitch);
            Test.LastCast=Match.clock;
        }
        ServerControls(0,0,LookYaw,LookPitch,true,!bCasting,TriggerSequence,0);
        return;
    }
    if (Match.phase == Watch::Phase::Day && Match.ripe && Slot == 1)
    {
        const float Move = Local.y < 2.6f ? 1.f : (Local.y > 4.6f ? -1.f : 0.f);
        ServerControls(0,Move,0,0,false,false,0,0);
        if (Move == 0.f && !bProbeHarvested)
        {
            bProbeHarvested = true;
            ServerAction(static_cast<uint8>(Watch::Action::Use));
        }
    }
    if (!Match.ripe && Match.phase == Watch::Phase::Day && Slot == 1 && !bProbeBonded)
    {
        const float Forward = Local.x < 2.7f ? 1.f : 0.f;
        const float Left = Local.y > -2.7f ? -1.f : 0.f;
        ServerControls(Forward,Left,0,0,false,false,0,0);
        if (Forward == 0 && Left == 0)
        {
            bProbeBonded = true;
            ServerAction(static_cast<uint8>(Watch::Action::Use));
            ServerAction(static_cast<uint8>(Watch::Action::Bond));
            ServerAction(static_cast<uint8>(Watch::Action::Scout));
        }
    }
    if (!Match.ripe && Match.wood == 6 && Match.fox.owner == 1 && Match.fox.scout == 1 &&
        !bProbeVoted && Match.phase == Watch::Phase::Day)
    {
        bProbeVoted = true;
        ServerAction(static_cast<uint8>(Watch::Action::Ready));
    }
    if (Match.phase != Watch::Phase::Night) return;
    if (Match.players[1].kills > 0 && Match.players[1].shots > 0 && Match.wood == 6 && !Match.ripe &&
        Match.fox.owner == 1 && Match.fox.scout == 1 && Match.players[1].charges == 12)
    {
        UE_LOG(LogTemp, Display, TEXT("LASTWATCH NETWORK PASS slot=%d shots=%d kills=%d Pip=Scout1 charges=12"),
            Slot, Match.players[1].shots, Match.players[1].kills);
        ProbeShutdown = HasAuthority() ? 4.f : 2.f;
        return;
    }
    if (Slot != 1) return;
    for (const auto& Enemy : Match.enemies)
    {
        if (!Enemy.alive) continue;
        const auto& Weak = Watch::Weak[Enemy.kind];
        const FRotator ToTarget = FVector(Enemy.x-Weak.x-Local.x, Enemy.y-Weak.y-Local.y, Weak.z-1.65f).Rotation();
        LookYaw = float(ToTarget.Yaw);
        LookPitch = float(ToTarget.Pitch);
        ServerControls(0,0,LookYaw,LookPitch,true,true,1,0);
        break;
    }
}


#endif
