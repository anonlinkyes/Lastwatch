#pragma once
#include "ArtTypes.h"
#include <cmath>
#include <cstddef>

// The settlement uses the same reclaimed materials for building, repair
// and the goods on the counters. The warmer two swatches are lamp glass.
namespace Watch::SurvivorArt::Salvage
{
    constexpr unsigned Char = 0x382d2d, Beam = 0x58372e, Oak = 0x92532f, Split = 0xc78648;
    constexpr unsigned Greywood = 0x807263, Fir = 0x946d4b, Sap = 0xc8a672;
    constexpr unsigned Iron = 0x263245, Tin = 0x78888b, Zinc = 0x53636a, Rust = 0x964833;
    constexpr unsigned Slate = 0x47454a, Fieldstone = 0x786d63, Ash = 0xa1947e, Moss = 0x637043;
    constexpr unsigned Canvas = 0xb9a57e, Olive = 0x72744f, Petrol = 0x2b5d5c;
    constexpr unsigned Ochre = 0xb66e32, Brass = 0xce8e43, Wick = 0xffc04f, Glow = 0xffe298;

    constexpr float Radians = .01745329251994f;

    // Local X points out through the door. Rotate whole subassemblies so
    // jambs, braces and the faces of weathered boards turn together.
    inline void place(Brush& B, std::size_t First, float X, float Y, float Yaw, float Scale=1.f)
    {
        const float C=std::cos(Yaw*Radians), S=std::sin(Yaw*Radians);
        for (auto I=First; I<B.pieces.size(); ++I)
        {
            auto& P=B.pieces[I];
            const float A=P.x, D=P.y;
            P.x=X+Scale*(A*C-D*S);
            P.y=Y+Scale*(A*S+D*C);
            P.z*=Scale;
            P.sx*=Scale;
            P.sy*=Scale;
            P.sz*=Scale;
            P.yaw+=Yaw;
        }
    }

    inline void strut(Brush& B, float Ax,float Ay,float Az,float Bx,float By,float Bz,
                      float Width,unsigned Paint)
    {
        const float X=Bx-Ax, Y=By-Ay, Z=Bz-Az;
        const float XY=std::sqrt(X*X+Y*Y);
        B.box((Ax+Bx)*.5f,(Ay+By)*.5f,(Az+Bz)*.5f,std::sqrt(XY*XY+Z*Z),
              Width,Width,Paint,std::atan2(Y,X)/Radians,std::atan2(Z,XY)/Radians);
    }

    inline void hoop(Brush& B,float X,float Y,float Z,float Radius,float Gauge,unsigned Paint,int N)
    {
        const float Length=2.f*Radius*std::tan(180.f*Radians/N)+Gauge*.15f;
        for (int I=0; I<N; ++I)
        {
            const float A=360.f*I/N;
            B.box(X,Y+Radius*std::cos(A*Radians),Z-Radius*std::sin(A*Radians),
                  Gauge,Gauge,Length,Paint,0,0,A);
        }
    }

    inline void lamp(Brush& B,float X,float Y,float Z)
    {
        B.tube(X,Y,Z,.197f,.197f,.264f,Wick,0,0,0,true);
        B.tube(X,Y,Z-.148f,.245f,.245f,.077f,Iron);
        B.tube(X,Y,Z-.107f,.215f,.215f,.023f,Brass);
        B.cone(X,Y,Z+.169f,.314f,.314f,.134f,Iron);
        B.tube(X,Y,Z+.226f,.108f,.108f,.095f,Zinc);
        B.tube(X,Y,Z+.318f,.026f,.026f,.159f,Iron);
        for (int I=0; I<4; ++I)
        {
            const float A=I*90.f*Radians;
            B.tube(X+.103f*std::cos(A),Y+.103f*std::sin(A),Z,.017f,.017f,.281f,Iron);
        }
    }

