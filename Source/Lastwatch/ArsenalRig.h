#pragma once

#include "CoreMinimal.h"
#include "Arsenal.h"
#include "GunCycle.h"
#include "SalvageRifle.h"

// Camera-space anchors in centimetres. Model drawings use the Repeater's
// local frame. The full-aim camera looks through Y=16, Z=-7.2 on every gun.
namespace Watch::ArsenalArt
{
enum Joint { Fixed, Palm, Sleeve, Pack, Bolt, Loop, Count };
enum class EFeed { Side, Base, Cylinder, Break, None };

struct FSockets
{
    // Port is the mouth of the feed. PackGrip is where the supporting hand
    // closes around the removable part in its fully seated position.
    FVector grip{19,16,-14}, support{49,12,-19}, wrist{44,10,-23.4}, elbow{17,-9,-39};
    FVector muzzle{82,16,-14}, port{35.2,10.7,-14.3}, packGrip{35.2,6.45,-17.9};
    FVector pivot{35.9,16,-17.4}, boltDelta{-4.3,0,0};
    FRotator primaryFrame=FRotator::ZeroRotator;
    FRotator supportFrame=FRotator::ZeroRotator;
    FRotator packFrame=FRotator::ZeroRotator;
    EFeed feed=EFeed::Side;
    // A flat armory plate lays the item out without the wearer's hands.
    bool held=true;
};

struct FArmPose
{
    FTransform Palm=FTransform::Identity, Sleeve=FTransform::Identity;
    FTransform Digits=FTransform::Identity, Knuckles=FTransform::Identity;
    FTransform Thumb=FTransform::Identity, Trigger=FTransform::Identity;
    FTransform Pack=FTransform::Identity, Bolt=FTransform::Identity, Loop=FTransform::Identity;
    FTransform Swing=FTransform::Identity;
    bool bCartridge=false;
};

// A small presentation-only latch. Finishing a seam or looking past it
// must not turn the blade through the user's hands halfway into a blow.
struct FPickTurn
{
    float Turn=0, Previous=0;
    bool bPick=false, bCommitted=false;

