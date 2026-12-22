#include "YardArt.h"
#include "Oilskin.h"
#include "SculptSurface.h"
#include "SurvivorArt.h"
#include "Math/RotationMatrix.h"

namespace Watch::YardArt
{
namespace Shed
{
using namespace SurvivorArt::Salvage;
using V=FVector;
using R=FRotator;

constexpr unsigned Tar=0x263e43, Patch=0x35555a, Hem=0x20343e;
constexpr unsigned Flax=0xbf9b68, Straw=0xd7b269, LightStraw=0xe6cc83;
constexpr unsigned OldHide=0x69402e, Cord=0xb9a57e, Kettle=0x53636a;
constexpr float HingeX=.272f, HingeZ=.699f;
const V Hanger(16.3,0,173.4), Collar(19.6,-8.7,158.4);

void link(Brush& B,V From,V To,float Width,unsigned Tint)
{
    const V P=(From+To)*.5;
    const R Q=FRotationMatrix::MakeFromZ(To-From).Rotator();
    B.tube(float(P.X),float(P.Y),float(P.Z),Width,Width,float((To-From).Size())+.27f*Width,
           Tint,float(Q.Yaw),float(Q.Pitch),float(Q.Roll));
}

void form(Brush& B,int Profile,V Mid,V Full,unsigned Tint,R Turn=R::ZeroRotator)
{
    B.ball(float(Mid.X),float(Mid.Y),float(Mid.Z),float(Full.X),float(Full.Y),float(Full.Z),Tint,
           float(Turn.Yaw),float(Turn.Pitch),float(Turn.Roll));
    B.pieces.back().kind=Profile;
}

// The stitching and diagonal straps follow the waxed cloth, including
// its folds. A few loose ends hang below the belt where the stuffing
// has pulled the hem free.
struct FPanel
{
    int Shape;
    V Centre,Size;

    void draw(Brush& B,unsigned Tint) const { form(B,Shape,Centre,Size,Tint); }

    V point(double Y,double Z) const
    {
        const double U=(Y-Centre.Y)/Size.Y, W=(Z-Centre.Z)/Size.Z;
        const double D=Sculpt::Front(Shape,U,W);
        return V(Centre.X+FMath::Max(.05,D)*Size.X,Y,Z);
    }

