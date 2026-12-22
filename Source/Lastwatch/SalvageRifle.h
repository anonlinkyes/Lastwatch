#pragma once

#include "WorldArt.h"
#include "SculptSurface.h"
#include "GunCycle.h"
#include "Math/RotationMatrix.h"

// Village inventory No. 7. A flaking piece of red signboard survives on the
// side. The white slash on the old sign repeats on the moving end cap.
// These are camera-space props using the classic Repeater's drawing frame.
namespace Watch {
namespace SalvageRifle {

inline constexpr float muzzleX(int barrelIndex)
{
    return barrelIndex == 1 ? 98.f : barrelIndex == 2 ? 70.f : 82.f;
}

namespace Paint {
constexpr unsigned soot = 0x151e25, blued = 0x303e48, scale = 0x536167;
constexpr unsigned bare = 0x91a3a4, tin = 0xc0c6bb, petrol = 0x376063;
constexpr unsigned oxide = 0x713e31, red = 0xb5432d, scuff = 0xdf7443;
constexpr unsigned whitewash = 0xe6ddbb, canvas = 0xb3a082, grime = 0x716858;
constexpr unsigned plank = 0x92532f, split = 0x58372e, chip = 0xc78648;

inline void stock(Woodcut::Repeater& g)
{
    // Split fence wood under old friction tape. Let the rear cap read
    // against a dark, low comb when the camera is pressed to the cheek.
    g.block(143,0,-47,188,39,68,plank,0,7);
    g.oval(135,0,-53,196,50,84,plank,0,7);
    g.block(120,0,-72,148,41,53,split,0,12);
    g.block(121,0,-67,149,44,51,plank,0,12);
    g.block(53,0,-63,21,45,112,soot,0,-5);
    g.block(61,0,-65,9,47,111,oxide,0,-5);
    g.block(64,0,-64,4,48,109,scale,0,-5);
    // Two weather checks, a split at the lower edge, and three lengths
    // of bent fence wire cinching the cheek pad back onto its bed.
    g.stroke(63,-66,116,-53,-24,2.1f,split);
    g.stroke(116,-53,167,-56,-25,2.4f,split);
    g.stroke(103,-56,129,-64,-25,1.5f,chip);
    g.stroke(64,-84,100,-72,-23,1.8f,chip);
    g.stroke(87,-44,150,-39,-24,1.8f,chip);
    g.stroke(150,-39,180,-29,-24,2.2f,split);
    g.block(79,-23,-60,16,3,64,oxide,0,-6);
    g.rivet(78,-25,-44,8,15);
    g.rivet(80,-25,-78,8,-22);
    g.oval(144,0,-14,142,52,36,0x432822,0,9);
    g.block(151,0,-8,124,44,17,0x4b2b22,0,8);
    g.block(150,-1,-2,111,41,8,0x3d575c,0,8);
    g.block(154,0,1,104,33,4,0x28424c,0,8);
    g.block(164,0,3.9f,73,1.9f,1.5f,0x26424c,0,8);
    for (float Side : {-1.f,1.f}) {
        g.block(146,23*Side,-13,116,8,13,0x69402e,0,8,34*Side);
        for (int I=0; I<8; ++I)
            g.block(110+11.f*I,27*Side,-18+1.55f*I,6,1.8f,1.7f,canvas,0,9);
    }
    for (int I=0; I<3; ++I) {
        const float X=98.f+8*I;
        g.block(X,0,-13+1.1f*I,4,54,5,I==1 ? blued : scale,-6);
        g.block(X,-27,-37,4,4,51,I==1 ? oxide : scale,0,5);
    }
    // The stock neck narrows into a longer palm swell. The three curled
    // fingers sit ahead of its front edge and the little finger rests on
    // the flared heel instead of hanging in the gap beneath the stock.
    g.block(211,0,-81,37,39,109,split,0,2);
    g.oval(207,0,-95,44,42,88,split,0,5);
    g.block(211,0,-132,44,45,9,soot,0,2);
    g.block(210,0,-136,40,42,4,scale,0,2);
    g.block(192,0,-7,129,47,13,0x432822,0,8);
    g.block(222,-22,-13,62,5,8,chip,0,4);
    g.stroke(151,-24,222,-14,-23,2,split);
    g.stroke(198,-16,239,-19,-23,2,split);
    for (int i=0; i<3; ++i)
        g.block(208+13.f*i,0,-34,16,50.f+i,73,i==1?blued:soot,0,12.f-6.f*i);
    g.block(252,0,-21,13,52,52,oxide,0,6);
    g.block(256,0,-19,6,54,53,scale,0,6);
    g.block(242,-5,5,30,23,3,blued,0,4);
    g.block(209,-26,-37,17,5,61,0x69402e,0,11);
    g.block(209,-29,-38,11,2,45,0x432822,0,11);
    for (int I=0; I<4; ++I)
        g.block(206+2.f*I,-30,-53+10.f*I,8,1.2f,2,canvas,0,-18);
}

inline void casework(Woodcut::Repeater& g)
{
    g.block(348,0,-8,180,55,54,blued);
    g.block(348,0,19,178,43,12,petrol);
    g.block(349,0,-34,169,46,12,soot);
    for (float s : {-1.f,1.f}) {
        g.block(348,23*s,19,180,11,10,scale,0,0,45*s);
        g.block(349,24*s,-31,176,10,9,scale,0,0,-45*s);
        g.block(348,15*s,25,179,5,3,soot);
        g.block(352,21*s,25,168,4,3,blued);
        g.block(284,21*s,26.5f,39,3,1.6f,bare);
        g.block(301,21*s,27.3f,12,2,.8f,tin,9*s);
        g.block(404,21*s,26.4f,54,2,1.4f,scale);
    }
    // The shims have slipped out of line. A ragged run of paint breaks
    // up the long camera-facing bevel.
    g.block(399,0,18,76,34,26,soot);
    g.axle(397,0,19,78,32,scale);
    g.axle(424,0,19,23,34,oxide);
    g.axle(430,0,19,5,35,bare);
    g.block(394,-4,34,45,12,4,blued,-4);
    g.block(399,-4,36,24,7,1.2f,bare,-4);
    g.block(326,-24,22,93,6,3.4f,petrol,0,0,-45);
    g.block(339,-25,23,42,3,1.6f,scale,0,0,-45);
    g.block(352,-25.5f,24,13,2,1,bare,0,0,-45);
    g.block(371,-25,23,8,4,2,oxide,0,0,-45);
    for (int i=0; i<3; ++i)
        g.block(290+i*8.f,-19,27,3,11,2,whitewash,-16);

    // Dark port is exposed when the support hand swings clear.
    g.block(352,-28,-3,68,4,42,oxide);
    g.block(352,-30,-3,65,3,38,scale);
    g.block(352,-32,-3,62,2,34,soot);
    g.block(345,-33,-3,45,1.4f,25,blued);
    g.block(352,-38,14,59,14,4,scale);
    g.block(352,-45,14,57,2,3,bare);
    g.block(352,-38,-18,59,14,5,petrol);
    g.block(352,-32,-3,48,3,19,soot);
    g.block(352,-33,-9,34,.9f,2.7f,oxide);
    for (int I=0; I<4; ++I)
        g.block(341+I*7.f,-33,-2,3,.9f,10,scale,0,-9);
    g.disk(314,-34,-4,3,14,soot);
    g.disk(314,-36,-4,3,10,scale);
    g.block(314,-38,-4,7,1,2,soot,0,28);
    g.block(288,-29,-6,51,5,43,petrol,0,-3);
    g.block(285,-32,12,32,2,3,scale,0,-3);
    g.block(282,-32,-5,14,2,39,soot,0,9);
    g.block(290,-33,-7,6,2,37,blued,0,14);
    g.rivet(306,-32,-16,8,-15);

    // A crooked corner of the old sign, stencilled "7". The chipped edge
    // wraps over the top where it is visible from the hip.
    g.block(407,-29,-5,50,6,45,oxide,0,3);
    g.block(407,-32,-5,48,3,42,red,0,3);
    g.block(407,-26,18,48,12,4,red,0,3,-40);
    g.block(406,-20,24,46,8,4,red,0,2);
    g.block(418,-21,27,18,7,2,scuff,0,2);
    g.block(409,-22,27.6f,8,5,1.4f,bare,12);
    g.block(401,-34,12,31,1.4f,2,scuff,0,3);
    g.stroke(398,5,417,6,-34,3.8f,whitewash);
    g.stroke(417,6,405,-15,-34,4.1f,whitewash);
    g.stroke(405,-4,416,-3,-34,2.4f,whitewash);
    g.block(410,-35,-7,9,1.1f,2,oxide,0,-11);
    g.block(427,-34,-11,5,1.5f,19,oxide,0,6);
    g.rivet(391,-34,-17,7,35);
    g.rivet(424,-34,10,6,-18);
    // The trigger shoe stays inside the moving lever guard.
    g.block(321,0,-46,22,8,6,scale,0,65);
    g.block(315,0,-54,9,9,6,bare,0,-13);
}

inline void grip(Woodcut::Repeater& g)
{
    g.axle(540,0,-26,213,46,split);
    g.block(538,0,-23,203,43,35,plank);
    g.block(532,-20,-13,195,10,12,plank,0,0,-30);
    g.block(538,21,-13,206,9,12,split,0,0,27);
    g.block(555,-22,-25,175,4,13,plank,0,1);
    g.stroke(480,-15,587,-12,-24,2,chip);
    g.stroke(525,-23,618,-25,-24,2,split);
    g.stroke(595,-16,631,-13,-24,2,split);
    g.stroke(607,-18,633,-16,-24,1.5f,chip);
    g.block(610,-22,-10,33,5,5,chip,0,4,-27);
    g.block(634,0,-23,16,49,44,scale);
    g.block(640,0,-23,5,50,45,soot);
    g.rivet(632,-25,-24,7,5);
    g.block(443,0,-22,16,50,46,soot);
    g.block(439,0,-22,6,51,46,oxide);

    // Uneven hems and a loose end folded down the outside of the glove.
    g.axle(566,0,-25,54,53,grime);
    for (int i=0; i<4; ++i) {
        const float x=547+12.f*i;
        g.axle(x,0,-25,12.8f,54.f+(i%2),i==1?grime:canvas);
        g.block(x,-25,-23,12,6,36,i==2?whitewash:canvas,0,13.f-3.f*i);
        g.block(x-5,-28,-23,2,2,31,grime,0,13.f-3.f*i);
    }
    g.block(565,-29,-18,46,4,10,canvas,0,-19);
    g.block(565,-31,-14,45,1.8f,2,whitewash,0,-19);
    g.block(580,-28,-30,12,9,17,grime,0,31);
    g.block(588,-31,-42,9,5,22,canvas,0,29);
    g.block(590,-32,-49,3,4,13,whitewash,0,18);
}
} // namespace Paint

namespace Leather
{
constexpr unsigned Lining=0x34211f, Oil=0x4b2b22, Dark=0x532c23, Chestnut=0x69402e;
constexpr unsigned Saddlery=0x824934, Polish=0x9f6040, Thread=0xb9a57e, Welt=0x452821;
using Pen=Woodcut::Repeater;

// A narrow rolled edge between two points. Rendered in the same local
// millimetres as the receiver, with the seam following the pad beneath.
inline void seam(Pen& G,float X,float Y,float Z,float U,float V,float W,float Size,unsigned Dye)
{
    const float A=U-X, B=V-Y, C=W-Z, H=std::sqrt(A*A+B*B);
    G.block((X+U)*.5f,(Y+V)*.5f,(Z+W)*.5f,std::sqrt(H*H+C*C)+Size*.46f,
            Size,Size,Dye,std::atan2(B,A)*57.29578f,std::atan2(C,H)*57.29578f);
}

// A fitted strip of leather. All dimensions use the millimetres of the
// gun drawing. +Z runs from root to tip and +X faces the outside of the
// hand, so both mirrored gloves can use the very same stitch coordinates.
struct FPanel
{
    int Shape;
    FVector Mid, Size;
    FQuat Face;

