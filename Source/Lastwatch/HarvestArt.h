#pragma once

#include "ArtTypes.h"
#include <cmath>

// Local +X faces the person gathering. Each call appends one complete
// state, including any chips left behind by earlier visits. No frame or
// random stream is needed to put a site back together on another client.
namespace Watch::HarvestArt
{
namespace Detail
{
    inline constexpr float Rad=.01745329251994f;
    constexpr unsigned Bark=0x58372e, Dark=0x382d2d, Split=0xc78648, Heart=0xe7bf83;
    constexpr unsigned Needle=0x1a413a, Pine=0x2d6451, Bud=0x6e8c45;
    constexpr unsigned Iron=0x263245, Scale=0x53636a, Zinc=0x78888b, Ash=0xa1947e;
    constexpr unsigned Copper=0x964833, Brass=0xce8e43, Straw=0xffc04f;
    constexpr unsigned Black=0x171f26, Glass=0x278789, Sea=0x61e3cb, Salt=0xe4fff8;

    inline void stroke(Brush& B,float X,float Y,float Z,float A,float D,float H,
                       float Width,unsigned Tint,bool Lit=false)
    {
        const float U=A-X,V=D-Y,W=H-Z, Run=std::sqrt(U*U+V*V);
        B.box(.5f*(X+A),.5f*(Y+D),.5f*(Z+H),std::sqrt(Run*Run+W*W)+.28f*Width,
              Width,Width,Tint,std::atan2(V,U)/Rad,std::atan2(W,Run)/Rad,0,Lit);
    }

    // Low buds around a little crooked leader. The growing tip belongs
    // to the next tree, well clear of the axe cut in the parent trunk.
    inline void shoot(Brush& B)
    {
        constexpr float X=-.256f,Y=.274f;
        stroke(B,X,Y,.041f,X-.042f,Y+.052f,.537f,.031f,Bark);
        stroke(B,X-.042f,Y+.052f,.537f,X+.01f,Y+.016f,.918f,.023f,Bark);
        for(int I=0;I<9;++I)
        {
            const float A=139.f*I+52;
            const float D=.084f-I*.004f;
            const float U=X-.035f+.005f*I+D*std::cos(A*Rad);
            const float V=Y+.039f-.002f*I+D*std::sin(A*Rad);
            B.ball(U,V,.41f+.052f*I,D*2.86f,.099f,.076f,I>6 ? Bud : Pine,A,11+2*I);
        }
        B.ball(X+.016f,Y+.011f,.926f,.063f,.062f,.163f,Bud,0,-9);
    }

    inline void footing(Brush& B,int Stage)
    {
        // Ribs of living bark splay into exposed roots. One side has
        // been shaved down to hang a pail.
        B.tube(0,0,.332f,.446f,.431f,.664f,Dark);
        for(int I=0;I<11;++I)
        {
            const float A=32.72727f*I+3, C=std::cos(A*Rad), S=std::sin(A*Rad);
            const float R=.135f+float((I*7)%5)*.012f;
            if(I!=0)
                B.box(.208f*C,.208f*S,.345f,.071f,.096f,.58f,Bark,A,-2.f+I%4,1.f-I%3);
            if(I==0 || I==1 || I%4==3) continue;
            B.ball(.294f*C,.294f*S,.123f,.48f,R,.187f,Bark,A,-26.f);
            B.ball(.458f*C,.458f*S,.051f,.257f,.086f,.097f,Dark,A+21.f,-10.f);
        }
        B.ball(-.334f,.196f,.069f,.314f,.226f,.208f,Pine,24);
        B.ball(-.164f,.36f,.079f,.201f,.232f,.166f,Bud);
        shoot(B);
        if(!Stage) return;
        // The grain on both exposed faces inclines towards the axe.
        for(int I=0;I<16;++I)
        {
            const float A=(-87.f+I*55.31f)*Rad;
            const float R=.317f+.045f*((2*I)%5);
            B.box(R*std::cos(A),R*std::sin(A),.037f+.005f*(I%3),.081f+.014f*(I%4),
                  .024f+.009f*(I%3),.016f,I%3 ? Split : Heart,19.f*I,I%4*6.f-8.f,4.f*I);
        }
        if(Stage==2)
        {
            constexpr unsigned Rings[]={Split,Heart,Split,Heart,Split};
            for(int I=0;I<5;++I)
                B.tube(-.018f+.002f*I,.008f,.666f+.004f*I,.421f-.076f*I,.405f-.08f*I,
                       .009f,Rings[I],12);
            for(int I=0;I<3;++I)
            {
                const float A=4.f+128.7f*I;
                B.box(.143f*std::cos(A*Rad),.143f*std::sin(A*Rad),.685f,.147f,.01f,.009f,Dark,A);
            }
            for(int I=0;I<5;++I)
                B.cone(-.147f+.011f*I,.09f-.047f*I,.704f,.034f,.024f,.106f+.027f*(I%3),Heart,0,12-I*3);
        }
    }

