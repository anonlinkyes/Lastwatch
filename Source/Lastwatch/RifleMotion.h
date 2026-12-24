#pragma once
#include "CoreMinimal.h"
#include "ArsenalRig.h"
#include "FootCycle.h"
#include "CarryPace.h"
#include "FirearmMotion.h"
#include "GunCycle.h"
#include "Shoulder.h"

// All poses are relative to the camera. Time derives from the simulation
// reload clock and acknowledged shots, so head bob and FPS never change rate of fire.
struct FRifleMotion
{
    float Raise = 0, Aim = 0, ShotAge = 1, Reload = 0, Step = 0, Stride = 0;
    float Spring = 0, Action = 0, Lever = 0, Feed = 0;
    float AimSeconds = .216f, RecoilScale = 1, Zoom = 52;
    float Run = 0, RunSpeed = 0, GroundSpring = 0, Air = 0, Lean = 0, Rebound = 1;
    float Fret = 0, GripClose = 0;
    int32 Weapon = 0;
    FVector EyeShift = FVector::ZeroVector;
    Watch::FootCycle Feet;
    Watch::CarryPace Pace;
    Watch::FirearmMotion::History Reports;
    FVector BodyVelocity=FVector::ZeroVector, ShoulderVelocity=FVector::ZeroVector;
    FVector CarryAnchor = FVector::ZeroVector;
    float LastViewYaw = 0, LastViewPitch = 0, DragYaw = 0, DragPitch = 0;
    bool bCartridge = false, bHadPose = false, bEmpty = false;
    int32 Seen = INDEX_NONE;
    FVector LastPosition = FVector::ZeroVector;
    FTransform Grip, Palm, Pack, Bolt, Loop, Sleeve, Digits;
    FTransform Knuckles=FTransform::Identity, Thumb=FTransform::Identity, Trigger=FTransform::Identity;
    float Fov = 88.f;
    float InspectPhase=0.f, DrawPhase=1.f, CastPhase=0.f;
    bool bPreviouslyArmed=false;

    // Rest-space contact centres, in cm. These also define the fold lines
    // between the three groups of leather on the loading hand.
    inline static const FVector Support{49,12,-19};
    inline static const FVector FingerBase{49,13.42,-20.3};
    inline static const FVector FingerHinge{49,18.225,-19.75};
    inline static const FVector ThumbBase{46.67,11.51,-18.87};
    inline static const FVector ThumbPad{50.77,12.40,-16.18};
    inline static const FVector TriggerBase{24.2,19.2,-20.1};
    inline static const FVector Wrist{44.2,9.85,-25.15};

    static float Ease(float Low, float High, float T)
    {
        const float P = FMath::Clamp((T-Low)/(High-Low),0.f,1.f);
        return P*P*(3-2*P);
    }
    static FTransform Around(FVector Pivot, FRotator R, FVector Shift = FVector::ZeroVector)
    {
        return FTransform(R,Pivot-R.RotateVector(Pivot)+Shift);
    }

    static constexpr float InspectDuration=2.36f;
    static FTransform Inspect(int32 Model,float Time)
    {
        // Turn the actual equipped assembly around the grip. The wrist
        // leads the lift, pauses on the maker's marks, then rolls the edge
        // or the action into the light. Camera and aim stay untouched.
        const float Lift=Ease(0,.42f,Time)*(1-Ease(1.89f,InspectDuration,Time));
        const float Tilt=Ease(.12f,.59f,Time)*(1-Ease(1.72f,2.19f,Time));
        const float Roll=Ease(.84f,1.29f,Time)*(1-Ease(1.58f,2.08f,Time));
        const float Catch=Ease(.31f,.46f,Time)*(1-Ease(.46f,.72f,Time));
        const float Dip=Ease(.83f,1.06f,Time)*(1-Ease(1.06f,1.32f,Time));
        if(Watch::Arsenal::melee(Model))
        {
            const bool Pike=Model==14;
            return Around(FVector(34,23,-21),FRotator(-12*Lift-9*Roll+3*Catch,
                -(Pike?30:44)*Tilt+12*Roll,46*Lift-78*Roll),
                FVector(6*Lift+2*Dip,-14*Lift+4*Roll,4*Lift-2*Dip));
        }
        const bool Pistol=Model>=3 && Model<=5;
        return Around(FVector(Pistol?40:35,16,-11),FRotator(12*Lift-8*Roll+3*Catch,
            -(Pistol?50:39)*Tilt+13*Roll,-22*Lift+53*Roll-5*Catch),
            FVector((Pistol?-6:-2)*Lift+2*Dip,-10*Lift-4*Roll,8*Lift-2*Dip));
    }