    bool mark(double Across,double Along,double Lift,FVector& Out) const
    {
        // All sixteen rigs reuse a finite set of stitches in profile
        // space. Trace each ordinate once when the art cache is populated.
        static thread_local TMap<FVector,double> StitchHeights;
        const FVector Key(Across,Along,double(Shape));
        const double* Known=StitchHeights.Find(Key);
        const double H=Known ? *Known:Sculpt::Front(Shape,Across,Along);
        if (!Known) StitchHeights.Add(Key,H);
        if (H<-.5) return false;
        Out=Mid+Face.RotateVector(FVector(H*Size.X+Lift,Across*Size.Y,Along*Size.Z));
        return true;
    }

    void thread(Pen& G,double A,double Z,double C,double W,float Weight,unsigned Dye,double Raise=0.) const
    {
        FVector Start,Finish;
        if (!mark(A,Z,Weight*.08+Raise,Start) || !mark(C,W,Weight*.08+Raise,Finish)) return;
        seam(G,float(Start.X),float(Start.Y),float(Start.Z),float(Finish.X),float(Finish.Y),
             float(Finish.Z),Weight,Dye);
    }

    void tack(Pen& G,double Y,double Z,float Diameter,unsigned Dye) const
    {
        FVector P;
        if (!mark(Y,Z,0.,P)) return;
        G.oval(float(P.X),float(P.Y),float(P.Z),Diameter,Diameter,Diameter,Dye);
    }
};

inline FPanel form(Pen& G,int Shape,FVector Root,FVector End,FVector Outside,
                   double Depth,double Span,unsigned Dye)
{
    const FVector Along=End-Root;
    const auto Axes=FRotationMatrix::MakeFromZX(Along,Outside);
    const FPanel Cut{Shape,(Root+End)*.5,FVector(Depth,Span,Along.Size()),Axes.Rotator().Quaternion()};
    const FRotator Turn=Cut.Face.Rotator();
    G.oval(float(Cut.Mid.X),float(Cut.Mid.Y),float(Cut.Mid.Z),float(Depth),float(Span),
           float(Cut.Size.Z),Dye,float(Turn.Yaw),float(Turn.Pitch),float(Turn.Roll));
    G.art.pieces.back().kind=Shape;
    return Cut;
}

// Leave a little leather each side of the rotating hinge. This keeps the
// finger web continuous at full extension during a magazine change.
inline FPanel digit(Pen& G,FVector Root,FVector End,FVector Outside,double Width,double Depth,
                    unsigned Dye,bool bPad=false)
{
    const FVector Dir=(End-Root).GetSafeNormal();
    const FVector From=Root-Dir*(Width*.305);
    const FVector To=End+Dir*(Width*(bPad ? .424:.326));
    return form(G,bPad ? Sculpt::FingerPad:Sculpt::Finger,From,To,Outside,Depth,Width,Dye);
}

inline void gusset(Pen& G,const FPanel& Hide)
{
    // Two soft seams and a short repair cross the back of the hand.
    for (int I=0;I<5;++I)
    {
        const double V=-.223+.112*I;
        Hide.thread(G,-.248,V,-.247,V+.113,1.63f,Welt);
        Hide.thread(G,.222,V,.221,V+.113,1.58f,Polish);
        Hide.thread(G,-.206,V,-.205,V+.057,1.28f,Thread);
    }
    for (int I=0;I<4;++I)
    {
        const double U=-.247+.116*I;
        Hide.thread(G,U,.332,U+.117,.332,1.7f,Welt);
    }
    Hide.thread(G,-.081,-.14,.071,-.019,1.74f,Chestnut);
    Hide.thread(G,-.083,-.019,.069,-.14,1.41f,Thread);
    Hide.tack(G,.012,.191,4.8f,0x926c49);
}

inline void tipSeam(Pen& G,const FPanel& Hide)
{
    Hide.thread(G,-.232,-.131,-.21,.132,1.37f,Welt);
    Hide.thread(G,-.21,.132,-.101,.278,1.32f,Welt);
    Hide.thread(G,-.101,.278,.105,.278,1.26f,Welt);
    Hide.thread(G,.105,.278,.221,.101,1.3f,Welt);
    Hide.thread(G,.135,-.042,.19,.057,1.09f,Thread);
}
}

inline void fixed(Brush& b,bool bFixedSleeve=true,bool bHeld=true)
{
    Woodcut::Repeater g{b};
    Paint::stock(g);
    Paint::casework(g);
    Paint::grip(g);
    if(!bHeld) return;
    using namespace Leather;
    using V=FVector;
    // The trigger hand keeps its palm on the stock throughout the cycle.
    // The web crosses the back strap behind the trigger, beneath the thumb.
    if (bFixedSleeve)
    {
        form(g,Sculpt::Forearm,V(36,148,-251),V(181,54,-129),V(-.3,-1,0),108,105,0x28424c);
        form(g,Sculpt::WristCuff,V(149,77,-167),V(188,52,-122),V(-.3,-1,0),79,83,0x59382e);
    }
    const auto PalmShell=form(g,Sculpt::GlovePalm,V(177,54,-137),V(245,32,-60),
                              V(.08,1,.17),49,78,Chestnut);
    gusset(g,PalmShell);
    form(g,Sculpt::ThumbWeb,V(179,42,-99),V(185,-27,-53),V(-.91,-.31,.21),47,55,Oil);
    for (int I=0;I<3;++I)
    {
        const double H=-119+20.*I, X=239.3+.7*I;
        const double D=I==0 ? 17.9:20.1, Tip=I==0 ? 222:I==1 ? 214:211;
        const V Root(X-19,35,H+2), Bend(X,9,H), Fold(X-1,-20,H+.5), End(Tip,-30,H+4);
        digit(g,Root,Bend,V(.68,.67,0),D,D+2,Chestnut);
        digit(g,Bend,Fold,V(1,0,0),D,D,Chestnut);
        const auto Pad=digit(g,Fold,End,V(.51,-1,0),D-.5,D+.8,Saddlery,true);
        tipSeam(g,Pad);
    }
    digit(g,V(181,-19,-54),V(208,-33,-39),V(0,-1,.27),29,28,Chestnut);
    const auto Rest=digit(g,V(208,-33,-39),V(234,-37,-24),V(0,-1,.27),22.7,24,Saddlery,true);
    tipSeam(g,Rest);
}

inline void trigger(Brush& b)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    const V Root(242,32,-61), First(282,30,-53), Second(314,17,-52), End(329,-3,-53);
    const auto Joint=digit(G,Root,First,V(0,1,.21),23,25,Chestnut);
    Joint.thread(G,-.12,.26,.13,.245,1.85f,Oil);
    digit(G,First,Second,V(.33,1,0),21,21,Chestnut);
    const auto Pad=digit(G,Second,End,V(1,.52,.13),19.4,18.7,Saddlery,true);
    tipSeam(G,Pad);
}

inline void bolt(Brush& b)
{
    using namespace Paint;
    Woodcut::Repeater g{b};
    g.axle(309,0,19,166,28,bare);
    g.axle(285,0,19,53,30,blued);
    g.axle(332,0,19,37,30,soot);
    g.block(288,0,34,45,9,2.5f,scale);
    g.block(286,-2,35,34,3,1.5f,soot);
    g.axle(253,0,19,12,31,oxide);
    g.axle(247,0,19,4,33,bare);
    g.axle(237,0,19,17,33,soot);
    for (int i=0; i<3; ++i) {
        g.axle(236+i*3.f,0,19,1.7f,34,scale);
        g.block(228,0,19,11,30,17.4f,petrol,0,0,12.f+60.f*i);
    }
    g.axle(222,0,19,3,26,soot);
    g.axle(220,0,19,3,23,red);
    g.axle(218,0,19,2,14,oxide);
    g.axle(217,0,19,2,11,bare);
    g.block(215.8f,0,19,1.2f,10,2,soot,0,0,33);
    g.block(218,-4.8f,26.3f,2,3,5,whitewash,0,0,-33);
    g.block(218,4.8f,11.7f,2,3,5,whitewash,0,0,-33);
    g.block(220,-1,30,3,3,1.4f,scuff,0,0,12);
    // Peened staking marks and worn paint catch light on the rear face
    // without rising into the sight picture as the bolt travels.
    g.axle(218.5f,0,19,1.1f,17.4f,oxide);
    g.axle(217.7f,0,19,1.2f,14.3f,blued);
    g.axle(216.8f,0,19,1.5f,11.5f,tin);
    g.block(215.6f,0,19,1.1f,10.8f,2.2f,soot,0,0,33);
    g.block(218.2f,-7.5f,15,1.4f,1.2f,3.7f,scuff,0,0,-24);
    for (float S : {-1.f,1.f}) {
        g.block(217.9f,8.5f*S,19+S,1.6f,1.4f,2.6f,oxide,0,0,15*S);
        g.axle(219.2f,11.4f*S,19+S,2,2.6f,scale);
        g.block(224,9*S,32,2.4f,2,4,scale,0,0,-33*S);
        g.block(234,11*S,30.2f,12,2,2,bare,0,0,-42*S);
    }
}

inline void lever(Brush& b)
{
    using namespace Paint;
    Woodcut::Repeater g{b};
    g.disk(359,-3,-34,52,23,soot);
    g.disk(359,-30,-34,6,15,bare);
    g.block(359,-33,-34,11,1.5f,3,soot,0,-17);
    g.block(368,0,-46,47,13,10,scale,0,-40);
    g.block(379,0,-70,33,13,10,blued,0,65);
    g.block(357,0,-84,34,13,10,blued,0,3);
    g.block(298,0,-77,92,13,9,blued,0,-10);
    g.block(252,0,-64,23,13,10,scale,0,-60);
    g.stroke(337,-81,366,-81,-7,2,bare);
    for (int i=0; i<5; ++i)
        g.block(275+i*11.f,0,-73-i*2.f,12,16,13,i%2?grime:canvas,0,-10);
}

inline void caseInPack(Brush& b,int i)
{
    Woodcut::Repeater g{b};
    const float y=-39-i*8.6f;
    g.axle(349,y,7,35,7.8f,0xa26a32);
    g.axle(330,y,7,4,8.4f,0xe8af60);
    g.axle(327.8f,y,7,1.1f,6.5f,0x926c49);
    g.axle(327.2f,y,7,.7f,3.7f,0xe8af60);
    g.axle(361,y,7,7,6.2f,0x6e452f);
    g.oval(368,y,7,12,5.8f,5.8f,0xd38546);
}

// The top of the box shows four case heads. A stamped scale and a
// sliding witness on the heel show how far the spring has travelled.
// Drawing dimensions are millimetres. The moving part sits at full in
// the drawing so the rifle in the workshop needs no dynamic component.
namespace FeedPlate
{
inline constexpr int Capacity=Arsenal::Roster[0].magazine;
inline constexpr float Handoff=.4235f;
inline constexpr float Pitch=21.6f/Capacity;

inline constexpr float notch(int Count)
{
    return -62.8f+Pitch*Count;
}

inline void scaleMarks(Brush& B)
{
    Woodcut::Repeater G{B};
    G.block(324.73f,-52,-8.55f,.56f,25.6f,2.7f,Paint::blued);
    G.block(324.43f,-52,-8.55f,.32f,25.1f,.72f,Paint::scale);
    for(int I=0;I<=Capacity;++I)
    {
        const bool Major=I%4==0;
        const float Length=Major ? 3.54f:1.86f;
        const auto Dye=I==0 ? Paint::scuff : Major ? Paint::whitewash:Paint::bare;
        G.block(324.74f,notch(I),-2.14f-Length*.5f,.54f,Major?1.03f:.63f,Length,Dye);
    }
}

inline void follower(Brush& B)
{
    Woodcut::Repeater G{B};
    constexpr float Y=notch(Capacity);
    G.block(324.23f,Y,-8.55f,1.06f,3.26f,4.09f,0xe8af60);
    G.block(323.57f,Y,-8.55f,.56f,2.75f,3.72f,Paint::red);
    G.block(323.32f,Y,-7.4f,.45f,1.08f,4.92f,Paint::whitewash);
}

inline FVector travel(int Ammo,float Reload,float ShotAge)
{
    // A shot takes up one notch as the bolt opens. Stay with the
    // outgoing box until the same hidden exchange as the case heads.
    if(Reload>=Handoff) return FVector::ZeroVector;
    constexpr auto Cycle=GunCycle::timing(0);
    const int Count=FMath::Clamp(Ammo,0,Capacity);
    const float TakingUp=Count<Capacity ? 1.f-FMath::SmoothStep(Cycle.start,Cycle.forward,ShotAge):0.f;
    return FVector(0,.1*Pitch*(Count+TakingUp-Capacity),0);
}
}

inline bool brassVisible(int Index,int Ammo,float Reload)
{
    // Replace the outgoing tray with a full one below the player's view.
    return Index>=0 && Index<4 && (Index<Ammo || Reload>=FeedPlate::Handoff);
}

// A sliding side cassette. The inboard face stops at Y=12.63cm in
// receiver space. Only the guide rails project beyond the port face.
inline void pack(Brush& b,bool IncludeRounds=true,bool IncludeFollower=true)
{
    using namespace Paint;
    Woodcut::Repeater g{b};
    g.block(352,-52,-5.65f,49,37,17.7f,soot);
    g.block(352,-52,2.8f,44,36,2.1f,oxide);
    // Heel plate above the flange that rests on the curled pads.
    g.block(327,-52,-6,2.6f,36,15.8f,blued);
    g.block(325.5f,-52,-6.5f,1.2f,26,9,soot);
    g.block(325.4f,-52,-13,1.5f,34,2,scale);
    g.block(325.2f,-52,.2f,1.4f,34,2.5f,bare);
    g.block(326.8f,-66,-4.5f,3.3f,4,15,petrol);
    g.block(326.8f,-38,-4.5f,3.3f,4,15,petrol);
    FeedPlate::scaleMarks(b);
    if(IncludeFollower) FeedPlate::follower(b);
    g.block(352,-70,-3,52,6,26,petrol);
    g.block(352,-74,-3,46,3,23,scale);
    g.block(352,-76,-3,42,2,20,blued);
    g.block(352,-77,-3,29,1,13,oxide);
    g.block(352,-76,5,39,4,5,petrol);
    g.stroke(348,-8,355,2,-78,3.2f,whitewash);
    for (float x : {331.f,373.f}) {
        g.block(x,-58.5f,-15.3f,4,23,1.9f,scale);
        g.rivet(x,-75,-3,5,25);
    }
    g.block(352,-58.5f,-15,44,23,2.1f,blued);
    g.block(374,-54,6,4,35,8,scale);
    g.block(374,-54,10.6f,4,32,1.5f,bare);
    g.block(362,-74,7,12,3,2,red);
    g.block(357,-75,7,3,2,2,scuff);
    if(IncludeRounds) for(int i=0;i<4;++i) caseInPack(b,i);
}

// The dorsal guard spans the wrist to the four metacarpals. Its crosswise
// insert broadens the grip without thickening the narrow thumb web.
inline void gloves(Brush& b)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    const auto PalmShell=form(G,Sculpt::GlovePalm,V(433,-62,-124),V(491,-34,-57),
                              V(-.09,-1,.13),55,85,Chestnut);
    gusset(G,PalmShell);
    // Fill the heel under the little finger and taper the web toward the
    // thumb. The reinforcement crosses the palm behind the flexion line.
    form(G,Sculpt::ThumbWeb,V(447,-44,-77),V(531,-30,-64),V(0,-.8,-.62),37,43,Dark);
    form(G,Sculpt::ThumbWeb,V(445,-49,-96),V(477,-43,-41),V(-.65,-1,0),37,45,Chestnut);
    const auto Patch=form(G,Sculpt::ThumbWeb,V(453,-47,-72),V(526,-37,-69),V(0,-.51,-.88),35,42,Saddlery);
    for(int I=0;I<6;++I)
    {
        const double T=-.32+I*.114;
        Patch.thread(G,.18,T,.18,T+.061,1.48f,Thread);
    }
    form(G,Sculpt::ThumbWeb,V(448,-56,-104),V(457,-25,-64),V(-1,-.28,-.16),33,39,Chestnut);
}

