#include "WatchMagicArt.h"
#include "SalvageRifle.h"
#include "SpellPractice.h"

namespace Watch::MagicArt
{
namespace SleeveArt
{
constexpr unsigned Clasp=0xc68b4b, Bronze=0x824d30, Inset=0x203543;
constexpr unsigned Azure=0x316966, Enamel=0x112433;
constexpr float Proximal[]={4.06f,4.33f,3.87f,3.12f};
constexpr float Distal[]={4.23f,4.53f,4.14f,3.32f};

struct FGesture
{
    float Tilt, Cant, Fan, ThumbAngle, Curl[4];
};
constexpr FGesture Signs[]={
    {-14, 15,  .81f, 49, {.24f,.32f,.42f,.53f}},
    {-35, 18,   .5f, 28, {.26f,.88f,.96f,.93f}},
    {-49,  5,   .3f, 27, {.00f,.82f,.91f,.94f}},
    {-32, -6,  .76f, 38, {.04f,.11f,.94f,.96f}},
    { -6,  4, 1.25f, 56, {.03f,.01f,.04f,.08f}},
    {-31, 14, 1.12f, 47, {.31f,.22f,.26f,.43f}},
    {-24, -9,  .76f, 28, {.09f,.06f,.12f,.87f}},
    {-18, 16, 1.05f, 49, {.09f,.32f,.68f,.21f}},
    {-13, -8,  .92f, 43, {.19f,.22f,.31f,.36f}},
    {-18, 12, 1.16f, 58, {.12f,.19f,.12f,.21f}}
};
static_assert(sizeof(Signs)/sizeof(Signs[0])>=Resonance::SpellCount);

inline float ease(float Low,float High,float T)
{
    const float U=FMath::Clamp((T-Low)/(High-Low),0.f,1.f);
    return U*U*(3.f-2.f*U);
}

// Casting uses the same cut of hide as the keeper's shooting hand.
// The pen works in millimetres relative to the repeater bore. Subtract
// that offset once at each local joint. The camera sees the -X side.
namespace Leather=SalvageRifle::Leather;
const FVector Pin(0,-160,140), Back(-1,0,0);

void phalanx(Brush& B,double Length,double Width,bool bTip,unsigned Hide)
{
    Leather::Pen G{B};
    // The distal glove curls a few millimetres round the pad. The other
    // end must stay exactly over the articulated knuckle while it flexes.
    const FVector End=Pin+FVector(bTip ? 2.6:0.,0,Length*10.);
    const auto Shell=Leather::digit(G,Pin,End,Back,Width,Width*(bTip ? .99:1.08),Hide,bTip);
    if (bTip) Leather::tipSeam(G,Shell);
    else
    {
        Shell.thread(G,-.29,-.21,-.277,.138,1.48f,Leather::Welt);
        Shell.thread(G,.27,-.134,.26,.189,1.31f,Leather::Polish);
        Shell.thread(G,-.176,.154,.006,.191,1.05f,Leather::Oil);
        Shell.thread(G,.006,.191,.179,.174,1.05f,Leather::Oil);
    }
}

// Dimensions in cm in the palm frame. Set three brass ferrules into
// the curve at the heel of the plate, where the thumb cannot cover them.
struct FStud { double X,Y; };
constexpr FStud Studs[]={{-1.12,3.31},{0.,3.07},{1.12,3.31}};
static_assert(UE_ARRAY_COUNT(Studs)==SpellPractice::Needed);

void seal(Brush& B)
{
    // Two interrupted tracks cross beneath the dark central enamel.
    B.tube(-.022f,0,.054f,.055f,.068f,.010f,Leather::Oil,0,90);
    B.tube(-.026f,0,.054f,.047f,.060f,.005f,Bronze,0,90);
    B.tube(-.028f,0,.054f,.041f,.055f,.003f,Inset,0,90);
    for (float Side : {-1.f,1.f})
    {
        for (int J=0; J<12; ++J)
        {
            const float A=UE_PI*(J/6.f);
            if (Side*FMath::Cos(A)<-.58f) continue;
            B.box(-.030f-.0005f*Side,.0085f*Side+.0128f*FMath::Cos(A),.054f-.0128f*FMath::Sin(A),
                  .0019f,.0019f,.00752f,Side<0 ? Clasp : Azure,0,0,30.f*J);
        }
        B.tube(-.029f,.023f*Side,.054f,.004f,.004f,.004f,Clasp,0,90);
        B.box(-.030f,0,.054f+.014f*Side,.002f,.003f,.0051f,Bronze);
    }
    B.tube(-.0309f,0,.054f,.026f,.026f,.0032f,Bronze,0,90);
    B.tube(-.0323f,0,.054f,.0238f,.0238f,.0023f,Enamel,0,90);
    for(const auto& Socket:Studs)
    {
        const float Y=float(.01*Socket.X),Z=float(.01*Socket.Y);
        B.tube(-.0279f,Y,Z,.0076f,.0076f,.0048f,Bronze,0,90);
        B.tube(-.0305f,Y,Z,.0068f,.0068f,.0017f,Clasp,0,90);
        B.tube(-.0314f,Y,Z,.0048f,.0048f,.0012f,Enamel,0,90);
    }
}
} // namespace SleeveArt

void hand(Brush (&Parts)[JointCount])
{
    using namespace SleeveArt;
    for (Brush& Part : Parts) Part.pieces.clear();
    SalvageRifle::sleeve(Parts[Forearm]);
    Brush& B=Parts[Palm];
    Leather::Pen G{B};
    const auto Skin=Leather::form(G,Sculpt::GlovePalm,Pin+FVector(0,0,-14),Pin+FVector(0,0,99),
                                  Back,48,96,Leather::Chestnut);
    const auto Saddle=Leather::form(G,Sculpt::ThumbWeb,Pin+FVector(9,19,7),Pin+FVector(12,36,58),
                                    FVector(.7,.7,0),36,40,Leather::Saddlery);
    Saddle.thread(G,-.21,-.23,-.23,.094,1.71f,Leather::Oil);
    Saddle.thread(G,-.23,.094,-.121,.263,1.68f,Leather::Oil);
    for (double Side : {-1.,1.})
    {
        for (int I=0; I<8; ++I)
        {
            const double U=-.153+.064*I, Y=Side*(.235+.239*(U+.153));
            Skin.thread(G,Y,U,Y+Side*.0153,U+.064,2.22f,Leather::Welt);
            Skin.thread(G,Y+Side*.032,U,Y+Side*.041,U+.037,1.32f,Leather::Thread);
        }
        Skin.tack(G,.323*Side,.318,4.1f,Bronze);
    }
    seal(B);
    phalanx(Parts[Thumb],4.4,23.6,false,Leather::Chestnut);
    phalanx(Parts[ThumbTip],3.4,22.3,true,Leather::Saddlery);
    constexpr double Widths[]={20.3,20.9,19.9,17.9};
    for (int I=0; I<4; ++I)
    {
        phalanx(Parts[Pointer+I],Proximal[I],Widths[I],false,Leather::Chestnut);
        phalanx(Parts[PointerTip+I],Distal[I],Widths[I]-1.45,true,Leather::Saddlery);
    }
}

// Milliseconds from the first knuckle to open, then the extra travel
// of each fingertip as the spell leaves. The wrist remains the launch
// transform, so even a late fingertip can never steer a projectile.
struct FRelease
{
    float OpenMs[4], Spread[4], Lift[4], Thumb;
};
constexpr FRelease Releases[]={
    {{15,10, 4, 0}, {1.1f,.4f,-.4f,-1.1f}, {2,4,4,2},  4}, // lift the edge of the shelter
    {{ 0, 5,11,16}, {2,0,-.4f,-1},          {8,1,0,0}, -8}, // flick a coal off the thumb
    {{ 0,12,14,17}, {0,0,0,0},              {4,0,0,0}, -3}, // lock the leading finger straight
    {{10, 0,15,18}, {5,-3,0,0},             {3,6,0,0},  2}, // fork the signal
    {{18,12, 5, 0}, {0,0,0,0},              {0,0,0,0},  7}  // catch the returning thread
};
static_assert(UE_ARRAY_COUNT(Releases)==Resonance::Schools);

inline float extension(float T,float Lag,int School)
{
    using SleeveArt::ease;
    const float Open=ease(.044f+Lag,.118f+Lag,T);
    if (School==4)
    {
        // A loose hand to send the line, then catch it little finger
        // first and pull inward as the same thread returns.
        return Open*(1.f-ease(.223f+Lag*3.f,.382f+Lag*2.f,T));
    }
    const float Settle=School==2 ? .039f:0.f;
    return Open*(1.f-ease(.316f+Settle-Lag,.56f-Lag,T));
}

FVector pose(FTransform (&Bones)[JointCount],int Id,float Age)
{
    using namespace SleeveArt;
    const auto& Sign=Signs[Resonance::validSpell(Id) ? Id : 0];
    const int School=Resonance::spell(Id).element;
    const FRelease& Release=Releases[School];
    const float T=FMath::Clamp(Age,0.f,HandTime);
    const float Rise=ease(.008f,.131f,T)*(1.f-ease(.402f,HandTime,T));
    const float Reach=ease(.07f,.162f,T)*(1.f-ease(.187f,.392f,T));
    const float Arc=FMath::Sin(UE_PI*Rise);
    const float Flick=FMath::Sin(UE_PI*Reach);
    const FVector Wrist(32.+12.*Rise+7.5*Reach,-18.+2.4*Rise-3.1*Arc,-42.+31.*Rise+2.8*Reach);
    Bones[Palm]=FTransform(FRotator(-58+(58+Sign.Tilt)*Rise+6*Flick,
                                   -14+10*Rise,28+(Sign.Cant-28)*Rise+9*Arc),Wrist);
    const FVector Arm=FVector(14,-29,-44)-Wrist;
    // Aim a fixed-length sleeve down past the lower edge of the frame.
    // Nonuniform scaling here would stretch the rotated cuff across its
    // width, disconnect its clasp and pull it away from the coat.
    Bones[Forearm]=FTransform(FQuat::FindBetweenNormals(FVector(-1,0,0),Arm.GetSafeNormal()),Wrist);
    const float ThumbOpen=extension(T,.006f,School);
    const float Beat=ease(.095f,.15f,T)*(1.f-ease(.157f,.243f,T));
    Bones[Thumb]=FTransform(FRotator(-42+19*ThumbOpen,0,16+ThumbOpen*(Sign.ThumbAngle-16)+Beat*Release.Thumb),
                            FVector(.4,3.15,3.3))*Bones[Palm];
    Bones[ThumbTip]=FTransform(FRotator(-48+32*extension(T,.018f,School),0,-15),
                               FVector(0,0,4.4))*Bones[Thumb];
    for (int I=0; I<4; ++I)
    {
        const float Lag=Release.OpenMs[I]*.001f;
        const float Open=extension(T,Lag,School), Tip=extension(T,Lag+.011f,School);
        const float Curl=FMath::Lerp(.80f+.027f*I,Sign.Curl[I],Open);
        const float EndCurl=FMath::Lerp(.78f+.037f*I,Sign.Curl[I],Tip);
        const float Fan=(1.36f-I)*10.f*Open*Sign.Fan+Beat*Release.Spread[I];
        const float Lift=Release.Lift[I]*Beat;
        Bones[Pointer+I]=FTransform(FRotator(-7-62*Curl+Lift,0,Fan),FVector(0,3.24-2.16*I,I==3?8.3:8.95))
                           *Bones[Palm];
        Bones[PointerTip+I]=FTransform(FRotator(-11-70*EndCurl+.74f*Lift,0,Fan*.24f),FVector(0,0,Proximal[I]))
                              *Bones[Pointer+I];
    }
    return Bones[Palm].TransformPosition(FVector(4.8,0,10.2));
}

namespace Light
{
// The first five material slots match the spell elements. All
// transient lines share the same unit cube, including the lightning.
enum Hue { Sun, Flame, Ice, Charge, Blood, Cream, Green, IceSpike, Coal, Ember, Star, Ruby };
static_assert(Ruby+1==SwatchCount);
using SleeveArt::ease;
constexpr float Tau=6.28318531f;

struct FBasis
{
    FVector Along, U, V;
    explicit FBasis(FVector Line)
    {
        Along=Line.GetSafeNormal();
        if (Along.IsNearlyZero()) Along=FVector::ForwardVector;
        const FVector Pole=FMath::Abs(Along.Z)>.96 ? FVector::RightVector : FVector::UpVector;
        U=FVector::CrossProduct(Pole,Along).GetSafeNormal();
        V=FVector::CrossProduct(Along,U);
    }
    FVector radial(float Angle) const
    {
        return U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
    }
};

inline FVector flat(float A)
{
    return FVector(FMath::Cos(A),FMath::Sin(A),0);
}

inline void line(FEmit Emit,int Tint,FVector A,FVector B,float Width)
{
    const FVector D=B-A;
    const double L=D.Size();
    if (Width<.012f || L<.04) return;
    Emit(Tint,FTransform(D.Rotation(),(A+B)*.5,FVector(L,Width,Width)*.01));
}

inline void shard(FEmit Emit,int Tint,FVector A,FVector B,float Width)
{
    const FVector D=B-A;
    const double L=D.Size();
    if (Width<.012f || L<.04) return;
    Emit(Tint,FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D/L),(A+B)*.5,
                         FVector(Width,Width,L)*.01));
}

