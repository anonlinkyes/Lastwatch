#pragma once

#include "MarketLots.h"
#include "HouseFronts.h"
#include "FrontierDress.h"

// The shops share the same stock of timber and sheet metal as the pump and
// kitchen. A single brush keeps the added walls, tools and painted lettering
// in the existing instanced material groups. All geometry below is local to
// a lot until the last call to Salvage::place.
namespace Watch::MarketArt
{
using namespace Market;
using namespace SurvivorArt::Salvage;

inline unsigned dye(Trade T)
{
    switch(T)
    {
    case Grain: case Bakery: case Kiln: case Cooper: case Saddler: return Ochre;
    case Mail: case Forge: case Powder: case Inn: case Canteen: return Rust;
    case Fuel: case Guard: case Salvage: case Gunsmith: case Wheelwright: return Zinc;
    case Infirmary: case Chapel: case School: case Bathhouse: return Canvas;
    case Herbarium: case Survey: case Landing: case Smokehouse: return Olive;
    default: return Petrol;
    }
}

// Local dimensions shared by the timber backing, mounting hardware and
// painted atlas. The lip of the canopy supports the lower edge of the sign.
inline constexpr float SignWidth=2.08f, SignHeight=.52f;
inline constexpr float StallX=2.524f, StallZ=2.841f, ShopX=3.123f, ShopZ=2.788f;
inline void sign(Brush& B,Trade T,float X,float Y,float Z)
{
    constexpr float W=SignWidth,H=SignHeight;
    B.box(X,Y,Z,.122f,W+.088f,H+.086f,Beam);
    for(float S:{-1.f,1.f})
    {
        B.box(X+.034f,Y,Z+S*(.5f*H+.024f),.129f,W+.084f,.056f,Iron);
        B.box(X+.027f,Y+S*(.5f*W+.024f),Z,.133f,.051f,H+.088f,Oak);
        B.box(X-.082f,Y+S*.823f,Z-.025f,.087f,.091f,H+.159f,Iron);
        strut(B,X-.097f,Y+.823f*S,Z+.132f,X-.51f,Y+.823f*S,Z-.21f,.06f,Iron);
        for(float V:{-1.f,1.f})
        {
            B.box(X+.076f,Y+S*1.008f,Z+.25f*V,.028f,.135f,.087f,dye(T));
            for(float A:{.973f,1.043f})
                B.tube(X+.094f,Y+S*A,Z+.25f*V,.022f,.022f,.019f,Brass,0,90);
        }
    }
}

inline void porch(Brush& B,Trade T)
{
    const unsigned Paint=dye(T);
    B.box(2.36f,DoorY,.1f,.676f,1.726f,.2f,Slate);
    B.box(2.389f,DoorY,Step-.019f,.701f,1.766f,.038f,Fieldstone);
    B.box(2.829f,DoorY,.059f,.29f,1.853f,.118f,Greywood);
    B.box(DoorX,DoorY,Floor-.014f,.202f,1.492f,.042f,Oak);
    for(float S:{-1.f,1.f})
    {
        const float Y=DoorY+S*(DoorHalf+.066f);
        B.box(2.037f,Y,1.371f,.242f,.131f,2.269f,Beam);
        B.box(2.162f,Y,1.295f,.032f,.102f,2.156f,Paint);
        B.box(2.157f,Y,.427f,.107f,.152f,.254f,Zinc);
        strut(B,2.131f,Y,1.941f,2.84f,Y,2.456f,.089f,Fir);
        B.box(2.561f,Y,2.505f,1.161f,.106f,.093f,Beam,0,-7);
    }
    B.box(2.052f,DoorY,2.538f,.263f,1.759f,.158f,Fir);
    // Fold the iron-bound leaf back against the inner west wall. Its edge
    // and latch sit outside the sightline from the street to the counter.
    B.box(1.195f,-2.306f,1.391f,1.398f,.057f,2.042f,Paint);
    for(int I=1;I<=4;++I)
        B.box(.496f+.28f*I,-2.267f,1.392f,.014f,.027f,2.028f,Beam);
    for(float Z:{.637f,2.142f})
    {
        B.box(1.184f,-2.235f,Z,1.381f,.066f,.108f,Beam);
        B.box(1.599f,-2.185f,Z,.667f,.044f,.075f,Iron);
    }
    strut(B,.617f,-2.224f,2.112f,1.786f,-2.224f,.702f,.074f,Oak);
    B.tube(.647f,-2.159f,1.311f,.089f,.089f,.16f,Brass,0,0,90);
    B.box(2.537f,DoorY,2.601f,1.264f,2.153f,.066f,Paint,0,-7);
    B.box(2.892f,DoorY+.4f,2.586f,.52f,.873f,.043f,Zinc,0,-7);
    sign(B,T,ShopX,DoorY,ShopZ);
    FrontierDress::entry(B,T);
}

// The side light is a hole between boards and a timber sash. There is
// no painted pane facing the street and no false wall behind the opening.
inline void light(Brush& B,int N,float S)
{
    const float Y=2.485f*S;
    for(float D:{-1.f,1.f})
    {
        B.box(.715f*D,Y,1.625f,.085f,.224f,1.185f,Beam);
        B.box(0,Y,1.625f+D*.568f,1.532f,.244f,.101f,Oak);
        B.box(.237f*D,Y,1.625f,.034f,.069f,1.116f,Beam);
    }
    B.box(0,Y,1.665f,1.408f,.077f,.054f,Beam);
    B.box(0,Y+.099f*S,1.004f,1.612f,.329f,.068f,Fir);
    if((N+(S>0?1:0))%3==0)
    {
        B.box(-.973f,Y+.093f*S,1.569f,.424f,.09f,1.05f,N%2 ? Petrol:Rust);
        B.box(-.978f,Y+.147f*S,1.531f,.384f,.042f,.091f,Oak,0,12);
    }
}

// Lighter upper storeys rest on the braces of the new district. Structural
// posts stay inside the same footprint across the different shop profiles.
inline void shell(Brush& B,const Lot& L)
{
    const int N=int(L.Sign);
    const unsigned Paint=dye(L.Sign);
    const Trade T=L.Sign;
    // Timber frame, coloured lime infill. Keep different quarters legible
    // by their wash as the player rounds the back of a shop.
    const unsigned Wood=T==Chapel || T==School || T==Council ? 0xd1be97 :
        T==Survey || T==Relics || T==Clockmaker ? 0x8c9c99 :
        T==Bakery || T==Kiln || T==Inn ? 0xc78863 :
        T==Herbarium || T==Bathhouse ? 0x97a58c :
        T==Gunsmith || T==Salvage || T==Powder ? Greywood : 0xd0ae82;
    B.box(0,0,.162f,4.18f,5.08f,.324f,Slate);
    B.box(-2.f,0,1.489f,.133f,4.987f,2.382f,Wood);
    const float A=DoorY-DoorHalf, D=DoorY+DoorHalf;
    B.box(2.f,(-2.48f+A)*.5f,1.489f,.13f,A+2.48f,2.382f,Wood);
    B.box(2.f,(D+.48f)*.5f,1.489f,.13f,.48f-D,2.382f,Wood);
    B.box(2.f,2.11f,1.489f,.13f,.74f,2.382f,Wood);
    B.box(2.f,1.11f,.723f,.13f,1.267f,.856f,Wood);
    B.box(2.f,.01f,2.565f,.134f,3.511f,.23f,Wood);
    // The front light remains open to the room above the stock.
    B.box(1.851f,1.113f,1.118f,.814f,1.437f,.119f,Sap);
    B.box(1.736f,1.113f,.699f,.485f,1.268f,.8f,Beam);
    B.box(2.075f,1.113f,1.81f,.091f,1.382f,.06f,Beam);
    B.box(2.065f,1.16f,1.71f,.071f,.05f,1.202f,Beam);
    B.box(2.143f,1.113f,2.304f,.308f,1.533f,.081f,Paint,0,-7);
    for(float S:{-1.f,1.f})
    {
        B.box(2.063f,1.113f+S*.64f,1.703f,.163f,.093f,1.213f,Beam);
        B.box(0,S*2.48f,.686f,4.066f,.128f,.794f,Wood);
        B.box(0,S*2.48f,2.419f,4.066f,.128f,.535f,Wood);
        for(float E:{-1.f,1.f})
        {
            B.box(1.378f*E,S*2.48f,1.622f,1.317f,.128f,1.102f,Wood);
            B.box(1.986f*E,2.455f*S,1.492f,.191f,.198f,2.439f,Beam);
            B.box(1.986f*E,2.455f*S,.495f,.197f,.212f,.354f,Fieldstone);
            strut(B,.794f*E,S*2.553f,.416f,1.986f*E,S*2.553f,2.54f,.111f,Beam);
        }
        light(B,N,S);
        B.box(2.066f*S,0,2.595f,.185f,5.35f,.174f,Beam);
        B.box(0,2.508f*S,2.561f,4.275f,.154f,.124f,Oak);
        B.box(-2.092f,1.201f*S,1.461f,.094f,2.921f,.153f,Beam,0,0,S*43);
    }
    B.box(-2.079f,0,1.472f,.118f,.123f,2.247f,Beam);
    B.box(0,0,2.699f,4.252f,5.278f,.104f,Beam);
}

inline void stacks(Brush& B,float X,float Y,float Peak,bool Brick,int Count)
{
    for(int J=0;J<Count;++J)
    {
        const float Z=Peak-.27f*J;
        const float D=Y+.57f*J;
        if(Brick)
        {
            B.box(X,D,Z-.828f,.514f,.471f,2.597f,Rust);
            for(float S:{-.22f,.37f}) B.box(X,D,Z+S,.581f,.558f,.124f,Fieldstone);
            B.box(X,D,Z+.54f,.638f,.593f,.147f,Slate);
        }
        else
        {
            B.tube(X,D,Z-.468f,.251f,.251f,2.608f,Iron);
            B.tube(X,D,Z+.361f,.323f,.323f,.121f,Zinc);
            B.cone(X,D,Z+.931f,.533f,.533f,.262f,Tin);
        }
    }
}

inline void face(Brush& B,float X,float Y,float Z,float Size)
{
    B.tube(X,Y,Z,Size,Size,.176f,Char,0,90);
    B.tube(X+.089f,Y,Z,.902f*Size,.902f*Size,.064f,Canvas,0,90);
    for(int H=0;H<12;++H)
    {
        const float A=H*30.f*Radians;
        B.box(X+.132f,Y+.355f*Size*std::sin(A),Z+.355f*Size*std::cos(A),
              .031f,.035f,H%3==0 ? .151f:.087f,Iron,0,0,30.f*H);
    }
    // The minute hand still rests at the moment the two bells crossed.
    strut(B,X+.162f,Y,Z,X+.162f,Y-.231f*Size,Z+.09f*Size,.056f,Iron);
    strut(B,X+.17f,Y,Z,X+.17f,Y+.111f*Size,Z+.386f*Size,.046f,Iron);
    B.tube(X+.191f,Y,Z,.102f,.102f,.077f,Brass,0,90);
}

inline void crest(Brush& B,Trade T,float Peak)
{
    switch(T)
    {
    case Gunsmith: case Bakery: case Kiln: case Inn:
        stacks(B,-.57f,-1.294f,Peak,T!=Gunsmith,T==Kiln?3:T==Bakery?2:1);
        break;
    case Bathhouse:
        B.box(-.312f,.52f,Peak-.57f,1.82f,1.61f,1.38f,Beam);
        B.tube(-.312f,.52f,Peak+.47f,1.4f,1.4f,1.41f,Petrol);
        for(float H:{.072f,.996f})
            B.tube(-.312f,.52f,Peak+H,1.451f,1.451f,.111f,Iron);
        B.cone(-.312f,.52f,Peak+1.34f,1.704f,1.704f,.39f,Zinc);
        stacks(B,.571f,-1.5f,Peak,false,2);
        break;
    case Chapel: case Clockmaker:
    {
        const bool Chime=T==Chapel;
        B.box(1.126f,0,Peak-.45f,1.643f,1.845f,1.516f,Beam);
        for(float S:{-1.f,1.f})
        {
            B.box(1.123f,0,Peak+.875f+S*.878f,1.992f,2.134f,.19f,Fir);
            for(float E:{-1.f,1.f})
                B.box(1.121f+S*.72f,.826f*E,Peak+.901f,.194f,.176f,1.74f,Oak);
        }
        B.cone(1.123f,0,Peak+2.533f,2.834f,2.834f,1.664f,Petrol);
        B.tube(1.123f,0,Peak+3.32f,.079f,.079f,1.29f,Brass);
        B.ball(1.123f,0,Peak+4.014f,.284f,.284f,.316f,Brass);
        if(Chime)
        {
            B.tube(1.123f,0,Peak+1.328f,.29f,.29f,.703f,Iron);
            B.cone(1.123f,0,Peak+1.016f,1.067f,1.067f,1.076f,Brass);
            B.tube(1.123f,0,Peak+.54f,1.152f,1.152f,.12f,Brass);
            B.ball(1.123f,0,Peak+.404f,.236f,.236f,.291f,Iron);
        }
        else
        {
            B.box(1.123f,0,Peak+.901f,1.438f,1.634f,1.604f,Petrol);
            face(B,1.953f,0,Peak+.91f,1.473f);
        }
        break;
    }
    case Survey: case Relics:
        B.box(-.479f,.36f,Peak-.519f,1.969f,1.896f,1.348f,Zinc);
        B.tube(-.434f,.34f,Peak+.132f,1.829f,1.829f,.202f,Iron);
        if(T==Survey)
        {
            B.ball(-.454f,.34f,Peak+.296f,1.695f,1.695f,1.312f,Petrol);
            B.tube(.159f,.34f,Peak+.805f,.393f,.393f,2.06f,Brass,0,28);
            B.tube(1.014f,.34f,Peak+1.255f,.557f,.557f,.223f,Beam,0,28);
            B.tube(1.129f,.34f,Peak+1.316f,.418f,.418f,.061f,Iron,0,28);
        }
        else
        {
            hoop(B,-.32f,.084f,Peak+.964f,.781f,.094f,Brass,14);
            hoop(B,-.468f,.642f,Peak+1.17f,.924f,.084f,Petrol,16);
            B.ball(-.414f,.37f,Peak+1.08f,.345f,.345f,.345f,Wick,0,0,0,true);
        }
        break;
    case Cooper: case Salvage:
        B.box(.642f,.126f,Peak-.29f,.264f,.273f,2.14f,Beam);
        B.box(1.98f,.126f,Peak+.498f,3.228f,.176f,.18f,Fir,0,3);
        strut(B,.642f,.126f,Peak-.56f,2.092f,.126f,Peak+.52f,.151f,Beam);
        B.tube(3.349f,.126f,Peak+.565f,.441f,.441f,.186f,Iron,0,0,90);
        B.tube(3.488f,.126f,Peak-.234f,.038f,.038f,1.562f,Sap);
        hoop(B,3.488f,.126f,Peak-1.154f,.142f,.051f,Iron,8);
        break;
    case School: case Council: case Saddler:
        B.tube(.633f,0,Peak+.386f,.05f,.05f,2.862f,Iron);
        B.box(.643f,0,Peak+1.48f,.072f,1.533f,.084f,Brass);
        B.box(.643f,-.61f,Peak+1.46f,.081f,.391f,.355f,Rust,0,0,-7);
        B.box(.643f,.717f,Peak+1.479f,.069f,.228f,.231f,Brass,0,0,45);
        break;
    default: break;
    }
}

inline void loft(Brush& B,Trade T,float Eave)
{
    const unsigned Paint=dye(T);
    const bool Plaster=T==Chapel || T==Inn || T==Council || T==School;
    const float H=Eave-2.69f;
    const float Z=2.69f+H*.5f;
    const unsigned White=Plaster ? 0xd1be97 : T==Bank ? Fieldstone : T==Relics ? 0x8c9c99 : Greywood;
    B.box(0,0,Z,4.218f,5.046f,H,White);
    if(H<1.01f) return;
    B.box(0,0,2.83f,4.677f,5.54f,.217f,Beam);
    const float Window=H*.56f;
    for(float S:{-1.f,1.f})
    {
        for(float Q:{-1.f,1.f})
        {
            B.box(2.115f*S,2.477f*Q,Z,.153f,.188f,H,Beam);
            strut(B,.059f*S,2.554f*Q,2.85f,2.071f*S,2.554f*Q,Eave-.085f,.129f,Beam);
            B.box(1.971f*S,2.33f*Q,2.531f,.12f,.144f,.803f,Beam,0,-S*42);
        }
        const float Y=S*1.188f;
        B.box(2.166f,Y,Z,.099f,1.337f,Window+.181f,Char);
        B.box(2.236f,Y,Z,.083f,1.136f,Window,
              T==Powder || (T==Salvage && S<0) ? Zinc : Wick,
              0,0,0,T!=Powder && !(T==Salvage && S<0));
        B.box(2.316f,Y,Z,.098f,.073f,Window+.073f,Beam);
        B.box(2.335f,Y,Z+.1f,.074f,1.202f,.073f,Beam);
        B.box(2.248f,Y,Z-Window*.5f-.059f,.379f,1.536f,.121f,Fir);
        if(Plaster)
        {
            B.box(2.19f,Y+S*.85f,Z,.087f,.298f,Window+.139f,Paint==Canvas?Rust:Paint);
            B.box(2.24f,Y+S*.85f,Z+.08f,.066f,.354f,.069f,Oak,0,0,9*S);
        }
    }
    B.box(2.138f,0,Z,.173f,.164f,H,Beam);
    if(T==Inn || T==Council)
    {
        B.box(2.523f,0,2.819f,1.063f,4.994f,.184f,Oak);
        for(int P=-4;P<=4;++P)
            B.box(2.942f,P*.594f,3.204f,.114f,.116f,.771f,Beam);
        B.box(2.953f,0,3.576f,.176f,4.996f,.122f,Fir);
        for(float S:{-1.f,1.f})
            B.box(2.952f,1.336f*S,3.244f,.147f,1.246f,.544f,S<0?Petrol:Rust);
    }
}

inline void roofline(Brush& B,Trade T)
{
    const int N=int(T);
    const bool Short=T==Kiln || T==Powder || T==Saddler || T==Salvage;
    const bool High=T==Inn || T==Chapel || T==Council || T==Bank;
    const float Eave=(Short ? 3.04f:High ? 5.34f:4.24f)+.183f*(N%4);
    const float Slope=(T==Chapel ? .886f : .377f+.083f*(N%4));
    const float Peak=Eave+2.53f*Slope;
    const unsigned TinRoof=N%4==3 ? Rust:N%4==1 ? Zinc:Petrol;
    loft(B,T,Eave);
    FrontierDress::joinery(B,T,Eave);
    if(T==Bank || T==Powder || T==Herbarium)
    {
        B.box(0,0,Eave+.022f,4.607f,5.599f,.184f,Zinc);
        B.box(0,0,Eave+.211f,4.326f,5.13f,.236f,Beam);
        if(T==Herbarium)
        {
            // Three south-facing roof lights keep the winter herbs alive.
            for(int I=-1;I<=1;++I)
            {
                const float Y=I*1.618f;
                B.box(0,Y,Eave+.539f,3.897f,1.388f,.602f,Olive);
                B.box(1.928f,Y,Eave+.615f,.074f,1.286f,.411f,Wick,0,0,0,true);
                B.box(0,Y,Eave+.864f,4.257f,1.588f,.113f,Tin,0,0,11);
            }
        }
        else
        {
            for(int I=-2;I<=2;++I)
                B.box(2.062f,1.18f*I,Eave+.538f,.362f,.522f,.716f,T==Bank ? Fieldstone:Greywood);
            B.box(2.234f,0,Eave+.375f,.247f,4.941f,.494f,Slate);
            if(T==Bank) face(B,2.413f,0,Eave+.49f,1.11f);
        }
        FrontierDress::flat(B,T,Eave);
        return;
    }
    const float Run=std::sqrt(1+Slope*Slope);
    const float Tilt=std::atan(Slope)/Radians;
    for(float S:{-1.f,1.f})
    {
        B.box(0,S*1.429f,Peak-1.429f*Slope,4.772f,2.878f*Run,.119f,TinRoof,0,0,S*Tilt);
        B.box(0,S*2.824f,Peak-2.824f*Slope-.031f,4.947f,.187f,.156f,Beam);
        for(int K=-2;K<=2;++K)
            B.box(K*1.049f,S*1.418f,Peak-1.418f*Slope+.066f,
                  .071f,2.869f*Run,.082f,K==1 ? Greywood : Iron,0,0,S*Tilt);
        B.box(2.384f,S*1.426f,Peak-1.426f*Slope,.161f,2.988f*Run,.186f,Oak,0,0,S*Tilt);
        B.box(-2.354f,S*1.426f,Peak-1.426f*Slope,.11f,2.988f*Run,.157f,Beam,0,0,S*Tilt);
        B.box(.244f*S,S*1.669f,Peak-1.669f*Slope+.113f,.762f,1.14f,.044f,
              S>0?Zinc:Rust,0,0,S*Tilt);
    }
    // Sloping cladding closes both end triangles. Half-width board caps
    // follow the underside of the roof, with a batten along every seam.
    for(int I=-6;I<=6;++I)
    {
        const float Y=.391f*I;
        const float H=(2.58f-std::abs(Y))*Slope;
        B.box(0,Y,Eave+.5f*H,4.226f,.394f,H,I%3==1 ? Fir:Oak);
    }
    B.box(2.14f,0,Eave+.5f*(Peak-Eave),.142f,.163f,Peak-Eave,Beam);
    B.box(2.166f,0,Eave,.19f,5.531f,.171f,Beam);
    B.box(0,0,Peak+.032f,4.951f,.232f,.186f,Iron);
    if(T==Gunsmith || T==Inn || T==School)
        B.box(2.191f,0,Eave+.57f,.135f,.647f,.647f,dye(T),0,0,45);
    crest(B,T,Peak);
    FrontierDress::gable(B,T,Eave,Peak);
}

inline void jar(Brush& B,float X,float Y,float Z,float H,unsigned Finish)
{
    B.tube(X,Y,Z+.332f*H,H*.526f,H*.526f,H*.664f,Finish);
    B.ball(X,Y,Z+.651f*H,H*.527f,H*.527f,H*.298f,Finish);
    B.tube(X,Y,Z+.835f*H,H*.241f,H*.241f,H*.302f,Finish);
    B.tube(X,Y,Z+.947f*H,H*.302f,H*.302f,H*.098f,Sap);
    B.tube(X,Y,Z+.393f*H,H*.536f,H*.536f,H*.183f,Canvas);
}

inline void letter(Brush& B,float X,float Y,float Z,float Tilt)
{
    const auto First=B.pieces.size();
    B.box(0,0,Z,.266f,.343f,.042f,Canvas);
    B.box(0,0,Z+.024f,.263f,.035f,.01f,Rust);
    B.tube(.037f,0,Z+.035f,.069f,.069f,.019f,Ochre);
    place(B,First,X,Y,Tilt);
}

inline void cask(Brush& B,float X,float Y,float Z,float H)
{
    B.tube(X,Y,Z+.5f*H,.737f*H,.737f*H,H,Oak);
    B.tube(X,Y,Z+.465f*H,.797f*H,.797f*H,.567f*H,Fir);
    for(float K:{.088f,.345f,.67f,.894f})
    {
        const float W=(K<.15f || K>.81f ? .762f:.823f)*H;
        B.tube(X,Y,Z+K*H,W,W,.063f*H,Iron);
    }
    B.tube(X,Y,Z+H,.661f*H,.661f*H,.027f,Greywood);
}

inline void map(Brush& B,bool Chalk)
{
    B.box(-1.901f,0,1.876f,.049f,1.652f,1.114f,Beam);
    B.box(-1.86f,0,1.876f,.026f,1.567f,1.037f,Chalk ? Iron : Canvas);
    if(Chalk)
    {
        hoop(B,-1.828f,.119f,1.856f,.328f,.024f,Ash,12);
        hoop(B,-1.819f,-.217f,1.948f,.276f,.023f,Sap,12);
        for(int I=0;I<3;++I)
            B.box(-1.83f,.615f,1.683f+I*.084f,.024f,.153f-.027f*I,.022f,Sap);
        B.box(-1.81f,.337f,1.381f,.128f,.677f,.038f,Fir);
        B.box(-1.781f,.485f,1.413f,.023f,.131f,.026f,Canvas);
    }
    else
    {
        const float Road[]={.051f,.188f,.153f,.116f,-.07f,-.251f,-.197f,.134f};
        for(int I=0;I<7;++I)
        {
            const float Y=I*.209f-.731f;
            strut(B,-1.837f,Y,1.864f+Road[I],-1.837f,Y+.209f,
                  1.864f+Road[I+1],.033f,Petrol);
            if(I%2==0) B.box(-1.819f,Y+.137f,1.978f+Road[I],
                              .018f,.102f,.095f,Rust,0,0,45);
        }
        for(float S:{-1.f,1.f})
            B.tube(-1.803f,S*.69f,2.315f,.067f,.067f,.081f,Brass,0,90);
        B.box(-1.829f,-.517f,1.476f,.019f,.33f,.027f,Beam);
    }
}

inline void firebox(Brush& B,bool Oven)
{
    B.box(-1.604f,-1.474f,1.034f,.621f,1.031f,1.396f,Oven ? Fieldstone:Iron);
    B.box(-1.284f,-1.474f,1.082f,.082f,.796f,.61f,Char);
    B.box(-1.266f,-1.474f,.668f,.131f,.87f,.084f,Greywood);
    for(int I=0;I<7;++I)
    {
        const float H=.168f+.062f*((I*5)%4);
        B.box(-1.233f,-1.779f+.099f*I,.781f+.5f*H,.027f,.091f,H,
              I%2 ? Rust:Wick,0,0,-3.f+I,I%2==0);
    }
    B.tube(-1.628f,-1.457f,2.173f,.244f,.244f,1.12f,Zinc);
    B.tube(-1.628f,-1.457f,2.23f,.278f,.278f,.069f,Iron);
    B.box(-1.589f,-1.474f,1.692f,.704f,1.117f,.127f,Oven ? Oak:Zinc);
}

inline void scope(Brush& B,float X,float Y,float Z)
{
    B.tube(X,Y,Z+.177f,.362f,.362f,.354f,Zinc);
    B.tube(X,Y,Z+.375f,.396f,.396f,.064f,Brass);
    B.tube(X,Y,Z+.441f,.226f,.226f,.131f,Beam);
    B.tube(X,Y,Z+.621f,.164f,.164f,1.127f,Iron,-90,17);
    B.tube(X,Y-.474f,Z+.766f,.225f,.225f,.162f,Brass,-90,17);
    B.tube(X,Y+.46f,Z+.482f,.208f,.208f,.157f,Oak,-90,17);
}

// Each counter has a particular task in progress. Keep the goods out of the
// walkable centre and the shared DeskX, DeskY position on the visible bench.
inline void work(Brush& B,Trade T)
{
    constexpr float X=-1.541f, Z=1.142f;
    switch(T)
    {
    case Grain:
        B.tube(X,0,1.711f,.057f,.057f,1.131f,Iron);
        B.box(X,0,2.087f,.061f,1.33f,.058f,Brass,0,0,7);
        B.tube(X,0,1.189f,.398f,.398f,.087f,Iron);
        for(float S:{-1.f,1.f})
        {
            B.tube(X,.517f*S,1.893f-.063f*S,.019f,.019f,.414f,Brass);
            B.ball(X,.517f*S,1.675f-.063f*S,.457f,.439f,.079f,Brass);
        }
        B.ball(X,.517f,1.649f,.371f,.371f,.106f,Sap);
        for(int I=0;I<2;++I)
        {
            B.ball(-1.56f,1.174f+I*.521f,.773f,.642f,.518f,.926f,Canvas);
            B.tube(-1.56f,1.174f+I*.521f,1.174f,.247f,.243f,.127f,Olive);
        }
        break;
    case Mail:
        B.box(-1.884f,0,1.848f,.091f,2.059f,1.218f,Char);
        for(int Row=0;Row<4;++Row)
            B.box(-1.71f,0,1.268f+.377f*Row,.436f,2.112f,.055f,Oak);
        for(int Col=-3;Col<=3;++Col)
            B.box(-1.698f,.327f*Col,1.84f,.366f,.05f,1.157f,Fir);
        for(int I:{0,1,5,8,9,10,13,16})
            B.box(-1.658f,(I%6-2.5f)*.327f,1.347f+(I/6)*.377f,.3f,.242f,.114f,
                  I==13?Rust:Canvas,0,0,I%2 ? -6.f:0.f);
        for(int I=0;I<3;++I) letter(B,-1.382f,-.528f+I*.473f,1.169f,I*9.f-12);
        break;
    case Fuel:
        firebox(B,false);
        for(int I=-2;I<=2;++I)
        {
            B.tube(X,.27f*I,1.246f,.196f,.196f,.489f,Beam,0,90);
            B.tube(X+.25f,.27f*I,1.246f,.152f,.152f,.024f,Split,0,90);
        }
        for(int I=0;I<3;++I)
            B.tube(X,-.263f+I*.266f,1.411f,.196f,.196f,.458f,Oak,0,90);
        break;
    case Wireless:
        B.box(-1.596f,.078f,1.418f,.515f,1.212f,.547f,Petrol);
        B.box(-1.316f,.252f,1.431f,.059f,.721f,.416f,Iron);
        for(int I=0;I<5;++I)
            B.box(-1.272f,.246f,1.267f+.076f*I,.047f,.655f,.03f,Zinc);
        B.box(-1.313f,-.303f,1.547f,.097f,.309f,.119f,Wick,0,0,0,true);
        for(float S:{-1.f,1.f})
        {
            B.tube(-1.274f,-.311f+S*.091f,1.326f,.119f,.119f,.116f,Brass,0,90);
            strut(B,X,.068f+S*.419f,1.638f,X,.068f+S*.727f,2.353f,.02f,Tin);
        }
        letter(B,-1.444f,-.735f,1.167f,-24.f);
        break;
    case Tailor: case Saddler:
        B.box(X,.211f,1.203f,.467f,.988f,.106f,Beam);
        B.box(X,.492f,1.454f,.242f,.228f,.504f,Iron);
        B.box(X,.153f,1.677f,.236f,.84f,.172f,Iron);
        B.tube(X,-.183f,1.487f,.041f,.041f,.404f,Tin);
        B.tube(X,.643f,1.678f,.315f,.315f,.072f,Brass,0,0,90);
        B.box(-1.397f,-.119f,1.275f,.397f,.344f,.035f,T==Tailor ? Rust:Oak);
        for(int I=0;I<2;++I)
        {
            B.tube(X,-.489f-I*.219f,1.289f,.148f,.148f,.276f,I ? Olive:Rust);
            B.tube(X,-.489f-I*.219f,1.437f,.182f,.182f,.037f,Sap);
        }
        if(T==Saddler)
        {
            B.box(-1.602f,-1.394f,1.03f,.334f,.829f,1.395f,Beam);
            B.ball(-1.602f,-1.394f,1.773f,.657f,1.094f,.32f,Oak);
            B.box(-1.31f,-1.394f,1.51f,.098f,.633f,.617f,Ochre);
            hoop(B,-1.232f,-1.394f,1.098f,.156f,.032f,Iron,8);
        }
        break;
    case Landing: case Herbarium:
        B.box(-1.714f,0,2.382f,.299f,2.402f,.062f,Fir);
        for(int I=-2;I<=2;++I)
        {
            const float Y=I*.433f, H=2.157f-.111f*(I%2);
            B.tube(-1.614f,Y,2.257f,.029f,.028f,.239f-.199f*(I%2),Sap);
            B.box(-1.618f,Y,H,.05f,.156f,.156f,Brass,0,0,45);
            if(T==Landing)
            {
                B.ball(-1.616f,Y,H-.313f,.174f,.262f,.588f,Tin,0,0,I*5.f);
                B.tube(-1.533f,Y,H-.488f,.043f,.043f,.028f,Char,0,90);
            }
            else
            {
                B.ball(-1.643f,Y-.058f,H-.216f,.161f,.148f,.488f,Moss,0,0,19);
                B.ball(-1.63f,Y+.078f,H-.193f,.145f,.146f,.38f,Olive,0,0,-24);
                B.ball(-1.612f,Y,H-.255f,.189f,.107f,.409f,I==1 ? Rust:Petrol);
            }
        }
        if(T==Herbarium) for(int I=-2;I<=2;++I)
            jar(B,X,.287f*I,Z,.264f+.045f*(I+2),I%2 ? Petrol:Ochre);
        else B.box(X,.073f,1.193f,.287f,1.171f,.083f,Sap,6);
        break;
    case Forge:
        firebox(B,false);
        B.box(X,0,1.229f,.476f,.665f,.181f,Iron);
        B.box(X,0,1.393f,.363f,.482f,.227f,Iron);
        B.box(X,-.06f,1.541f,.423f,1.058f,.204f,Zinc);
        B.cone(X,.633f,1.552f,.253f,.253f,.537f,Zinc,0,0,90);
        B.tube(-1.301f,-.33f,1.689f,.061f,.061f,.589f,Oak,0,0,68);
        B.box(-1.317f,-.054f,1.778f,.158f,.169f,.286f,Iron,0,0,11);
        break;
    case Infirmary:
        B.box(-1.904f,0,1.963f,.078f,1.536f,.925f,Canvas);
        B.box(-1.846f,0,1.963f,.061f,.213f,.721f,Rust);
        B.box(-1.837f,0,1.963f,.064f,.721f,.213f,Rust);
        for(int I=-1;I<2;++I) jar(B,X,.494f+.165f*I,Z,.297f+.065f*I,Petrol);
        for(int I=0;I<3;++I) B.box(X,-.413f,1.203f+I*.109f,.404f,.679f,.098f,I==1?Rust:Canvas,I*4.f);
        break;
    case Guard: case Gunsmith:
        B.box(-1.895f,0,1.879f,.066f,2.192f,1.071f,Beam);
        if(T==Gunsmith)
        {
            // Racks face the aisle. The two weapons in them are actual
            // assemblies from the player's workshop (WatchLettering.cpp).
            for(int I=0;I<2;++I)
            {
                const float H=1.697f+.419f*I;
                for(float Y:{-.308f,.178f})
                {
                    const float D=Y<0?.081f:.04f;
                    B.box(-1.818f,Y,H-D,.107f,.038f,.185f,Iron);
                    B.box(-1.735f,Y,H-D,.246f,.048f,.045f,Brass);
                    B.box(-1.609f,Y,H-D+.045f,.028f,.048f,.111f,Iron,0,6);
                    B.tube(-1.758f,Y,H-D+.018f,.052f,.052f,.047f,Oak,0,0,90);
                }
                for(float S:{-1.f,1.f})
                {
                    B.box(-1.844f,S*.793f,H-.026f,.052f,.342f,.166f,Petrol);
                    B.box(-1.812f,S*.793f,H-.026f,.029f,.297f,.122f,Brass);
                    for(int J=0;J<3;++J)
                        B.box(-1.792f,S*.793f+.019f*J,H+.007f-.032f*J,.012f,.192f-.04f*J,.011f,Beam);
                }
            }
            B.box(-1.47f,0,1.176f,.328f,1.248f,.054f,Petrol);
            B.tube(-1.422f,.214f,1.237f,.079f,.079f,.778f,Tin,0,0,90);
            for(int I=0;I<4;++I)
                B.tube(-1.428f,-.526f+I*.076f,1.268f,.047f,.047f,.143f,Brass);
        }
        else
        {
            for(float S:{-1.f,1.f})
            {
                B.box(-1.774f,S*.293f,1.808f,.063f,.103f,1.293f,Tin,0,0,S*31);
                B.box(-1.704f,S*.311f,1.83f,.053f,.435f,.096f,Brass,0,0,S*31);
            }
            B.tube(-1.589f,0,1.901f,.603f,.603f,.194f,Petrol,0,90);
            B.tube(-1.479f,0,1.901f,.166f,.166f,.078f,Brass,0,90);
            letter(B,X,-.35f,1.174f,8);
        }
        break;
    case Salvage: case Clockmaker:
        B.box(-1.859f,0,1.869f,.131f,2.078f,1.089f,Beam);
        for(int I=0;I<3;++I)
        {
            const float Y=I*.632f-.632f;
            const float H=I==1 ? 2.046f:1.756f;
            if(I==1 && T==Clockmaker) { face(B,-1.611f,Y,H,.703f); continue; }
            const float D=I==1?.36f:.292f;
            hoop(B,-1.703f,Y,H,D,.054f,I==0 ? Brass:Zinc,10);
            for(int J=0;J<3;++J)
                B.box(-1.699f,Y,H,.059f,D*1.97f,.045f,Iron,0,0,I*11.f+J*60.f);
            B.tube(-1.693f,Y,H,.11f,.11f,.263f,Brass,0,90);
        }
        if(T==Clockmaker)
        {
            B.tube(-1.52f,0,1.567f,.02f,.02f,.486f,Brass,0,0,8);
            B.tube(-1.519f,-.047f,1.314f,.176f,.176f,.066f,Brass,0,90);
        }
        else for(int I=0;I<4;++I)
            B.box(X,.069f*I-.23f,1.199f+.101f*I,.267f,.848f,.103f,
                  I%2 ? Rust:Tin,I*2.f-3);
        break;
    case Bakery:
        firebox(B,true);
        for(int I=0;I<6;++I)
        {
            const float A=X-.139f+.279f*(I%2), D=(I/2-1)*.49f;
            B.ball(A,D,1.211f,.24f,.433f,.189f,I%2 ? Split:Ochre);
            for(float S:{-1.f,1.f})
                B.box(A,D+S*.064f,1.291f,.132f,.029f,.027f,Sap,-17);
        }
        break;
    case Kiln:
        firebox(B,true);
        B.box(-1.67f,.061f,1.884f,.491f,1.581f,.092f,Fir);
        for(int I=0;I<5;++I)
        {
            const unsigned Clay=I%3==0 ? Rust:I%3==1 ? Split:Petrol;
            const float Y=I*.305f-.543f;
            B.ball(X,Y,1.347f,.298f,.299f,.396f,Clay);
            B.tube(X,Y,1.549f,.178f,.178f,.144f,Clay);
            B.tube(X,Y,1.622f,.119f,.119f,.016f,Char);
            B.tube(X,Y,2.06f,.265f,.265f,.265f,Clay);
            B.tube(X,Y,2.197f,.227f,.227f,.013f,Beam);
        }
        break;
    case Cooper:
        cask(B,X,-1.499f,Floor,.84f);
        cask(B,X,1.498f,Floor,.85f);
        hoop(B,-1.807f,0,1.975f,.417f,.064f,Iron,12);
        B.tube(-1.804f,0,2.306f,.093f,.093f,.386f,Fir,0,90);
        cask(B,X,-.327f,Z,.604f);
        B.box(X,.446f,1.213f,.264f,.744f,.136f,Sap,0,0,-2);
        break;
    case Powder: case Bank:
    {
        const bool Safe=T==Bank;
        B.box(-1.598f,0,1.541f,.556f,1.693f,.761f,Safe?Iron:Oak);
        for(float S:{-1.f,1.f})
        {
            B.box(X,S*.696f,1.553f,.592f,.138f,.782f,Zinc);
            B.box(-1.579f,.075f,1.541f+S*.338f,.597f,1.784f,.098f,Iron);
        }
        if(Safe)
        {
            B.tube(-1.303f,0,1.533f,.391f,.391f,.091f,Brass,0,90);
            for(int I=0;I<3;++I)
                B.box(-1.237f,0,1.533f,.038f,.644f,.051f,Tin,0,0,24.f+I*60.f);
            for(int I=0;I<3;++I)
                B.box(-1.506f,.064f*I-.12f,2.014f+.115f*I,.263f,.554f,.103f,Brass,I*6.f);
        }
        else
        {
            B.box(-1.296f,0,1.535f,.066f,.44f,.44f,Rust,0,0,45);
            B.box(-1.251f,0,1.612f,.037f,.087f,.216f,Canvas);
            B.box(-1.251f,0,1.391f,.034f,.066f,.066f,Canvas);
            cask(B,X,1.441f,Floor,.827f);
        }
        break;
    }
    case Chapel: case Relics:
        B.box(-1.861f,.009f,1.886f,.085f,1.184f,1.12f,Petrol);
        hoop(B,-1.719f,-.177f,1.911f,.394f,.038f,Brass,12);
        hoop(B,-1.648f,.178f,1.96f,.38f,.041f,Sap,12);
        if(T==Relics)
        {
            B.tube(X,0,1.269f,.551f,.551f,.242f,Slate);
            B.tube(X,0,1.421f,.462f,.462f,.086f,Brass);
            B.box(X,0,1.861f,.19f,.366f,.366f,Wick,0,0,45,true);
            B.box(X+.124f,0,1.861f,.06f,.191f,.191f,Petrol,0,0,45);
        }
        for(float S:{-1.f,1.f})
            for(int I=0;I<3;++I)
            {
                const float Y=S*(.463f+I*.151f);
                const float H=.209f+.126f*((I+(S>0?2:0))%3);
                B.tube(X,Y,Z+.5f*H,.091f,.091f,H,Canvas);
                B.ball(X,Y,Z+H+.063f,.052f,.055f,.123f,Glow,0,0,I*4.f,true);
            }
        if(T==Chapel) letter(B,X,0,1.184f,0);
        break;
    case School: case Survey: case Council:
        map(B,T==School);
        if(T==Survey) scope(B,X,-.08f,Z);
        else if(T==Council)
        {
            B.box(X,0,1.176f,.494f,1.539f,.053f,Olive);
            // A little model of Mercy. The missing eastern row is now the
            // route that brings the creatures down the old toll road.
            for(int I=-2;I<=2;++I)
                for(float S:{-1.f,1.f})
                {
                    B.box(X+S*.153f,I*.284f,1.253f,.105f,.142f,.107f,Sap);
                    B.box(X+S*.153f,I*.284f,1.305f,.084f,.143f,.084f,Rust,0,45);
                }
            B.tube(X,0,1.367f,.099f,.099f,.33f,Brass);
        }
        else
        {
            for(int I=0;I<3;++I)
                B.box(X,-.296f,1.194f+.099f*I,.308f,.442f,.094f,I==1 ? Petrol:Rust,7.f*I);
            B.box(X+.019f,.36f,1.173f,.388f,.459f,.031f,Canvas,-13);
        }
        break;
    case Inn:
        cask(B,X,-1.454f,Floor,.832f);
        cask(B,X,1.446f,Floor,.835f);
        for(int I=0;I<2;++I)
        {
            const float H=1.486f+.516f*I;
            B.box(-1.683f,0,H,.41f,1.67f,.066f,Oak);
            for(int J=-2;J<=2;++J)
                jar(B,-1.629f,J*.258f,H+.036f,.378f-.027f*((I+J+2)%3),
                    (I+J)%2 ? Petrol:Olive);
        }
        for(int I=-1;I<=1;++I)
            B.tube(-1.34f,.365f*I,1.235f,.162f,.162f,.182f,Tin);
        break;
    case Bathhouse:
        B.tube(X,0,1.297f,.576f,.576f,.291f,Brass);
        B.tube(X,0,1.439f,.529f,.529f,.024f,Petrol);
        B.tube(-1.839f,0,1.753f,.085f,.085f,1.358f,Zinc);
        B.tube(-1.659f,0,1.674f,.077f,.077f,.364f,Zinc,0,90);
        B.tube(X,0,1.629f,.092f,.092f,.129f,Brass);
        for(int I=0;I<4;++I)
            B.box(X,.602f,1.214f+.124f*I,.515f,.431f,.106f,
                  I==2 ? Petrol:Canvas,2.f*I);
        break;
    default: break;
    }
}

inline void room(Brush& B,Trade T)
{
    const int N=int(T);
    // The thin planks sit in the slate plinth. Keep the physical threshold
    // and finished walking surface within one centimetre of one another.
    for(int I=-6;I<=6;++I)
        B.box(0,I*.369f,Floor,3.91f,.362f,.018f,board(I+6+N));
    B.box(-.197f,DoorY+.356f,.342f,1.88f,1.372f,.017f,dye(T));
    for(float S:{-1.f,1.f})
    {
        B.box(-.197f,DoorY+.356f+S*.574f,.352f,1.879f,.048f,.009f,Sap);
        B.box(-.197f+S*.873f,DoorY+.356f,.353f,.045f,1.356f,.008f,Canvas);
        B.box(1.041f*S,0,2.563f,.143f,4.879f,.186f,Beam);
        B.box(1.041f*S,2.398f,1.389f,.132f,.128f,2.368f,Beam);
        B.box(1.041f*S,-2.393f,1.389f,.138f,.115f,2.368f,Beam);
    }
    // The clear service counter matches the rear collision band.
    B.box(-1.56f,0,.707f,.498f,1.778f,.766f,Beam);
    B.box(-1.555f,0,1.086f,.649f,1.833f,.112f,Fir);
    for(int I=-1;I<=1;++I)
    {
        B.box(-1.294f,.567f*I,.762f,.073f,.538f,.495f,N%3==2 ? Greywood:Oak);
        B.box(-1.242f,.567f*I,.858f,.059f,.148f,.059f,Brass);
    }
    // The side bench sits low enough to see the street through the sash.
    const bool Bed=T==Infirmary || T==Inn || T==Bathhouse;
    if(Bed)
    {
        B.box(.053f,2.013f,.588f,2.128f,.694f,.493f,Beam);
        B.box(.051f,1.992f,.884f,2.124f,.684f,.15f,Canvas);
        B.box(.393f,1.999f,.962f,1.344f,.712f,.186f,T==Infirmary?Petrol:Rust);
        B.ball(-.686f,1.992f,1.036f,.437f,.574f,.164f,Sap);
        if(T==Infirmary)
        {
            B.tube(-1.042f,1.824f,1.278f,.044f,.044f,1.881f,Tin);
            B.box(-.913f,1.824f,2.208f,.309f,.046f,.047f,Tin);
            B.box(-.797f,1.824f,2.031f,.208f,.1f,.309f,Canvas);
        }
    }
    else
    {
        B.box(0,2.013f,.773f,2.096f,.582f,.108f,Greywood);
        for(float X:{-.837f,.837f}) B.box(X,2.04f,.543f,.112f,.52f,.446f,Beam);
        if(T==Chapel || T==School || T==Council)
            B.box(0,2.287f,1.093f,2.086f,.102f,.473f,Oak);
        else if(N%3==0)
            for(int I=-1;I<=1;++I) jar(B,I*.484f,2.03f,.831f,.46f+.061f*I,I==1?Ochre:Olive);
        else
            for(int I=-1;I<=1;++I)
            {
                B.box(I*.586f,2.031f,1.014f,.543f,.438f,.377f,I==1?Oak:Fir);
                B.box(I*.586f,1.801f,1.064f,.19f,.026f,.058f,Char);
            }
    }
    const float LX=-1.26f, LY=-1.955f;
    B.box(-1.413f,LY,2.513f,1.048f,.092f,.087f,Beam);
    B.tube(LX,LY,2.361f,.023f,.023f,.356f,Iron);
    B.tube(LX,LY,2.092f,.191f,.191f,.251f,Wick,0,0,0,true);
    B.cone(LX,LY,2.246f,.473f,.473f,.182f,Iron);
    B.tube(LX,LY,1.953f,.239f,.239f,.059f,Brass);
    work(B,T);
    if(T>=Gunsmith)
    {
        // Each sill holds actual three-dimensional stock or a lamp. Sight
        // lines pass around it and reach the work surface from the lane.
        if(T==Bakery || T==Herbarium || T==Kiln || T==Inn)
        {
            for(int J=-1;J<=1;++J)
                jar(B,1.831f,1.104f+J*.282f,1.182f,.333f+.122f*J,
                    J==0 ? Petrol:Rust);
        }
        else
        {
            B.tube(1.834f,1.507f,1.292f,.155f,.155f,.236f,Brass);
            B.ball(1.834f,1.507f,1.516f,.168f,.168f,.244f,Wick,0,0,0,true);
            B.cone(1.834f,1.507f,1.644f,.221f,.221f,.111f,Iron);
            letter(B,1.907f,.788f,1.21f,-9);
        }
    }
}

inline void building(Brush& B,const Lot& L)
{
    const auto First=B.pieces.size();
    shell(B,L);
    roofline(B,L.Sign);
    porch(B,L.Sign);
    room(B,L.Sign);
    place(B,First,L.X,L.Y,L.Yaw,L.Scale);
}

// Packed clay paths on the high ground, with slate edging where the road
// is still intact. No vertical detail at eye height in the walking lanes.
inline void walks(Brush& B)
{
    auto Road=[&](float X,float Y,float Turn,float Length,float Width,int N)
    {
        const auto First=B.pieces.size();
        const float H=.004f+.003f*N;
        // The road and ruts are one welded surface in TownGround.
        // Only the raised curb stones belong to this timber batch.
        const int Stones=int(Length/.642f);
        for(int I=0;I<Stones;++I)
        {
            const int K=(I*41+N*13)%23;
            if(K<7) continue;
            const float A=(I+.5f)*Length/Stones-Length*.5f;
            B.box(A,(K%3 ? -1.f:1.f)*(.496f*Width+.021f*(K%7-3)),H+.018f,
                  .549f,.238f,.05f,K%4==2?Slate:Fieldstone,1.1f*(K%9-4));
            if(K%5==0) B.box(A-.072f,.427f*Width,H+.012f,.312f,.165f,.046f,Ash,K*4.f);
        }
        place(B,First,X,Y,Turn);
    };
    for(float S:{-1.f,1.f})
    {
        Road(-.417f,S*21.064f,0,60.28f,2.834f,3);
        Road(-21.49f,S*10.46f,90,21.14f,1.91f,2);
        for(float X:{-12.58f,-2.31f,7.62f,17.42f,28.43f})
            Road(X,S*15.55f,90,11.68f,1.901f,1);
        // Low catenaries run from the eaves of the flood houses across
        // to the high row. Each lamp hangs over a path, clear of the signs.
        for(int I=0;I<5;++I)
        {
            constexpr float Inner[]={-16.f,-7.5f,2.6f,12.f,22.71f};
            constexpr int South[]={Gunsmith,Herbarium,Bakery,Kiln,Powder};
            constexpr int North[]={Chapel,Bank,Survey,Inn,Relics};
            const auto& Anchor=Lots[S>0 ? North[I]:South[I]];
            const auto U=[&](float T){return Inner[I]+T*(Anchor.X-Inner[I]);};
            const auto V=[&](float T){return S*16.3f+T*(Anchor.Y-S*16.3f);};
            const auto Z=[](float T){return 4.43f-1.7f*T+1.87f*T*T;};
            B.tube(U(0),V(0),3.656f,.081f,.081f,1.587f,Iron);
            B.tube(U(1),V(1),3.729f,.081f,.081f,1.869f,Iron);
            for(int J=0;J<6;++J)
            {
                const float A=J/6.f,D=(J+1)/6.f;
                strut(B,U(A),V(A),Z(A),U(D),V(D),Z(D),.029f,Iron);
            }
            const float X=U(.5f),Y=V(.5f);
            B.tube(X,Y,3.8f,.029f,.029f,.536f,Iron);
            B.cone(X,Y,3.573f,.579f,.579f,.247f,Zinc);
            B.tube(X,Y,3.347f,.219f,.219f,.305f,Wick,0,0,0,true);
            B.tube(X,Y,3.189f,.265f,.265f,.072f,Iron);
        }
    }
    Road(-29.908f,0,90,41.77f,2.535f,1);
    Road(-25.f,0,0,10.f,2.644f,2);
    for(const auto& L:Lots)
    {
        const auto First=B.pieces.size();
        for(int J=0;J<4;++J)
            B.box(3.142f+J*.307f,DoorY+.015f*(J%3),.029f,.285f,1.581f+.066f*(J%3),.055f,
                  board(J+int(L.Sign)),.92f*(J%3-1));
        place(B,First,L.X,L.Y,L.Yaw,L.Scale);
    }
}
}