    inline unsigned board(int I)
    {
        constexpr unsigned Boards[]={Fir,Oak,Greywood,Fir,Beam,Oak,Fir,Split,Greywood};
        return Boards[I%9];
    }

namespace Fronts
{
    // The window takes the exact width of five boards at the front.
    // Sill and head refer to the cut in the wall, not the sash.
    constexpr int FirstBoard=12, LastBoard=16;
    constexpr float Mid=1.1115f, Half=.6175f, Sill=1.112f, Lintel=2.308f;
    constexpr float Back=1.5115f, Room=.54f;

    // A shelf in each window tells a different story. The goods on the
    // street obscure the bottom of some sashes, so use the upper lights
    // for letters waiting to go out, headsets, hooks and unsold stock.
    inline void shelf(Brush& B,int Lot)
    {
        if(Lot==1)
        {
            // Grain. Three jars, one full, a little left in another.
            for(int I=0;I<3;++I)
            {
                const float Y=.764f+.211f*I;
                const float H=.299f+.059f*(I%2);
                B.tube(1.788f,Y,1.163f+H*.5f,.174f,.174f,H,I==1 ? Split:Char);
                B.tube(1.788f,Y,1.144f+H,.153f,.153f,.051f,I==0 ? Tin:Rust);
                if(I!=2)
                    B.tube(1.788f,Y,1.208f,.18f,.18f,I==1 ? .089f:.061f,Sap);
            }
            // Folded balance arm above the jar mouths.
            B.tube(1.774f,1.493f,1.497f,.049f,.049f,.669f,Iron);
            B.box(1.774f,1.383f,1.778f,.052f,.529f,.055f,Char,0,0,-7);
            B.tube(1.774f,1.193f,1.653f,.033f,.033f,.206f,Iron);
            B.ball(1.774f,1.193f,1.563f,.158f,.246f,.087f,Brass);
        }
        else if(Lot==2)
        {
            // Mail. The lower row of pigeonholes is empty. A tied bundle
            // is jammed into a single compartment above the post box.
            for(int I=0;I<3;++I)
                B.box(1.772f,1.112f,1.516f+.2f*I,.342f,1.227f,.043f,I==2 ? Oak:Char);
            for(int I=0;I<3;++I)
                B.box(1.751f,.732f+.26f*I,1.715f,.317f,.036f,.391f,Beam);
            for(int I=0;I<3;++I)
                B.box(1.808f,1.397f,1.964f+.056f*I,.237f,.298f,.055f,I ? Canvas:Sap,0,0,-2.f+I);
            B.box(1.828f,1.375f,2.015f,.229f,.038f,.189f,Rust,0,0,4);
            B.box(1.927f,1.403f,1.992f,.054f,.299f,.026f,Rust);
            B.box(1.791f,.845f,1.805f,.227f,.192f,.111f,Greywood,0,0,9);
        }
        else if(Lot==3)
        {
            // Fuel. A warped stovepipe, kettle and the last coals still
            // burning in the stove's lower ash drawer.
            B.box(1.789f,1.054f,1.415f,.38f,.783f,.525f,Iron);
            B.box(1.795f,1.054f,1.672f,.399f,.838f,.066f,Zinc);
            B.box(1.986f,1.077f,1.416f,.025f,.515f,.215f,Char);
            for(int I=0;I<5;++I)
                B.box(2.001f,.896f+I*.088f,1.385f,.012f,.041f,.078f+.021f*(I%3),Wick,0,0,0,true);
            B.tube(1.768f,.793f,1.984f,.186f,.186f,.641f,Char);
            B.tube(1.768f,.793f,2.085f,.204f,.204f,.074f,Rust);
            B.ball(1.812f,1.243f,1.795f,.239f,.297f,.207f,Iron);
            B.tube(1.812f,1.243f,1.879f,.161f,.161f,.042f,Tin);
            B.tube(1.806f,1.399f,1.818f,.064f,.065f,.153f,Char,0,0,-46);
            B.box(1.811f,1.118f,1.911f,.047f,.046f,.246f,Char,0,0,16);
            B.box(1.811f,1.198f,2.019f,.049f,.241f,.048f,Oak);
            B.box(1.811f,1.309f,1.917f,.047f,.046f,.248f,Char,0,0,-8);
        }
        else if(Lot==4)
        {
            // Wireless. Two spent valves and the only lamp still on. A
            // headset is left hanging above the amplifier.
            B.box(1.759f,1.413f,1.349f,.274f,.462f,.372f,Iron);
            B.box(1.768f,1.413f,1.535f,.331f,.485f,.05f,Rust);
            for(int I=0;I<3;++I)
            {
                const float Y=1.278f+I*.136f;
                B.tube(1.795f,Y,1.591f,.114f,.113f,.095f,Tin);
                B.ball(1.795f,Y,1.699f,.112f,.11f,.22f,I==2 ? Glow:Char,0,0,0,I==2);
            }
            B.box(1.782f,1.141f,2.168f,.049f,.401f,.041f,Char);
            B.box(1.782f,1.159f,2.224f,.041f,.05f,.135f,Beam);
            for(float S:{-1.f,1.f})
            {
                B.box(1.776f,1.145f+.198f*S,2.056f,.041f,.036f,.239f,Char,0,0,-7*S);
                B.tube(1.776f,1.145f+.179f*S,1.946f,.169f,.171f,.087f,Iron,0,0,90);
                B.tube(1.776f,1.145f+.149f*S,1.946f,.177f,.178f,.043f,Beam,0,0,90);
            }
        }
        else if(Lot==5)
        {
            // Tailor. A small dress form in a half-made red coat with a
            // strip of yesterday's hem still pinned across one shoulder.
            B.tube(1.812f,1.241f,1.689f,.084f,.084f,1.05f,Beam);
            B.tube(1.812f,1.241f,1.202f,.341f,.341f,.09f,Char);
            B.ball(1.812f,1.241f,1.956f,.277f,.505f,.222f,Canvas);
            B.ball(1.812f,1.241f,1.822f,.307f,.371f,.418f,Rust);
            B.cone(1.812f,1.241f,1.619f,.296f,.468f,.392f,Petrol);
            B.tube(1.812f,1.241f,1.695f,.249f,.308f,.088f,Char);
            B.ball(1.812f,1.241f,2.166f,.105f,.105f,.104f,Brass);
            B.box(1.942f,1.345f,1.873f,.031f,.069f,.391f,Sap,0,0,29);
            B.box(1.939f,1.143f,1.939f,.031f,.066f,.269f,Char,0,0,-34);
            for(int I=0;I<3;++I)
                B.box(1.807f,.778f,1.218f+.097f*I,.234f,.333f-.023f*I,.095f,I==1 ? Canvas:Olive);
        }
        else
        {
            // Landing. Spare net floats hang in pairs, one side stripped
            // for cork. Coil of spare line over a single wooden peg.
            B.tube(1.856f,1.105f,2.159f,.064f,.062f,1.203f,Beam,0,0,90);
            for(int I=0;I<3;++I)
            {
                const float Y=.771f+I*.317f;
                const float H=I==1 ? .317f:.573f;
                B.tube(1.856f,Y,2.164f-.5f*H,.028f,.027f,H,Char);
                B.ball(1.856f,Y,2.164f-H,.145f,.145f,.213f,I ? Rust:Canvas);
                B.tube(1.856f,Y,2.154f-H,.152f,.151f,.042f,Char);
            }
            B.tube(1.788f,1.504f,1.301f,.077f,.075f,.287f,Oak);
            for(int I=0;I<3;++I)
                B.tube(1.788f,1.504f,1.215f+I*.061f,.25f,.25f,.068f,Tin,0,0,I*3.f);
        }
    }