inline void bead(FEmit Emit,int Tint,FVector At,float D)
{
    if (D>.012f) Emit(Tint,FTransform(FQuat::Identity,At,FVector(.01*D)));
}

// A compact flash in front of the casting hand. Lamplight opens into a
// sun, heat spirals, frost grows spokes and thunder cuts a forked line.
void sign(FEmit Emit,int Id,float Age,FVector Origin,const FBasis& Basis)
{
    const float Pulse=ease(.045f,.109f,Age)*(1-ease(.155f,.307f,Age));
    if (Pulse<.01f) return;
    const int Element=Resonance::spell(Id).element;
    const bool bGreater=(Id>=4 && Id<=7) || Id==9;
    const float A=Age*4.7f;
    const float Radius=(bGreater?7.4f:5.8f)*Pulse;
    const FVector At=Origin+Basis.Along*(4.+18.*Age);
    const int Sides=bGreater ? 8 : 6;
    for (int I=0; I<Sides; ++I)
    {
        const float Step=Tau/Sides;
        const FVector U=Basis.radial(A+I*Step);
        const FVector V=Basis.radial(A+(I+.78f)*Step);
        line(Emit,Element,At+U*Radius,At+V*Radius,.22f*Pulse);
        if (Element==Ice || Element==Sun)
            line(Emit,I%2 ? Element : Cream,At+U*(Radius*.57f),At+U*(Radius*1.21f),.26f*Pulse);
        else if (Element==Flame)
            line(Emit,I%2 ? Flame : Sun,At+U*(Radius*.33f),At+V*(Radius*.85f),.32f*Pulse);
        else bead(Emit,Element==Blood ? Ruby : Star,At+U*(Radius*1.18f),.63f*Pulse);
    }
    if (Element==Charge)
    {
        const FVector U=Basis.U*Radius, V=Basis.V*Radius;
        line(Emit,Cream,At+V*.79,At-U*.34,.41f*Pulse);
        line(Emit,Cream,At-U*.34,At+U*.34,.41f*Pulse);
        line(Emit,Cream,At+U*.34,At-V*.79,.41f*Pulse);
    }
    else bead(Emit,Element==Ice ? Star : Element==Blood ? Ruby : Ember,
              At,(bGreater?2.1f:1.5f)*Pulse);
}