    inline void tap(Brush& B)
    {
        // Copper spile, wire bail, rolled lip and a bead about to fall
        // into the bright, narrow ellipse of resin inside the rim.
        B.ball(.208f,0,1.098f,.054f,.132f,.37f,Split);
        B.box(.253f,0,1.064f,.127f,.075f,.064f,Copper,0,-17);
        B.box(.318f,0,1.041f,.073f,.078f,.018f,Brass,0,-17);
        B.ball(.35f,0,1.013f,.026f,.028f,.047f,Straw,0,0,0,true);
        B.tube(.359f,0,.778f,.23f,.227f,.242f,Copper);
        B.tube(.359f,0,.891f,.246f,.246f,.025f,Brass);
        B.tube(.359f,0,.904f,.209f,.209f,.009f,Dark);
        B.tube(.359f,0,.909f,.18f,.18f,.006f,Brass);
        B.tube(.359f,0,.67f,.241f,.237f,.028f,Dark);
        for(float S : {-1.f,1.f})
        {
            stroke(B,.281f,0,1.08f,.36f,S*.116f,.86f,.013f,Iron);
            B.ball(.363f,S*.117f,.857f,.048f,.026f,.048f,Split);
        }
        B.box(.475f,.02f,.783f,.013f,.087f,.058f,Brass,0,0,8);
        B.box(.481f,.02f,.783f,.014f,.039f,.037f,Dark,0,0,45);
    }

    // A spray of flattened fans, each overlapping the next pair a little.
    // The branch tips dip with age. The small tips at the crown turn up.
    inline void branch(Brush& B,float X,float Y,float Height,float A,float Length,float Tip)
    {
        const float U=std::cos(A*Rad), V=std::sin(A*Rad);
        stroke(B,X,Y,Height,X+Length*U,Y+Length*V,Height+Tip,.067f,Bark);
        const float Size=.46f+.42f*Length;
        for(int I=0;I<3;++I)
        {
            const float D=.34f+.276f*I, R=Length*D;
            const float H=Height+Tip*D+.042f;
            const float S=Size*(1.f-.14f*I);
            const float Bias=((I==1) ? -1.f:1.f);
            B.ball(X+R*U,Y+R*V,H,.866f*S,.734f*S,.289f*S,Needle,A,Tip*21-7);
            B.ball(X+R*U-V*.139f*S*Bias,Y+R*V+U*.139f*S*Bias,H+.096f*S,
                   .814f*S,.403f*S,.293f*S,Pine,A+38.f*Bias,Tip*18+3);
            B.ball(X+R*U+V*.181f*S*Bias,Y+R*V-U*.181f*S*Bias,H+.057f*S,
                   .683f*S,.38f*S,.23f*S,I==2 ? Bud : Pine,A-33.f*Bias,Tip*22+1);
        }
        if(Length>1.f)
        {
            B.ball(X+.73f*Length*U,Y+.73f*Length*V,Height+Tip*.73f-.133f,
                   .089f,.104f,.239f,Bark,A,17);
            B.ball(X+.82f*Length*U,Y+.82f*Length*V,Height+Tip*.82f-.105f,
                   .083f,.085f,.181f,Split,A,-13);
        }
    }