// Seat the thumb on the rim. The soft patch projects from the inside at
// the 12.15 mm radius used for the cassette constraint in FRifleMotion.
inline void thumb(Brush& b)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    const V Base(466.7,-44.9,-48.7), Bend(485,-43,-31), End(512,-36.7,-21.6);
    const auto Joint=digit(G,Base,Bend,V(-.12,-1,.04),28,27,Chestnut);
    Joint.thread(G,-.239,-.19,-.229,.18,1.8f,Welt);
    Joint.thread(G,-.21,.17,.14,.18,1.9f,Oil);
    const auto Pad=digit(G,Bend,End,V(0,-1,.24),22.8,22.2,Saddlery,true);
    tipSeam(G,Pad);
    G.oval(507.7f,-36,-21.8f,21.2f,24.3f,16.2f,Chestnut);
}

inline void knuckles(Brush& b)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    for (int I=0;I<4;++I)
    {
        const double X=460.2+19.85*I, D=I==0 ? 16.4:I==3 ? 18.2:19.4;
        const double Arch=I==0 ? -3.4 : I==3 ? -1.4 : 0.;
        const auto Joint=digit(G,V(X+(1.5-I)*1.3,-25.8,-63),V(X,22.25+Arch,-57.5),V(0,0,-1),D,20,Chestnut);
        // Raised, stitched leather over each proximal joint.
        const auto Guard=form(G,Sculpt::FingerPad,V(X,-24,-70),V(X,7+Arch,-68),V(0,0,-1),10,D*.89,Dark);
        Guard.thread(G,-.25,.14,.25,.14,1.25f,Welt);
        Joint.thread(G,-.279,-.143,.23,-.155,1.7f,Oil);
        Joint.thread(G,-.23,.205,.201,.205,1.46f,Polish);
    }
}