    inline void curtain(Brush& B,int Lot)
    {
        // Hung from a salvaged nail, tied back with a strip of ticking.
        // Leave the side facing the trade goods open, particularly on the
        // landing where fish are already hung up outside the glass.
        const float S=Lot==1 || Lot==2 || Lot==4 ? -1.f:1.f;
        const float Y=Mid+.495f*S;
        const unsigned Cloth=Lot==2 || Lot==5 ? Olive:Canvas;
        B.box(1.937f,Y-.036f*S,2.063f,.046f,.171f,.398f,Cloth,0,0,15*S);
        B.box(1.96f,Y+.031f*S,2.069f,.052f,.096f,.435f,Lot==2 ? Canvas:Beam,0,0,6*S);
        B.box(1.942f,Y+.026f*S,1.539f,.063f,.131f,.678f,Cloth,0,0,-6*S);
        B.box(1.976f,Y+.03f*S,1.845f,.047f,.171f,.061f,Lot%2 ? Rust:Split,0,0,9*S);
        B.box(1.98f,Y-.034f*S,1.742f,.032f,.041f,.182f,Lot%2 ? Rust:Split,0,0,-15*S);
    }

    inline void bay(Brush& B,int Lot)
    {
        constexpr float Rise=Lintel-Sill;
        constexpr float Z=(Lintel+Sill)*.5f;
        constexpr float Recess=Back+Room*.5f;
        // A real recess is left between the shortened core and the sash.
        // Four return faces meet a warm rear wall, darkening into the
        // eaves. Two unlit shops have a shuttered wall with gaps instead.
        const bool Lit=Lot%3!=0;
        B.box(Back+.018f,Mid,Z,.032f,2*Half,Rise,Lit ? Wick:Beam,0,0,0,Lit);
        const float Shade=Lot==4 ? .136f:.232f;
        B.box(Back+.041f,Mid,Lintel-.49f*Shade,.025f,2*Half,Shade,Lit ? Brass:Char);
        B.box(Back+.039f,Mid,1.219f,.022f,2*Half,.214f,Lot==4 ? Rust:Oak);
        if(Lit)
        {
            const float Hot=Mid+(Lot==5 ? -.198f:.198f);
            B.box(Back+.043f,Hot,1.681f,.015f,.417f,.799f,Glow,0,0,0,true);
            B.box(Back+.062f,Hot,Lot==4 ? 2.166f:2.062f,.027f,.461f,.094f,Char);
        }
        else
        {
            for(int I=0;I<3;++I)
                B.box(Back+.042f,.718f+I*.411f,1.727f,.016f,.026f,.746f,
                      Lot==6 ? Wick:Char,0,0,0,Lot==6);
            // The lean-to keeps the fuel window in shade. Indirect forge
            // light outlines the kettle through a break in the shutters.
            if(Lot==3) B.box(Back+.057f,1.259f,1.804f,.022f,.532f,.463f,Wick,0,0,0,true);
        }
        B.box(Recess,Mid,Lintel-.029f,Room+.04f,1.269f,.062f,Char);
        B.box(Recess,Mid,Sill+.023f,Room+.052f,1.259f,.054f,Oak);
        for(float S:{-1.f,1.f})
        {
            B.box(Recess,Mid+Half*S,Z,Room+.042f,.082f,Rise+.023f,Char);
            B.box(1.726f,Mid+.574f*S,Z,.288f,.028f,1.095f,Lit ? Oak:Beam);
            B.box(2.058f,Mid+.636f*S,Z,.162f,.129f,1.333f,S<0 ? Greywood:Beam);
            B.box(2.133f,Mid+.572f*S,Z,.052f,.035f,1.158f,S<0 ? Fir:Oak);
        }
        shelf(B,Lot);
        if(Lit) curtain(B,Lot);

        // No translucent plane across the goods. The near rail, jambs
        // and irregular bars cast their own shadow into the opening.
        B.box(2.087f,Mid,1.117f,.308f,1.529f,.105f,Fir);
        B.box(2.114f,Mid,2.306f,.198f,1.468f,.129f,Beam);
        B.box(2.11f,Mid,2.368f,.286f,1.612f,.061f,Lot%2 ? Zinc:Greywood,0,-6);
        const float Rail=Lot==2 ? 1.687f:Lot==5 ? 1.415f:Lot==3 ? 1.568f:1.841f;
        B.box(2.084f,Mid,Rail,.064f,1.212f,.052f,Char);
        B.box(2.106f,Mid,Rail+.029f,.041f,1.207f,.017f,Oak);
        const float Divide=Lot==5 ? .955f:Lot==3 ? 1.006f:Lot==4 ? 1.259f:1.127f;
        B.box(2.065f,Divide,Z,.072f,.052f,1.153f,Char);
        if(Lot==1 || Lot==6)
        {
            // A short splint straddles a cracked rail.
            B.box(2.13f,1.329f,Rail-.027f,.047f,.354f,.086f,Greywood,0,0,-5.f);
            for(float S:{-1.f,1.f})
                B.tube(2.156f,1.329f+.116f*S,Rail-.027f+.011f*S,.031f,.031f,.024f,Iron,0,90);
        }
        if(!Lit)
        {
            const float Tilt=Lot==6 ? -16.f:14.f;
            B.box(2.175f,Mid,1.417f,.059f,1.469f,.147f,Lot==6 ? Greywood:Oak,0,0,Tilt);
            for(float S:{-1.f,1.f})
                B.tube(2.208f,Mid+.619f*S,1.417f-.619f*S*std::tan(Tilt*.0174532925f),
                       .038f,.038f,.021f,Iron,0,90);
        }
    }