    inline void crown(Brush& B)
    {
        B.tube(-.013f,-.017f,2.506f,.329f,.336f,1.51f,Bark,0,4,1);
        B.tube(-.118f,.031f,3.926f,.165f,.159f,1.524f,Bark,0,3,2);
        stroke(B,-.017f,-.016f,2.203f,-.192f,.58f,3.913f,.168f,Bark);
        stroke(B,-.19f,.571f,3.872f,-.241f,.625f,4.224f,.115f,Bark);
        // Gaps expose the fork from the path. The lower broken limb
        // remains above eye height even when viewed from uphill.
        stroke(B,-.06f,-.018f,2.288f,.329f,-.33f,2.592f,.116f,Dark);
        stroke(B,.304f,-.316f,2.583f,.356f,-.341f,2.658f,.076f,Heart);
        constexpr float Sprays[][6]={
            {-.056f,.08f,2.692f,  81,1.241f,-.183f},
            {-.06f,0,2.829f, 208,1.352f,-.175f},
            {-.071f,0,2.978f, 317,1.206f,-.261f},
            {-.121f,.274f,3.197f,  29,1.114f,-.138f},
            {-.104f,0,3.319f, 143,1.205f,-.135f},
            {-.098f,0,3.477f, 252,1.27f,-.063f},
            {-.176f,.472f,3.617f,  96,.769f,.022f},
            {-.114f,0,3.738f,  12,1.164f,-.107f},
            {-.118f,0,3.888f, 184,.984f,.064f},
            {-.205f,.57f,3.976f,  58,.58f,.139f},
            {-.122f,.031f,4.01f, 288,.887f,.059f},
            {-.142f,.041f,4.136f, 134,.731f,.097f},
            {-.14f,.04f,4.276f,  16,.573f,.184f},
            {-.15f,.052f,4.448f, 233,.386f,.209f}
        };
        for(const auto& Fan:Sprays) branch(B,Fan[0],Fan[1],Fan[2],Fan[3],Fan[4],Fan[5]);
        B.ball(-.157f,.044f,4.658f,.32f,.292f,.64f,Pine,0,6);
        B.ball(-.185f,.044f,4.908f,.14f,.162f,.363f,Bud,0,14);
    }
}

namespace Detail
{
inline void standingTop(Brush& B,bool Chopped)
{
    // A narrow bridge of uncut wood remains at the back of the second
    // state. The open wedge is real negative space under the tap.
    const float Cut=Chopped ? .151f : 0.f;
    B.tube(.005f,0,1.33f+Cut*.5f,.419f,.406f,1.367f-Cut,Bark);
    for(int I=0;I<13;++I)
    {
        const float A=27.692f*I;
        const float Z=I%3==0 ? 1.66f : 1.302f;
        const float H=I%3==0 ? .47f : .804f+.047f*(I%4);
        B.box(.205f*std::cos(A*Rad),.204f*std::sin(A*Rad),Z,.04f,.077f,H,
              I%4 ? Dark : Bark,A,1.5f-I%4,I%2 ? 3.f:-3.f);
    }
    if(Chopped)
    {
        B.box(.058f,0,.784f,.293f,.266f,.073f,Split,0,18);
        B.box(.196f,.081f,.817f,.08f,.09f,.028f,Heart,21,23);
    }
    tap(B);
    crown(B);
}
}

inline void tree(Brush& B,int Stage)
{
    Detail::footing(B,Stage);
    if(Stage>=2) return;
    if(Stage)
    {
        B.tube(-.087f,0,.742f,.255f,.34f,.231f,Detail::Dark);
        B.box(.058f,0,.678f,.301f,.271f,.073f,Detail::Heart,0,-17);
        B.box(.17f,-.092f,.66f,.143f,.082f,.024f,Detail::Split,-15,-24);
    }
    Detail::standingTop(B,Stage==1);
}

// Same origin as the rooted tree. Only the trunk above the notch, the
// spile and the canopy rotate. The pale cross section closes the break.
inline void fallenTop(Brush& B)
{
    Detail::standingTop(B,true);
    B.tube(.005f,0,.791f,.394f,.382f,.022f,Detail::Heart);
    B.tube(.005f,0,.776f,.26f,.24f,.012f,Detail::Split);
    B.box(-.144f,-.016f,.738f,.043f,.079f,.128f,Detail::Heart,0,4);
}

namespace Detail
{
    // Slabs can lean and turn independently. Draw each seam in the face
    // of the rock so that even its tiny exposed bands follow both angles.
    inline void ironstone(Brush& B,float X,float Y,float Yaw,float Lean,float H,float Width,bool Rich)
    {
        const auto Begin=B.pieces.size();
        const float C=std::cos(Lean*Rad), S=std::sin(Lean*Rad);
        auto Slab=[&](float D,float U,float V,float Depth,float W,float Length,unsigned Tint,float Twist=0.f)
        {
            B.box(C*D-S*V,U,.117f+S*D+C*V,Depth,W,Length,Tint,0,Lean,Twist);
        };
        Slab(0,0,.492f*H,.205f,Width,H,Iron);
        Slab(.017f,-Width*.198f,.903f*H,.148f,Width*.54f,H*.24f,Scale,-14);
        Slab(.031f, Width*.24f,.858f*H,.17f,Width*.49f,H*.27f,Scale,12);
        Slab(.109f,-Width*.19f,.422f*H,.039f,Width*.42f,H*.58f,Scale,5);
        Slab(.107f, Width*.29f,.405f*H,.023f,Width*.27f,H*.75f,Copper,-7);
        Slab(.121f,0,.73f*H,.032f,Width*.88f,.055f,Black,-19);
        Slab(.139f,0,.736f*H,.021f,Width*.872f,.021f,Rich ? Ash : Copper,-19);
        Slab(.118f,-.031f,.498f*H,.034f,Width*.66f,.023f,Zinc,17);
        for(int I=0;I<4;++I)
        {
            const float U=Width*(-.21f+.118f*I);
            const float V=H*(.62f+.074f*I-.113f*(I%2));
            Slab(.142f,U,V,.056f,.038f,.07f+.016f*I,Rich ? Zinc : Iron,33-I*16.f);
            if(Rich) Slab(.173f,U,V+.007f,.014f,.018f,.068f,Ash,33-I*16.f);
        }
        const float Cos=std::cos(Yaw*Rad),Sin=std::sin(Yaw*Rad);
        for(auto I=Begin;I<B.pieces.size();++I)
        {
            auto& P=B.pieces[I];
            const float U=P.x;
            P.x=X+Cos*U-Sin*P.y;
            P.y=Y+Sin*U+Cos*P.y;
            P.yaw+=Yaw;
        }
    }

