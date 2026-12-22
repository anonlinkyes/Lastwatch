#pragma once

#include "ArsenalRig.h"

// Shared pieces for the salvaged equipment. Only the geometry changes.
// The roster and the server own the effects of the four kinds of charge.
namespace Watch::ArsenalArt::Workshop
{
using Pen=Woodcut::Repeater;

constexpr unsigned Ink=0x151e25, Steel=0x303e48, Scale=0x536167, Pewter=0x91a3a4, Tin=0xc0c6bb;
constexpr unsigned Dark=0x58372e, Oak=0x92532f, Heart=0xc78648, Bark=0x512a20, Hide=0x873f23;
constexpr unsigned Webbing=0xb3a082, Canvas=0xe6ddbb, Tarnish=0x713e31, Band=0xc68b4b;
namespace Glove=SalvageRifle::Leather;

struct FFinish
{
    unsigned enamel, shade, trim, light;
};

inline FFinish finish(int Id)
{
    switch (Arsenal::get(Id).element)
    {
        case 1: return {0xb5432d,0x612e2a,0xe6884d,0xff7424};
        case 2: return {0x397d83,0x1e4053,0xbcd1c4,0x5de7f1};
        case 3: return {0x644a72,0x2e3049,Band,0xc5a1ff};
        default: break;
    }
    if (Id==6 || Id==12) return {Hide,Bark,Band,0xffb85a};
    return {0x376063,Steel,Webbing,0xffcd76};
}

// Place a drawing made at the old barrel origin onto a hand or shaft.
inline void place(Brush& B,std::size_t First,const FTransform& Frame)
{
    for (auto I=First; I<B.pieces.size(); ++I)
    {
        auto& P=B.pieces[I];
        const FVector V=Frame.TransformPosition(FVector(100.*P.x,100.*P.y-16.,100.*P.z+14.));
        const FRotator R=(Frame.GetRotation()*FRotator(P.pitch,P.yaw,P.roll).Quaternion()).Rotator();
        P.x=float(.01*V.X); P.y=float(.01*V.Y); P.z=float(.01*V.Z);
        P.yaw=float(R.Yaw); P.pitch=float(R.Pitch); P.roll=float(R.Roll);
    }
}

inline void pin(Pen& G,float X,float Y,float Z,float Width,float Height,unsigned Tint,bool Lit=false)
{
    G.art.tube(X*.001f,.16f+Y*.001f,-.14f+Z*.001f,Width*.001f,Width*.001f,
               Height*.001f,Tint,0,0,0,Lit);
}

inline void seam(Pen& G,float Ax,float Ay,float Az,float Bx,float By,float Bz,
                 float Width,unsigned Tint,bool Lit=false)
{
    const float X=Bx-Ax, Y=By-Ay, Z=Bz-Az;
    const float Across=std::sqrt(X*X+Y*Y);
    G.block((Ax+Bx)*.5f,(Ay+By)*.5f,(Az+Bz)*.5f,std::sqrt(Across*Across+Z*Z)+Width*.33f,
            Width,Width,Tint,std::atan2(Y,X)*57.29578f,std::atan2(Z,Across)*57.29578f,0,Lit);
}

inline void bevel(Pen& G,float X,float Y,float Z,float Length,float Width,float Height,
                  float Cut,unsigned Base,unsigned Lip)
{
    G.block(X,Y,Z,Length,Width-2*Cut,Height,Base);
    G.block(X,Y,Z,Length,Width,Height-2*Cut,Base);
    for (float S : {-1.f,1.f})
    {
        G.block(X,Y+S*(.5f*Width-Cut),Z+.5f*Height-Cut,Length,Cut*1.4142f,Cut*1.4142f,Lip,0,0,45);
        G.block(X,Y+S*(.5f*Width-Cut),Z-.5f*Height+Cut,Length,Cut*1.4142f,Cut*1.4142f,Base,0,0,45);
    }
}

inline void screw(Pen& G,float X,float Y,float Z,float Diameter,float Angle)
{
    G.disk(X,Y,Z,2.6f,Diameter+2,Ink);
    G.disk(X,Y-1.8f,Z,2,Diameter,Pewter);
    G.block(X,Y-3,Z,.78f*Diameter,.8f,1.6f,Ink,0,Angle);
}

inline void tack(Pen& G,float X,float Y,float Z,float Diameter,float Angle)
{
    pin(G,X,Y,Z,Diameter+2,2.6f,Ink);
    pin(G,X,Y,Z+1.4f,Diameter,1.7f,Pewter);
    G.block(X,Y,Z+2.4f,.74f*Diameter,1.4f,.6f,Ink,Angle);
}

inline void bindings(Pen& G,float X,float Z,float D,unsigned Dye)
{
    for (int I=0; I<4; ++I)
    {
        const float U=X+10.f*I;
        G.axle(U,0,Z,10.6f,D+float(I%2),I==2?Dye:Webbing);
        G.block(U,-D*.473f,Z,10,4,D*.64f,I==2?Dye:Webbing,0,16-3.f*I);
    }
    G.block(X+12,-D*.5f,Z+4,41,3,8,Dye,0,-21);
    G.block(X+13,-D*.534f,Z+7,39,1.7f,1.8f,Canvas,0,-21);
}

// Worn through the outer paint on a raised edge. A dull, broad undercut
// and one shorter highlight read at a distance without bright speckle.
inline void scuff(Pen& G,float X,float Y,float Z,float Length,float Rise)
{
    G.stroke(X,Z,X+Length,Z+Rise,Y,3.8f,Steel);
    G.stroke(X+.18f*Length,Z+.18f*Rise+1,X+.84f*Length,Z+.84f*Rise+1,Y-.85f,2.1f,Scale);
    G.stroke(X+.51f*Length,Z+.51f*Rise+1,X+.73f*Length,Z+.73f*Rise+1,Y-1.52f,1.4f,Pewter);
}

// The rear surface is close to the player at full aim. Keep the recesses
// below the sight picture. The angle on the pin is individual to each part.
inline void stake(Pen& G,float X,float Y,float Z,float D,float Angle)
{
    G.axle(X,Y,Z,2.8f,D+2,Ink);
    G.axle(X-1.35f,Y,Z,1.8f,D,Scale);
    G.block(X-2.5f,Y,Z,1.35f,.71f*D,1.65f,Ink,0,0,Angle);
}

// The forward silhouette changes with the equipment choice. Each repair
// belongs to the actual moving barrel group, including on the split guns.
inline void ferrule(Pen& G,int Id,int Barrel,float End,const FFinish& F)
{
    if (Id==2)
    {
        // Two scraped rails, exposed beneath a broken terminal bracket.
        for (float S : {-1.f,1.f})
        {
            G.block(End-54,22*S,18,27,19,20,Ink);
            G.block(End-56,22*S,26,24,18,7,F.enamel);
            G.block(End-64,22*S,29,7,16,3,Tarnish);
            G.block(End-19,23*S,25,23,7,4,Scale,0,0,42*S);
            G.block(End-13,25*S,24,8,5,3,Pewter,0,0,42*S);
        }
        if (Barrel==2)
        {
            G.block(End-68,0,0,13,73,46,Steel);
            G.block(End-71,0,24,8,69,7,Tarnish);
        }
        else if (Barrel==1)
        {
            G.block(End-181,-28,8,112,8,23,Scale);
            G.block(End-173,-31,11,91,6,8,F.shade);
            scuff(G,End-224,-33,16,33,-1);
        }
        return;
    }
    // Keep the tubes of the Coach Gun separated. The two battered rims
    // are bridged below the bead instead of merging into one large disc.
    if (Id==6)
    {
        for (float S : {-1.f,1.f})
        {
            G.axle(End-8,19.5f*S,0,9,43,Scale);
            G.axle(End-12,19.5f*S,0,4,44,Steel);
            G.block(End-33,30*S,16,45,4,4,Scale,0,0,35*S);
            G.block(End-64,38*S,0,31,4,15,Steel);
        }
        G.block(End-55,0,15,39,38,9,Scale);
        G.block(End-61,0,20,25,18,6,Tarnish);
        if (Barrel==2)
        {
            G.block(End-49,0,-18,29,65,11,Steel);
            G.block(End-49,0,-24,19,57,4,Scale);
        }
        return;
    }
    // A narrow dull edge, then two visible planes on the upper-left
    // quarter. The heavy salvage collars are wider on the short variants.
    constexpr float Diameters[]={35,40,0,41,59,51,0,74,79,41,49,58};
    if (Id<1 || Id>=int(UE_ARRAY_COUNT(Diameters))) return;
    const float D=Diameters[Id], W=D+(Barrel==2 ? 9.f : 4.f);
    const float R=W*.5f;
    G.axle(End-16,0,0,22,W,Steel);
    G.axle(End-24,0,0,6,W+1,F.shade);
    G.axle(End-9,0,0,5,W+1,Scale);
    G.block(End-16,-.72f*R,.69f*R,21,12,4,Ink,0,0,-46);
    G.block(End-14,-.74f*R,.71f*R,13,8,4,Scale,0,0,-46);
    G.block(End-20,-.32f*R,.96f*R,11,9,3,F.enamel,0,0,-19);
    if (Barrel==2)
    {
        G.axle(End-34,0,0,16,W-2,Tarnish);
        for (float S : {-1.f,1.f})
        {
            G.block(End-26,R*S,0,29,8,19,Ink);
            G.block(End-25,(R+3)*S,0,18,6,12,F.enamel);
        }
        G.disk(End-26,-R-6,0,3,7,Scale);
    }
    else if (Barrel==1)
    {
        const float Sleeve=FMath::Max(38.f,D-5.f);
        G.axle(End-115,0,0,53,Sleeve,Steel);
        G.axle(End-96,0,0,19,Sleeve+3,Scale);
        G.axle(End-108,0,0,7,Sleeve+2,Tarnish);
        G.block(End-122,-.48f*Sleeve,5,33,6,14,F.shade);
        G.block(End-121,-.51f*Sleeve,5,17,5,7,Scale,0,-9);
        G.axle(End-140,0,0,8,Sleeve+1,F.enamel);
    }
}

// Visible sleeve ends are cuffed. The two arm brushes reuse the same
// socket at the wrist and the same 42 cm drawing along the negative X axis.
inline void sleeve(Brush& B)
{
    SalvageRifle::sleeve(B);
}

// The two gloves are drawn around the same haft. Each rotating section
// starts with leather crossing its pivot, so even a fully opened palm has
// a connected web and knuckle. Dimensions here are in millimetres.
enum class ELeather { Palm, Thumb, Proximal, Distal };

inline void leather(Brush& B,const FTransform& Frame,float S,ELeather Section)
{
    const auto First=B.pieces.size();
    using V=FVector;
    Pen G{B};
    const V Dorsal(-.062,S,.17);
    if (Section==ELeather::Palm)
    {
        const auto Shell=Glove::form(G,Sculpt::GlovePalm,V(-63,53*S,-39),V(26,32*S,-29),
                                     Dorsal,48,60,Glove::Chestnut);
        Glove::gusset(G,Shell);
        // The curved bearing crosses the grip and joins the hinges of all
        // four knuckles. The cuff itself turns with the forearm.
        Glove::form(G,Sculpt::ThumbWeb,V(-39,24*S,-32),V(43,19*S,-34),
                    V(0,.46*S,-1),35,38,Glove::Dark);
        Glove::form(G,Sculpt::ThumbWeb,V(-43,46*S,-37),V(-11,41*S,-10),
                    Dorsal,32,36,Glove::Chestnut);
    }
    else if (Section==ELeather::Thumb)
    {
        const V Root(-19,43*S,-17), LeatherJoint(2,43*S,5), End(34,32*S,11);
        const auto Stem=Glove::digit(G,Root,LeatherJoint,Dorsal,31,29,Glove::Chestnut);
        Stem.thread(G,-.174,-.221,-.177,.17,1.83f,Glove::Welt);
        Stem.thread(G,-.12,.164,.161,.17,1.68f,Glove::Oil);
        const auto Pad=Glove::digit(G,LeatherJoint,End,V(0,S,.3),23.8,23.8,Glove::Saddlery,true);
        Glove::tipSeam(G,Pad);
    }
    else for (int I=0;I<4;++I)
    {
        const double X=-26+19.5*I;
        const double W=I==0 ? 17.:I==1 ? 19.8:I==2 ? 20.2:18.7;
        const double Top=I==0 ? 0.:I==1 ? 11.:I==2 ? 14.:8.;
        const double Tip=X-1.15*(I-1.5);
        const V Base(X,18.5*S,-34), Bend(X,-6*S,-36), Hinge(X,-27*S,-27);
        if (Section==ELeather::Proximal)
        {
            const auto Lower=Glove::digit(G,Base,Bend,V(0,0,-1),W+.6,22,Glove::Chestnut);
            Lower.thread(G,-.228,.17,.203,.17,1.41f,Glove::Welt);
            const auto LeatherJoint=Glove::digit(G,Bend,Hinge,V(0,-.43*S,-1),W,20,Glove::Chestnut);
            LeatherJoint.thread(G,-.161,.19,.212,.195,1.38f,Glove::Polish);
        }
        else
        {
            const V Nail(Tip,-33.6*S,-9), End(Tip,-27.8*S,Top);
            Glove::digit(G,Hinge,Nail,V(0,-S,-.36),W,19.8,Glove::Chestnut);
            const auto Pad=Glove::digit(G,Nail,End,V(0,-S,.23),W-.39,18.8,Glove::Saddlery,true);
            Glove::tipSeam(G,Pad);
        }
    }
    place(B,First,Frame);
}

inline void mitten(Brush& B,const FTransform& Frame,float S)
{
    leather(B,Frame,S,ELeather::Palm);
    if (S>0) leather(B,Frame,S,ELeather::Thumb);
}

inline void indexFinger(Brush& B,const FSockets& S)
{
    const auto First=B.pieces.size();
    using V=FVector;
    Pen G{B};
    const V Root(14,26,28), Bend(36,23,33), Hinge(55,17,36), End(52,-7,38);
    const auto LeatherJoint=Glove::digit(G,Root,Bend,V(0,1,.26),23,24,Glove::Chestnut);
    LeatherJoint.thread(G,-.225,-.245,-.214,.195,1.88f,Glove::Welt);
    Glove::digit(G,Bend,Hinge,V(.23,1,.25),20,21,Glove::Chestnut);
    Glove::tipSeam(G,Glove::digit(G,Hinge,End,V(1,0,.26),19,19,Glove::Saddlery,true));
    place(B,First,FTransform(S.primaryFrame,S.grip));
}

inline void triggerHand(Brush& B,const FSockets& S)
{
    const FTransform Grasp(S.primaryFrame,S.grip);
    const auto First=B.pieces.size();
    using V=FVector;
    Pen G{B};
    const auto Shell=Glove::form(G,Sculpt::GlovePalm,V(-55,52,-43),V(18,27,28),
                                 V(.09,1,.24),49,69,Glove::Chestnut);
    Glove::gusset(G,Shell);
    Glove::form(G,Sculpt::ThumbWeb,V(0,35,-43),V(13,28,22),
                V(.16,1,.06),32,39,Glove::Dark);
    // The shooting thumb crosses the back strap. A broad welt rounds
    // the heel into the first joint, visible when examining the breech.
    const auto Heel=Glove::form(G,Sculpt::FingerPad,V(-41,49,-32),V(-29,-36,29),
                               V(-.98,-.22,.3),45,46,Glove::Chestnut);
    for (int I=0;I<6;++I)
    {
        const double U=-.263+.101*I;
        Heel.thread(G,.181,U,.181,U+.102,1.93f,Glove::Welt);
        Heel.thread(G,.111,U,.112,U+.05,1.31f,Glove::Thread);
    }
    // This is a sewn joint. The usual extra hinge allowance pokes out
    // through the topstitching when the gun is rolled for a change.
    Glove::form(G,Sculpt::Finger,V(-30,-19,16),V(-3,-34,31),V(-.2,-1,.13),24,25,Glove::Chestnut);
    const auto Pad=Glove::digit(G,V(-10,-31,27),V(21,-34,33),V(0,-1,.28),22,22,Glove::Saddlery,true);
    Glove::tipSeam(G,Pad);
    for (int I=0;I<3;++I)
    {
        const double Z=8-20.*I, EndX=-9+6.*I, W=I==2 ? 18.4:20.;
        const V Root(11,32,Z), Bend(37.8,15,Z+2), Fold(38.4,-16,Z),
                Tip(21,-34,Z+1), End(EndX,-36.1,Z+3);
        Glove::digit(G,Root,Bend,V(.57,1,0),W,22,Glove::Chestnut);
        Glove::digit(G,Bend,Fold,V(1,0,0),W,21,Glove::Chestnut);
        Glove::digit(G,Fold,Tip,V(1,-.58,0),W,21,Glove::Chestnut);
        Glove::tipSeam(G,Glove::digit(G,Tip,End,V(0,-1,0),W-.7,19,Glove::Saddlery,true));
    }
    place(B,First,Grasp);
}

// Static renderers without an independent shooting elbow.
inline void fixedSleeve(Brush& B,const FSockets& S)
{
    const FVector Wrist=Mounts::shootingWrist(S);
    const FVector Elbow(15,33,-40);
    const auto Start=B.pieces.size();
    sleeve(B);
    const FQuat Q=FQuat::FindBetweenNormals(FVector(-1,0,0),(Elbow-Wrist).GetSafeNormal());
    for (auto I=Start; I<B.pieces.size(); ++I)
    {
        auto& Part=B.pieces[I];
        const FVector P=Q.RotateVector(FVector(Part.x,Part.y,Part.z))+.01*Wrist;
        const FRotator R=(Q*FRotator(Part.pitch,Part.yaw,Part.roll).Quaternion()).Rotator();
        Part.x=float(P.X); Part.y=float(P.Y); Part.z=float(P.Z);
        Part.pitch=float(R.Pitch); Part.yaw=float(R.Yaw); Part.roll=float(R.Roll);
    }
}

// Low cheek block, guard and finger trigger. The receiver is drawn over
// their top edges. The pistol magazine has its own removable floor plate.
inline void grip(Brush& B,Brush& Moving,const FSockets& S,bool Pistol)
{
    Pen G{B};
    const auto First=B.pieces.size();
    G.block(0,0,3,58,39,135,Steel);
    G.oval(-18,0,3,39,41,139,Ink);
    for (float Side : {-1.f,1.f})
        G.block(-4,21*Side,0,53,8,116,Oak,0,1);
    G.block(-7,-26,-5,31,5,83,Hide);
    G.block(0,0,-64,68,48,10,Pistol?Ink:Tarnish);
    // A low wire guard gives the wrapped index finger room to leave
    // the trigger and flatten against the receiver during a reload.
    G.block(46,0,12.2f,59.5f,16,5.6f,Steel,0,-4);
    G.block(79.4f,0,35.5f,56.5f,16,6.4f,Steel,0,68);
    place(B,First,FTransform(S.primaryFrame,S.grip));
    Pen T{S.feed==EFeed::Break ? B : Moving};
    const float X=S.feed==EFeed::Break ? 321.f : float(S.pivot.X*10);
    if (Pistol)
    {
        T.disk(X,0,7,39,19,Ink);
        T.block(X-12,0,15,38,15,17,Scale,0,-34);
        T.block(X-24,0,26,16,18,7,Pewter,0,-14);
    }
    else
    {
        T.block(X-1,0,-49,8,10,27,Pewter,0,15);
        T.block(X+3,0,-61,15,10,5,Pewter,0,9);
    }
    if(S.held) triggerHand(B,S);
}

// The iron bead stops below Z=68. With a reflector fitted, the rear and
// front posts are both removed. The empty aperture takes the HUD dot.
inline void sight(Pen& G,const FFinish& F,int Optic,float Rear,float Front,float Roof,float Rim,
                  Pen* FrontGroup=nullptr)
{
    if (Optic==1)
    {
        const float X=Rear+24;
        G.block(X,0,.5f*(Roof+39),62,36,41-Roof,Ink);
        G.block(X,0,40,47,53,6,Scale);
        G.block(X,0,43,36,65,6,F.shade);
        for (float S : {-1.f,1.f})
        {
            G.block(X,31*S,65,22,5,43,F.enamel);
            G.block(X,25*S,90,22,18,5,F.enamel,0,0,45*S);
            G.block(X-11,31*S,65,4,4,43,Ink);
            G.block(X-11,25*S,90,4,18,4,Ink,0,0,45*S);
            G.block(X,30*S,47,31,11,9,Steel);
            G.disk(X,35*S,47,5,8,Pewter);
            G.block(X-13,31*S,73,2,2,7,F.trim);
        }
        G.block(X,0,96,22,39,5,F.enamel);
        G.block(X-11,0,96,4,39,4,Ink);
        G.block(X,-11,98,18,7,2,F.trim);
        G.block(X-13,7,96,3,15,2,Scale);
        G.block(X-13,12,96,3.5f,4,2,Steel);
        G.block(X-18,0,42,4,41,6,Ink);
        G.block(X-21,2,43,3,23,3,Steel);
        for (float Side : {-1.f,1.f})
        {
            G.block(X-14,30*Side,55,6,6,17,Steel,0,0,5*Side);
            G.block(X-15,29*Side,51,5,7,12,F.shade,0,0,23*Side);
            G.axle(X-17,29*Side,49,4,4,Scale);
            G.axle(X-21,16*Side,42,4,5,Scale);
            G.block(X-23,16*Side,42,1.5f,4,1.4f,Ink,0,0,31*Side);
        }
        G.disk(X,-35,61,8,17,Ink);
        screw(G,X,-40,61,12,-32);
        G.block(X-19,-18,44,4,5,2,F.light,0,0,0,true);
        return;
    }
    G.block(Rear,0,.5f*(Roof+42),26,32,44-Roof,Steel);
    G.block(Rear-3,0,43,17,35,7,Ink);
    G.block(Rear-12,0,44,2,28,1.5f,Pewter);
    G.block(Rear-14,0,40,4,27,5,Ink);
    G.block(Rear-16,0,41,2,17,2.4f,Steel);
    G.block(Rear-17,0,41,1.7f,2,3.5f,Scale);
    for (float S : {-1.f,1.f})
    {
        G.block(Rear-3,12*S,51,16,8,13,F.shade);
        G.axle(Rear-3,12*S,56,16,8,F.shade);
        G.axle(Rear-11,12*S,54,2,5,Ink);
        G.axle(Rear-12,12*S,54,1.4f,3.2f,F.trim, true);
        G.disk(Rear,17*S,41,4,7,Scale);
        G.block(Rear-9,14*S,47,8,7,8,Steel,0,0,30*S);
        G.block(Rear-12.5f,15*S,48,2,3,6,Scale,0,0,31*S);
        G.block(Rear-10,12*S,58,3,6,1.8f,Scale);
        G.axle(Rear-15,11*S,40,4,4.5f,Scale);
        G.block(Rear-17,11*S,40,2,4,1.2f,Ink,0,0,-23*S);
    }
    Pen& Post=FrontGroup ? *FrontGroup : G;
    Post.block(Front,0,Rim+3,24,13,9,F.shade);
    Post.block(Front,0,.5f*(Rim+64),13,4,59-Rim,Ink);
    Post.block(Front-7,0,53,1.7f,2,12,F.trim);
    Post.axle(Front,0,61.5f,14,6,Ink);
    Post.axle(Front-7,0,61.5f,2,4,F.light,true);
}

inline void cartridge(Pen& G,const FFinish& F,float X,float Y,float Z,float Length,float D)
{
    G.axle(X,Y,Z,Length,D,F.enamel);
    G.axle(X-.42f*Length,Y,Z,.21f*Length,D+1,Band);
    G.axle(X-.51f*Length,Y,Z,3,D+3,Tarnish);
    G.axle(X-.53f*Length,Y,Z,2,D*.47f,F.light,true);
}
}