    // Reload and melee timers arrive as quantized seconds remaining. Keep a
    // presentation clock in fractions of the current action, so a handling
    // upgrade changing duration does not move the hand back along the rail.
    struct FActionPhase
    {
        int32 Model=INDEX_NONE, Serial=INDEX_NONE;
        float Stamp=0, Received=0, Shown=0, Between=0;

        float Sample(float Dt,float Clock,int32 Id,int32 Count,float Left,float Duration,bool bSmooth)
        {
            if (Left<=0 || Duration<=0)
            {
                *this={};
                return 0;
            }
            const float Phase=FMath::Clamp(1.f-Left/Duration,0.f,1.f);
            if (!bSmooth || Id!=Model || Count!=Serial || Clock<Stamp || Clock-Stamp>.24f ||
                Phase+.04f<Received || Phase-Shown>.27f)
            {
                Shown=Phase;
                Between=0;
            }
            else
            {
                // Keep moving between packets. Correct small errors by changing
                // speed, never by reversing the hand. During a lost connection
                // stop within two ordinary packets of the last known position.
                constexpr float Limit=.065f;
                Between=Clock==Stamp ? FMath::Min(Between+Dt,Limit) : 0.f;
                const float StepSize=Dt/Duration;
                const float Predicted=Shown+StepSize;
                const float Error=Phase+Between/Duration-Predicted;
                const float Trim=FMath::Clamp(Error*(1.f-FMath::Exp(-18.f*Dt)),-.35f*StepSize,.55f*StepSize);
                const float Ceiling=FMath::Min(.999f,Phase+Limit/Duration);
                Shown=FMath::Max(Shown,FMath::Min(Ceiling,Predicted+Trim));
            }
            Model=Id;
            Serial=Count;
            Stamp=Clock;
            Received=Phase;
            return Shown;
        }
    };

    static constexpr float ArrivalSeconds=.47f, PrayerSeconds=.63f;
    FActionPhase LoadPhase, ToolPhase, ChangeClock, CastClock;
    float DrawSpan=ArrivalSeconds;
    bool bReplicated=false, bStowing=false, bRenderPace=false;
    float SwingDelay=0, SwingLeft=0, Swing=0, PickBlend=0;
    int32 HitSerial=INDEX_NONE;
    float ContactDelay=0;
    float LastHeight=0, LastHeightClock=-1, AirSpeed=0;
    float ReturnStart=0, ReturnSlope=0, ReturnTime=0, ReturnSpan=0;

    // Called after Update. A late contact may soften the current arc but
    // must never snap a blade back to a target after recovery has begun.
    float ContactResponse(int32 Impact,float Dt)
    {
        const float Past=Swing*SwingDelay-Watch::ArsenalArt::ContactTime;
        if (Past<=0 || Impact<=0 || !Watch::Arsenal::melee(Weapon))
        {
            HitSerial=INDEX_NONE;
            return 0;
        }
        if (HitSerial!=Seen)
        {
            HitSerial=Seen;
            ContactDelay=FMath::Max(0.f,Past-FMath::Clamp(Dt,0.f,.033f));
        }
        const float Strength=Impact==1 ? 1.f : .575f;
        return Strength*(1.f-Ease(.024f,.074f,ContactDelay))*Ease(ContactDelay,ContactDelay+.026f,Past);
    }