inline void fingers(Brush& b,bool tips)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    for (int I=0;I<4;++I)
    {
        const double X=460.2+19.85*I, D=I==0 ? 17.6:I==3 ? 18.7:19.9;
        if (!tips)
        {
            digit(G,V(X,-36.1,-66),V(X,-22.2,-62.8),V(0,0,-1),D+1,23,Dark);
            continue;
        }
        // Keep the contact row level under the tray, with the little
        // finger tucked and the longer two leading the reach for wood.
        const double L=I==0 ? 8.:I==1 ? 13.2:I==2 ? 17.5:14.1;
        const double Arch=I==0 ? -3.4 : I==3 ? -1.4 : 0.;
        const double Curl=I==0 ? 3.7:I==1 ? 2.5:I==2 ? 1.15:.3;
        const V Base(X,22.25+Arch,-57.5), Bend(X,36.05+Arch*.46,-32+Arch),
            End(X+(I-1.5)*1.65,35.55-Curl,-32+L+Arch);
        digit(G,Base,Bend,V(0,1,-.49),D-.7,19.3,Chestnut);
        const auto Pad=digit(G,Bend,End,V(0,1,0),D-1.65,17.8,Saddlery,true);
        tipSeam(G,Pad);
        // The compressed joint rests against the lower rail. The
        // rounded end curls beyond it.
        G.oval(float(X),float(Bend.Y),float(Bend.Z),float(D)-1.f,19.3f,15.9f,Chestnut);
    }
}

