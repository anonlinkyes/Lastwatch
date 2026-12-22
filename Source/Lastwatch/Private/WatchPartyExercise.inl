// Included only by the development network probe. Every process controls a
// single local player. The only synchronization between peers is the actual
// replicated world. No fixture writes into a controller, slot or simulation.
struct FWatchPartyExercise
{
    int32 Slot=-1, Target=0, Stage=0, Samples=0, MaxBytes=0;
    int32 Lag=0, Loss=0, SupportsEmulation=0;
    uint32 Seed=0;
    double Started=0;
    float NextSample=0, Stable=0, Deadline=260.f;
    bool bReturn=false, bVacant=false, bFresh=false;

    int32 Fail(const TCHAR* Reason,const Watch::Match& World) const
    {
        const auto& P=World.players[FMath::Clamp(Slot,0,Watch::PlayerCount-1)];
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH STRESS FAIL reason=%s slot=%d stage=%d roster=%d x=%.2f y=%.2f shots=%d ammo=%d wood=%d checks=%d"),
               Reason,Slot,Stage,World.count(),P.x,P.y,P.shots,P.ammo,World.wood,Samples);
        return -1;
    }

    static float Lane(int32 I) { return ((I+1)/2)*(I%2 ? 1.1f : -1.1f); }
    // A unique look vector per participant and checkpoint. One redirected
    // unreliable control packet cannot masquerade as another peer's input.
    static float Bearing(int32 I,int32 Check) { return 9.f+I*13.f+Check*2.f; }
    static bool Aimed(const Watch::Player& P,int32 I,int32 Check)
    {
        return FMath::Abs(P.yaw-Bearing(I,Check))<.06f && FMath::Abs(P.pitch-(I+1))<.06f;
    }
    static bool PersonalBlank(const Watch::Player& P)
    {
        return P.charges==0 && P.talked==0 && P.memories==0 && P.letters==0 &&
               P.slate.upgrades==0 && P.slate.visited==0 && P.slate.rumors==0;
    }
    static bool Fresh(const Watch::Player& P)
    {
        return P.active && P.shots==0 && P.ammo==P.capacity() && P.weapon==0 && !P.ready &&
            P.reload==0 && PersonalBlank(P) && FMath::Abs(P.x-1.7f)<.02f &&
            FMath::Abs(P.y-Lane(1))<.02f && FMath::Abs(P.yaw)<.02f;
    }

    bool Roster(const Watch::Match& World,int32 Check) const
    {
        if (World.ripe || World.wood!=6) return false;
        for (int32 I=0; I<Target; ++I)
        {
            // The vacant slot and the newly arrived listener cannot signal
            // prior checkpoints. All surviving slots must preserve their work.
            if (Check==2 && I==1) continue;
            const auto& P=World.players[I];
            const int32 Shots=Check==3 ? 2 : 1;
            if (!P.active || P.hp!=100 || P.shots!=Shots || P.ammo!=P.capacity()-Shots ||
                P.ready || P.weapon!=0 || P.reload>0) return false;
            if (!Aimed(P,I,Check) && !(Check==0 && Aimed(P,I,1))) return false;
            if (I==1 && Check<2)
            {
                if (P.talked!=1 || P.charges!=4 || P.slate.upgrades!=5 || !P.slate.visited) return false;
            }
            else if (!PersonalBlank(P) || P.x<2.08f || FMath::Abs(P.y-Lane(I))>.04f) return false;
        }
        return true;
    }

    bool Snapshot(const Watch::Match& World)
    {
        if (World.clock<NextSample) return true;
        NextSample=World.clock+.085f;
        const auto Buffer=Watch::encode(World);
        const int32 Size=int32(Buffer.size());
        Watch::Match Clone;
        if (!Size || Size>Watch::Packet::MaxBytes || !Watch::decode(Buffer.data(),Size,Clone) ||
            Clone.seed!=Seed || Clone.count()!=World.count() || !Clone.players[Slot].active ||
            Watch::encode(Clone)!=Buffer) return false;
        ++Samples;
        MaxBytes=FMath::Max(MaxBytes,Size);
        return true;
    }

    template<class MoveFn,class ActionFn>
    int32 Run(AWatchController& PC,const Watch::Match& World,int32 Count,float Dt,MoveFn Move,ActionFn Act)
    {
        const int32 Local=PC.GetSlot();
        UWatchParty* Party=PC.GetGameInstance<UWatchParty>();
        if (!Party || !Party->IsTestingRoom() || Count<2 || Count>Watch::PlayerCount)
            return Fail(TEXT("room"),World);
        // The client also has an initial standalone world before ClientTravel.
        if (PC.GetNetMode()==NM_Standalone) return 0;
        if (Slot<0)
        {
            if (!World.seed || Party->Page!=EWatchPage::Play) return 0;
            Started=FPlatformTime::Seconds();
            Target=Count; Slot=Local; Seed=World.seed;
            const TCHAR* Args=FCommandLine::Get();
            bReturn=FParse::Param(Args,TEXT("WatchStressReturn"));
            FParse::Value(Args,TEXT("WatchStressTimeout="),Deadline);
            Deadline=FMath::Clamp(Deadline,30.f,900.f);
            if (Slot<0 || Slot>=Target || (Slot==0)!=(PC.GetNetMode()==NM_ListenServer) ||
                (bReturn && Slot!=1)) return Fail(TEXT("assignment"),World);
            UNetDriver* Driver=PC.GetWorld()->GetNetDriver();
            if (!Driver) return Fail(TEXT("driver"),World);
#if DO_ENABLE_NET_TEST
            SupportsEmulation=1;
            Lag=Driver->PacketSimulationSettings.PktLag;
            Loss=Driver->PacketSimulationSettings.PktLoss;
#endif
            Stage=bReturn ? 6 : 0;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS JOIN slot=%d returning=%d target=%d seed=%u emulation=%d lag=%d loss=%d"),
                Slot,int32(bReturn),Target,Seed,SupportsEmulation,Lag,Loss);
        }
        if (FPlatformTime::Seconds()-Started>Deadline) return Fail(TEXT("timeout"),World);
        if (Local!=Slot || World.seed!=Seed || World.day!=1 || World.phase!=Watch::Phase::Day ||
            World.count()>Target || !World.players[Slot].active) return Fail(TEXT("world"),World);
        if (!PC.IsLocalController() || !PC.GetLocalPlayer() || !PC.GetPawn() ||
            Party->Page!=EWatchPage::Play || PC.bShowMouseCursor) return Fail(TEXT("owner-ui"),World);
        if (!Snapshot(World)) return Fail(TEXT("packet"),World);
        const auto& P=World.players[Slot];
        const auto& Visitor=World.players[1];
        const bool bVisitor=Slot==1;
        auto Aim=[&](int32 Check,int32 Shots)
        {
            Move(0.f,0.f,Bearing(Slot,Check),float(Slot+1),Shots);
        };
        auto Across=[&](float Min,float Max,int32 Shots)
        {
            const float Side=P.y<Min ? 1.f : P.y>Max ? -1.f : 0.f;
            Move(0.f,Side,0.f,0.f,Shots);
            return Side==0;
        };

        switch (Stage)
        {
        case 0:
            if (bVisitor)
            {
                if (Across(2.95f,4.95f,0)) { Act(Watch::Action::Use); Stage=1; }
            }
            else if (P.x<2.1f) Move(1.f,0.f,0.f,0.f,0);
            else Stage=4;
            break;
        case 1:
            Move(0.f,0.f,0.f,0.f,0);
            if (!World.ripe && World.wood==6) Stage=2;
            break;
        case 2:
            if (Across(-4.95f,-2.95f,0)) { Act(Watch::Action::Use); Stage=3; }
            break;
        case 3:
            if (!P.talked || P.charges!=8) { Move(0.f,0.f,0.f,0.f,0); break; }
            if (Across(-.88f,.88f,0))
            {
                Act(Watch::Action::MakeSlate);
                Act(Watch::Action::MakeChart);
                Stage=4;
            }
            break;
        case 4:
            // Keep repeating the same trigger number through packet loss.
            Aim(0,1);
            if (World.count()==Target && Roster(World,0))
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS FULL slot=%d roster=%d chart=%d wood=%d"),
                    Slot,Target,Visitor.slate.upgrades,World.wood);
                Stage=5;
            }
            break;
        case 5:
            Aim(1,1);
            if (bVisitor)
            {
                if (!Roster(World,1)) break;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS LEAVE slot=1 roster=%d shots=1 chart=5"),Target);
                return 2;
            }
            if (World.count()==Target-1 && !Visitor.active)
            {
                if (World.wood!=6 || World.ripe || P.shots!=1 || !Aimed(P,Slot,1))
                    return Fail(TEXT("survivor"),World);
                bVacant=true;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS VACANT slot=%d roster=%d wood=%d"),Slot,World.count(),World.wood);
                Stage=6;
            }
            break;
        case 6:
            if (bReturn)
            {
                // Leave the new controller untouched for at least two input
                // lease periods. Stale aim, movement, inventory and trigger
                // state are all visible before the next deliberate input.
                if (!Fresh(P) || World.wood!=6 || World.ripe) return Fail(TEXT("dirty-rejoin"),World);
                Stable+=Dt;
                if (Stable<.7f || World.count()!=Target || !Roster(World,2)) break;
                Stable=0; bFresh=true; Stage=7;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS CLEAN slot=1 ammo=%d charges=%d chart=%d"),P.ammo,P.charges,P.slate.upgrades);
            }
            else if (World.count()==Target && Visitor.active)
            {
                if (!bFresh && !Fresh(Visitor)) return Fail(TEXT("stale-visitor"),World);
                bFresh=true;
                Aim(2,1);
                if ((Visitor.shots==1 && Aimed(Visitor,1,2)) ||
                    (Visitor.shots==2 && Aimed(Visitor,1,3))) Stage=8;
            }
            break;
        case 7:
            if (P.x<2.1f) Move(1.f,0.f,0.f,0.f,0);
            else
            {
                Aim(2,1);
                if (P.shots==1 && Aimed(P,Slot,2) && P.cooldown<=0) Stage=8;
            }
            break;
        case 8:
            Aim(3,2);
            if (!Roster(World,3)) { Stable=0; break; }
            Stable+=Dt;
            if (Stable<.8f || Samples<6) break;
            if (!bFresh || (!bReturn && !bVacant)) return Fail(TEXT("coverage"),World);
            int32 Positions=0;
            for (int32 I=0; I<Target; ++I)
                Positions+=(I+1)*FMath::RoundToInt(World.players[I].x*256.f);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRESS PASS slot=%d seed=%u roster=%d shots=%d wood=%d positions=%d checks=%d maxBytes=%d returning=%d ui=1"),
                Slot,Seed,Target,2*Target,World.wood,Positions,Samples,MaxBytes,int32(bReturn));
            return 1;
        }
        return 0;
    }
};