    // A mismatched shutter survives on one hinge. Last year's repair
    // covers three dark boards with a scrap of tin from the eaves.
    inline void shutter(Brush& B,int Lot)
    {
        const bool Left=Lot==2 || Lot==4 || Lot==6;
        const float S=Left ? -1.f:1.f;
        const float Y=Mid+.913f*S;
        const unsigned P=Lot==1 || Lot==4 ? Petrol:Rust;
        for(int I=0;I<3;++I)
        {
            const float D=(I-1)*.137f;
            const float H=I==Lot%3 ? .814f:1.117f-.024f*I;
            B.box(2.096f,Y+D,2.255f-H*.5f,.062f,.132f,H,I==Lot%3 ? Greywood:P);
        }
        B.box(2.144f,Y,2.123f,.048f,.463f,.079f,Beam,0,0,3*S);
        B.box(2.15f,Y,1.69f,.047f,.077f,.923f,Oak,0,0,21*S);
        B.box(2.183f,Y,1.292f,.051f,.438f,.172f,Lot==5 ? Rust:Zinc,0,0,-8*S);
        B.tube(2.186f,Y-.177f*S,2.122f,.068f,.068f,.158f,Iron);
        for(float T:{-1.f,1.f})
            B.tube(2.213f,Y+.146f*T,1.284f+.021f*T*S,.039f,.039f,.021f,Iron,0,90);
    }

