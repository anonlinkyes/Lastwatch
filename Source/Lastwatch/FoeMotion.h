#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"

// One distance clock per enemy. All poses are rest-space offsets in cm,
// +X forward, so static pieces can share the same joint palette each frame.
namespace FoeMotion
{
enum EJoint : int32
{
    Pelvis, Torso, Head, ThighL, ThighR, ShinL, ShinR, FootL, FootR,
    UpperArmL, UpperArmR, ForearmL, ForearmR, Jaw, WristL, WristR,
    ClawL, ClawR, Hem, Drape, Tassel, JointCount
};

// Rest-space centreline and half-width in centimetres. The same guide
// anchors the sculpt, its pendulum and the caps used in the floor solve.
struct FDropGuide
{
    FVector Pin, Mid, Tip;
    double Radius;
};

inline FDropGuide DropGuide(int32 Kind,bool bTassel)
{
    if (bTassel)
    {
        if (Kind==0) return {{7,-18,97},{3,-21,83},{-2,-23,70},8};
        if (Kind==1) return {{35,-21,94},{36,-23,85},{36,-23,75},12};
        return {{20,40,125},{15,46,104},{9,47,87},9};
    }
    if (Kind==0) return {{-8,-19,149},{-27,-26,126},{-39,-27,96},7};
    if (Kind==1) return {{-17,41,138},{-29,43,102},{-48,31,72},10};
    return {{-45,31,200},{-57,40,160},{-58,41,103},15};
}

inline FVector DrapePin(int32 Kind) { return DropGuide(Kind,false).Pin; }
inline FVector TasselPin(int32 Kind) { return DropGuide(Kind,true).Pin; }

// Pitch and roll in degrees relative to the supporting joint. Integrate
// the damped spring exactly for a linearly varying target, so the amount
// of lag does not depend on render frequency.
struct FSwing
{
    FVector2D Angle=FVector2D::ZeroVector;
    FVector2D Velocity=FVector2D::ZeroVector;
    FVector2D Previous=FVector2D::ZeroVector;

