#include "WatchTeamKit.h"
#include "ArsenalWorkshop.h"

namespace Watch::TeamKit
{
namespace Gear
{
using V=FVector;
using R=FRotator;
using F=FTransform;
using FParts=Brush[Count];
using Finish=ArsenalArt::Workshop::FFinish;
namespace Riggers=Villager;
constexpr unsigned Steel=0x536167, Blued=0x303e48, Ink=0x151e25, Edge=0x91a3a4;
constexpr unsigned Leather=0x69402e, Tape=0xb3a082, Bark=0x58372e, Wood=0x92532f;
constexpr unsigned Brass=0xd2a359, Signal=0xb5432d, Jade=0x376063;

// Instanced multiplayer versions of the locker items. Draw in the
// villager's local frame, centimetres from the stock along the bore.
struct FItem
{
    Brush& B;
    void box(double X,double Y,double Z,double L,double W,double H,unsigned C,
             double Pitch=0,double Roll=0,bool Glow=false) const
    {
        B.box(float(X*.01),float(Y*.01),float(Z*.01),float(L*.01),float(W*.01),
              float(H*.01),C,0,float(Pitch),float(Roll),Glow);
    }
    void pipe(double X,double Y,double Z,double L,double W,unsigned C,bool Glow=false) const
    {
        B.tube(float(X*.01),float(Y*.01),float(Z*.01),float(W*.01),float(W*.01),
               float(L*.01),C,0,90,0,Glow);
    }
    void wheel(double X,double Y,double Z,double L,double W,unsigned C,bool Glow=false) const
    {
        B.tube(float(X*.01),float(Y*.01),float(Z*.01),float(W*.01),float(W*.01),
               float(L*.01),C,0,0,90,Glow);
    }
};

void tool(FItem H,int Id,const Finish& Colour)
{
    const unsigned Trim=Colour.trim, Dye=Colour.enamel, Glow=Colour.light;
    const double Reach=ArsenalArt::Mounts::reach(Id)*.1;
    const double End=Id==13 ? -19 : -11;
    const double Tip=Id==13 ? 11 : Reach-1.;
    H.pipe((Tip+End)*.5,0,0,Tip-End,4.2,Wood);
    H.pipe(End,0,0,4,5.4,Steel);
    H.pipe(0,0,0,14,4.7,Leather);
    H.pipe(Id==13 ? -11 : 16,0,0,6,5.2,Tape);
    H.pipe(6.5,0,0,2,5.5,Trim);
    if (Id==12)
    {
        H.box(44,0,1,11,8,16,Blued);
        H.box(44,0,-7,14,5,10,Steel);
        H.box(43,0,-12,17,3,6,Steel);
        H.box(43,0,-15.1,18,2,2,Edge);
        H.wheel(44,0,1,8.5,3,Brass);
        H.pipe(36,0,0,4,6,Signal);
        H.box(34,-3,-6,3,1.7,14,Signal,-13);
    }
    else if (Id==13)
    {
        H.box(10,0,0,4,6,23,Blued,-14);
        H.wheel(10,0,0,7,6,Brass);
        H.box(33,0,0,48,3,8,Steel);
        H.box(33,0,-3.5,48,2,2,Glow,0,0,true);
        H.box(60,0,2,15,2.7,6,Dye,19);
        H.box(60,0,0,16,2.1,2,Glow,20,0,true);
        H.box(65,0,4,10,2,3,Edge,47);
        H.box(20,0,0,12,4,9,Dye);
        H.wheel(20,0,0,4.8,4,Glow,true);
    }
    else if (Id==14)
    {
        H.pipe(49,0,0,32,5,Dye);
        H.pipe(69,0,0,15,6,Steel);
        H.pipe(79,0,0,10,7,Glow,true);
        H.pipe(76,0,0,3,8,Trim);
        H.pipe(82,0,0,3,8,Trim);
        H.B.cone(.91f,0,0,.119f,.085f,.22f,Trim,0,-90);
        for (double S : {-1.,1.})
            H.box(86,0,6*S,16,3,3,Dye,-28*S);
    }
    else
    {
        H.pipe(35,0,0,7,7,Brass);
        H.box(49,0,0,15,14,24,Blued);
        H.box(49,0,-11,19,17,5,Trim);
        H.box(49,0,10,16,15,6,Dye);
        H.wheel(49,0,0,15,12,Dye);
        H.wheel(49,0,0,16,7,Glow,true);
        H.box(49,0,0,4,16.5,4,Trim,0,45);
    }
}

void front(FParts& Parts,int Id,const Finish& Colour)
{
    const bool bBreak=Id>=6 && Id<=8;
    const double Start=Id<=2 ? 42 : Id<=5 ? 48 : bBreak ? 38 : 45;
    for (int I=0; I<3; ++I)
    {
        const double End=ArsenalArt::sockets(Id,I).muzzle.X;
        const double Length=End-Start;
        const double Mid=Start+Length*.5;
        const FItem B{Parts[Standard+I]}, Post{Parts[Post0+I]};
        const double Width=Id==7 || Id==8 ? 6.5 : Id==4 || Id==5 || Id==10 ? 4.8 : 3.7;
        if (Id==6)
        {
            for (double Side : {-1.,1.})
            {
                B.pipe(Mid,Side*1.95,0,Length,3.8,Steel);
                B.pipe(End-1.2,Side*1.95,0,2.4,4.1,Ink);
            }
        }
        else
        {
            B.pipe(Mid,0,0,Length,Width,Id==0 ? Steel : Colour.shade);
            B.pipe(End-2.4,0,0,4.8,Width+.6,Colour.enamel);
            B.pipe(End-.65,0,0,1.3,Width+1,Ink);
            if (Id==8) B.pipe(End-3.8,0,0,1.7,Width+1.8,Colour.light,true);
        }
        if (I==1) B.pipe(End-12,0,0,6,Width+.64,Steel);
        if (I==2) B.pipe(End-6,0,0,2,Width+1,Id==0 ? Signal : Colour.trim);
        // Turned iron muzzle, recessed bore and a band of brazed metal.
        // The twin tubes have separate mouths and a bridge at the post.
        if(Id==6)
        {
            for(double Side : {-1.,1.})
                B.pipe(End-.11,Side*1.95,0,.29,2.88,0x0a0e11);
            B.box(End-4,0,1.5,3.1,5.2,1.4,Blued);
        }
        else
        {
            B.pipe(End-.72,0,0,1.12,Width+1.2,Steel);
            B.pipe(End-.02,0,0,.12,Width*.72,0x0a0e11);
        }
        B.pipe(End-1.7,Id==6 ? -1.95:0,0,.62,Width+1.22,Id==0?Brass:Colour.trim);
        if(Id==6) B.pipe(End-1.7,1.95,0,.62,Width+1.22,Colour.trim);
        Post.box(End-4,0,3.9,2.4,1.6,5.6,Ink);
        Post.pipe(End-4,0,6.5,1.8,1,Colour.trim);
    }
}

void fireArm(FParts& Parts,int Id,const Finish& Dye)
{
    const FItem B{Parts[Body]}, A{Parts[Moving]}, Pack{Parts[Loader]};
    const bool bPistol=Id>=3 && Id<=5;
    const bool bBreak=Id>=6 && Id<=8;
    const bool bSmg=Id>=9;
    const double Grip=bPistol ? 38.5 : 24.;
    if (!bPistol)
    {
        if (bSmg || Id==2)
        {
            B.box(2,0,-5,3.8,6,14,Blued);
            B.box(13,0,-1,23,5,2,Steel,4);
            B.box(13,0,-8,24,3,2,Steel,16);
            B.box(11,0,-1,9,6,3,Leather,4);
        }
        else
        {
            B.box(12,0,-4.6,23,6.4,9.6,Wood,9);
            B.box(1,0,-6,3,7,12,Ink,-3);
            B.box(15,0,.4,13,6.7,3,Leather,7);
            B.box(20,0,-2,3,7,9,Bark,8);
        }
        B.box(bBreak?29:32,0,-1, bBreak?18:26,7.7,9,Blued);
        B.box(26,0,2,11,7.9,4,Dye.enamel);
        B.box(30,0,-8,9,2,1.6,Steel,-4);
    }
    else B.box(42,0,-1,15,5.4,5,Blued);
    B.box(Grip,0,-8,6,5,13,Leather,-10);
    B.box(Grip-.7,0,-13.7,7,5.4,2,Steel);
    B.box(Grip+6,0,-6,6.3,2,1.2,Steel,64);
    if (Id==5)
    {
        A.pipe(44,0,0,9,10,Steel);
        A.pipe(43,0,0,5.1,10.4,Dye.enamel);
        A.pipe(46.7,0,0,1.3,10.6,Dye.light,true);
        Pack.pipe(39.5,0,0,2.6,9.1,Dye.trim);
        B.box(43,0,4.7,16,4,1.8,Ink);
    }
    else if (bPistol)
    {
        A.box(44,0,1.8,18,6,5.3,Dye.enamel);
        A.box(44,0,4,16,4.8,1.2,Blued);
        A.box(36,0,1.5,3,6.6,4.4,Dye.shade);
        for (int I=0; I<3; ++I)
            A.box(41+3*I,0,1.9,1.45,6.4,2.6,Id==4 ? Dye.light : Steel,-18,0,Id==4);
        Pack.box(37.4,0,-10,4.7,4.2,12,Blued,-10);
        Pack.box(36.8,0,-16,7,5.6,2,Dye.enamel);
    }
    else if (bBreak)
    {
        B.box(32,0,0,9,8.5,8,Dye.enamel);
        B.wheel(37,0,-4,9,4.3,Brass);
        A.box(47,0,-4.7,17,6.4,4,Wood);
        A.box(47,0,-5,3,6.9,4.7,Leather);
        if (Id==6)
        {
            Pack.pipe(40,-2,0,5.5,3.1,Brass);
            Pack.pipe(40, 2,0,5.5,3.1,Brass);
        }
        else
        {
            Pack.pipe(40,0,0,6,6,Dye.trim);
            A.pipe(49,0,0,20,8,Dye.enamel);
            for (int I=0; I<3; ++I) A.pipe(43+I*6,0,0,1.6,8.3,Dye.light,true);
        }
    }
    else
    {
        A.box(31,-4,1,10,2,3,Steel);
        A.wheel(31,-6,1,4.1,3.8,Brass);
        A.pipe(29,0,2.1,14,4.4,Steel);
        B.box(46,0,-2.7,bSmg?12:19,6.3,5.2,Wood);
        B.box(49,0,-2,4.8,6.7,6,Tape);
        if (Id==0)
        {
            B.box(40,0,0,4.9,8.2,5.4,Signal);
            B.pipe(62,0,-2.7,14,2.3,Steel);
            Pack.box(35,-6,-.3,5.2,5,3.2,Steel);
            Pack.box(35,-8,-.3,5.5,1.6,3.6,Jade);
            Pack.box(35,-6,.9,4.6,4,1.3,Brass);
        }
        else
        {
            const double L=bSmg ? 16 : Id==1 ? 9 : 12;
            Pack.box(36,0,-4-L*.5,7,4.4,L,Dye.enamel);
            Pack.box(36,0,-4-L,8,5.2,2.1,Ink);
            Pack.box(36,0,-2-L,8,5,1,Dye.trim);
        }
        if (Id==1)
        {
            B.wheel(39,0,0,9,8,Steel);
            B.wheel(39,0,0,10,5,Dye.light,true);
            B.pipe(56,0,0,21,5.1,Dye.enamel);
        }
        if (Id==2 || Id==10 || Id==11)
        {
            B.pipe(51,0,0,11,6.4,Dye.enamel);
            for (int I=0; I<3; ++I) B.pipe(47+I*4,0,0,1.6,6.8,Dye.light,true);
            if (Id==2) B.box(62,0,2.9,29,2,2,Brass);
            if (Id==11) Pack.wheel(36,0,-14,10,13,Dye.shade);
        }
    }
    // Preserve the distinctive metalwork from the workbench on the
    // smaller carried model without emitting a separate mesh per player.
    if(bPistol)
    {
        for(double Side : {-1.,1.})
            B.box(Grip,Side*2.45,-8.9,4,.66,7.6,Wood,-10);
        B.wheel(Grip-.3,0,-10,5.94,1.46,Brass);
        if(Id!=5)
        {
            A.box(45,0,4.52,9.5,1.72,.45,Steel);
            for(int I=0;I<3;++I)
                A.box(35.7+I*.87,0,1.25,.37,6.8,3.4,Blued,-18);
        }
    }
    else
    {
        const unsigned Badge=Id==0?Jade:Dye.enamel;
        // Three bands hold the shoulder pad together. A riveted plate
        // crosses the receiver. It stays fixed when the bolt opens.
        B.box(1.3,0,-6,1.5,7.25,11.6,Leather,-3);
        B.box(10.2,0,-.32,2.55,7.15,3.35,Tape,6);
        B.box(12.2,0,-.24,.61,7.28,3.32,Leather,6);
        B.wheel(11.1,0,-1,7.4,1.49,Brass);
        B.box(25.3,0,-1.04,9.7,8.01,4.71,Badge);
        B.wheel(22.25,0,-1.05,8.37,1.1,Brass);
        B.wheel(28.45,0,-1.05,8.37,1.1,Brass);
        B.box(25.4,0,-1.05,2.3,8.2,2.3,Dye.trim,45);
        B.box(30.8,0,3.5,9.6,5.2,1.08,Steel);
        B.box(34.5,0,4.19,1.5,3.2,.69,Brass);
        if(!bBreak)
        {
            B.box(43,0,-2.55,2.1,7.63,6.25,Badge);
            B.box(45.05,0,-2.55,.84,6.9,5.79,Bark);
            B.box(46.25,0,-2.55,.84,6.95,5.79,Tape);
            B.wheel(43,0,-2.9,7.88,1.45,Brass);
            if(Id==0)
            {
                B.box(41.75,0,.25,1.31,8.19,5.18,Steel);
                Pack.box(35,-8.7,-.25,3,.56,1.49,Brass);
                B.pipe(55.8,0,-1.38,2.21,6.8,Blued);
                B.pipe(68,0,-1.16,1.36,6.49,Brass);
            }
        }
        else
        {
            A.box(43,0,-4.21,1.1,7,4.84,Steel);
            A.box(45.22,0,-4.66,1,6.87,4.35,Tape);
            A.wheel(44.5,0,-4.74,7.1,1.53,Brass);
        }
    }
    front(Parts,Id,Dye);
    const double RearX=bPistol ? 39. : 30.;
    const FItem Irons{Parts[Rear]}, Dot{Parts[Optic]};
    Irons.box(RearX,0,4.9,4,6,2.5,Steel);
    Dot.box(RearX+2,0,4.3,8,8,3,Blued);
    Dot.box(RearX+2,0,10,3,7,1.2,Dye.enamel);
    for (double Side : {-1.,1.}) Dot.box(RearX+2,Side*3.3,7.7,3,1.2,5,Dye.enamel);
}

inline float ease(float T,float A,float B)
{
    return Villager::Detail::Ease(T,A,B);
}

inline F placed(V Socket,V World,FQuat Orientation)
{
    return F(Orientation,World-Orientation.RotateVector(Socket));
}

struct FHold
{
    V L, Rgt;
    FQuat LeftTurn=FQuat::Identity, RightTurn=FQuat::Identity;
    float Open=0;
};

// Arc the held head through the forward ray at the same instant the match
// resolves a swing. A long pike moves mostly forward. The bell and axe
// follow downward cuts. The saber continues sideways into its recovery.
FHold strike(const Player& P,const Villager::State& Gait,float Clock,float Lower,F* J)
{
    const bool bBlade=P.weapon==13, bThrust=P.weapon==14;
    const float Duration=P.shotDelay();
    const float T=P.cooldown>0 ? FMath::Max(0.f,Duration-P.cooldown) : 0.f;
    const float Draw=ease(T,0,.041f)*(1-ease(T,.041f,.13f));
    const float Push=ease(T,.041f,.13f)*(1-ease(T,.13f,.22f));
    const float Sweep=ease(T,.13f,.22f)*(1-ease(T,.22f,Duration));
    const float Cut=ease(T,.041f,.13f)*(1-ease(T,.22f,Duration));
    const float Bob=Gait.Effort*FMath::Sin(2*UE_PI*Gait.Cycle)+.24f*FMath::Sin(2*Clock);
    const float Pitch=(bThrust ? 18.f : 54.f)+(bThrust ? 4.f : 16.f)*Draw
        -(bThrust ? 18.f : bBlade ? 51.f : 38.f)*Cut-(bThrust ? 2.f : 25.f)*Sweep
        +FMath::Clamp(P.pitch,-54.f,54.f)*(.48f+.52f*Push)-42*Lower+2*Bob;
    const float Yaw=-24.f+14*Draw+24*Cut-(bThrust ? 5.f : bBlade ? 62.f : 35.f)*Sweep;
    const R Turn(Pitch,Yaw,13.f-13.f*Cut+(bBlade?72.f:20.f)*Sweep);
    const V Grip=J[Riggers::Chest].TransformPosition(V((bBlade ? 41. : 32.)-4.*Draw+10.*Push,
                   (bBlade ? 1. : 9.)+7.*Draw-7.*Push-11.*Sweep,
                   119.+9.*Draw+8.*Push-10.*Sweep+2.*Bob-9.*Lower));
    J[Riggers::Gun]=F(Turn,Grip);
    const V Spacing(bThrust ? 24.-9.*Push : bBlade ? -10.4 : 19.,0,0);
    const V Left=J[Riggers::Gun].TransformPosition(Spacing);
    return {Left,Grip,Turn.Quaternion(),Turn.Quaternion(),0};
}

FHold cycle(const Player& P,const Villager::State& Gait,float Lower,F* J)
{
    const int Id=P.weapon;
    const bool bSide=Id==0, bBreak=Id>=6 && Id<=8, bPistol=Id>=3 && Id<=5;
    const bool bCylinder=Id==5;
    const float T=P.reload>0 ? FMath::Clamp(1.f-P.reload/P.reloadSeconds(),0.f,1.f) : 0.f;
    const auto Pulse=[&](float A,float B,float C,float D)
    {
        return ease(T,A,B)*(1-ease(T,C,D));
    };
    const float Open=Pulse(.065f,.19f,.66f,.79f);
    const float Rack=Pulse(.625f,.695f,.729f,.81f);
    const float Kick=(1-ease(Gait.ShotAge,.023f,.105f));
    const float Held=bSide ? Pulse(.04f,.19f,.65f,.83f) : Pulse(.027f,.161f,.607f,.795f);
    const float Pull=bSide ? Pulse(.22f,.295f,.56f,.62f) : Pulse(.173f,.272f,.502f,.59f);
    const float Away=bSide ? Pulse(.296f,.415f,.427f,.563f) : Pulse(.257f,.36f,.397f,.523f);
    const float Release=FMath::Sin(Held*UE_PI);
    F& Gun=J[Riggers::Gun];
    Gun=F(R(-28*Lower,8*Lower,9*Lower),V(0,0,-8*Lower))*Gun;
    if (bPistol)
        Gun.AddToTranslation(V(0,-6,0));
    F Moving;
    if (bBreak)
        Moving=Villager::Detail::Pivot(V(46,0,-4),R(-37*Open,0,0));
    else if (bCylinder)
        Moving=F(V(0,-9.2*Open,-1.3*Open));
    else
    {
        const float Travel=FMath::Max(Kick,bSide ? Open : Rack);
        Moving=F(V(-(bSide ? 4.3 : bPistol ? 3.1 : 4.)*Travel,0,0));
    }
    J[Riggers::Bolt]=Moving*Gun;
    const F& Carrier=bBreak || bCylinder ? J[Riggers::Bolt] : Gun;
    const V Dock=bSide ? V(35,-6,-.3) : bCylinder ? V(40,0,0) : bPistol ? V(37,0,-15) :
                 bBreak ? V(39,0,0) : V(36,0,Id>=9 ? -16 : -12);
    const V Slide=bSide ? V(0,-10,0) : bBreak || bCylinder ? V(-10.5,0,0) : V(0,0,-15.);
    const V Pocket=J[Riggers::Pelvis].TransformPosition(V(26,-15,98));
    const V At=FMath::Lerp(Carrier.TransformPosition(Dock+Slide*Pull),Pocket,double(Away));
    const FQuat Rotate=FQuat::Slerp(Carrier.GetRotation(),J[Riggers::Pelvis].GetRotation()*
                                   R(-14,-31,-12).Quaternion(),Away);
    J[Riggers::MagazineWell]=placed(Dock,At,Rotate);
    const double MuzzleX=ArsenalArt::sockets(Id,P.barrel).muzzle.X;
    const F& Barrel=bBreak ? J[Riggers::Bolt] : Gun;
    const V Flash=J[Riggers::Muzzle].GetScale3D();
    J[Riggers::Muzzle]=F(R(0,0,(P.shots%12)*29.),V(MuzzleX,0,0),Flash)*Barrel;

    const float Reach=FMath::Min(1.f,FMath::Abs(P.pitch)/85.f)*(1.f-Open);
    const V Grip=bPistol ? V(38.5,1,-8) : V(24,1,-8);
    const V Brace=bPistol ? V(40,-5,-9) : V(43-11*Reach,-3.3,-4.7);
    const V From=Barrel.TransformPosition(Brace);
    const V Clasp=At+Rotate.RotateVector(bSide ? V(0,-4,-2) : V(0,-3,0));
    V Left=FMath::Lerp(From,Clasp,double(Held))+V(1,-8,-6)*Release;
    if (!bSide && !bBreak && !bCylinder)
        Left=FMath::Lerp(Left,J[Riggers::Bolt].TransformPosition(V(bPistol ? 43 : 31,-7,1)),double(Rack));
    return {Left,Gun.TransformPosition(Grip),FQuat::Slerp(Barrel.GetRotation(),Rotate,Held),
            Gun.GetRotation(),Release};
}
} // namespace Gear

void make(Brush (&Parts)[Count],int Id)
{
    for (auto& PartArt : Parts) PartArt.pieces.clear();
    if (!Arsenal::valid(Id)) return;
    const auto Colour=ArsenalArt::Workshop::finish(Id);
    if (Arsenal::melee(Id)) Gear::tool({Parts[Body]},Id,Colour);
    else Gear::fireArm(Parts,Id,Colour);
}

int32 joint(int32 PartIndex,const Player& P)
{
    if (!P.armed() || !Arsenal::valid(P.weapon) || PartIndex<0 || PartIndex>=Count) return INDEX_NONE;
    if (PartIndex==Body) return Villager::Gun;
    if (P.melee()) return INDEX_NONE;
    if (PartIndex==Moving) return Villager::Bolt;
    if (PartIndex==Loader) return Villager::MagazineWell;
    if (PartIndex==Rear || PartIndex==Optic)
        return PartIndex==Rear+(P.optic==1) ? int32(Villager::Gun) : INDEX_NONE;
    const bool bPost=PartIndex>=Post0;
    if (bPost && P.optic==1) return INDEX_NONE;
    if (PartIndex!=(bPost ? Post0 : Standard)+FMath::Clamp(P.barrel,0,2)) return INDEX_NONE;
    return P.weapon>=6 && P.weapon<=8 ? Villager::Bolt : Villager::Gun;
}

void pose(const Player& P,const Villager::State& Gait,float Clock,FTransform* J)
{
    using namespace Gear;
    const auto& ChestPose=J[Riggers::Chest];
    const float Dip=P.switching>0 ? 1.f-ease(FMath::Abs(P.switching*2.f/Match::ChangeSeconds-1.f),0,1) : 0;
    const float Cast=ease(P.castLock,0,.21f)*(1-ease(P.castLock,.5f,.63f));
    const float Lower=Dip+.62f*Cast;
    FHold Grip;
    if (!P.armed() || !Arsenal::valid(P.weapon))
    {
        const float Swing=Gait.Effort*FMath::Cos(2.f*UE_PI*Gait.Cycle);
        Grip.L=ChestPose.TransformPosition(V(12+19*Swing,-32,84+8*Swing*Swing));
        Grip.Rgt=ChestPose.TransformPosition(V(12-19*Swing,32,84+8*Swing*Swing));
        Grip.LeftTurn=Grip.RightTurn=ChestPose.GetRotation()*R(-66,0,0).Quaternion();
        Grip.Open=.49f;
    }
    else if (P.melee()) Grip=strike(P,Gait,Clock,Lower,J);
    else Grip=cycle(P,Gait,Lower,J);

    if (Cast>0)
    {
        const FQuat Face=R(FMath::Clamp(P.pitch,-60.f,60.f),-2,0).Quaternion();
        const V Aim=ChestPose.TransformPosition(V(6,-24,137))+Face.RotateVector(V(48,0,4));
        Grip.L=FMath::Lerp(Grip.L,Aim,double(Cast));
        Grip.LeftTurn=FQuat::Slerp(Grip.LeftTurn,Face,Cast);
        Grip.Open=FMath::Max(Grip.Open,Cast);
    }
    for (int I=0; I<2; ++I)
    {
        const double S=I ? 1. : -1.;
        const V Shoulder=ChestPose.TransformPosition(V(1,26*S,135));
        const V At=I ? Grip.Rgt : Grip.L;
        Riggers::Detail::Limb(J[Riggers::ArmL+I],J[Riggers::SleeveL+I],Shoulder,At,
                              V(-.45,1.08*S,-1.38),33.5,31.);
        J[Riggers::HandL+I]=F(I ? Grip.RightTurn : Grip.LeftTurn,At);
        const float Open=I ? (P.armed() ? 0.f : .49f) : Grip.Open;
        J[Riggers::FingersL+I]=F(R(-128*(1-Open),8*S,0),V(2.6-2*Open,0,4.3))*J[Riggers::HandL+I];
    }
}
}
