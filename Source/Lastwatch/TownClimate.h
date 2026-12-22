#pragma once
#include "ArtTypes.h"
#include "LandscapeRegions.h"
#include "SurvivorArt.h"
#include <cmath>

namespace Watch::TownClimate
{
    // The same timber kit is carried by boat, train and sledge. Local people
    // use snow, sailcloth, or reed screens to keep the weather out.
    inline constexpr unsigned Soils[4][7]={
        {0x607444,0x85634e,0xa67d5b,0xb28f72,0x976e50,0x858b4d,0x5a6a3e},
        {0xd1dce4,0xa6978d,0xaba4a0,0xb5aba5,0x83787a,0xb7cdd6,0xc8d5dd},
        {0xeab266,0xcf8b54,0xcf8553,0xe0a46d,0xb46e46,0xba8c48,0xb7a458},
        {0xf8dd9f,0xb99469,0xb99562,0xd5b986,0x9c7e58,0xbab56d,0x839854}
    };

    namespace Yard
    {
        using namespace SurvivorArt::Salvage;

        inline void plank(Brush& B,float X,float Y,float Z,float U,float V,float W,
                          float Width,float Height,unsigned Paint,float Roll=0.f)
        {
            const float DX=U-X,DY=V-Y,DZ=W-Z;
            const float Run=std::sqrt(DX*DX+DY*DY);
            B.box((X+U)*.5f,(Y+V)*.5f,(Z+W)*.5f,std::sqrt(Run*Run+DZ*DZ)+.017f,Width,Height,Paint,
                std::atan2(DY,DX)/Radians,std::atan2(DZ,Run)/Radians,Roll);
        }

        // A hand-sewn creel with an open neck and iron hoops. One line
        // of wicker has been backed with a spare strip of sailcloth.
        inline void creel(Brush& B,float X,float Y,float Z,float Size)
        {
            B.tube(X,Y,Z+.24f*Size,.56f*Size,.56f*Size,.46f*Size,Oak);
            for (int I=0;I<9;++I)
            {
                const float A=I*40.f*Radians;
                B.tube(X+.278f*Size*std::cos(A),Y+.278f*Size*std::sin(A),Z+.25f*Size,
                    .038f*Size,.038f*Size,.48f*Size,I%3 ? Split : Sap);
            }
            for (int I=0;I<4;++I)
                B.tube(X,Y,Z+(.047f+.136f*I)*Size,.618f*Size,.618f*Size,
                    (I==2 ? .074f : .031f)*Size,I==2 ? Canvas : Char);
            B.tube(X,Y,Z+.479f*Size,.53f*Size,.53f*Size,.053f*Size,Sap);
            B.tube(X,Y,Z+.511f*Size,.397f*Size,.397f*Size,.014f*Size,Char);
        }