    inline void crystal(Brush& B,float X,float Y,float Z,float H,float W,float Lean,float Yaw,bool Spark)
    {
        const float C=std::cos(Lean*Rad),S=std::sin(Lean*Rad);
        const float U=std::cos(Yaw*Rad), V=std::sin(Yaw*Rad);
        // One cold edge lit by the fracture, with an unlit blue-green
        // face. A narrow glint at the tip vanishes with the mineral.
        B.box(X-S*U*.411f*H,Y-S*V*.411f*H,Z+C*.411f*H,W,W,.822f*H,Glass,Yaw,Lean);
        B.cone(X-S*U*.872f*H,Y-S*V*.872f*H,Z+C*.872f*H,W*1.265f,W*1.265f,.256f*H,Sea,Yaw,Lean);
        const float Edge=C*.52f*W-S*.522f*H;
        B.box(X+U*Edge-.16f*W*V,Y+V*Edge+.16f*W*U,Z+C*.522f*H+S*.52f*W,.013f,W*.202f,H*.544f,
            Sea,Yaw,Lean,0,true);
        if(Spark)
        {
            const float D=C*.46f*W-S*.858f*H;
            const float PX=X+U*D, PY=Y+V*D, PZ=Z+C*.858f*H+S*.46f*W;
            B.box(PX,PY,PZ,.012f,.011f,.14f,Salt,0,0,7,true);
            B.box(PX,PY,PZ,.012f,.109f,.012f,Salt,0,0,7,true);
        }
    }
}

inline void ore(Brush& B,int Stage)
{
    using namespace Detail;
    B.ball(-.02f,0,.085f,1.094f,1.032f,.288f,Iron,17);
    B.ball(-.049f,0,.174f,.841f,.784f,.152f,Black,-22);
    // The circular lip stays broken at the front, showing where the
    // pick went in. Broken and empty states keep this same footprint.
    for(int I=0;I<11;++I)
    {
        const float A=11+32.73f*I, C=std::cos(Rad*A),S=std::sin(Rad*A);
        const float R=.382f+.029f*(I%3);
        const float H=(I==0 || I==10) ? .103f : .219f+.052f*(I%5);
        B.box(C*R,S*R,.452f*H,.185f,.246f,H,I%3==2 ? Scale : Iron,A,-16+I%4*7,12-I%4*8);
        if(I%3!=2) B.box(C*R,S*R,.892f*H,.135f,.179f,.074f,I%2 ? Copper : Scale,A,10,11);
        const float T=(A+10)*Rad;
        B.box(.526f*std::cos(T),.526f*std::sin(T),.046f,.071f,.128f,.085f,
              I%3 ? Scale : Copper,A+23,18,13);
    }
    for(int I=0;I<4;++I)
    {
        B.box(.246f-.048f*I,-.113f+.063f*I,.226f,.117f,.073f,.066f,Scale,24*I,12,28);
        if(Stage) B.box(.387f-.031f*I,.06f-.067f*I,.152f,.071f,.045f,.028f,Zinc,19*I,-19,11);
    }
    if(Stage>=2) return;
    const bool Full=Stage==0;
    ironstone(B,-.047f,.204f,31,Full ? 19.f:13.f,Full ? .624f:.405f,.235f,Full);
    ironstone(B,-.03f,-.139f,-18,12,Full ? .816f:.455f,.32f,Full);
    if(Full)
    {
        ironstone(B,.156f,.036f,9,15,.49f,.249f,true);
        crystal(B,.151f,.027f,.504f,.406f,.086f,-11,-9,true);
        crystal(B,.208f,.095f,.437f,.324f,.073f,-33,42,false);
        crystal(B,-.19f,-.014f,.649f,.413f,.119f,31,4,false);
    }
    crystal(B,.108f,-.254f,.218f,Full ? .466f:.348f,.088f,-23,-25,!Full);
    crystal(B,.132f,-.224f,.237f,.28f,.065f,-42,-17,false);
    crystal(B,.115f,.229f,.241f,.286f,.081f,-31,36,Full);
}

namespace Detail
{
    // U is distance along the lid from the pin. Positive D is the
    // weathered outer face, negative D the hidden plate inside.
    struct Lid
    {
        Brush& B;
        float Angle,C,S;
        static constexpr float PinX=-.242f,PinZ=.54f;
        Lid(Brush& Art,float Pitch) : B(Art),Angle(Pitch),C(std::cos(Pitch*Rad)),S(std::sin(Pitch*Rad)) {}
        float x(float U,float D) const { return PinX+C*U-S*D; }
        float z(float U,float D) const { return PinZ+S*U+C*D; }

