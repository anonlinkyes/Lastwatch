#include "WaylineArt.h"

#include <cmath>

namespace Watch::WaylineArt
{
namespace Detail
{
    constexpr unsigned Iron=0x151e25, Slab=0x47454a, Zinc=0x78888b, Timber=0x58372e;
    constexpr unsigned Patina=0x2b5d5c, Brass=0xe8af60, Copper=0xa26a32, Paint=0x964833;
    constexpr unsigned Linen=0xe7bf83, Ember=0xff8c37, Frost=0x60ffeb, Light=0xeaffff;
    constexpr float Radians=.01745329251994f;

    void rod(Brush& B,float X,float Y,float Z,float A,float D,float H,
             float Gauge,unsigned Tint,bool Glow=false)
    {
        const float U=A-X,V=D-Y,W=H-Z,L=std::sqrt(U*U+V*V);
        B.tube(.5f*(X+A),.5f*(Y+D),.5f*(Z+H),Gauge,Gauge,
               std::sqrt(L*L+W*W)+.29f*Gauge,Tint,std::atan2(V,U)/Radians,-std::atan2(L,W)/Radians,0,Glow);
    }

    // Stencilled gate letters on the switch covers. In the view from
    // +X, negative local Y is to the reader's right.
    void stencil(Brush& B,int Index,bool On)
    {
        constexpr float X=.207f,Z=.801f;
        const auto Draw=[&](float U,float V,float U2,float V2)
        {
            rod(B,X,-U,Z+V,X,-U2,Z+V2,.019f,On ? Light:Linen,On);
        };
        if(Index==0)
        {
            Draw(-.06f,-.08f,0,.08f);
            Draw(0,.08f,.06f,-.08f);
            Draw(-.04f,-.024f,.04f,-.024f);
        }
        else if(Index==1)
        {
            Draw(-.051f,-.079f,-.051f,.079f);
            for(float S:{-1.f,1.f})
            {
                Draw(-.051f,S*.079f,.028f,S*.079f);
                Draw(.028f,S*.079f,.055f,S*.043f);
                Draw(.055f,S*.043f,.028f,0);
            }
            Draw(-.051f,0,.028f,0);
        }
        else
        {
            for(float S:{-1.f,1.f})
            {
                Draw(.051f,S*.076f,-.023f,S*.076f);
                Draw(-.023f,S*.076f,-.055f,S*.041f);
            }
            Draw(-.055f,.041f,-.055f,-.041f);
        }
    }

    void frame(Brush& B,int Index,bool On)
    {
        const unsigned Pilot=On ? Frost:Ember;
        // The watch brings three salvaged signal boxes, each drilled
        // for the four bolts left in an old trackside insulator footing.
        B.tube(0,0,.077f,.472f,.472f,.184f,Slab);
        B.tube(0,0,.179f,.441f,.441f,.052f,Iron);
        B.tube(0,0,.221f,.396f,.396f,.053f,Zinc);
        B.tube(0,0,.315f,.269f,.269f,.177f,Patina);
        B.box(-.034f,0,.668f,.148f,.193f,.711f,Timber);
        for(int I=0;I<4;++I)
        {
            const float A=90.f*I*Radians;
            B.tube(.164f*std::cos(A),.164f*std::sin(A),.264f,.043f,.043f,.052f,Iron);
        }
        for(float S:{-1.f,1.f})
        {
            B.box(-.039f,.105f*S,.66f,.157f,.033f,.746f,Iron);
            B.box(-.045f,.127f*S,.696f,.042f,.012f,.677f,Copper);
        }
        // Three turns of a field splice, and a flex running back into
        // the earth. The green core shows through a split in the sleeve.
        for(int I=0;I<3;++I)
            B.tube(0,0,.374f+.036f*I,.303f,.303f,.031f,I==1 ? Copper:Brass,0,0,3);
        rod(B,-.074f,-.211f,.031f,-.123f,-.21f,.25f,.046f,Iron);
        rod(B,-.123f,-.21f,.25f,-.092f,-.21f,.505f,.043f,Iron);
        rod(B,-.092f,-.21f,.505f,.003f,-.163f,.658f,.043f,Copper);
        rod(B,-.091f,-.209f,.505f,-.034f,-.183f,.595f,.045f,Pilot,On);

        B.box(.025f,0,.768f,.282f,.359f,.403f,Iron);
        B.box(.066f,0,.782f,.211f,.343f,.345f,Patina);
        B.box(.172f,0,.792f,.034f,.312f,.303f,Copper);
        B.box(.193f,0,.801f,.022f,.253f,.234f,Iron);
        B.box(.029f,0,.979f,.344f,.408f,.051f,Zinc,0,-4.f);
        B.box(.038f,0,.997f,.326f,.377f,.036f,Paint,0,-4.f);
        stencil(B,Index,On);
        for(float S:{-1.f,1.f})
        {
            for(float Z:{.689f,.906f})
                B.tube(.209f,.113f*S,Z,.017f,.017f,.018f,Brass,0,-90);
            B.tube(-.017f,.189f*S,.795f,.142f,.142f,.035f,Copper,0,0,90);
            B.tube(-.017f,.213f*S,.795f,.11f,.11f,.038f,Pilot,0,0,90,true);
            B.tube(.174f,.094f*S,.623f,.043f,.043f,.111f,Iron,0,-90);
            const float Lift=On ? .09f:-.09f;
            rod(B,.22f,.094f*S,.623f,.268f,.094f*S,.623f+Lift,.018f,Brass);
        }
        B.tube(.269f,0,On ? .714f:.534f,.051f,.051f,.224f,On ? Patina:Paint,0,0,90);
        B.box(-.029f,0,1.032f,.257f,.293f,.047f,Iron);
        B.tube(-.017f,0,1.069f,.229f,.229f,.033f,Brass);
    }