        // Held on blocks while a rotten plank is replaced. The bow lifts
        // and the strakes close to a stem, leaving an open hull with two
        // seats and a short mast. Reuse the warm wood and petrol paint
        // of the fishing stall in all the repair work.
        inline void skiff(Brush& B)
        {
            const auto First=B.pieces.size();
            struct Rib { float At,Width,Rise; };
            constexpr Rib Hull[]={{-2.24f,.388f,.236f},{-1.68f,.658f,.079f},{-.81f,.782f,.028f},
                {.17f,.828f,.012f},{1.068f,.708f,.067f},{1.946f,.388f,.246f},{2.544f,.024f,.525f}};
            for (float X : {-1.231f,.916f})
            {
                B.box(X,0,.378f,.186f,1.678f,.151f,Beam);
                for (float S : {-1.f,1.f})
                {
                    B.box(X,S*.716f,.192f,.138f,.158f,.473f,Fir,0,0,-14.f*S);
                    B.box(X,S*.535f,.51f,.214f,.17f,.272f,Greywood,0,0,17.f*S);
                }
            }
            for (int I=0;I<6;++I)
            {
                const Rib A=Hull[I],Z=Hull[I+1];
                plank(B,A.At,0,.454f+A.Rise*.46f,Z.At,0,.454f+Z.Rise*.46f,
                    (A.Width+Z.Width)*.57f,.087f,Beam);
                for (float S : {-1.f,1.f})
                {
                    for (int J=0;J<5;++J)
                    {
                        const float T=(J+.5f)*.2f;
                        const float Side=S*(.56f+.44f*std::sqrt(T));
                        const float H=.443f+.905f*T;
                        const float Rise=.46f+.54f*T;
                        const bool New=I==2 && S<0 && J==3;
                        const unsigned Color=New ? Split : J==4 ? Canvas : J==0 ? Char : Petrol;
                        plank(B,A.At,A.Width*Side,H+A.Rise*Rise,Z.At,Z.Width*Side,H+Z.Rise*Rise,
                            .071f,.204f,Color,S*(21.f-3.35f*J));
                    }
                    plank(B,A.At,A.Width*S,1.38f+A.Rise,Z.At,Z.Width*S,1.38f+Z.Rise,.142f,.083f,Oak);
                    B.tube(A.At,S*A.Width,1.431f+A.Rise,.052f,.052f,.032f,Iron);
                    if (I>0)
                    {
                        strut(B,A.At,S*A.Width*.55f,.484f+A.Rise*.46f,
                            A.At,S*A.Width*.92f,1.36f+A.Rise,.084f,Fir);
                        if (S<0)
                            B.tube(A.At,-A.Width-.018f,1.27f+A.Rise,.058f,.058f,.085f,Brass,0,0,90);
                    }
                }
            }
            B.box(-2.246f,0,1.04f,.089f,.68f,1.077f,Petrol);
            B.box(-2.25f,0,1.63f,.142f,.867f,.097f,Oak);
            strut(B,2.519f,0,.673f,2.575f,0,2.046f,.113f,Beam);
            B.box(-1.316f,0,1.157f,.362f,1.327f,.079f,Greywood);
            B.box(.814f,0,1.113f,.371f,1.356f,.077f,Fir);
            strut(B,.804f,0,.478f,.437f,0,3.935f,.137f,Beam);
            strut(B,-2.21f,0,1.648f,.45f,0,3.857f,.029f,Char);
            strut(B,2.534f,0,1.996f,.457f,0,3.842f,.034f,Sap);
            strut(B,.58f,0,2.685f,-1.62f,0,1.908f,.086f,Oak);
            for (int I=0;I<7;++I)
            {
                // The mainsail is bundled around the boom and lashed at
                // three points. A loose rag below it carries the old red.
                const float X=-1.427f+.296f*I;
                B.box(X,0,2.053f+.105f*I,.338f,.199f,.226f+.029f*(I%2),I==4 ? Greywood : Canvas,0,19);
                if (I%3==0)
                    B.box(X,0,2.053f+.105f*I,.064f,.233f,.271f,Char,0,19);
            }
            B.box(-1.448f,-.023f,1.802f,.196f,.063f,.482f,Rust,9,-21,4);
            creel(B,-1.315f,-.087f,1.198f,1.043f);
            creel(B,-.597f,.039f,.514f,1.21f);
            // A long oar on the open side is held in place with two ties.
            strut(B,-1.726f,-.807f,1.628f,1.473f,-.979f,1.181f,.078f,Sap);
            plank(B,.95f,-.962f,1.254f,1.952f,-.994f,1.11f,.094f,.235f,Greywood);
            for (float X : {-.86f,.44f})
                strut(B,X,-.765f,1.373f,X,-.986f,1.48f,.067f,Char);
            place(B,First,-7.98f,10.809f,69.f);
        }

        inline void jug(Brush& B,float X,float Y,float Z,float H,unsigned Clay)
        {
            B.ball(X,Y,Z+.377f*H,.611f*H,.611f*H,.744f*H,Clay);
            B.tube(X,Y,Z+.063f*H,.357f*H,.357f*H,.143f*H,Clay);
            B.tube(X,Y,Z+.435f*H,.617f*H,.617f*H,.067f*H,Canvas);
            B.tube(X,Y,Z+.758f*H,.256f*H,.256f*H,.232f*H,Clay);
            B.tube(X,Y,Z+.871f*H,.337f*H,.337f*H,.063f*H,Sap);
            B.tube(X,Y,Z+.907f*H,.228f*H,.228f*H,.018f*H,Char);
            for (float S : {-1.f,1.f})
            {
                strut(B,X+.125f*S*H,Y,Z+.798f*H,X+.297f*S*H,Y,Z+.754f*H,.055f*H,Clay);
                strut(B,X+.297f*S*H,Y,Z+.754f*H,X+.243f*S*H,Y,Z+.533f*H,.055f*H,Clay);
            }
        }