    void seam(Brush& B,double A,double H,double Y,double Z,float Weight,unsigned Dye,int N) const
    {
        V Start=point(A,H);
        for (int I=1;I<=N;++I)
        {
            const double T=double(I)/N;
            const auto End=point(A+(Y-A)*T,H+(Z-H)*T);
            link(B,Start,End,Weight,Dye);
            Start=End;
        }
    }
};

void clump(Brush& B,V At,V Dir,float Width,int N)
{
    const auto Q=FRotationMatrix::MakeFromZ(Dir).Rotator().Quaternion();
    for (int I=0;I<N;++I)
    {
        const float A=I*2.39996f;
        const float U=.5f*Width*FMath::Cos(A), W=.5f*Width*FMath::Sin(A);
        const V P=At+Q.RotateVector(V(U,W,0));
        const V End=P+Dir*(.57+.119*(I%5))+Q.RotateVector(V(U*.59,W*.48,0));
        const R Turn=FRotationMatrix::MakeFromZ(End-P).Rotator();
        const V Mid=.5*(P+End);
        const auto Tint=I%4==2 ? LightStraw:I%3 ? Straw:Sap;
        B.cone(float(Mid.X),float(Mid.Y),float(Mid.Z),.011f,.013f,float((End-P).Size()),
               Tint,float(Turn.Yaw),float(Turn.Pitch),float(Turn.Roll));
    }
}

// Narrow timber toe boards sit in the grade. Count the brass dogs at
// either end to distinguish the short stance from the longer firing line.
void mark(Brush& B,float Y,int Dogs)
{
    const float X=Y-Oilskin::Y;
    B.box(X,0,.023f,.168f,1.409f,.057f,Beam);
    B.box(X+.016f,0,.055f,.123f,1.381f,.022f,Fir);
    B.box(X+.045f,.003f,.067f,.029f,1.371f,.006f,Canvas);
    for (float S:{-1.f,1.f})
    {
        B.box(X,.637f*S,.068f,.172f,.119f,.018f,Iron);
        for (int I=0;I<Dogs;++I)
            B.tube(X,.638f*S+(I-.5f*(Dogs-1))*.056f,.081f,.034f,.034f,.014f,Brass);
        B.box(X-.038f,.276f*S,.066f,.009f,.289f,.005f,Oak,-1.f*S);
    }
}

void rack(Brush& B)
{
    // Twin posts outside the rail. Iron outriggers pass over the fence,
    // keeping the toe of each slat clear of the existing rising brace.
    for (float S:{-1.f,1.f})
    {
        const float Y=.651f*S;
        B.box(-.166f,Y,1.181f,.143f,.143f,2.409f,Beam);
        B.box(-.163f,Y,.117f,.156f,.159f,.221f,Zinc);
        for (float Z:{1.174f,2.198f,2.35f})
            B.box(-.164f,Y,Z,.155f,.164f,.079f,Iron);
        B.box(.013f,Y,2.251f,.557f,.111f,.117f,Oak);
        strut(B,-.165f,Y,1.812f,.208f,Y,2.254f,.079f,Fir);
        B.tube(.297f,Y,2.252f,.061f,.061f,.031f,Iron,0,90);
        B.box(-.04f,Y,1.261f,.361f,.068f,.083f,Iron);
        strut(B,-.059f,Y,1.267f,.247f,.524f*S,.754f,.059f,Zinc);
        B.box(.25f,.523f*S,.756f,.081f,.085f,.171f,Iron);
        B.tube(.292f,.521f*S,.744f,.055f,.055f,.033f,Rust,0,90);
    }
    B.box(.168f,0,2.22f,.149f,1.605f,.131f,Beam);
    B.box(.174f,0,2.295f,.16f,1.606f,.038f,Fir);
    B.box(.166f,0,1.734f,.079f,1.024f,.071f,Beam);
    B.box(.243f,0,.715f,.061f,1.095f,.083f,Oak);
    for (float S:{-1.f,1.f})
    {
        const float Y=.419f*S;
        for (int I=0;I<3;++I)
        {
            const float L=Y+(I-1)*.019f;
            link(B,V(.248,L,2.136),V(.251,L,2.324),.018f,Sap);
            link(B,V(.251,L,2.324),V(.083,L,2.324),.018f,Cord);
        }
        link(B,V(.238,Y,2.199),V(.149,Y,1.734),.022f,Cord);
        link(B,V(.084,Y,2.218),V(.18,Y,1.734),.016f,Oak);
        B.tube(.194f,Y,1.742f,.061f,.061f,.055f,Iron,0,90);
        B.tube(.225f,Y,1.742f,.028f,.028f,.022f,Brass,0,90);
        const float L=.25f*S;
        B.box(.26f,L,HingeZ,.103f,.249f,.084f,Iron);
        B.tube(HingeX,L,HingeZ,.074f,.074f,.316f,Zinc,0,0,90);
        for (float E:{-.149f,.149f})
            B.tube(HingeX,L+E,HingeZ,.087f,.087f,.022f,Iron,0,0,90);
    }
    mark(B,Oilskin::BladeY,1);
    mark(B,Oilskin::LineY,2);
}


// A coat in the proportions of a drowned traveller. Both shoulders are
// filled with straw and bound with the same old rope. The asymmetry comes
// from a knotted sailcloth sack set under one torn sleeve.
void coat(Brush& B)
{
    const FPanel Body{Sculpt::OilCoat,V(.235,0,1.234),V(.175,.868,.886)};
    Body.draw(B,Tar);
    form(B,Sculpt::Bandage,V(.183,0,1.621),V(.162,.596,.174),Hem);
    for (float S:{-1.f,1.f})
    {
        // The inset sleeves end at different heights. The right one was
        // shortened to bind up the straw under the shoulder.
        const float W=S>0 ? 1.271f:1.163f;
        const float Length=S>0 ? .446f:.611f;
        form(B,Sculpt::Fringe,V(.178,.391*S,W),V(.133,.188,Length),
             S>0 ? Patch:Tar,R(-2,4*S,4*S));
        const float Slit=W-Length*.5f+.104f;
        form(B,Sculpt::Bandage,V(.174,.391*S,Slit),V(.151,.178,.083),OldHide);
        clump(B,V(.198,.389*S,Slit-.022),V(.015,.031*S,-.142),.064f,11);

        form(B,Sculpt::Fringe,V(.27,.192*S,.955),V(.08,.378,.393),S>0 ? Tar:Patch);
        const auto P=Body.point(S*.218,1.438);
        const auto D=Body.point(S*.108,1.242);
        link(B,P,D,.047f,S>0 ? Hem:OldHide);
        for (int I=0;I<3;++I)
        {
            const double H=1.257+.069*I;
            const double Y=(.115+.038*I)*S;
            const auto A=Body.point(Y,H);
            B.tube(float(A.X)+.022f,float(A.Y),float(A.Z),.027f,.027f,.011f,Zinc,0,90);
        }
        link(B,V(.18,.239*S,1.62),V(.165,.39*S,1.732),.052f,Beam);
    }
    form(B,Sculpt::Pauldron,V(.19,-.324,1.515),V(.182,.327,.336),Patch,R(-8,8,-13));
    const FPanel Sack{Sculpt::Belly,V(.201,.311,1.566),V(.213,.375,.397)};
    Sack.draw(B,Olive);
    Sack.seam(B,.233,1.391,.393,1.704,.018f,Oak,7);
    Sack.seam(B,.201,1.426,.346,1.719,.014f,Sap,7);
    Body.seam(B,-.175,1.503,.169,1.072,.054f,OldHide,9);
    Body.seam(B,-.146,1.502,.195,1.078,.007f,Sap,10);

    // A cord through two frayed holes keeps the sack tied onto the rack.
    link(B,V(.174,.39,1.737),Sack.point(.36,1.679),.019f,Cord);
    clump(B,V(.167,.223,1.672),V(.026,.088,.108),.082f,10);
    clump(B,V(.164,-.356,1.608),V(-.008,-.089,.131),.079f,8);
    for (float S:{-1.f,1.f})
    {
        // Mismatched leather tabs sewn across the torn opening.
        const float U=.064f*S;
        B.box(.301f,U,1.014f,.037f,.412f,.084f,OldHide,1,0,3*S);
        B.box(.297f,.26f*S,1.015f,.046f,.239f,.078f,OldHide,8*S);
        for (int I=0;I<3;++I)
            B.tube(.321f,S*(.224f+.047f*I),1.026f,.016f,.016f,.007f,Zinc,0,90);
    }
    B.box(.332f,-.113f,1.016f,.026f,.129f,.09f,Iron,0,0,6);
    B.box(.344f,-.114f,1.016f,.009f,.103f,.065f,Rust,0,0,6);
    B.box(.351f,-.113f,1.018f,.007f,.071f,.042f,Beam,0,0,6);
    B.box(.353f,-.126f,1.018f,.009f,.055f,.009f,Zinc,0,0,4);
    // Hand-darned patch centred on the hanging flap.
    B.box(.29f,-.201f,.901f,.031f,.166f,.119f,Olive,0,2,9);
    for (int I=0;I<5;++I)
    {
        const float Y=-.259f+.029f*I;
        B.box(.308f,Y,.947f-.004f*I,.009f,.008f,.018f,Cord,0,0,-23);
    }
}

void kettle(Brush& B)
{
    const FPanel Hood{Sculpt::Belly,V(.188,-.09,1.756),V(.202,.443,.424)};
    Hood.draw(B,Flax);
    // A broken cookpot protects the filled sack. The broken bail stands
    // clear of the crooked rim on one side. No face is painted on the hood.
    B.tube(.181f,-.091f,1.92f,.227f,.449f,.209f,Petrol,0,3,-6);
    B.tube(.189f,-.091f,1.836f,.258f,.513f,.052f,Iron,0,3,-6);
    B.tube(.186f,-.09f,1.859f,.254f,.483f,.012f,Tin,0,3,-6);
    B.tube(.173f,-.091f,2.018f,.231f,.444f,.026f,Kettle,0,3,-6);
    B.tube(.171f,-.091f,2.035f,.178f,.332f,.016f,Rust,0,3,-6);
    for (float S:{-1.f,1.f})
    {
        const float Y=-.091f+.201f*S;
        B.tube(.217f,Y,1.935f+.021f*S,.061f,.061f,.093f,Zinc,0,0,90);
        B.tube(.216f,Y+.046f*S,1.935f+.021f*S,.035f,.035f,.032f,Iron,0,0,90);
    }
    V Last(.218,-.337,1.916);
    for (int I=1;I<=9;++I)
    {
        const double A=.27925*I;
        const V Next(.218+.027*FMath::Sin(A),-.091-.246*FMath::Cos(A),
                     1.936+.174*FMath::Sin(A)-.02*FMath::Cos(A));
        link(B,Last,Next,.018f,Iron);
        Last=Next;
    }
    Hood.seam(B,-.153,1.805,-.111,1.625,.011f,Beam,7);
    for (int I=0;I<4;++I)
    {
        const double Y=-.151+.009*I, Z=1.79-.038*I;
        Hood.seam(B,Y-.024,Z-.012,Y+.024,Z+.013,.009f,Cord,2);
    }
    form(B,Sculpt::Bandage,V(.183,-.09,1.602),V(.149,.282,.072),Oak);
    clump(B,V(.235,-.197,1.616),V(.029,-.084,-.134),.067f,11);
    clump(B,V(.212,.018,1.611),V(.026,.054,-.107),.038f,6);
}

void slat(Brush& B,float S)
{
    const float Y=S*.25f;
    B.box(HingeX,Y,.388f,.073f,.224f,.616f,Beam);
    for (int I=0;I<3;++I)
    {
        const float W=Y+.072f*(I-1);
        B.box(.312f,W,.378f,.025f,.069f,.591f+.026f*((I+1)%3),I==1 ? Oak:Greywood);
        for (float H:{.241f,.546f})
            B.tube(.329f,W,H,.019f,.019f,.012f,Iron,0,90);
    }
    B.box(.315f,Y,.621f,.034f,.118f,.128f,Iron);
    B.tube(HingeX,Y,HingeZ,.091f,.091f,.117f,Iron,0,0,90);
    B.tube(.334f,Y,.598f,.034f,.034f,.016f,Zinc,0,90);
    B.box(.298f,Y,.395f,.11f,.241f,.056f,OldHide,0,0,S*7);
    B.box(.302f,Y,.136f,.162f,.244f,.122f,Beam,0,-6);
    B.box(.312f,Y,.088f,.183f,.252f,.034f,Iron);
    B.box(.324f,Y,.171f,.139f,.247f,.026f,Sap,0,-4);
    clump(B,V(.298,Y,.466),V(.011,.109*S,.132),.051f,5);
}


// A damped recoil about the pin uses a smooth, finite envelope. Lean out
// into the pull briefly, absorb the return and settle back onto the wind.
double ring(double Age,double Frequency,double Fade)
{
    if (Age<0. || Age>=1.25) return 0.;
    const double U=FMath::Clamp((1.25-Age)/.24,0.,1.);
    return FMath::Sin(Age*Frequency)*FMath::Exp(-Age*Fade)*U*U*(3.-2.*U);
}

FTransform about(V Pin,R Turn)
{
    const auto Q=Turn.Quaternion();
    return FTransform(Q,Pin-Q.RotateVector(Pin));
}
} // namespace Shed

void make(Brush (&Parts)[Count])
{
    for (auto& B:Parts) B.pieces.clear();
    Shed::rack(Parts[Rack]);
    Shed::coat(Parts[Coat]);
    Shed::kettle(Parts[Headgear]);
    Shed::slat(Parts[LeftSlat],-1);
    Shed::slat(Parts[RightSlat],1);
}

void pose(FTransform (&Out)[Count],float Clock,float HitAge,int Zone)
{
    using Z=Oilskin::Zone;
    const Z Area=static_cast<Z>(Zone);
    const bool Shoulder=Area==Z::Shoulder, Helm=Area==Z::Head, Low=Area==Z::Leg;
    const bool Heavy=Area==Z::Blade || Area==Z::Spell;
    const double Age=Area==Z::None ? -1.:double(HitAge);
    const double Push=Shed::ring(Age,22.,5.8);
    const double Wind=FMath::Sin(1.74*double(Clock))+.23*FMath::Sin(2.73*double(Clock));
    const double Amount=Heavy ? 1.32 : Low ? .35 : Helm ? .61 : 1.;
    Out[Rack]=FTransform::Identity;
    Out[Coat]=Shed::about(Shed::Hanger,FRotator(.24*Wind-3.1*Push*Amount,
        Push*(Shoulder ? 4.6:1.3),.38*Wind+Push*(Shoulder ? 3.24:-1.34)));
    const double Tap=Shed::ring(Age,31.,7.3);
    Out[Headgear]=Shed::about(Shed::Collar,FRotator(.21*Wind+Tap*(Helm ? 9.4:2.7)*Amount,
        Tap*(Helm ? 5.7:-1.65),Tap*(Shoulder ? -5.1:2.24)))*Out[Coat];
    // Hinge pins stay on the fixed crosspiece. The two boards are not
    // identical weights and knock against their stops at different times.
    for (int I=0;I<2;++I)
    {
        const FVector Pin(100.*Shed::HingeX,I ? 25.:-25.,100.*Shed::HingeZ);
        const double Knock=Shed::ring(Age,I ? 27.:23.,5.4);
        const double Pitch=(I ? .19:-.13)*Wind-Knock*(Low ? 6.3:Heavy ? 4.1:.96);
        Out[LeftSlat+I]=Shed::about(Pin,FRotator(Pitch,0,0));
    }
}
}