    void Follow(FVector2D Target,double Dt,double Decay,double Frequency,bool bStart)
    {
        if (bStart || Dt>.25)
        {
            Angle=Previous=Target;
            Velocity=FVector2D::ZeroVector;
            return;
        }
        if (Dt<=.00001) return;
        const double K=Frequency*Frequency+Decay*Decay;
        const double Fade=FMath::Exp(-Decay*Dt);
        const double C=FMath::Cos(Frequency*Dt);
        const double S=FMath::Sin(Frequency*Dt)/Frequency;
        const FVector2D Slope=(Target-Previous)/Dt;
        const FVector2D Offset=Slope*(2.*Decay/K);
        const FVector2D X=Angle-Previous+Offset;
        const FVector2D V=Velocity-Slope;
        Angle=Target-Offset+(X*C+(V+X*Decay)*S)*Fade;
        Velocity=Slope+(V*C-(V*Decay+X*K)*S)*Fade;
        Previous=Target;
    }
};

struct FFootContact
{
    FVector Anchor = FVector::ZeroVector;
    FVector Release = FVector::ZeroVector;
    FQuat Heading = FQuat::Identity;
    FQuat ReleaseTurn = FQuat::Identity;
    float Step = 0;
    bool bDown = false;
};

// Optional knowledge derived from the same world snapshot as the gait.
// All positions are world centimetres. No target lookup is needed in
// artwork previews or when playing back a recorded pose.
struct FAim
{
    FVector Point=FVector::ZeroVector;
    FVector Apron=FVector::ZeroVector; // gate foundation centre and top
    int32 Material=0;
    bool bTarget=false;
};

struct FState
{
    double Phase = 0;
    float Effort = 0, Coast = 0, Limp = 0, Reach = 0, Backswing = 0;
    bool bStarted = false;
    FVector LastRoot = FVector::ZeroVector;
    FQuat LastFacing = FQuat::Identity;
    FVector Recoil = FVector::ZeroVector;
    float Turning = 0;
    float Travel = 0;
    FSwing Mantle, Trinket;
    FFootContact Contacts[2];
    bool bTracked = false;
    // Locomotion and impact memory stay in the presentation layer.
    float Drive=1, Still=0, Gap=0, LastFlash=0, AfterHit=1;
    float LastAttack=0, FocusWeight=0;
    FVector Contact=FVector::ZeroVector;
    int32 Surface=0;
    bool bImpact=false, bAimed=false;
    // One contact event per visible pose. -1 means both boots kept
    // their previous support state or are in the air.
    int32 StepSide=INDEX_NONE;
    FVector StepPoint=FVector::ZeroVector;
    FVector Apron=FVector::ZeroVector;
};

// Bind once when the instanced geometry is created. The horned one's
// shoulder spikes follow the arms, its horns follow the skull.
inline int32 JointFor(const Watch::Piece& Part, int32 Kind)
{
    const float Y = FMath::Abs(Part.y), Z = Part.z;
    const int32 Side = Part.y > 0 ? 1 : 0;
    if (Kind == 0)
    {
        if (Z > 1.55f && Z < 1.64f && Part.x > .15f) return Jaw;
        if (Z > 1.55f) return Head;
        if (Y>.38f && Part.kind==1) return ClawL+Side;
        if (Y>.38f && Part.kind==2 && Part.x>0.f && Z>.9f) return WristL+Side;
        if (Z>.75f && Z<.82f) return Hem;
        if (Y > .26f) return (Z > 1.15f ? UpperArmL : ForearmL) + Side;
        if (Y > .1f && Z < .75f) return (Z < .16f ? FootL : Z < .54f ? ShinL : ThighL) + Side;
        return Z < 1.f ? Pelvis : Torso;
    }
    if (Kind == 1)
    {
        if (Z > 1.62f && Z < 1.73f && Part.x > .17f) return Jaw;
        if (Z > 1.62f && Part.x > -.15f) return Head;
        if (Y>.6f && Part.x>.19f) return (Part.kind==2 ? ClawL : WristL)+Side;
        if (Z>.74f && Z<.81f) return Hem;
        if (Y > .44f) return (Z > 1.05f ? UpperArmL : ForearmL) + Side;
        if (Z < .7f) return (Z < .2f ? FootL : Z < .5f ? ShinL : ThighL) + Side;
        return Z < 1.f ? Pelvis : Torso;
    }
    if (Z > 2.15f && Z < 2.24f && Part.x > .4f) return Jaw;
    if (Z > 2.15f && Y < .8f) return Head;
    if (Y>.77f && Part.x>.39f) return (Part.kind==1 ? ClawL : WristL)+Side;
    if (Z>.96f && Z<1.f && Y<.22f) return Hem;
    if (Y > .57f) return (Z > 1.43f ? UpperArmL : ForearmL) + Side;
    if (Y > .22f && Z < .95f) return (Z < .2f ? FootL : Z < .7f ? ShinL : ThighL) + Side;
    return Z < 1.3f ? Pelvis : Torso;
}

struct FGait
{
    float Cycle, Stance, Lift, ToePitch, Sway, Bob, Swing, HipZ, NeckZ, Breath;
};

inline constexpr FGait Gaits[] = {
    // Fast high steps, uneven dragging shuffle, broad heavy double support.
    {152, .505f, 21, 28, 2.4f, 4.0f, 33, 89, 154, 3.7f},
    {116, .620f, 10, 13, 4.6f, 2.7f, 17, 80, 159, 2.2f},
    {172, .590f, 17, 18, 4.1f, 5.5f, 25, 121, 215, 1.7f}
};

// The filtered motion is normalized for body sway. The cast also needs
// these units to recover the two feet's relative speeds through a bend.
inline constexpr double TurnScale=3.4;      // radians per second
inline constexpr float TravelScale=220.f;   // centimetres per second
inline constexpr float CoastSeconds=.065f; // hold through gaps between poses

inline float StanceEnd(int32 Kind,int32 Side,float Limp)
{
    return Gaits[Kind].Stance+(Kind==1 ? (Side ? .035f:-.035f):0.f)-Side*.085f*Limp;
}

struct FLimb
{
    FVector Hip, Knee, Ankle, Boot, Shoulder, Elbow;
    double SoleHeight;
};

// Rest landmarks taken from the actual three asymmetric WorldArt models.
inline FLimb Landmarks(int32 Kind, int32 Side)
{
    const double S = Side == 0 ? -1. : 1.;
    if (Kind == 0)
        return {{0,12*S,89}, {17.6*S,16*S,48.2}, {6.5*S-14,16*S,9.1},
                {6.5*S-7.4,16*S,9.1}, {0,30.6*S,147}, {-13*S,38.5*S,112}, 6.75};
    if (Kind == 1)
        return {{0,22*S,80}, {7*S,24*S,44.5}, {3.7*S,25*S,12.6},
                {7.1+3.7*S,25*S,12.6}, {-7,47.7*S,137.8}, {9.7,65*S,96.8}, 11.65};
    return {{-7*S,29*S,121}, {12*S,37*S,60}, {-3.4*S,39.7*S,13.3},
            {11-3.4*S,39.7*S,13.3}, {0,67.2*S,201.1}, {7.6,87.8*S,130.9}, 12.8};
}

// Bottom faces of the actual heel and toe pads. Centres and diameters in
// cm relative to the boot joint. The large cloven foot has two toe pads.
struct FSolePad
{
    double X, Y, Width, Depth, Thickness, Yaw;
};

inline FSolePad SolePad(int32 Kind,int32 Index,double Sign)
{
    if (Kind==0)
        return Index==0 ? FSolePad{-6.8,0,15.5,13.64,3.4,0} :
                          FSolePad{3.1,.8*Sign,19.7,15.957,2.64,0};
    if (Kind==1)
        return Index==0 ? FSolePad{-8,0,28,29.12,5.8,0} :
                          FSolePad{7.5,Sign,34,32.64,5.2,0};
    if (Index==0) return {-13,0,28,33.32,8,0};
    const double Toe=Index==1 ? -1. : 1.;
    return {11,9.8*Toe+2*Sign,43,20,8.4,6*Sign+5*Toe};
}

inline double RestHeight(int32 Kind,double Sign,double SoleHeight,const FQuat& Turn)
{
    const FVector Down=Turn.UnrotateVector(FVector::DownVector);
    double Reach=0;
    for (int32 I=0; I<(Kind==2 ? 3 : 2); ++I)
    {
        const FSolePad Pad=SolePad(Kind,I,Sign);
        const FVector D=Pad.Yaw ? FRotator(0,Pad.Yaw,0).UnrotateVector(Down) : Down;
        const double Centre=Down.X*Pad.X+Down.Y*Pad.Y-Down.Z*SoleHeight;
        const double Extent=.5*FMath::Sqrt(FMath::Square(D.X*Pad.Width)+FMath::Square(D.Y*Pad.Depth));
        Reach=FMath::Max(Reach,Centre+Extent);
    }
    return Reach;
}

inline FTransform Pivot(const FVector& Rest, const FVector& Target, const FQuat& Turn, double Scale = 1.)
{
    return FTransform(Turn, Target - Turn.RotateVector(Rest)*Scale, FVector(Scale));
}

inline FVector Hinge(int32 Kind)
{
    return Kind==0 ? FVector(11,0,162) : Kind==1 ? FVector(12,-9,170) : FVector(19,0,223);
}

inline void Mandible(int32 Kind,FTransform* Bones,const FQuat& Opening)
{
    const FVector Pin=Hinge(Kind);
    Bones[Jaw]=Pivot(Pin,Pin,Opening)*Bones[Head];
}

inline FVector Palm(int32 Kind,int32 Side)
{
    const double S=Side ? 1. : -1.;
    return Kind==0 ? FVector(20-13*S,39*S,109-6.2*S) :
           Kind==1 ? FVector(45.2,65*S,93.2+6.1*S) : FVector(41.1,85.1*S,104.8);
}

// Palm-relative coordinates shared by the claws and the fall solver.
struct FDigit
{
    FVector Root,Joint,Tip;
};

inline FDigit Finger(int32 Kind,int32 I)
{
    if (Kind==0)
    {
        const FVector Root(3,3.5*I,-1), Joint=Root+FVector(5.9-1.4*I*I,.68*I,-5.4);
        return {Root,Joint,Joint+FVector(-1.4-2*I*I,-.72*I,-10.+2*I*I)};
    }
    if (Kind==1)
    {
        const FVector Root(5,6*I,-2), Joint=Root+FVector(9-I*I,I*.7,-7-I*I);
        return {Root,Joint,Joint+FVector(-8,-I,-14+4*I*I)};
    }
    const FVector Root(6,11.*I,-5), Joint=Root+FVector(11.-3*I*I,2.*I,-12);
    return {Root,Joint,Joint+FVector(-5.-I*I,-2.*I,-21.+4*I*I)};
}

inline FVector Knuckles(int32 Kind,int32 Side)
{
    return Palm(Kind,Side)+Finger(Kind,0).Root;
}

inline FVector BeltPin(int32 Kind)
{
    return Kind==0 ? FVector(16,4,93) : Kind==1 ? FVector(-17,39,94) : FVector(35,0,116);
}

inline void Grasp(int32 Kind,int32 Side,FTransform* Bones,const FQuat& Wrist,const FQuat& Fingers)
{
    const FVector Hand=Palm(Kind,Side), Pin=Knuckles(Kind,Side);
    Bones[WristL+Side]=Pivot(Hand,Hand,Wrist)*Bones[ForearmL+Side];
    Bones[ClawL+Side]=Pivot(Pin,Pin,Fingers)*Bones[WristL+Side];
}

// A two-link solve keeps the toes planted even when the hips translate and
// twist. Each knee bends toward local +X. Keep a small bend at full reach.
inline void SolveLeg(const FLimb& Rig, int32 Side, FTransform* Bones,
                     FVector PoleHint = FVector::ForwardVector)
{
    const FVector Hip = Bones[Pelvis].TransformPosition(Rig.Hip);
    const FVector Ankle = Bones[FootL + Side].TransformPosition(Rig.Ankle);
    const FVector Axis = Ankle - Hip;
    const double Span = FMath::Max(.01, Axis.Size());
    const FVector Down = Axis / Span;
    FVector Pole = (PoleHint - Down*FVector::DotProduct(PoleHint,Down)).GetSafeNormal();
    const FVector Upper = Rig.Knee - Rig.Hip, Lower = Rig.Ankle - Rig.Knee;
    const double A = Upper.Size(), B = Lower.Size();
    // Allow a slight uniform extension instead of locking a straight knee
    // or letting the heel skid at the outer limit of a long stride.
    const double Scale = FMath::Max(1., (Span + 1.) / (A + B));
    const double Along = .5 * (Span + (A*A - B*B)*Scale*Scale / Span);
    const double Bend = FMath::Sqrt(FMath::Max(0., A*A*Scale*Scale - Along*Along));
    const FVector Mid = Hip + Down*Along;
    // At collapse, roll the knee outward around the hip-to-ankle axis
    // instead of driving it through the ground or shortening a shin.
    const double KneeFloor = Rig.SoleHeight + 2.;
    if (Mid.Z + Pole.Z*Bend < KneeFloor)
    {
        const FVector Rise = FVector::UpVector - Down*Down.Z;
        const double Vertical = Rise.Size();
        if (Vertical > .0001 && Bend > .0001)
        {
            const FVector High = Rise/Vertical;
            const FVector Lateral = FVector::CrossProduct(Down,High);
            const double Lift = FMath::Clamp((KneeFloor-Mid.Z)/(Bend*Vertical),-1.,1.);
            const double Offset = FMath::Sqrt(1.-Lift*Lift);
            Pole = High*Lift + Lateral*(FVector::DotProduct(Pole,Lateral) < 0 ? -Offset : Offset);
        }
    }
    const FVector Knee = Mid + Pole*Bend;
    Bones[ThighL + Side] = Pivot(Rig.Hip, Hip, FQuat::FindBetweenNormals(Upper/A, (Knee-Hip)/(A*Scale)), Scale);
    Bones[ShinL + Side] = Pivot(Rig.Knee, Knee, FQuat::FindBetweenNormals(Lower/B, (Ankle-Knee)/(B*Scale)), Scale);
}

inline float Smooth(float Value)
{
    const float U = FMath::Clamp(Value, 0.f, 1.f);
    return U*U*(3.f - 2.f*U);
}

inline double ApronLift(const FVector& Apron,const FVector& Position)
{
    const FVector Delta=Position-Apron;
    const float OverX=Smooth(float((55.-FMath::Abs(Delta.X))/15.5));
    const float OverY=Smooth(float((245.-FMath::Abs(Delta.Y))/15.5));
    return Apron.Z*OverX*OverY;
}

// The distance clock supplies a nominal foot position. A planted boot
// stays in the previous world frame through a turn or short shove. If
// the body is thrown beyond that reach, the boot has to leave the floor.
// The brief catch step is independent of animation or network sample rate.
inline void Brace(FFootContact& C,const FTransform& Root,int32 Kind,int32 Side,
                  float Dt,float Swing,float Effort,bool bHold,FVector& Boot,FQuat& Turn,
                  double PivotRadius=0.,bool bSettling=false)
{
    const double Sign=Side ? 1. : -1.;
    const bool bSupport=Swing<=0.f || Effort<.00015f;
    if (C.bDown)
    {
        const FVector Local=Root.InverseTransformPosition(C.Anchor);
        const FQuat Relative=Root.GetRotation().Inverse()*C.Heading;
        const FVector Error(Local.X-Boot.X,Local.Y-Boot.Y,0);
        const double Limit=(Kind==1 ? 10. : Kind==2 ? 18. : 12.)*(Side ? 1.18 : .84);
        const double Twist=Relative.AngularDistance(FQuat::Identity);
        // While turning, let the other boot finish its step first where
        // the extra reach does not pull the shins through each other.
        const bool bPivot=bHold && Twist>.09;
        const double Angle=bPivot ? .79 : .43;
        // The wide cast can turn in place through an arc longer than
        // the forward-step tolerance. Allow that arc while supporting
        // the opposite foot, then lift from the actual resting point.
        const double Radius=Twist>.09 ? PivotRadius:0.;
        // Blending into idle or a limp shortens the target stride. Leave
        // the loaded foot where it landed while the weight transfers.
        // Allow a full authored reach plus a little overshoot.
        const double Reach=bSettling ? .4*Gaits[Kind].Cycle:0.;
        const double Limit2=bSettling && bHold ? Reach*Reach:
            bPivot ? FMath::Max(2.45*Limit*Limit,FMath::Square(Angle*Radius)):Limit*Limit;
        const bool bTooFar=Error.SizeSquared2D()>Limit2 || Twist>Angle || Local.Y*Sign<6.;
        if (bSupport && !bTooFar)
        {
            Boot=Local;
            Turn=Relative;
            return;
        }
        C.Release=Error.GetClampedToMaxSize(FMath::Max3(Limit,Radius,Reach));
        C.ReleaseTurn=Relative;
        C.bDown=false;
        if (bSupport) C.Step=1;
    }
    const bool bCatching=C.Step>0;
    if (bCatching)
    {
        const float Duration=(Kind==0 ? .147f : Kind==1 ? .195f : .22f)+(Side ? .045f : 0.f);
        C.Step=FMath::Max(0.f,C.Step-Dt/Duration);
        const float Up=FMath::Sin(UE_PI*C.Step);
        // The trailing heel lags behind. Limit the stretch of a planted
        // leg under a large, single-frame network correction.
        Boot.Z+=Up*(Kind==0 ? 11.f : Kind==1 ? 6.3f : 9.6f);
    }
    const float Hold=bCatching ? Smooth(C.Step) : bSupport ? 0.f : 1.f-Smooth(Swing*1.31f);
    if (Hold>0)
    {
        Boot+=C.Release*Hold;
        Boot.Y=Sign*FMath::Max(6.,Sign*Boot.Y);
        Turn=FQuat::Slerp(FQuat::Identity,C.ReleaseTurn,Hold)*Turn;
    }
    if (C.Step<=0 && (bCatching || bSupport))
    {
        C.Release=FVector::ZeroVector;
        C.ReleaseTurn=FQuat::Identity;
        if (bSupport)
        {
            C.Anchor=Root.TransformPosition(Boot);
            C.Heading=Root.GetRotation();
            C.bDown=true;
        }
    }
}

// All contact geometry stays in model centimetres until the scene asks
// for the world position. Use the same end of the middle talon for a
// directed strike, the fall pose and the bridge to a confirmed hit.
inline FVector ClawPoint(int32 Kind,int32 Side,const FTransform* Bones)
{
    return Bones[ClawL+Side].TransformPosition(Palm(Kind,Side)+Finger(Kind,0).Tip);
}

inline FVector ContactGoal(const FState& State,int32 Kind,int32 Side,const FTransform& Root)
{
    FVector Goal=Root.InverseTransformPosition(State.Contact);
    if(Kind==2) Goal.Y+=(Side ? 1. : -1.)*(State.Surface ? 16. : 9.);
    return Goal;
}

// Only roll forward when the straight limb would run out of travel.
// Plant the shoulder by turning the whole chest around a fixed point.
// The first two species turn about their chest and bladder respectively.
// Both warden shoulders drive together. Its hit zone stays on the head.
inline double Protract(int32 Kind,int32 Side,const FVector& Goal,double Contact,FTransform& ChestPose)
{
    const auto Rig=Landmarks(Kind,Side);
    const FVector Hand=Palm(Kind,Side);
    const double Limit=(Rig.Elbow-Rig.Shoulder).Size()+(Hand-Rig.Elbow).Size()+Finger(Kind,0).Tip.Size();
    const double Gap=FVector::Dist(Goal,ChestPose.TransformPosition(Rig.Shoulder))-Limit;
    const double Intent=Contact*Smooth(float((Gap+7.)/16.));
    if(Intent<=.00001) return 0.;
    const FVector Anchor=Kind==0 ? FVector(19,0,130) :
                         Kind==1 ? FVector(10,33,162) : FVector(0,0,152);
    const FVector Pin=ChestPose.TransformPosition(Anchor);
    const double Pitch=Kind==0 ? -4. : Kind==1 ? 0. : -5.3;
    const double Turn=Kind==0 ? 10.2 : Kind==1 ? 6.8 : 0.;
    const FRotator Tilt(Pitch*Intent,(Side ? -Turn:Turn)*Intent,0);
    ChestPose*=Pivot(Pin,Pin,Tilt.Quaternion());
    return Intent;
}

// Uncurl the wrist toward the forearm under tension, leaving a little
// camber in the hand. The knuckle hinges retain their hooked action.
inline FQuat LineWrist(int32 Kind,int32 Side,FQuat Wrist,const FQuat& Fold,double Intent)
{
    if(Intent<=.00001) return Wrist;
    const FVector Lower=Palm(Kind,Side)-Landmarks(Kind,Side).Elbow;
    const FDigit Nail=Finger(Kind,0);
    const FVector Tip=Wrist.RotateVector(Nail.Root+Fold.RotateVector(Nail.Tip-Nail.Root));
    const FQuat Turn=FQuat::FindBetweenNormals(Tip.GetSafeNormal(),Lower.GetSafeNormal());
    const double Limit=FMath::DegreesToRadians(26.);
    const double Arc=FMath::Max(.01,Turn.GetAngle());
    return FQuat::Slerp(FQuat::Identity,Turn,Intent*FMath::Min(.66,Limit/Arc))*Wrist;
}

// Aim a linked shoulder and forearm through the middle talon. The elbow
// stays on its anatomical side of the chest. A distant target can pull
// an arm straight, but never lengthen it or drag the feet off their marks.
inline void DirectHand(int32 Kind,int32 Side,FTransform* Bones,FVector Target,float Blend)
{
    if (Blend<=.0001f) return;
    const FLimb Rig=Landmarks(Kind,Side);
    FTransform& Upper=Bones[UpperArmL+Side];
    const FVector Base=Upper.TransformPosition(Rig.Shoulder);
    const FVector Elbow=Upper.TransformPosition(Rig.Elbow);
    const FVector Talon=ClawPoint(Kind,Side,Bones);
    const FVector Arm=Elbow-Base, Reach=Talon-Elbow;
    const double A=Arm.Size(), B=Reach.Size();
    if (A<2 || B<2) return;
    const double Sign=Side ? 1. : -1.;
    Target.X=FMath::Max(Base.X+6.,Target.X);
    const FVector To=Target-Base;
    const FVector Axis=To.GetSafeNormal();
    const FVector PoleHint(-.4,Sign,Kind==2 ? .55 : -.38);
    const FVector Pole=(PoleHint-Axis*FVector::DotProduct(PoleHint,Axis)).GetSafeNormal();
    const double Extension=FMath::Clamp(To.Size(),FMath::Abs(A-B)+1.,A+B-.85);
    const double Along=.5*(Extension+(A*A-B*B)/Extension);
    const double Raise=FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
    const FVector UpperGoal=Axis*Along+Pole*Raise;
    const FVector LowerGoal=Axis*Extension-UpperGoal;
    const auto Turn=[Blend](const FVector& Current,const FVector& Goal)
    {
        const FQuat Delta=FQuat::FindBetweenNormals(Current.GetSafeNormal(),Goal.GetSafeNormal());
        return FQuat::Slerp(FQuat::Identity,Delta,double(Blend));
    };
    const FQuat ShoulderTurn=Turn(Arm,UpperGoal);
    Upper*=Pivot(Base,Base,ShoulderTurn);
    const FVector Moved=Base+ShoulderTurn.RotateVector(Arm);
    const auto Lower=Pivot(Elbow,Moved,Turn(Reach,LowerGoal));
    Bones[ForearmL+Side]*=Lower;
    Bones[WristL+Side]*=Lower;
    Bones[ClawL+Side]*=Lower;
}

// Only a timer wrap confirms a landed blow. The final impact can destroy
// a board or knock a player out, so retain the point from the backswing.
inline void Commit(FState& S,const FAim& Aim,float Attack,bool bEngaged,int32 Kind,float Dt)
{
    const bool bLanded=S.bStarted && (bEngaged || S.bAimed) && Attack>.72f && Attack>S.LastAttack+.53f;
    const bool bFollow=Attack>.50f && S.bAimed;
    if (bEngaged && Aim.bTarget && !bFollow)
    {
        S.Contact=Aim.Point;
        S.Surface=Aim.Material;
        S.bAimed=true;
    }
    S.bImpact=bLanded && S.bAimed;
    S.LastAttack=Attack;
    const float Draw=bEngaged && Attack>0 ? Smooth((.17f-Attack)/.164f) : 0.f;
    const float LetGo=Kind==0 ? .88f : Kind==1 ? .75f : .81f;
    const float Hold=Smooth((Attack-LetGo)/(1.f-LetGo));
    const float Pull=S.bAimed ? FMath::Max(Draw,Hold) : 0.f;
    S.FocusWeight=FMath::Max(Pull,S.FocusWeight*FMath::Exp(-20.f*Dt));
    if (S.FocusWeight<.001f && (!bEngaged || !Aim.bTarget))
    {
        S.bAimed=false;
        S.Surface=0;
    }
}

inline void Update(FState& State, int32 Kind, float Dt, float Clock, float DistanceCm,
                   float AttackLeft, float FlashLeft, bool bCrippled, int32 Id, FTransform* Bones,
                   const FTransform* WorldRoot = nullptr, bool bContact = true,const FAim& Aim={})
{
    State.StepSide=INDEX_NONE;
    State.Apron=Aim.Apron;
    const FGait& Gait = Gaits[Kind];
    const float Seed = FMath::Frac(float(Id)*.618034f);
    const float Character = Seed*2.f-1.f;
    const float Lead = Id%3 == 1 ? 1.f : -1.f;
    if (WorldRoot)
    {
        if (State.bTracked)
        {
            const FVector Delta=WorldRoot->InverseTransformVectorNoScale(WorldRoot->GetLocation()-State.LastRoot);
            // A push backwards or to the side is not forward foot travel.
            // Translate its velocity into a brief upper-body check instead.
            const double Seconds=FMath::Max(.006,double(Dt));
            const FQuat DeltaTurn=State.LastFacing.Inverse()*WorldRoot->GetRotation();
            const double HeadingDelta=FMath::UnwindRadians(2.*FMath::Atan2(DeltaTurn.Z,DeltaTurn.W));
            const float Requested=FMath::Clamp(float(HeadingDelta/(Seconds*TurnScale)),-1.f,1.f);
            State.Turning+=(Requested-State.Turning)*(1.f-FMath::Exp(-Dt*14.f));
            const bool bThrown=FlashLeft>0 && Delta.X>Seconds*333.;
            DistanceCm=bThrown ? 0.f : float(FMath::Max(0.,Delta.X));
            const FVector Displaced(Delta.X-DistanceCm,Delta.Y,0.);
            const FVector Response=(Displaced/(Seconds*302.)).GetClampedToMaxSize(1.);
            const float Rate=Response.SizeSquared()>State.Recoil.SizeSquared() ? 28.f : 10.f;
            State.Recoil+=(Response-State.Recoil)*(1.f-FMath::Exp(-Dt*Rate));
        }
        else
        {
            State.Contacts[0]={};
            State.Contacts[1]={};
        }
        State.LastRoot=WorldRoot->GetLocation();
        State.LastFacing=WorldRoot->GetRotation();
    }
    // Slow bodies take short, low steps. Merely advancing a full-size
    // running stride at 6% speed can leave a chilled, wounded runner
    // hanging from one ankle for five seconds. Smooth the incoming
    // distance before shortening the stride, including on remote peers.
    const float Cruise=Kind==0 ? 245.f : Kind==1 ? 182.f : 164.f;
    if (WorldRoot && Dt>0)
    {
        const bool bMoving=DistanceCm>Dt*2.f;
        State.Still=bMoving ? 0.f :
            FMath::Min(.32f,State.Still+Dt);
        if (bMoving)
        {
            const float Span=FMath::Min(.07f,State.Gap+Dt);
            const float V=FMath::Min(2.f,DistanceCm/(Span*Cruise));
            State.Drive+=(V-State.Drive)*(1.f-FMath::Exp(-9.f*Span));
            State.Gap=0.f;
        }
        else State.Gap=State.Still<.07f ? State.Still : 0.f;
    }
    const float Shorten=WorldRoot ? Smooth((.68f-State.Drive)/.64f) : 0.f;
    const float StepSize=1.f-.72f*Shorten;
    const float Cycle=Gait.Cycle*(1.f+.037f*Character)*StepSize;
    const float FootPower=WorldRoot ? (1.f-Smooth((State.Still-.067f)/(.105f+.021f*Kind))) : 1.f;
    Commit(State,Aim,AttackLeft,bContact,Kind,Dt);
    // The immediate head check leads a second, slower compression down
    // through the ribcage and hips. Lighter bones recover before a warden.
    State.AfterHit=FlashLeft>State.LastFlash+.008f ? 0.f : FMath::Min(1.f,State.AfterHit+Dt);
    State.LastFlash=FlashLeft;
    const float Sag=Smooth((State.AfterHit-.015f)/.071f)*
        (1.f-Smooth((State.AfterHit-.086f)/(.105f+.059f*Kind)));
    State.bTracked=WorldRoot!=nullptr;
    const float Shock=WorldRoot ? float(State.Recoil.Size2D()) : 0.f;
    const float Lateral=WorldRoot ? float(State.Recoil.Y) : 0.f;
    const float Ahead=WorldRoot ? float(State.Recoil.X) : 0.f;
    const float Look=WorldRoot ? State.Turning : 0.f;
    const bool bFirst=!State.bStarted;
    if (!State.bStarted)
    {
        State.bStarted = true;
        State.Phase = .14 + Seed*.22 + (Id%2 ? .5 : 0.);
        State.Effort = DistanceCm > .001f ? 1.f : 0.f;
        State.Limp = bCrippled ? 1.f : 0.f;
    }
    // Hold through gaps between network samples. Distance alone winds the
    // cycle, so movement slows immediately under frost or injury.
    State.Phase = FMath::Frac(State.Phase + double(DistanceCm)/Cycle);
    State.Coast = DistanceCm > .001f ? CoastSeconds : FMath::Max(0.f, State.Coast-Dt);
    const float Blend = 1.f-FMath::Exp(-15.f*Dt);
    State.Effort += ((State.Coast > 0 ? 1.f : 0.f) - State.Effort)*Blend;
    State.Limp += ((bCrippled ? 1.f : 0.f) - State.Limp)*Blend;
    const float Move = State.Effort;
    const float Phase = float(State.Phase);
    const float Angle = 2.f*UE_PI*Phase;
    const float Beat = FMath::Cos(Angle)*Move;
    const float Weight = -FMath::Sin(Angle-.12f)*Move;
    const float Load = State.Limp*(.5f + .5f*Weight);
    const float Breath = FMath::Sin(Clock*Gait.Breath*(1.f+.09f*Character) + Seed*2.f*UE_PI);
    const float Rest = 1.f-Move;
    const float Balance = Rest*FMath::Sin(Clock*1.28f+Seed*4.f);
    const float Flinch = Smooth(FlashLeft/.095f);
    // The simulation counts down through the first backswing too. Launch
    // just before contact so the moving hand, not the recovery, meets the hit.
    // If contact is lost before the hit, let the raised arm ease down.
    // A real blow can still finish its follow-through as the victim moves.
    if(bContact) State.Backswing=Smooth(AttackLeft/.19f)*Smooth((.46f-AttackLeft)/.23f)*(1.f-.74f*Move);
    else State.Backswing*=FMath::Exp(-14.f*Dt);
    const float Wind=State.Backswing;
    const float Launch = bContact && AttackLeft > 0 ? Smooth((.165f-AttackLeft)/.15f)*Rest : 0.f;
    const float Impact = FMath::Max(Launch,Smooth((AttackLeft-.70f)/.26f));
    State.Reach += (Impact-State.Reach)*(1.f-FMath::Exp(-29.f*Dt));
    const float Strike = State.Reach;
    const float Transfer = Strike-Wind;
    const float Follow=Smooth((1.03f-AttackLeft)/.24f)*Smooth((AttackLeft-.45f)/.24f);
    const float TwistBack=Kind==0 ? -3.9f*Follow : Kind==1 ? 3.4f*Follow : 0.f;
    const float Footfall = FMath::Cos(Angle-.18f)*Move;
    const float Dip = Gait.Bob*Footfall*Footfall + Load*5.f + Wind*(Kind==0 ? 4.8f : 2.5f)
        + Rest*2.f + Shock*4.5f + (Kind==2 ? 4.3f : 1.5f)*Follow
        + (Kind==0 ? 2.2f : Kind==1 ? 3.7f : 3.2f)*Sag;
    const FVector Shift(3.2f*Transfer-2.f*Ahead, Gait.Sway*Weight-State.Limp*1.5f + Balance*1.7f-2.f*Lateral
        - Lead*Transfer*2.6f, -Dip+.45f*Breath);
    const FVector Centre(0, 0, Gait.HipZ);
    Bones[Pelvis] = Pivot(Centre, Centre+Shift, FRotator(0,5.f*Beat-Lead*Transfer*4.f-4.f*Look,
        -3.f*Weight+4.f*Load-Balance*2.f).Quaternion());

    // Independent shoulder and head compensation keeps the simulated hit
    // volumes close to the visible target, even during a heavy strike.
    const FVector Chest(0, 0, (Gait.HipZ+Gait.NeckZ)*.5f);
    const float Lean = 2.f*Wind + 6.f*Flinch - 2.4f*Sag - 4.f*Strike - 2.5f*Move - Rest*(1.6f+Character)-3.f*Ahead;
    const float Twist = -6.f*Beat + Lead*(9.f*Wind-8.f*Strike+TwistBack)
        + 4.f*Flinch + 2.f*Balance+4.f*Lateral+2.f*Look;
    const FVector ChestDelta(4.f*Strike-3.f*Flinch-1.4f*Sag, Shift.Y*.75, Shift.Z*.66 + Breath*1.15);
    Bones[Torso] = Pivot(Chest, Chest + ChestDelta, FRotator(Lean,Twist,2.f*Weight-3.f*Load+4.f*Lateral).Quaternion());

    // Stabilize the skull independently of the small shoulder drive.
    // The neck and all head landmarks retain the original trajectory.
    const FVector Neck(0, 0, Gait.NeckZ);
    const FVector NeckTarget = Bones[Torso].TransformPosition(Neck);
    const bool Aimed=WorldRoot && State.bAimed && State.FocusWeight>.0001f;
    const int32 Leading=Lead>0.f ? 1:0;
    const double Extend=Aimed ? Protract(Kind,Leading,ContactGoal(State,Kind,Leading,*WorldRoot),
                                           State.FocusWeight,Bones[Torso]) : 0.;

    // A sudden stop throws the loose end forward. A turn pulls it out
    // from the shoulder, then the heavier leather gear catches up. Keep
    // these rotations relative to the attachment, never the arms or IK.
    const float Pace=Dt>.00001f ? FMath::Clamp(DistanceCm/(Dt*TravelScale),0.f,1.7f) : State.Travel;
    if (bFirst || Dt>.25f) State.Travel=Pace;
    const float Surge=(Pace-State.Travel)*FMath::Exp(-5.f*Dt);
    State.Travel+=(Pace-State.Travel)*(1.f-FMath::Exp(-10.f*Dt));
    const float AwayBack=Kind==0 ? 1.f:-1.f;
    const float AwayHip=Kind==2 ? -1.f:1.f;
    const float ClothDrag=Weight-Load*.66f;
    const float Rush=Surge+.65f*Ahead;
    const float PullBack=2.6f*Wind-3.1f*Strike+3.7f*Flinch;
    const float Whip=2.55f*Look+1.4f*Lateral;
    const float ClothPitch=-.85f-.22f*Character-2.95f*State.Travel-3.45f*Rush-.57f*Load+
        1.68f*Beat+.54f*ClothDrag+.39f*Breath+PullBack;
    const float ClothRoll=AwayBack*(.8f+.53f*Move+.65f*Load)+.97f*ClothDrag+.32f*Balance+
        Whip+Lead*(Wind-Strike+.77f*Flinch);
    State.Mantle.Follow({ClothPitch,ClothRoll},Dt,9.2-.85*Kind,12.6-1.25*Kind,bFirst);
    const auto& Back=State.Mantle.Angle;
    const FVector BackPin=DrapePin(Kind);
    const FQuat BackTurn=FRotator(FMath::Clamp(Back.X,-8.5,.65),0.,FMath::Clamp(Back.Y,-3.4,3.4)).Quaternion();
    Bones[Drape]=Pivot(BackPin,BackPin,BackTurn)*Bones[Torso];

    const float StrapPitch=Lead*.33f+Breath*.78f+(Kind==1 ? 7.3f:3.9f)*Beat+
        1.9f*ClothDrag-6.1f*Rush+1.59f*PullBack;
    const float StrapRoll=AwayHip*(1.66f+1.4f*Load)+Balance*1.13f+(Kind==1 ? 2.6f:5.7f)*ClothDrag+
        .84f*Beat+Lead*(1.96f*Transfer-3.28f*Flinch)+1.88f*Whip;
    State.Trinket.Follow({StrapPitch,StrapRoll},Dt,7.9-.79*Kind,16.5-1.5*Kind,bFirst);
    const auto& HipSwing=State.Trinket.Angle;
    const FVector StrapPin=TasselPin(Kind);
    const FQuat StrapTurn=FRotator(FMath::Clamp(HipSwing.X,-9.,9.),0.,FMath::Clamp(HipSwing.Y,-8.,8.)).Quaternion();
    Bones[Tassel]=Pivot(StrapPin,StrapPin,StrapTurn)*Bones[Pelvis];
    // The eyes follow the turn before the weight settles into the hips.
    // The heavy horns turn less so their roots stay near the hit model.
    const float Notice=Look*(Kind==0 ? 13.f : Kind==1 ? 8.f : 4.f);
    const float Tilt=Kind==1 ? 5.3f*Wind-3.8f*Follow : Kind==0 ? -Lead*4.f*Wind : 0.f;
    Bones[Head] = Pivot(Neck, Neck + (NeckTarget-Neck)*.72,
        FRotator(-.45f*Lean - 1.7f*Breath + 8.f*Flinch, -Twist*.27f + 4.f*Balance+Notice,
            -2.f*Weight+4.f*Load+1.5f*Character+Tilt).Quaternion());

    // Nod about the skull, not the base of the neck. This keeps its centre
    // and the horn root close to their authored targets while a large foe
    // looks down. On each landing the jaw hangs behind the head's rebound.
    const FVector Brow = Kind==0 ? FVector(11,0,173) :
                         Kind==1 ? FVector(2.4,-9.7,179.3) : FVector(9,0,247.7);
    const float Plant = Move*FMath::Cos(2.f*Angle-.94f);
    const float Lag = Move*(.5f+.5f*FMath::Cos(2.f*Angle-1.97f));
    const float Nod = (Kind==0 ? 7.f : Kind==1 ? 8.f : 11.f)
        +(Kind==0 ? 2.1f : 1.45f)*Plant+2.7f*Strike-2.4f*Wind+1.3f*Load;
    Bones[Head]=Pivot(Brow,Brow,FRotator(-Nod,0,0).Quaternion())*Bones[Head];
    const float Gape = 1.25f+.92f*Breath+(Kind==0 ? 4.3f : 2.7f)*Lag+
                       5.7f*Wind+11.f*Strike+4.f*Flinch;
    Mandible(Kind,Bones,FRotator(-Gape,0,0).Quaternion());

    const FVector Pin=BeltPin(Kind);
    const float Trail=Move*FMath::Sin(2.f*Angle-1.18f);
    Bones[Hem]=Pivot(Pin,Pin,FRotator((Kind==1 ? -1.f : 1.f)*(5.f*Trail+Move*7.f+5.f*Strike)
                        -8.f*Ahead,2.*Balance-6.f*Look,4.4f*Weight+1.6f*Breath+7.f*Lateral).Quaternion())*Bones[Pelvis];

    for (int32 Side = 0; Side < 2; ++Side)
    {
        const FLimb Rig = Landmarks(Kind, Side);
        const float Sign = Side ? 1.f : -1.f;
        const float P = FMath::Frac(Phase + Side*.5f);
        const float Drag = Side ? State.Limp : 0.f;
        const float Contact = StanceEnd(Kind,Side,0.f);
        const float Stance = StanceEnd(Kind,Side,State.Limp);
        const float U = FMath::Max(0.f, (P-Stance)/(1.f-Stance));
        // During stance dX/dDistance = -1. The swing reclaims a full cycle
        // with matching velocity at both endpoints and a soft toe roll.
        // Injury releases the toe earlier. Moving its original landing
        // position during that blend drags a planted boot back by 5–7 cm.
        const float X = Cycle*(.5f*Contact - P + Smooth(U));
        const float Arc = FMath::Sin(UE_PI*U);
        const float PushOff=Arc*Arc*Move*FootPower*StepSize*StepSize;
        const float Lift=PushOff*(1.f-.79f*Drag)*(Kind==1 && !Side ? .58f : 1.f);
        const float Pitch = Gait.ToePitch*Lift*(2.4f*U-1.34f);
        FVector Boot(X+Rig.Boot.X-Rig.Ankle.X, Rig.Boot.Y+Sign*Lift*(2.f+Kind),
            Rig.SoleHeight + Gait.Lift*Lift*(1.f+Character*.052f));
        FQuat FootTurn=FRotator(Pitch,0,0).Quaternion();
        if (Move*FootPower<.00015f) { Boot.Z=Rig.SoleHeight; FootTurn=FQuat::Identity; }
        if (WorldRoot)
        {
            const bool bDown=State.Contacts[Side].bDown;
            Brace(State.Contacts[Side],*WorldRoot,Kind,Side,Dt,U,Move*FootPower,
                  State.Contacts[1-Side].Step>0,Boot,FootTurn);
            // The stone threshold stays under a destroyed gate. Query the
            // planted world frame to prevent skating up an edge during a turn.
            if (Aim.Apron.Z>0)
                Boot.Z+=ApronLift(Aim.Apron,WorldRoot->TransformPosition(Boot));
            if (!bFirst && !bDown && State.Contacts[Side].bDown)
            {
                State.StepSide=Side;
                State.StepPoint=WorldRoot->TransformPosition(Boot);
                State.StepPoint.Z-=Rig.SoleHeight;
            }
        }
        Bones[FootL+Side] = Pivot(Rig.Boot, Boot, FootTurn);
        SolveLeg(Rig,Side,Bones,FVector(1,.105*Sign,0));

        // Counter-swing from the shoulder, then independently curl the elbow.
        // The runner starts with its upper arms already pitched in opposite directions.
        const float Pump = Sign*FMath::Cos(Angle-.22f)*Move;
        const float Bias = Kind == 0 ? 21.f*Sign : Kind == 1 ? -16.f : 7.f;
        const bool bLead = Sign == Lead;
        const float Pull = (bLead ? 1.f : Kind==2 ? .89f : .5f)*Wind;
        const float Push = (bLead ? 1.f : Kind==2 ? .79f : .53f)*Strike;
        const float Guard = Rest*(1.f-Strike)*(1.f-Wind);
        // A hooked rake, a slow shoulder-first grab and a two-arm blow.
        // The secondary motion fades after the simulated contact and
        // before the next windup. Keep all attack timing in the match.
        const float TrailHand=Follow*(bLead ? 1.f : .54f);
        const float Rake=Kind==0 ? TrailHand : 0.f;
        const float DragHand=Kind==1 ? TrailHand : 0.f;
        const float Smash=Kind==2 ? TrailHand : 0.f;
        const float ArmPitch = Bias + Gait.Swing*Pump + Breath*3.f - 33.f*Pull + 61.f*Push - 19.f*Flinch
            + (bLead ? 7.f : -5.f)*Sag
            + (bLead ? -7.f : 9.f)*Shock
            + Guard*(bLead ? 7.f : -5.f) + Character*3.f+6.f*DragHand-4.f*Rake-9.f*Smash;
        const float OpenElbow=(Kind==0 ? 16.f : Kind==1 ? 15.f : 24.f)*Pull;
        const FQuat ArmTurn = Bones[Torso].GetRotation() *
            FRotator(ArmPitch, -Sign*Push*13.f,
                     Sign*(-OpenElbow+7.f*Flinch+4.f*Rake-5.f*DragHand)).Quaternion();
        const FVector Shoulder = Bones[Torso].TransformPosition(Rig.Shoulder);
        Bones[UpperArmL+Side] = Pivot(Rig.Shoulder, Shoulder, ArmTurn);
        const FVector Elbow = Bones[UpperArmL+Side].TransformPosition(Rig.Elbow);
        const float Curl = (Kind == 0 ? 18.f*Sign : 0.f) - 14.f + 12.f*Pump
            + (Kind==0 ? 50.f : Kind==1 ? 42.f : 87.f)*Pull
            + (Kind==0 ? -10.f : Kind==1 ? -4.f : 9.f)*Push
            + Guard*(bLead ? 27.f : 15.f)-14.f*Rake+11.f*DragHand-9.f*Smash;
        const float Sweep=(Kind==0 ? 31.f : Kind==1 ? 13.f : 8.f)*Pull-17.f*Push
            -23.f*Rake+7.f*DragHand+6.f*Smash;
        const FQuat WristTurn = Bones[Torso].GetRotation() *
            FRotator(Curl + .53f*(ArmPitch-Bias), Sign*Sweep, Sign*(4.f*Flinch-9.f*Pull)).Quaternion();
        Bones[ForearmL+Side] = Pivot(Rig.Elbow, Elbow, WristTurn);

        // Splay before contact, hook the fingers as the hit lands, then
        // draw back the empty palm. The warden seizes with both hands.
        const float Delay=bLead ? 0.f : .048f;
        const float Snare=Smooth((1.055f-AttackLeft-Delay)/.13f)*Smooth((AttackLeft-.5f)/.235f);
        const float Hook=Snare*(bLead || Kind==2 ? 1.f : .42f);
        const float Rattle=Move*FMath::Sin(Angle-.62f)*Sign;
        const float Bend=(Kind==0 ? 13.f : Kind==1 ? 17.f : 24.f)*Push-7.f*Hook+10.f*Pull;
        const FQuat PalmTurn=FRotator(Bend+5.f*Rattle-8.f*Flinch-4.f*Shock,
            Sign*(4.f*Pull-9.f*Push-4.f*Hook),Sign*(6.f*Rattle+13.f*Push-4.f*Guard)).Quaternion();
        const float Unfold=(Kind==0 ? 37.f : 29.f)*Push+18.f*Pull-42.f*Hook;
        const FQuat Fold=FRotator(Unfold+5.f*Breath+8.f*Flinch+6.f*Rattle,0,0).Quaternion();
        const bool Directed=Aimed && (bLead || Kind==2);
        Grasp(Kind,Side,Bones,Directed ? LineWrist(Kind,Side,PalmTurn,Fold,Extend) : PalmTurn,Fold);
        if (Directed)
            DirectHand(Kind,Side,Bones,ContactGoal(State,Kind,Side,*WorldRoot),State.FocusWeight);
    }
}

inline constexpr float FallDuration = 1.12f;

// Swing a loose segment about its existing joint. Keep its far end above
// the floor, including during the transition from a raised striking arm.
inline FTransform LooseArm(const FVector& From, const FVector& To, const FVector& PivotPoint,
                           const FQuat& Initial, FVector Aim, float Release, double Radius)
{
    const FVector Link = To-From;
    const double Length = Link.Size();
    const FVector Original = Initial.RotateVector(Link/Length);
    const FQuat ReleaseTurn = FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Original,Aim),Release);
    const FVector Direction = ReleaseTurn.RotateVector(Original);
    FQuat Swing = ReleaseTurn;
    const double Floor = FMath::Clamp((Radius-PivotPoint.Z)/Length,-1.,.95);
    if (Direction.Z < Floor)
    {
        FVector Level = Direction.GetSafeNormal2D();
        if (Level.IsNearlyZero()) Level = Aim.GetSafeNormal2D();
        const FVector Limited = Level*FMath::Sqrt(1.-Floor*Floor) + FVector::UpVector*Floor;
        Swing = FQuat::FindBetweenNormals(Direction,Limited)*ReleaseTurn;
    }
    return Pivot(From,PivotPoint,Swing*Initial);
}

