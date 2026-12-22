#include "WatchFoesArt.h"
#include "SculptProfiles.h"
#include "SculptSurface.h"
#include "Math/RotationMatrix.h"

namespace Watch::FoesArt
{
namespace Carving
{
using V=FVector;
using R=FRotator;
using FBody=Brush[FoeMotion::JointCount];
using FLimb=FoeMotion::FLimb;

// Paired pigments select the skin finish of each species. Oilskin, old
// iron, cloth and cord are the same salvage used throughout the valley.
constexpr unsigned Ink=0x160f19, Bone=0xd1b488, Worn=0xa4876f, Soot=0x34211f;
constexpr unsigned Hide=0x69402e, Flax=0x9f6040, Rag=0x824934, Fold=0x4b2b22;
constexpr unsigned Steel=0x53636a, Edge=0x91a3a4, Iron=0x303e48, Rust=0x964833;
constexpr unsigned Bronze=0x926c49, Brass=0xd2a359, Oxide=0x376063, Pine=0x92532f;
constexpr unsigned Tar=0x28424c, Sail=0x3d575c, Wax=0x989968, Bog=0x68704b;
constexpr unsigned Slate=0x47454a, Ash=0x48303c, HideRed=0x87413c, Coal=0xe37437;

inline V at(V A,V B,double U)
{
    return A+(B-A)*U;
}

// Landmarks, fingers and hardware are drawn in centimetres. A pointed
// shaft runs from the centre of its base to its tip. A ribbon is cut in
// the plane of a surface, useful for worn edges, narrow ties and hems.
struct FHand
{
    Brush& Art;
    void form(int Shape,V P,V Size,unsigned Tint,R Turn=R::ZeroRotator) const
    {
        Art.pieces.push_back({Shape,float(P.X*.01),float(P.Y*.01),float(P.Z*.01),
            float(Size.X*.01),float(Size.Y*.01),float(Size.Z*.01),Tint,
            float(Turn.Yaw),float(Turn.Pitch),float(Turn.Roll),false});
    }
    // Local Z follows the span from base to tip. The outward normal
    // selects which way a curved tooth, rib or muscle bows.
    void span(int Shape,V P,V Q,double Thick,double Wide,unsigned Tint,V Face=V::ForwardVector) const
    {
        const V D=Q-P;
        form(Shape,(P+Q)*.5,V(Thick,Wide,D.Size()),Tint,FRotationMatrix::MakeFromZX(D,Face).Rotator());
    }
    void flap(V Top,V Bottom,double Wide,double Thick,unsigned Tint,V Face=V::ForwardVector) const
    {
        span(Sculpt::Fringe,Bottom,Top,Thick,Wide,Tint,Face);
    }
    void bind(V P,V Q,double T,double Width,double Depth,unsigned Tint) const
    {
        form(Sculpt::Bandage,at(P,Q,T),V(Width,Width,Depth),Tint,
             FRotationMatrix::MakeFromZX(Q-P,V::ForwardVector).Rotator());
    }
    void oval(V P,V Size,unsigned Tint,R Turn=R::ZeroRotator) const
    {
        form(2,P,Size,Tint,Turn);
    }
    void lump(V P,V Q,double Breadth,double Depth,unsigned Tint) const
    {
        const V D=Q-P;
        oval((P+Q)*.5,V(D.Size(),Breadth,Depth),Tint,D.Rotation());
    }
    void box(V P,V Size,unsigned Tint,R Turn=R::ZeroRotator) const
    {
        form(0,P,Size,Tint,Turn);
    }
    void strip(V P,V Q,double Width,double Depth,unsigned Tint,V Face=V::ForwardVector) const
    {
        const V D=Q-P;
        form(0,(P+Q)*.5,V(D.Size()+.55,Width,Depth),Tint,FRotationMatrix::MakeFromXZ(D,Face).Rotator());
    }
    void disc(V P,V Axis,double Width,double Length,unsigned Tint,double Oval=1.) const
    {
        form(3,P,V(Width,Width*Oval,Length),Tint,FRotationMatrix::MakeFromZX(Axis,V::ForwardVector).Rotator());
    }
    void stem(V P,V Q,double Width,unsigned Tint,double Extra=.65) const
    {
        disc((P+Q)*.5,Q-P,Width,(Q-P).Size()+Extra,Tint);
    }
    void fang(V P,V Q,double Width,unsigned Tint,double Oval=1.) const
    {
        const V D=Q-P;
        form(1,(P+Q)*.5,V(Width,Width*Oval,D.Size()),Tint,FRotationMatrix::MakeFromZ(D).Rotator());
    }
    void wrap(V P,V Q,double T,double Width,double Depth,unsigned Tint) const
    {
        disc(at(P,Q,T),Q-P,Width,Depth,Tint);
    }
};

// Tangent decoration on the actual front surface. The same local
// coordinates drive the sculpt, skin fissures and individual stitches.
struct FSurface
{
    int Shape;
    V Centre,Size;
    R Slant;

