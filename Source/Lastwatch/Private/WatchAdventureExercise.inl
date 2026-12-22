// Included only in the unattended development probe. Each participant controls
// its own keys, movement, aim and actions. State below records observations.
// No test channel, direct Match mutation, fast-forward or inventory fixture.
#include "Wayline.h"

struct FWatchAdventureExercise
{
    using Act = Watch::Action;
    using Page = EWatchPage;
    using Phase = Watch::Phase;
    using Point = Watch::Wild::Point;
    using Field = Watch::FieldSlate;

    enum class Task
    {
        VisitMira, FirstGift, Beacon, Workbench, RepeatStory, Lessons, Route,
        WaitForParty, OpenBook, Chart, Rumors, Journal, Read, CloseBook,
        Well, Ballot, FirstVote, Split, Change, Resolve, Consequence,
        Position, Armory, Learn, Ready, Waiting, Defense,
        Request, Replay, Withdraw, Revote, Embark, Wagon, Unpacked, Early, Blocked, Outbound,
        Light, Confirm, OpenReport, Locate, SelectReport, Report, Return, Homeward, Dusk
    };
    enum class Errand { Walk, Harvest, Recover, Record, Camp };
    struct Stop
    {
        Point Place;
        Errand What;
    };

    int32 Slot=-1, Day=0, Samples=0, MaxBytes=0, Nights=0, Dawns=0, Kinds=0;
    int32 Finds=0, Journals=0, Pages=0, Part=0, Visit=0;
    int32 StartKills[2]{}, StartShots[2]{};
    uint32 Seed=0, Home=0;
    bool bContinue=false, bBell=false, bDiverted=false;
    int32 Fitting=0, OutpostKinds=0, InitialChecks=0, PreviousNotice=0;
    Watch::Player Before[2]{};
    double Started=0, Entered=0;
    float NextSample=0, PreviousClock=-1.f, LastNight=0, UpgradeAfter=0;
    Task Step=Task::VisitMira;
    FKey Held;
    TArray<Stop> Stops;
    bool bInteracted=false, bSplit=false, bConsequence=false, bGift=false;
    bool bSawEnemy=false, bCrafted=false, bRead=false;

    static int32 WoodAtDusk(int32 D) { return D*6; } // 2 start + 4 per crop + 2 per dawn
    static int32 Books(int32 D) { return (1<<D)-1; }
    static int32 Tips(int32 I,int32 D) { return Books(D) | (I==1 && D>1 ? 8 : 0); }
    static int32 Records(int32 I,int32 D) { return I ? 2 : D>1 ? 8 : 0; }
    static int32 FindsFor(int32 I,int32 D) { return Books(D)&(I ? 2 : 5); }
    static int32 FoundSites(const Watch::Player& P) { return (P.slate.sites>>Field::Relic0)&7; }

    void Advance(Task To)
    {
        Step=To;
        Entered=FPlatformTime::Seconds();
    }