        void panel(float U,float Y,float D,float Width,float Length,float Depth,unsigned Tint,float Tilt=0)
        {
            B.box(x(U,D),Y,z(U,D),Width,Length,Depth,Tint,0,Angle+Tilt);
        }
        void cut(float U,float Y,float A,float V,float Gauge,unsigned Tint)
        {
            constexpr float D=-.025f;
            stroke(B,x(U,D),Y,z(U,D),x(A,D),V,z(A,D),Gauge,Tint);
        }
        void roundel(float U,float Y,float Radius,unsigned Tint)
        {
            constexpr float D=-.026f;
            B.tube(x(U,D),Y,z(U,D),2*Radius,2*Radius,.01f,Tint,0,Angle);
        }

        void shell()
        {
            panel(.243f,0,.033f,.508f,.84f,.068f,Black);
            // The slats follow a shallow barrel vault, with copper lashes
            // bent over the crown and keeper teeth hanging from the rim.
            for(int I=0;I<7;++I)
            {
                const float A=(I+.5f)*.448799f,U=.071f*(I+.5f)-.005f;
                const float D=.064f+.062f*std::sin(A),Tilt=std::atan(.392f*std::cos(A))/Rad;
                panel(U,0,D,.083f,.823f,.072f,I%3 ? Iron : Scale,Tilt);
                for(float Side : {-1.f,1.f})
                {
                    panel(U,.316f*Side,D+.044f,.084f,.068f,.027f,Copper,Tilt);
                    if(I%2) panel(U,.316f*Side,D+.062f,.031f,.031f,.019f,Brass,Tilt);
                }
            }
            for(float Side : {-1.f,1.f})
            {
                panel(.244f,.4f*Side,.073f,.34f,.034f,.102f,Iron);
                panel(.458f,.245f*Side,.064f,.119f,.061f,.085f,Brass,-21);
                for(int Tooth=0;Tooth<3;++Tooth)
                {
                    const float Y=Side*(.153f+.064f*Tooth);
                    const float H=Tooth==1 ? .144f:.094f;
                    B.cone(x(.515f,-.021f),Y,z(.515f,-.021f),.046f,.047f,H,Heart,0,Angle+184);
                }
            }
        }

        void falseTide()
        {
            // Two people walk out onto the landing. There are three
            // reflections. The one between them has the horns of the
            // thing that watched from the ferry gate.
            panel(.249f,0,-.009f,.398f,.734f,.022f,Iron);
            for(float Side : {-1.f,1.f})
            {
                panel(.249f,.35f*Side,-.021f,.394f,.016f,.017f,Copper);
                panel(.249f+.188f*Side,0,-.021f,.016f,.689f,.017f,Copper);
                const float Y=.186f*Side;
                for(float Flip : {-1.f,1.f})
                {
                    const float T=.251f+.039f*Flip;
                    const unsigned Tint=Flip>0 ? Heart : Brass;
                    roundel(T+.088f*Flip,Y,.018f,Tint);
                    cut(T+.07f*Flip,Y,T+.023f*Flip,Y,.019f,Tint);
                    cut(T+.023f*Flip,Y,T,Y-.025f*Side,.012f,Tint);
                    cut(T+.023f*Flip,Y,T,Y+.019f*Side,.012f,Tint);
                    cut(T+.045f*Flip,Y-.031f,T+.059f*Flip,Y+.031f,.011f,Tint);
                }
                cut(.162f,Side*.022f,.117f,Side*.074f,.015f,Brass);
                cut(.117f,Side*.074f,.092f,Side*.064f,.013f,Brass);
                cut(.195f,Side*.021f,.167f,Side*.095f,.014f,Brass);
                cut(.164f,Side*.023f,.142f,Side*.036f,.014f,Brass);
            }
            roundel(.16f,0,.023f,Sea);
            panel(.161f,0,-.033f,.031f,.009f,.009f,Black);
            for(int I=0;I<8;++I)
            {
                const float Y=-.318f+.0795f*I, D=I%2 ? .009f : -.009f;
                cut(.252f+D,Y,.252f-D,Y+.0795f,.011f,Sea);
            }
        }
    };