// Height of the palm needed to clear a splayed or curled hand. Bound
// the round joints by their radii and measure the terminal points exactly.
inline double PalmClearance(int32 Kind,double Sign,const FVector& Down,const FQuat& Curl)
{
    const FVector Pin=Finger(Kind,0).Root;
    const FVector Local=Curl.UnrotateVector(Down);
    const double Bias=FVector::DotProduct(Pin,Down-Local);
    const FVector Thumb=Kind==0 ? FVector(1.2,-7.1*Sign,-10) :
        Kind==1 ? FVector(4,-14*Sign,-10) : FVector(15,-18*Sign,-14);
    const double PalmRadius=Kind==0 ? 7.6 : Kind==1 ? 12.8 : 21.1;
    const double Width=Kind==0 ? 2.1 : Kind==1 ? 3.6 : 6.3;
    double H=FMath::Max(PalmRadius,FVector::DotProduct(Down,Thumb)+.15);
    if (Kind!=0)
    {
        // The outside knuckle plate and inside thumb can both become
        // ground contacts if a limp wrist rolls onto its side.
        const FVector A=Kind==1 ? FVector(-3,-7*Sign,4) : FVector(-8,-11*Sign,8);
        const FVector B=Kind==1 ? Thumb : FVector(9,-22*Sign,-6);
        const FVector Half=(B-A)*.5;
        const double Along=FMath::Square(FVector::DotProduct(Down,Half));
        const double Wide=Kind==1 ? 4. : 7.;
        const double Radius=FMath::Sqrt(Along+Wide*Wide*(1.-Along/Half.SizeSquared()));
        H=FMath::Max(H,FVector::DotProduct(Down,(A+B)*.5)+Radius);
        const double Plate=FMath::Clamp(3.*Down.Y*Sign,0.,1.)*FMath::Clamp(4.*Down.Z+.8,0.,1.);
        H=FMath::Max(H,PalmRadius+.85*Plate);
    }
    if (Kind==2)
        H=FMath::Max(H,FVector::DotProduct(Down,FVector(6,-19*Sign,-3))+5.);
    for (int32 I=-1;I<=1;++I)
    {
        const FDigit F=Finger(Kind,I);
        H=FMath::Max(H,Bias+FVector::DotProduct(Local,F.Joint)+Width);
        H=FMath::Max(H,Bias+FVector::DotProduct(Local,F.Tip)+.16);
        if (Kind==1)
            H=FMath::Max(H,Bias+FVector::DotProduct(Local,F.Joint+FVector(-3,0,-10+3*I*I))+3.35);
        if (Kind==2)
            H=FMath::Max(H,Bias+FVector::DotProduct(Local,F.Joint+FVector(0,0,3))+5.95);
    }
    return H;
}