// Keep the electrical path tied to both contacts. Fine, slowly moving
// kinks sit on a broad bow. A thin root at the wrist leaves the aim clear.
void discharge(FEmit Emit,FVector A,FVector B,float Time,float Width,bool bFork)
{
    const FVector D=B-A;
    const float L=float(D.Size());
    if(L<1 || Width<.02f) return;
    const FBasis Basis(D);
    const float Height=FMath::Min(L*.034f,31.f);
    const int N=FMath::Clamp(int(L/98.f)+9,9,22);
    FVector Last=A;
    for(int I=1;I<=N;++I)
    {
        const float U=(I==N ? 1.f:(I+.27f*FMath::Sin(I*1.93f))/N);
        const float Phase=Time*21.f+2.47f*I;
        const float Angle=2.41f*I+.51f*FMath::Sin(Phase);
        // A short straight root at the close hand keeps the first kink
        // from projecting into a screen-sized triangle.
        const float Arc=FMath::Sin(U*UE_PI)*Height*(.32f+.68f*ease(.04f,.53f,U));
        const FVector Bend=Basis.radial(2.36f+U*6.1f+Time*3.f)*.57+
                           Basis.radial(Angle)*(.34+.27*(I%3));
        const FVector Point=I==N ? B:A+D*U+Bend*Arc;
        const float Gauge=Width*(.25f+.69f*ease(0,.68f,U))*(1.f-.18f*(I%3));
        line(Emit,I%4==0 ? Cream:Charge,Last,Point,Gauge);
        if(I%3==1 && I!=N) bead(Emit,Star,Point,Gauge*1.41f);
        if((bFork && I==N/3) || I==N-2)
        {
            const FVector Spur=Point+D*(.44/N)+Basis.radial(Angle+.86f)*(.92*Arc);
            const FVector Tip=Spur+D*(.66/N)+Basis.radial(Angle-.47f)*(.66*Arc);
            line(Emit,Charge,Point,Spur,Gauge*.6f);
            line(Emit,Cream,Spur,Tip,Gauge*.36f);
            if(bFork) line(Emit,Charge,Spur,Spur+Basis.radial(Angle+1.89f)*(.68*Arc),Gauge*.35f);
        }
        Last=Point;
    }
}

void flight(FEmit Emit,int Id,float Age,FVector A,FVector B,const FBasis& Basis)
{
    const int Element=Resonance::spell(Id).element;
    const bool bGreater=Id>=4;
    if (Age<.105f || Age>.323f) return;
    if (Element==Charge)
    {
        const float Pulse=ease(.105f,.126f,Age)*(1-ease(.203f,.323f,Age));
        discharge(Emit,A,B,Age,(bGreater ? 2.13f : 1.47f)*Pulse,bGreater);
        return;
    }
    const float T=FMath::Clamp((Age-.105f)/.089f,0.f,1.f);
    const float Tail=FMath::Clamp((Age-.125f)/.126f,0.f,1.f);
    if (T<=Tail) return;
    const float Pulse=1-ease(.194f,.251f,Age);
    const FVector D=B-A;
    const FVector Leading=A+D*T;
    const float Width=Pulse*(bGreater ? 1.84f : 1.19f);
    line(Emit,Element,A+D*Tail,Leading,Width);
    bead(Emit,Element==Ice?Star:Ember,Leading,Width*2.08f);
    const int N=bGreater ? 9 : 4;
    const float Radius=FMath::Min(1.f,float(D.Size())/170.f)*(bGreater ? 14.f : 5.f);
    for (int I=0; I<N; ++I)
    {
        const float U=Tail+(T-Tail)*(I+.42f)/N;
        const FVector At=A+D*U+Basis.radial(I*2.36f+Age*18.f)*(Radius*FMath::Sin(U*UE_PI));
        const FVector Axis=Basis.Along*(Width*(3.f+1.7f*(I%3)));
        if (Element==Ice)
            shard(Emit,IceSpike,At-Axis,At,Width*1.41f);
        else
            shard(Emit,Coal,At,At-Axis,Width*1.22f);
    }
}