    // A change is one timer with the exchange at its middle. The outgoing
    // weapon waits at its lowest until the match hands over the new one,
    // which always rises from there. Call after Update. Sets DrawPhase and
    // returns how far the outgoing weapon is lowered.
    float Exchange(float Dt,float Clock,float Left,float Duration,bool bArmed,bool bBusy)
    {
        Dt=Watch::GunCycle::frameStep(Dt);
        const auto Side=[this](float Phase) { return bStowing ? FMath::Min(Phase,.5f) : FMath::Max(Phase,.5f); };
        ChangeClock.Shown=Side(ChangeClock.Shown);
        const float Phase=Side(ChangeClock.Sample(Dt,Clock,0,0,Left,Duration,bReplicated));
        ChangeClock.Shown=Phase;
        if (!bArmed) DrawPhase=1;
        else if (!bPreviouslyArmed)
        {
            DrawPhase=0;
            DrawSpan=ArrivalSeconds;
        }
        else if (Left>0)
        {
            DrawPhase=bStowing ? 1.f : 2.f*Phase-1.f;
            DrawSpan=.5f*Duration;
        }
        else DrawPhase=FMath::Min(1.f,DrawPhase+Dt/DrawSpan);
        // An action settles an arrival at once. During a change the match
        // refuses it, so a held trigger must not raise the weapon early.
        if (bBusy && Left<=0) DrawPhase=1;
        bPreviouslyArmed=bArmed;
        return Left>0 && bStowing ? Ease(0.f,.5f,Phase) : 0.f;
    }

    // Lower the weapon hand for a prayer, on the same clock as the reload.
    float Prayer(float Dt,float Clock,int32 Casts,float Left)
    {
        const float Phase=CastClock.Sample(Watch::GunCycle::frameStep(Dt),Clock,0,Casts,Left,PrayerSeconds,bReplicated);
        const float Shown=Left>0 ? PrayerSeconds*(1.f-Phase) : 0.f;
        CastPhase=Ease(0.f,.22f,Shown)*(1.f-Ease(.5f,PrayerSeconds,Shown));
        return CastPhase;
    }

    float JumpSpeed(float Clock,float Height,float Vertical)
    {
        // Snapshots contain height but omit velocity. Differentiate only
        // distinct samples and account for gravity over half the interval.
        const float Gap=Clock-LastHeightClock;
        if (!bReplicated || Height<=0 || Vertical!=0 || Gap<0 || Gap>.25f)
            AirSpeed=Vertical;
        else if (Gap>.001f)
            AirSpeed=FMath::Clamp((Height-LastHeight)/Gap-8.75f*Gap,-5.5f,5.5f);
        LastHeight=Height;
        LastHeightClock=Clock;
        return AirSpeed;
    }

    void UpdateCarry(float Dt,bool bRunning,bool bInAir,float Speed,bool bDischarge)
    {
        if (bDischarge)
        {
            // A shot snapshot can overtake a missing sprint-release snapshot.
            // Never render a report from the sideways, safe carry position.
            Run=RunSpeed=ReturnSpan=0;
        }
        else if (bRunning)
        {
            // A critically damped shoulder turn starts with the existing
            // angular velocity, even when the player reverses midway through.
            ReturnSpan=0;
            const float Target=bInAir ? Run : Ease(.02f,.54f,FMath::Max(Stride,Speed));
            constexpr float Rate=22.f;
            const float Decay=FMath::Exp(-Rate*Dt);
            const float Offset=Run-Target, Residual=RunSpeed+Rate*Offset;
            Run=FMath::Clamp(Target+(Offset+Residual*Dt)*Decay,0.f,1.f);
            RunSpeed=(RunSpeed-Rate*Residual*Dt)*Decay;
        }
        else if (Run>0)
        {
            // Cubic Hermite return, with zero velocity at the weapon-specific
            // trigger break. A late click continues an existing return.
            if (ReturnSpan<=0)
            {
                ReturnSpan=Watch::Shoulder::seconds(Weapon);
                ReturnTime=0;
                ReturnStart=Run;
                ReturnSlope=FMath::Clamp(RunSpeed*ReturnSpan,-2.f*Run,2.f*(1.f-Run));
            }
            ReturnTime+=Dt;
            const float T=FMath::Min(1.f,ReturnTime/ReturnSpan), U=1.f-T;
            Run=U*U*(ReturnStart*(1.f+2.f*T)+ReturnSlope*T);
            RunSpeed=U*(-6.f*ReturnStart*T+ReturnSlope*(1.f-3.f*T))/ReturnSpan;
            if (T>=.9999f) Run=RunSpeed=ReturnSpan=0;
        }
    }