    int32 Fail(const TCHAR* Why,const Watch::Match& W,const UWatchParty& Party) const
    {
        const auto& P=W.players[FMath::Clamp(Slot,0,1)];
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH ADVENTURE FAIL reason=%s slot=%d seed=%u day=%d phase=%d step=%d stop=%d page=%d tab=%d entry=%d pos=%.2f,%.2f relics=%d modules=%d records=%d tips=%d charges=%d wood=%d votes=%d,%d choice=%d core=%.1f clock=%.2f"),
            Why,Slot,Seed,W.day,int32(W.phase),int32(Step),Visit,int32(Party.Page),Party.SlatePage,Party.SlateEntry,
            P.x,P.y,W.relics,P.slate.upgrades,P.memories,P.slate.rumors,P.charges,W.wood,
            W.players[0].wellVote,W.players[1].wellVote,W.choice,W.core,W.clock);
        if (bContinue)
        {
            const auto& A=W.players[0];
            const auto& B=W.players[1];
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH continuation slot=%d day=%d home=%u current=%u wayline=%d wagon=%d mask=%d lane=%d ready=%d,%d depart=%d,%d marks=%d guestWeapon=%d parts=%d"),
                Slot,W.worldDay(),W.homeSeed,W.seed,int32(W.wayline),int32(W.wagon),W.relays,W.relayLane,
                int32(A.ready),int32(B.ready),int32(A.depart),int32(B.depart),A.practice.marks[1],B.weapon,B.parts());
        }
        return -1;
    }

    // Send input only to this controller's UPlayerInput. This exercises the
    // actual workbench, journal and well bindings even under the null RHI.
    static void Key(AWatchController& PC,const FKey& Button,bool bDown)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
            bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    }
    void Tap(AWatchController& PC,const FKey& Button)
    {
        Held=Button;
        Key(PC,Held,true);
    }

    bool Snapshot(const Watch::Match& W)
    {
        if (W.clock<PreviousClock || W.count()!=2 || W.seed!=Seed) return false;
        PreviousClock=W.clock;
        if (W.clock<NextSample && !(bContinue && W.phase==Phase::Won)) return true;
        NextSample=W.clock+.18f;
        const auto Wire=Watch::encode(W);
        const int32 Bytes=int32(Wire.size());
        Watch::Match Copy;
        if (!Bytes || Bytes>Watch::Packet::MaxBytes || !Watch::decode(Wire.data(),Bytes,Copy) ||
            Copy.day!=W.day || Copy.phase!=W.phase || Copy.seed!=Seed || Copy.choice!=W.choice ||
            Copy.relics!=W.relics || Copy.epilogue!=W.epilogue || Watch::encode(Copy)!=Wire) return false;
        if (bContinue && (W.wayline!=Copy.wayline || W.worldDay()!=Copy.worldDay() ||
            W.relayLane!=Copy.relayLane || W.relays!=Copy.relays || W.homeSeed!=Copy.homeSeed ||
            W.wagon!=Copy.wagon || W.departures()!=Copy.departures())) return false;
        for (int32 I=0; I<2; ++I)
        {
            const auto& A=W.players[I];
            const auto& B=Copy.players[I];
            if (!A.active || !B.active || A.memories!=B.memories || A.wellVote!=B.wellVote ||
                A.slate.upgrades!=B.slate.upgrades || A.slate.sites!=B.slate.sites ||
                A.slate.rumors!=B.slate.rumors || A.slate.visited!=B.slate.visited ||
                A.kills!=B.kills || A.shots!=B.shots || A.rank!=B.rank) return false;
            if (bContinue && (A.ready!=B.ready || A.depart!=B.depart || A.owned!=B.owned ||
                A.weapon!=B.weapon || A.parts()!=B.parts() || A.spell!=B.spell ||
                A.practice.packed()!=B.practice.packed())) return false;
        }
        ++Samples;
        MaxBytes=FMath::Max(MaxBytes,Bytes);
        return true;
    }

    bool PartyReady(const Watch::Match& W) const
    {
        if (bContinue && W.wayline)
            return W.wagon && W.choice==3 && W.relics==7 && W.relays==Mask(Day) && W.relayLane==Relay(Day) &&
                   W.worldDay()==Day+3 && W.fox.owner==0 && W.fox.guard==2 && W.fox.scout==1;
        if (W.ripe || W.wood!=WoodAtDusk(Day) || W.relics!=Books(Day) ||
            W.fox.owner!=0 || W.fox.guard!=FMath::Min(Day,2) || W.fox.scout!=(Day==3 ? 1 : 0) ||
            W.fox.points!=0 || W.players[0].slate.visited==W.players[1].slate.visited) return false;
        for (int32 I=0; I<2; ++I)
        {
            const auto& P=W.players[I];
            if (P.talked!=Day || P.memories!=Records(I,Day) || P.slate.upgrades!=15 ||
                P.slate.rumors!=Tips(I,Day) || !P.slate.visited ||
                (FoundSites(P)&FindsFor(I,Day))!=FindsFor(I,Day)) return false;
        }
        return true;
    }

    // The fixture knows the seed. Discovery has to happen on foot before Use.
    // The host retrieves the book and hinge. The guest brings the regulator
    // and visits the camp. Both have their own notes and map of the journey.
    void PlanDay(const Watch::Wild::Layout& Map)
    {
        Stops.Reset();
        Visit=0;
        bInteracted=false;
        auto Add=[this](float X,float Y,Errand What=Errand::Walk)
        {
            Stops.Add(Stop{{X,Y},What});
        };
        const Point Relic=Map.relics[Day-1];
        const float Approach=Relic.y-FMath::Sign(Relic.y)*1.25f;
        if (Slot==0)
        {
            if (Day==1)
            {
                Add(5.1f,-1.35f);
                Add(Relic.x,Approach,Errand::Recover);
                Add(5.1f,-1.35f);
            }
            else if (Day==2)
            {
                const auto Radio=Watch::Wild::Stories[3];
                Add(Radio.x-1.16f,Radio.y,Errand::Record);
            }
            else
            {
                Add(5.1f,0);
                Add(Relic.x,0);
                Add(Relic.x,Approach,Errand::Recover);
                Add(Relic.x,0);
                Add(3.f,0);
            }
            if (Day<3) Add(2.72f,3.8f,Errand::Harvest);
        }
        else if (Day==1)
        {
            const auto Office=Watch::Wild::Stories[1];
            Add(Office.x-1.16f,Office.y,Errand::Record);
        }
        else if (Day==2)
        {
            Add(5.1f,0);
            Add(Relic.x,0);
            Add(Relic.x,Approach,Errand::Recover);
            Add(Relic.x,0);
            Add(Map.camp.x,0);
            Add(Map.camp.x,Map.camp.y-FMath::Sign(Map.camp.y)*1.85f,Errand::Camp);
            Add(Map.camp.x,0);
            Add(3.f,0);
        }
        else Add(2.72f,3.8f,Errand::Harvest);
        if (Day==3) Add(2.74f,4.f);
    }

    template<class MoveFn,class ActionFn>
    int32 Defend(const Watch::Match& W,const UWatchParty& Party,MoveFn Move,ActionFn Action)
    {
        const auto& P=W.players[Slot];
        if (Step==Task::Waiting)
        {
            if (W.nightLeft<W.duration()-1.2f || W.nightLeft>W.duration()+.01f ||
                W.players[0].ready || W.players[1].ready || !PartyReady(W))
                return Fail(TEXT("dusk"),W,Party);
            for (int32 I=0; I<2; ++I)
            {
                StartKills[I]=W.players[I].kills;
                StartShots[I]=W.players[I].shots;
            }
            Nights|=1<<(W.worldDay()-1);
            bSawEnemy=bDiverted=false;
            LastNight=W.nightLeft;
            Advance(Task::Defense);
            if (W.wayline)
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE NIGHT slot=%d day=%d seconds=%d mask=%d lane=%d"),
                    Slot,W.worldDay(),FMath::RoundToInt(W.duration()),W.relays,W.relayLane);
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE NIGHT slot=%d day=%d seconds=%d relics=%d wood=%d"),
                    Slot,Day,FMath::RoundToInt(W.duration()),W.relics,W.wood);
            }
        }
        if (Step!=Task::Defense || Party.Page!=Page::Play || W.nightLeft>LastNight+.01f)
            return Fail(TEXT("night"),W,Party);
        LastNight=W.nightLeft;
        const Watch::Enemy* Target=nullptr;
        float Best=1.e8f;
        for (const auto& Foe:W.enemies)
        {
            if (!Foe.alive) continue;
            bSawEnemy=true;
            if (W.wayline) OutpostKinds|=1<<Foe.kind;
            else Kinds|=1<<Foe.kind;
            const float Range=FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y);
            if (Range<Best) { Best=Range; Target=&Foe; }
        }
        // Let the first contact survive a few snapshots. Once either
        // player fires the enemy can legitimately head toward the noise.
        if (W.wayline && (!bDiverted || W.nightLeft>W.duration()-1.45f))
        {
            if (W.spawned>1) return Fail(TEXT("missed-broadcast"),W,Party);
            if (Target && W.spawned==1 && !bDiverted)
            {
                if (Target->lane!=Relay(Day)) return Fail(TEXT("wrong-lane"),W,Party);
                bDiverted=true;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE TRACK slot=%d day=%d lane=%d"),
                    Slot,W.worldDay(),Target->lane);
            }
            Move(0,0,0,0,false,false);
            return 0;
        }
        if (P.hp>0 && P.power+P.speed+1<P.rank && W.clock>=UpgradeAfter)
        {
            Action(P.power<2 || P.speed>=2 ? Act::Power : Act::Speed);
            UpgradeAfter=W.clock+.6f;
        }
        if (!Target || P.hp<=0 || W.nightLeft<.5f)
        {
            Move(0,0,0,0,false,false);
            return 0;
        }
        // Alternate distant contacts so the listen server cannot take every
        // kill before the client sees a target. Both cover breaches and demons.
        const int32 First=W.players[0].kills-StartKills[0]<W.players[1].kills-StartKills[1] ? 0 : 1;
        const bool bShoot=Slot==First || Target->kind==2 || Best<14.f*14.f || W.players[First].hp<=0;
        const auto& Weak=Watch::Weak[Target->kind];
        const FVector Offset=FRotator(0,Target->yaw,0).RotateVector(FVector(Weak.x,Weak.y,Weak.z));
        const FRotator Sight=(FVector(Target->x-P.x,Target->y-P.y,-P.eyeZ())+Offset).Rotation();
        // Earn one real mark before leaving Mercy. Let the host settle the
        // sight onto the first skeleton before spending light. The guest
        // holds fire until the confirmed hit arrives in a snapshot.
        if (bContinue && !W.wayline && Day==1 && !W.players[0].practice.marks[1])
        {
            if (W.nightLeft<23.f) return Fail(TEXT("training"),W,Party);
            Move(0,0,float(Sight.Yaw),float(Sight.Pitch),true,false);
            if (!Slot && Best<31.f*31.f && !P.magic.cooldown && !P.castLock &&
                FMath::Abs(P.yaw-float(Sight.Yaw))<.75f && FMath::Abs(P.pitch-float(Sight.Pitch))<.75f)
                Action(Act::Cast);
            return 0;
        }
        Move(0,0,float(Sight.Yaw),FMath::Clamp(float(Sight.Pitch),-85.f,85.f),true,bShoot);
        return 0;
    }

    int32 Sunrise(const Watch::Match& W,const UWatchParty& Party)
    {
        if (!bSawEnemy || LastNight>1.2f || W.core<=0 || W.remaining() || W.nightLeft>0)
            return Fail(TEXT("short-night"),W,Party);
        for (int32 I=0; I<2; ++I)
        {
            const auto& P=W.players[I];
            if (P.kills<=StartKills[I] || P.shots<=StartShots[I]) return Fail(TEXT("defender"),W,Party);
        }
        Dawns|=1<<(Day-1+(W.wayline ? 3 : 0));
        const auto& A=W.players[0];
        const auto& B=W.players[1];
        if (W.wayline)
        {
            if (!bDiverted || !W.wagon || W.relays!=Mask(Day) || W.choice!=3 || W.relics!=7)
                return Fail(TEXT("line-lost"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE DAWN slot=%d night=%d shotsA=%d shotsB=%d killsA=%d killsB=%d core=%.2f mask=%d"),
                Slot,Day+3,A.shots,B.shots,A.kills,B.kills,W.core,W.relays);
            if (Day<3)
            {
                if (W.phase!=Phase::Day || W.day!=Day+1 || W.epilogue || W.relayLane!=-1)
                    return Fail(TEXT("relay-dawn"),W,Party);
                Day=W.day;
                Advance(Task::Early);
                return 0;
            }
            if (W.phase!=Phase::Won || !W.epilogue || W.worldDay()!=6 || W.relays!=7 ||
                W.canDepart() || W.hud(Slot).notice!=Watch::Wayline::reply(Seed) ||
                Nights!=63 || Dawns!=63 || OutpostKinds!=7 || Samples-InitialChecks<600 ||
                A.depart || B.depart || A.ready || B.ready || A.practice.marks[1]!=1 ||
                B.weapon!=1 || B.parts()!=6 || W.fox.owner!=0 || W.fox.guard!=2 || W.fox.scout!=1)
                return Fail(TEXT("second-victory"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE PASS slot=%d seed=%u day=%d won=1 nights=%d dawns=%d kinds=%d relics=%d choice=%d mask=%d shotsA=%d shotsB=%d killsA=%d killsB=%d rankA=%d rankB=%d core=%.2f checks=%d maxBytes=%d"),
                Slot,Seed,W.worldDay(),Nights,Dawns,OutpostKinds,W.relics,W.choice,W.relays,
                A.shots,B.shots,A.kills,B.kills,A.rank,B.rank,W.core,Samples-InitialChecks,MaxBytes);
            return 1;
        }
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE DAWN slot=%d night=%d shotsA=%d shotsB=%d killsA=%d killsB=%d core=%.2f"),
            Slot,Day,A.shots,B.shots,A.kills,B.kills,W.core);
        if (Day<3)
        {
            if (W.phase!=Phase::Day || W.day!=Day+1 || W.epilogue || !W.ripe ||
                W.wood!=WoodAtDusk(Day)+2 || W.fox.points!=1 || W.choice)
                return Fail(TEXT("dawn-progress"),W,Party);
            Day=W.day;
            bRead=false;
            Advance(Task::VisitMira);
            return 0;
        }
        if (W.phase!=Phase::Won || W.day!=3 || !W.epilogue || W.choice!=3 || W.relics!=7 ||
            !bGift || !bCrafted || !bRead || !bSplit || !bConsequence || Journals!=7 || Pages!=15 ||
            Finds!=FindsFor(Slot,3) || Nights!=7 || Dawns!=7 || Kinds!=7 || Samples<600 ||
            A.power<1 || B.power<1 || A.slate.rumors!=7 || B.slate.rumors!=15 ||
            A.memories!=8 || B.memories!=2 || A.slate.upgrades!=15 || B.slate.upgrades!=15 ||
            W.fox.owner!=0 || W.fox.guard!=2 || W.fox.scout!=1 || A.wellVote || B.wellVote)
            return Fail(TEXT("victory"),W,Party);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE PASS slot=%d seed=%u day=%d won=1 nights=%d dawns=%d kinds=%d modules=15 pages=%d journals=%d finds=%d relics=%d split=1 choice=%d fortified=3 guard=%d scout=%d recordsA=%d recordsB=%d tipsA=%d tipsB=%d shotsA=%d shotsB=%d killsA=%d killsB=%d rankA=%d rankB=%d core=%.2f checks=%d maxBytes=%d"),
            Slot,Seed,Day,Nights,Dawns,Kinds,Pages,Journals,Finds,W.relics,W.choice,W.fox.guard,W.fox.scout,
            A.memories,B.memories,A.slate.rumors,B.slate.rumors,A.shots,B.shots,A.kills,B.kills,
            A.rank,B.rank,W.core,Samples,MaxBytes);
        if (!bContinue) return 1;
        if (W.wayline || !W.canDepart() || W.worldDay()!=3 || A.spell!=1 || A.practice.marks[1]!=1 ||
            B.weapon!=1 || B.parts()!=6 || !Watch::Arsenal::has(B.owned,1) || A.charges<=16)
            return Fail(TEXT("preparation"),W,Party);
        Before[0]=A; Before[1]=B;
        bBell=W.fox.bell;
        Home=Seed;
        bInteracted=false;
        Advance(Task::Request);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE HOME slot=%d seed=%u biome=%d chargesA=%d chargesB=%d marks=%d rifle=%d parts=%d"),
            Slot,Home,int32(Watch::Regions::biome(Home)),A.charges,B.charges,A.practice.marks[1],B.weapon,B.parts());
        return 0;
    }

    // Continuing is opt-in. Neither the authority nor the guest can move
    // the party alone, even if the other player has also voted to replay.
    template<class ActionFn>
    int32 Ballots(const Watch::Match& W,const UWatchParty& Party,ActionFn Action,double Age)
    {
        const auto& A=W.players[0];
        const auto& B=W.players[1];
        if (W.phase!=Phase::Won || W.day!=3 || !W.epilogue || W.wayline || W.seed!=Home ||
            W.choice!=3 || W.relics!=7 || A.depart || B.ready)
            return Fail(TEXT("premature-travel"),W,Party);

        const bool Replay=Step==Task::Replay;
        const int32 Voter=Replay ? 0 : 1;
        if (!bInteracted && Slot==Voter && Age>.45)
        {
            Action(Replay ? Act::Restart : Act::Ready);
            bInteracted=true;
            return 0;
        }
        if (A.ready!=(Step!=Task::Request) || B.depart!=(Step!=Task::Withdraw)) return 0;
        if (Slot==Voter && !bInteracted) return Fail(TEXT("unexpected-ballot"),W,Party);
        const TCHAR* Name=Step==Task::Request ? TEXT("REQUEST") : Replay ? TEXT("CONFLICT") :
                          Step==Task::Withdraw ? TEXT("WITHDRAW") : TEXT("REVOTE");
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE %s slot=%d seed=%u replay=%d depart=%d"),
            Name,Slot,Home,int32(A.ready),int32(B.depart));
        bInteracted=false;
        Advance(Step==Task::Request ? Task::Replay : Replay ? Task::Withdraw :
                Step==Task::Withdraw ? Task::Revote : Task::Embark);
        return 0;
    }

    int32 Arrive(const Watch::Match& W,const UWatchParty& Party)
    {
        if (!W.wayline || W.homeSeed!=Home || W.wagon || W.wood!=2 || W.seed!=Watch::Wayline::nextSeed(Home) ||
            Watch::Regions::biome(Home)==Watch::Regions::biome(W.seed) ||
            W.phase!=Phase::Day || W.day!=1 || W.worldDay()!=4 || W.epilogue ||
            W.hud(Slot).notice!=Watch::Wayline::arrival(W.seed) ||
            W.choice!=3 || W.relics!=7 || W.relays || W.relayLane!=-1 ||
            W.core!=100.f || W.gates[0] || W.gates[1] || W.gates[2] ||
            W.fox.owner!=0 || W.fox.guard!=2 || W.fox.scout!=1 || W.fox.bell!=bBell)
            return Fail(TEXT("outpost"),W,Party);
        for (int32 I=0; I<2; ++I)
        {
            const auto& Old=Before[I];
            const auto& P=W.players[I];
            if (P.ready || P.depart || P.hp!=100 || FMath::Abs(P.x-1.7f)>.03f ||
                FMath::Abs(P.y-1.1f*I)>.03f || P.ammo!=P.capacity() || P.charges!=FMath::Min(16,Old.charges) ||
                P.weapon!=Old.weapon || P.parts()!=Old.parts() || P.other!=Old.other || P.otherParts!=Old.otherParts ||
                P.owned!=Old.owned || P.rank!=Old.rank || P.xp!=Old.xp || P.power!=Old.power || P.speed!=Old.speed ||
                P.spell!=Old.spell || P.practice.packed()!=Old.practice.packed() || P.slate.upgrades!=Old.slate.upgrades ||
                P.kills!=Old.kills || P.memories!=Old.memories || P.letters!=Old.letters || P.link!=Old.link ||
                P.shots || P.casts || P.talked || FoundSites(P) || P.slate.rumors)
                return Fail(TEXT("travel-loadout"),W,Party);
        }
        const auto& A=W.players[0];
        const auto& B=W.players[1];
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE ARRIVE slot=%d from=%u seed=%u biome=%d day=%d choice=%d relics=%d guard=%d scout=%d marks=%d rifle=%d parts=%d chargesA=%d chargesB=%d rankA=%d rankB=%d"),
            Slot,Home,W.seed,int32(Watch::Regions::biome(W.seed)),W.worldDay(),W.choice,W.relics,
            W.fox.guard,W.fox.scout,A.practice.marks[1],B.weapon,B.parts(),A.charges,B.charges,A.rank,B.rank);
        Day=1;
        bInteracted=false;
        Advance(Task::Wagon);
        return 0;
    }

    // Power the windmill first, then the mirror, then the chimes. At the
    // other site a second player tries a separate line before the next dawn.
    static int32 Relay(int32 LocalDay) { return (LocalDay+1)%3; }
    static int32 Mask(int32 LocalDay) { return LocalDay==0 ? 0 : LocalDay==1 ? 4 : LocalDay==2 ? 5 : 7; }

    template<class WalkFn,class ActionFn>
    int32 RelayDay(AWatchController& PC,const Watch::Match& W,const UWatchParty& Party,WalkFn Walk,ActionFn Action,double Age)
    {
        const auto& A=W.players[0];
        const auto& B=W.players[1];
        const int32 Lane=Relay(Day), Operator=Day%2;
        const bool bLight=Slot==Operator;
        const int32 Site=bLight ? Lane : Day==3 ? 2 : 1;
        const auto At=W.map.relics[Site];
        const float X=Site ? At.x : 5.08f;
        const float Y=At.y-1.2f*FMath::Sign(At.y);
        const bool bLit=W.relays==Mask(Day);
        if (W.homeSeed!=Home || W.choice!=3 || W.relics!=7 || W.worldDay()!=Day+3 || A.depart || B.depart ||
            W.mustLight()==bLit || W.fieldMask()!=W.relays || (Step>Task::Unpacked && !W.wagon) ||
            (!bLit && W.relays!=Mask(Day-1)) || W.relayLane!=(bLit ? Lane : -1) ||
            (!bLit && (A.ready || B.ready || Step>Task::Confirm)))
            return Fail(TEXT("relay-progress"),W,Party);
        switch (Step)
        {
        case Task::Wagon:
            // Both examine the same supplies. The well decision adds four
            // shared timber once, even if their requests arrive together.
            if (Walk(Watch::Wild::Well.x+1.8f,Watch::Wild::Well.y) && W.atWell(0) && W.atWell(1))
            {
                Action(Act::Use);
                Advance(Task::Unpacked);
            }
            break;
        case Task::Unpacked:
            if (Age<.8) break;
            if (!W.wagon || W.wood!=6 || W.stores.iron || A.charges!=FMath::Min(16,Before[0].charges) ||
                B.charges!=FMath::Min(16,Before[1].charges)) return Fail(TEXT("wagon-supplies"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE WAGON slot=%d day=%d wood=%d choice=%d"),
                Slot,W.worldDay(),W.wood,W.choice);
            Advance(Task::Early);
            break;
        case Task::Early:
            // Both peers ask for night without lighting anything first.
            if (Age<.30) break;
            if (bLit) return Fail(TEXT("free-relay"),W,Party);
            PreviousNotice=W.players[Slot].notice;
            Action(Act::Ready);
            Advance(Task::Blocked);
            break;
        case Task::Blocked:
            if (Age<.6) break;
            if (bLit || A.ready || B.ready || W.phase!=Phase::Day ||
                PreviousNotice==W.players[Slot].notice || W.hud(Slot).notice.empty())
                return Fail(TEXT("early-dusk"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE BLOCKED slot=%d day=%d mask=%d votes=0"),Slot,W.worldDay(),W.relays);
            Advance(Task::Outbound);
            break;
        case Task::Outbound:
            if (Walk(X,0.f)) Advance(Task::Light);
            break;
        case Task::Light:
            if (!Walk(X,Y)) break;
            if (!bInteracted)
            {
                if (!bLight && !bLit) break;
                const auto& P=W.players[Slot];
                const auto Hud=W.hud(Slot);
                if (Hud.prompt.find(Watch::Wayline::relay(Site))==std::string::npos ||
                    (!bLight && Hud.notice!=Watch::Wayline::broadcast(Seed,Day)))
                    return Fail(TEXT("relay-message"),W,Party);
                if ((bLight && bLit) || !(FoundSites(P)&(1<<Site)) ||
                    Watch::Wild::Detail::distance2({P.x,P.y},At)>2.4f*2.4f ||
                    (bLight && P.slate.signal(P.x,P.y,W.map,W.fieldMask())<.68f))
                    return Fail(TEXT("relay-distance"),W,Party);
                Action(Act::Use);
                bInteracted=true;
                Advance(Task::Confirm);
            }
            break;
        case Task::Confirm:
            if (!bLit || Age<.42) break;
            if (bLight && W.hud(Slot).notice!=Watch::Wayline::broadcast(Seed,Day))
                return Fail(TEXT("relay-story"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE LIGHT slot=%d day=%d actor=%d lane=%d mask=%d used=%d"),
                Slot,W.worldDay(),Operator,Lane,W.relays,Site);
            bInteracted=false;
            Tap(PC,Party.Keys[EWatchKey::Slate]);
            Advance(Task::OpenReport);
            break;
        case Task::OpenReport:
            if (Party.Page==Page::Slate) { Tap(PC,EKeys::Four); Advance(Task::Locate); }
            break;
        case Task::Locate:
            if (Party.Page==Page::Slate && Party.SlatePage==3 && Party.SlateEntry==0)
            {
                Tap(PC,EKeys::Left);
                Advance(Task::SelectReport);
            }
            break;
        case Task::SelectReport:
            if (Party.Page!=Page::Slate || Party.SlatePage!=3 || Party.SlateEntry!=12)
                return Fail(TEXT("outpost-journal"),W,Party);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WAYLINE JOURNAL slot=%d day=%d entry=%d mask=%d"),
                Slot,W.worldDay(),Party.SlateEntry,W.relays);
            Tap(PC,Party.Keys[EWatchKey::Slate]);
            Advance(Task::Report);
            break;
        case Task::Report:
            if (Party.Page==Page::Play) Advance(Task::Return);
            break;
        case Task::Return:
            if (Walk(X,0.f)) Advance(Task::Homeward);
            break;
        case Task::Homeward:
            if (Walk(3.2f,Slot ? -1.45f : 1.45f)) Advance(Task::Dusk);
            break;
        case Task::Dusk:
            if (Slot || B.ready)
            {
                Advance(Task::Waiting);
                Action(Act::Ready);
            }
            break;
        case Task::Waiting: break;
        default: return Fail(TEXT("relay-stage"),W,Party);
        }
        return 0;
    }

    template<class MoveFn,class ActionFn>
    int32 Run(AWatchController& PC,const Watch::Match& W,MoveFn Move,ActionFn Action)
    {
        auto* Party=PC.GetGameInstance<UWatchParty>();
        if (!Party || !Party->IsTestingRoom() || PC.GetNetMode()==NM_Standalone) return 0;
        if (Slot<0)
        {
            if (!W.seed || W.count()!=2 || Party->Page!=Page::Play) return 0;
            Slot=PC.GetSlot();
            Day=W.day;
            Seed=W.seed;
            Started=FPlatformTime::Seconds();
            bContinue=FParse::Param(FCommandLine::Get(),TEXT("ContinueWatch"));
            if (Day!=1 || W.phase!=Phase::Day || W.relics || W.choice ||
                (PC.GetNetMode()==NM_ListenServer ? Slot!=0 : Slot!=1))
                return Fail(TEXT("entry"),W,*Party);
            Advance(Task::VisitMira);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE BEGIN slot=%d seed=%u"),Slot,Seed);
        }
        const double Now=FPlatformTime::Seconds();
        if (Now-Started>(bContinue ? 625.0 : 320.0) || Now-Entered>(Step==Task::Defense ? 80.0 : 30.0))
            return Fail(TEXT("timeout"),W,*Party);
        if (PC.GetSlot()!=Slot || !PC.IsLocalController() || !PC.GetPawn() ||
            !W.players[0].active || !W.players[1].active || W.phase==Phase::Lost)
            return Fail(TEXT("roster-or-loss"),W,*Party);
        if (Seed!=W.seed)
        {
            if (!bContinue || Step!=Task::Embark || !W.wayline || W.seed!=Watch::Wayline::nextSeed(Home))
                return Fail(TEXT("unvoted-seed"),W,*Party);
            Seed=W.seed;
            PreviousClock=-1;
            NextSample=UpgradeAfter=0;
            InitialChecks=Samples;
        }
        if (!Snapshot(W)) return Fail(TEXT("snapshot"),W,*Party);
        if (Held.IsValid())
        {
            Key(PC,Held,false);
            Held=FKey{};
            return 0;
        }
        if (W.phase==Phase::Night) return Defend(W,*Party,Move,Action);
        if (Step==Task::Defense) return Sunrise(W,*Party);
        if (Step>=Task::Request && Step<Task::Embark) return Ballots(W,*Party,Action,Now-Entered);
        if (Step==Task::Embark)
        {
            if (W.wayline) return Arrive(W,*Party);
            if (W.phase!=Phase::Won || !W.players[1].depart || !W.players[0].ready)
                return Fail(TEXT("lost-ballot"),W,*Party);
            if (!Slot && Now-Entered>.55 && !bInteracted)
            {
                bInteracted=true;
                Action(Act::Ready);
            }
            return 0;
        }
        if (Day!=W.day || W.phase!=Phase::Day || W.epilogue)
            return Fail(TEXT("phase"),W,*Party);

        const auto& P=W.players[Slot];
        const auto& Kit=P.slate;
        const bool bSlate=Party->Page==Page::Slate && PC.bShowMouseCursor;
        const bool bPlaying=Party->Page==Page::Play && !PC.bShowMouseCursor;
        const bool bVoting=Party->Page==Page::Well && PC.bShowMouseCursor;
        const bool bBench=Step==Task::Armory && Party->Page==Page::Bench && PC.bShowMouseCursor;
        if (!bSlate && !bPlaying && !bVoting && !bBench) return Fail(TEXT("focus"),W,*Party);
        const auto SlateKey=Party->Keys[EWatchKey::Slate];
        const auto UseKey=Party->Keys[EWatchKey::Use];
        auto Walk=[&](float X,float Y)
        {
            const float DX=X-P.x,DY=Y-P.y;
            const float D=FMath::Sqrt(DX*DX+DY*DY);
            const bool bArrived=D<.27f;
            // Slow on approach using the ordinary aim stance. Both processes
            // steer by their latest observed position and let inertia settle.
            Move(bArrived ? 0.f : DX/D,bArrived ? 0.f : DY/D,0,0,!bArrived && D<1.75f,false);
            return bArrived;
        };
        if (W.wayline) return RelayDay(PC,W,*Party,Walk,Action,Now-Entered);
        auto Train=[&]()
        {
            if (!Slot)
            {
                if (Day==1) Action(Act::Bond);
                Action(Day==3 ? Act::Scout : Act::Guard);
            }
            Advance(Task::Lessons);
        };

        switch (Step)
        {
        case Task::VisitMira:
            if (Walk(2.55f,-2.84f))
            {
                Action(Act::Use);
                Advance(Task::FirstGift);
            }
            break;
        case Task::FirstGift:
            if (P.talked!=Day) break;
            if (Day==1)
            {
                if (P.charges!=8 || Kit.rumors || Kit.upgrades) return Fail(TEXT("gift"),W,*Party);
                bGift=true;
                Advance(Task::Beacon);
            }
            else Train();
            break;
        case Task::Beacon:
            if (Walk(1.78f,-.24f))
            {
                Tap(PC,SlateKey);
                Advance(Task::Workbench);
            }
            break;
        case Task::Workbench:
        {
            if (!bSlate || Party->SlatePage!=0) break;
            Pages|=1;
            if (Kit.upgrades!=(1<<Part)-1) break;
            if (P.charges!=8-2*Part || Kit.rumors) return Fail(TEXT("craft-cost"),W,*Party);
            if (Part<4)
            {
                const FKey Keys[]={EKeys::Q,EKeys::W,EKeys::E,EKeys::R};
                Tap(PC,Keys[Part++]);
            }
            else
            {
                if (!Kit.visited || !(Kit.sites&(1<<Field::Home))) return Fail(TEXT("chart"),W,*Party);
                bCrafted=true;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE CRAFT slot=%d modules=%d spent=8"),Slot,Kit.upgrades);
                Tap(PC,SlateKey);
                Advance(Task::RepeatStory);
            }
            break;
        }
        case Task::RepeatStory:
            if (bPlaying && Walk(2.55f,-2.84f))
            {
                Action(Act::Use);
                Train();
            }
            break;
        case Task::Lessons:
            if (!(Kit.rumors&(1<<(Day-1)))) break;
            if (Day==1 && P.charges) return Fail(TEXT("duplicate-gift"),W,*Party);
            if (W.fox.owner==0 && W.fox.guard==FMath::Min(Day,2) &&
                W.fox.scout==(Day==3 ? 1 : 0) && W.fox.points==0)
            {
                PlanDay(W.map);
                Advance(Task::Route);
            }
            break;
        case Task::Route:
        {
            if (!Stops.IsValidIndex(Visit)) { Advance(Task::WaitForParty); break; }
            const auto& StopAt=Stops[Visit];
            const int32 Bit=1<<(Day-1);
            if (!bInteracted)
            {
                if (!Walk(StopAt.Place.x,StopAt.Place.y)) break;
                if (StopAt.What==Errand::Walk) { ++Visit; break; }
                if (StopAt.What==Errand::Recover)
                {
                    const float Signal=Kit.signal(P.x,P.y,W.map,W.relics);
                    if ((W.relics&Bit) || !(FoundSites(P)&Bit) || Signal<.7f)
                        return Fail(TEXT("undiscovered-find"),W,*Party);
                }
                Action(Act::Use);
                bInteracted=true;
                break;
            }
            if (StopAt.What==Errand::Harvest && (W.ripe || W.wood!=WoodAtDusk(Day))) break;
            if (StopAt.What==Errand::Record && P.memories!=Records(Slot,Day)) break;
            if (StopAt.What==Errand::Camp && !(Kit.rumors&(1<<Field::CampStory))) break;
            if (StopAt.What==Errand::Recover)
            {
                if (!(W.relics&Bit)) break;
                Finds|=Bit;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE FIND slot=%d day=%d item=%d relics=%d detector=1"),
                    Slot,Day,Day-1,W.relics);
            }
            bInteracted=false;
            ++Visit;
            break;
        }
        case Task::WaitForParty:
            if (PartyReady(W))
            {
                if (Finds!=FindsFor(Slot,Day)) return Fail(TEXT("wrong-finder"),W,*Party);
                Tap(PC,SlateKey);
                Advance(Task::OpenBook);
            }
            break;
        case Task::OpenBook:
            if (bSlate) { Tap(PC,EKeys::Two); Advance(Task::Chart); }
            break;
        case Task::Chart:
            if (bSlate && Party->SlatePage==1)
            {
                Pages|=2;
                Tap(PC,EKeys::Tab);
                Advance(Task::Rumors);
            }
            break;
        case Task::Rumors:
            if (bSlate && Party->SlatePage==2 && Kit.rumors==Tips(Slot,Day))
            {
                Pages|=4;
                Tap(PC,EKeys::Four);
                Advance(Task::Journal);
            }
            break;
        case Task::Journal:
            if (bSlate && Party->SlatePage==3 && Party->SlateEntry==0)
            {
                Pages|=8;
                Advance(Task::Read);
            }
            break;
        case Task::Read:
            if (!bSlate || Party->SlatePage!=3) return Fail(TEXT("journal-page"),W,*Party);
            if (Party->SlateEntry<3+Day) Tap(PC,EKeys::Right);
            else
            {
                if (Party->SlateEntry!=3+Day || W.relics!=Books(Day)) return Fail(TEXT("journal"),W,*Party);
                bRead=true;
                Journals|=1<<(Day-1);
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE JOURNAL slot=%d day=%d entry=%d records=%d tips=%d relics=%d"),
                    Slot,Day,Party->SlateEntry,P.memories,Kit.rumors,W.relics);
                Tap(PC,SlateKey);
                Advance(Task::CloseBook);
            }
            break;
        case Task::CloseBook:
            if (bPlaying) Advance(Day==3 ? Task::Well : Task::Position);
            break;
        case Task::Well:
            if (Walk(Watch::Wild::Well.x+1.8f,Watch::Wild::Well.y) && W.atWell(Slot))
                Advance(Task::Ballot);
            break;
        case Task::Ballot:
            // The guest votes first. A minority vote must have no effect.
            if (!W.atWell(0) || !W.atWell(1)) break;
            if (!Slot && W.players[1].wellVote!=1) break;
            if (W.choice || W.wood!=18 || W.gates[0] || W.gates[1] || W.gates[2])
                return Fail(TEXT("early-decision"),W,*Party);
            Tap(PC,UseKey);
            Advance(Task::FirstVote);
            break;
        case Task::FirstVote:
            if (bVoting)
            {
                Tap(PC,Slot ? EKeys::One : EKeys::Three);
                Advance(Task::Split);
            }
            break;
        case Task::Split:
            if (W.choice || W.wood!=18 || W.gates[0] || W.gates[1] || W.gates[2])
                return Fail(TEXT("split-spend"),W,*Party);
            if (bPlaying && W.votesFor(1)==1 && W.votesFor(3)==1 &&
                W.players[0].wellVote==3 && W.players[1].wellVote==1)
            {
                bSplit=true;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE SPLIT slot=%d share=1 demand=1 wood=%d"),Slot,W.wood);
                Advance(Slot ? Task::Change : Task::Consequence);
            }
            break;
        case Task::Change:
            if (Now-Entered>.7)
            {
                Tap(PC,UseKey);
                Advance(Task::Resolve);
            }
            break;
        case Task::Resolve:
            if (bVoting)
            {
                Tap(PC,EKeys::Three);
                Advance(Task::Consequence);
            }
            break;
        case Task::Consequence:
            if (!W.choice || !bPlaying) break;
            if (!bSplit || W.choice!=3 || W.wood!=18 || W.players[0].wellVote || W.players[1].wellVote ||
                W.gates[0]!=120 || W.gates[1]!=120 || W.gates[2]!=120)
                return Fail(TEXT("fortification"),W,*Party);
            if (!bConsequence)
            {
                bConsequence=true;
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH ADVENTURE DECISION slot=%d choice=%d gates=360 wood=%d ballots=0"),Slot,W.choice,W.wood);
            }
            if (Walk(2.74f,4.f)) Advance(Task::Position);
            break;
        case Task::Position:
            if (!Walk(3.2f,Slot ? -1.45f : 1.45f)) break;
            if (bContinue && Day==1 && !Slot)
            {
                Action(Act::NextSpell);
                Advance(Task::Learn);
            }
            else if (bContinue && Day==2 && Slot)
            {
                Tap(PC,Party->Keys[EWatchKey::Bench]);
                Advance(Task::Armory);
            }
            else Advance(Task::Ready);
            break;
        case Task::Learn:
            if (P.spell==1) Advance(Task::Ready);
            break;
        case Task::Armory:
            if (bPlaying && P.weapon==1 && P.parts()==6) Advance(Task::Ready);
            else if (bBench && Fitting<4)
            {
                const FKey Keys[]={EKeys::Down,EKeys::L,EKeys::R,EKeys::Enter};
                Tap(PC,Keys[Fitting++]);
            }
            break;
        case Task::Ready:
            if (bRead && PartyReady(W) && (Slot || W.players[1].ready))
            {
                Advance(Task::Waiting);
                Action(Act::Ready);
            }
            break;
        case Task::Waiting:
            break;
        default:
            return Fail(TEXT("unexpected-day"),W,*Party);
        }
        return 0;
    }
};