// The incident ray sets the plane of the fragments. Depth runs back
// toward the caster so the first glints do not vanish inside a coat.
// Use the same world-space stroke for observers on the other side.
struct FImpact
{
    const FVector& At;
    const FBasis Frame;
    float Size,Phase;
    FVector place(double Across,double Up,double Depth) const
    {
        return At+(Frame.U*Across+Frame.V*Up-Frame.Along*Depth)*Size;
    }
};

void fireFan(FEmit Emit,const FImpact& Hit,float T,int N)
{
    // A few hot flecks fall almost at once. The lighter tips ride the
    // updraft, trailing a thin stroke of cooling orange behind them.
    for(int I=0;I<N;++I)
    {
        const float Seed=Hit.Phase+I*2.43f;
        const float Time=(T-.021f*(I%4))*(1.f+.082f*(I%3));
        if(Time<0 || Time>=1) continue;
        const float Width=(1.f-ease(.29f,1.f,Time))*Hit.Size;
        const double Side=I%2 ? 1.:-1.;
        const double Rise=I%4==3 ? 26.:112.+34.*FMath::Sin(Seed);
        const double Drift=47.+21.*FMath::Cos(Seed);
        const auto Trace=[&](double U)
        {
            const double Curl=U*FMath::Sin(Seed+U*8.);
            return Hit.place(Side*(5.+Drift*U+10.*Curl),U*(Rise-86.*U)+5.*Curl,
                             2.5+U*(13.+4.*(I%3)));
        };
        const FVector Tip=Trace(Time);
        const FVector Bend=Trace(FMath::Max(.0,Time-.062));
        const FVector Tail=Trace(FMath::Max(.0,Time-.121));
        line(Emit,Flame,Tail,Bend,Width*.86f);
        shard(Emit,Coal,Tip,Bend,Width*(I%2?2.3f:1.78f));
        bead(Emit,I%3==0 ? Star:Ember,Tip,Width*(I%3==0 ? 1.3f:2.12f));
    }
}

void rime(FEmit Emit,const FImpact& Hit,float T,int N)
{
    for(int I=0;I<N;++I)
    {
        const float A=I*2.39996f+Hit.Phase;
        const FVector Ray=Hit.Frame.radial(A);
        const float Travel=T*(1.f+.108f*(I%3));
        if(Travel>=1.f) continue;
        const float Fade=1.f-ease(.32f,.99f,Travel);
        const float Distance=7.f+Travel*(46.f+18.f*FMath::Cos(1.65f*I+Hit.Phase));
        const float Width=Hit.Size*Fade*(I%2?3.17f:2.26f);
        const FVector Centre=Hit.place(0,Travel*(18.-65.*Travel),4.+Travel*(12.+I))+
                             Ray*(Distance*Hit.Size);
        // Two unequal points meet at a broad cutting edge. The tiny
        // reflective face turns with the shard rather than the camera.
        const float Spin=Travel*(I%2?5.4f:-3.8f);
        const FVector Axis=Hit.Frame.radial(A+Spin)*.90+Hit.Frame.Along*(.40*FMath::Cos(Spin));
        const FVector Bright=Centre+Axis*(Width*2.14);
        const FVector Dark=Centre-Axis*(Width*1.16);
        shard(Emit,IceSpike,Centre,Bright,Width);
        shard(Emit,IceSpike,Centre,Dark,Width);
        const FVector Edge=Centre+Hit.Frame.radial(A+Spin+1.57f)*(.48*Width);
        line(Emit,Ice,Bright,Edge,.29f*Width);
    }
}

void arcs(FEmit Emit,const FImpact& Hit,float T,int N)
{
    // The forks spread sideways along a broken path. After the first
    // snap only the little leading ends remain, clearing the centre.
    const float Lead=ease(0,.35f,T);
    for(int I=0;I<N;++I)
    {
        const float A=Hit.Phase+I*2.39996f;
        const auto Ray=Hit.Frame.radial(A);
        const auto Lateral=Hit.Frame.radial(A+1.5708f);
        const float Reach=(22.f+5.f*(I%5))*(.38f+.62f*Lead);
        const float W=Hit.Size*(1.f-ease(.18f,.71f+.07f*(I%5),T));
        const float Jitter=FMath::Sin(I*4.3f+T*9.f);
        const FVector Root=Hit.place(0,0,5.)+Ray*(Hit.Size*(2.+13.*T));
        const FVector Tip=Root+Ray*(Hit.Size*Reach);
        const FVector JointA=Root+(Tip-Root)*.46+Lateral*(Hit.Size*(5.+1.7*Jitter));
        const FVector JointB=Root+(Tip-Root)*.58-Lateral*(Hit.Size*(2.+1.2*Jitter));
        line(Emit,Charge,Root,JointA,W*.82f*(1.f-ease(.19f,.55f,T)));
        line(Emit,Cream,JointA,JointB,W*.91f);
        line(Emit,Charge,JointB,Tip,W*1.33f);
        if(I%2==1) line(Emit,Charge,JointA,Tip+Lateral*(Hit.Size*11.),W*.65f);
        else bead(Emit,Star,Tip,W*1.72f);
    }
}

