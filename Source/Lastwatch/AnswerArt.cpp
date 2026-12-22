#include "AnswerArt.h"
#include "ArsenalWorkshop.h"

namespace Watch::AnswerArt
{
namespace Ferry
{
using namespace ArsenalArt::Workshop;
constexpr unsigned Thread=0xd23b38, Spark=0x6cdcf8;

// These drawings share the original millimetre pen. The regulator face
// looks slightly up at the keeper. The crooked saddle behind it catches
// the exposed steel and seat bracket, behind the full bolt throw.
void fit(Brush& B,std::size_t From)
{
    // Turn the regulator toward the wearer without moving its saddle.
    // A 32 mm bezel remains readable below both sights and beside the HUD.
    constexpr float S=.86f;
    const auto Centre=ArsenalArt::Mounts::point(251,-47,34);
    place(B,From,FTransform(FRotator(-14,4,0),Centre,FVector(S)));
    for (auto I=From;I<B.pieces.size();++I)
    {
        auto& P=B.pieces[I];
        P.sx*=S;
        P.sy*=S;
        P.sz*=S;
    }
}

void saddle(Pen& G)
{
    G.block(253,-31,5,32,11,19,Steel,0,5);
    G.block(245,-37,8,19,13,18,Ink);
    G.block(247,-45,10,17,25,9,Steel);
    G.block(248,-48,16,18,17,13,Band);
    G.block(246,-38,13,15,12,5,Band);
    G.disk(258,-38,7,5,9,Band);
    G.block(258,-41,7,6,1.4f,1.4f,Ink,0,-28);
}

void instrument(Pen& G)
{
    // Dark iron, the original brass retaining lip, then the enamel.
    G.axle(2,0,0,13,36.5f,Steel);
    G.axle(7,0,0,5,28,Ink);
    G.axle(-3.4f,0,0,4.3f,37.5f,Band);
    G.axle(-5.9f,0,0,2.2f,33.8f,Steel);
    G.axle(-6.65f,0,0,1.9f,31.2f,Ink);
    for (int I=-5;I<=5;++I)
    {
        const float Y=std::sin(.222f*I),Z=std::cos(.222f*I);
        const bool Major=I==0 || I==-5 || I==5;
        G.block(-7.65f,13.7f*Y,13.7f*Z,.62f,Major ? 1.33f:.73f,Major ? 3.27f:2.08f,
                I==5 ? Thread:Canvas,0,0,I*12.71966f);
    }
    for (float Side:{-1.f,1.f})
    {
        G.axle(-7.89f,11.1f*Side,-6.7f,1.1f,2.8f,Band);
        G.block(-8.51f,11.1f*Side,-6.7f,1.f,2.f,.65f,Ink,0,0,Side*37.f);
        G.block(-7.77f,7.4f*Side,-9.61f,.72f,4.51f,.91f,Band);
    }
    // A fainter second beat is etched into the bottom of the face.
    G.block(-7.74f,-4.1f,-8.29f,.71f,.93f,3.51f,Tarnish,0,0,32);
    G.block(-7.74f,-2.53f,-9.38f,.71f,.93f,5.47f,Tarnish,0,0,-16);
    G.block(-7.74f,-.82f,-9.23f,.71f,.93f,5.8f,Tarnish,0,0,17);
    G.block(-7.74f,.84f,-8.37f,.71f,.93f,3.98f,Tarnish,0,0,-23);
    G.block(-7.74f,3.37f,-9.58f,.71f,4.6f,.94f,Tarnish);
    G.axle(-9.53f,0,-2.1f,3.71f,4.88f,Band);
    G.axle(-11.47f,0,-2.1f,1.02f,2.87f,Ink);

    // The wire runs over a cracked porcelain bobbin, down to the open
    // contact and through the brass eyelet. Its red splice is permanent.
    G.block(1,0,16.74f,7.6f,23.f,6.9f,Steel);
    G.disk(0,0,20.38f,26.f,7.2f,Canvas);
    for (float S:{-1.f,1.f})
    {
        G.disk(0,10.f*S,20.38f,3.4f,11.33f,Canvas);
        G.disk(0,13.2f*S,20.38f,2.3f,6.f,Band);
        G.axle(-3.29f,S*10.f,20.38f,6.1f,2.75f,Ink);
    }
    for (int I=-3;I<=3;++I)
        G.disk(0,I*2.11f,20.38f,1.83f,9.f+.42f*(I%2),Thread);
    seam(G,-3.8f,5,21.13f,-3.1f,-4,23.41f,1.53f,Thread);
    seam(G,0,-13.11f,20.36f,-1.1f,-18.76f,16.11f,2.09f,Thread);
    seam(G,-1.1f,-18.76f,16.11f,-2.44f,-19.58f,.9f,2.03f,Thread);
    G.axle(-2.84f,-18.84f,-1.12f,4.72f,6.57f,Band);
    G.axle(-5.23f,-18.84f,-1.12f,1.26f,3.78f,Ink);
    seam(G,-5.82f,-18.84f,-1.f,-5.25f,-17.64f,-7.01f,1.78f,Thread);
    seam(G,-5.25f,-17.64f,-7.01f,-3.49f,-12.2f,-12.54f,1.78f,Thread);
}

void reading(Pen& G,bool bLive)
{
    // Distinct needle positions carry the state even without colour.
    // No additional lights, material tick or transparent glass layer.
    const float Angle=bLive ? 48.f:-51.f;
    const float A=Angle*.01745329252f;
    G.block(-8.87f,4.76f*std::sin(A),-2.1f+4.76f*std::cos(A),.94f,1.32f,17.68f,
            Band,0,0,Angle);
    G.block(-9.43f,11.79f*std::sin(A),-2.1f+11.79f*std::cos(A),.63f,1.37f,3.1f,
            bLive ? Spark:Canvas,0,0,Angle,bLive);
    for (int I=-4;I<=4;++I)
    {
        const float T=I*.224f;
        G.block(-5.77f,17.61f*std::sin(T),17.61f*std::cos(T),.61f,3.51f,.97f,
                bLive ? Spark:Steel,0,0,12.834f*I,bLive);
    }
    G.axle(-5.87f,-18.84f,-1.12f,1.34f,2.62f,bLive ? Spark:Thread,bLive);
    for (float S:{-1.f,1.f})
        G.axle(-6.29f,S*10,20.38f,1.f,1.97f,bLive ? Spark:Band,bLive);
}
} // namespace Ferry

void dial(Brush& Detail,bool Live)
{
    Detail.pieces.clear();
    ArsenalArt::Workshop::Pen G{Detail};
    Ferry::instrument(G);
    Ferry::reading(G,Live);
    ArsenalArt::Workshop::place(Detail,0,FTransform(FRotator(0,90,0)));
}

void receiver(Brush& Body,Brush& Idle,Brush& Charged)
{
    using namespace Ferry;
    Body.pieces.clear();
    Idle.pieces.clear();
    Charged.pieces.clear();
    Pen G{Body};
    saddle(G);
    const auto Start=Body.pieces.size();
    instrument(G);
    fit(Body,Start);
    for (auto* Variant:{&Idle,&Charged})
    {
        Pen Dial{*Variant};
        reading(Dial,Variant==&Charged);
        fit(*Variant,0);
    }
}
}