    inline void seal(Brush& B,int Stage)
    {
        // The central lock repeats the ferry eye. The pupil opens when
        // the latch releases, then the shutters close on the empty socket.
        constexpr float Z=.338f;
        B.tube(.274f,0,Z,.32f,.32f,.068f,Black,0,90);
        B.tube(.309f,0,Z,.295f,.295f,.027f,Brass,0,90);
        B.tube(.323f,0,Z,.271f,.271f,.014f,Iron,0,90);
        for(int I=0;I<16;++I)
        {
            const float A=22.5f*I+Stage*11.25f;
            B.box(.334f,.115f*std::sin(A*Rad),Z+.115f*std::cos(A*Rad),
                  .014f,.014f,I%4 ? .023f:.046f,Brass,0,0,A);
        }
        const bool Shut=Stage>=2;
        B.ball(.337f,0,Z,.065f,.178f,Shut ? .029f:.167f,Shut ? Black : Sea,0,0,0,!Shut);
        B.ball(.369f,0,Z,.022f,Stage==1 ? .062f:.032f,Shut ? .018f:.132f,Black);
        for(float S : {-1.f,1.f})
        {
            B.box(.361f,0,Z+S*(Shut?.04f:.086f),.029f,.175f,.035f,Copper,0,0,Stage==2 ? 9.f : 0.f);
            stroke(B,.299f,.108f*S,.419f,.306f,.173f*S,.443f,.038f,Brass);
            stroke(B,.306f,.173f*S,.443f,.293f,.25f*S,.575f,.036f,Copper);
            stroke(B,.293f,.25f*S,.575f,.278f,.208f*S,.663f,.021f,Brass);
            for(int I=0;I<3;++I)
            {
                const float H=.346f-.047f*I;
                stroke(B,.261f,.146f*S,H,.273f,.283f*S,H+.083f,.019f,Brass);
            }
        }
    }