void combine(FEmit Emit,const FImpact& Hit,float T,int Combo)
{
    const float Fade=1.f-ease(.35f,1.f,T);
    const float W=Hit.Size*Fade;
    const float Open=ease(0.f,.24f,T);
    const double Spread=7.+14.*Open+9.*T;
    for(double Side:{-1.,1.})
    {
        const float A=Hit.Phase+float(Side)*.91f;
        // Each effect travels in the direction of the transition:
        // vent upward, crack sideways, flare outward or earth downward.
        switch(Combo)
        {
        case Resonance::Steam:
        {
            // Two ribbon-thin curls of condensation with an open space
            // between them. The hot metal is still visible through it.
            FVector Last=Hit.place(Side*Spread,3.+49.*T,5.);
            for(int I=1;I<=8;++I)
            {
                const float U=I*.125f;
                const float Angle=A+U*9.f-6.f*T;
                const double Coil=(6.+U*6.)*Open*FMath::Sin(U*2.1f);
                const FVector Next=Hit.place(Side*(Spread+Coil*FMath::Sin(Angle)+5.*U),
                    3.+49.*T+U*(4.+35.*Open),6.+Coil*FMath::Cos(Angle));
                line(Emit,I<4 ? Green:Cream,Last,Next,W*Open*(1.65f-U));
                Last=Next;
            }
            bead(Emit,Star,Last,W*1.95f*Open);
            break;
        }
        case Resonance::Fracture:
        {
            // An incandescent split opens across the grain. Cold points
            // tear free of the hot seam while the two sides pull apart.
            FVector Last=Hit.place(Side*Spread*.46,-7.*Side*Open,4.);
            for(int I=1;I<=4;++I)
            {
                const double Kink=I%2 ? 4.:-4.;
                const FVector Next=Hit.place(Side*(Spread*.46+I*(2.+12.*Open)),
                    Side*(Kink+I*5.-7.)*Open-26.*T*T,4.+I);
                line(Emit,I%2?Sun:Flame,Last,Next,W*Open*1.34f);
                if(I%2==1)
                {
                    const FVector End=Next+Hit.Frame.V*((Side*16.+3.)*W*Open);
                    shard(Emit,IceSpike,Next,End,W*Open*3.48f);
                    bead(Emit,Ember,Next,W*Open*3.33f);
                }
                Last=Next;
            }
            break;
        }
        case Resonance::Flashover:
        {
            // Hot orange and violet follow the same crooked rising path.
            // Two sparks detach at the turns and fall away from the fork.
            FVector Last=Hit.place(Side*Spread,-3.+31.*T,4.);
            for(int I=1;I<=4;++I)
            {
                const double Kink=I%2 ? 9.:-3.;
                const FVector Next=Hit.place(Side*(Spread+(Kink+I*3.)*Open),
                    -3.+31.*T+I*(2.+12.*Open),6.+5.*FMath::Sin(A+I));
                line(Emit,I==2 ? Charge:Flame,Last,Next,W*Open*(2.25f-.29f*I));
                if(I%2==1)
                {
                    const FVector Spark=Next+Hit.Frame.U*(Side*38.*Hit.Size*T)-
                                        Hit.Frame.V*(Hit.Size*47.*T*T);
                    shard(Emit,Coal,Spark,Next,2.54f*W);
                    bead(Emit,Ember,Spark,3.7f*W);
                }
                Last=Next;
            }
            break;
        }
        case Resonance::Conduction:
        {
            // Charge runs down a broken ladder of ice, with short
            // violet jump gaps connecting the cold facets.
            FVector Last=Hit.place(Side*Spread,3.-26.*T,5.);
            for(int I=0;I<3;++I)
            {
                const double Z=2.-26.*T-(I+1)*18.*Open;
                const double Y=Side*(Spread+(I%2 ? 3.:14.)*Open);
                const FVector Tip=Hit.place(Y,Z,9.+I);
                const FVector Bend=Hit.place(Y-Side*11.*Open,Z+8.*Open,7.);
                line(Emit,Charge,Last,Bend,W*Open*1.38f);
                line(Emit,Ice,Bend,Tip,W*Open*1.62f);
                shard(Emit,IceSpike,Tip,Tip+Hit.Frame.U*(Side*W*13.*Open),W*Open*4.7f);
                Last=Tip;
            }
            break;
        }
        default: break;
        }
    }
}

void burst(FEmit Emit,int Element,float T,FVector At,FVector Travel,bool bGreater,bool bBullet,
           int Combo=Resonance::None,int Seed=0)
{
    if(T<0 || T>=1 || Element<Flame || Element>Charge) return;
    const float Reach=FMath::Clamp(float(Travel.Size()/430.),.16f,1.f);
    const float Size=(bBullet?.55f:bGreater?1.21f:1.f)*Reach;
    const float Phase=(Seed%101)*1.133f+Element*.79f;
    const FImpact Hit{At,FBasis(Travel),Size,Phase};
    const int N=bBullet?4:bGreater?10:8;
    const float Glint=Size*4.1f*(1.f-ease(.01f,.18f,T));
    bead(Emit,Element==Flame ? Ember:Star,At,Glint);
    if(Element==Flame) fireFan(Emit,Hit,T,N);
    else if(Element==Ice) rime(Emit,Hit,T,N);
    else arcs(Emit,Hit,T,bBullet?4:bGreater?7:5);
    if(const int Confirmed=reaction(Element,Combo)) combine(Emit,Hit,T,Confirmed);
}

// A greater cast sends a second wave along the ground. Broken tongues
// reach the actual splash radius in succession and leave the legs visible.
void bloom(FEmit Emit,FVector At,float Age,bool bFrost,int Seed)
{
    constexpr float Start=contactDelay(Ice);
    if(Age<Start || Age>=SpellTime) return;
    const float T=(Age-Start)/(SpellTime-Start);
    At.Z=4.;
    constexpr int N=12;
    const float Limit=bFrost ? 400.f:350.f;
    for(int I=0;I<N;++I)
    {
        const float A=(Seed%101)*.89f+I*Tau/N+.094f*FMath::Sin(I*2.4f);
        const float Step=(I*7%N)/float(N);
        const float Run=FMath::Clamp((T-Step*.105f)/(.7f+.21f*Step),0.f,1.f);
        const float Rise=ease(0,.16f,Run)*(1.f-ease(.54f+.23f*Step,1.f,T));
        if(Rise<=.01f) continue;
        const float Radius=Limit*Run*(2.f-Run);
        const FVector V=flat(A),Side=flat(A+1.57f);
        const FVector Front=At+V*Radius;
        const FVector Root=Front-V*(Rise*(24.+23.*Step));
        const FVector Sweep=Side*(Rise*(12.+34.*Step));
        if(bFrost)
        {
            const FVector Spine=Root+V*9.+Sweep*.34;
            line(Emit,Ice,Root-Sweep*.6,Spine,1.5f*Rise);
            line(Emit,Ice,Spine,Front,Rise*1.12f);
            shard(Emit,IceSpike,Front,Front+Sweep*.31+FVector::UpVector*(Rise*(12.+24.*Step)),4.4f*Rise);
        }
        else
        {
            const FVector Tip=Front+FVector::UpVector*(Rise*(7.+13.*Step));
            line(Emit,Flame,Root+Sweep*.6,Front,1.47f*Rise);
            line(Emit,Sun,Front,Tip-Sweep*.28,.91f*Rise);
            bead(Emit,Ember,Tip,2.92f*Rise);
        }
    }
}