    void draw(FHand Body,unsigned Tint) const { Body.form(Shape,Centre,Size,Tint,Slant); }
    V point(double Y,double Z,double Lift=0.) const
    {
        const double X=Sculpt::Front(Shape,Y/Size.Y,Z/Size.Z);
        return Centre+Slant.RotateVector(V(Size.X*FMath::Max(0.,X)+Lift,Y,Z));
    }
};

void sole(FHand F,const FLimb& Rig,int Kind,double Sign)
{
    for (int I=0; I<(Kind==2 ? 3 : 2); ++I)
    {
        const auto Pad=FoeMotion::SolePad(Kind,I,Sign);
        F.form(3,Rig.Boot+V(Pad.X,Pad.Y,Pad.Thickness*.5-Rig.SoleHeight),
               V(Pad.Width,Pad.Depth,Pad.Thickness),Kind==1 ? Iron : Soot,R(0,Pad.Yaw,0));
    }
}

// A double fold hangs from one shoulder. Keep the seams and loose
// tails within the capsule that the drape solver hangs from the torso.
void mantle(FBody& Body,int Kind)
{
    const auto Guide=FoeMotion::DropGuide(Kind,false);
    const FHand Cloth{Body[FoeMotion::Drape]};
    const auto R0=Guide.Radius;
    const auto Root=Guide.Pin, Mid=Guide.Mid, Tip=Guide.Tip;
    const V Normal=V(-1,Kind==0 ? -.71:.73,0).GetSafeNormal();
    const V FoldAxis=V::CrossProduct(Normal,(Tip-Root).GetSafeNormal()).GetSafeNormal();
    const unsigned High=Kind==0 ? Rag:Kind==1 ? Sail:HideRed;
    const unsigned Low=Kind==0 ? Fold:Kind==1 ? Tar:Soot;
    const auto A=FoldAxis*(.31*R0), B=Normal*(.17*R0);
    Cloth.flap(Root,at(Mid,Tip,.14),1.63*R0,.49*R0,Low,Normal);
    Cloth.flap(Root+B,Mid+A+B,.82*R0,.37*R0,High,Normal);
    Cloth.flap(at(Root,Mid,.77),Tip,1.23*R0,.39*R0,Low,Normal);
    Cloth.flap(at(Root,Mid,.83)+A+B,at(Mid,Tip,.75)+A+B,.88*R0,.41*R0,High,Normal);
    Cloth.flap(Mid-A,at(Mid,Tip,.51)-A*1.42,.53*R0,.35*R0,High,Normal);
    Cloth.strip(Root+B,Mid+B*2.1,1.02,.96,Kind==1 ? Rust:Hide,Normal);
    Cloth.disc(Root+B,Normal,.87*R0,.43*R0,Kind==2 ? Bronze:Iron);
}

// The runner's jaw hangs on two thin hinges. A single dark wedge under
// each cheek, uneven tooth lengths and the empty sockets break up its face.
void skull(FHand H,FHand J)
{
    const FSurface Dome{Sculpt::Skull,V(10.9,0,175.2),V(36.8,35.4,34.7),R(-5,-3,3.5)};
    Dome.draw(H,Bone);
    H.oval(V(19,0,160.4),V(15.8,19.4,13.1),Ink);
    const FSurface Jaw{Sculpt::Mandible,V(19.8,-.6,154.1),V(22.1,23.8,9.4),R(-9,5,7)};
    Jaw.draw(J,Worn);
    const auto Gum=[&](double X,double Y,double Z)
    {
        return Jaw.Centre+Jaw.Slant.RotateVector(V(X,Y,Z));
    };
    H.span(Sculpt::Rib,V(25.5,-8.4,162.2),V(26.6,8.4,162.1),5.8,4.1,Worn);
    const V Nose=Dome.point(.4,-7.52,.18);
    H.span(Sculpt::Tooth,Nose-V(0,0,2.6),Nose+V(.2,.2,3.5),3.9,4.55,Ink);
    for (double S : {-1.,1.})
    {
        // Sink each socket into the orbit. Keep the superciliary rim
        // broken on one side, with no painted target in the cavity.
        const V Eye=Dome.point(7.23*S,-1.92-.38*S);
        H.oval(Eye,V(5.11,11.72,8.65),Ink,R(-7,17*S,-19*S));
        const V Hollow=Dome.point(12.39*S,-1.13,1.14);
        H.span(Sculpt::Rib,Eye+V(1.74,-3.38*S,.75),Hollow,3.74,5.32,Ink,V(1,.49*S,-.25));
        H.span(Sculpt::Scale,Hollow+V(.45,0,.16),Dome.point(14.34*S,3.24),3.73,4.29,Worn,V(1,S,.3));
        const V Inner=Dome.point(2.23*S,.61), Outer=Dome.point(12.63*S,5.51);
        H.span(Sculpt::Rib,Inner,Outer,3.53,3.06,Bone,V(1,.44*S,0));
        // A thin ledge of stained bone hangs over the orbit, broken
        // through on the same side as the missing incisor.
        const V Spur=Dome.point(S*(S>0 ? 8.73:11.5),S>0 ? 1.46:2.77,.74);
        H.span(Sculpt::Tooth,Inner+V(.6,.79*S,-.76),Spur,2.67,2.98,Worn,V(1,.61*S,.38));
        H.span(Sculpt::Tooth,Inner,Dome.point(2.2*S,-4.1),2.61,2.74,Worn);
        H.span(Sculpt::Rib,Dome.point(4.7*S,-8.25),Dome.point(14.81*S,-3.42),
               4.15,3.52,Bone,V(1,.59*S,-.3));
        const V Joint(19,13.7*S,168.1), Chip(16,14.9*S,161+S*2);
        H.span(Sculpt::Tooth,Joint,Chip,5.1,5.8,Worn);
        H.span(Sculpt::Tendon,Joint+V(0,-.76*S,1),V(25,6.4*S,162),2.73,2.97,Worn,V(1,S,.22));
        J.span(Sculpt::Rib,Jaw.point(1.04*S,-.23,.01),Jaw.point(8.12*S,1.01,.24),
               2.27,2.07,S>0 ? Bone:Worn,V(1,S,-.33));
        J.span(Sculpt::LongBone,V(10.4,10.8*S,165),V(20,8.4*S-.7,153.6),4.6,4.1,Worn);
        J.span(Sculpt::Tendon,V(13,11.8*S,164),V(23,9.1*S,155.1),2.3,1.8,Fold);
        // Embed the roots in jaw-local space. The jaw is canted, so
        // mirrored world-space roots would leave one side unsupported.
        J.span(Sculpt::Tooth,Gum(2.61,6.12*S,.06),Gum(5.19,6.77*S,7.24+.41*S),3.6,3.21,Bone);
        J.span(Sculpt::Tooth,Gum(3.27,2.17*S,.08),Gum(6.11,2.32*S,5.83-.55*S),3.33,2.94,Worn);
    }
    for (int I=-3; I<=3; ++I)
    {
        if (I==1) continue;
        const double L=I==-2 ? 8.3 : I==3 ? 6.3 : 4.5+.45*I;
        const V Root(27.6-.25*I*I,I*2.66,162.86-I*.31);
        H.span(Sculpt::Tooth,Root,Root+V(1.6,.42*I,-L),I==-2 ? 3.88:3.19,
               I==-2 ? 3.48:2.82,I==3 ? Worn:Bone);
    }
    // A stepped break wanders across the dome and forks by the temple.
    const V Crack[]={Dome.point(.04,3.7),Dome.point(-.94,5.1),Dome.point(-.31,6.45),
        Dome.point(-1.72,8.41),Dome.point(-1.1,10.10),Dome.point(.94,11.09),
        Dome.point(-1.06,12.6),Dome.point(-.61,14.26)};
    for (int I=0;I<7;++I)
        H.strip(Crack[I],Crack[I+1],.48-.043*I,.59,I<4 ? Fold:Soot,V(1,0,I*.19));
    const V Fork=Dome.point(-3.83,7.96);
    H.strip(Crack[3],Fork,.36,.47,Fold,V(1,0,.44));
    H.strip(Fork,Dome.point(-6.49,9.6),.26,.41,Fold,V(1,0,.54));
    // Bent fence wire holds two cranium fragments together. The buried
    // ends and the raised bridges follow the dome, including its slope.
    for(int Wire=0;Wire<2;++Wire)
    {
        const V W0=Dome.point(-3.62+1.58*Wire,6.48+4.83*Wire,.05);
        const V W1=Dome.point(1.68+1.13*Wire,7.63+2.79*Wire,.05);
        const V Lift(.43,0,.21+.13*Wire), Buried(1.16,0,.69+.34*Wire);
        H.stem(W0-Buried,W0+Lift,.76,Iron,.28);
        H.stem(W0+Lift,W1+Lift,.64,Steel,.47);
        H.stem(W1+Lift,W1-Buried,.81,Rust,.28);
    }
    H.strip(V(19,-12,185.6),V(6,-17.4,177.1),4,2.7,Hide,-V::RightVector);
    H.flap(V(7,-16,177),V(3,-17.5,157.8),3.3,2.4,Flax,-V::RightVector);
}

void ribcage(FHand T)
{
    T.span(Sculpt::LongBone,V(-3,0,88),V(-8,0,145),10.7,9.4,Soot);
    T.span(Sculpt::LongBone,V(-6,0,135),V(7,0,166),10.7,9.4,Worn);
    for (int I=0; I<5; ++I)
    {
        const V Root(-4-I,-.7,103+I*9);
        T.form(Sculpt::Mandible,Root,V(14,12.5,6.4),Worn,R(11,-6+2*I,-8));
        T.span(Sculpt::Tooth,Root,Root+V(-14-I,1.4-I,4.6),4.8,4.9,Worn,-V::ForwardVector);
    }

    // Loops of the same old fibre that lashes the wrists hold up the
    // sternum. The outer ribs cross in front of the strands.
    T.span(Sculpt::Tendon,V(5,0,96),V(17,1.9,143),5.44,4.88,Hide);
    T.stem(V(13,-3,115),V(20,2,135),2.67,Flax);
    T.span(Sculpt::Tendon,V(20,2,135),V(7,-4,148),3.66,3.14,Flax);
    for (double S : {-1.,1.})
    {
        T.stem(V(4,6*S,159),V(17,3*S,141),2.8,Fold);
        T.stem(V(2,7*S,156),V(11,18*S,142),1.4,Hide);
        T.span(Sculpt::Rib,V(9,0,145),V(0,30.6*S,147),8.7,6.9,Bone,V(1,0,1));
        T.lump(V(-11,3*S,145),V(1,32*S,143),9.8,14.7,Worn);
        T.fang(V(11,19*S,142),V(5,12*S,111+4*S),11,Fold,.54);
        T.span(Sculpt::Tendon,V(11,16*S,137),V(6,13*S,94+6*S),3.14,2.4,Hide,V(1,S,0));
        T.span(Sculpt::Tendon,V(14,11*S,131),V(4,6*S,101),3.22,2.88,Fold);
        T.span(Sculpt::Tendon,V(13,10*S,131),V(12,7*S,113),1.9,1.55,Flax);
        for (int J=0; J<4; ++J)
        {
            const double Z=110.8+J*9+.5*S, W=14.4+J*2.58;
            const double Sag=J==1 && S<0 ? 2.62:J==3 ? -1.23*S:.4*S;
            const V Start(-7,2*S,Z+2), Turn(-3,W*S,Z+4);
            const V Bend(10,(W+.44)*S,Z+.65-Sag*.44);
            const V Tip(18.8,(10.2-J*2.7)*S,Z-4.15-.63*J-Sag);
            const double D=2.94+J*.33;
            T.span(Sculpt::Rib,Start,Turn,D+1.3,D,Worn,V(-1,.2*S,.8));
            T.span(Sculpt::Rib,Turn-V(1.21,0,.8),Bend+V(1.33,0,0),D+2,D,Bone,V(0,S,.3));
            const V Joint=at(Bend,Tip,.59)+V(1.6,0,-1.61+.76*S);
            T.span(Sculpt::Rib,Bend+V(-1,0,.44),Joint+V(.7,-.8*S,-.4),
                   D+1.84,D,Bone,V(1,S,.04));
            if (J==1 && S<0)
            {
                T.span(Sculpt::Tooth,Joint+V(0,-.4,1.8),Joint+V(1,2,-4.8),D+1.4,D,Worn);
                T.span(Sculpt::Tooth,Joint,Joint+V(2.6,3.83,-1.36),D*.73,D*.58,Bone);
                T.span(Sculpt::Tendon,Joint+V(-1,0,.72),Joint+V(-3,-1,-13),2.1,2.11,Hide);
            }
            else if (J<=1)
                T.span(Sculpt::Tooth,Joint+V(-.6,.91*S,0),Tip+V(1,-1.2*S,-2),D+1.2,D,Bone);
            else T.span(Sculpt::Rib,Joint+(Bend-Joint)*.47,Tip+V(1,-2*S,0),D+.94,D+.61,Bone);
            if(J==(S<0 ? 2:3))
            {
                // Tie the bent ribs at their outside edge. The short
                // loose ends hang in the gap beneath the binding.
                const V Tie=at(Bend,Joint,.52);
                T.bind(Bend,Joint,.52,D+3.82,3.04,Hide);
                T.bind(Bend,Joint,.31,D+3.61,1.26,Flax);
                T.stem(Tie+V(2,1.08*S,1),Tie+V(-.93,2.72*S,-11+1.73*S),1.14,Flax);
            }
        }
    }
    T.form(Sculpt::Bandage,V(1,0,150),V(26,43,11),Fold,R(-12,-2,3));
    T.span(Sculpt::Bandage,V(14,4,145),V(8,-26,151),5.38,8.83,Rag);
    T.span(Sculpt::Bandage,V(15,5,145),V(5,21,151),5.73,7.42,Rag);
    T.span(Sculpt::Rib,V(14,1,147),V(10,-23,153),4.18,3.72,Hide);
    T.span(Sculpt::Tendon,V(16,-6,141),V(13,-23,147),3.01,2.64,Fold);
    T.fang(V(11,-21,146),V(19,-9,125),7.2,Fold,.6);
    T.oval(V(-3,-18,149),V(21,16,13),Fold);
    // A folded strip around the surviving collar button. Its other end
    // has frayed away to strands between the two upper ribs.
    T.flap(V(12.5,-19,151),V(18,-23,130),9,3.88,Rag,V(1,-.6,0));
    T.flap(V(12,-21,152),V(17,-26,136),6,3.31,Fold,V(1,-.6,0));
    T.flap(V(16,-20,142),V(17,-20,117),3.12,2.52,Hide,V(1,-.6,0));
    T.strip(V(16,4,149),V(13.8,-18,154),1.48,2.42,Flax);
    T.disc(V(15,-18,150),V(1,-.22,.04),5.7,3.43,Iron);
    T.disc(V(16.5,-18.3,150.2),V(1,-.22,.04),2.88,1.48,Steel);
    T.flap(V(-8,13,150),V(-13,19,131),8,3,Hide,-V::ForwardVector);
}

void pinBelt(FHand P,FHand H,FHand D)
{
    P.oval(V(-2,0,89),V(20,32,17),Soot);
    for (double S : {-1.,1.})
        P.oval(V(1,12*S,91),V(22,19,23),Worn,R(-11,17*S,-32*S));
    P.disc(V(0,0,96),V(0,.1,1),29,10,Hide,1.6);
    P.box(V(14,1,96),V(4,10,8),Bronze,R(1,0,8));
    H.flap(V(16,4,93),V(19,9,68),13,3.5,Fold);
    H.flap(V(16,3,92),V(17,-.8,60),5,3,Rag);
    H.flap(V(14.5,11,93),V(15,17,73),4.7,2.4,Rag);
    H.flap(V(19.4,8.4,77),V(20.4,10.7,63),4.1,1.5,Rag);
    H.flap(V(18,5.1,86),V(20,6,68),1.4,1.8,Hide);
    H.flap(V(18,1,65),V(17,-4,56),1.4,1.6,Fold);
    // Three pulled rail pins swing as a bundle on a single leather loop.
    const auto Pins=FoeMotion::DropGuide(0,true);
    P.strip(V(12,-15,95),Pins.Pin,4.6,2.8,Flax,V::RightVector);
    D.bind(Pins.Pin,Pins.Tip,.19,13.1,7.2,Hide);
    for (int I=-1;I<=1;++I)
    {
        const V Top=Pins.Pin+V(I*3.97,.7*I,-.71*I);
        D.strip(Top,at(Pins.Mid,Pins.Tip,1.-.12*I*I)+V(I*4.5,.9*I,0),2.9,2.8,Iron);
        D.box(Top,V(4.22,4.63,3.26),Steel,R(-14,0,6));
    }
}

void runnerArm(FHand U,FHand F,FHand H,FHand D,const FLimb& L,double S)
{
    const V A=L.Shoulder, B=L.Elbow, Palm=FoeMotion::Palm(0,S>0);
    U.oval(A,V(15.9,16.6,13.1),Worn,R(18,14*S,27*S));
    U.span(Sculpt::LongBone,at(A,B,-.11),at(A,B,1.11),12.9,13.7,Bone);
    U.span(Sculpt::Tendon,A+V(2.1,2*S,2),at(A,B,.57),8.4,9.1,Worn);
    U.stem(A+V(3,6*S,0),B+V(0,6*S,0),2.3,Fold);
    U.span(Sculpt::Tendon,at(A,B,.13)+V(3,4*S,0),B+V(-1,6*S,4),6.8,6.2,Hide);
    U.bind(A,B,.30,12.3,5.4,Hide);
    if (S>0)
    {
        const FSurface Cap{Sculpt::Pauldron,A+V(1,1.01,3.3),V(21.8,23.2,15.6),R(7,-4,17)};
        Cap.draw(U,Steel);
        U.bind(A,B,.42,10.9,2.1,Flax);
        U.span(Sculpt::Scale,A+V(8,-2,6),A+V(13,7,-9),5.7,12.5,Iron,V(1,.3,.04));
        U.span(Sculpt::Scale,A+V(5,9,6),A+V(9,12,-4),4.73,8.56,Steel,V(1,1,0));
        U.disc(Cap.point(.73,.94,.74),V(1,.17,0),4.14,2.95,Bronze);
        U.strip(Cap.point(-5,2.76,.33),Cap.point(5,-.92,.56),1.23,2.37,Iron);
        U.strip(Cap.point(-2.31,.79,.41),Cap.point(-.24,2.52,.61),1.12,1.47,Edge);
        U.flap(at(A,B,.43)+V(4,2,0),at(A,B,.81)+V(5,9,-7),4.83,2.18,Flax,V(1,.4,0));
        U.flap(at(A,B,.4)+V(0,4,0),at(A,B,.86)+V(-4,11,0),4.3,2.4,Rag);
    }
    U.oval(B,V(10.7,13.4,9.2),Worn,R(14,-12*S,31*S));
    const V Wrist=at(B,Palm,.75);
    F.span(Sculpt::LongBone,B+V(-1.65,1.6,2),Wrist+V(1.6,1.6,2),6.3,6.7,Bone,V::UpVector);
    F.span(Sculpt::LongBone,B-V(1.72,1.6,2.4),Wrist+V(1.54,-1.6,-2.4),5.1,6.3,Worn,-V::UpVector);
    F.stem(B+V(0,5*S,3),Wrist+V(0,4*S,-2),1.9,Fold);
    F.bind(B,Palm,.7,11.9,5.6,Hide);
    F.bind(B,Palm,.61,11.2,2.6,Flax);
    H.oval(Palm,V(15,10.2,13),Worn,R(-19,0,22*S));
    H.strip(Palm+V(-4,3*S,3),Palm+V(4,4*S,1),2.2,2.6,Fold);
    H.strip(Palm+V(-5,2*S,2),Palm+V(1,4*S,-4),2.1,2.7,Flax);
    for (int I=-1; I<=1; ++I)
    {
        const auto Digit=FoeMotion::Finger(0,I);
        const V Root=Palm+Digit.Root, Knuckle=Palm+Digit.Joint;
        D.stem(Root,Knuckle,3.1,Bone);
        D.oval(Knuckle,V(3.6,3.6,4.1),Worn);
        D.fang(Knuckle,Palm+Digit.Tip,3.6,Bone);
    }
    H.fang(Palm+V(-1,-3.6*S,1),Palm+V(1.2,-7.1*S,-10),4.4,Worn);
}

void runnerLeg(FHand T,FHand L,FHand F,const FLimb& Rig,double S)
{
    const V H=Rig.Hip, K=Rig.Knee, A=Rig.Ankle, B=Rig.Boot;
    T.oval(H,V(15,14,15),Worn);
    T.span(Sculpt::LongBone,at(H,K,-.09),at(H,K,1.12),14.9,15.5,Bone);
    T.span(Sculpt::Tendon,H+V(2,4*S,0),K+V(-1,7*S,0),3.5,2.8,Fold);
    T.span(Sculpt::Tendon,H+V(-5,2*S,0),K+V(-3,4*S,0),7,7.8,Hide);
    T.oval(K,V(13.4,14.7,9.2),Worn,R(-14,S*13,4));
    if (S<0) T.bind(H,K,.48,12.3,6.6,Fold);
    L.form(Sculpt::Scale,K+V(4,0,0),V(11,13,16),S>0 ? Iron:Bone,R(5,17*S,5*S));
    L.span(Sculpt::LongBone,at(K,A,-.104),at(K,A,1.096),11.7,12.1,Bone);
    L.span(Sculpt::LongBone,K+V(-1,5*S,0),A+V(-1,3.1*S,0),5.3,4.6,Worn,V(0,S,0));
    L.bind(K,A,.81,11.8,7.8,S>0 ? Hide:Iron);
    if (S>0)
    {
        L.bind(K,A,.64,11.6,5.7,Flax);
        L.bind(K,A,.48,12.6,6.1,Hide);
        L.flap(at(K,A,.59)+V(0,4,0),A+V(6,11,3),4.3,2.4,Flax);
    }
    sole(F,Rig,0,S);
    F.oval(A+V(0,0,-.1),V(14.7,13.6,12.9),Worn);
    F.lump(A+V(-4,0,4),B+V(13,1.2*S,-3),13.2,9.9,S>0 ? Hide : Bone);
    F.box(B+V(.8,0,.2),V(5,15.7,10),Hide,R(-9,5*S,0));
    for (int I=-1; I<=1; ++I)
    {
        const V Toe=B+V(10.-I*S,4.4*I+1.2*S,-1.7);
        F.stem(Toe-V(6,0,0),Toe,4.2,S<0 ? Bone : Steel);
        F.fang(Toe,Toe+V(6.-I*I,.27*I,-3.5),4.8,Worn);
    }
}

void runner(FBody& Body)
{
    skull({Body[FoeMotion::Head]},{Body[FoeMotion::Jaw]});
    ribcage({Body[FoeMotion::Torso]});
    mantle(Body,0);
    pinBelt({Body[FoeMotion::Pelvis]},{Body[FoeMotion::Hem]},{Body[FoeMotion::Tassel]});
    for (int Side=0; Side<2; ++Side)
    {
        const FLimb L=FoeMotion::Landmarks(0,Side);
        const double S=Side ? 1. : -1.;
        runnerArm({Body[FoeMotion::UpperArmL+Side]},{Body[FoeMotion::ForearmL+Side]},
                  {Body[FoeMotion::WristL+Side]},{Body[FoeMotion::ClawL+Side]},L,S);
        runnerLeg({Body[FoeMotion::ThighL+Side]},{Body[FoeMotion::ShinL+Side]},
                  {Body[FoeMotion::FootL+Side]},L,S);
    }
}

void diver(FHand H,FHand J)
{
    // Swollen face pushed through the remains of a diving cowl. The
    // flange survives over one eye, the opposite cheek has pulled loose.
    const FSurface Cowl{Sculpt::Caul,V(7.6,-9.2,179.4),V(51.9,51.2,50.9),R(-6,-2,5)};
    Cowl.draw(H,Bog);
    H.oval(V(25,-9,169.8),V(19.4,32.3,17.4),Ink,R(9,3,12));
    J.form(Sculpt::Mandible,V(21,-9,162.2),V(27,32.3,14),Bog,R(-11,0,14));
    J.span(Sculpt::Tendon,V(30,-24,168),V(31,4,161),7.2,6.7,Wax);
    J.span(Sculpt::Rib,V(31,-19,165),V(32,3,160),4.4,3.1,Bog);
    H.span(Sculpt::Tendon,V(26,-8,185),V(36,-8,175),10,11,Bog);
    H.span(Sculpt::Tooth,V(35,-8,176),V(34,-8,182),4.6,4.1,Ink);
    const V Eye=Cowl.point(10.8,6.68,.3);
    H.oval(Eye,V(6,12.6,8.7),Ink,R(3,9,-23));
    H.oval(Eye+V(2.38,0,-.4),V(4.75,7.91,5.68),Bone,R(0,0,-16));
    H.disc(Eye+V(4.63,-.79,-.52),V(1,0,-.3),3.04,.81,Ink,.72);
    H.span(Sculpt::Rib,Cowl.point(3.2,6.9),Cowl.point(18,13.71),6.84,5.91,Bog);
    H.span(Sculpt::Rib,Cowl.point(6.1,1.4),Cowl.point(16.8,4.6),4.6,4.2,Wax);
    // Waterlogged cheek folds form a ragged operculum along one side.
    for (int I=0;I<3;++I)
    {
        const V Lip=Cowl.point(15.2+2.87*I,.9-I*3.3);
        const V Tear=Lip+V(-3.2-I,I+.9,-12.+2*I);
        H.span(Sculpt::Tendon,Lip,Tear,4.6,5.1,I==1 ? Wax:Bog,V(1,1,0));
        H.span(Sculpt::Tooth,Lip+V(1,-1,.1),Tear+V(.4,-2.3,2),1.7,2.1,Fold,V(1,1,0));
    }
    H.span(Sculpt::Tendon,V(25,11,183),V(26,8,161),8.7,10.4,Wax);
    H.span(Sculpt::Tendon,V(29.2,6.3,181),V(27.4,7,166.3),4.95,5.26,Bog,V(1,.68,0));
    H.span(Sculpt::Tooth,V(27,10,171),V(28.5,12,161.9),3.84,4.21,Worn);
    H.span(Sculpt::Tooth,V(24,8,167),V(20,6,155),6.2,6.7,Bog);
    H.span(Sculpt::Rib,V(28,-21,178),V(32,-6,177),7.8,5.9,Bog);
    H.span(Sculpt::Tendon,V(31,-11,177),V(29,4,172),7.3,4.8,Wax);
    for (int I=-3; I<=3; ++I)
    {
        if (I==1) continue;
        const V Root(33-I*I*.48,-9+I*3.4,177-I*.89);
        H.span(Sculpt::Tooth,Root,Root+V(1.6,.35*I,I==-2 ? -9. : -6.-I*.54),4.6,4.2,Worn);
    }
    J.span(Sculpt::Tusk,V(32,-14,164),V(36,-13,170),4.8,4.7,Worn);
    J.span(Sculpt::Tooth,V(32,-6,163),V(35,-5,169),3.8,3.7,Worn);
    H.stem(V(29,-22,174),V(29,-18,165),1.9,Fold);
    H.span(Sculpt::Tendon,V(29,3,174),V(29,1,162),2.8,2.4,Bog);
    H.stem(V(30,1,170),V(31,-3,162),1.5,Fold);

    const V Socket(30,-19.5,187), Axis(1,-.26,.14);
    H.form(Sculpt::Bandage,Socket-Axis*7.,V(24,26,12),Tar,
           FRotationMatrix::MakeFromZX(Axis,V::UpVector).Rotator());
    H.disc(Socket,Axis,21,7,Oxide);
    H.disc(Socket+Axis*3.6,Axis,18.4,2.4,Brass);
    H.disc(Socket+Axis*4.9,Axis,14.5,1.2,Ink);
    // Cloudy glass in the dented cup. Set a crescent of dull metal
    // against the green and leave one gap in the ring of fasteners.
    const V Lens=Socket+Axis*5.25, N=Axis.GetSafeNormal();
    const V Right=V::CrossProduct(V::UpVector,N).GetSafeNormal();
    const V Up=V::CrossProduct(N,Right);
    H.oval(Lens,V(1.96,12.83,12.71),Sail,FRotationMatrix::MakeFromX(N).Rotator());
    H.strip(Lens+Up*4.65+N*.63, Lens+Up*3.72+Right*3.16+N*.61,1.13,.94,Steel,N);
    H.strip(Lens+Up*3.72+Right*3.16+N*.61,Lens+Up*.47+Right*5.16+N*.56,.84,.81,Edge,N);
    for (int I=0; I<5; ++I)
    {
        const double A=I*1.25664+.32;
        const V Dial=Socket+Axis*4.73+V(2.1*FMath::Cos(A)-1.16*FMath::Sin(A),8.1*FMath::Cos(A),8.1*FMath::Sin(A));
        H.disc(Dial,Axis,I==1 ? 1.56:1.96,I==1 ? .34:1.83,I==1 ? Ink:Steel);
    }
    const V Split=Lens+N*1.1+Right*1.62-Up*.54;
    H.strip(Lens-Right*4.12-Up*4.81+N*.5,Split,1.01,.93,Ink,N);
    H.strip(Split,Lens-Right*1.22+Up*6.12+N*.52,.94,.86,Iron,N);
    H.strip(Split,Lens+Right*5.97-Up*2.22+N*.68,.66,.83,Ink,N);
    H.strip(V(31,-27,187),V(13,-33,186),8,4,Hide,-V::RightVector);
    H.strip(V(12,-33,186),V(-7,-31,181),8,4,Hide,-V::RightVector);
    H.disc(V(9,-34,185),V::RightVector,8,5,Bronze);
    H.strip(V(7,-35,182),V(11,-33,153),3.5,2.7,Tar,-V::RightVector);
    H.strip(V(13,-32,181),V(19,-35,160),2.9,2.3,Sail,-V::RightVector);
    // Shells cluster in the lee of the flange. Each grows at its own
    // angle to the skull. Two have chipped lips and one is just a scar.
    struct FShell { double Y,Z,Width; };
    constexpr FShell Colony[]={{.7,16.83,6.72},{7.09,17.18,4.77},{4.45,12.58,3.78},{-2.82,20.34,3.11}};
    for(const FShell& Shell:Colony)
    {
        const V P=Cowl.point(Shell.Y,Shell.Z);
        const V Out=Cowl.Slant.RotateVector(V(1,Shell.Y*.071,Shell.Z*.052)).GetSafeNormal();
        const double D=Shell.Width;
        H.disc(P+Out*(D*.08),Out,D,D*.72,D>4 ? Worn:Wax,.93);
        H.disc(P+Out*(D*.442),Out,D*.57,.66,D>4 ? Soot:Bog,.91);
        if(D>4)
            H.span(Sculpt::Tooth,P+V(0,-.35*D,0),P+Out*.82*D+V(0,-.17*D,.03),
                   1.81,2.07,Bone);
    }
}

void divingRig(FHand T)
{
    T.form(Sculpt::OilCoat,V(-8,0,122.7),V(94,107,98),Tar,R(5,0,5));
    T.form(Sculpt::Belly,V(10,-1,121),V(70,87,75),Bog);
    const FSurface Skin{Sculpt::Belly,V(23,-3,120),V(61,76,64),R(-5,-6,-7)};
    Skin.draw(T,Wax);
    T.form(Sculpt::Caul,V(10,33,160),V(37,34,33),Bog,R(-17,0,13));
    // Tilt the flange below the jaw's sweep. A soft seal, narrower
    // towards the front, keeps the neck attached as the diver lunges.
    T.form(Sculpt::Bandage,V(-6,2,150),V(58,65,19),Sail,R(-16,2,4));
    const V Neck(-6,-5,153), Axis(.26,-.11,1);
    T.disc(Neck,Axis,70,10,Oxide,1.06);
    T.disc(Neck+Axis*4.6,Axis,71.4,4.3,Bronze,1.06);
    for (double S : {-1.,1.})
    {
        // Torn lapels follow the bulge rather than disappearing into it.
        const V Top(19,23*S,153+2*S), Mid(35,28*S,139), Hem(36,30*S,107);
        T.flap(Top,Mid,19.4,9.1,Sail,V(1,.62*S,0));
        T.flap(Mid,Hem,19.2,12.7,Tar,V(1,.72*S,0));
        T.flap(Mid+V(3,2*S,1),Hem+V(5,9*S,-8-S*10),11.27,6.24,Sail,V(1,.72*S,0));
        T.span(Sculpt::Tendon,Mid+V(4.6,-4.23*S,.75),Hem+V(4.82,-4.58*S,-12),
               2.25,2.36,Flax,V(1,.58*S,0));
        T.flap(Hem,V(26,32*S,86+9*S),14,7,Sail,V(1,.76*S,0));
        T.strip(Mid+V(4,-6*S,1),Hem+V(3,-5*S,0),3.1,3.2,Hide,V(1,.6*S,0));
        T.strip(Hem+V(0,5*S,3),V(26,39*S,80-S*7),4.2,3,Tar);
        for (int I=0; I<3; ++I)
            T.disc(at(Mid,Hem,.18+.37*I)+V(6.65,-.82*S,0),V(1,.7*S,0),4.61,3.24,I ? Bronze:Steel);
    }
    // Follow the crease cut into the hanging skin. A pair of short
    // chords at each loop keeps the cord against the bulge. One loop
    // has snapped. The loose end trails back over the wound.
    const auto Split=[&](double Y,double Offset=0.,double Lift=0.)
    {
        const double Z=.36*Y-6.43+.69*FMath::Sin(Y*.29)+Offset;
        return Skin.point(Y,Z,Lift);
    };
    constexpr double Stations[]={-21.4,-15.3,-10.6,-4.7,-.1,4.1,9.8,14.6,19.3};
    for (int I=0;I<8;++I)
    {
        const double A=Stations[I], B=Stations[I+1], Y=(A+B)*.5;
        const V From=Split(A-.41), To=Split(B+.63);
        T.span(Sculpt::Tendon,From,To,I==3 ? 3.43:2.47,I==3 ? 4.31:2.84,Fold);
        if(I==0 || I==3 || I==5 || I==7)
            T.span(Sculpt::Tendon,Split(A-1.,1.22,.27),Split(B+.56,2.47,.74),2.64,3.72,Bog);
        T.span(Sculpt::Tendon,Split(A-.56,-1.65),Split(B+.52,-1.68),2.36,2.6,Bog);
        if (I==2) continue;
        const double Shift=I%2 ? 1.22:1.87;
        const V Lower=Split(Y+Shift,-4.1-.53*(I%3)), Cross=Split(Y,.15,1.71+.47*(I%2));
        const V Upper=Split(Y-Shift,4.32+.49*((I+2)%3),.08);
        T.stem(Lower,Cross,I==1 ? .95:1.18,Soot);
        T.stem(Cross,Upper,1.24,I==4 ? Hide:Soot);
        if (I%2) T.stem(Upper,Split(Y+.4,4.21,.32),1.53,Hide);
        if (I==1 || I==5)
        {
            const V Fray=Upper+V(1.87,-.67,1.29);
            T.stem(Upper,Fray,1.54,Fold);
            T.span(Sculpt::Tendon,Fray,Split(Y+1.65,-1.87,2.68),1.31,.86,Flax);
        }
    }
    T.stem(Split(-8.7,-3.8),Split(-6.1,-7.3,.31),1.48,Soot);
    T.stem(Split(-6.1,-7.3,.31),Split(-6.6,-12.4,.66),1.37,Soot);
    T.strip(V(40,19,137),V(32,23,146),3.2,4,Hide);
    T.strip(V(41,19,137),V(34,19,125),3.2,3,Hide);

    // Corroded tank in a saddle, with an elbow of rubber hose over the
    // left shoulder. The highest fittings sit below the skull.
    const V Base(-48,-18,95), Top(-37,-27,173);
    T.stem(Base,Top,36,Oxide);
    T.wrap(Base,Top,.15,38,8,Hide);
    T.wrap(Base,Top,.64,38,8,Hide);
    T.wrap(Base,Top,.96,39,6,Bronze);
    T.stem(Top,Top+V(2,-2,9),16,Iron);
    T.stem(Top+V(2,-2,7),V(-27,-49,179),9,Iron);
    T.stem(V(-27,-49,179),V(0,-49,166),9,Iron,3);
    T.stem(V(0,-49,166),V(8,-34,152),9,Iron,3);
    T.stem(V(7,-37,156),V(11,-32,149),13,Bronze);
    T.box(V(-52,10,122),V(14,35,53),Iron,R(-5,-4,8));
    T.box(V(-59,9,128),V(7,27,28),Rust,R(-5,-4,8));
    T.strip(V(-61,-4,140),V(-59,23,115),4.8,4,Steel);
}

void timekeeper(FHand P,FHand H,FHand Dangler)
{
    P.oval(V(-1,0,81),V(77,91,49),Tar);
    P.disc(V(0,0,94),V(.074,0,1),86,13,Hide,1.09);
    P.disc(V(0,0,90),V(.074,0,1),87,2.9,Soot,1.1);
    P.box(V(42,1,92),V(6,16,11),Bronze,R(-2,0,-3));
    P.box(V(45,1,92),V(2,9.1,5),Hide);
    P.box(V(46,5,92),V(2,9.3,2.2),Brass);
    // Brass clock remnant on the belt, stopped at 02:16.
    const auto Strap=FoeMotion::DropGuide(1,true);
    const V WatchFace=Strap.Mid+V(0,0,-3), D(.91,-.38,0);
    P.strip(V(41,-14,95),Strap.Pin,6,3,Soot);
    Dangler.strip(Strap.Pin,WatchFace,6,3,Soot);
    Dangler.disc(WatchFace,D,21,7,Oxide);
    Dangler.disc(WatchFace+D*3.2,D,19,3,Bronze);
    Dangler.disc(WatchFace+D*4.8,D,15.7,1.1,Worn);
    const V Pin=WatchFace+D*5.5;
    Dangler.strip(Pin,Pin+V(2.3,6,-.73),1.3,1.2,Ink,D);
    Dangler.strip(Pin,Pin+V(1.4,3.9,1.8),1.6,1.3,Iron,D);
    P.box(V(35,28,83),V(15,21,24),Soot,R(-7,35,5));
    P.box(V(41,33,89),V(5,23,10),Hide,R(-11,35,5));
    P.disc(V(43,35,86),V(.74,.54,0),4,3,Bronze);
    H.flap(V(-12,41,94),V(-31,39,48),13,4.8,Sail,V::RightVector);
    H.flap(V(-23,36,94),V(-36,31,57),9,4.8,Tar,V::RightVector);
    H.flap(V(-17,43,89),V(-29,42,53),2.1,2.8,Tar,V::RightVector);
    H.flap(V(-32,39,57),V(-43,38,43),4.6,2.7,Sail,V::RightVector);
    H.flap(V(-29,39,52),V(-24,38,45),2.5,3.5,Sail,V::RightVector);
}

void drownedArm(FHand U,FHand F,FHand H,FHand D,const FLimb& Rig,double S)
{
    const V A=Rig.Shoulder, B=Rig.Elbow, Palm=FoeMotion::Palm(1,S>0);
    U.form(Sculpt::Pauldron,A,V(42,37,43),Sail,R(4,21*S,17*S));
    U.lump(A-(B-A)*.25,B+(B-A)*.22,34,34,Tar);
    U.bind(A,B,.21,40,11,Sail);
    U.bind(A,B,.73,33,11,Hide);
    U.wrap(A,B,.82,33.5,4,Bronze);
    U.oval(B,V(26.5,28,29),Bog);
    for (int I=0; I<3; ++I)
    {
        const V Start=at(A,B,.59)+V(-7+I*10,(12-I*I)*S,0);
        U.span(Sculpt::Scale,Start,Start+V(5+I*3,8*S,-26+I*5),6.32,8.43,Sail,V(1,S,0));
    }
    F.span(Sculpt::Tendon,B-(Palm-B)*.22,Palm+V(3.,0,0),26,25,Wax,V::UpVector);
    F.wrap(B,Palm,.71,25,9,S<0 ? Oxide : Hide);
    F.wrap(B,Palm,.56,26,3.5,S<0 ? Bronze : Flax);
    if (S<0)
    {
        F.span(Sculpt::Gauntlet,at(B,Palm,.71),at(B,Palm,.094),26,27,Iron,V::UpVector);
        F.wrap(B,Palm,.19,30,3.2,Steel);
        F.strip(B+V(1,-11,9),Palm+V(-5,-9,8),5.4,6.4,Oxide);
    }
    H.oval(Palm,V(24,23,25),S<0 ? Tar : Bog,R(24,0,13*S));
    H.strip(Palm+V(-7,4*S,8),Palm+V(5,9*S,6),4.5,3.2,S<0 ? Iron : Wax,V(0,S,1));
    H.strip(Palm+V(-7,6*S,6),Palm+V(6,9*S,3),3.5,3.8,S<0 ? Oxide : Bog,V(0,S,1));
    for (int I=-1; I<=1; ++I)
    {
        const auto Digit=FoeMotion::Finger(1,I);
        const V Root=Palm+Digit.Root, Curl=Palm+Digit.Joint;
        D.stem(Root,Curl,6.3,S<0 ? Sail : Wax);
        D.oval(Curl,V(6.8,6.7,6.4),S<0 ? Sail : Bog);
        D.stem(Curl,Curl+V(-3,0,-10+3*I*I),5.9,S<0 ? Tar : Bog);
        D.fang(Curl+V(-2,0,-7+3*I*I),Palm+Digit.Tip,5.4,Worn);
    }
    H.lump(Palm+V(-3,-7*S,4),Palm+V(4,-14*S,-10),7.4,8,S<0 ? Tar : Wax);
}

void drownedLeg(FHand T,FHand L,FHand F,const FLimb& Rig,double S)
{
    const V H=Rig.Hip, K=Rig.Knee, A=Rig.Ankle, B=Rig.Boot;
    T.lump(H+(H-K)*.48,K+(K-H)*.39,36,38,Tar);
    T.bind(H,K,.31,37,7,Sail);
    T.bind(H,K,.76,34,7.2,Hide);
    T.oval(K,V(31,32,29),S>0 ? Bog : Tar);
    L.lump(K+V(1,0,9),A-V(0,0,9),29,31,S>0 ? Bog : Sail);
    L.bind(K,A,.53,32.9,20.7,Oxide);
    L.bind(K,A,.31,34.3,5.4,Steel);
    L.bind(K,A,.78,33.4,4.3,Bronze);
    L.strip(at(K,A,.29)+V(15,0,0),at(K,A,.74)+V(16,0,0),9,4,Iron);
    sole(F,Rig,1,S);
    F.disc(B+V(8,1*S,5.6-Rig.SoleHeight),V::UpVector,33,2,Steel,.94);
    F.oval(A,V(29,29,22),Hide);
    F.form(Sculpt::Boot,B+V(.94,1*S,5.2),V(43,31,24),Oxide,R(0,3*S,0));
    F.strip(B+V(9,-12,6),B+V(9,12,6),5.6,4.6,Bronze,V::UpVector);
    F.oval(B+V(16,2*S,-2.4),V(17,28,12),Steel,R(-11,8*S,0));
    F.strip(B+V(-2,-13,5),B+V(4,11,9),4.8,4.9,Hide,V::UpVector);
    F.strip(B+V(-2,18*S,-4),B+V(4,10*S,8),4.8,4.8,Hide,V::RightVector);
    F.disc(B+V(0,16*S,1),V::RightVector,4.1,4.3,Bronze);
}

void drowned(FBody& Body)
{
    diver({Body[FoeMotion::Head]},{Body[FoeMotion::Jaw]});
    divingRig({Body[FoeMotion::Torso]});
    mantle(Body,1);
    timekeeper({Body[FoeMotion::Pelvis]},{Body[FoeMotion::Hem]},{Body[FoeMotion::Tassel]});
    for (int Side=0; Side<2; ++Side)
    {
        const FLimb L=FoeMotion::Landmarks(1,Side);
        const double S=Side ? 1. : -1.;
        drownedArm({Body[FoeMotion::UpperArmL+Side]},{Body[FoeMotion::ForearmL+Side]},
                   {Body[FoeMotion::WristL+Side]},{Body[FoeMotion::ClawL+Side]},L,S);
        drownedLeg({Body[FoeMotion::ThighL+Side]},{Body[FoeMotion::ShinL+Side]},
                   {Body[FoeMotion::FootL+Side]},L,S);
    }
}

// The pair of horns sweep out from the same roots then curl back in.
// Receding collars and growth lines follow each bend, even on the rear.
void horn(FHand H,double S)
{
    const V Root(11,26*S,254), Shoulder(14,43*S,260);
    const V Hook(3+5*S,64*S,264+3*S), Bend(-10+5*S,75*S,284+4*S);
    const V Tip(-4+6*S,(65+3*S)*S,310+5*S);
    const V Out(.41,S,.2);
    H.oval(Root,V(33,34,37),Ash,R(0,0,-21*S));
    H.span(Sculpt::Horn,Root-V(1,3*S,1),Hook+V(-1,7*S,0),36,34,Soot,-V::UpVector);
    H.span(Sculpt::Horn,Shoulder-V(1,4*S,2),Hook+V(-6,8*S,2),28,29,Hide,-V::UpVector);
    H.span(Sculpt::Horn,Hook+V(1,-3*S,-5),Bend+V(-2,3*S,10),25,26,Worn,Out);
    const V Crown=at(Hook,Bend,.28);
    H.span(Sculpt::Tusk,Crown,Tip,19.7,19.4,Bone,Out);
    H.wrap(Root,Shoulder,.51,35,6.1,Hide);
    H.wrap(Shoulder,Hook,.23,29.7,3.8,Soot);
    H.wrap(Hook,Bend,.26,24,2.5,Hide);
    // Unequal repairs. One face is notched almost to the outer growth ring.
    if (S>0)
    {
        H.bind(Crown,Tip,.139,24.6,6.8,Flax);
        H.wrap(Crown,Tip,.121,25.1,1.63,Hide);
    }
    else
    {
        const V Cut=at(Hook,Bend,.48)+V(10.3,0,0);
        H.span(Sculpt::Tooth,Cut,Cut+V(-2,-9,6),3.9,2.2,Soot);
        H.strip(Cut,Cut+V(-4,4,5),1.26,1.97,Worn);
    }
}

void wardenFace(FHand H,FHand J)
{
    const FSurface Mask{Sculpt::WardenMask,V(13.8,0,241.7),V(68,69,62),R(-6,0,1)};
    Mask.draw(H,Ash);
    H.oval(V(37,0,223),V(28,41,23),Ink);
    J.form(Sculpt::Mandible,V(32,0,214),V(38,42,19),Slate,R(-7,0,0));
    H.form(Sculpt::Caul,V(41,0,231),V(21,32,15),Slate,R(-12,0,0));
    // A chipped forehead keel runs into two overlapping brow plates.
    const V Ridge=Mask.point(0,14);
    H.span(Sculpt::Scale,Ridge,Mask.point(-1,25),9.43,14.2,Steel);
    H.span(Sculpt::Scale,Ridge,Mask.point(.6,2),9.5,11.7,Slate);
    H.strip(Ridge+V(4,0,1),Mask.point(.8,5,3.1),1.9,2.8,Ink);
    // Broken ridges run across the mask. Unequal flakes expose dull
    // iron beneath the old cinder, catching the lantern from below.
    H.span(Sculpt::Scale,Mask.point(-6.1,14,1.27),Mask.point(-10.3,24,1.87),
           7.94,10.91,Slate,V(1,-.4,.17));
    H.strip(Mask.point(-13,17.8,2.21),Mask.point(-4,13.3,3.4),1.46,2.66,Steel);
    H.span(Sculpt::Tooth,Mask.point(5.7,16.2,2.16),Mask.point(16.2,21.8,3.7),
           4.28,4.76,HideRed,V(1,.24,.29));
    J.span(Sculpt::Scale,V(35,0,214),V(29,0,195),17,18,Ash);
    for (double S : {-1.,1.})
    {
        horn(H,S);
        // Set the eyes back in their sockets, with a narrow, dull amber
        // catch under each brow. Nothing on the horn roots emits light.
        const V Inner(43,6.2*S,241), Outer(34,25*S,249);
        H.span(Sculpt::Rib,Inner,Outer,10.4,9.6,Ink,V(1,.49*S,0));
        H.oval(V(43.71,14.67*S,244.71),V(6.02,10.8,4.69),Coal,R(-7,-18*S,-26*S));
        H.oval(V(46.43,14.1*S,244.81),V(1.7,1.72,3.39),Ink,R(-7,-18*S,-11*S));
        const V RidgeEnd=Mask.point(24.1*S,15.7);
        H.span(Sculpt::Tendon,RidgeEnd,Inner+V(1.,0,3.7),9,8.8,HideRed);
        H.span(Sculpt::Scale,Mask.point(22*S,16.7),Mask.point(30*S,19.),11.2,12.4,Slate);
        const V Brows=Inner+V(2.3,1.2*S,4.94), Crown=RidgeEnd+V(3.66,-2*S,0);
        H.span(Sculpt::Rib,Brows,Crown,4.44,4.21,Steel,V(1,.62*S,.43));
        H.span(Sculpt::Tooth,at(Brows,Crown,.48)+V(1.6,0,.74),Crown+V(-1.,5.4*S,3.19),
               3.89,3.46,Slate,V(1,S,.39));
        H.span(Sculpt::Claw,V(27,22*S,241),V(1,41*S,206),20,20,Ash,V(1,.43*S,0));
        H.span(Sculpt::Scale,V(39,15*S,238),V(22,33*S,248),8.2,9.7,HideRed,V(1,S,0));
        H.span(Sculpt::Scale,V(38,17*S,238),V(23,32*S,217-3*S),11.3,14.2,Slate,V(1,.8*S,0));
        H.span(Sculpt::Tooth,V(41,17*S,238),V(32,29*S,235+2*S),6.93,5.63,Worn,V(1,.6*S,0));
        H.oval(V(49.22,7*S,232.2),V(3.7,7.06,4.19),Ink,R(-14,12*S,-29*S));
        J.span(Sculpt::LongBone,V(21,17*S,226),V(40,14*S,214),11,9,Ash);
        // Tusk roots follow the moving mandible. A single cracked tip
        // shows past a dull worn ridge on the longer side.
        const V Socket(41,15*S,215), Tip(56,17*S,237+4*S);
        J.span(Sculpt::Tusk,Socket,Tip,13.6,12.37,Bone);
        J.bind(Socket,Tip,.143,13.12,4.84,Worn);
        J.wrap(Socket,Tip,.164,13.58,1.38,Fold);
        if(S>0)
        {
            J.span(Sculpt::Tooth,at(Socket,Tip,.45)+V(1.,1.62,-1.82),Tip+V(-2.94,4.5,-3.68),
                   5.89,5.62,Worn);
            J.strip(at(Socket,Tip,.77)+V(2.18,1.69,-1.35),at(Socket,Tip,.56)+V(3.92,-1.36,-2.61),
                    .87,1.66,Fold);
        }
        J.span(Sculpt::Tooth,V(45,8*S,215),V(53,7*S,224+S),6.5,6.7,Worn);
        H.span(Sculpt::Tooth,V(47,10*S,232),V(52,8*S,219+2*S),6,6.1,Worn);
        H.span(Sculpt::Tooth,V(48,3.1*S,231),V(53,4*S,224+S),5.2,4.9,Worn);
        H.span(Sculpt::Tendon,V(42,18*S,232),V(37,18*S,220),3.6,4.2,HideRed);
    }
}

void burden(FHand T)
{
    T.form(Sculpt::Breastplate,V(-7,0,171),V(91,132,112),Ash,R(-8,0,0));
    const FSurface Cuirass{Sculpt::Breastplate,V(7,0,171),V(74,124,110),R(-4,0,0)};
    Cuirass.draw(T,Iron);
    T.oval(V(1,0,155),V(79,88,88),HideRed);
    T.form(Sculpt::Bandage,V(0,0,214),V(76,77,23),Iron,R(-12,0,0));
    T.disc(V(2,0,220),V(.22,0,1),78,4,Steel);
    for (double S : {-1.,1.})
    {
        T.lump(V(3,1*S,209),V(-1,72*S,194),58,56,HideRed);
        // Faceted tassets follow the actual plate, including the deep
        // compression crease beneath the first row.
        for (int J=0; J<3; ++J)
        {
            const V A=Cuirass.point(3*S,4-J*13.,.91);
            const V B=Cuirass.point(21*S,6-J*13.,1.43);
            const V C=Cuirass.point((43-2*J)*S,11-J*13.,1.24);
            const V Rim(1.93,0,-4.1);
            for (int Panel=0;Panel<2;++Panel)
            {
                const V Start=Panel ? B:A, End=Panel ? C:B;
                const V Face(1,(.17+.39*Panel)*S,0);
                const bool Bent=S<0 && J==1 && Panel==1;
                const V Outer=End+(Bent ? V(1.78,-1.35,-6.12):V::ZeroVector);
                T.span(Panel ? Sculpt::Scale:Sculpt::Bandage,Start,Outer,
                       Panel ? 8.42:5.72,Bent ? 11.1:13.68,J==0 ? Iron:Slate,Face);
                T.strip(Start+Rim,Outer+Rim,2.63,4.17,Bent ? Bronze:J==1 ? Rust:Steel,Face);
                if(Panel==1)
                {
                    const V Stem=at(Start,Outer,.53)+V(1.4,1.1*S,4.4);
                    const V Tip=Outer+V(5.73,3.17*S,-9.41-J*1.1);
                    T.span(Sculpt::Scale,Stem,Tip,7.93,15.2,Bent ? Rust:J==2 ? Slate:Steel,Face);
                }
            }
        }
        T.span(Sculpt::Bandage,V(40,9*S,201),V(25,54*S,214),10.37,16.52,Iron,V(1,.2*S,.2));
        T.span(Sculpt::Rib,V(44,9*S,195),V(28,54*S,208),6.3,4.3,Bronze);
        T.disc(V(38,34*S,208),V(1,.41*S,.2),6.21,6.32,S<0 ? Bronze:Steel);
        T.span(Sculpt::Scale,V(36,18*S,202),V(32,36*S,183),12,19,Slate);
        T.span(Sculpt::Scale,V(-29,29*S,213),V(-62,47*S,179),28,29,Fold,V(-1,S,0));
        T.span(Sculpt::Scale,V(-42,31*S,201),V(-63,57*S,131+7*S),28,34,Ash,V(-1,S,0));
        if (S<0) T.flap(V(-49,31*S,161),V(-52,38*S,103),19,6,Fold,V(-1,S,0));
    }
    T.oval(V(35,0,186),V(22,30,48),Iron);
    T.strip(V(47,0,199),V(44,0,154),9,6,Steel);
    T.box(V(43,0,197),V(9,20,20),Bronze,R(-8,0,45));
    T.box(V(48,0,197),V(5,13,13),Iron,R(-8,0,45));

    // Cut timbers with splintered ends cinched to a crooked pack frame.
    // The strap runs across the chest, well clear of the head and arms.
    T.span(Sculpt::Bandage,V(49.5,8.2,170.5),V(32,-53,214),7.21,12.86,Rag);
    T.span(Sculpt::Bandage,V(48,1.08,177.25),V(35,35,139),7.21,12.86,Hide);
    T.strip(V(53,4,178),V(36,-53,217),2.1,3.4,Flax);
    T.strip(V(44,-17,191),V(45,-12,197),4.7,6,Bronze);
    T.strip(V(51,-1,170),V(51,9.8,179.3),4.7,6,Bronze);
    for (int I=0; I<3; ++I)
    {
        const V A(-47-I*5,-35+I*19,107+11*I), B(-67-I*2,-15+I*17,242-15*I);
        T.strip(A,B,17,19,Pine);
        T.strip(B+V(-4,4,-8),B+V(-6,5,10-I*2),6,6,Flax);
        T.strip(B+V(3,6,-16),B+V(3,7,6),3,5,Soot);
    }
    T.strip(V(-78,-27,203),V(-81,25,189),8,6,Hide);
    T.strip(V(-74,-39,146),V(-76,19,137),10,6,Hide);
}

void brokenSash(FHand P,FHand H,FHand D)
{
    P.oval(V(1,0,118),V(70,91,58),Ash);
    P.disc(V(0,0,127),V(0,.063,1),78,20,Hide,1.27);
    P.disc(V(0,0,134),V(0,.063,1),79,5,Bronze,1.27);
    P.box(V(38,0,125),V(14,35,22),Iron,R(1,-7,0));
    P.box(V(45,0,125),V(6,26,17),Steel,R(1,-7,0));
    P.box(V(48,0,125),V(4,16,10),Soot,R(1,-7,0));
    P.strip(V(39,-19,116),V(35,17,117),8,10,Fold);
    for (int I=-2; I<3; ++I)
    {
        const V Top(36-2.*I*I,10*I,116);
        const V Hem(34-2.*I*I,12.*I+4,67+6*I*I+4*I);
        H.flap(Top,Hem,12.6,6.4,I%2 ? Fold : Rag);
        if (I%2) H.strip(Top+V(3,5,0),Hem+V(2,6,-11),2.9,3.4,Rag);
    }
    for (double S : {-1.,1.})
    {
        P.strip(V(21,40*S,130),V(3,43*S,101),16,12,Iron,V::RightVector);
        P.disc(V(25,45*S,121),V(.43,S,0),7,5,Bronze);
    }
    const auto Keeper=FoeMotion::DropGuide(2,true);
    D.disc(Keeper.Pin,V(.51,1,0),7.2,5.3,Bronze);
    D.flap(Keeper.Pin,Keeper.Tip,13.2,4.8,Fold,V::RightVector);
    D.flap(Keeper.Pin+V(3,0,0),at(Keeper.Mid,Keeper.Tip,.78)+V(4,2,0),6.4,3.6,Rag,V::RightVector);
    D.disc(Keeper.Mid,V(.43,1,0),15,6.3,Bronze);
    D.disc(Keeper.Mid+V(1.52,3.26,0),V(.43,1,0),10,2.,Iron);
    D.box(Keeper.Mid+V(2.1,4.1,0),V(4.8,4.4,4.8),Steel,R(0,-19,41));
}

void wardenArm(FHand U,FHand F,FHand H,FHand D,const FLimb& Rig,double S)
{
    const V A=Rig.Shoulder, B=Rig.Elbow, Palm=FoeMotion::Palm(2,S>0);
    U.oval(A,V(61,61,62),S>0 ? Iron : HideRed);
    U.span(Sculpt::Tendon,A+V(0,0,14),B-V(0,0,8),46,48,HideRed);
    U.span(Sculpt::Tendon,at(A,B,.12)+V(14,0,0),B+V(10,0,0),36,34,S>0 ? Ash:HideRed);
    U.wrap(A,B,.76,44,12,Iron);
    U.wrap(A,B,.69,46,4,Steel);
    U.oval(B,V(40,42,41),Ash);
    if (S>0)
    {
        U.form(Sculpt::Pauldron,A+V(0,4,7),V(73,75,46),Iron,R(-12,9,17));
        U.span(Sculpt::Rib,A+V(30,-16,8),A+V(33,22,-6),11,8,Steel);
        U.span(Sculpt::Scale,A+V(0,13,8),A+V(-14,37,45),28,33,Slate,V(1,1,0));
        // Salvaged strips of rail wrap around a chipped shoulder rim.
        U.span(Sculpt::Scale,A+V(17,8,18),A+V(11,34,48),17,23,Steel,V(1,.61,0));
        U.span(Sculpt::Rib,A+V(36,5,2),A+V(19,30,4),7.92,5.17,Bronze,V(1,.67,0));
        U.span(Sculpt::Tooth,A+V(34,13,3),A+V(31,26,-15),7.18,6.91,Slate,V(1,.62,0));
        U.span(Sculpt::Scale,A+V(-3,20,4),A+V(-10,57,16),23,28,Steel);
        U.span(Sculpt::Scale,A+V(0,-4,18),A+V(-9,9,43),20,26,Slate);
        U.disc(A+V(36,3,4),V(1,.26,.27),8.7,3.4,Bronze);
    }
    else
    {
        // Three scar ridges leading down the exposed shoulder. Break
        // each across the crown so the ends sink back into the deltoid.
        for (int I=-1; I<=1; ++I)
        {
            const V Crest=A+V(30,-2+4*I,4-6*I);
            U.fang(Crest,A+V(19,14+3*I,13-4*I),4.2,Hide);
            U.fang(Crest,A+V(18,-19+3*I,-8-4*I),4.2,Hide);
        }
        U.span(Sculpt::Claw,A+V(-8,-13,6),A+V(-22,-38,34),24,27,Ash);
        U.span(Sculpt::Scale,A+V(7,-19,10),A+V(3,-43,21),17.33,19.4,Slate,V(1,-.7,.1));
    }
    // An angled gauntlet sits along the forearm rather than across the
    // elbow. Three independent claws and a thumb follow the palm.
    F.span(Sculpt::Gauntlet,at(B,Palm,.99),at(B,Palm,-.15),43,44,Iron,V(1,0,1));
    F.wrap(B,Palm,.12,49,9,Steel);
    F.wrap(B,Palm,.67,46,12,S>0 ? Rust : Bronze);
    F.wrap(B,Palm,.82,47,4,Steel);
    F.strip(B+V(16,0,14),Palm+V(9,0,16),17,9,Slate,V(1,0,1));
    H.oval(Palm,V(37,42,37),Ash,R(-16,0,13*S));
    H.strip(Palm+V(-5,13*S,10),Palm+V(14,10*S,7),7,6,HideRed,V(0,S,1));
    for (int I=-1; I<=1; ++I)
    {
        const auto Digit=FoeMotion::Finger(2,I);
        const V Root=Palm+Digit.Root, Curl=Palm+Digit.Joint;
        D.stem(Root,Curl,11.7,HideRed);
        D.fang(Curl+V(0,0,3),Palm+Digit.Tip,11.8,Worn);
    }
    H.lump(Palm+V(-8,-11*S,8),Palm+V(9,-22*S,-6),12,14,HideRed);
    H.fang(Palm+V(6,-19*S,-3),Palm+V(15,-18*S,-14),10,Bone);
}

void wardenLeg(FHand T,FHand L,FHand F,const FLimb& Rig,double S)
{
    const V H=Rig.Hip, K=Rig.Knee, A=Rig.Ankle, B=Rig.Boot;
    T.lump(H+V(0,0,17),K-V(0,0,16),47,48,Ash);
    T.span(Sculpt::Tendon,H+V(11,6*S,7),K+V(7,4*S,4),34,31,HideRed);
    T.bind(H,K,.65,44,11,Hide);
    T.wrap(H,K,.73,44.6,3.2,Bronze);
    T.oval(K,V(38,40,37),Ash);
    L.span(Sculpt::Gauntlet,at(K,A,1.09),at(K,A,-.159),39,38,Iron);
    L.wrap(K,A,.32,41,17,Slate);
    L.wrap(K,A,.50,41,5,Steel);
    L.wrap(K,A,.81,40,8,Bronze);
    L.form(Sculpt::Pauldron,K+V(14,0,0),V(18,31,34),Steel,R(12,7*S,5*S));
    L.form(Sculpt::Scale,K+V(21,0,2),V(12,19,33),Iron,R(3,7*S,0));
    L.span(Sculpt::Scale,K+V(21,0,-8),A+V(19,0,3),12,16,Steel);
    L.span(Sculpt::Claw,K+V(2,13*S,0),K+V(0,29*S,13),14,13,Slate);
    F.oval(A+V(-1,0,2),V(41,37,28),Ash);
    sole(F,Rig,2,S);
    for (double Side : {-1.,1.})
    {
        const V Hoof=B+V(11,9.8*Side+2*S,0);
        const R Toe(0,6*S+5*Side,0);
        F.oval(Hoof+V(-1,0,.4),V(43,20.8,21),Slate,R(-8,Toe.Yaw,0));
        F.fang(Hoof+V(12,0,-1),Hoof+V(25,2*Side,-9),14,Iron);
    }
}

void warden(FBody& Body)
{
    wardenFace({Body[FoeMotion::Head]},{Body[FoeMotion::Jaw]});
    burden({Body[FoeMotion::Torso]});
    mantle(Body,2);
    brokenSash({Body[FoeMotion::Pelvis]},{Body[FoeMotion::Hem]},{Body[FoeMotion::Tassel]});
    for (int Side=0; Side<2; ++Side)
    {
        const FLimb L=FoeMotion::Landmarks(2,Side);
        const double S=Side ? 1. : -1.;
        wardenArm({Body[FoeMotion::UpperArmL+Side]},{Body[FoeMotion::ForearmL+Side]},
                  {Body[FoeMotion::WristL+Side]},{Body[FoeMotion::ClawL+Side]},L,S);
        wardenLeg({Body[FoeMotion::ThighL+Side]},{Body[FoeMotion::ShinL+Side]},
                  {Body[FoeMotion::FootL+Side]},L,S);
    }
}
} // namespace Carving

void make(Brush (&Body)[FoeMotion::JointCount],int32 Kind)
{
    for (Brush& Part : Body) Part.pieces.clear();
    if (Kind==0) Carving::runner(Body);
    if (Kind==1) Carving::drowned(Body);
    if (Kind==2) Carving::warden(Body);
}
}