    // Rain works down the ends of the planks. A bent length of stove
    // pipe holds the splice over the water line. The door and placard
    // occupy the other half of this wall.
    inline void footings(Brush& B,int Lot)
    {
        for(int I:{1,2,10,11,13,17,18})
        {
            const float D=(I-9.5f)*.247f;
            const float H=.104f+.044f*((5*I+Lot)%6);
            B.box(2.04f,D,.322f+H*.5f,.025f,.225f,H,I%2 ? Char:Beam);
        }
        const float Tilt=Lot%2 ? -7.f:6.f;
        B.box(2.096f,-2.044f,.794f,.079f,.723f,.253f,Lot==4 ? Zinc:Greywood,0,0,Tilt);
        B.box(2.139f,-2.081f,.644f,.059f,.571f,.086f,Lot==1 ? Fir:Rust,0,0,Tilt+3);
        B.box(2.153f,-2.219f,.836f,.044f,.094f,.479f,Iron,0,0,-Tilt);
        for(float S:{-1.f,1.f})
            B.tube(2.183f,-2.219f-S*Tilt*.0028f,.836f+.156f*S,.048f,.05f,.029f,Zinc,0,90);
    }

    // Leave the sign, hanging lamp and walk under the fly clear. The
    // salvaged fabric was sewn along its shortest edges, patched across
    // one tear and tied to the front spar with some old apron ties.
    inline void valance(Brush& B,bool Kitchen)
    {
        const unsigned Dye=Kitchen ? Olive:Petrol;
        const float S=Kitchen ? -1.f:1.f;
        for(int Side:{-1,1})
        {
            const float D=float(Side);
            B.tube(2.362f,D*1.794f,2.477f,.086f,.088f,2.024f,Beam,0,0,90);
            for(int I=0;I<5;++I)
            {
                const float Span=I==1 ? .182f:I==2 ? .159f:.411f;
                const float U=I==0 ? 1.016f:I==1 ? 1.306f:I==2 ? 1.468f:I==3 ? 1.747f:2.143f;
                const float H=.159f+.061f*((I+2*Side+(Kitchen ? 3:5))%4);
                B.box(2.358f+.026f*(I%2),D*U,2.477f-.446f*H,.052f,Span,H,
                      I==2 ? Canvas:D==S ? Dye:Greywood,0,I%2 ? -8:6,(I-2)*D*3);
            }
            B.box(2.381f,D*2.592f,2.289f,.067f,.492f,.421f,Dye,0,3,D*6);
            for(int I=0;I<2;++I)
                B.tube(2.363f,D*(2.363f+I*.101f),2.477f,.189f,.179f,.048f,Sap,0,0,90);
            B.box(2.393f,D*2.41f,2.189f,.058f,.058f,.626f,Sap,0,6,D*8);
            B.box(2.428f,D*2.331f,2.298f,.057f,.039f,.377f,Fir,0,5,-D*21);
        }
        B.box(2.423f,S*2.57f,2.259f,.047f,.377f,.218f,Canvas,0,0,8*S);
        for(int I=0;I<4;++I)
            B.box(2.457f,S*(2.457f+.073f*I),2.343f-.011f*I,.022f,.023f,.087f,Beam,0,0,-16*S);
        B.box(2.447f,S*2.579f,2.23f,.019f,.254f,.029f,Rust,0,0,8*S);
    }