inline void sleeve(Brush& b)
{
    using namespace Leather;
    using V=FVector;
    Pen G{b};
    // The motion rigs both draw from the wrist down local -X. Compensate
    // for the pen's bore offset once to keep that same wrist origin.
    const V Wrist(0,-160,140), Outside(0,-.971,.238);
    const auto Cloth=form(G,Sculpt::Forearm,Wrist+V(-419,0,-3),Wrist+V(-41,0,0),
                          Outside,115,117,0x28424c);
    // The side seam runs down to the roll. Short sections turn over the
    // larger gathered folds without bridging the dark creases.
    for (int I=0;I<19;++I)
    {
        const double U=-.365+I*.04;
        Cloth.thread(G,-.179,U,-.179,U+.041,2.9f,0x203945);
        if (I>=9 && (I%2)==0)
            Cloth.thread(G,-.141,U,-.141,U+.019,1.8f,0x43616a);
    }
    const auto Cuff=form(G,Sculpt::WristCuff,Wrist+V(-67,0,0),Wrist+V(11,0,0),
                         Outside,79,82,0x59382e);
    // A saddle stitch follows the top edge of the cuff. Fastener and
    // keeper follow the leather surface even under a rolled wrist.
    for (int I=0;I<12;++I)
    {
        const double Y=-.378+.063*I;
        Cuff.thread(G,Y,.24,Y+.038,.244,1.51f,Thread);
        Cuff.thread(G,Y,-.298,Y+.064,-.298,1.95f,Oil);
    }
    for (int I=0;I<4;++I)
    {
        const double U=-.212+.093*I;
        Cuff.thread(G,-.164,U,-.164,U+.094,5.4f,Welt);
        Cuff.thread(G,.061,U,.061,U+.094,5.4f,Welt);
        Cuff.thread(G,-.164,U,-.164,U+.094,3.68f,0x926c49,1.89);
        Cuff.thread(G,.061,U,.061,U+.094,3.68f,0x926c49,1.89);
        const double Y=-.164+.05625*I;
        Cuff.thread(G,Y,-.212,Y+.057,-.212,3.69f,0x926c49,1.42);
        Cuff.thread(G,Y,.157,Y+.057,.157,3.69f,0x926c49,1.42);
    }
    Cuff.thread(G,-.052,-.203,-.052,.007,2.71f,0xd2a359);
    Cuff.tack(G,.213,-.008,5.6f,0x926c49);
}