        // Water is stored on a raised rack beneath a sagging reed shade.
        // A gutter under its low side ends over a salvaged collection drum.
        inline void waterStore(Brush& B)
        {
            const auto First=B.pieces.size();
            const auto Height=[](float X,float Y)
            {
                return 2.664f+.129f*X+.243f*Y+.059f*X*X;
            };
            for (float S : {-1.f,1.f})
            {
                const float X=1.76f*S;
                for (float Y : {-.827f,.827f})
                {
                    const float Z=Height(X,Y);
                    B.tube(X,Y,Z*.51f,.135f,.146f,Z*1.068f,Beam);
                    B.tube(X,Y,Z-.21f,.148f,.157f,.176f,Rust);
                    B.tube(X,Y,Z-.163f,.154f,.167f,.043f,Canvas);
                    strut(B,X,Y,Z-.68f,X-.582f*S,Y,Z-.133f,.079f,Fir);
                }
                strut(B,X,-1.073f,Height(X,-1.073f),X,1.106f,Height(X,1.106f),.127f,Oak);
            }
            for (int I=0;I<21;++I)
            {
                const float X=(I-10.f)*.21f;
                const float Tip=1.052f+.038f*((I*17)%5);
                const unsigned Reed=I==3 || I==4 || I==16 ? Rust : I%4 ? Canvas : Sap;
                plank(B,X,-1.009f,Height(X,-1.009f)+.102f,X,Tip,Height(X,Tip)+.102f,
                    .221f,.084f,Reed,7.f+X*6.f);
                if (I%4!=1)
                    B.box(X,Tip,Height(X,Tip)-.049f,.178f,.046f,.308f+.064f*(I%3),Reed,0,0,-13);
                if (I==20) continue;
                for (float Side : {-1.f,1.f})
                {
                    const float Y=Side*.848f;
                    strut(B,X,Y,Height(X,Y),X+.21f,Y,Height(X+.21f,Y),.086f,Beam);
                }
            }
            for (int I=0;I<13;++I)
            {
                const float X=I*.249f-1.503f;
                const float Z=Height(X,-.889f);
                B.box(X,-.895f,(Z+.332f)*.5f,.209f,.069f,Z-.331f,I%4 ? Greywood : Fir,0,(I%3-1)*1.8f);
            }
            B.box(-.091f,.139f,.94f,2.928f,.829f,.136f,Oak);
            for (float X : {-1.339f,1.161f})
                for (float Y : {-.149f,.45f})
                    B.box(X,Y,.467f,.134f,.136f,.935f,Beam);
            jug(B,-1.097f,.174f,1.009f,1.074f,Rust);
            jug(B,-.381f,.073f,1.009f,.922f,Petrol);
            jug(B,.278f,.191f,1.009f,.833f,Ochre);
            jug(B,.992f,.131f,1.009f,1.082f,Rust);
            plank(B,-2.205f,-1.012f,2.108f,1.833f,-1.012f,2.443f,.216f,.14f,Zinc);
            for (float X : {-1.76f,-.39f,1.76f})
                strut(B,X,-.844f,Height(X,-.844f),X,-1.074f,2.24f+X*.083f,.056f,Iron);
            strut(B,-2.18f,-1.012f,2.108f,-2.18f,-1.012f,1.889f,.119f,Tin);
            strut(B,-2.18f,-1.012f,1.889f,-2.15f,-.572f,1.029f,.108f,Zinc);
            drum(B,-2.15f,-.544f,Petrol);
            place(B,First,-8.305f,-10.954f,-72.f);
        }
    }

