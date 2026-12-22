#include "CreelArt.h"
#include "CoreMinimal.h"
#include "Creel.h"
#include "LandscapeRegions.h"
#include "TownClimate.h"
#include "Math/RotationMatrix.h"

// A short headrace lets the same stretch of fence carry local water in
// each region. All coordinates below are in metres, looking out from the
// village. Local +X goes out over the water and +Y is the angler's right.
namespace Watch::CreelArt
{
namespace Reach
{
using namespace SurvivorArt::Salvage;
using V=FVector;
using Regions::Biome;
constexpr float Level=.8f;
constexpr unsigned Bleached=0xe6ddbb, Cork=0xae6531, Scarlet=0xd3462f;
constexpr unsigned Cold=0x234456, Haze=0x568d92, Foam=0xb1d3ca;
constexpr unsigned Trout=0x658582, Silver=0xd4d2af, Stripe=0xc36543;

void fit(Brush& B,std::size_t First)
{
    place(B,First,Creel::Station.x,Creel::Station.y,90.f);
}

void turn(Brush& B,std::size_t First,const V& Point,const FQuat& Rotation,float Scale=1.f)
{
    for (auto I=First;I<B.pieces.size();++I)
    {
        auto& P=B.pieces[I];
        const auto Pos=Point+Rotation.RotateVector(V(P.x,P.y,P.z))*Scale;
        const auto Rot=(Rotation*FRotator(P.pitch,P.yaw,P.roll).Quaternion()).Rotator();
        P.x=float(Pos.X); P.y=float(Pos.Y); P.z=float(Pos.Z);
        P.sx*=Scale; P.sy*=Scale; P.sz*=Scale;
        P.pitch=float(Rot.Pitch); P.roll=float(Rot.Roll); P.yaw=float(Rot.Yaw);
    }
}

// Connectors use the cylinder profile. Neither their shape/material key
// nor their order within the moving brush changes as the loaded pole bows.
void taper(Brush& B,const V& A,const V& D,float Diameter,unsigned Paint,float Overlap=0.f)
{
    const V Axis=D-A, P=.5*(A+D);
    const FRotator R=FRotationMatrix::MakeFromZ(Axis).Rotator();
    B.tube(float(P.X),float(P.Y),float(P.Z),Diameter,Diameter,
           float(Axis.Size())+Overlap,Paint,float(R.Yaw),float(R.Pitch),float(R.Roll));
}

void pin(Brush& B,const V& Point,const V& Unit,float Diameter,float Thickness,unsigned Paint)
{
    const V Half=Unit*(Thickness*.5f);
    taper(B,Point-Half,Point+Half,Diameter,Paint);
}

void oval(Brush& B,const V& P,float Length,float Width,float H,unsigned Paint,float Yaw=0)
{
    B.ball(float(P.X),float(P.Y),float(P.Z),Length,Width,H,Paint,Yaw);
}

// Trout from the mountain fishery. The jaw points toward +X, the notched
// tail turns about the wrist and the lateral line follows the flank.
void trout(Brush& B,const V& Point,const FRotator& Rot,float Scale,float Beat,bool Detailed)
{
    const auto First=B.pieces.size();
    B.ball(.016f,0,0,.463f,.124f,.156f,Trout);
    B.ball(.024f,0,-.021f,.402f,.128f,.12f,Silver);
    B.ball(.178f,0,.004f,.155f,.106f,.112f,Trout,0,-7);
    B.ball(.229f,0,-.023f,.077f,.085f,.036f,Silver,0,1);
    B.ball(-.036f,0,.094f,.135f,.016f,.065f,Cold,0,-24);
    B.ball(-.071f,0,.088f,.066f,.012f,.083f,Trout,0,27);
    for (float S:{-1.f,1.f})
    {
        B.ball(.045f,.062f*S,.006f,.268f,.014f,.032f,Stripe);
        B.ball(.203f,.049f*S,.023f,.034f,.013f,.034f,Iron);
        B.ball(.114f,.081f*S,-.044f,.127f,.028f,.052f,Stripe,19*S,21,15*S);
        if (!Detailed) continue;
        B.ball(.214f,.058f*S,.032f,.011f,.008f,.011f,Bleached);
        B.ball(.154f,.053f*S,.003f,.042f,.018f,.094f,Cold,-5*S,9);
        B.ball(.147f,.056f*S,-.003f,.039f,.018f,.092f,Silver,-5*S,9);
        B.ball(.231f,.039f*S,-.011f,.056f,.016f,.009f,Char,-21*S,3);
        for (int I=0;I<6;++I)
        {
            const float X=-.123f+.044f*I;
            B.ball(X,S*(.054f-.504f*X*X),.039f+.01f*(I%2),
                   .017f,.014f,.014f,Cold);
        }
    }
    const auto Tail=B.pieces.size();
    B.ball(-.041f,0,.004f,.142f,.068f,.074f,Trout);
    for (float S:{-1.f,1.f})
        B.ball(-.124f,0,.039f*S,.146f,.033f,.057f,S>0 ? Trout:Stripe,0,-36*S);
    turn(B,Tail,V(-.146f,0,0),FRotator(0,Beat,0).Quaternion());
    turn(B,First,Point,Rot.Quaternion(),Scale);
}


// The reel seat stays on the rack. A load changes the angle of each cane
// section rather than shortening the rod, so the line follows every eye.
const V Seat(.446,.878,1.244);
struct FCurrent
{
    double Time,Under,Advance,Load;
    bool Reeling;
    V Float;
};

V cane(Brush& B,const FCurrent& Cast)
{
    const double T=Cast.Time;
    const double Pull=Cast.Reeling ? .5+.5*FMath::Sin(10.7*T):0.;
    const double Angle=Cast.Advance*(-.184+.54*(Cast.Float.Y+.12));
    const double Heading=-11.+Angle*16.;
    const double Rise=23.8+1.2*FMath::Sin(T*1.65)-8.1*Cast.Advance-3.7*Cast.Under+6.4*Pull
                       +14.7*FMath::Sin(Cast.Advance*UE_PI);
    const FRotator Root(Rise,Heading,0);
    const V Forward=Root.Vector(), Right=FRotator(0,Heading+90.,0).Vector();
    const V Down=V::CrossProduct(Right,Forward);
    const V Heel=Seat-Forward*.332;
    taper(B,Heel,Seat+Forward*.175,.056f,Beam);
    pin(B,Heel,Forward,.069f,.057f,Iron);
    pin(B,Seat-Forward*.228,Forward,.065f,.151f,Cork);
    for (double L:{-.146,-.111,.047,.138})
        pin(B,Seat+Forward*L,Forward,.062f,.017f,Brass);

    const V ReelAt=Seat-Forward*.097, Axle=ReelAt+Down*.108;
    taper(B,ReelAt,Axle,.026f,Iron);
    pin(B,Axle,Right,.128f,.114f,Iron);
    pin(B,Axle,Right,.139f,.067f,Canvas);
    for (double S:{-1.,1.})
    {
        const V Cap=Axle+Right*(S*.043);
        pin(B,Cap,Right,.169f,.017f,Brass);
        pin(B,Cap+Right*(S*.013),Right,.123f,.014f,Petrol);
        pin(B,Cap+Right*(S*.025),Right,.056f,.034f,Iron);
    }
    const double Spin=Cast.Reeling ? 10.2*T : Cast.Advance*4.2;
    const V Handle=Axle-Right*.111;
    const V Crank=Handle+Forward*(.056*FMath::Cos(Spin))+Down*(.056*FMath::Sin(Spin));
    taper(B,Axle-Right*.059,Handle,.023f,Brass);
    taper(B,Handle,Crank,.019f,Brass);
    taper(B,Crank,Crank-Right*.052,.027f,Cork);

    V P=Seat+Forward*.16;
    V PreviousEye=Axle-Down*.061;
    for (int I=0;I<10;++I)
    {
        const double U=(I+.5)*.1;
        const double Deflection=U*U*(23.+39.*Cast.Under+8.8*Pull);
        const FRotator Tangent(Rise-Deflection,Heading+U*Angle*20.,0);
        const V Drift=Tangent.Vector();
        const V Next=P+Drift*.219;
        const float Width=.035f-.00253f*I;
        taper(B,P,Next,Width,I%3 ? Fir:Cork,.007f);
        pin(B,P,Drift,Width+.006f,.036f,I==9 ? Scarlet:Iron);
        if ((I&1)!=0)
        {
            const V Guide=Next+V::CrossProduct(Right,Drift).GetSafeNormal()*.029;
            taper(B,Next,Guide,.009f,Brass);
            pin(B,Guide,Drift,.023f,.013f,Iron);
            taper(B,PreviousEye,Guide,.0039f,Bleached,.002f);
            PreviousEye=Guide;
        }
        P=Next;
    }
    return PreviousEye;
}

// Two incomplete rings of reflected sky. Each glint has its own short
// lifetime and stays in the same material slot when the fish dives.
void wakes(Brush& B,const FCurrent& Cast)
{
    for (int Row=0;Row<2;++Row)
    {
        const double U=FMath::Frac(.81*Cast.Time+Row*.5);
        const double Wave=FMath::Sin(U*UE_PI);
        const double Radius=.075+(.242+.135*Cast.Load)*U;
        for (int I=0;I<12;++I)
        {
            const double A=.5235987756*I+Row*.34+.07*FMath::Sin(Cast.Time+I);
            const V P(Cast.Float.X+Radius*FMath::Cos(A),
                      Cast.Float.Y+.81*Radius*FMath::Sin(A),
                      Level+.005+.003*FMath::Sin(I*5.4+Cast.Time*1.3));
            const float Factor=float(.046+Wave*(.22+.72*Cast.Load));
            oval(B,P,.007f+float(Radius)*(.19f+.067f*(I%4))*Factor,
                 .003f+.012f*Factor,.003f+.009f*Factor,I%3 ? Haze:Foam,float(A/Radians)+90.f);
        }
    }
}

FCurrent current(unsigned Seed,float Clock,bool Active,float Dip,float Progress,bool Reel)
{
    const double T=FMath::Max(0.,double(Clock))+.02*double(Seed%131u);
    const bool Pull=Active && Reel;
    const double P=FMath::Clamp(double(Progress),0.,1.);
    const double Enter=Pull ? 1.: Active ? FMath::Clamp(P*8.,0.,1.):0.;
    const double Cast=Enter*Enter*(3.-2.*Enter);
    const double Depth=Active ? FMath::Clamp(double(Dip),0.,1.):0.;
    const double Load=Cast*(Pull ? 1.:.32+.68*Depth);
    // The float hangs off the last eye until the pole is set. A nibble
    // leaves the stripe exposed. At full dip the entire cork is underwater.
    const double X=2.732+Cast*(.554+.083*FMath::Cos(T*2.17))+
                   (Pull ? .136*FMath::Sin(T*5.71):0.);
    const double Y=.398+Cast*(-.491+.071*FMath::Sin(T*2.63))+
                   (Pull ? .78*(P-.5)+.143*FMath::Sin(T*4.21):0.);
    const double Z=Level+.023+.016*FMath::Sin(2.43*T)+.283*(1.-Cast)
                   +.492*FMath::Sin(Cast*UE_PI)-.258*Depth;
    return {T,Depth,Cast,Load,Pull,V(X,Y,Z)};
}

void floatLine(Brush& B,const FCurrent& Cast,const V& Eye)
{
    const double T=Cast.Time;
    const auto P=Cast.Float;
    const V Up=V(.05+.086*FMath::Sin(3.9*T),.14*FMath::Cos(2.73*T),1.).GetSafeNormal();
    const V LineTie=P+Up*.181;
    // Above the waterline the wind puts a small catenary in the line.
    // Under tension its bow almost vanishes.
    const V Wind(0,(.033+.043*FMath::Sin(T*2.1))*(1.-Cast.Load),-.071*(1.-Cast.Under));
    V From=Eye;
    for (int I=1;I<=4;++I)
    {
        const double U=I*.25;
        const V To=Eye+(LineTie-Eye)*U+Wind*(4.*U*(1.-U));
        taper(B,From,To,.0041f,Bleached,.002f);
        From=To;
    }
    taper(B,P-Up*.15,LineTie,.019f,Iron);
    oval(B,P,.123f,.123f,.145f,Scarlet);
    pin(B,P+Up*.024,Up,.121f,.032f,Bleached);
    pin(B,P+Up*.089,Up,.039f,.051f,Scarlet);
    pin(B,P+Up*.128,Up,.038f,.033f,Bleached);
    oval(B,P+Up*.162,.052f,.052f,.046f,Scarlet);
    pin(B,P-Up*.084,Up,.039f,.051f,Brass);
    wakes(B,Cast);

    // Only a fin or the silver back breaks the surface. Tail and spine
    // follow the same moving centre as the hooked line.
    const double Beat=FMath::Sin(T*(Cast.Reeling ? 13.1:5.74));
    const V Fish=P+V(.236+.12*FMath::Cos(T*3.36),-.017+.072*Beat,Level-P.Z-.143+
        .047*Cast.Load+.025*FMath::Cos(5.49*T));
    trout(B,Fish,FRotator(0,177.+17.*Beat,12.*Beat),1.26f,float(29.*Beat),false);
}


// Stepped banks hide the original grade beneath the run. The working
// surface sits high enough to see the float across the upper fence rail
// even when standing at the far edge of interaction range.
void headrace(Brush& B,Biome Climate)
{
    constexpr unsigned Water[]={0x2b6366,Cold,0x346d78,0x28747f};
    B.box(3.267f,0,.365f,4.498f,2.404f,.743f,Slate);
    B.box(3.25f,0,Level-.084f,4.522f,2.388f,.168f,Water[Climate]);
    for (float S:{-1.f,1.f})
    {
        B.box(3.22f,1.217f*S,.367f,4.604f,.201f,.791f,Beam);
        B.box(3.226f,1.165f*S,.765f,4.596f,.227f,.077f,Char);
        // Broken reflections along the moving edge of the water, with a
        // relatively quiet centre for the striped float and the line.
        for (int I=0;I<13;++I)
        {
            const float X=1.236f+.337f*I;
            const float Slip=.108f*std::cos(5.69f*I+2.4f*S);
            const float Edge=S*(.892f+.676f*Slip);
            if (Climate!=Regions::Boreal)
                B.ball(X,Edge,Level-.027f,.457f+.064f*(I%3),.422f+Slip,.059f,
                       Climate==Regions::Autumn ? Cold:0x2b6366,7.f*I-44.f);
            const float Y=S*(.571f+Slip+.081f*(I%5));
            B.ball(X+Slip,Y,Level+.004f,.03f+.008f*(I%3),.197f+Slip,.009f,
                   I%4 ? Haze:Foam,9.f*I-59.f);
            if ((I+int(S))%4==0)
                B.ball(X+.079f,Y-.148f*S,Level+.004f,.013f,.162f,.006f,Haze,-32);
        }
        if (Climate==Regions::Desert)
        {
            B.box(3.258f,1.183f*S,.841f,4.506f,.142f,.174f,Petrol);
            continue;
        }
        for (int I=0;I<10;++I)
        {
            const float U=1.272f+I*.437f;
            const float Rise=.041f*std::sin(3.65f*I+S);
            if (Climate==Regions::Island)
            {
                B.box(U,1.18f*S,.506f,.428f,.163f,.923f+Rise,I%4 ? Greywood:Fir,0,0,S*1.6f);
                B.box(U-.035f,1.18f*S,.938f+Rise,.383f,.164f,.096f,Beam,0,I%2 ? 2:-3);
            }
            else
            {
                B.box(U,1.206f*S,.691f,.431f,.294f,.489f+Rise,I%3 ? Fieldstone:Ash,0,0,3*S);
                B.ball(U-.023f,1.184f*S,.895f+Rise,.429f,.332f,.191f,
                       Climate==Regions::Boreal ? 0xc8d5dd:I%3 ? Moss:Fieldstone,-9.f+I*2,2*S);
            }
        }
    }
    B.box(5.546f,0,.388f,.24f,2.599f,.852f,Slate);
    // Flecks of reflected sky catch the current perpendicular to the run.
    for (int I=0;I<12;++I)
    {
        const float X=1.361f+.304f*I;
        const float Y=.557f*std::sin(2.061f*I+.4f);
        if (X>2.4f && X<3.8f && std::abs(Y)<.45f) continue;
        B.ball(X,Y,Level+.003f,.017f,.076f+.063f*(I%4),.007f,Haze,I*3.f-21.f);
    }
}

// A fish stencilled on two salvaged boards faces back towards the village.
void notice(Brush& B)
{
    const auto First=B.pieces.size();
    B.box(0,0,0,.091f,.837f,.492f,Char);
    for (int I=0;I<2;++I)
    {
        const float S=I ? 1.f:-1.f;
        B.box(-.047f,0,.109f*S,.035f,.793f,.205f,Petrol);
        B.box(-.068f,.349f*S,0,.032f,.039f,.461f,Fir);
        B.box(-.079f,.351f*S,.164f*S,.041f,.032f,.031f,Iron);
        B.ball(-.081f,-.18f,.053f*S,.039f,.179f,.082f,Bleached,0,0,37*S);
    }
    B.ball(-.083f,.056f,.026f,.056f,.408f,.194f,Bleached,0,0,6);
    B.ball(-.102f,.156f,.044f,.044f,.046f,.046f,Iron);
    B.box(-.081f,-.013f,-.143f,.027f,.477f,.029f,Sap);
    B.box(-.081f,.204f,-.101f,.027f,.105f,.026f,Sap,0,0,-31);
    turn(B,First,V(.248,-.791,2.041),FRotator(0,-4,3).Quaternion());
}

void wharf(Brush& B,Biome Climate)
{
    // The short deck is independent of the fence. The rod is clamped into
    // a hinge on the right, with travel for the crank under the handle.
    B.box(.748f,0,.665f,.958f,2.381f,.434f,Beam);
    for (int I=0;I<11;++I)
    {
        const float Y=(I-5)*.212f;
        const float X=.742f+.023f*std::sin(2.77f*I);
        B.box(X,Y,.924f,1.018f,.202f,.085f,I%5 ? board(I*3):Greywood);
        for (float A:{.375f,1.086f})
            B.tube(A,Y,.969f,.026f,.026f,.013f,I%2 ? Iron:Zinc);
        if (I%4==0)
            B.box(.708f,Y+.069f,.966f,.518f,.016f,.005f,Sap,4);
    }
    for (float S:{-1.f,1.f})
    {
        B.box(.742f,1.181f*S,.595f,1.01f,.163f,.875f,Oak);
        B.box(.773f,1.181f*S,1.05f,1.072f,.176f,.089f,Fir);
        for (float U:{.414f,1.13f})
        {
            B.tube(U,1.194f*S,.568f,.204f,.204f,1.166f,Beam);
            B.tube(U,1.194f*S,1.126f,.211f,.211f,.048f,Brass);
            B.tube(U,1.194f*S,1.169f,.222f,.221f,.046f,Iron);
        }
    }
    B.box(.356f,-1.122f,1.882f,.137f,.143f,1.958f,Beam);
    B.box(.347f,-1.122f,2.9f,.211f,.207f,.112f,Zinc);
    B.box(.344f,-.842f,2.378f,.113f,.892f,.092f,Oak);
    strut(B,.331f,-1.122f,2.693f,.331f,-.542f,2.381f,.067f,Fir);
    B.box(.708f,-1.124f,2.714f,.828f,.098f,.087f,Beam);
    strut(B,.422f,-1.127f,2.461f,.844f,-1.127f,2.727f,.055f,Fir);
    for (float Y:{-1.025f,-.546f}) B.tube(.298f,Y,2.31f,.022f,.022f,.164f,Iron);
    notice(B);
    lamp(B,1.034f,-1.122f,2.291f);
    if (Climate==Regions::Boreal)
    {
        B.ball(.356f,-1.122f,2.969f,.247f,.26f,.122f,0xe2edf2);
        B.box(.344f,-.842f,2.46f,.123f,.79f,.093f,0xc8d5dd);
    }

    B.box(.452f,1.047f,1.096f,.159f,.121f,.286f,Beam);
    B.box(.451f,1.043f,1.223f,.163f,.137f,.127f,Iron);
    B.box(.463f,1.041f,1.045f,.179f,.142f,.051f,Brass);
    pin(B,Seat+V(0,.098,0),V::RightVector,.067f,.254f,Iron);
    pin(B,Seat+V(0,.036,0),V::RightVector,.095f,.027f,Brass);
    pin(B,Seat+V(0,.239,0),V::RightVector,.094f,.055f,Rust);

    // The basket, tin of grubs and a spare hook are within reach on the
    // left. Separate loose strands and the open lid give them depth.
    TownClimate::Yard::creel(B,.67f,-.731f,.967f,.749f);
    for (int I=0;I<6;++I)
    {
        const float A=(I*30.f+15.f)*Radians, D=(I*30.f+45.f)*Radians;
        taper(B,V(.67,-.731+.208*std::cos(A),1.298+.224*std::sin(A)),
                V(.67,-.731+.208*std::cos(D),1.298+.224*std::sin(D)),.026f,Beam,.015f);
    }
    B.tube(.613f,-.283f,1.029f,.254f,.254f,.121f,Petrol);
    B.tube(.613f,-.283f,1.091f,.27f,.27f,.019f,Brass);
    B.tube(.613f,-.283f,1.101f,.227f,.227f,.014f,Char);
    B.tube(.485f,-.471f,1.029f,.262f,.262f,.024f,Tin,0,-26,-9);
    for (int I=0;I<5;++I)
    {
        const float A=I*72.f;
        B.ball(.613f+.071f*std::cos(A*Radians),-.283f+.071f*std::sin(A*Radians),1.112f,
               .085f,.029f,.034f,I%2 ? Ochre:Sap,74+A,I%2 ? 7:-10);
    }
    B.box(1.07f,-.425f,1.001f,.168f,.616f,.064f,Oak);
    for (int I=0;I<4;++I)
    {
        const float Y=.116f*I-.614f;
        B.tube(1.076f,Y,1.093f,.021f,.021f,.184f,Iron);
        B.ball(1.076f,Y,1.09f,.081f,.078f,.102f,I%2 ? Petrol:Scarlet);
        B.tube(1.076f,Y,1.112f,.079f,.079f,.028f,Bleached);
        B.tube(1.076f,Y,1.171f,.029f,.029f,.034f,I%2 ? Ochre:Wick);
    }
}


// Short sheets curl away from the lip before they meet the pool.
// Offset reflection strips make a small, legible seam in each fall.
void sheet(Brush& B,float X,float Y,float H,float Width)
{
    for (int I=0;I<5;++I)
    {
        const float Offset=(I-2)*Width*.196f;
        const float U=X-.126f-.022f*std::cos(2.47f*I);
        const float V0=Y+Offset;
        const auto Tone=I%3 ? Haze:0x346d78;
        TownClimate::Yard::plank(B,X+.044f,V0,H,U,V0,H-.087f,Width*.222f,.044f,Tone);
        TownClimate::Yard::plank(B,U+.014f,V0,H-.079f,U-.091f,V0,Level,Width*.222f,.051f,Tone);
        if (I%3)
            taper(B,V(U-.021,V0,H-.1),V(U-.121,V0,Level+.013),.012f,Foam);
        B.ball(U-.117f,V0,Level+.014f,.188f,.239f,.037f+.017f*(I%3),Foam,12.f*I);
        B.ball(U-.192f,V0-.119f,Level+.012f,.062f,.105f,.033f,Haze,23.f*I);
    }
}

void rush(Brush& B,float X,float Y,float Scale,int Variant)
{
    const float S=Y<0 ? -1.f:1.f;
    const auto First=B.pieces.size();
    oval(B,V::ZeroVector,.091f,.092f,.128f,Moss);
    for (int I=0;I<7;++I)
    {
        const float A=I*2.39996f+.77f*Variant;
        const float W=.211f*std::cos(A), D=-S*(.113f+.112f*std::sin(A));
        const float Top=.232f+.13f*((I+Variant)%4);
        const V Root(0,0,0), FoldAt(.51*W,.42*D,Top*.85), Tip(W,D,Top);
        const auto Leaf=I%2 ? Olive:Moss;
        const V Spine=FoldAt-Root;
        const auto Axis=Spine.Rotation();
        B.ball(float(FoldAt.X*.5),float(FoldAt.Y*.5),float(FoldAt.Z*.5),
               float(Spine.Size())*1.33f,.068f,.043f,Leaf,float(Axis.Yaw),float(Axis.Pitch));
        const V Last=Tip+(Tip-FoldAt)*.346;
        const FRotator Direction=FRotationMatrix::MakeFromZ(Last-FoldAt).Rotator();
        const V Peak=(Last+FoldAt)*.5;
        B.cone(float(Peak.X),float(Peak.Y),float(Peak.Z),.055f,.04f,float((Last-FoldAt).Size()),
               I%2 ? 0x858b4d:Moss,float(Direction.Yaw),float(Direction.Pitch),float(Direction.Roll));
    }
    for (int I=0;I<2;++I)
    {
        const V Start(I*.082f-.017f,-.014*S,0);
        const V Top(.053-I*.136,-.087*S,.837-.162*I);
        taper(B,Start,Top,.018f,Olive);
        pin(B,Top,(Top-Start).GetSafeNormal(),.057f,.172f,Variant%2 ? Rust:Beam);
        taper(B,Top,V(Top.X,Top.Y,Top.Z+.126),.013f,Ochre);
    }
    turn(B,First,V(X,Y,Level-.024f),FQuat::Identity,Scale);
}

void leaves(Brush& B)
{
    // The upstream gate is raised on a rack that locks with a stout pin.
    B.box(5.515f,0,.813f,.217f,2.349f,1.375f,Fieldstone);
    for (int I=0;I<9;++I)
    {
        const float Y=(I-4)*.259f;
        B.box(5.37f,Y,1.067f,.189f,.249f,.739f,board(I+2));
        if (I%3==0)
            B.ball(5.386f,Y,1.418f,.337f,.356f,.147f,Moss,I*19.f);
    }
    for (float S:{-1.f,1.f})
    {
        B.box(5.182f,.561f*S,1.314f,.167f,.164f,1.163f,Beam);
        B.box(5.182f,.561f*S,1.772f,.192f,.193f,.127f,Iron);
        B.box(4.963f,.46f*S,1.201f,.611f,.087f,.258f,Fir,0,7);
        strut(B,5.21f,.558f*S,.887f,4.72f,.451f*S,1.14f,.063f,Oak);
    }
    B.box(5.189f,0,1.784f,.146f,1.493f,.156f,Beam);
    B.box(5.175f,0,1.34f,.178f,.932f,.611f,Iron);
    B.box(5.031f,.011f,1.945f,.125f,.115f,.907f,Zinc);
    for (int I=0;I<7;++I)
        B.box(5.035f,.088f,1.913f+I*.064f,.137f,.068f,.038f,Iron);
    B.box(5.046f,.011f,2.403f,.197f,.193f,.138f,Brass);
    B.tube(4.982f,.209f,1.886f,.091f,.091f,.491f,Iron,0,90);
    hoop(B,4.78f,.209f,1.886f,.313f,.041f,Rust,14);
    for (int I=0;I<3;++I)
        B.box(4.78f,.209f,1.886f,.059f,.631f,.042f,Rust,0,0,I*60.f);
    B.tube(4.718f,.209f,1.886f,.154f,.154f,.11f,Brass,0,90);
    B.tube(4.72f,.52f,1.886f,.048f,.048f,.161f,Beam,0,90);
    B.box(4.985f,0,1.113f,.654f,.933f,.103f,Beam,0,7);
    B.box(4.985f,0,1.182f,.637f,.842f,.061f,0x346d78,0,7);
    sheet(B,4.693f,0,1.173f,.801f);

    rush(B,2.094f,-1.028f,.74f,0);
    rush(B,4.267f,-1.036f,1.02f,3);
    rush(B,3.831f,1.046f,.79f,2);
    // Fallen alder leaves collect behind the pilings, out of the current.
    for (int I=0;I<16;++I)
    {
        const float X=1.419f+.205f*I;
        const float Y=(I%4 ? 1.f:-1.f)*(.794f+.151f*std::sin(I*4.174f));
        const float A=57.f*I;
        const auto First=B.pieces.size();
        B.ball(0,0,Level+.008f,.138f,.082f,.013f,I%3 ? Ochre:Rust);
        B.box(-.039f,0,Level+.014f,.127f,.006f,.006f,Sap);
        place(B,First,X,Y,A);
    }
}

void ice(Brush& B)
{
    constexpr unsigned White=0xe2edf2, Frost=0xc8d5dd, Blue=0xa9cbd8;
    for (float S:{-1.f,1.f})
    {
        for (int I=0;I<9;++I)
        {
            const float X=1.317f+.491f*I;
            B.ball(X,1.119f*S,.971f,.693f,.398f,.217f+.037f*(I%3),White,2.f*I,-2);
            if (I%2==0)
                B.cone(X,.984f*S,.912f,.064f,.072f,.223f+.037f*(I%3),Blue,0,178);
        }
        // The four cuts angle away from the open water. The sides have
        // the blue-grey edge of a fresh cleave under a windblown crust.
        for (int I=0;I<2;++I)
        {
            const float X=I ? 4.743f:1.739f;
            const float A=S*(I ? -28.f:28.f);
            B.box(X,.857f*S,.813f,.986f,.514f,.126f,Blue,A);
            B.box(X,.857f*S,.893f,.916f,.478f,.056f,Frost,A);
        }
    }
    for (int I=0;I<2;++I)
    {
        const float X=I ? 5.003f:1.523f;
        const float W=I ? 1.147f:.752f;
        B.box(X,0,.82f,W,2.342f,.134f,Blue);
        B.box(X,0,.902f,W-.049f,2.339f,.059f,Frost);
        for (int J=0;J<7;++J)
        {
            const float Y=(J-3)*.307f;
            const float U=X+(I ? -.5f:.5f)*W;
            B.ball(X,Y,.924f,.53f*W,.469f,.066f,White,J*9.f);
            B.box(U,Y,.844f,.079f+.019f*(J%3),.31f,.087f,J%2 ? Blue:Frost,J*5.f-11.f);
        }
        for (int J=0;J<3;++J)
        {
            const float Y=-.831f+.491f*J;
            B.box(X,Y,.936f,.278f,.019f,.011f,Blue,-23.f*J);
            B.box(X+.143f,Y-.046f,.938f,.119f,.013f,.011f,Blue,21.f);
        }
    }
    // A hand auger left screwed into the ice. The flight runs round the
    // same centreline as the crank all the way down to its buried bit.
    constexpr float X=4.86f, Y=-.493f;
    B.tube(X,Y,1.714f,.047f,.047f,1.709f,Iron);
    for (int I=0;I<25;++I)
    {
        const float A=I*37.f;
        B.box(X+.068f*std::cos(A*Radians),Y+.068f*std::sin(A*Radians),.937f+.027f*I,
              .137f,.082f,.019f,I%2 ? Zinc:Tin,A,0,-16);
    }
    for (float H:{1.69f,1.93f})
        B.tube(X,Y,H,.072f,.072f,.108f,Scarlet);
    B.tube(X,Y+.123f,2.541f,.048f,.048f,.292f,Iron,0,0,90);
    B.tube(X,Y+.244f,2.649f,.062f,.062f,.257f,Cork);
    B.tube(X,Y+.244f,2.803f,.097f,.097f,.082f,Brass);
    // Chips and frozen mist broken free from the last cut.
    for (int I=0;I<13;++I)
        B.box(4.538f+.054f*(I%3),.077f+.216f*(I%5),.94f+.032f*(I%4),
              .092f,.103f,.119f,I%2 ? White:Blue,I*46.f,17.f*I,7.f*I);
}


// Shaded desert catchment. Long stitched panels of sailcloth sag between
// high poles, with the shaded end fed through a collared ceramic spout.
void cistern(Brush& B)
{
    constexpr unsigned Clay=0xb46e46, Tile=0x28747f, Linen=0xeab266;
    for (int End=0;End<2;++End)
    {
        const float X=End ? 5.168f:2.017f, H=End ? 2.541f:3.084f;
        B.tube(X,0,H,.11f,.11f,2.643f,Beam,0,0,90);
        for (float S:{-1.f,1.f})
        {
            const float Y=S*1.177f;
            B.tube(X,Y,H*.5f,.143f,.143f,H+.146f,Oak);
            B.tube(X,Y,H+.092f,.194f,.194f,.148f,Iron);
            B.ball(X,Y,H+.201f,.111f,.111f,.167f,Brass);
            B.tube(X,Y,H-.121f,.152f,.152f,.089f,Split);
            strut(B,X,Y,H-.511f,X,.781f*S,H,.073f,Fir);
            if (End) continue;
            for (int I=0;I<9;++I)
            {
                const float U=1.508f+.442f*I;
                B.box(U,Y,.954f,.43f,.325f,.229f,I%2 ? Clay:Ochre);
                B.box(U,.995f*S,.951f,.354f,.061f,.153f,Tile);
                B.box(U,.963f*S,.956f,.072f,.027f,.072f,Bleached,0,45);
                B.box(U,Y,1.081f,.437f,.363f,.044f,Sap);
            }
        }
    }
    constexpr unsigned Colours[]={Rust,Clay,Canvas,Petrol,Linen,Petrol,Canvas,Clay,Rust};
    for (int I=0;I<9;++I)
    {
        const float Y=(I-4)*.252f;
        for (int J=0;J<6;++J)
        {
            const float U=J/6.f, D=(J+1)/6.f;
            const float Sag=.237f+.014f*(I%3);
            const float Z=3.142f-.543f*U-Sag*std::sin(3.141593f*U);
            const float H=3.142f-.543f*D-Sag*std::sin(3.141593f*D);
            TownClimate::Yard::plank(B,2.017f+3.151f*U,Y,Z,2.017f+3.151f*D,Y,H,
                                    .254f,.039f,Colours[I]);
        }
        const float Drop=.141f+(I%2 ? .079f:0.f);
        B.box(1.973f,Y,3.138f-.5f*Drop,.046f,.249f,Drop,Colours[I],0,-8);
        B.box(1.932f,Y,3.163f-Drop,.018f,.244f,.037f,Bleached,0,-8);
        B.ball(1.963f,Y,3.143f-Drop,.035f,.242f,.116f,Colours[I]);
    }
    B.box(5.47f,0,1.001f,.357f,2.494f,1.684f,Clay);
    B.box(5.441f,0,1.834f,.456f,2.574f,.163f,Sap);
    for (int I=0;I<7;++I)
    {
        const float Y=(I-3)*.347f;
        B.box(5.29f,Y,1.67f,.082f,.328f,.183f,Petrol);
        B.box(5.241f,Y,1.677f,.036f,.096f,.096f,Canvas,0,0,45);
    }
    for (float S:{-1.f,1.f})
    {
        B.box(5.139f,.842f*S,1.037f,.49f,.51f,.146f,Tile);
        TownClimate::Yard::jug(B,5.081f,.839f*S,1.11f,S>0 ? .79f:.619f,S>0 ? Rust:Ochre);
    }
    B.tube(5.091f,0,1.279f,.387f,.387f,.626f,Rust,0,90);
    for (float X:{4.796f,4.922f,5.241f})
        B.tube(X,0,1.279f,.454f,.454f,.072f,Brass,0,90);
    B.tube(4.753f,0,1.279f,.339f,.339f,.032f,Char,0,90);
    sheet(B,4.725f,0,1.229f,.283f);
}

// In the tidal inlet the slack net is pinned between two pilings.
// A line of corks follows the belly of the upper rope. The submerged
// lower mesh disappears behind the surface rather than ending in midair.
void inlet(Brush& B)
{
    constexpr unsigned Shell=0xf8dd9f;
    for (float S:{-1.f,1.f})
    {
        const float H=1.898f+S*.142f;
        B.tube(5.191f,S*1.108f,H*.5f,.213f,.211f,H,Greywood);
        B.tube(5.191f,S*1.108f,H,.237f,.237f,.099f,Beam);
        for (int I=0;I<3;++I)
            B.tube(5.191f,S*1.108f,H-.143f-.043f*I,.24f,.24f,.038f,Sap);
        strut(B,5.19f,S*1.108f,H-.46f,4.673f,S*1.108f,.873f,.093f,Beam);
        // Bleached shells wedged in the seams between the plank ends.
        for (int I=0;I<6;++I)
        {
            const float X=1.209f+.437f*(I+1);
            const float Hinge=.993f+.041f*std::sin(3.65f*(I+1)+S);
            const float Y=S*(1.154f+.042f*std::cos(7.679f*I));
            for (int J=0;J<3;++J)
            {
                const float A=-37.f+J*42.f;
                B.ball(X+.036f*J,Y,Hinge,.106f,.063f,.05f,I%3 ? Shell:Canvas,A,-12);
            }
        }
    }
    auto knot=[](int I,int Row)
    {
        const double U=(I+.5*(Row&1))/12.;
        const double Sag=FMath::Sin(U*UE_PI);
        return V(5.191-.167*Sag-.037*Row,2.216*(U-.5),
                 1.435+.284*U-.259*Sag-.151*Row);
    };
    for (int I=0;I<12;++I)
    {
        const auto A=knot(I,0), D=knot(I+1,0);
        taper(B,A,D,.031f,Sap,.011f);
        if ((I%2)==0)
        {
            const V Mid=(A+D)*.5, Axis=(D-A).GetSafeNormal();
            pin(B,Mid,Axis,.121f,.155f,I%4 ? Cork:Scarlet);
            pin(B,Mid,Axis,.125f,.048f,Bleached);
        }
        for (int J=0;J<6;++J)
        {
            const V Left=knot(I,J+(J&1));
            const V Right=knot(I+1,J+(J&1));
            const V Centre=knot(I,J+1-(J&1));
            taper(B,Left,Centre,.011f,Canvas,.006f);
            taper(B,Right,Centre,.011f,Greywood,.006f);
        }
    }
    // A glass float secured by twine waits for a split cork on the seine.
    B.ball(4.395f,1.116f,1.167f,.391f,.391f,.392f,0x28747f);
    for (int I=0;I<7;++I)
    {
        const float A=I*51.429f*Radians;
        const V Neck(4.395,1.116,1.369), Foot(4.395,1.116,.96);
        const V Mid(4.395+.211*std::sin(A),1.116+.211*std::cos(A),1.167);
        const V Top=Mid*.743+Neck*.257+V(0,0,.088);
        const V Bottom=Mid*.743+Foot*.257-V(0,0,.088);
        taper(B,Foot,Bottom,.018f,Sap);
        taper(B,Bottom,Mid,.018f,Sap);
        taper(B,Mid,Top,.018f,Sap);
        taper(B,Top,Neck,.018f,Sap);
    }
    B.tube(4.395f,1.116f,1.366f,.137f,.137f,.119f,Petrol);
    B.tube(4.395f,1.116f,1.42f,.158f,.158f,.038f,Oak);
}
} // namespace Reach

void station(Brush& Village,unsigned Seed)
{
    if (!Seed) return;
    const auto First=Village.pieces.size();
    const auto Climate=Regions::biome(Seed);
    Reach::headrace(Village,Climate);
    Reach::wharf(Village,Climate);
    switch (Climate)
    {
        case Regions::Autumn: Reach::leaves(Village); break;
        case Regions::Boreal: Reach::ice(Village); break;
        case Regions::Desert: Reach::cistern(Village); break;
        case Regions::Island: Reach::inlet(Village); break;
        default: break;
    }
    Reach::fit(Village,First);
}

void rig(Brush& Moving,unsigned Seed,float Clock,bool Active,float Dip,float Progress,bool Reel)
{
    const auto First=Moving.pieces.size();
    const auto Cast=Reach::current(Seed,Clock,Active,Dip,Progress,Reel);
    const auto Eye=Reach::cane(Moving,Cast);
    Reach::floatLine(Moving,Cast,Eye);
    Reach::fit(Moving,First);
}


// Leave the centre of the approach and the seven spike tips unobstructed.
// A short, red-bound arm hooks over the town side of the reinforced rail.
void bait(Brush& Bundle,int Lane)
{
    if (Lane<0 || Lane>=3) return;
    using namespace Reach;
    auto& B=Bundle;
    const auto First=B.pieces.size();
    const float Side=Lane==0 ? -1.f:1.f;
    const float Offset=Lane==1 ? .695f:1.395f;
    B.box(-.068f,0,.967f,.096f,.108f,.445f,Beam);
    B.box(-.143f,0,.833f,.306f,.143f,.064f,Iron);
    B.box(-.342f,0,1.127f,.622f,.083f,.081f,Oak);
    strut(B,-.087f,0,.894f,-.452f,0,1.101f,.067f,Beam);
    B.box(-.573f,0,1.109f,.084f,.767f,.083f,Fir);
    B.box(-.064f,0,1.168f,.138f,.139f,.062f,Brass);
    for (float S:{-1.f,1.f})
    {
        B.box(-.573f,.329f*S,1.108f,.11f,.077f,.103f,Scarlet);
        B.tube(-.573f,.159f*S,1.036f,.018f,.018f,.204f,Sap);
        B.ball(-.573f,.159f*S,.967f,.064f,.064f,.053f,Brass);
        const float Size=S>0 ? 1.11f:.944f;
        trout(B,V(-.574f,.159f*S,.963f-.24f*Size),FRotator(83,81+S*14,5*S),Size,S*13,true);
    }
    place(B,First,0,Side*Offset,0);
}
}