    inline void tally(Brush& B)
    {
        // A sloping panel below the ingot tray. The lip hides its base,
        // but the two rows can be read from the open side of the coffer.
        B.box(-.119f,0,.237f,.139f,.434f,.151f,Iron);
        B.box(-.117f,0,.375f,.035f,.588f,.233f,Scale,0,37);
        B.box(-.101f,0,.387f,.011f,.553f,.206f,Black,0,37);
        const float C=std::cos(37.f*Rad), S=std::sin(37.f*Rad);
        auto Mark=[&](float Y,float H,float V,float T,unsigned Tint)
        {
            constexpr float X=-.095f,Z=.393f;
            stroke(B,X-S*H,Y,Z+C*H,X-S*T,V,Z+C*T,.011f,Tint);
        };
        // Six doorways above, sixteen beds below. Cross over the four
        // uprights at each fifth mark like the old station ledger.
        for(int Row=0;Row<2;++Row)
        {
            const float H=Row ? -.077f:.019f;
            for(int I=0;I<(Row ? 16:6);++I)
            {
                const float Y=(Row ? .232f:.083f)-.029f*I-.014f*(I/5);
                if(I%5==4) Mark(Y+.123f,H+.005f,Y+.021f,H+.049f,Brass);
                else Mark(Y,H,Y-.004f,H+.056f,Heart);
            }
        }
    }
}

inline void hoard(Brush& B,int Stage,Brush* MovingLid=nullptr)
{
    using namespace Detail;
    B.box(0,0,.108f,.514f,.816f,.096f,Iron);
    B.box(0,0,.151f,.438f,.722f,.022f,Black);
    for(float S : {-1.f,1.f})
    {
        B.box(0,S*.383f,.339f,.465f,.057f,.393f,Black);
        B.box(S*.228f,0,.34f,.05f,.796f,.396f,Iron);
        B.box(S*.233f,0,.126f,.064f,.803f,.054f,Copper);
        B.box(S*.234f,0,.511f,.053f,.803f,.027f,Brass);
        B.tube(Detail::Lid::PinX,.231f*S,Detail::Lid::PinZ,.083f,.083f,.204f,Brass,0,0,90);
        for(float R : {-1.f,1.f})
        {
            const float X=.218f*R, Y=.352f*S;
            B.box(X,Y,.321f,.089f,.069f,.408f,Scale);
            B.box(X,Y,.122f,.125f,.132f,.103f,Iron,0,-12*R);
            B.box(X+.061f*R,Y,.064f,.096f,.093f,.097f,Copper,0,-25*R);
            B.cone(X+.09f*R,Y,.043f,.061f,.066f,.101f,Heart,0,180+31*R);
            B.box(X,Y,.435f,.107f,.107f,.041f,Brass);
            B.box(X,Y,.177f,.107f,.107f,.041f,Copper);
            for(float Z : {.224f,.381f}) B.ball(X+.043f*R,Y,Z,.031f,.037f,.037f,Brass);
        }
        B.box(0,.414f*S,.402f,.134f,.065f,.058f,Copper);
        for(int I=0;I<8;++I)
        {
            const float A=45.f*I;
            B.box(.095f*std::cos(A*Rad),.445f*S,.307f+.095f*std::sin(A*Rad),
                  .028f,.026f,.083f,Scale,0,A);
        }
    }
    if(Stage==1)
    {
        // Alternating courses of iron bars. The second course leaves a
        // sliver of the foreign mint's hot stamp visible through the gap.
        B.box(0,0,.266f,.379f,.668f,.231f,Black);
        for(int I=0;I<5;++I)
        {
            const float Y=-.259f+.129f*I;
            B.box(0,Y,.428f,.36f,.116f,.099f,Scale);
            B.box(.02f,Y,.48f,.142f,.067f,.013f,Brass);
            B.box(0,Y,.487f,.028f,.052f,.009f,Straw,24,0,0,true);
        }
        for(float S : {-1.f,1.f})
        {
            B.box(.107f*S,-.007f,.526f,.11f,.472f,.091f,Scale,-8,0,3*S);
            B.box(.105f*S,-.054f,.574f,.082f,.076f,.013f,Sea,37,0,0,true);
        }
    }
    if(Stage>=2)
    {
        tally(B);
        for(int I=0;I<6;++I)
            B.box(-.108f+.032f*I,.129f+.065f*(I%3),.169f,.029f,.063f,.014f,Scale,31*I);
        B.box(-.034f,-.167f,.165f,.07f,.159f,.01f,Copper,27);
    }
    Lid Cover(MovingLid ? *MovingLid : B,Stage==0 ? 0.f : Stage==1 ? 32.f : 99.f);
    Cover.shell();
    if(Stage) Cover.falseTide();
    seal(B,Stage);
}

// From the foot of the board, +Y is to the reader's left. A separate
// pin is returned at the centre, ready to slide on the same local axis.
inline constexpr float orderY(int Order)
{
    return Order==1 ? .244f : Order==2 ? -.244f : 0.f;
}

namespace Detail
{
    inline void signature(Brush& B)
    {
        // Bram cut his name into the old station sign, then filled in
        // the letters with pale wood. The author is legible from the lane.
        auto Line=[&](float U,float V,float A,float H)
        {
            stroke(B,.075f,.224f-U,1.43f+V,.075f,.224f-A,1.43f+H,.016f,Heart);
        };
        for(float X : {0.f,.117f})
        {
            Line(X,0,X,.127f);
            Line(X,.127f,X+.058f,.127f);
            Line(X+.058f,.127f,X+.079f,.102f);
            Line(X+.079f,.102f,X+.079f,.081f);
            Line(X+.079f,.081f,X+.052f,.065f);
            Line(X+.052f,.065f,X,.065f);
        }
        Line(.052f,.065f,.081f,.048f);
        Line(.081f,.048f,.081f,.019f);
        Line(.081f,.019f,.064f,0);
        Line(.064f,0,0,0);
        Line(.15f,.065f,.204f,0);
        Line(.228f,0,.27f,.127f);
        Line(.27f,.127f,.313f,0);
        Line(.243f,.045f,.298f,.045f);
        Line(.346f,0,.346f,.127f);
        Line(.346f,.127f,.396f,.056f);
        Line(.396f,.056f,.446f,.127f);
        Line(.446f,.127f,.446f,0);
    }