// Drop from the captured live rotation onto the side of the fallen body.
// Each tapered panel has a bend. The bend can contact the ground before
// the tip. Project both caps up while keeping the fastening on its parent
// unless the body has rolled the fastening itself under the floor.
inline FTransform FallenCloth(const FDropGuide& Guide,const FTransform& Parent,
    const FQuat& Local,const FVector& Away,const FVector& Across,float Release,float Bounce)
{
    FVector Start=Parent.TransformPosition(Guide.Pin);
    const double Height=Guide.Radius+.24;
    Start.Z=FMath::Max(Start.Z,Height);
    FQuat Turn=Parent.GetRotation()*Local;
    const FVector Edge=Guide.Tip-Guide.Pin;
    const FVector Bend=Guide.Mid-Guide.Pin;
    const double Width=Guide.Pin.Y>0. ? .71:-.71;
    const FVector Out=Across*Width-Away*FMath::Sqrt(1.-Width*Width);
    const double Drop=FMath::Clamp((Height+2.*Bounce-Start.Z)/Edge.Size(),-.983,.2);
    const FVector Aim=Out*FMath::Sqrt(1.-Drop*Drop)+FVector::UpVector*Drop;
    const FQuat Spill=FQuat::FindBetweenNormals(Turn.RotateVector(Edge.GetSafeNormal()),Aim);
    Turn=FQuat::Slerp(FQuat::Identity,Spill,Release)*Turn;
    const auto Lift=[&](const FVector& Point)
    {
        const FVector P=Turn.RotateVector(Point);
        if (Start.Z+P.Z>=Height) return;
        const double Length=P.Size();
        const double Z=(Height-Start.Z)/Length;
        FVector Horizon=P.GetSafeNormal2D();
        if (Horizon.IsNearlyZero()) Horizon=Out;
        const FVector Clear=Horizon*FMath::Sqrt(FMath::Max(0.,1.-Z*Z))+FVector::UpVector*Z;
        Turn=FQuat::FindBetweenNormals(P/Length,Clear)*Turn;
    };
    Lift(Bend);
    Lift(Edge);
    return Pivot(Guide.Pin,Start,Turn);
}