void siphon(FEmit Emit,float Age,FVector Hit,FVector PalmPoint,bool bOath)
{
    if (Age<=.105f || Age>=.49f) return;
    const FVector Travel=PalmPoint-Hit;
    const FBasis Basis(Travel);
    const float Radius=FMath::Min(34.f,float(Travel.Size())*.045f);
    const float Pulse=ease(.105f,.165f,Age)*(1-ease(.321f,.49f,Age));
    const float Draw=ease(.116f,.36f,Age);
    const float Width=Pulse*(bOath?1.29f:1.08f);
    bead(Emit,Ruby,Hit,(bOath?6.7f:4.8f)*Pulse*(1-Draw));
    // A few drops pull IN from the sides, against the direction of a
    // projectile. They meet at the origin of the returning thread.
    for(int I=0;I<(bOath?5:3);++I)
    {
        const float Fade=Pulse*(1.f-Draw);
        const float U=ease(.105f,.29f+.013f*I,Age);
        const FVector Ray=Basis.radial(I*2.4f+.41f+U*.59f);
        const FVector At=Hit+Ray*(Radius*(.85-.82*U))+Basis.Along*(.25*Radius*U);
        line(Emit,Blood,At,At+Ray*(Fade*Radius*.33),1.18f*Fade);
        bead(Emit,Ruby,At,2.44f*Fade);
    }
    for (int Thread=0; Thread<(bOath?2:1); ++Thread)
    {
        const auto Point=[&](float U)
        {
            const float Angle=Tau*(U*1.32f-Age*1.9f+Thread*.5f);
            const float Taper=Radius*FMath::Sin(U*UE_PI);
            return Hit+Travel*U+(Basis.radial(Angle)+FVector(0,0,.44))*Taper;
        };
        FVector Last=Hit;
        constexpr int Segments=17;
        for (int I=1; I<=Segments; ++I)
        {
            const float U=float(I)/Segments;
            const FVector Next=I==Segments ? PalmPoint : Point(U);
            const float Size=Width*(1.f-.78f*U);
            line(Emit,Blood,Last,Next,Size);
            Last=Next;
        }
        for (int I=0; I<5; ++I)
        {
            const float U=ease(.112f+.021f*I,.342f+.019f*I,Age);
            const float Size=(1.f-.77f*U)*(1.f-I*.127f)*Width;
            bead(Emit,Ruby,Point(U),Size*5.f);
        }
    }
    if (Draw>.6f)
        bead(Emit,bOath ? Star : Ruby,PalmPoint,Pulse*ease(.6f,.93f,Draw)*2.51f);
}
} // namespace Light

// A keeper cuts the seal into the glove. The plate stays still against
// the palm as the fingers unfold. Read only this school's marks, even
// if a different weapon gift still waits on the next confirmed hit.
void insignia(FEmit Emit,int Id,float Age,const FTransform& Hand,const SpellPractice::Record& Practice)
{
    using namespace Light;
    if(!Resonance::validSpell(Id) || Age<=.025f || Age>=.544f) return;
    const int School=Resonance::spell(Id).element;
    const bool Raised=Resonance::atPage(School,1)==Id;
    const float Draw=ease(.025f,.106f,Age);
    const float Fade=1.f-ease(.397f,.544f,Age);
    const float Power=Draw*Fade;
    auto Ink=[&](int32 Tint,const FTransform& Local){ Emit(Tint,Local*Hand); };

    // The three brass wells are real parts of the plate. Each earned
    // mark opens in its own well, in sequence, as the wrist turns up.
    const int Learned=FMath::Clamp(Practice.marks[School],0,SpellPractice::Needed);
    for(int I=0;I<Learned;++I)
    {
        const auto& Stud=SleeveArt::Studs[I];
        const float Size=.39f*Fade*ease(.048f+.020f*I,.101f+.020f*I,Age);
        if(Size>.016f)
            Ink(School,FTransform(FRotator(0,0,45),FVector(-3.22,Stud.X,Stud.Y),
                                  FVector(.0011,Size*.01,Size*.01)));
    }

    // Each advanced sign adds strokes to the same school motif.
    auto Cut=[&](double Y,double Z,double U,double V)
    {
        line(Ink,School,FVector(-3.39,Y,5.4+Z),FVector(-3.39,U,5.4+V),.163f*Power);
    };
    switch(School)
    {
    case Sun: // Wick beneath a roof. The station shelter closes the sides.
        Cut(-.78,.13,0,.82); Cut(0,.82,.78,.13);
        Cut(0,.15,0,-.45); Cut(-.43,-.57,.43,-.57);
        if(Raised) for(double S:{-1.,1.}) Cut(.68*S,.24,.68*S,-.54);
        break;
    case Flame: // A rising coal with a second pair of kiln sparks.
        Cut(.16,.92,-.54,-.05); Cut(-.54,-.05,-.35,-.65);
        Cut(-.35,-.65,.18,-.8); Cut(.18,-.8,.55,-.31);
        Cut(.55,-.31,.29,.28); Cut(.29,.28,.03,-.18);
        if(Raised) for(double S:{-1.,1.}) Cut(.83*S,.17,.57*S,.61);
        break;
    case Ice: // Barbed needle unfolding into a six-sided snow crystal.
        Cut(0,-.92,0,.92); Cut(-.38,.21,0,.69); Cut(0,.69,.38,.21);
        if(Raised)
        {
            Cut(-.79,.44,.79,-.44); Cut(-.79,-.44,.79,.44);
            Cut(-.38,-.21,0,-.69); Cut(0,-.69,.38,-.21);
        }
        break;
    case Charge: // Switchback in the signal wire, forked for a second target.
        Cut(.38,.88,-.48,-.04); Cut(-.48,-.04,.51,.07); Cut(.51,.07,-.35,-.86);
        if(Raised){ Cut(.05,.49,-.55,.62); Cut(.09,-.36,.84,-.36); }
        break;
    case Blood: // Thread forms one drop. The oath knots a second line through it.
        Cut(0,.93,-.59,-.12); Cut(-.59,-.12,-.46,-.59); Cut(-.46,-.59,0,-.79);
        Cut(0,-.79,.46,-.59); Cut(.46,-.59,.59,-.12); Cut(.59,-.12,0,.93);
        if(Raised){ Cut(-.98,-.05,-.17,-.05); Cut(-.17,-.05,.01,.17);
                    Cut(.01,.17,.17,-.32); Cut(.17,-.32,.33,-.05); Cut(.33,-.05,.97,-.05); }
        break;
    }

    if(Practice.ready==School && Learned==SpellPractice::Needed)
    {
        // A warm return circuit closes around the inset only when the
        // corresponding gift can be discharged through the next weapon.
        constexpr int Segments=24;
        FVector Last(-3.15,2.55,5.4);
        for(int I=1;I<=Segments;++I)
        {
            const float A=Tau*I/Segments;
            const FVector Next(-3.15,2.55*FMath::Cos(A),5.4+1.73*FMath::Sin(A));
            const float Lit=Fade*ease(.044f+.003f*I,.084f+.003f*I,Age);
            line(Ink,I%6==0 ? Cream:Sun,Last,Next,.104f*Lit);
            Last=Next;
        }
    }
}