    void Update(float Dt, float Clock, const FVector& Position, const FRotator& Look,
                bool bAim, int32 Shots, float ReloadLeft, float Duration,
                bool bRun = false, float Landing = 0, float Height = 0, float Vertical = 0, float Crouch = 0,
                float PoseClock = -1.f)
    {
        Dt = Watch::GunCycle::frameStep(Dt);
        FVector Travel = bHadPose ? Position-LastPosition : FVector::ZeroVector;
        Travel.Z=0;
        const float Distance = float(Travel.Size());
        const bool bTravel = Distance < 125;
        if (bTravel) Pace.sample(Travel.X,Travel.Y,Dt,Clock,bReplicated || bRenderPace);
        else Pace={};
        const float Speed=Pace.stride();
        LastPosition = Position;
        const float Catch = 1.f - FMath::Exp(-13.f*Dt);
        // Sample locomotion and breathing on the displayed timeline.
        // Action timers still use the unmodified packet timestamp.
        if(PoseClock<0) PoseClock=Clock;
        Vertical=JumpSpeed(PoseClock,Height,Vertical);
        const bool bInAir = !Watch::FootCycle::ground(Height,Vertical);
        const bool bTouchdown = !Feet.grounded && !bInAir;
        Feet.travel(Distance*.01,!bInAir,bRun,Crouch>.48f);
        Step = float(Feet.phase)*UE_PI;
        if (!bTravel)
        {
            BodyVelocity=ShoulderVelocity=FVector::ZeroVector;
            Stride=Run=RunSpeed=ReturnSpan=0;
        }
        // Measure changes of direction independently of view yaw. The
        // difference between two response times decays at steady speed,
        // so a long run doesn't leave the arms permanently pulled back.
        const FVector Target=(FVector(Pace.x,Pace.y,0)/850.).GetClampedToMaxSize(1.1);
        if (bTravel)
        {
            BodyVelocity+=(Target-BodyVelocity)*(1.-FMath::Exp(-20.*Dt));
            ShoulderVelocity+=(Target-ShoulderVelocity)*(1.-FMath::Exp(-7.*Dt));
        }
        const FRotator Facing(0,Look.Yaw,0);
        const FVector Effort=Facing.UnrotateVector(BodyVelocity-ShoulderVelocity);
        Stride = FMath::Lerp(Stride,bInAir ? 0.f : Speed,Catch);
        const bool bNewShot=Seen>=0 && (Shots>Seen || (Shots==1 && Seen==MAX_int32));
        UpdateCarry(Dt,bRun && !bAim && ReloadLeft<=0,bInAir,Speed,bNewShot && !Watch::Arsenal::melee(Weapon));
        Lean = FMath::Lerp(Lean,Crouch,Catch);
        Air = FMath::Lerp(Air,bInAir ? FMath::Clamp(Vertical*.19f,-1.f,1.f) : 0.f,Catch);
        if (bTouchdown || (Landing>.6f && Rebound>.28f)) Rebound=0;
        Rebound += Dt;
        GroundSpring = Ease(0,.052f,Rebound)*(1-Ease(.052f,.146f,Rebound))-
            .225f*Ease(.12f,.181f,Rebound)*(1-Ease(.181f,.283f,Rebound));
        auto Drag = [Dt,Catch](float Prev, float From, float To)
        {
            const float Turn = float(FRotator::NormalizeAxis(To-From))/Dt;
            return FMath::Lerp(Prev,FMath::Clamp(-Turn*.0043f,-1.6f,1.6f),Catch);
        };
        if (bHadPose)
        {
            DragYaw = Drag(DragYaw,LastViewYaw,float(Look.Yaw));
            DragPitch = Drag(DragPitch,LastViewPitch,float(Look.Pitch));
        }
        bHadPose = true;
        LastViewYaw = float(Look.Yaw);
        LastViewPitch = float(Look.Pitch);
        Raise = FMath::Clamp(Raise + Dt*((bAim && ReloadLeft <= 0) ? 1.f/AimSeconds : -6.1f),0.f,1.f);
        Aim = Ease(0.f,1.f,Raise);
        const float CarryRun=Run*(1.f-Aim);
        Fov = FMath::Lerp(88.f, Zoom, Ease(.06f,1.f,Raise)) + 3.f*CarryRun;

        // Clear an outgoing weapon's action when the new one is drawn. A
        // report received in the same snapshot still starts normally.
        if (Reports.Model!=Weapon || Shots<Seen) ShotAge=1.f;
        Reports.tick(Weapon,Seen,Shots,ShotAge,Dt);
        ShotAge = bNewShot ? Watch::GunCycle::firstFrame(Dt) : FMath::Min(ShotAge+Dt,1.f);
        Seen = Shots;
        // Keep the Mercy's lever response and the tool strike in the old
        // rig. Other firearms hinge about their own point of support below.
        const bool bFirearm=Weapon>0 && Watch::Arsenal::valid(Weapon) && !Watch::Arsenal::melee(Weapon);
        Spring = bFirearm ? 0.f : (Watch::FirearmMotion::pulse(ShotAge,.029f) -
            .135f*Ease(.065f,.115f,ShotAge)*(1.f-Ease(.115f,.212f,ShotAge))) * RecoilScale;
        const float Lift = Spring*(1.f-.53f*Aim);
        const float Kick = Spring*(1.f-.32f*Aim);
        const float Side = Shots%2 == 0 ? .82f : -1.f;
        const float FireCycle = Watch::GunCycle::action(0,ShotAge);

        // A swap cancels the timer immediately. Keep the outgoing hand on
        // its load as the weapon dips, then discard it at the hidden swap.
        if (!(bStowing && ReloadLeft<=0 && LoadPhase.Model==Weapon && LoadPhase.Serial==Shots))
            Reload=LoadPhase.Sample(Dt,Clock,Weapon,Shots,ReloadLeft,Duration,bReplicated);
        Swing=ToolPhase.Sample(Dt,Clock,Weapon,Shots,SwingLeft,SwingDelay,bReplicated);
        const auto Curve = [this](float A, float B) { return Ease(A,B,Reload); };
        const float Roll = Curve(.005f,.176f)*(1.f-Curve(.825f,1.f));
        const float Extract = Curve(.22f,.295f);
        const float Dip = FMath::Sin(Aim*UE_PI);
        const float Loose = (1.f-Aim)*(1.f-Roll*.85f);
        const float Bob = FMath::Sin(2*Step+.1f);
        // At contact the arm is near an extremum. The barrel and elbow
        // lag the hips on slightly different arcs, then pass each other.
        const float Sway = FMath::Cos(Step-.19f);
        const auto Port=Watch::FirearmMotion::carry(Weapon);
        const float ArmSwing = FMath::Cos(Step-Port.Lag);
        const float Bounce = -.82f*FMath::Cos(2*Step)-.18f*FMath::Sin(4*Step);
        const float Grounded=Ease(0,.115f,Rebound);
        const float March = Grounded*FMath::Min(Stride,1.f)*(1.f-.72f*CarryRun);
        // Clear the sight line before crossing the chest. Retrace this arc on cancellation.
        const float Tuck=4.f*CarryRun*(1.f-CarryRun)*Port.Drop;
        const float Drive = Grounded*CarryRun*FMath::Min(Stride*.73f,1.f)*Port.Swing;
        const float Rest = (1.f-Aim)*(1.f-Roll);
        const float Load=float(Effort.X)*Loose, Bank=float(Effort.Y)*Loose;
        const float Land=GroundSpring*(1.f-Aim), InFlight=Air*(1.f-Aim);
        // Translation only. Retain the authoritative view direction and
        // return to the simulation eye at full aim and on a shot.
        const float Head=Grounded*FMath::Min(1.f,Stride)*Rest*(1.f-.42f*Lean)*Ease(.035f,.12f,ShotAge);
        EyeShift=Facing.RotateVector(FVector(0,(.135f+.178f*CarryRun)*Head*FMath::Cos(Step-.075f),
            (.34f+.46f*CarryRun)*Head*Bounce));
        FVector Move(
            -3.25f*Kick+4.8f*Roll+Port.Forward*CarryRun-1.2f*Tuck-.75f*Dip+1.8f*Rest+
            Drive*(1.34f*ArmSwing+.4f*Bob) - .4f*Land - 2.45f*Load,
            -16.f*Aim - 1.4f*Roll + Port.Side*CarryRun + Loose*(.91f*March*Sway+.135f*FMath::Sin(PoseClock*1.3f)) -
            2.85f*Bank + Loose*.24f*DragYaw +
            .23f*Lift*Side + Drive*(2.52f*Sway+.45f*Bounce) + .65f*Tuck,
            7.2f*Aim + 1.3f*Rest + 1.6f*Roll + Port.Up*CarryRun - 2.65f*Land - 1.4f*InFlight +
            Loose*(.78f*March*Bob+.21f*FMath::Sin(PoseClock*1.93f)-.66f*Lean) + .38f*Lift - 1.65f*Dip +
            Drive*(2.57f*Bounce-.67f*Sway) - .85f*Tuck - .62f*Load);
        FRotator Rotation(
            4.05f*Lift + Loose*(DragPitch+.49f*March*Bob) + 8.f*Roll - 3.4f*Tuck + Port.Pitch*CarryRun +
            Drive*(3.45f*Bob+.9f*ArmSwing) - 4.2f*InFlight - 1.67f*Land - 2.f*Dip - 1.9f*Load,
            .75f*Lift*Side + Loose*(DragYaw+.94f*March*Sway-3.f*Lean) - 7.3f*Roll + Port.Yaw*CarryRun -
            2.2f*Rest + Drive*(4.5f*ArmSwing-.85f*Bob) - 2.7f*Dip - 2.15f*Bank,
            -1.85f*Lift*Side - 6.f*Dip + 33.f*Roll + Loose*(1.4f*March*Sway-4.f*Lean) +
            Port.Roll*CarryRun + Drive*(5.1f*Sway-1.9f*Bounce) + 5.f*InFlight +
            4.2f*Bank - .48f*Loose*DragYaw);
        if (Reload>0.f)
        {
            Watch::ArsenalArt::Mounts::present(Weapon,Reload,Move,Rotation);
            Watch::FirearmMotion::reloadWeight(Weapon,Reload,bEmpty,Move,Rotation);
        }
        Grip = Around(FVector(19,16,-14),Rotation,Move);
        if (bFirearm && ShotAge<Watch::FirearmMotion::profile(Weapon).Rest)
        {
            const auto Response=Watch::FirearmMotion::reaction(Reports,Shots,ShotAge);
            Spring=Response.Climb*RecoilScale;
            Grip=Watch::FirearmMotion::recoil(Weapon,Response,RecoilScale,Aim)*Grip;
        }

        // The support hand releases down, clears the wood, then comes
        // back alongside the port. The cassette travels along the rail
        // normal before it can rotate. It never scales or sinks into metal.
        const float Ready = Curve(0,.079f)*(1-Curve(.87f,.98f));
        const float Clear = Curve(.073f,.149f)*(1-Curve(.789f,.882f));
        const float Contact = Curve(.141f,.211f)*(1-Curve(.66f,.794f));
        const float Depart = Curve(.296f,.421f);
        const float Return = Curve(.426f,.559f);
        const float Reach = Depart - Return;
        const float Pull = Extract - Curve(.56f,.62f);
        const FVector Socket(35.2,10.7,-14.3);
        const FVector Below(0,0,-6.8);
        const FVector Outside(-11.7,-11.8,-6.8);
        const FVector Docked(-13.8,-5.55,1.1);
        // The fresh cassette comes up farther out from the body than the
        // empty one went down. Square it to the rail before sliding it home.
        const float Guide = 4.f*Return*(1.f-Return)*Ease(.18f,.44f,Reach);
        const float Bow = FMath::Sin(Reach*UE_PI);
        const FVector Carry(-8.5f*Reach+1.8f*Bow+3.6f*Guide,-8.2f*Pull-11*Reach-3.5f*Bow+1.2f*Guide,
                            -35.f*Reach-Bow+2.3f*Guide);
        const FRotator Turn(-26*Reach+7*Guide, -24*Reach-8*Bow+4*Guide, -31*Reach+9*Guide);
        Pack = Around(Socket,Turn,Carry);
        CarryAnchor = Pack.TransformPosition(Socket);
        // As the latch takes the load, open the fingers and arc the wrist
        // out past the bottom plate before closing around the fore-end again.
        const float Handoff=Curve(.668f,.764f)*(1-Curve(.764f,.877f));
        // Once the tray takes its own weight, lead the return with the
        // index side of the hand. The thumb releases ahead of the wrist
        // and the fingertips follow it around under the fore-end.
        const float TurnOut=Curve(.75f,.811f)*(1-Curve(.811f,.892f));
        const float Relax=Curve(.764f,.829f)*(1-Curve(.829f,.904f));
        const float Peel=Curve(.721f,.782f)*(1-Curve(.782f,.861f));
        const FVector Path=Below*Ready+(Outside-Below)*Clear+(Docked-Outside)*Contact
                         + FVector(1.4,-1.95,-1.2)*Handoff + FVector(.54,-.68,-.32)*TurnOut;
        Palm=Around(Support,FRotator(-5.5f*Handoff+15*TurnOut,7*Handoff-11*TurnOut,
                                    14*Clear-7.5f*Handoff+3*TurnOut),Path)*Pack;
        const float Release = Curve(.005f,.079f)*(1-Curve(.09f,.152f));
        const float Unfold = Curve(.674f,.786f)*(1-Curve(.87f,.984f));
        const float Open=Release+Unfold;
        // The unloaded hand stays cupped. Roll the index side inward on
        // recovery rather than straightening the entire hand into a fork.
        Fret = (39.f-22.f*Curve(.79f,.86f))*Open - 61.f*Clear - 20.45f*Contact - 15.f*Relax;
        GripClose = Contact;
        // A proximal bend follows the hand. The distal bend follows that
        // bend, so both rows touch the cassette's underside as it seats.
        Knuckles = Around(FingerBase,FRotator(0,0,8.f*Open-29.47f*Clear))*Palm;
        Digits = Around(FingerHinge,FRotator(0,0,Fret))*Knuckles;
        const FTransform SeatFrame=Around(Support,FRotator(0,0,14),Docked);
        const FVector Opposed=SeatFrame.InverseTransformPosition(FVector(34.9,7.03,-13.26));
        const FQuat Clasp=FQuat::FindBetweenNormals((ThumbPad-ThumbBase).GetSafeNormal(),
                                                     (Opposed-ThumbBase).GetSafeNormal());
        const FQuat FingerTurn=FQuat::Slerp(FQuat::Identity,Clasp,Clear)*
                                FRotator(4*Peel,-13*Open-7*Peel,-10*Open).Quaternion();
        Thumb=FTransform(FingerTurn,ThumbBase-FingerTurn.RotateVector(ThumbBase))*Palm;
        const float Safe=FMath::Max(Run,Curve(.04f,.16f)*(1-Curve(.84f,.97f)));
        const float Squeeze=(1.f-Ease(.034f,.115f,ShotAge))*(1-Safe);
        Trigger=Around(TriggerBase,FRotator(2*Safe,21*Safe-3.1f*Squeeze,0));

        const FVector Cuff = Palm.TransformPosition(Wrist);
        const FVector Elbow = Grip.InverseTransformPosition(FVector(13,-16-9*Clear,-46-18*Reach));
        const FQuat SleeveAim = FQuat::FindBetweenNormals(FVector(-1,0,0),(Elbow-Cuff).GetSafeNormal())*
                                 FRotator(0,0,9-22*Clear).Quaternion();
        Sleeve = FTransform(SleeveAim,Cuff,FVector(FMath::Clamp((Elbow-Cuff).Size()/38.,.79,1.2),1,1));
        Feed = Curve(.56f,.62f);
        // Always fitted. The spent/fresh swap takes place below the view.
        bCartridge = true;
        // The repeater has a separate lever. The other firing gloves press
        // at ignition and then release independently of slide travel.
        if (!Weapon) Action=FMath::Max(FireCycle,Curve(.095f,.207f)*(1.f-Curve(.714f,.784f)));
        else
        {
            const float ReleaseTime=FMath::Clamp(.54f*Watch::Arsenal::get(Weapon).delay,.032f,.081f);
            Action=Watch::Arsenal::melee(Weapon) ? 0.f : 1.f-Ease(.014f,ReleaseTime,ShotAge);
        }
        Lever = FMath::Max(FireCycle*.27f, Curve(.08f,.22f)*(1.f-Curve(.69f,.80f)));
        Bolt = FTransform(FVector(-4.3f*Action,0,0));
        Loop = Around(FVector(35.9,16,-17.4),FRotator(23.f*Lever,0,0));
    }
};