    inline void adapt(Brush& World,unsigned Seed)
    {
        const int Province=int(Regions::biome(Seed));
        if(!Province) return;
        constexpr float Rad=.01745329252f;
        const auto Size=World.pieces.size();
        unsigned Index=Seed*977u;
        auto Rand=[&]()
        {
            Index=1664525u*Index+1013904223u;
            return float(Index>>8)/16777216.f;
        };
        for(decltype(World.pieces.size()) I=0;I<Size;++I)
        {
            for(int Color=0;Color<7;++Color)
                if(World.pieces[I].rgb==Soils[0][Color])
                { World.pieces[I].rgb=Soils[Province][Color]; break; }

            // The seams of each pitched sheet remain visible where the wind
            // has stripped its snow. All accents live outside the living yard.
            auto P=World.pieces[I];
            if(P.kind || P.z<2.13f || P.sx<.505f || P.sx>.568f ||
               P.sy<2.88f || P.sz>.060f || std::abs(P.roll)<11.f) continue;
            const float C=std::cos(P.yaw*Rad), S=std::sin(P.yaw*Rad);
            const float Down=std::cos(P.roll*Rad), Fall=std::sin(P.roll*Rad);
            const float Side=P.roll>0 ? 1.f : -1.f;
            if(Province==Regions::Boreal)
            {
                const float Coverage=.71f+.28f*Rand();
                const float Offset=Side*P.sy*(1-Coverage)*.5f;
                const float Depth=.077f+Rand()*.118f;
                const float X=P.x-Offset*S*Down, Y=P.y+Offset*C*Down, Z=P.z+.079f-Offset*Fall;
                World.box(X,Y,Z,P.sx*1.021f,P.sy*Coverage,Depth,
                    Coverage>.82f ? 0xe2edf2:0xc8d5dd,P.yaw,0,P.roll);
                const float Tip=Side*P.sy*.5f;
                const float EdgeX=P.x-Tip*S*Down,EdgeY=P.y+Tip*C*Down,EdgeZ=P.z-Tip*Fall;
                World.ball(EdgeX,EdgeY,EdgeZ+.08f,P.sx*1.16f,.311f,Depth*1.5f,0xd1dce4,P.yaw,0,P.roll);
                if(Rand()>.41f)
                {
                    const float H=.14f+.43f*Rand(), U=.37f*(Rand()-.5f);
                    World.cone(EdgeX+C*U,EdgeY+S*U,EdgeZ-H*.43f,.059f,.047f,H,0xa9cbd8,P.yaw,176.f);
                }
            }
            else if(Province==Regions::Desert)
            {
                // Strips of woven canopy tied over the noon-facing slopes.
                if(C*Side-.62f*S*Side>.06f)
                {
                    World.box(P.x,P.y,P.z+.132f,P.sx*.98f,P.sy*1.06f,.041f,
                        Rand()>.16f?0xb9a57e:0x9f6040,P.yaw,0,P.roll);
                    const float A=Side*P.sy*.528f;
                    const float H=.16f+Rand()*.21f;
                    World.box(P.x-A*S*Down,P.y+A*C*Down,P.z+.12f-A*Fall-H*.45f,
                        P.sx*.97f,.025f,H,0xb9a57e,P.yaw,0,Side*14.f);
                }
            }
            else if(Rand()>.32f)
            {
                // Painted salvage hammered onto the leaky end of the roof.
                const float Span=.77f+Rand()*1.49f, A=Side*(P.sy-Span)*.5f;
                World.box(P.x-A*S*Down,P.y+A*C*Down,P.z+.11f-A*Fall,
                    P.sx*.956f,Span,.049f,Rand()>.39f ? 0x376063 : 0x2b5d5c,P.yaw,0,P.roll);
            }
        }
        for(int Side:{-1,1})
            for(int I=0;I<41;++I)
            {
                const float X=I*1.06f-6.43f+Rand()*.61f;
                const float Y=(11.64f+Rand()*1.06f)*Side;
                if(Province==Regions::Boreal)
                    World.ball(X,Y,-.136f,1.3f+Rand()*2.54f,1.f+Rand(),.49f+Rand()*.68f,
                        I%3 ? 0xd1dce4 : 0xc8d5dd,Rand()*23.f);
                else if(Province==Regions::Desert)
                    World.ball(X,Y,-.125f,2.f+Rand()*3.f,1.13f+Rand(),.29f+Rand()*.47f,
                        I%3 ? 0xeab266 : 0xe0a46d,-12.f);
                else if(!(I%3))
                {
                    // Low piles of net floats wrapped in salvaged black line.
                    const int Count=I%4+1;
                    for(int J=0;J<Count;++J)
                    {
                        const float CX=X+.251f*J;
                        World.ball(CX,Y,.134f,.243f,.254f,.268f,J%2?0xc5743a:0xb9a57e);
                        World.tube(CX,Y,.134f,.258f,.27f,.035f,0x382d2d,8.f,85.f);
                    }
                }
            }
        if (Province==Regions::Desert) Yard::waterStore(World);
        else if (Province==Regions::Island) Yard::skiff(World);
    }
}