void spell(FEmit Emit,int Id,float Age,FVector Origin,FVector Impact,bool bHit,int Combo,int Seed)
{
    if (!Resonance::validSpell(Id) || Age<0 || Age>=SpellTime) return;
    const int Element=Resonance::spell(Id).element;
    const Light::FBasis Basis(Impact-Origin);
    Light::sign(Emit,Id,Age,Origin,Basis);
    if (Element==0) return;
    if (Element==Light::Blood)
    {
        if (bHit) Light::siphon(Emit,Age,Impact,Origin,Id==9);
        return;
    }
    Light::flight(Emit,Id,Age,Origin,Impact,Basis);
    if (!bHit) return;
    const float Lag=contactDelay(Element);
    Light::burst(Emit,Element,(Age-Lag)/(Id>=4?.65f:.49f),Impact,Impact-Origin,Id>=4,false,Combo,Seed);
    if (Id==5 || Id==6) Light::bloom(Emit,Impact,Age,Id==6,Seed);
}

void ward(FEmit Emit,int Id,float Remaining,float RadiusM,FVector Feet)
{
    if ((Id!=0 && Id!=4) || Remaining<=0 || RadiusM<=0) return;
    using namespace Light;
    const bool bShelter=Id==4;
    const float Radius=RadiusM*100;
    const float Fade=ease(0,.27f,Remaining);
    const float Height=bShelter ? 64.f : 28.f;
    const FVector Base=Feet+FVector(0,0,6);
    constexpr int N=24;
    for (int I=0; I<N; ++I)
    {
        const float A=I*Tau/N;
        const FVector Mid=Base+flat(A)*Radius;
        const FVector Next=Base+flat(A+Tau/N)*Radius;
        const float Pulse=.69f+.31f*FMath::Sin(Remaining*4+A*3);
        line(Emit,I%3==0 ? Green : Sun,Mid,Next,(1.8f+Pulse)*Fade);
        if (I%3) continue;
        const FVector Tip=Mid+FVector(0,0,Pulse*Height);
        if (bShelter)
        {
            const FVector Side=flat(A+.25f*Tau)*12;
            line(Emit,Green,Mid,Tip,2.35f*Fade);
            line(Emit,Sun,Tip-Side,Tip+Side,2.35f*Fade);
            line(Emit,Sun,Tip-Side,Tip+FVector(0,0,12),2.35f*Fade);
            line(Emit,Sun,Tip+Side,Tip+FVector(0,0,12),2.35f*Fade);
        }
        else line(Emit,Sun,Mid,Mid+flat(A)*16,2.4f*Fade);
        bead(Emit,Ember,Tip,5.2f*Fade);
    }
}

void roundHit(FEmit Emit,int Element,float Age,FVector Hit,FVector Source,int Combo,int Seed)
{
    if (Element<1 || Element>3 || Age<0 || Age>=HitTime) return;
    Light::burst(Emit,Element,Age/HitTime,Hit,Hit-Source,false,true,Combo,Seed);
}

// Small tongues and sparks cling to cloth or bone, then lift in a local
// updraft. Ice builds around the moving shins. None of the emission points
// use a hit volume, a precision flag or a damage multiplier.
void affliction(FEmit Emit,int Kind,int Seed,float Clock,float Heat,float Frost,
                const FTransform& Chest,const FTransform& Left,const FTransform& Right,FVector Eye)
{
    using namespace Light;
    if(Heat<=0 && Frost<=0) return;
    const float Scale=Kind==2?1.32f:Kind==0?.82f:1.f;
    const float Beat=Seed*.719f;
    if(Heat>0)
    {
        const float Strength=ease(0,.36f,Heat);
        const float Base=Kind==2?149.f:Kind==0?111.f:109.f;
        const float Broad=Kind==2?68.f:Kind==0?32.f:50.f;
        for(int32 I=0;I<10;++I)
        {
            const float Life=FMath::Frac(Clock*(1.16f+.2f*(I%3))+.079f+I*.618f+Beat);
            const float A=I*2.39996f+Beat+.17f*FMath::Sin(Clock*6+I);
            const FVector Out=flat(A);
            const FVector Along=flat(A+.5f*UE_PI);
            const float Wave=FMath::Sin(Clock*9.f+Beat+I*1.87f);
            const FVector Start=Chest.TransformPosition(FVector(Broad*Out.X,Broad*Out.Y,Base+(I%4-2)*14.f));
            const float Rise=Life*Scale;
            const FVector Body=Start+FVector(13.*Rise*Rise,5.*Rise,112.*Rise)+Along*(Wave*Rise*12.);
            const float Width=(I%2?5.4f:7.1f)*Scale*Strength*ease(0,.093f,Life)*(1.f-ease(.19f,.94f,Life));
            const FVector Curl=Along*(Wave*Width);
            // At arm's length the front of a coat can be a full half
            // metre closer than its centre. Resolve each rising tongue
            // into a fine, double-tapered ember near the viewer. Keep
            // the original broad, two-piece silhouette beyond five metres.
            const float Distance=float(FVector::Dist(Body,Eye));
            const float NearEye=1.f-ease(105.f,500.f,Distance);
            const float Fine=Width*(1.f-.807f*NearEye);
            const float HeatWave=FMath::Sin(Clock*12.f+Life*7.f+I*3.71f);
            const FVector BasePoint=Body+Curl*(.21*NearEye);
            const FVector Bend=Body+Curl*(1.-.63*NearEye)+FVector::UpVector*(Width*(1.64-.77*NearEye));
            const FVector Tip=Bend-Curl*(.67-.48*NearEye)+FVector::UpVector*
                (Width*(1.35+.37*Wave)*(1.-.55*NearEye));
            shard(Emit,Coal,BasePoint,Bend,Fine);
            line(Emit,Flame,Bend,Tip,Fine*.26f);
            if(NearEye>0.f)
            {
                const FVector Root=BasePoint-(FVector::UpVector*.73+Along*(.28*HeatWave))*(NearEye*Width);
                shard(Emit,Coal,BasePoint+(Bend-BasePoint)*.074,Root,Fine*.92f*NearEye);
                const FVector Wick=BasePoint+FVector::UpVector*(Fine*.83);
                line(Emit,Sun,Root+(BasePoint-Root)*.42,Wick,Fine*.43f*NearEye);
            }
            if(Life>.34f)
            {
                const FVector Spark=Body+Out*15.+FVector(0,0,23.);
                const float Glow=Scale*Strength*(1.f-ease(.51f,1,Life))*(1.f-.64f*NearEye);
                line(Emit,I%3?Sun:Cream,Spark,Spark+FVector(1,0,5)*Glow,1.32f*Glow);
            }
        }
    }
    if(Frost>0)
    {
        const float Fade=ease(0,.29f,Frost);
        const float Outward=Kind==2?38.f:Kind==0?16.f:25.f;
        for(int32 I=0;I<2;++I)
        {
            const auto& Leg=I==0 ? Left:Right;
            const float Side=I==0 ? -1.f:1.f;
            for(int32 J=0;J<7;++J)
            {
                const FVector N=flat(J*2.39f+Beat);
                const FVector Start=Leg.TransformPosition(FVector(0,Side*Outward,Scale*(16+3.8f*J))+N*(Scale*10.));
                const float Length=Scale*Fade*(12.f+7.f*(J%3));
                const FVector End=Start+(N+FVector(0,0,1.32))*Length;
                shard(Emit,IceSpike,Start,End,Length*.38f);
                if(J%2==0)
                {
                    const float Glint=.54f+.45f*FMath::Sin(.11f*J+Clock*5.f+Beat);
                    line(Emit,Ice,Start+N*5.f,End,1.75f*Scale*Fade*Glint);
                    bead(Emit,Star,End,Scale*Fade*Glint*2.7f);
                }
            }
        }
    }
}