inline void barrel(Brush& b, int barrelIndex)
{
    using namespace Paint;
    Woodcut::Repeater g{b};
    const float end=muzzleX(barrelIndex)*10;
    g.axle((422+end)*.5f,0,0,end-422,26,blued);
    g.axle(496,0,0,142,33,scale);
    g.axle(594,0,0,83,30,petrol);
    g.axle(444,0,0,21,39,soot);
    g.axle(452,0,0,7,40,bare);
    g.axle(545,0,0,12,36,oxide);
    g.axle(556,0,0,14,37,soot);
    g.axle(563,0,0,4,38,scale);
    g.axle(634,0,0,20,37,scale);
    g.axle(641,0,0,6,39,soot);
    g.block(500,-7,15,77,5,2,bare,0,0,-27);
    g.block(488,-7,16,26,4,1,scale,0,0,-27);
    g.block(588,-10,11,31,5,2,oxide,0,0,-46);
    // The paint has worn down to two broken flats where this borrowed
    // length of rail was filed to fit the old ferrule.
    g.block(518,-12.2f,10.9f,42,10,4,blued,0,0,-47);
    g.block(515,-13.4f,12,29,5,2.4f,scale,0,0,-47);
    g.block(506,-13.9f,12.5f,11,4,1.9f,bare,0,0,-47);
    g.block(607,-6,14,28,9,3,blued,0,0,-23);
    g.block(611,-6.3f,14.9f,16,6,2.5f,oxide,0,0,-23);
    g.block(621,-6.5f,15.5f,8,4,1.8f,scale,0,0,-23);
    g.block(642,-14,13,22,15,6,soot,0,0,-47);
    g.block(641,-16,15,13,12,5,red,0,0,-47);
    g.block(639,-18,17,7,8,3,scale,0,0,-47);
    if (barrelIndex==2) {
        // Short and broad, with a battered red collar.
        g.axle(669,0,0,52,39,oxide);
        g.axle(655,0,0,16,40,red);
        g.axle(677,0,0,26,41,blued);
        for (int i=0; i<3; ++i)
            g.block(669+8.f*i,-15,13,4,9,3,soot,0,0,-45);
        g.axle(695,0,0,10,43,bare);
        g.axle(696,0,0,4,45,blued);
        g.block(681,-21,-3,24,8,16,soot);
        g.block(685,-25,-3,13,4,11,red);
        g.disk(685,-27,-3,4,7,scale);
        g.axle(636,0,-24,23,27,soot);
    } else {
        // A second weathered tube stops early on the long silhouette.
        g.axle(706,0,-26,143,19,scale);
        g.axle(774,0,-26,15,24,soot);
        g.block(728,0,-14,16,26,41,blued);
        g.axle(728,0,0,18,32,petrol);
        g.axle(728,0,-26,18,23,blued);
        g.disk(728,-14,-15,5,8,bare);
        if (barrelIndex==1) {
            g.axle(685,0,0,80,31,scale);
            g.axle(760,0,0,47,31,blued);
            g.axle(784,0,0,19,33,bare);
            g.axle(807,0,0,31,31,oxide);
            g.axle(807,0,0,12,32,whitewash);
            g.block(866,0,13,90,6,2,scale);
            g.axle(948,0,0,40,31,petrol);
            // A narrow compression band repaired with two bent shims.
            g.block(871,-12,5,114,5,15,blued,0,0,-21);
            g.block(871,-14,6,87,4,6,scale,0,0,-21);
            g.block(844,-16,6,21,3,4,oxide,0,0,-21);
            g.axle(911,0,0,9,37,soot);
            g.axle(915,0,0,4,38,scale);
            g.axle(937,0,0,6,33,oxide);
        } else {
            g.axle(682,0,0,57,28,petrol);
            g.axle(696,0,0,13,30,oxide);
            g.axle(790,0,0,29,34,scale);
            g.block(766,-11,8,46,9,5,oxide,0,0,-54);
            g.block(768,-13,9,28,7,4,scale,0,0,-54);
            g.axle(782,0,0,7,36,blued);
        }
        g.axle(end-12,0,0,24,34,soot);
        g.axle(end-20,0,0,5,36,bare);
        g.axle(end-4,0,0,8,35,scale);
        g.block(end-13,-13,12,16,10,5,soot,0,0,-46);
        g.block(end-10,-14,13,9,8,4,blued,0,0,-46);
    }
}