// Stateless, in local space. Supply a fresh copy of the last live pose at
// each sample. The impact vector points from the shooter toward the victim.
inline void Fall(float Seconds, int32 Kind, int32 Id, FTransform* Bones,
                 FVector ImpactLocal = FVector::ZeroVector)
{
    if (Seconds <= 0) return;
    const FGait& Gait = Gaits[Kind];
    const float Variation = FMath::Frac(Id*.618034f)*2.f-1.f;
    const float T = FMath::Min(Seconds,FallDuration)*(1.08f-.056f*Kind+.038f*Variation);
    FVector Away = ImpactLocal.GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away = FVector(-1,.55*Variation,0).GetSafeNormal();
    const double Facing = Away.X > 0 ? 1. : -1.;
    const double Yaw = FMath::Atan2(Away.Y*Facing,Away.X*Facing);
    const FVector Across(-Away.Y*Facing,Away.X*Facing,0);
    const float Buckle = Smooth((T-.025f)/.28f);
    const float Tumble = Smooth((T-.16f)/.46f);
    const float Land = Smooth((T-.25f)/.38f);
    const float Kick = Smooth(T/.085f)*(1.f-Smooth((T-.09f)/.31f));
    const float Bounce = Smooth((T-.61f)/.087f)*(1.f-Smooth((T-.70f)/.17f));
    const FVector Centre(0,0,Gait.HipZ);
    const FVector Start = Bones[Pelvis].TransformPosition(Centre);
    const double Floor = Kind == 0 ? 15. : Kind == 1 ? 34. : 30.;
    const double Height = FMath::Lerp(Start.Z-.34*Gait.HipZ*Buckle,Floor,double(Land));
    FVector Hips = Start+Away*(Gait.HipZ*(.055*Kick+.12*Buckle+.46*Tumble))
                        +Across*(Variation*6.*Buckle);
    Hips.Z = Height + 3.*Bounce;
    const FQuat Swivel(FVector::UpVector,Yaw*Tumble);
    const FQuat Roll = Swivel*FQuat(FVector::RightVector,Facing*(.21*Buckle+1.23*Tumble));
    const FQuat Sash=Bones[Pelvis].GetRotation().Inverse()*Bones[Hem].GetRotation();
    const FQuat MantleStart=Bones[Torso].GetRotation().Inverse()*Bones[Drape].GetRotation();
    const FQuat TrinketStart=Bones[Pelvis].GetRotation().Inverse()*Bones[Tassel].GetRotation();
    Bones[Pelvis] = Pivot(Centre,Hips,Roll*Bones[Pelvis].GetRotation());
    const FVector Pin=BeltPin(Kind);
    Bones[Hem]=Pivot(Pin,Pin,FQuat::Slerp(Sash,FQuat::Identity,Land))*Bones[Pelvis];

    // The chest is thrown first. The skull and then the hands settle after
    // the hips hit, with a small rebound appropriate to each body's mass.
    const FVector Chest(0,0,(Gait.HipZ+Gait.NeckZ)*.5f);
    const FVector ChestStart = Bones[Torso].TransformPosition(Chest);
    const FQuat Throw = Swivel*FQuat(FVector::RightVector,Facing*(.22*Kick+.28*Buckle+1.23*Tumble-.08*Bounce));
    FVector ChestAt = Hips+Throw.RotateVector(ChestStart-Start);
    const double RibHeight = Kind == 0 ? 16. : Kind == 1 ? 49. : 51.;
    ChestAt.Z = FMath::Lerp(ChestAt.Z,RibHeight+5.*Bounce,double(Land));
    const FVector Neck(0,0,Gait.NeckZ);
    const FVector NeckGap = Bones[Head].TransformPosition(Neck)-Bones[Torso].TransformPosition(Neck);
    Bones[Torso] = Pivot(Chest,ChestAt,Throw*Bones[Torso].GetRotation());
    Bones[Drape]=FallenCloth(DropGuide(Kind,false),Bones[Torso],MantleStart,Away,Across,
        Smooth((T-.21f)/.64f),Bounce);
    Bones[Tassel]=FallenCloth(DropGuide(Kind,true),Bones[Pelvis],TrinketStart,Away,Across,
        Smooth((T-.27f)/.65f),Bounce);
    const float Lag = Smooth((T-.025f)/.2f)*(1.f-Smooth((T-.57f)/.19f));
    const FQuat HeadRoll = Throw*FQuat(FVector::RightVector,Facing*(-.19*Lag+.12*Bounce));
    const FVector Face = Kind == 0 ? FVector(11,0,173) : Kind == 1 ? FVector(2.4,-9.7,179.3) : FVector(9,0,240.4);
    const FQuat HeadTurn = HeadRoll*Bones[Head].GetRotation();
    FVector FaceAt = Bones[Torso].TransformPosition(Neck) + Throw.RotateVector(NeckGap)
                     + HeadTurn.RotateVector(Face-Neck);
    const float Settle = Smooth((T-.45f)/.28f);
    const double HeadFloor = Kind == 0 ? 20. : Kind == 1 ? 27. : 32.;
    FaceAt.Z = FMath::Max(HeadFloor,FMath::Lerp(FaceAt.Z,HeadFloor+2.*Bounce,double(Settle)));
    const FQuat Mouth=Bones[Head].GetRotation().Inverse()*Bones[Jaw].GetRotation();
    Bones[Head] = Pivot(Face,FaceAt,HeadTurn);
    const FQuat RestJaw=FRotator(-8.-4.*Bounce,0,0).Quaternion();
    Mandible(Kind,Bones,FQuat::Slerp(Mouth,RestJaw,Land));

    for (int32 Side = 0; Side < 2; ++Side)
    {
        const FLimb Rig = Landmarks(Kind,Side);
        const double Sign = Side ? 1. : -1.;
        const float Delay = Side == (Id&1) ? .065f : 0.f;
        const float Slide = Smooth((T-.13f-Delay)/.56f);
        const float Spill = Smooth((T-.21f-Delay)/.54f);
        FTransform& Foot = Bones[FootL+Side];
        FVector BootAt = Foot.TransformPosition(Rig.Boot);
        const double Air=FMath::Max(0.,BootAt.Z-RestHeight(Kind,Sign,Rig.SoleHeight,Foot.GetRotation()));
        const double Toe = Facing > 0 ? -.32 : .84;
        FVector Trail = Hips - Away*(Gait.HipZ*(.78+.08*Sign*Variation))
                      + Across*(Rig.Boot.Y + Sign*(9.+7.*Variation));
        const FQuat RestToe = FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,-Toe);
        const FQuat Turn=FQuat::Slerp(Foot.GetRotation(),RestToe,Slide);
        BootAt=FMath::Lerp(BootAt,Trail,double(Slide));
        // The heel is markedly shorter than the toe. Solve for whichever
        // edge is lowest throughout the roll, preserving initial swing lift.
        BootAt.Z=RestHeight(Kind,Sign,Rig.SoleHeight,Turn)+Air*(1.-Buckle);
        Foot=Pivot(Rig.Boot,BootAt,Turn);
        const FVector Pole = FMath::Lerp(FVector(1,.105*Sign,0),FVector::UpVector+Across*(Sign*.62),double(Tumble));
        SolveLeg(Rig,Side,Bones,Pole);

        const FVector Shoulder = Bones[Torso].TransformPosition(Rig.Shoulder);
        const FVector Hand=Palm(Kind,Side);
        FTransform& Upper = Bones[UpperArmL+Side];
        FTransform& Fore = Bones[ForearmL+Side];
        const FQuat Wrist=Fore.GetRotation().Inverse()*Bones[WristL+Side].GetRotation();
        const FQuat Claw=Bones[WristL+Side].GetRotation().Inverse()*Bones[ClawL+Side].GetRotation();
        const FVector Out = Across*Sign;
        const FVector UpperAim = Out*(.56+.23*Sign*Variation)-Away*.75-FVector::UpVector*.55;
        const FVector ForeAim = Out*.96+Away*(.32*Sign)-FVector::UpVector*.41;
        Upper = LooseArm(Rig.Shoulder,Rig.Elbow,Shoulder,Throw*Upper.GetRotation(),
                         UpperAim.GetSafeNormal(),Spill,Kind == 0 ? 8. : 16.);
        const float Drift = Smooth((T-.32f-Delay)/.60f);
        const FQuat HandTurn=FQuat::Slerp(Wrist,FRotator(3,0,Sign*15).Quaternion(),Drift);
        const FQuat Fold=FQuat::Slerp(Claw,FRotator(-13,0,0).Quaternion(),Drift);
        const FVector Elbow=Upper.TransformPosition(Rig.Elbow);
        const FQuat Rest=Throw*Fore.GetRotation();
        const FVector Aim=ForeAim.GetSafeNormal();
        auto Reach=[&](double FloorZ)
        {
            return LooseArm(Rig.Elbow,Hand,Elbow,Rest,Aim,Drift,FloorZ);
        };
        auto Gap=[&](const FTransform& Candidate)
        {
            const FVector Down=(Candidate.GetRotation()*HandTurn).UnrotateVector(FVector::DownVector);
            return Candidate.TransformPosition(Hand).Z-PalmClearance(Kind,Sign,Down,Fold);
        };
        double Low=Kind==0 ? 7.6 : Kind==1 ? 12.8 : 21.1;
        double High=Kind==0 ? 21. : Kind==1 ? 30. : 44.;
        Fore=Reach(Low);
        if (Fore.TransformPosition(Hand).Z<High && Gap(Fore)<0.)
        {
            // Raising the elbow-to-palm vector rotates the talons too.
            // Find the lowest angle which leaves them just on the ground.
            Fore=Reach(High);
            for (int32 Iteration=0;Iteration<6;++Iteration)
            {
                const double Mid=(Low+High)*.5;
                const FTransform Trial=Reach(Mid);
                if (Gap(Trial)<0.) Low=Mid;
                else { High=Mid; Fore=Trial; }
            }
        }
        Grasp(Kind,Side,Bones,HandTurn,Fold);
    }
}
}