    // A surveyor's heliograph. The locking pin tilts the dish off the
    // ground to face the far shore. Its cracked edge was pieced together
    // with brass stitches instead of replacing the old silvering.
    void mirror(Brush& B,bool On)
    {
        constexpr float Z=1.487f;
        const float Tilt=On ? 7.f:-39.f;
        const float C=std::cos(Tilt*Radians),S=std::sin(Tilt*Radians);
        const auto Disc=[&](float Depth,float Size,float Gauge,unsigned Tint,bool Glow=false)
        {
            B.tube(C*Depth,0,Z+S*Depth,Size,Size,Gauge,Tint,0,Tilt-90.f,0,Glow);
        };
        for(float Side:{-1.f,1.f})
        {
            rod(B,-.043f,.058f*Side,1.057f,0,.266f*Side,1.218f,.052f,Copper);
            rod(B,0,.266f*Side,1.218f,0,.266f*Side,Z,.046f,Iron);
            B.tube(0,.267f*Side,Z,.106f,.106f,.087f,Brass,0,0,90);
            B.tube(0,.319f*Side,Z,.069f,.069f,.022f,Iron,0,0,90);
        }
        B.tube(0,0,Z,.053f,.053f,.524f,Iron,0,0,90);
        Disc(-.032f,.488f,.067f,Iron);
        Disc(.009f,.477f,.025f,Copper);
        Disc(.029f,.431f,.024f,On ? Frost:Patina,On);
        Disc(.047f,.387f,.019f,On ? Light:Zinc);
        Disc(.061f,.304f,.017f,On ? Frost:Patina,On);
        Disc(.072f,.119f,.018f,Brass);
        Disc(.087f,.088f,.029f,On ? Light:Ember,true);
        for(int I=0;I<16;++I)
        {
            const float A=22.5f*I*Radians,Q=22.5f*(I+1)*Radians;
            const float U=.225f*std::sin(A), V=.225f*std::sin(Q);
            rod(B,.031f*C-U*S,.225f*std::cos(A),Z+.031f*S+U*C,
                .031f*C-V*S,.225f*std::cos(Q),Z+.031f*S+V*C,.021f,I==10 ? Iron:Brass);
            if(I%4!=1) continue;
            rod(B,.073f*C-U*S*.21f,.048f*std::cos(A),Z+.073f*S+U*.21f*C,
                .058f*C-U*S,.225f*std::cos(A),Z+.058f*S+U*C,.013f,Iron);
            if(On)
                B.box(.076f*C-U*S*1.17f,.265f*std::cos(A),Z+.076f*S+U*C*1.17f,
                      .028f,.036f,.036f,Light,0,Tilt,45,true);
        }
        for(int I=0;I<3;++I)
            B.box(.093f*C+(.061f+.032f*I)*S,.151f-.024f*I,Z+.093f*S-(.061f+.032f*I)*C,
                  .016f,.05f,.011f,Copper,0,Tilt,-29);
    }