    // Tools belong on the rear wall. Keep the till, worker silhouettes
    // and gap below the counter unobstructed in the foreground.
    inline void backWall(Brush& B,bool Kitchen)
    {
        const float S=Kitchen ? 1.f:-1.f;
        const float Y=Kitchen ? 1.074f:-1.757f;
        const float W=Kitchen ? 1.742f:1.024f;
        B.box(-1.793f,Y,1.31f,.341f,W,.067f,Beam);
        B.box(-1.655f,Y,1.343f,.055f,W+.042f,.059f,Oak);
        for(float End:{-1.f,1.f})
            B.box(-1.869f,Y+.399f*End*W,1.145f,.397f,.064f,.077f,Fir,0,46);
        B.box(-1.878f,S*1.457f,2.226f,.169f,1.894f,.089f,Beam,0,0,3*S);
        if(Kitchen)
        {
            for(int I:{0,1,4})
            {
                const float At=.428f+.291f*I;
                B.tube(-1.814f,At,1.505f,.173f,.163f,.324f,I==1 ? Petrol:Iron);
                B.tube(-1.814f,At,1.62f,.177f,.168f,.083f,Canvas);
                B.tube(-1.814f,At,1.712f,.092f,.092f,.131f,Oak);
            }
        }
        else
        {
            // Spare hand saw and square on the wall over Bram's cot.
            B.tube(-1.82f,-1.644f,2.103f,.071f,.071f,.217f,Fir,0,90);
            B.box(-1.79f,-1.658f,2.091f,.048f,.279f,.136f,Oak,0,0,-24);
            B.box(-1.812f,-1.575f,1.788f,.042f,.182f,.571f,Zinc,0,0,15);
            for(int I=0;I<4;++I)
                B.box(-1.797f,-1.704f+.027f*I,1.919f-.101f*I,.033f,.074f,.077f,Tin,0,0,-31);
            B.box(-1.824f,-1.996f,1.647f,.047f,.061f,.631f,Iron);
            B.box(-1.824f,-1.876f,1.409f,.049f,.287f,.078f,Oak);
        }
    }
}
}
