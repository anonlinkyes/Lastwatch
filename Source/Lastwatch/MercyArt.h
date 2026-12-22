#pragma once

#include "SurvivorArt.h"

// Mercy Line discoveries. The front of each illustration is local +X.
// Site and well origins are on the ground. A relic starts on the flat
// cap of its cairn, so the book, regulator or hinge can be removed alone.
namespace Watch::MercyArt
{
namespace Keepsakes
{
using namespace SurvivorArt::Salvage;
constexpr unsigned Wool = 0xce3932, Wine = 0x852d30, Paper = 0xefd6a7;
constexpr unsigned Ink = 0x171f26, Enamel = 0x438686, Sea = 0x61e3cb;

// Round fittings seen face on. Positive Y is the reader's left.
inline void disc(Brush& B,float X,float Y,float Z,float Diameter,float Depth,
                 unsigned Tint,bool Lit=false)
{
    B.tube(X,Y,Z,Diameter,Diameter,Depth,Tint,0,90,0,Lit);
}

// Hal's knock survives as three close cuts, a pause, then two more.
inline void cuts(Brush& B,float X,float Y,float Z)
{
    for (int I=0; I<5; ++I)
    {
        const float V=Y+.098f-.038f*I-(I>=3 ? .044f : 0.f);
        B.box(X,V,Z,.009f,.014f,.054f,Beam,0,0,15);
        B.box(X+.002f,V-.008f,Z,.008f,.005f,.044f,Paper,0,0,15);
    }
}

inline void ribbon(Brush& B,float X,float Y,float Z,float Size)
{
    const auto First=B.pieces.size();
    B.ball(0,0,0,.07f,.082f,.083f,Wine);
    B.ball(.019f,0,.002f,.055f,.077f,.055f,Wool);
    for (float S : {-1.f,1.f})
    {
        B.ball(0,.071f*S,.019f,.046f,.125f,.063f,Wool,0,0,-14*S);
        B.ball(.015f,.078f*S,.019f,.021f,.065f,.034f,Wine,0,0,-14*S);
    }
    B.box(.013f,.039f,-.106f,.025f,.044f,.212f,Wool,0,-2,-16);
    B.box(.015f,-.024f,-.08f,.021f,.046f,.162f,Wine,0,3,18);
    B.box(.031f,-.038f,-.218f,.022f,.042f,.155f,Wool,0,10,-8);
    B.box(.023f,.065f,-.222f,.025f,.038f,.052f,Wine,0,9,17);
    place(B,First,X,Y,0,Size);
    for (auto I=First; I<B.pieces.size(); ++I) B.pieces[I].z+=Z;
}

inline void candle(Brush& B,float X,float Y,float Z,float Height)
{
    B.tube(X,Y,Z+.015f,.108f,.108f,.03f,Brass);
    B.tube(X,Y,Z+.018f+Height*.5f,.072f,.072f,Height,Paper);
    B.tube(X+.032f,Y+.006f,Z+Height-.011f,.019f,.019f,.059f,Canvas);
    B.ball(X,Y,Z+Height+.051f,.036f,.036f,.071f,Wick,0,-9,0,true);
    B.cone(X-.004f,Y,Z+Height+.085f,.031f,.031f,.058f,Glow,0,11,0,true);
}

inline void memorial(Brush& B)
{
    B.ball(0,0,.048f,1.012f,1.041f,.184f,Fieldstone,-15);
    B.box(-.02f,0,.132f,.686f,.818f,.113f,Slate,-3);
    B.box(-.02f,0,.193f,.666f,.791f,.037f,Ash,-3);
    // The seat must stay conspicuously empty.
    for (float S : {-1.f,1.f})
    {
        const float Y=.193f*S;
        B.box(.18f,Y,.389f,.058f,.06f,.377f,Petrol,0,4);
        B.box(-.175f,Y,.645f,.061f,.062f,.89f,Petrol,0,3);
        B.tube(-.196f,Y,1.065f,.078f,.078f,.039f,Split);
        B.ball(-.199f,Y,1.108f,.089f,.089f,.093f,Enamel);
        B.box(0,Y,.346f,.381f,.035f,.041f,Oak);
        B.box(0,Y,.536f,.405f,.062f,.061f,Beam);
        B.tube(.176f,Y,.249f,.087f,.087f,.053f,Beam);
    }
    B.box(.172f,0,.386f,.036f,.409f,.038f,Petrol);
    B.box(.182f,0,.537f,.052f,.426f,.066f,Enamel);
    for (int I=0; I<4; ++I)
        B.box(-.142f+.105f*I,0,.595f,.101f,.448f,.054f,I==1?Fir:Oak);
    for (int I=-1; I<=1; ++I)
    {
        B.box(-.181f,.093f*I,.763f,.038f,.039f,.32f,Enamel,0,3);
        B.box(-.161f,.093f*I,.83f,.012f,.044f,.044f,Split,0,0,45);
    }
    B.box(-.178f,0,.935f,.066f,.471f,.141f,Petrol);
    B.box(-.172f,0,1.007f,.078f,.449f,.029f,Enamel);
    B.box(-.141f,0,.938f,.018f,.36f,.087f,Sap);
    cuts(B,-.13f,0,.938f);
    B.tube(-.189f,.193f,1.041f,.097f,.097f,.063f,Wine);
    ribbon(B,-.128f,.209f,1.043f,1.02f);
    candle(B,.244f,-.306f,.211f,.168f);
    candle(B,.107f,-.311f,.211f,.091f);
    candle(B,.229f,.298f,.211f,.116f);

    // Cut flowers in a blue bottle, gathered around the feet of the seat.
    B.ball(-.145f,-.301f,.324f,.131f,.138f,.232f,Petrol);
    B.tube(-.145f,-.301f,.436f,.062f,.062f,.105f,Enamel);
    B.tube(-.145f,-.301f,.486f,.079f,.079f,.026f,Brass);
    for (int I=-1; I<=1; ++I)
    {
        const float X=-.146f+I*.084f, Y=-.347f+I*.043f, Z=.751f-I*I*.106f;
        strut(B,-.145f,-.301f,.471f,X,Y,Z,.011f,Moss);
        B.ball(X,Y,Z-.073f,.133f,.051f,.037f,Moss,22,29);
        for (int J=0; J<5; ++J)
        {
            const float A=J*1.256637f;
            B.ball(X,Y+.032f*std::cos(A),Z+.032f*std::sin(A),.04f,.05f,.051f,Paper);
        }
        B.ball(X+.025f,Y,Z,.039f,.048f,.049f,Ochre);
    }
}

// The ledger and tide book share their binding. The ruled surface lies on
// a sloped reading plane, so even the drawn tide and skiff follow the pages.
inline void book(Brush& B,float X,float Y,float Z,float Tilt,bool Tide)
{
    const float C=std::cos(Tilt*Radians), S=std::sin(Tilt*Radians);
    auto Page=[&](float U,float V,float W,float L,float D,float H,unsigned Tint)
    {
        B.box(X+C*U-S*W,Y+V,Z+S*U+C*W,L,D,H,Tint,0,Tilt);
    };
    auto Pen=[&](float U,float V,float P,float Q,unsigned Tint,float Width)
    {
        constexpr float W=.039f;
        strut(B,X+C*U-S*W,Y+V,Z+S*U+C*W,X+C*P-S*W,Y+Q,Z+S*P+C*W,Width,Tint);
    };
    Page(0,0,-.011f,.277f,.391f,.021f,Tide?Petrol:Wine);
    Page(0,0,.012f,.258f,.371f,.029f,Sap);
    for (float Side : {-1.f,1.f})
    {
        Page(0,Side*.093f,.029f,.255f,.176f,.012f,Paper);
        Page(0,Side*.176f,.036f,.233f,.004f,.003f,Ochre);
    }
    Page(0,0,.029f,.261f,.008f,.008f,Beam);
    Page(.087f,.014f,.037f,.179f,.014f,.005f,Wool);
    if (!Tide)
    {
        for (int I=0; I<6; ++I)
        {
            const float U=-.093f+.035f*I;
            Page(U,.098f,.037f,.008f,.121f-.012f*(I%3),.004f,Beam);
            Page(U,-.071f,.037f,.007f,.069f,.004f,Ink);
            Page(U,-.139f,.037f,.007f,.029f,.004f,Beam);
        }
        Page(0,-.121f,.037f,.22f,.004f,.004f,Wine);
        return;
    }
    Pen(-.014f,.147f,.022f,.117f,Petrol,.011f);
    Pen(.022f,.117f,.022f,.067f,Petrol,.011f);
    Pen(.022f,.067f,-.014f,.041f,Petrol,.011f);
    Pen(-.014f,.041f,-.014f,.147f,Petrol,.009f);
    Pen(-.014f,.097f,-.101f,.097f,Ink,.006f);
    Pen(-.093f,.099f,-.036f,.143f,Enamel,.008f);
    Pen(-.036f,.143f,-.036f,.097f,Enamel,.008f);
    for (int I=0; I<3; ++I)
        Page(.054f+I*.019f,.095f,.037f,.007f,.123f-.021f*I,.004f,Petrol);
    for (int I=0; I<5; ++I)
        Page(-.085f+I*.042f,-.094f,.036f,.003f,.137f,.002f,Canvas);
    for (int I=0; I<10; ++I)
    {
        const float U=-.101f+.02f*I;
        Pen(U,-.093f+.052f*std::sin(1.31f*I),U+.02f,
            -.093f+.052f*std::sin(1.31f*(I+1)),Petrol,.008f);
    }
}

inline void dispatch(Brush& B)
{
    // Tapered signal box, striped semaphore and brass release handle.
    B.box(0,0,.052f,.55f,.807f,.105f,Fieldstone);
    B.box(0,0,.122f,.509f,.749f,.064f,Iron);
    B.box(0,0,.378f,.432f,.671f,.455f,Petrol);
    for (float S : {-1.f,1.f})
    {
        B.box(.224f,S*.306f,.379f,.037f,.051f,.476f,Iron);
        B.box(0,S*.335f,.376f,.412f,.025f,.334f,Enamel);
        B.box(.222f,S*.139f,.365f,.019f,.243f,.355f,Enamel);
        B.box(.241f,S*.139f,.483f,.02f,.178f,.057f,Brass);
        B.box(.253f,S*.139f,.483f,.013f,.147f,.035f,Canvas);
        for (int I=0; I<3; ++I)
            B.box(.238f,S*.139f,.264f+.041f*I,.033f,.179f,.019f,Iron,0,-16);
    }
    B.box(0,0,.618f,.553f,.802f,.07f,Beam);
    B.box(.021f,0,.669f,.569f,.836f,.043f,Fir);
    B.box(.296f,0,.654f,.029f,.84f,.05f,Split);
    B.box(-.143f,-.222f,.938f,.093f,.094f,.551f,Iron);
    B.box(-.093f,-.222f,.926f,.022f,.05f,.435f,Paper);
    B.tube(-.143f,-.222f,.722f,.189f,.189f,.063f,Brass);
    B.tube(-.143f,-.222f,1.206f,.126f,.126f,.047f,Tin);
    B.cone(-.143f,-.222f,1.279f,.189f,.189f,.11f,Iron);
    auto Blade=[&](float U,float Depth,float Width,unsigned Tint)
    {
        B.box(-.043f,-.222f+.891f*U,1.072f+.454f*U,Depth,Width,.137f,Tint,0,0,-27);
    };
    Blade(.26f,.041f,.596f,Wool);
    Blade(.398f,.05f,.071f,Paper);
    Blade(.544f,.049f,.034f,Wine);
    disc(B,-.023f,-.222f,1.072f,.204f,.142f,Iron);
    disc(B,.051f,-.222f,1.072f,.165f,.031f,Brass);
    disc(B,.075f,-.222f,1.072f,.121f,.04f,Wick,true);
    disc(B,.097f,-.222f,1.072f,.074f,.012f,Glow,true);
    B.box(.014f,-.222f,1.173f,.235f,.198f,.025f,Zinc,0,-9);
    B.box(.073f,.273f,.721f,.339f,.193f,.07f,Iron);
    B.tube(.022f,.271f,.802f,.191f,.191f,.128f,Brass,0,0,90);
    B.tube(.022f,.271f,.802f,.152f,.152f,.147f,Iron,0,0,90);
    strut(B,.022f,.271f,.791f,.222f,.271f,1.119f,.048f,Brass);
    B.tube(.22f,.271f,1.115f,.085f,.085f,.249f,Brass,0,0,90);
    B.tube(.22f,.271f,1.115f,.089f,.089f,.167f,Beam,0,0,90);
    B.box(.117f,-.102f,.739f,.296f,.409f,.045f,Oak,0,-13);
    book(B,.122f,-.103f,.778f,-13,false);
}

inline void luggage(Brush& B)
{
    // A rail torn upright, still hanging on to its last splintered sleeper.
    B.ball(-.031f,0,.005f,.966f,1.008f,.186f,Slate,16);
    B.box(-.207f,-.057f,.093f,.181f,.869f,.157f,Beam,-5,0,7);
    B.box(-.243f,.244f,.151f,.183f,.39f,.126f,Oak,8,0,-26);
    B.box(-.229f,.329f,.208f,.114f,.241f,.072f,Split,2,0,-36);
    for (float S : {-1.f,1.f})
    {
        B.box(-.165f+.086f*S,-.171f,.686f,.049f,S>0?.092f:.162f,1.183f,Rust,0,0,21);
        B.box(-.165f+.112f*S,-.171f,.686f,.012f,S>0?.075f:.151f,1.194f,Zinc,0,0,21);
    }
    B.box(-.165f,-.171f,.686f,.188f,.029f,1.181f,Iron,0,0,21);
    B.box(-.165f,.009f,1.149f,.241f,.078f,.099f,Beam,0,0,21);
    B.box(-.165f,.03f,1.208f,.261f,.073f,.037f,Tin,0,0,21);
    B.box(-.206f,-.221f,.578f,.072f,.444f,.121f,Oak,0,0,-34);
    B.box(-.215f,-.35f,.481f,.087f,.172f,.077f,Split,0,0,-41);
    disc(B,-.052f,-.213f,.578f,.084f,.091f,Tin);
    disc(B,.002f,-.213f,.578f,.046f,.042f,Rust);

    // Hardware and the luggage tag follow the same listing trunk.
    constexpr float A=14.f;
    const float Sine=std::sin(A*Radians), Cosine=std::cos(A*Radians);
    auto Trunk=[&](float X,float Y,float Z,float L,float W,float H,unsigned Tint)
    {
        B.box(X,.007f+Cosine*Y+Sine*Z,.152f+Cosine*Z-Sine*Y,L,W,H,Tint,0,0,A);
    };
    Trunk(.121f,0,0,.273f,.748f,.586f,Beam);
    Trunk(.248f,0,0,.094f,.735f,.569f,Ochre);
    Trunk(.297f,0,0,.017f,.704f,.537f,Oak);
    Trunk(.212f,0,0,.024f,.771f,.6f,Char);
    for (float Side : {-1.f,1.f})
    {
        Trunk(.148f,Side*.235f,0,.326f,.069f,.611f,Wine);
        Trunk(.148f,Side*.235f,0,.334f,.046f,.616f,Beam);
        Trunk(.319f,Side*.235f,.152f,.031f,.096f,.118f,Brass);
        Trunk(.34f,Side*.235f,.152f,.013f,.062f,.081f,Beam);
        Trunk(.35f,Side*.235f,.148f,.01f,.049f,.013f,Brass);
        Trunk(.279f,Side*.329f,.24f,.079f,.099f,.111f,Rust);
        Trunk(.148f,Side*.115f,.309f,.081f,.056f,.048f,Brass);
        Trunk(.145f,Side*.115f,.36f,.043f,.048f,.111f,Beam);
    }
    Trunk(.145f,0,.402f,.061f,.251f,.057f,Beam);
    Trunk(.145f,0,.402f,.066f,.161f,.061f,Fir);
    // Brass ticket with a punched corner and three lines of small type.
    strut(B,.151f,.022f,.549f,.346f,-.041f,.384f,.014f,Wool);
    B.box(.342f,-.029f,.314f,.024f,.162f,.201f,Brass,0,0,-12);
    B.box(.355f,-.03f,.313f,.009f,.137f,.177f,Sap,0,0,-12);
    disc(B,.359f,-.041f,.376f,.042f,.011f,Brass);
    disc(B,.367f,-.041f,.376f,.025f,.012f,Char);
    for (int I=0; I<3; ++I)
        B.box(.361f,-.039f+.005f*I,.328f-I*.025f,.01f,.099f-I*.017f,.01f,Beam,0,0,-12);
    ribbon(B,.182f,.139f,.526f,.83f);
    for (int I=0; I<7; ++I)
    {
        const float Y=-.331f+.107f*I;
        B.ball(.351f-.097f*Y*Y,Y,.04f,.152f,.147f,.12f+.039f*(I%3),
               I%3==0 ? Moss:Fieldstone,-19.f*I);
    }
}

inline void radio(Brush& B)
{
    crate(B,0,0,0,0);
    B.box(0,0,.589f,.445f,.743f,.066f,Beam);
    B.box(-.036f,0,.798f,.378f,.736f,.39f,Petrol);
    B.box(-.036f,0,.998f,.391f,.752f,.045f,Enamel);
    B.box(.159f,0,.79f,.034f,.692f,.367f,Tin);
    B.box(.179f,0,.791f,.014f,.664f,.33f,Ink);
    for (float S : {-1.f,1.f})
    {
        B.box(-.03f,S*.353f,.805f,.406f,.04f,.426f,Beam);
        B.box(.171f,S*.353f,.805f,.023f,.048f,.423f,Oak);
        B.box(-.044f,S*.135f,1.064f,.064f,.031f,.114f,Brass);
        B.box(-.036f,S*.136f,1.031f,.095f,.067f,.031f,Iron);
        disc(B,.188f,S*.353f,.634f,.026f,.021f,Brass);
    }
    B.tube(-.044f,0,1.113f,.064f,.064f,.317f,Beam,0,0,90);
    B.tube(-.044f,0,1.113f,.067f,.067f,.182f,Oak,0,0,90);
    // Speaker cloth, protective ribs and polished hub.
    disc(B,.189f,.167f,.795f,.311f,.025f,Brass);
    disc(B,.206f,.167f,.795f,.282f,.025f,Char);
    disc(B,.221f,.167f,.795f,.238f,.012f,Ink);
    for (int I=-3; I<=3; ++I)
        B.box(.232f,.167f,.795f+I*.035f,.023f,.281f-.01f*I*I,.017f,Zinc);
    disc(B,.244f,.167f,.795f,.083f,.032f,Brass);
    disc(B,.263f,.167f,.795f,.048f,.016f,Petrol);
    // Backlit frequency strip and an enamel tuning pointer.
    B.box(.204f,-.171f,.896f,.044f,.289f,.101f,Brass);
    B.box(.229f,-.171f,.896f,.013f,.262f,.074f,Glow,0,0,0,true);
    for (int I=-6; I<=6; ++I)
        B.box(.238f,-.171f+.019f*I,.915f,.005f,.005f,I%3==0?.032f:.017f,Beam);
    B.box(.243f,-.133f,.895f,.011f,.008f,.069f,Wool);
    for (int I=0; I<2; ++I)
    {
        const float Y=-.093f-I*.143f;
        disc(B,.202f,Y,.766f,.12f,.054f,Brass);
        disc(B,.236f,Y,.766f,.103f,.062f,Zinc);
        disc(B,.267f,Y,.766f,.089f,.019f,Iron);
        B.box(.278f,Y-.01f,.786f,.011f,.012f,.04f,Paper,0,0,-24);
    }
    B.box(.202f,-.171f,.661f,.047f,.293f,.062f,Sap);
    cuts(B,.226f,-.171f,.662f);
    disc(B,.234f,-.293f,.662f,.034f,.017f,Sea,true);
    B.tube(-.113f,-.275f,1.047f,.078f,.078f,.105f,Iron);
    strut(B,-.113f,-.275f,1.086f,-.139f,-.353f,1.265f,.026f,Tin);
    strut(B,-.139f,-.353f,1.265f,-.156f,-.419f,1.411f,.016f,Brass);
    B.ball(-.156f,-.419f,1.411f,.04f,.04f,.04f,Wool);
    // A stub of yellow pencil, left in the notch on top.
    B.box(.096f,-.087f,1.031f,.087f,.335f,.019f,Canvas,6);
    B.tube(.099f,-.09f,1.055f,.024f,.024f,.288f,Brass,6,0,90);
    B.tube(.086f,.036f,1.055f,.026f,.026f,.043f,Wool,6,0,90);
    B.cone(.116f,-.249f,1.055f,.025f,.025f,.04f,Sap,6,0,-90);
    B.ball(.118f,-.269f,1.055f,.009f,.009f,.013f,Ink);
}

inline void tideBook(Brush& B)
{
    B.tube(0,0,.019f,.265f,.265f,.038f,Beam);
    B.box(.062f,0,.041f,.091f,.366f,.048f,Petrol);
    B.box(.105f,0,.052f,.024f,.368f,.047f,Brass);
    for (float S : {-1.f,1.f})
    {
        strut(B,-.102f,.073f*S,.03f,-.071f,.073f*S,.214f,.025f,Brass);
        B.box(.121f,.142f*S,.053f,.016f,.035f,.034f,Glow,0,0,45,true);
    }
    book(B,-.012f,0,.168f,-59,true);
}

inline void regulator(Brush& B)
{
    B.tube(0,0,.012f,.279f,.279f,.024f,Iron);
    B.tube(0,0,.034f,.241f,.241f,.024f,Brass);
    B.tube(0,0,.066f,.108f,.108f,.067f,Petrol);
    disc(B,0,0,.198f,.302f,.113f,Petrol);
    disc(B,-.06f,0,.198f,.25f,.032f,Brass);
    disc(B,-.081f,0,.198f,.209f,.017f,Iron);
    disc(B,.059f,0,.198f,.297f,.025f,Brass);
    disc(B,.074f,0,.198f,.269f,.019f,Ink);
    disc(B,.086f,0,.198f,.246f,.011f,Glow,true);
    for (int I=0; I<12; ++I)
    {
        const float A=I*30.f;
        B.box(.096f,-.103f*std::sin(A*Radians),.198f+.103f*std::cos(A*Radians),
              .009f,I%3==0?.017f:.01f,I%3==0?.032f:.019f,Ink,0,0,-A);
    }
    // At 02:16 the hour hand is eight degrees past two.
    auto Hand=[&](float X,float Angle,float Length,float Width,unsigned Tint)
    {
        const float A=Angle*Radians;
        B.box(X,-.42f*Length*std::sin(A),.198f+.42f*Length*std::cos(A),
              .009f,Width,1.16f*Length,Tint,0,0,-Angle);
    };
    Hand(.101f,68,.067f,.017f,Ink);
    Hand(.111f,96,.099f,.01f,Wine);
    disc(B,.12f,0,.198f,.027f,.015f,Brass);
    B.tube(0,0,.347f,.052f,.052f,.037f,Brass);
    hoop(B,0,0,.388f,.031f,.012f,Brass,10);
}

inline void nameHinge(Brush& B)
{
    // Two old leaves, opened flat. Each carries half the child's name.
    B.box(0,0,.019f,.157f,.274f,.038f,Beam);
    B.box(.002f,0,.05f,.112f,.296f,.025f,Zinc);
    for (float S : {-1.f,1.f})
    {
        B.box(-.019f,.081f*S,.157f,.053f,.156f,.211f,Petrol);
        B.box(.006f,.092f*S,.156f,.042f,.149f,.169f,Brass);
        B.box(.004f,.163f*S,.157f,.041f,.079f,.079f,Brass,0,0,45);
        B.box(.028f,.091f*S,.155f,.012f,.134f,.097f,Glow,0,0,0,true);
        for (float End : {-1.f,1.f})
            disc(B,.031f,.109f*S,.157f+.066f*End,.019f,.012f,Iron);
        disc(B,.031f,.18f*S,.157f,.023f,.014f,Petrol);
        B.box(.013f,.082f*S,.261f,.03f,.044f,.044f,Sea,0,0,45,true);
    }
    B.tube(.009f,0,.157f,.031f,.031f,.267f,Iron);
    for (int I=0; I<4; ++I)
        B.tube(.009f,0,.075f+I*.055f,.042f,.042f,.049f,Brass);
    B.ball(.009f,0,.289f,.048f,.049f,.048f,Brass);
    // Letter strokes laid out left-to-right looking back along -X.
    auto Carve=[&](float Y,float Z,float EndY,float EndZ)
    {
        strut(B,.038f,Y,Z,.038f,EndY,EndZ,.009f,Ink);
    };
    Carve(.14f,.125f,.14f,.185f);
    Carve(.14f,.185f,.099f,.125f);
    Carve(.099f,.125f,.099f,.185f);
    for (float Y : {.079f,-.042f,-.102f})
    {
        Carve(Y,.125f,Y,.185f);
        Carve(Y,.125f,Y-.038f,.125f);
    }
    Carve(.079f,.155f,.047f,.155f);
    Carve(.079f,.185f,.041f,.185f);
}

inline void secondPump(Brush& B)
{
    // Leave the original handle and pail clear. Set a smaller pump on
    // the right-hand planks, with a stream falling into a second pail.
    B.box(.079f,.401f,.911f,.451f,.319f,.078f,Fir);
    B.tube(.083f,.399f,.985f,.256f,.256f,.079f,Iron);
    B.tube(.083f,.399f,1.176f,.167f,.167f,.357f,Enamel);
    for (float Z : {1.043f,1.298f,1.362f})
        B.tube(.083f,.399f,Z,.191f,.191f,.034f,Brass);
    B.tube(.083f,.399f,1.439f,.057f,.057f,.138f,Zinc);
    B.tube(.083f,.399f,1.507f,.08f,.08f,.275f,Beam,0,0,90);
    B.tube(.251f,.399f,1.211f,.091f,.091f,.355f,Enamel,0,90);
    B.ball(.429f,.399f,1.211f,.105f,.107f,.104f,Enamel);
    B.tube(.429f,.399f,1.177f,.099f,.099f,.095f,Enamel);
    B.tube(.429f,.399f,1.137f,.114f,.114f,.025f,Brass);
    B.tube(.429f,.399f,1.087f,.031f,.031f,.097f,Sea,0,0,0,true);
    B.tube(.451f,.399f,.964f,.247f,.247f,.196f,Zinc);
    B.tube(.451f,.399f,1.047f,.261f,.261f,.027f,Tin);
    B.tube(.451f,.399f,1.061f,.216f,.216f,.009f,Petrol);
    B.tube(.429f,.399f,1.067f,.094f,.094f,.008f,Sea);
}

inline void reserve(Brush& B)
{
    B.box(.052f,.399f,.92f,.521f,.495f,.083f,Beam);
    B.tube(.052f,.399f,1.175f,.401f,.401f,.448f,Oak);
    for (int I=0; I<12; ++I)
    {
        const float A=30.f*I;
        B.box(.052f+.204f*std::cos(A*Radians),.399f+.204f*std::sin(A*Radians),
              1.175f,.029f,.109f,.44f,I%3==1?Fir:Oak,A);
    }
    for (float Z : {.991f,1.169f,1.364f})
        B.tube(.052f,.399f,Z,.461f,.461f,.047f,Iron);
    B.tube(.052f,.399f,1.403f,.39f,.39f,.025f,Split);
    B.tube(.052f,.399f,1.422f,.103f,.103f,.043f,Beam);
    disc(B,.299f,.399f,1.074f,.097f,.106f,Brass);
    B.tube(.338f,.399f,1.103f,.037f,.037f,.149f,Brass);
    B.box(.338f,.399f,1.181f,.039f,.156f,.031f,Wool);
    B.box(.275f,.399f,1.257f,.026f,.11f,.11f,Enamel,0,0,45);
    B.box(.291f,.399f,1.257f,.012f,.058f,.058f,Paper,0,0,45);
}

inline void lockedTap(Brush& B)
{
    B.tube(.452f,-.164f,1.297f,.162f,.162f,.083f,Iron);
    B.box(.522f,-.164f,1.298f,.122f,.099f,.059f,Rust);
    hoop(B,.582f,-.164f,1.276f,.057f,.023f,Tin,12);
    B.box(.582f,-.164f,1.193f,.084f,.171f,.136f,Iron);
    B.box(.626f,-.164f,1.193f,.031f,.147f,.12f,Brass);
    disc(B,.646f,-.164f,1.209f,.043f,.017f,Ink);
    B.box(.648f,-.164f,1.18f,.019f,.022f,.048f,Ink);
}
} // namespace Keepsakes

inline void site(Brush& B,int Index)
{
    switch (Index)
    {
        case 0: Keepsakes::memorial(B); break;
        case 1: Keepsakes::dispatch(B); break;
        case 2: Keepsakes::luggage(B); break;
        case 3: Keepsakes::radio(B); break;
        default: break;
    }
}

inline void relic(Brush& B,int Index)
{
    switch (Index)
    {
        case 0: Keepsakes::tideBook(B); break;
        case 1: Keepsakes::regulator(B); break;
        case 2: Keepsakes::nameHinge(B); break;
        default: break;
    }
}

// Add to the existing well, sharing its ground point and yaw.
inline void well(Brush& B,int Choice)
{
    switch (Choice)
    {
        case 1: Keepsakes::secondPump(B); break;
        case 2: Keepsakes::reserve(B); break;
        case 3: Keepsakes::lockedTap(B); break;
        default: break;
    }
}
}