inline void optic(Brush& b, int opticIndex, int barrelIndex=0)
{
    using namespace Paint;
    Woodcut::Repeater g{b};
    if (opticIndex==1) {
        // An empty clipped-corner window around the HUD dot at Y=0, Z=68.
        g.block(381,0,35,81,37,7,soot);
        g.block(384,0,39,60,50,5,scale);
        g.block(381,0,42,48,62,6,blued);
        g.block(359,0,42,5,58,5,petrol);
        g.block(381,0,94,22,46,5,petrol);
        g.block(370,0,94,4,46,4,soot);
        g.block(380,-11,96,16,11,2,bare);
        for (float s : {-1.f,1.f}) {
            g.block(381,31*s,64,22,5,42,petrol);
            g.block(381,26*s,89,22,16,5,petrol,0,0,45*s);
            g.block(370,31*s,64,4,4,42,soot);
            g.block(370,26*s,89,4,16,4,soot,0,0,45*s);
            g.block(381,30*s,47,30,11,9,blued);
            g.disk(379,35*s,46,4,8,scale);
        }
        g.disk(381,-35,64,7,16,soot);
        g.disk(381,-39,64,4,14,bare);
        g.block(381,-41,64,11,2,3,soot,0,-25);
        g.block(368,-31,73,2,3,7,scale);
        g.block(355,-15,42,4,7,3,red);
        g.block(356,1,40,4,17,4,soot);
        g.block(353,0,41,3,7,2,scale);
        g.block(368,11,94,3,14,2,scale);
        for (float Side : {-1.f,1.f}) {
            g.block(369,31*Side,54,6,7,17,blued,0,0,8*Side);
            g.block(366,30*Side,49,5,8,9,soot,0,0,28*Side);
            g.axle(363,30*Side,49,2,4,scale);
            g.axle(356,22*Side,42,4,6,soot);
            g.axle(354,22*Side,42,3,4,bare);
        }
        return;
    }
    // Both iron sights sit just below the sight line at full aim.
    g.block(339,0,35,46,33,6,soot);
    g.block(336,0,40,29,37,5,scale);
    g.block(329,0,44,11,35,7,blued);
    g.block(323,0,46,2,32,1.4f,bare);
    g.block(321,0,39,2,32,4,soot);
    g.block(320,0,40,1.3f,24,1.1f,petrol);
    for (int I=-3; I<=3; ++I)
        g.block(319.5f,3.9f*I,40,1.3f,1.2f,I==0?3.2f:1.7f,scale);
    for (float s : {-1.f,1.f}) {
        g.block(329,12*s,51,11,9,13,blued);
        g.block(329,12*s,57,11,8,3,scale);
        g.block(324,15*s,48,2.6f,3.5f,5,scale,0,0,-31*s);
        g.block(323,12*s,57.8f,1.6f,6,1.1f,bare);
        g.block(323,12*s,53,2,4,6,soot);
        g.block(322,12*s,53,1,2,4,whitewash,0,0,0,true);
        g.disk(335,19*s,41,4,8,soot);
        g.disk(335,21*s,41,2,5,bare);
        g.block(324,16*s,45,8,6,9,soot,0,0,27*s);
        g.block(320,16*s,46,3,3,7,scale,0,0,27*s);
        g.axle(320,14*s,40,4,5,blued);
        g.block(318,14*s,40,2,4,1.4f,bare,0,0,32*s);
    }
    const float x=muzzleX(barrelIndex)*10-43;
    g.axle(x,0,0,16,34,blued);
    g.block(x,0,20,31,12,13,blued);
    g.block(x,0,30,19,9,14,scale);
    g.block(x,0,46,13,4,33,soot);
    g.block(x-7,0,52,1.6f,2,13,red);
    g.axle(x,0,61,13,6,soot);
    g.axle(x-7,0,61,1.5f,4,0xffac64,true);
}

} // namespace SalvageRifle
} // namespace Watch