    inline void request(Brush& B,int Task)
    {
        const float Y=orderY(Task);
        const float Roll=Task==1 ? -4.f : Task==2 ? 3.f : 1.f;
        constexpr float X=.082f;
        B.box(.057f,Y+.006f,1.013f,.022f,.211f,.332f,Split,0,0,-Roll);
        B.box(.07f,Y,1.024f,.013f,.202f,.33f,Heart,0,0,Roll);
        B.tube(.082f,Y,1.164f,.029f,.029f,.019f,Copper,0,90);
        auto Draw=[&](float U,float V,float A,float H,unsigned Tint,float Width)
        {
            stroke(B,X,Y-U,1.032f+V,X,Y-A,1.032f+H,Width,Tint);
        };
        if(Task==0)
        {
            B.tube(X,Y,1.046f,.135f,.135f,.012f,Iron,0,90);
            B.tube(X+.009f,Y-.025f,1.065f,.123f,.123f,.012f,Heart,0,90);
            Draw(.021f,.02f,.058f,.02f,Brass,.009f);
            Draw(.039f,.003f,.039f,.04f,Brass,.009f);
        }
        else if(Task==1)
        {
            Draw(-.064f,-.036f,.039f,.076f,Bark,.015f);
            B.box(.09f,Y-.034f,1.089f,.017f,.084f,.043f,Iron,0,0,-39);
            B.box(.09f,Y-.062f,1.065f,.019f,.034f,.067f,Copper,0,0,-39);
            for(int I=0;I<2;++I)
            {
                const float V=-.055f-I*.034f;
                Draw(-.055f,V,.053f,V,Bark,.028f);
                B.tube(.099f,Y-.049f,1.032f+V,.022f,.022f,.011f,Split,0,90);
            }
        }
        else
        {
            Draw(-.053f,.07f,.057f,-.045f,Bark,.015f);
            Draw(-.066f,.009f,-.024f,.046f,Iron,.018f);
            Draw(-.024f,.046f,.019f,.082f,Iron,.018f);
            Draw(.019f,.082f,.05f,.086f,Iron,.013f);
            Draw(-.048f,-.065f,.048f,-.065f,Iron,.039f);
            Draw(-.044f,-.061f,.044f,-.061f,Scale,.013f);
        }
        Draw(-.069f,-.128f,.01f,-.128f,Bark,.009f);
        Draw(-.069f,-.143f,-.027f,-.143f,Bark,.007f);
        B.tube(.084f,Y-.058f,.895f,.042f,.044f,.021f,Copper,0,90);
    }
}

inline void board(Brush& B,Brush* MovingPin=nullptr)
{
    using namespace Detail;
    // Two posts straddle the old bedroll. The lowest brace clears the
    // rolled blanket even when the bundle is rotated independently.
    for(float S : {-1.f,1.f})
    {
        const float Y=.409f*S;
        B.box(-.046f,Y,.839f,.088f,.073f,1.702f,Bark);
        B.box(-.046f,Y,.117f,.101f,.082f,.218f,Iron);
        B.box(-.046f,Y,.203f,.115f,.096f,.054f,Copper);
        B.box(-.046f,Y,1.516f,.114f,.094f,.089f,Iron);
        B.box(.017f,Y,1.104f,.052f,.063f,.734f,Split);
        stroke(B,-.042f,Y,.54f,-.042f,Y*.59f,.794f,.061f,Dark);
        B.box(-.036f,S*.344f,1.687f,.261f,.062f,.067f,Bark,0,-14);
        for(float Z : {.841f,1.327f}) B.tube(.049f,Y,Z,.04f,.04f,.023f,Iron,0,90);
    }
    B.box(-.039f,0,.755f,.105f,.82f,.081f,Bark);
    for(int I=0;I<7;++I)
        B.box(.012f,-.326f+.109f*I,1.165f,.057f,.106f,.801f,I%3 ? Bark : Dark);
    B.box(.041f,0,1.49f,.058f,.775f,.199f,Iron);
    B.box(.048f,0,1.596f,.064f,.76f,.022f,Brass);
    B.box(.048f,0,1.383f,.064f,.765f,.022f,Brass);
    signature(B);
    for(float S : {-1.f,1.f})
    {
        B.box(.075f,S*.316f,1.493f,.018f,.085f,.085f,Copper,0,0,45);
        B.box(.088f,S*.316f,1.493f,.016f,.037f,.037f,Brass,0,0,45);
    }
    // Sheet metal awning, scored in alternating strips along the seams.
    B.box(.012f,0,1.732f,.308f,.89f,.039f,Iron,0,-14);
    for(int I=0;I<7;++I) B.box(.02f,(I-3)*.142f,1.76f,.31f,.016f,.018f,Scale,0,-14);
    B.box(.165f,0,1.68f,.031f,.878f,.049f,Copper);
    B.box(.075f,0,.797f,.193f,.82f,.041f,Split);
    B.box(.109f,-.181f,.835f,.029f,.188f,.03f,Iron,6);
    B.box(.107f,.257f,.839f,.064f,.135f,.041f,Heart,-8,0,2);
    B.box(.066f,0,1.31f,.037f,.681f,.051f,Iron);
    B.box(.081f,0,1.309f,.02f,.677f,.014f,Brass);
    for(int I=0;I<3;++I)
    {
        B.tube(.09f,orderY(I),1.31f,.062f,.062f,.023f,Copper,0,90);
        request(B,I);
    }
    auto& Pin=MovingPin ? *MovingPin:B;
    constexpr unsigned Wax=0xce3932;
    Pin.tube(.118f,0,1.31f,.109f,.109f,.046f,Brass,0,90);
    Pin.tube(.144f,0,1.31f,.081f,.081f,.022f,Wax,0,90);
    Pin.box(.157f,0,1.31f,.014f,.036f,.036f,Heart,0,0,45);
    Pin.box(.125f,0,1.256f,.019f,.063f,.053f,Wax);
    Pin.box(.125f,0,1.231f,.019f,.041f,.041f,Wax,0,0,45);
}
}