// A weapon spends a trained charge. Follow the shot rather than drawing
// a mark on an enemy. Blood and light return to the hand. The other
// schools travel out along the shot and dissipate at the contact.
void gift(FEmit Emit,int School,float Age,FVector Weapon,FVector Contact)
{
    using namespace Light;
    if(School<0 || School>=Resonance::Schools || Age<0 || Age>=HitTime) return;
    const float T=Age/HitTime;
    const bool Return=School==0 || School==4;
    const FVector A=Return?Contact:Weapon;
    const FVector D=(Return?Weapon:Contact)-A;
    if(D.SizeSquared()<36.) return;
    const FBasis Frame(D);
    const float Scale=FMath::Min(float(D.Size())*.047f,21.f);
    const float Fade=1.f-ease(.63f,1.f,T);
    const float Lead=ease(0.f,Return?.85f:.5f,T);
    const float Tail=ease(.09f,Return?1.f:.79f,T);
    const int Accent=School==4 ? Ruby : School==1 ? Ember : School==0 ? Cream:Star;
    for(int J=0;J<2 && Lead>Tail;++J)
    {
        const auto Spiral=[&](float U)
        {
            const float Phase=U*(School==3?20.f:8.f)+J*UE_PI+T*3.f;
            const float R=Scale*FMath::Sin(U*UE_PI)*(.52f+.48f*U);
            const float Bow=Return?-1.6f:.4f;
            return A+D*U+(Frame.radial(Phase)+Frame.V*Bow)*R;
        };
        auto Last=Spiral(Tail);
        for(int I=1;I<=9;++I)
        {
            const float U=FMath::Lerp(Tail,Lead,I/9.f);
            const FVector P=Spiral(U);
            const float W=(.29f+.123f*I)*Fade*(J?.63f:1.f);
            if(School==2 && J) shard(Emit,IceSpike,Last,P,W*2.3f);
            else line(Emit,J && School!=4 ? Cream:School,Last,P,W);
            Last=P;
        }
        bead(Emit,Accent,Last,(J?2.f:4.4f)*Fade);
    }
    if(Return)
    {
        const float Surge=ease(.58f,.82f,T)*Fade;
        for(int I=0;I<7;++I)
        {
            const auto Flare=Frame.radial(Tau*I/7.f+T*5.f);
            const auto Tip=Weapon+Flare*(5.f+9.f*(1.f-Surge));
            line(Emit,School,Tip,Tip-Flare*(3.8f*Surge),.89f*Surge);
        }
    }
    else if(T>.39f) burst(Emit,School,(T-.39f)/.61f,Contact,Contact-Weapon,false,true);
}

void chain(FEmit Emit,int Id,float Age,FVector From,FVector To)
{
    if ((Id!=3 && Id!=7) || Age<0 || Age>=ChainTime) return;
    const float T=Age/ChainTime;
    const float Width=(Id==7?2.16f:1.56f)*SleeveArt::ease(0,.15f,T)*(1-SleeveArt::ease(.42f,1,T));
    Light::discharge(Emit,From,To,Age,Width,Id==7);
    if (T>.17f) Light::burst(Emit,3,(T-.17f)/.83f,To,To-From,false,true);
}

// Each healed ally gets one low travelling strand. Its colour turns
// from the caster's crimson to the same mint used by the shelter ward.
void mend(FEmit Emit,float Age,FVector From,FVector To)
{
    if (Age<=.293f || Age>=SpellTime) return;
    using namespace Light;
    const FVector Span=To-From;
    if (Span.SizeSquared()<1.) return;
    const float Curve=FMath::Min(44.f,float(Span.Size())*.16f);
    const float Leading=ease(.293f,.657f,Age);
    const float Tail=ease(.429f,.808f,Age);
    const float Bright=ease(.293f,.364f,Age)*(1-ease(.617f,.818f,Age));
    auto Arc=[&](float U)
    {
        return From+Span*U-FVector(0,0,Curve*FMath::Sin(UE_PI*U));
    };
    if (Leading>Tail)
    {
        FVector Last=Arc(Tail);
        for (int I=1; I<=8; ++I)
        {
            const float U=Tail+(Leading-Tail)*(I*.125f);
            const FVector Pt=Arc(U);
            line(Emit,U<.5f ? Blood : Green,Last,Pt,Bright*(.27f+I*.133f));
            Last=Pt;
        }
        bead(Emit,Leading<.5f ? Ruby : Star,Last,5.3f*Bright);
    }
    if (Age>.601f)
    {
        const float T=(Age-.601f)/(SpellTime-.601f);
        const float Pulse=ease(0,.21f,T)*(1-ease(.39f,1,T));
        bead(Emit,Star,To,6.f*Pulse);
        for (int I=0; I<5; ++I)
        {
            const FVector Pt=To+flat(I*Tau*.2f+T)*(T*19.f)+FVector(0,0,T*34.);
            line(Emit,Green,Pt,Pt+FVector(0,0,7.*Pulse),1.24f*Pulse);
        }
    }
}
}