    float Update(float Dt,bool bEquipped,bool bMine,float Swing,float Delay)
    {
        if (!bEquipped)
        {
            *this={};
            return 0.f;
        }
        const bool bStrike=Swing>0 && Swing<.72f;
        if (!bStrike || !bCommitted || Previous>Swing+.15f) bPick=bMine;
        bCommitted=bStrike;
        Previous=Swing;
        const float Delta=FMath::Max(0.f,Dt)/.243f;
        Turn=FMath::Clamp(Turn+(bPick ? Delta : -Delta),0.f,1.f);
        if (bStrike)
        {
            // React to a click on the very first frame in reach. Seat
            // the correct side under both gloves before the 130 ms hit.
            const float Time=Swing*(Delay>.2f ? Delay : Arsenal::get(12).delay);
            const float Seat=FMath::Min(1.f,Time/.113f);
            Turn=bPick ? FMath::Max(Turn,Seat) : FMath::Min(Turn,1.f-Seat);
        }
        return Turn*Turn*(3.f-2.f*Turn);
    }
};

constexpr float PickX=350.f, PickZ=213.f;
inline constexpr float ContactTime=.13f;

namespace Mounts
{
inline FVector point(float X,float Y,float Z)
{
    return FVector(.1*X,16.+.1*Y,-14.+.1*Z);
}

inline FTransform around(FVector At,FRotator Angles,FVector Shift=FVector::ZeroVector)
{
    const FQuat Q=Angles.Quaternion();
    return FTransform(Q,At-Q.RotateVector(At)+Shift);
}

inline float ease(float A,float B,float T)
{
    const float V=FMath::Clamp((T-A)/(B-A),0.f,1.f);
    return V*V*(3.f-2.f*V);
}

// Right glove on the shaft of an axe, blade, pike or hammer. The forearm
// is a separate group so the elbow can remain below the view during cuts.
inline FVector rightWrist(const FSockets& S)
{
    return S.grip+S.primaryFrame.RotateVector(FVector(-5.2,5.2,-3.8));
}

inline FVector shootingWrist(const FSockets& S)
{
    if (S.feed==EFeed::Side) return FVector(18.7,21.4,-26.7);
    return S.grip+S.primaryFrame.RotateVector(FVector(-4.4,4.9,-3.3));
}

inline FVector handle(const FSockets& S,float X,float Y=0,float Z=0)
{
    return S.support+S.primaryFrame.RotateVector(FVector(.1*X,.1*Y,.1*Z));
}

inline float reach(int Id)
{
    return Id==12 ? 482.f : Id==13 ? 687.f : Id==14 ? 1020.f : 536.f;
}

inline void melee(FSockets& S,int Id)
{
    S.feed=EFeed::None;
    S.grip=FVector(34,23,-21);
    float Spacing=208;
    switch (Id)
    {
        case 12: S.primaryFrame=FRotator(43,-4,31); break;
        case 13: S.grip=FVector(41,22,-14.5); S.primaryFrame=FRotator(33,1,23); Spacing=-91; break;
        case 14: S.primaryFrame=FRotator(17,-5,17); Spacing=302; break;
        default: S.primaryFrame=FRotator(40,1,26); Spacing=225; break;
    }
    // Preserve the tool drawing's origin and impact path. The left hand now
    // owns that anchor and the right takes the second station on the haft.
    S.support=S.grip;
    S.grip=handle(S,Spacing);
    S.supportFrame=S.primaryFrame;
    S.muzzle=handle(S,reach(Id),0,Id==13 ? 86.f : 0.f);
    S.pivot=Id==12 ? handle(S,444,0,-151) :
            Id==13 ? handle(S,531,0,4) :
            Id==14 ? handle(S,1000) : handle(S,491,0,-127);
    S.boltDelta=FVector::ZeroVector;
}
} // namespace Mounts

inline FSockets sockets(int Id,int Barrel=0)
{
    using Mounts::point;
    FSockets S;
    if (!Arsenal::valid(Id) || Id==0)
    {
        S.muzzle.X=SalvageRifle::muzzleX(Barrel);
        return S;
    }
    if (Arsenal::melee(Id)) Mounts::melee(S,Id);
    else
    {
        // Barrel tips double as the muzzle flash origins.
        constexpr float Lengths[]={820,941,882,621,655,686,850,802,821,663,704,685};
        const bool bPistol=Id>=3 && Id<=5;
        const bool bCompact=Id>=9;
        const float Extra=Barrel==1 ? (bPistol?98.f:bCompact?126.f:153.f)
                         : Barrel==2 ? (bPistol?-51.f:bCompact?-74.f:-113.f) : 0.f;
        S.muzzle=point(Lengths[Id]+Extra,0,0);
        S.feed=EFeed::Base;
        S.packFrame=FRotator(90,0,0);
        S.primaryFrame=FRotator(-12,0,0);
        if (Id<=2)
        {
            S.grip=point(271,0,-84);
            S.support=point(Id==1?546:533,0,-31);
            S.port=point(397,0,-53);
            S.packGrip=point(397,0,-121);
            S.pivot=point(323,0,-43);
            S.boltDelta=FVector(Id==1?-5.4:-3.9,0,0);
        }
        else if (bPistol)
        {
            S.grip=point(389,0,-83);
            // Cup the bottom of the firing hand, ahead of its fingers.
            S.support=point(434,-20,-118);
            S.supportFrame=FRotator(51,-8,0);
            S.port=point(373,0,-154);
            S.packGrip=point(370,0,-166);
            S.packFrame=FRotator(78,0,0);
            S.pivot=point(361,0,7);
            S.boltDelta=FVector(-3.1,0,0);
            if (Id==5)
            {
                S.feed=EFeed::Cylinder;
                S.port=point(431,0,-12);
                S.packGrip=point(412,0,-12);
                S.packFrame=FRotator(7,19,-12);
                S.boltDelta=FVector(-.5,-8.4,-1.3);
            }
        }
        else if (Id<9)
        {
            S.feed=EFeed::Break;
            S.grip=point(268,0,-75);
            S.support=point(549,0,-43);
            S.port=point(378,0,0);
            // Approach the shell rims obliquely, with wrist and forearm
            // off to the left of the exposed breech.
            S.packGrip=point(374,-8,-17);
            S.packFrame=FRotator(24,45,13);
            S.pivot=point(462,0,-42);
            S.boltDelta=FVector::ZeroVector;
        }
        else
        {
            S.grip=point(289,0,-84);
            S.support=point(515,0,-37);
            S.port=point(403,0,-58);
            S.packGrip=point(403,Id==11 ? -42 : 0,Id==11?-147:-149);
            S.pivot=point(341,0,-43);
            S.boltDelta=FVector(-2.8,0,0);
        }
    }
    S.wrist=S.support+S.supportFrame.RotateVector(FVector(-5.2,-5.2,-3.8));
    return S;
}

// Local centimetres on the right of the action. For retained rounds the
// point is the actual shell rim in the pack's *rest* space. Apply the
// animated Pack before Grip when releasing those during a reload.
inline FVector ejectionPort(int Id,int Chamber=0)
{
    using Mounts::point;
    const int I=FMath::Max(0,Chamber);
    switch (Id)
    {
        case 0: return point(352,31,8);
        case 1: return point(386,35,5);
        case 2: return point(389,36,4);
        case 3: return point(451,29,14);
        case 4: return point(455,33,14);
        case 5:
        {
            const float Angle=(I%6)*1.04719755f;
            return point(428.2f,21*FMath::Cos(Angle),-12+21*FMath::Sin(Angle));
        }
        case 6: return point(375.3f,I%2 ? -19.5f : 19.5f,0);
        case 7:
        {
            const float Angle=(I%5)*1.2566371f;
            return point(371,18*FMath::Cos(Angle),18*FMath::Sin(Angle));
        }
        case 8: return point(375.3f,19.f*(1-I%3),I%3==1 ? -18.f : 12.f);
        case 9: return point(395,35,4);
        case 10:return point(392,33,1);
        case 11:return point(405,38,3);
        default:return FVector::ZeroVector;
    }
}

// The spare feed changes hands at the belt, out of view. The scene
// hides both the pack and its children during this whole interval.
inline constexpr float BeltStart=.356f, BeltEnd=.402f;

// Split the authored feed once when equipping. Six sockets are sufficient
// for either the individual chambers, or a top round and five witness marks.
// The supports, magazine shoes and dark empty holes stay with the pack.
inline void separate(int Id,Brush& PackArt,Brush* Rounds)
{
    if (!Rounds) return;
    for (int I=0; I<6; ++I) Rounds[I].pieces.clear();
    if (!Arsenal::valid(Id) || !Id || Arsenal::melee(Id)) return;
    const FSockets S=sockets(Id);
    int Marks=0;
    auto Socket=[&](const Piece& P)
    {
        const FVector At(100.*P.x,100.*P.y,100.*P.z);
        if (GunCycle::retained(Id))
        {
            // Both hinged guns were drawn left to right, while cases
            // come out from the right. Match their physical bores.
            if (Id==7 && !P.glow) return -1; // removable canister
            for (int I=0; I<Arsenal::get(Id).magazine; ++I)
            {
                const FVector Rim=ejectionPort(Id,I);
                if (FMath::Abs(Rim.Y-At.Y)+FMath::Abs(Rim.Z-At.Z)<.01) return I;
            }
            return -1;
        }
        // In each straight magazine the witness marks were drawn from
        // bottom to top. The spring pushes the remaining rounds upwards.
        if (Id==3 || Id==4)
        {
            const FVector Local=S.primaryFrame.UnrotateVector(At-S.packGrip);
            if (FMath::Abs(Local.Z-11.9)<.01) return 0;
            if (FMath::Abs(Local.Y+1.7)<.01) return 4-Marks++;
        }
        else
        {
            const double Lip=Id<3 ? -18.2 : Id==11 ? -18.3 : -17.7;
            if (FMath::Abs(At.Z-Lip)+FMath::Abs(At.Y-16.)<.01) return 0;
            if (Id==11) return P.glow ? ++Marks : -1; // rotary indicators
            if (Id<3 && FMath::Abs(At.Y-13.7)<.01) return 5-Marks++;
            if (Id>=9 && FMath::Abs(At.Y-13.5)<.01) return 4-Marks++;
        }
        return -1;
    };
    std::size_t Kept=0;
    for (const Piece& P : PackArt.pieces)
    {
        const int Index=Socket(P);
        if (Index>=0 && Index<6) Rounds[Index].pieces.push_back(P);
        else PackArt.pieces[Kept++]=P;
    }
    PackArt.pieces.resize(Kept);
}

inline bool loaded(int Id,int Index,int Ammo,float Reload)
{
    if (!Arsenal::valid(Id) || !Id || Arsenal::melee(Id) || Index<0 || Index>=6) return false;
    const int Capacity=Arsenal::get(Id).magazine;
    const int Remaining=Reload>=.5f*(BeltStart+BeltEnd) ? Capacity : FMath::Clamp(Ammo,0,Capacity);
    if (GunCycle::retained(Id))
    {
        // The live chambers travel with the hand. Spent brass separates
        // at the same instant as the physical cases appear. Cinder pockets
        // instead lose their glow as soon as the charge is spent.
        const bool Seated=Id!=7 && Reload<GunCycle::OpenAction;
        return Index<Capacity && (Seated || Index>=Capacity-Remaining);
    }
    if (!Index) return Remaining>0;
    const int Marks=Id<3 ? 5 : 4;
    return Index<=Marks && Remaining*Marks>(Index-1)*Capacity;
}

namespace Mounts
{
// The wrist resists the initial extraction, relaxes once the weight
// leaves, then offers the port to the returning hand. These shifts act on
// the entire assembly before solving for either sleeve or the belt.
inline void present(int Id,float R,FVector& Shift,FRotator& Turn)
{
    const EFeed Feed=sockets(Id).feed;
    if (Feed==EFeed::None) return;
    const bool Side=Feed==EFeed::Side;
    const bool Down=Feed==EFeed::Base;
    const bool Short=Down && Arsenal::get(Id).family==Arsenal::Family::Pistol;
    auto Reach=[R](float A,float Peak,float B)
    {
        return ease(A,Peak,R)*(1.f-ease(Peak,B,R));
    };
    const float Resistance=Side ? Reach(.175f,.262f,.333f) : Reach(.135f,.224f,.307f);
    const float Released=Side ? Reach(.258f,.409f,.56f) : Reach(.22f,.382f,.551f);
    const float Guide=Side ? Reach(.435f,.551f,.619f) : Reach(.39f,.511f,.593f);
    const float Seated=Side ? Reach(.579f,.618f,.691f) : Reach(.541f,.593f,.689f);
    const float Recover=Reach(.72f,.802f,.919f);
    const float EaseOut=Side ? 1.f : Feed==EFeed::Break ? .59f : .81f;
    Shift+=FVector(
        1.06f*Resistance+.38f*Released-.36f*Guide-.57f*Seated+.42f*Recover,
        -.69f*Resistance+.81f*Released-.54f*Guide+.21f*Seated-.35f*Recover,
        .32f*Resistance-1.13f*Released+.48f*Guide+.21f*Seated-.31f*Recover)*EaseOut;
    Turn.Pitch+=EaseOut*(-.89f*Resistance-1.81f*Released+.74f*Guide-.63f*Seated+.57f*Recover);
    Turn.Yaw+=EaseOut*(-1.23f*Resistance+.81f*Released-.73f*Guide+.38f*Seated-.45f*Recover);
    Turn.Roll+=EaseOut*(2.36f*Resistance-2.67f*Released+1.85f*Guide-1.43f*Seated+1.05f*Recover);
    if (!Down) return;
    // A bottom-fed magazine needs space below the hand, especially on a
    // short grip. Roll the well outward until the new catch has seated,
    // then lower it again before the fingers pass over the slide.
    const float Present=ease(.025f,.196f,R)*(1.f-ease(.572f,.747f,R));
    Shift+=FVector(Short ? 4.2 : 3.15,.74,Short ? 9.15 : 6.85)*Present;
    Turn.Pitch-=(Short ? 3.6f : 3.25f)*Present;
    Turn.Yaw+=(Short ? 2.1f : 1.65f)*Present;
    Turn.Roll+=(Short ? 22.f : 17.f)*Present;
}

// Sleeve geometry runs from the origin down local -X. The cuff belongs
// to the hand. Only the cloth between cuff and elbow changes length.
inline FTransform sleeve(FVector Wrist,FVector Elbow)
{
    const FVector Axis=Elbow-Wrist;
    const FQuat Turn=FQuat::FindBetweenNormals(FVector(-1,0,0),Axis.GetSafeNormal());
    return FTransform(Turn,Wrist,FVector(FMath::Max(.45,Axis.Size()/42.),1,1));
}

inline FTransform mix(const FTransform& A,const FTransform& B,float T)
{
    return FTransform(FQuat::Slerp(A.GetRotation(),B.GetRotation(),T),
                      FMath::Lerp(A.GetTranslation(),B.GetTranslation(),double(T)));
}

// Model-space pivots. The finger root and second joint are common lines
// through the four knuckles, expressed in centimetres from the grip.
inline const FVector RootJoint(0,-1.85,-3.4);
inline const FVector TipJoint(0,2.7,-2.7);
inline const FVector ThumbJoint(-1.9,-4.3,-1.7);
inline const FVector IndexJoint(1.4,2.6,2.8);
inline const FVector RearJoint(0,1.85,-3.4);

inline FTransform localTurn(const FTransform& Frame,FVector At,FRotator Turn)
{
    // Transform the pin and rotation into model space before applying
    // the parent's motion. The render groups are all siblings.
    const FQuat Axes=Frame.GetRotation();
    const FQuat Q=Axes*Turn.Quaternion()*Axes.Inverse();
    const FVector Pin=Frame.TransformPosition(At);
    return FTransform(Q,Pin-Q.RotateVector(Pin));
}

inline void fingers(FArmPose& Out,const FSockets& S,float Release,float Fan,
                    float ThumbLift,float TriggerTurn)
{
    const FTransform Frame(S.supportFrame,S.support);
    Out.Knuckles=localTurn(Frame,RootJoint,FRotator(0,0,Release))*Out.Palm;
    Out.Digits=localTurn(Frame,TipJoint,FRotator(0,0,Fan))*Out.Knuckles;
    Out.Thumb=localTurn(Frame,ThumbJoint,FRotator(.61f*ThumbLift,-ThumbLift,0))*Out.Palm;
    const FTransform Rear(S.primaryFrame,S.grip);
    Out.Trigger=S.feed==EFeed::None ?
        localTurn(Rear,RearJoint,FRotator(0,0,TriggerTurn)) :
        localTurn(Rear,IndexJoint,FRotator(.16f*TriggerTurn,TriggerTurn,0));
}

// Move the actual cutting edge, clapper or pike tip through the reticle
// at 130 ms. Faster handling shortens recovery, never the wind-up.
inline FTransform strike(const FSockets& S,int Id,float Phase,float Delay,float Pick=0.f,float Resistance=0.f)
{
    if (Phase<=0 || Phase>=1) return FTransform::Identity;
    const bool bPike=Id==14, bSaber=Id==13, bHammer=Id==15;
    const float Hit=ContactTime/(Delay>.2f ? Delay : Arsenal::get(Id).delay);
    // The short pick reaches down behind the support glove in projection.
    // Cant both wrists outward on the downstroke so the point stays in
    // view, and carry the same arc into the arrested follow-through.
    const FVector Hand=bPike ? FVector(58,8,-14) : bHammer ? FVector(47,8,-18) :
                       bSaber ? FVector(51,5,-12) : FVector(46,6+8*Pick,-16);
    const FVector Edge=S.pivot-S.support;
    const double Forward=FMath::Sqrt(FMath::Max(1.,Edge.SizeSquared()-Hand.Y*Hand.Y-Hand.Z*Hand.Z));
    const FVector Ray(Forward,-Hand.Y,-Hand.Z);
    const FQuat Contact=FQuat::FindBetweenNormals(Edge.GetSafeNormal(),Ray.GetSafeNormal());
    const FQuat Ready=FRotator(bPike ? -3 : 9,bPike ? 2 : 11,bSaber ? -11 : 5).Quaternion();
    const FVector Pull=bPike ? FVector(-4,1,0) : FVector(-1.5,3,1.5);
    const float Wind=ease(0,.31f*Hit,Phase);
    const float Recover=ease(1.69f*Hit,1,Phase);
    FQuat Q=FQuat::Slerp(FQuat::Identity,Ready,Wind);
    FVector At=S.support+Pull*Wind;
    if (Phase>=.31f*Hit)
    {
        const FQuat End=FRotator(bPike ? -2 : bSaber ? -11 : -25,
                                 bPike ? -2 : bSaber ? -42 : -22,bPike ? 4 : -14).Quaternion();
        const FVector Finish=bPike ? FVector(56,6,-14) : bSaber ? FVector(42,-12,-17) :
                             bHammer ? FVector(41,-5,-26) : FVector(43,-7+13*Pick,-21);

        // Two cubic arcs meet at the contact pose. A single tangent carries
        // the wrist through a miss. Express angular motion around Contact to
        // keep the same angular velocity there as well. A thrust nearly stops.
        const float U=FMath::Clamp((Phase-Hit)/(.69f*Hit),-1.f,1.f);
        const float D=FMath::Abs(U);
        const double Weight=U*FMath::Square(1.f-D);
        const FVector Ahead=S.support+Pull;
        const FVector From=(Ready*Contact.Inverse()).ToRotationVector();
        const FVector To=End.ToRotationVector();

        // Only a confirmed impact shortens the follow-through. Flex against
        // resistance, then relax without discontinuities at either end.
        const double Stop=.8*FMath::Clamp(Resistance,0.f,1.f)*ease(.03f,.64f,U);
        const double Flex=Stop*16.*FMath::Square(D*(1.f-D));
        const double Travel=ease(0,1,D)*(1.-Stop);
        At=FMath::Lerp(Hand,U<0 ? Ahead : Finish,Travel)
            +(Finish-Ahead)*(Weight*(bPike ? .08 : bSaber ? .72 : .68))
            +(bPike ? FVector(-3,.4,-.6) : FVector(-2,1.4,1.2))*Flex;
        const FVector Turn=(U<0 ? From : To)*Travel+(To-From)*(Weight*(bPike ? .06 : .60))
            +FVector(0,-.045,.035)*Flex;
        Q=FQuat::MakeFromRotationVector(Turn)*Contact;
    }
    Q=FQuat::Slerp(Q,FQuat::Identity,Recover);
    At=FMath::Lerp(At,S.support,double(Recover));
    At.Z-=6.*FMath::Sin(UE_PI*Recover);
    return FTransform(Q,At-Q.RotateVector(S.support));
}

inline void longGrip(FArmPose& Out,const FSockets& S,int Id,float Phase,float Clock,
                     const FTransform& Grip,float Delay,float PickBlend=0.f,float Resistance=0.f)
{
    const float Flip=Id==12 ? FMath::Clamp(PickBlend,0.f,1.f) : 0.f;
    const float Loose=4.f*Flip*(1.f-Flip);
    const FTransform Shaft(S.primaryFrame,S.support);
    const FTransform Roll=Flip>0 ? localTurn(Shaft,FVector::ZeroVector,FRotator(0,0,180.f*Flip)) :
        FTransform::Identity;
    FSockets Tool=S;
    if (Flip>0)
    {
        const FVector Tip=Roll.TransformPosition(handle(S,PickX,0,PickZ));
        Tool.pivot=FMath::Lerp(S.pivot,Tip,double(Flip));
    }
    Out.Swing=strike(Tool,Id,Phase,Delay,Flip,Resistance);
    FTransform Held=Out.Swing*Grip;
    // Cancel view bob and turn drag around contact. Follow the intended
    // arc to keep the tip moving through a miss.
    const float Hit=ContactTime/(Delay>.2f ? Delay : Arsenal::get(Id).delay);
    const float Align=ease(Hit*.35f,Hit,Phase)*(1.f-ease(Hit,Hit*1.68f,Phase));
    if (Align>0.f)
    {
        const FVector Edge=Held.TransformPosition(Tool.pivot);
        const FVector Ideal=Out.Swing.TransformPosition(Tool.pivot);
        const FQuat Aim=FQuat::FindBetweenNormals(Edge.GetSafeNormal(),Ideal.GetSafeNormal());
        Held*=FTransform(FQuat::Slerp(FQuat::Identity,Aim,Align));
        Out.Swing=Held*Grip.Inverse();
    }
    if (Flip>0)
    {
        // Counter-rotate both gloves about the same centreline. Small
        // opposing wrist motions roll the wood between the opening fingers.
        Out.Swing=Roll*Out.Swing;
        Held=Roll*Held;
        Out.Palm=localTurn(Shaft,FVector::ZeroVector,FRotator(0,0,-180.f*Flip+11.f*Loose));
        Out.Bolt=localTurn(Shaft,FVector::ZeroVector,FRotator(0,0,-180.f*Flip-8.f*Loose));
    }
    const FVector Rear=Id==12 ? Out.Bolt.TransformPosition(rightWrist(S)) : rightWrist(S);
    Out.Loop=sleeve(Rear,Held.InverseTransformPosition(FVector(16,34,-41)));
    // Keep both gloves wrapped around the same shaft throughout the arc.
    // The guide hand slides down a little as the pike lunges forward.
    if (Id==14)
        Out.Palm=FTransform(S.primaryFrame.RotateVector(FVector(7.*FMath::Sin(UE_PI*Phase),0,0)));
    const FVector At=Out.Palm.TransformPosition(S.wrist);
    Out.Sleeve=sleeve(At,Held.InverseTransformPosition(S.elbow));
    const float Air=FMath::Sin(UE_PI*Phase);
    const float Flutter=FMath::Sin(4.1f*Clock+Id);
    if (Id!=12) Out.Bolt=around(S.pivot,FRotator(.36f*Flutter,0,0));
    const float Slide=Id==14 ? Air*(1.f-Align) : 0.f;
    fingers(Out,S,3.f*Slide-1.8f*Align+8.f*Loose,6.f*Slide-2.f*Align+21.f*Loose,
            4.f*Slide-2.8f*Align+9.f*Loose,3.2f*Align-1.5f*Air-7.f*Loose);
    if (Id==12) Out.Trigger*=Out.Bolt;
}

// The same knuckle and thumb contact on a tab applies when cycling a live
// bolt and when closing it on a new magazine. Positions are the actual
// outboard controls from the weapon drawings.
inline FTransform tabGrip(int Id,const FTransform& Bolt)
{
    // Two fingertip pads support the ball from below while the thumb
    // closes over its opposite side. The pinched glove wraps around a
    // narrower grip than the wooden fore-end.
    if (Id==1) return FTransform(FRotator(-4,7,45),point(351,-70,-3))*Bolt;
    const bool bPistol=Id==3 || Id==4;
    const FVector Handle=bPistol ? point(405,-84,9) :
        Id==2 ? point(358,-75,10) : point(356,-75,15);
    const FRotator Angle=bPistol ? FRotator(3,8,16) : FRotator(-4,10,11);
    return FTransform(Angle,Handle)*Bolt;
}

inline void reloadPose(FArmPose& Out,const FSockets& S,int Id,float R,float Action,
                       const FTransform& Grip,float Cycle=-1.f,float ShotAge=1.f,float Run=0.f,
                       bool bEmpty=false,int Spent=-1)
{
    const bool bBox=S.feed==EFeed::Base;
    const bool bBreak=S.feed==EFeed::Break;
    const bool bPistol=Id>=3 && Id<=5;
    const bool bManual=Id==1;
    const bool bIndex=Id==5 && Spent>=0;
    const float Open=ease(.053f,.172f,R)*(1-ease(.708f,.838f,R));
    // On the last Saltglass round the hand first releases the empty case.
    // The magazine waits in the well until the hand has reached it.
    const bool bWaitForCase=bManual || bIndex;
    const float ClearAt=bWaitForCase ? .289f : .272f;
    // Square the load to its socket before advancing. The magazine glides
    // most of the way in, then the heel of the hand drives past the catch.
    const float Insert=bBox ? .83f*ease(.514f,.565f,R)+.17f*ease(.566f,.59f,R)
                            : ease(.514f,.59f,R);
    const float Pull=ease(bWaitForCase ? .228f:.172f,ClearAt,R)*(1.f-Insert);
    const float Refill=ease(BeltEnd,.514f,R);
    const float Away=ease(ClearAt,BeltStart,R)*(1.f-Refill);
    const float Carry=ease(.028f,.16f,R)*(1-ease(.607f,.792f,R));
    const float Rack=ease(.684f,.742f,R)*(1-ease(.756f,.817f,R));
    // A finger closes at ignition. A manual bolt can stay locked for
    // several more frames before it moves and releases the empty case.
    // The last shot starts the reload on the same tick. Allow the spent
    // case to clear the moving action before the later, hand-driven rack.
    float Kick=R>0.f ? FMath::Max(Rack,Cycle) : (Cycle>=0.f ? Cycle : Action);
    // An empty self-loading pistol locks back. A dry marksman's rifle
    // waits open too. The hand returns to the catch after seating the new
    // magazine and follows the steel forward, with no second extraction.
    if (bBox && bEmpty && (bPistol || Id==1) && ShotAge>=GunCycle::timing(Id).rear)
        Kick=FMath::Max(Kick,1.f-ease(.756f,.817f,R));
    if (bBreak)
    {
        Out.Bolt=around(S.pivot,FRotator(-37*Open,0,0));
        Out.Loop=around(S.pivot,FRotator(-18*Open,0,0));
    }
    else if (!bBox)
    {
        Out.Bolt=around(S.port,FRotator(0,0,(bIndex ? 0.f:12*Kick)-9*Open),S.boltDelta*Open);
        Out.Loop=around(S.pivot,FRotator(-26*Kick-11*Open,0,0));
    }
    else
    {
        Out.Bolt=FTransform(S.boltDelta*Kick);
        Out.Loop=around(S.pivot,FRotator((bPistol?-18.f:14.f)*Kick,0,0));
    }

    // Carry a real seated magazine or shell set. Its removal, substitution
    // below the view and insertion are all driven from the same contact.
    const FTransform Socket=bBox ? FTransform::Identity : Out.Bolt;
    const FVector Seated=Socket.TransformPosition(S.packGrip);
    const float Clearance=bPistol ? 14.f : 16.f;
    const FVector Draw=bBox ? S.packFrame.RotateVector(FVector(-Clearance,0,0)) :
                             Socket.TransformVector(FVector(-9.8,0,0));
    const FVector Belt=Grip.InverseTransformPosition(FVector(33,-12,-61));
    // Tuck a partially used box closer on the way down. Lead the fresh
    // load with the wrist, with no lateral drift while inside the well.
    const float Arc=4.f*Away*(1.f-Away);
    const float Guide=Refill>0.f ? Arc : 0.f;
    const FVector Bow=Refill>0.f ? FVector(2.6,-1.6,1.8) : FVector(bBox && !bEmpty ? -1.6 : 0.,-2.5,.7);
    // On a break action the cartridge rims must pass to the left of the
    // receiver before descending to the belt. Wait for the longest shell
    // to clear the tube, then reverse that arc before chambering.
    const float Around=bBreak ? 13.f*ease(.70f,1.f,Pull)*(1.f-ease(.17f,.94f,Away)) : 0.f;
    const FVector At=FMath::Lerp(Seated+Draw*Pull,Belt,double(Away))+Bow*Arc-FVector(0,Around,0);
    const FQuat Turn=FRotator(-13*Away+6*Guide,-26*Away-5*Arc,11*Away+8*Guide).Quaternion()*Socket.GetRotation();
    Out.Pack=FTransform(Turn,At-Turn.RotateVector(S.packGrip));
    Out.bCartridge=R<BeltStart || R>BeltEnd;
    const FTransform Rest(S.supportFrame,S.support);
    const FTransform Held=FTransform(S.packFrame,S.packGrip)*Out.Pack;
    const FTransform Wood=bBreak ? Rest*Out.Bolt : Rest;
    FTransform Hand=mix(Wood,Held,Carry);
    Hand.AddToTranslation(FVector(0,bBreak ? -10. : -7.,-3.5)*FMath::Sin(UE_PI*Carry));
    float Tab=0.f, Opening=0.f;
    if (bManual && R<.228f && ShotAge<(bEmpty ? .62f:.424f))
    {
        // Support hand on a left-side straight pull. Clear the fore-end on
        // the way in, carry the bolt knob for its full 54 mm of travel,
        // then pass under the open sight line on the way out.
        constexpr auto Lock=GunCycle::timing(1);
        const float Reach=ease(.011f,Lock.start,ShotAge);
        const float Free=bEmpty ? ease(.53f,.62f,ShotAge) : ease(Lock.lock,.424f,ShotAge);
        // A reload can also be requested during a live cycle. Start the
        // handoff after extraction, even on a fully trained fast reload.
        const float Release=FMath::Max(Free,ease(.169f,.228f,R));
        const float Entry=FMath::Sin(UE_PI*Reach)*(1.f-Release);
        const float Exit=FMath::Sin(UE_PI*Release);
        Tab=Reach*(1.f-Release);
        Opening=FMath::Clamp(Entry+Exit,0.f,1.f);
        Hand=mix(mix(Rest,tabGrip(Id,Out.Bolt),Reach),Hand,Release);
        Hand.AddToTranslation(FVector(1.8,-7.2,-1.1)*Entry+
            FMath::Lerp(FVector(1.1,-7.8,-3.5),FVector(-1.7,-6.7,-.3),double(Carry))*Exit);
    }
    if (bBox && R>.607f && R<.928f)
    {
        const float Reach=ease(.607f,bManual ? .68f:.688f,R);
        const float Return=ease(bManual ? .817f:.763f,.928f,R);
        // Hold the outside edge with curled fingertips. Reaching across
        // the top hides the slide behind the cuff and pierces the receiver.
        // Straddle the projecting fastener on the short slide. The two
        // middle pads touch its head and the brushed edge of the tab.
        const FTransform RackGrip=tabGrip(Id,Out.Bolt);
        Hand=mix(mix(Held,RackGrip,Reach),Rest,Return);
        Hand.AddToTranslation(FVector(0,-8,1.7)*FMath::Sin(UE_PI*Reach)+
                              FVector(0,-8.5,-1.6)*FMath::Sin(UE_PI*Return));
        if (bPistol)
        {
            // Give the open fingers room to round the lip on approach
            // and release. The closed hand still rides on the slide.
            const float AroundLip=ease(.624f,.671f,R)*(1-ease(.681f,.704f,R))+
                ease(.745f,.771f,R)*(1-ease(.780f,.845f,R));
            Hand.AddToTranslation(FVector(0,-1.4*AroundLip,0));
        }
    }
    Out.Palm=Rest.Inverse()*Hand;
    Out.Sleeve=sleeve(Out.Palm.TransformPosition(S.wrist),Grip.InverseTransformPosition(S.elbow));
    if (bIndex && Spent>0)
    {
        // The hammer trips the six-way pawl. Keep every rim in its bore.
        // Only the cartridge carrier and drum turn around their common
        // axis, never the hand on the loader. A partial reload indexes
        // back to the first fresh chamber before the latch shuts.
        constexpr auto Pawl=GunCycle::timing(5);
        const int Chamber=FMath::Min(6,Spent);
        const float Stop=Chamber>3 ? float(Chamber-6):float(Chamber);
        const float Step=ease(Pawl.rear,Pawl.lock,ShotAge);
        const float Turned=(Stop+Step-1.f)*(1.f-ease(.607f,.728f,R));
        const FTransform Index=around(S.port,FRotator(0,0,60.f*Turned));
        Out.Bolt=Index*Out.Bolt;
        Out.Pack=Index*Out.Pack;
    }

    // Let go, cup the loader, extend again to work the action and settle
    // back onto the forearm. The firing finger clears the guard first.
    auto Pulse=[&](float A,float B,float C,float D)
    {
        return ease(A,B,R)*(1.f-ease(C,D,R));
    };
    const float Leave=Pulse(.006f,.069f,.097f,.164f);
    const float Clear=bManual ? Pulse(.58f,.636f,.642f,.68f) :
        bBox ? Pulse(.58f,.643f,.647f,.704f) : Pulse(.584f,.652f,.69f,.797f);
    const float Home=bManual ? Pulse(.817f,.854f,.878f,.931f) : bBox ? Pulse(.745f,.805f,.849f,.931f) : 0.f;
    const float Spread=FMath::Max(Opening,(1.f-Tab)*Leave+Clear+Home);
    const float Pinch=Tab+(bManual ? Pulse(.642f,.68f,.817f,.854f) : bBox ? Pulse(.657f,.701f,.754f,.810f) : 0.f);
    const float Squeeze=(1.f-Tab)*(R>0 ? Pulse(.143f,.176f,.58f,.62f) : Action);
    const float Safe=FMath::Max(FMath::Max(Run,Tab),Pulse(.004f,.091f,.868f,.978f))*(1.f-Action);
    fingers(Out,S,16.f*Spread-2.2f*Squeeze,48.f*Spread-(bPistol || bManual ? 8.f : 0.f)*Pinch-2.7f*Squeeze,
            22.f*Spread-(bManual ? 37.f : bPistol ? 28.f : 20.f)*Pinch-3.f*Squeeze,22.f*Safe-4.4f*Action);
}
} // namespace Mounts

inline FVector pickPoint()
{
    return Mounts::handle(sockets(12),PickX,0,PickZ);
}

// The firing glove remains locked to the grip. Its coat needs a separate
// line of pull, particularly when the stock rolls out across the chest.
// Keep the elbow below and to the right of the camera while letting it
// open a little as the wrist rises, so the wrist is never the arm's end.
inline FTransform shootingSleeve(int Id,const FTransform& Grip)
{
    if (Arsenal::melee(Id)) return FTransform::Identity;
    const FVector Cuff=Mounts::shootingWrist(sockets(Id));
    const FVector At=Grip.TransformPosition(Cuff);
    const FVector Elbow(FMath::Clamp(At.X*.47,9.,23.),31.+.18*At.Y,-41.+.16*(At.Z+22.));
    return Mounts::sleeve(Cuff,Grip.InverseTransformPosition(Elbow));
}

// Apply after choosing the camera Grip. For melee the caller composes
// Swing * Grip. The Mercy Repeater retains its original side-loading rig.
inline FArmPose pose(int Id,int Barrel,float Reload,float Action,float Swing,float Clock,
                     const FTransform& Grip,float Delay=0.f,float PickBlend=0.f,float Cycle=-1.f,
                      float Resistance=0.f,float ShotAge=1.f,float Run=0.f,bool bEmpty=false,int Spent=-1)
{
    FArmPose Out;
    const FSockets S=sockets(Id,Barrel);
    if (S.feed==EFeed::None)
        Mounts::longGrip(Out,S,Id,FMath::Clamp(Swing,0.f,1.f),Clock,Grip,Delay,PickBlend,Resistance);
    else if (S.feed!=EFeed::Side)
        Mounts::reloadPose(Out,S,Id,FMath::Clamp(Reload,0.f,1.f),Action,Grip,Cycle,ShotAge,Run,bEmpty,Spent);
    return Out;
}
}
