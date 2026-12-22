#pragma once

#include "HouseFronts.h"
#include "MarketLots.h"

// Shop-local trim. +X faces the road, -Y is the door side. Both the old
// flood houses and the upper lanes call this before placing the full lot.
// Keep the stairs, opening and shelf at their shared collision dimensions.
namespace Watch::FrontierDress
{
using namespace Market;
using namespace SurvivorArt::Salvage;

inline unsigned edging(Trade T)
{
    switch(T)
    {
    case Bakery: case Landing: case School: case Infirmary: return Rust;
    case Mail: case Kiln: case Powder: case Clockmaker: case Council: return Ochre;
    case Guard: case Forge: case Gunsmith: case Salvage: return Zinc;
    case Herbarium: case Bathhouse: case Inn: case Tailor: return Petrol;
    default: return T%2 ? Olive : Oak;
    }
}

inline void step(Brush& B,Trade T)
{
    // A boot-polished edge on the stone, with a kink where the corner
    // was rebuilt. Raised details on the walking plane stay below 14 mm.
    const float S=int(T)%2 ? 1.f:-1.f;
    const bool Foundry=T==Forge || T==Kiln || T==Gunsmith || T==Salvage || T==Fuel;
    B.box(2.718f,DoorY-.212f*S,.187f,.054f,1.311f,.067f,Foundry?Iron:Oak);
    B.box(2.701f,DoorY+.668f*S,.185f,.081f,.391f,.071f,Foundry?Zinc:Greywood,0,0,4*S);
    B.box(2.862f,DoorY+.185f*S,.117f,.076f,.885f,.012f,Sap);
    B.box(2.409f,DoorY,Step+.005f,.408f,1.357f,.01f,Foundry?Char:edging(T));
    for(float V:{-1.f,1.f})
    {
        B.box(2.41f,DoorY+.551f*V,Step+.011f,.398f,.071f,.005f,Foundry?Zinc:Canvas);
        B.box(2.217f,DoorY+.789f*V,.44f,.042f,.122f,.044f,Iron);
        // Pegged joint where the hood's diagonal brace enters the post.
        B.box(2.139f,DoorY+.792f*V,1.928f,.139f,.126f,.214f,Char);
        B.tube(2.221f,DoorY+.788f*V,1.916f,.067f,.067f,.064f,Foundry?Tin:Brass,0,90);
    }
    // Years of flood marks cut into each west jamb. Matching rhythm on
    // the old houses and the new workshops, different heights per shop.
    const float Tide=.715f+.053f*(int(T)%7);
    for(int I=0;I<3;++I)
        B.box(2.181f,DoorY-.787f,Tide+.063f*I,.012f,I==2?.098f:.061f,.022f,
              I==2?Sap:Char,0,0,I==2?0.f:-8.f);
}

// Keep the foliage rooted in the planter. A few broad blades and trailing
// runners read through the street haze better than a cloud of tiny petals.
inline void sprig(Brush& B,float X,float Y,float Z,int N,unsigned Bud,float Size)
{
    const float S=N%2 ? 1.f:-1.f;
    const float Tilt=17.f+7.f*(N%4);
    B.ball(X+.036f,Y-.039f*S,Z+.034f,.157f*Size,.081f*Size,.063f*Size,
           Moss,-Tilt*S,36);
    B.ball(X-.016f,Y+.042f*S,Z+.042f,.188f*Size,.08f*Size,.065f*Size,
           Olive,76*S,39);
    B.ball(X+.081f,Y+.018f*S,Z-.012f,.154f*Size,.106f*Size,.067f*Size,
           Petrol,23*S,-37);
    B.ball(X+.028f,Y,Z+.092f*Size,.102f*Size,.116f*Size,.089f*Size,Bud);
    if(N%3==0)
        B.ball(X+.069f,Y-.022f*S,Z+.121f*Size,.059f*Size,.071f*Size,.055f*Size,Brass);
}

inline void vine(Brush& B,float X,float Y,float Z,int N)
{
    const float S=N%2 ? 1.f:-1.f;
    strut(B,X-.04f,Y,Z+.01f,X+.109f,Y+.07f*S,Z-.323f,.022f,Moss);
    for(int J=0;J<4;++J)
    {
        const float D=J%2 ? -S:S;
        B.ball(X+.027f+.035f*J,Y+.018f*J*S+.034f*D,Z-.055f-.081f*J,
               .154f-.016f*J,.074f,.048f,J%2 ? Olive:Moss,38*D,-36);
    }
}

inline void planter(Brush& B,Trade T)
{
    const unsigned Trim=edging(T);
    constexpr float Y=1.111f;
    B.box(2.229f,Y,.965f,.368f,1.283f,.229f,T==Herbarium?Petrol:Oak);
    B.box(2.261f,Y,1.074f,.299f,1.227f,.048f,Char);
    B.box(2.422f,Y,1.019f,.038f,1.336f,.072f,Trim);
    for(float S:{-1.f,1.f})
    {
        B.box(2.267f,Y+.483f*S,.848f,.465f,.068f,.06f,Iron);
        B.box(2.444f,Y+.483f*S,.964f,.045f,.067f,.256f,Zinc);
        strut(B,2.054f,Y+.483f*S,.531f,2.41f,Y+.483f*S,.841f,.064f,Iron);
    }
    for(int I=-3;I<=3;++I)
    {
        const int N=I+3+int(T);
        const unsigned Bud=T==Herbarium || T==Chapel ? (I%2 ? Canvas:0xa993ba) :
            T==Bakery || T==School ? (I%2?Ochre:Sap) : (I%2?0xbc5946:Canvas);
        sprig(B,2.302f+.033f*(N%3),Y+.174f*I,1.083f,N,Bud,.91f+.113f*(N%4));
    }
    vine(B,2.409f,Y-.361f,1.073f,int(T));
    if(T==Herbarium || T==Inn) vine(B,2.401f,Y+.322f,1.067f,int(T)+1);
}

inline void basket(Brush& B,Trade T)
{
    // A split brass pail hangs from a wall bracket over the unused jamb.
    constexpr float X=2.268f,Y=-2.153f;
    const float Z=1.459f+.086f*(int(T)%4);
    B.box(2.076f,Y,2.028f,.145f,.104f,.528f,Beam);
    B.box(2.213f,Y,2.192f,.366f,.077f,.075f,Iron);
    strut(B,2.118f,Y,1.975f,2.264f,Y,2.176f,.044f,Iron);
    for(float S:{-1.f,1.f})
        strut(B,X,Y,2.168f,X,Y+.141f*S,Z+.036f,.018f,Sap);
    B.tube(X,Y,Z-.031f,.294f,.294f,.218f,T==Mail?Petrol:Rust);
    B.tube(X,Y,Z+.063f,.315f,.315f,.039f,Brass);
    B.tube(X,Y,Z-.123f,.306f,.306f,.029f,Iron);
    for(int I=-1;I<=1;++I)
        sprig(B,X+.041f,Y+.099f*I,Z+.082f,int(T)+I+2,I==0?Brass:Canvas,.93f);
    vine(B,X+.132f,Y+.031f,Z+.081f,int(T));
}

// A framed scrap sits beside the light. The wear is on the vertical
// plank edges, with an iron strap and a rivet through the repaired board.
inline void shutter(Brush& B,Trade T)
{
    const bool Left=T==Clockmaker || T==Saddler || T==School || T==Cooper;
    const float Y=Left?.156f:2.096f;
    const unsigned Trim=edging(T);
    for(int I=0;I<3;++I)
    {
        const float H=1.075f-.039f*((I+int(T))%3);
        const float V=Y+.122f*(I-1);
        B.box(2.104f,V,2.214f-H*.5f,.091f,.119f,H,I==1 && int(T)%2 ? Greywood:Trim);
        B.box(2.151f,V-.049f,2.219f-H+.124f,.014f,.016f,.237f+.039f*I,Sap);
    }
    strut(B,2.173f,Y-.156f,1.318f,2.173f,Y+.144f,2.038f,.057f,Oak);
    for(float D:{-1.f,1.f})
    {
        B.box(2.187f,Y,1.692f+D*.362f,.077f,.443f,.07f,Iron);
        B.tube(2.224f,Y-.132f*D,1.693f+D*.362f,.044f,.044f,.021f,Tin,0,90);
    }
}

inline void hood(Brush& B,Trade T)
{
    constexpr float Y=1.112f;
    const bool Cloth=T==Bakery || T==Herbarium || T==School || T==Inn || T==Bathhouse;
    const unsigned Paint=edging(T);
    const float Run=Cloth?.837f:.506f;
    const float Rise=Cloth?.252f:.146f;
    const float End=2.067f+Run;
    const float Low=2.458f-Rise;
    const float Span=std::sqrt(Run*Run+Rise*Rise)+.061f;
    const float Tilt=-std::atan(Rise/Run)/Radians;
    B.box(2.104f,Y,2.428f,.173f,1.838f,.093f,Beam);
    for(float S:{-1.f,1.f})
    {
        const float V=Y+.781f*S;
        strut(B,2.086f,V,1.936f,End-.069f,V,Low-.021f,.063f,Cloth?Fir:Iron);
        strut(B,2.092f,V,2.434f,End,V,Low-.02f,.068f,Beam);
    }
    B.box(End,Y,Low-.019f,.084f,1.783f,.083f,Cloth?Oak:Iron);
    if(Cloth)
    {
        for(int I=-2;I<=2;++I)
        {
            const unsigned Color=I%2 ? Canvas:Paint;
            const float V=Y+.342f*I;
            const float H=.124f+.016f*((I+int(T))%3);
            B.box(2.067f+.5f*Run,V,2.483f-.5f*Rise,Span,.341f,.044f,Color,0,Tilt);
            B.box(End+.034f,V,Low-.5f*H,.039f,.341f,H,Color,0,0,I%2?3.f:-1.f);
            B.box(End+.054f,V,Low-H,.021f,.329f,.032f,I%2?Sap:Paint,0,0,I%2?3.f:-1.f);
        }
        B.box(2.067f+.61f*Run,Y+.52f,2.511f-.61f*Rise,.216f,.169f,.024f,
              T==Inn?Rust:Greywood,0,Tilt);
    }
    else
    {
        B.box(2.067f+.5f*Run,Y,2.483f-.5f*Rise,Span,1.788f,.066f,Paint,0,Tilt);
        for(int I=-2;I<=2;++I)
            B.box(2.067f+.5f*Run,Y+.372f*I,2.526f-.5f*Rise,Span,.029f,.027f,
                  I==1?Rust:Zinc,0,Tilt);
    }
}


// Familiar objects before lettering. Matching barley bundles tie the
// granary to its customer up the hill. Brass service bells are the same
// pattern on the two dispatch rooms and at the clockmaker who casts them.
inline void westJamb(Brush& B,Trade T)
{
    constexpr float Y=-2.134f;
    switch(T)
    {
    case Tailor: case Infirmary: case Herbarium: case Chapel:
    case School: case Survey: case Inn: case Bathhouse:
        basket(B,T);
        return;
    case Grain: case Bakery:
        B.box(2.066f,Y,1.639f,.153f,.217f,.554f,Beam);
        for(int I=-2;I<=2;++I)
        {
            const float H=1.858f-.063f*std::abs(I);
            strut(B,2.163f,Y-.043f*I,1.248f,2.164f,Y+.065f*I,H,.034f,Sap);
            B.ball(2.164f,Y+.083f*I,H+.073f,.085f,.098f,.221f,
                   I%2?Brass:Ochre,0,0,I*12.f);
        }
        for(float Z:{1.443f,1.523f}) B.box(2.167f,Y,Z,.118f,.224f,.046f,Rust);
        return;
    case Mail: case Wireless: case Clockmaker: case Council:
        B.box(2.061f,Y,1.781f,.12f,.229f,.368f,edging(T));
        B.box(2.167f,Y,1.894f,.354f,.083f,.061f,Iron);
        strut(B,2.111f,Y,1.731f,2.286f,Y,1.884f,.038f,Iron);
        B.tube(2.279f,Y,1.785f,.049f,.049f,.211f,Char);
        B.cone(2.279f,Y,1.648f,.273f,.273f,.257f,Brass);
        B.tube(2.279f,Y,1.537f,.287f,.287f,.047f,Brass);
        B.ball(2.279f,Y,1.48f,.113f,.113f,.124f,Iron);
        B.tube(2.279f,Y,1.315f,.023f,.023f,.285f,Sap);
        B.tube(2.279f,Y,1.179f,.045f,.045f,.147f,Oak,0,0,90);
        return;
    case Guard: case Powder: case Bank:
        // A battered ward plate over the bolts of the strong room.
        B.box(2.076f,Y,1.612f,.147f,.478f,.592f,Iron);
        B.box(2.087f,Y,1.394f,.139f,.336f,.336f,Iron,0,0,45);
        B.box(2.144f,Y,1.642f,.067f,.391f,.403f,Zinc);
        for(float S:{-1.f,1.f})
        {
            B.tube(2.164f,Y+.172f*S,1.853f,.046f,.046f,.041f,Tin,0,90);
            strut(B,2.184f,Y+.143f*S,1.724f,2.184f,Y,1.593f,.048f,Brass);
            strut(B,2.181f,Y+.136f*S,1.573f,2.181f,Y,1.445f,.046f,Tin);
        }
        return;
    case Landing: case Saddler: case Cooper:
        B.box(2.095f,Y,1.744f,.221f,.135f,.171f,Beam);
        B.tube(2.202f,Y,1.763f,.066f,.066f,.257f,Iron,0,90);
        hoop(B,2.212f,Y,1.532f,.189f,.065f,T==Saddler?Oak:Sap,10);
        strut(B,2.211f,Y+.173f,1.478f,2.228f,Y+.102f,1.036f,.039f,Sap);
        B.box(2.196f,Y,1.734f,.093f,.104f,.15f,T==Landing?Petrol:Rust);
        return;
    case Relics:
        B.box(2.065f,Y,1.606f,.127f,.402f,.633f,Petrol);
        hoop(B,2.139f,Y,1.616f,.166f,.031f,Brass,10);
        B.box(2.156f,Y,1.607f,.062f,.156f,.156f,Canvas,0,0,45);
        return;
    default:
        // A retired hammer and tongs hang from two protruding pins.
        B.box(2.072f,Y,1.865f,.138f,.512f,.113f,Beam);
        for(float S:{-1.f,1.f})
            B.tube(2.163f,Y+.146f*S,1.866f,.052f,.052f,.167f,Tin,0,90);
        B.box(2.173f,Y-.107f,1.915f,.157f,.235f,.109f,T==Gunsmith?Brass:Iron);
        strut(B,2.18f,Y-.107f,1.911f,2.182f,Y-.172f,1.242f,.064f,Oak);
        for(float S:{-1.f,1.f})
            strut(B,2.184f+.012f*S,Y+.139f+.045f*S,1.92f,
                  2.174f+.011f*S,Y+.112f-.091f*S,1.235f,.036f,Zinc);
        B.tube(2.198f,Y+.13f,1.701f,.067f,.067f,.1f,Brass,0,90);
        return;
    }
}

inline void entry(Brush& B,Trade T)
{
    step(B,T);
    westJamb(B,T);
    if(T<=Guard) return; // Older houses have their own bays and shutters.
    const unsigned Trim=edging(T);
    const bool Flowers=T==Bakery || T==Chapel || T==Herbarium || T==School ||
                       T==Inn || T==Clockmaker || T==Bathhouse;
    if(Flowers) planter(B,T);
    if(T!=Powder && T!=Bank && T!=Herbarium && T!=Chapel && T!=Kiln)
        shutter(B,T);
    if(T!=Bank && T!=Powder && T!=Council && T!=Saddler && T!=Relics)
        hood(B,T);

    // A fanlight below the header, not over the display. The two lower
    // panes remain open for passing orders and seeing the stock.
    for(float S:{-1.f,1.f})
    {
        const float Y=1.139f+.308f*S;
        if(T==Chapel || T==School || T==Council || T==Relics)
            strut(B,2.093f,1.16f,1.83f,2.093f,Y+.164f*S,2.285f,.046f,Fir);
        else
            B.box(2.091f,Y,2.048f,.063f,.034f,.459f,T==Bank?Iron:Oak);
        B.box(2.063f,2.435f*S,.761f,.154f,.182f,.207f,Trim);
        B.box(2.061f,2.435f*S,2.426f,.169f,.193f,.148f,Oak);
        B.tube(2.151f,2.435f*S,2.422f,.068f,.068f,.075f,Iron,0,90);
        if(!Flowers)
            strut(B,2.052f,1.111f+.44f*S,.748f,2.224f,1.111f+.44f*S,1.092f,.064f,Beam);
    }
    B.box(2.089f,1.141f,.421f,.117f,2.521f,.197f,Beam);
    B.box(2.14f,1.228f,.508f,.097f,2.362f,.064f,Fir,0,0,T%2?1.f:-1.f);
    B.box(2.093f,-2.13f,.432f,.124f,.613f,.236f,Oak);
    B.box(2.155f,-2.119f,.481f,.049f,.416f,.157f,T%2?Zinc:Greywood,0,0,6.f);
    if(!Flowers)
    {
        for(int I=0;I<6;++I)
        {
            const float H=.508f-.047f*((int(T)+I*5)%3);
            B.box(2.086f,.564f+.219f*I,1.061f-H*.5f,.063f,.211f,H,I==3?Fir:Trim);
        }
        B.box(2.146f,1.131f,1.032f,.089f,1.466f,.095f,Char);
    }
}

// Side courses are pegged into the upper sill. Repaired corners are
// darker where the old paint still survives below the overhanging panels.
inline void joinery(Brush& B,Trade T,float Eave)
{
    const float H=Eave-2.69f;
    for(float S:{-1.f,1.f})
    {
        // Galvanised straps at the splash line on the long sides.
        B.box(0,2.545f*S,.396f,3.936f,.109f,.168f,T==Bank?Slate:Beam);
        B.box(1.866f,2.551f*S,.7f,.377f,.071f,.174f,Zinc);
        B.box(-2.067f,2.353f*S,2.461f,.174f,.251f,.379f,Fir);
        if(H<1.01f) continue;
        const float Y=1.188f*S;
        const float Z=2.69f+.5f*H;
        const float Pane=.56f*H;
        B.box(0,2.53f*S,Z,.151f,.142f,H,Beam);
        B.box(0,2.537f*S,Eave-.097f,4.339f,.156f,.148f,Fir);
        B.box(2.206f,Y,Z+.5f*Pane+.091f,.265f,1.493f,.098f,Oak);
        B.box(2.334f,Y,Z+.5f*Pane+.116f,.117f,1.566f,.079f,edging(T));
        for(float D:{-1.f,1.f})
        {
            B.box(2.281f,Y+.307f*D,Z,.074f,.044f,Pane+.019f,Beam);
            B.box(2.225f,Y+.521f*D,Z-.5f*Pane-.154f,.313f,.084f,.138f,Beam);
        }
        if(H>2.1f)
        {
            strut(B,2.139f,2.411f*S,Eave-.043f,2.139f,1.914f*S,Eave-.436f,.112f,Beam);
            B.box(2.283f,Y,Z-Pane*.203f,.091f,1.193f,.057f,Beam);
        }
    }
}

inline void flat(Brush& B,Trade T,float Eave)
{
    if(T==Herbarium)
    {
        for(int I=-1;I<=1;++I)
        {
            const float Y=I*1.618f;
            B.box(2.086f,Y,Eave+.866f,.141f,1.644f,.095f,Petrol,0,0,11);
            B.box(1.969f,Y,Eave+.409f,.206f,1.439f,.114f,Beam);
            for(float S:{-1.f,1.f})
                B.box(1.977f,Y+.31f*S,Eave+.634f,.086f,.073f,.413f-.119f*S,Iron);
        }
        return;
    }
    for(int I=-2;I<=2;++I)
        B.box(2.068f,1.18f*I,Eave+.921f,.484f,.629f,.119f,T==Powder?Iron:Slate);
    if(T==Powder)
    {
        // Copper rod and iron downpipe. Stays above the battlement.
        B.tube(1.829f,2.189f,Eave+1.134f,.064f,.064f,2.471f,Brass);
        B.ball(1.829f,2.189f,Eave+2.063f,.17f,.17f,.178f,Brass);
        strut(B,1.829f,2.189f,Eave+1.487f,1.922f,.556f,Eave+.317f,.031f,Zinc);
        strut(B,1.829f,2.189f,Eave+1.487f,-.75f,2.28f,Eave+.299f,.031f,Zinc);
        B.tube(1.843f,2.566f,.5f*Eave,.099f,.099f,Eave,Iron);
    }
    else
    {
        for(float S:{-1.f,1.f})
        {
            B.box(1.816f,2.16f*S,Eave+.654f,.733f,.83f,1.33f,Fieldstone);
            B.box(1.811f,2.175f*S,Eave+1.284f,.882f,.962f,.221f,Slate);
            B.ball(1.811f,2.175f*S,Eave+1.578f,.49f,.49f,.496f,Fieldstone);
        }
    }
}

// One stepped merchant front, built over the old triangular gable at the
// saddler. The shoes here are open at the top to 'hold the little luck left'.
inline void saddler(Brush& B,float Eave,float Peak)
{
    const float Base=Eave-.094f;
    const float Top=Peak+.412f;
    for(int I=-3;I<=3;++I)
    {
        const float Y=I*.687f;
        const float H=Top-Base-.342f*std::abs(I);
        B.box(2.442f,Y,Base+H*.5f,.153f,.689f,H,I%2?Oak:Fir);
        B.box(2.447f,Y,Base+H,.314f,.699f,.131f,Beam);
        B.box(2.536f,Y+.302f,Base+.5f*H,.084f,.074f,H,Beam);
        if(I!=0 && std::abs(I)%2)
            strut(B,2.408f,Y,Base+H-.204f,1.585f,Y,Peak-.626f*std::abs(Y),.088f,Beam);
    }
    B.box(2.336f,0,Base,.449f,4.928f,.202f,Beam);
    B.box(2.546f,0,Base+.203f,.136f,4.843f,.102f,Ochre);
    for(float S:{-1.f,1.f})
    {
        B.box(2.574f,.488f*S,Peak-.296f,.087f,.757f,.717f,Petrol,0,0,45);
        const float Y=.488f*S;
        for(int I=-3;I<=3;++I)
        {
            const float A=I*.574f;
            B.box(2.648f,Y+.269f*std::sin(A),Peak-.306f-.269f*std::cos(A),
                  .101f,.168f,.086f,Brass,0,0,-A/Radians);
        }
    }
}

inline void lantern(Brush& B,Trade T,float Peak)
{
    const bool InnRoof=T==Inn;
    const float X=InnRoof?1.f:.633f;
    const float RoofHalf=InnRoof?.557f:.83f;
    const float Top=Peak+(InnRoof?.647f:.793f);
    B.box(X,0,Peak-.256f,2*RoofHalf,2*RoofHalf,1.019f,Beam);
    B.box(X,0,Peak+.19f,2*RoofHalf+.293f,2*RoofHalf+.293f,.117f,Oak);
    B.box(X,0,.5f*(Peak+.187f+Top),2*RoofHalf,2*RoofHalf,Top-Peak-.176f,
          InnRoof?Wick:Petrol,0,0,0,InnRoof);
    for(float S:{-1.f,1.f})
    {
        for(float V:{-1.f,0.f,1.f})
            B.box(X+RoofHalf*S,V*RoofHalf,.5f*(Peak+.161f+Top),
                  .12f,.124f,Top-Peak-.129f,Beam);
        B.box(X,S*RoofHalf,.5f*(Peak+.161f+Top),.13f,.119f,Top-Peak-.129f,Beam);
    }
    B.box(X,0,Top,2*RoofHalf+.276f,2*RoofHalf+.276f,.153f,Beam);
    if(InnRoof)
    {
        B.cone(X,0,Top+.411f,2.096f,2.096f,.92f,Petrol);
        B.tube(X,0,Top+.965f,.054f,.054f,.946f,Iron);
        B.ball(X,0,Top+1.319f,.174f,.174f,.174f,Brass);
    }
    else
    {
        B.box(X,0,Top+.132f,1.741f,1.749f,.19f,Oak);
        B.box(X,0,Top+.244f,1.496f,1.496f,.171f,Petrol);
        B.box(X,0,Top+.368f,1.287f,1.287f,.153f,Iron);
    }
}

inline void gable(Brush& B,Trade T,float Eave,float Peak)
{
    if(T==Saddler) { saddler(B,Eave,Peak); return; }
    if(T==Inn || T==Council) lantern(B,T,Peak);
    const float Height=Peak-Eave;
    // The sloping ends meet the king post above the horizontal tie.
    for(float S:{-1.f,1.f})
    {
        strut(B,2.161f,S*1.711f,Eave+.016f,2.161f,S*.073f,Peak-.156f,.098f,Beam);
        B.tube(2.266f,1.723f*S,Eave,.084f,.084f,.083f,edging(T),0,90);
        if(Height>1.263f)
            B.box(2.159f,.891f*S,Eave+Height*.301f,.104f,.114f,.602f*Height,Fir);
    }
    if(T==Bakery || T==Kiln || T==Bathhouse || T==Gunsmith)
    {
        const float Z=Eave+.448f*Height;
        B.box(2.238f,0,Z,.161f,.755f,.363f,Char);
        for(int I=-1;I<=1;++I)
            B.box(2.335f,0,Z+.114f*I,.149f,I==0 && T==Kiln?.532f:.803f,.056f,
                  I%2?edging(T):Greywood,0,-19);
    }
    else if(T==Chapel)
    {
        B.tube(2.216f,0,Eave+.789f,1.201f,1.201f,.149f,Char,0,90);
        B.tube(2.302f,0,Eave+.789f,1.064f,1.064f,.068f,Wick,0,90,0,true);
        for(int I=0;I<4;++I)
            B.box(2.353f,0,Eave+.789f,.087f,.068f,1.121f,Beam,0,0,I*45.f);
        hoop(B,2.338f,0,Eave+.789f,.536f,.084f,Oak,16);
        B.tube(2.406f,0,Eave+.789f,.172f,.172f,.053f,Brass,0,90);
    }
}
} // namespace Watch::FrontierDress