    // Two old station chimes of different lengths, with a hammer on a
    // bowed piece of spring steel. The keeper frees it from its binding.
    void chimes(Brush& B,bool On)
    {
        for(float Side:{-1.f,1.f})
        {
            const float Y=.241f*Side;
            rod(B,-.031f,.067f*Side,1.048f,-.052f,Y,1.242f,.048f,Copper);
            B.tube(-.052f,Y,1.559f,.043f,.043f,.694f,Iron);
            B.tube(-.052f,Y,1.78f,.069f,.069f,.21f,Brass);
            B.tube(-.052f,Y,1.932f,.051f,.051f,.14f,Patina);
            B.ball(-.052f,Y,2.004f,.079f,.079f,.094f,On ? Frost:Zinc,0,0,0,On);
            const float Bottom=Side<0 ? 1.267f:1.423f;
            const float BellY=.118f*Side;
            B.tube(.012f,BellY,1.774f,.032f,.032f,.143f,Iron);
            B.ball(.012f,BellY,1.706f,.124f,.124f,.091f,Brass);
            B.tube(.012f,BellY,.5f*(1.717f+Bottom),.123f,.123f,1.717f-Bottom,Copper);
            B.tube(.012f,BellY,Bottom+.06f,.14f,.14f,.071f,Paint);
            B.tube(.012f,BellY,Bottom+.017f,.157f,.157f,.043f,Brass);
            B.tube(.012f,BellY,Bottom-.012f,.122f,.122f,.022f,Iron);
            B.tube(.012f,BellY,Bottom-.041f,.021f,.021f,.151f,Brass);
            B.ball(.012f,BellY,Bottom-.104f,.052f,.052f,.063f,On ? Frost:Iron,0,0,0,On);
            B.box(.074f,BellY,.5f*(1.741f+Bottom),.012f,.022f,1.589f-Bottom,
                  On ? Light:Iron,0,0,0,On);
            B.box(.08f,BellY,Bottom+.087f,.015f,.049f,.049f,On ? Frost:Brass,0,0,45,On);
        }
        B.box(-.017f,0,1.849f,.129f,.553f,.071f,Timber);
        B.box(.041f,0,1.874f,.033f,.564f,.026f,Brass);
        B.box(.057f,0,1.828f,.029f,.565f,.013f,On ? Frost:Paint,0,0,0,On);
        rod(B,.046f,0,1.073f,.147f,0,1.188f,.024f,Zinc);
        const float Strike=On ? .064f:0.f;
        rod(B,.147f,0,1.188f,.122f,Strike,1.484f,.022f,Zinc);
        B.ball(.122f,Strike,1.484f,.091f,.088f,.104f,Patina);
        B.tube(.122f,Strike,1.484f,.1f,.1f,.027f,Brass);
        if(!On)
        {
            for(int I=0;I<3;++I)
                B.box(.102f,0,1.454f+.033f*I,.045f,.409f,.019f,Paint,0,0,I*3-3);
        }
        else
        {
            for(int I=0;I<5;++I)
                B.box(.044f,.062f*I-.125f,1.983f+.064f*std::sin(.8f*I),.018f,.024f,.024f,
                    I%2 ? Frost:Light,0,0,45,true);
        }
    }

    // A sailmaker stitched the same red triangles on each canvas tip.
    // Connecting the line raises the axle and unfurls all six vanes.
    void mill(Brush& B,bool On)
    {
        const float Hub=On ? 1.807f:1.58f;
        for(float S:{-1.f,1.f})
        {
            rod(B,-.071f,.121f*S,1.041f,-.076f,.023f*S,Hub,.039f,Timber);
            rod(B,-.069f,.113f*S,1.124f,-.063f,.064f*-S,1.453f,.022f,Brass);
            B.tube(-.072f,.102f*S,1.181f,.072f,.072f,.057f,Iron);
        }
        B.tube(-.073f,0,.5f*(Hub+1.08f),.057f,.057f,Hub-1.08f,Patina);
        B.box(-.049f,0,Hub,.294f,.144f,.128f,Iron);
        B.box(-.173f,0,Hub+.028f,.082f,.067f,.214f,Paint);
        B.tube(.014f,0,Hub,.196f,.196f,.12f,Copper,0,-90.f);
        B.tube(.076f,0,Hub,.141f,.141f,.088f,Patina,0,-90.f);
        const float Radius=On ? .269f:.212f;
        for(int I=0;I<6;++I)
        {
            const float A=I*60.f+(On ? 13.f:-15.f),C=std::cos(A*Radians),S=std::sin(A*Radians);
            rod(B,.046f,.041f*C,Hub+.041f*S,.047f,Radius*C,Hub+Radius*S,.021f,Brass);
            const float L=Radius-.105f, R=.105f+L*.5f;
            const float Fold=On ? .043f:.016f;
            B.box(.068f,R*C-Fold*S,Hub+R*S+Fold*C,.024f,L,Fold*2.f,
                I==2 ? Zinc:Linen,0,0,-A);
            B.box(.077f,(Radius-.027f)*C-Fold*S,Hub+(Radius-.027f)*S+Fold*C,
                .023f,.041f,Fold*2.07f,Paint,0,0,-A);
            B.box(.082f,.131f*C-Fold*S,Hub+.131f*S+Fold*C,.014f,.024f,Fold*2.14f,
                On ? Frost:Copper,0,0,-A,On);
            B.ball(.052f,Radius*C,Hub+Radius*S,.035f,.035f,.036f,On ? Light:Brass,0,0,0,On);
        }
        B.tube(.124f,0,Hub,.152f,.152f,.037f,Brass,0,-90.f);
        B.tube(.149f,0,Hub,.111f,.111f,.036f,Iron,0,-90.f);
        B.ball(.172f,0,Hub,.074f,.093f,.093f,On ? Frost:Ember,0,0,0,true);
    }
}

void site(Brush& B,int Index,bool Active)
{
    if(Index<0 || Index>=Wayline::Count) return;
    Detail::frame(B,Index,Active);
    switch(Index)
    {
    case 0: Detail::mirror(B,Active); break;
    case 1: Detail::chimes(B,Active); break;
    case 2: Detail::mill(B,Active); break;
    }
}
}
