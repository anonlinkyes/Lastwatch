#include "FallOfHome.h"
#include "SurvivorArt.h"
#include "SculptProfiles.h"
#include "FerryGiant.h"

namespace FallOfHome
{
namespace Detail
{
    using V = FVector;
    using B = Watch::Brush;
    using Q = FQuat;
    using R = FRotator;
    using T = FTransform;

    constexpr uint32 Ink = 0x181927, Ash = 0x332938, Cinder = 0x462d32, Bark = 0x58372e;
    constexpr uint32 Oak = 0x92532f, Pine = 0xc78648, Toast = 0x794139, Paper = 0xf3d898;
    constexpr uint32 Coal = 0x211c24, Iron = 0x354153, Stone = 0x626579, Chalk = 0xb69a80;
    constexpr uint32 Cloth = 0xb22d30, Wine = 0x752530, Orange = 0xff6126, CoalRed = 0xd63721;
    constexpr uint32 Hot = 0xffcd5d, Gold = 0xf4b759, Brass = 0xb56a39, Pearl = 0xfff4ca;
    constexpr uint32 Abyss = 0x141625, Scale = 0x283244, Fin = 0x49566c, Bone = 0xd9bd93;
    constexpr uint32 Deep = 0x0c4356, Jade = 0x1d877d, Current = 0x57fff3, White = 0xc5ffff;

    float smooth(float From, float To, float At)
    {
        const float P = FMath::Clamp((At-From)/(To-From),0.f,1.f);
        return P*P*(3.f-2.f*P);
    }

    float beat(float Start, float Peak, float End, float At)
    {
        return smooth(Start,Peak,At)*(1.f-smooth(Peak,End,At));
    }

    V mix(const V& A, const V& C, float Weight) { return FMath::Lerp(A,C,double(Weight)); }
    T pose(const V& Point, const R& Turn = R::ZeroRotator, const V& Size = V::OneVector)
    {
        return T(Turn,Point*100.,Size);
    }
    V here(const T& Basis, const V& Local) { return Basis.TransformPosition(Local*100.)*.01; }

    // Timbers, strips of metal, rope and rigging run between two real points.
    void rail(B& Art, const V& A, const V& C, float Width, uint32 Paint, bool Glow = false)
    {
        const V Mid = (A+C)*.5, D = C-A;
        const R Axis = D.Rotation();
        Art.box(float(Mid.X),float(Mid.Y),float(Mid.Z),float(D.Size())+.12f*Width,Width,Width,
                Paint,float(Axis.Yaw),float(Axis.Pitch),0,Glow);
    }

    void rim(B& Art, float X, float Y, float Z, float Ry, float Rz, float Width,
             uint32 Paint, int32 Segments = 24, bool Glow = false)
    {
        for (int32 I = 0; I < Segments; ++I)
        {
            const float A = I*2.f*UE_PI/Segments, C = (I+1)*2.f*UE_PI/Segments;
            rail(Art,V(X,Y+Ry*FMath::Cos(A),Z+Rz*FMath::Sin(A)),
                 V(X,Y+Ry*FMath::Cos(C),Z+Rz*FMath::Sin(C)),Width,Paint,Glow);
        }
    }

    // These walls close the stage in every viewing direction. Offset timber
    // heights leave the line of the surrounding spruce ridge visible.
    void backdrop(B& Art)
    {
        Art.box(6,0,-.42f,69,52,.72f,Ash);
        for (int32 I = 0; I < 66; ++I)
        {
            const float A = I*2.f*UE_PI/66.f+.021f*FMath::Sin(I*1.7f);
            const float X = 5.f+(22.f+I%4)*FMath::Cos(A), Y = (19.f+I%3)*FMath::Sin(A);
            const float H = 8.5f + (I*37%13)*.54f+1.31f*FMath::Sin(I*3.71f);
            Art.ball(X,Y,H*.17f,6,6.4f,H*.83f,Ink,17.f*I,0,5.f*(I%5));
            // Tufts hang below one side of each tier. The broken profile
            // keeps the spruce distinct from the two round tower roofs.
            for (int32 Row = 0; Row < 5; ++Row)
            {
                const float Z = H*(.418f+.118f*Row), Width = 4.39f-.799f*Row;
                const float Turn = 69.f*I+142.f*Row;
                const float Dx = .36f*Width*FMath::Cos(Turn*UE_PI/180.f);
                const float Dy = .36f*Width*FMath::Sin(Turn*UE_PI/180.f);
                Art.cone(X,Y,Z,Width,Width*.93f,H*(.365f-.021f*Row),I%2 ? Ink : Abyss,
                         Turn,-4.f,3.f);
                if (X > 9.f || I%2)
                    Art.ball(X+Dx,Y+Dy,Z-.086f*H,.81f*Width,.31f*Width,.63f,
                             Row%2 ? Abyss : Ink,Turn,-36.f);
            }
        }
        for (int32 Side : {-1,1})
        {
            const float S = float(Side);
            for (int32 I = 0; I < 51; ++I)
            {
                const float X = -7.f+I*.575f, H = 3.4f+(I*43%9)*.15f;
                Art.tube(X,S*10.6f,H*.5f,.61f,.61f,H,I%2 ? Bark : Cinder);
                Art.cone(X,S*10.6f,H+.26f,.59f,.59f,.52f,Toast);
            }
            for (int32 I = 0; I < 21; ++I)
            {
                const float X = Side < 0 ? -7.f : 21.f;
                Art.box(X,(I-10)*1.12f,2.2f,.7f,1.19f,4.6f,Bark);
            }
            // Narrow timber towers with warm slits high in the smoke.
            for (int32 Row = 0; Row < 3; ++Row)
            {
                const float X = 1.f+8.7f*Row, Y = (8.f+Row*.3f)*S;
                const float H = 4.8f+Row*.9f;
                Art.tube(X,Y,H*.47f,3.6f,3.6f,H,Stone);
                Art.tube(X,Y,H-.5f,3.87f,3.87f,.32f,Ash);
                Art.tube(X,Y,H+.3f,3.2f,3.2f,1.5f,Hot,0,0,0,true);
                for (int32 N = 0; N < 14; ++N)
                {
                    const float A = 2.f*UE_PI*N/14.f;
                    Art.box(X+1.56f*FMath::Cos(A),Y+1.56f*FMath::Sin(A),H+.3f,.36f,.36f,1.6f,Bark);
                }
                Art.cone(X,Y,H+2.28f,4.9f,4.9f,2.9f,Iron);
                Art.cone(X,Y,H+3.64f,.59f,.59f,1.5f,Brass);
            }
        }
    }

    void road(B& Art)
    {
        // Uneven ferry landing. Paired fastenings, tar seams and patches of
        // wet brass in the cracks catch firelight at the fallen viewpoint.
        for (int32 I = 0; I < 69; ++I)
        {
            const float X = -4.3f+.325f*I;
            for (int32 Side : {-1,1})
            {
                const float S = float(Side);
                const uint32 Color = (I+Side)%4 == 0 ? Toast : I%3 ? Bark : Cinder;
                Art.box(X,S*2.45f,-.073f,.316f,4.89f,.135f,Color);
                for (float Distance : {.21f,2.92f})
                    Art.tube(X,S*Distance,.003f,.041f,.041f,.014f,Iron);
                Art.box(X+(I%3)*.04f,.57f*S*(1+(I*17%7)),.001f,.009f,.64f,.004f,Cinder);
            }
            if (I%4 == 0) Art.box(X,.9f*FMath::Sin(I*2.f),.005f,.065f,1.25f,.006f,Iron);
        }
        for (int32 Side : {-1,1})
        {
            const float S = float(Side);
            Art.box(5.7f,S*3.36f,.09f,19.7f,.27f,.19f,Toast);
            for (int32 I = 0; I < 8; ++I)
            {
                const float X = -2.9f + 2.f*I;
                Art.tube(X,S*3.27f,.36f,.31f,.31f,.78f,Bark);
                for (float H : {.47f,.54f,.61f})
                    Art.tube(X,S*3.27f,H,.337f,.337f,.058f,I%2 ? Pine : Chalk);
                if (I < 7 && I != 5)
                {
                    rail(Art,V(X,S*3.27,.48),V(X+1,S*3.27,.29),.045f,Chalk);
                    rail(Art,V(X+1,S*3.27,.29),V(X+2,S*3.27,.48),.045f,Chalk);
                }
            }
            for (int32 I = 0; I < 60; ++I)
            {
                const float X = .13f+I*.228f;
                const float Y = S*(2.11f+.128f*(I*31%11));
                Art.box(X,Y,.033f,.14f+.08f*(I%5),.052f,.049f,I%4 ? Ash : Oak,137.5f*I,0,7);
            }
        }
    }

    void desk(B& Art, B& Skiff, B& Lantern)
    {
        // The opening shot looks down at a tiny ferry made from offcuts.
        // A much larger version of this red sail hangs over the gate.
        constexpr float X = -1.02f, Y = -.89f;
        for (int32 I = 0; I < 6; ++I)
            Art.box(X+.143f*(I-2.5f),-1.27f,.884f,.14f,1.82f,.073f,I%3 ? Bark : Oak);
        for (int32 Side : {-1,1})
        {
            Art.box(X+.3f*Side,-1.24f,.80f,.09f,1.82f,.14f,Toast);
            for (float Lateral : {-1.99f,-.55f}) Art.box(X+.3f*Side,Lateral,.39f,.11f,.11f,.8f,Oak);
        }
        Art.tube(X,Y,.957f,.71f,.71f,.082f,Iron);
        Art.tube(X,Y,.993f,.735f,.735f,.029f,Chalk);
        Art.tube(X,Y,1.010f,.687f,.687f,.016f,Deep);
        for (int32 I = 0; I < 24; ++I)
        {
            const float A = 2.f*UE_PI*I/24.f;
            const float Radius = .238f+.021f*(I%4);
            Art.box(X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A),1.019f,.052f,.004f,.001f,
                    I%3 ? Jade : Gold,90.f+15.f*I);
        }
        Art.box(X,-1.59f,.935f,.63f,.35f,.018f,Paper,-14);
        // The same wax stamp appears on the four letters in Mercy.
        auto Leaf = [](float U, float W)
        {
            return V(-1.02+.9703*U+.2419*W,-1.59-.2419*U+.9703*W,.946);
        };
        for (int32 I = 0; I < 7; ++I)
        {
            const float U = .241f-I*.054f;
            for (int32 J = 0; J < 3; ++J)
            {
                if (J && (!I || (I == 4 && J == 2))) continue;
                const float W = -.117f+.081f*J;
                const float L = .036f+.009f*((I*2+J)%4);
                rail(Art,Leaf(U,W),Leaf(U-.004f,W+.52f*L),.003f,Bark);
                rail(Art,Leaf(U-.004f,W+.52f*L),Leaf(U+.006f,W+L),.003f,Bark);
                rail(Art,Leaf(U-.006f,W+.37f*L),Leaf(U+.009f,W+.46f*L),.002f,Bark);
            }
        }
        rail(Art,Leaf(-.174f,-.108f),Leaf(-.187f,-.063f),.004f,Ink);
        rail(Art,Leaf(-.187f,-.063f),Leaf(-.152f,-.081f),.004f,Ink);
        rail(Art,Leaf(-.152f,-.081f),Leaf(-.181f,-.007f),.004f,Ink);
        Art.box(-1.224f,-1.471f,.947f,.162f,.034f,.005f,Wine,-14);
        Art.ball(-1.177f,-1.484f,.95f,.095f,.088f,.018f,Wine);
        Art.tube(-1.177f,-1.484f,.959f,.072f,.072f,.006f,Cloth);
        Art.box(-1.177f,-1.484f,.963f,.027f,.027f,.004f,Brass,31);
        Art.tube(-1.3f,-1.823f,1.021f,.107f,.107f,.195f,Ink);
        Art.tube(-1.3f,-1.823f,1.111f,.111f,.111f,.027f,Brass);
        Art.box(-1.36f,-1.29f,.94f,.015f,.31f,.014f,Pine,-8);
        // Three corks in the same order as Ada's net at Mercy, and
        // one spare brass link left on the desk by the ferryman.
        rail(Art,V(-1.34,-.536,.931),V(-1.018,-.413,.931),.007f,Paper);
        for (int32 I=0; I<3; ++I)
            Art.ball(-1.228f+I*.044f,-.493f+I*.017f,.942f,.036f,.037f,.041f,I==1 ? Cloth : Gold);
        for (int32 I=0; I<12; ++I)
        {
            const float A=I*UE_PI/6.f, Next=(I+1)*UE_PI/6.f;
            rail(Art,V(-1.32+.054*FMath::Cos(A),-.637+.031*FMath::Sin(A),.935),
                     V(-1.32+.054*FMath::Cos(Next),-.637+.031*FMath::Sin(Next),.935),.016f,Brass);
        }
        Skiff.ball(0,0,.007f,.163f,.386f,.09f,Oak);
        Skiff.box(0,0,.038f,.134f,.32f,.027f,Paper);
        Skiff.tube(0,0,.16f,.013f,.013f,.28f,Brass);
        for (int32 Side : {-1,1})
        {
            const float S = float(Side);
            Skiff.box(.064f*S,0,.058f,.02f,.323f,.034f,Deep);
            for (int32 I = 0; I < 4; ++I)
                Skiff.ball(.077f*S,.081f*(I-1.5f),.052f,.016f,.022f,.022f,Gold);
            rail(Skiff,V(.063*S,0,.069),V(0,.158*S,.077),.011f,Pine);
            rail(Skiff,V(0,.149*S,.069),V(0,0,.292),.005f,Bark);
        }
        for (int32 I = 0; I < 14; ++I)
        {
            const float L = .121f-.0084f*I;
            Skiff.box(-.022f*FMath::Sin(I*.22f),-.54f*L,.094f+I*.013f,.012f,L,.014f,I==1 ? Gold : Cloth);
            Skiff.box(.015f,.59f*L,.092f+I*.0105f,.011f,L,.011f,Paper);
        }
        Skiff.box(0,-.036f,.286f,.003f,.072f,.024f,Cloth);

        Art.box(-.58f,-1.78f,1.52f,.12f,.12f,3.1f,Bark);
        Art.box(-.58f,-1.35f,2.03f,.112f,1.05f,.087f,Toast);
        rail(Art,V(-.58,-1.76,1.6),V(-.58,-1.33,2.01),.078f,Oak);
        Lantern.tube(0,0,-.182f,.015f,.015f,.37f,Brass);
        Lantern.ball(0,0,-.475f,.181f,.181f,.278f,Hot,0,0,0,true);
        Lantern.cone(0,0,-.33f,.29f,.29f,.12f,Brass);
        for (float H : {-.589f,-.376f})
            Lantern.tube(0,0,H,.236f,.236f,.036f,Iron);
        for (int32 I = 0; I < 4; ++I)
            Lantern.tube(.089f*(I<2 ? -1.f : 1.f),.068f*(I%2 ? -1.f : 1.f),-.48f,.016f,.016f,.218f,Brass);
    }

    void house(B& Art, B& Roof, B& Frame, float X, float S)
    {
        constexpr float Width = 6.3f;
        const float Y = 6.18f*S;
        Art.box(X,Y,.21f,Width,4.4f,.44f,Stone);
        Art.box(X,Y,1.75f,Width,4.17f,2.96f,Cinder);
        for (int32 I = 0; I < 15; ++I)
            Art.box(X,Y-2.09f*S,.45f+.184f*I,Width,.115f,.16f,I%3 ? Bark : Toast);
        for (int32 I = -2; I <= 2; ++I)
        {
            const float Edge = X+I*1.54f;
            Art.box(Edge,Y-2.215f*S,1.68f,.19f,.22f,3.39f,Coal);
            if (I == 2) continue;
            const float Mid = Edge+.77f;
            Art.box(Mid,Y-2.175f*S,1.78f,1.16f,.17f,1.62f,Ink);
            for (int32 Pane = 0; Pane < 6; ++Pane)
                Art.box(Mid+(Pane%2 ? .235f : -.235f),Y-2.265f*S,1.33f+(Pane/2)*.45f,.41f,.033f,.385f,
                        (Pane+I)%3 ? Hot : Orange,0,0,0,true);
            Art.box(Mid,Y-2.3f*S,.97f,1.33f,.37f,.135f,Pine);
            if (I != 0) Art.box(Mid,Y-2.31f*S,1.81f,1.58f,.08f,.17f,Toast,0,24.f*I);
        }
        for (float Z : {.41f,2.91f,3.17f}) Art.box(X,Y-2.22f*S,Z,Width+.2f,.29f,.17f,Coal);
        // Slates and ribs stay together as each section shears away.
        for (int32 I = 0; I < 9; ++I)
        {
            const float Along = I*.34f;
            Roof.box(0,-S*Along,.06f-Along*.72f,6.96f,.55f,.153f,I%2 ? Iron : Ink,0,0,-36.f*S);
            for (int32 J = 0; J < 9; ++J)
            {
                const float Dx = -.16f*(I%2)-2.95f+.72f*J;
                Roof.box(Dx,-S*Along,.174f-Along*.72f,.69f,.472f,.09f,
                         (J+I)%5 ? Ash : Stone,0,0,-36.f*S);
            }
            Art.box(X,Y+S*Along,5.25f-Along*.72f,6.92f,.55f,.2f,Iron,0,0,36.f*S);
        }
        for (int32 I = -4; I <= 4; ++I)
        {
            const float Dx = I*.79f;
            rail(Frame,V(Dx,0,-.06),V(Dx,-3.02*S,-2.31),.18f,I%2 ? Oak : Bark);
            rail(Art,V(X+Dx,Y,5.2),V(X+Dx,Y+2.8f*S,3.1),.19f,Bark);
        }
        Frame.box(0,-2.85f*S,-2.07f,6.82f,.21f,.23f,Oak);
        for (int32 I = -1; I <= 1; ++I)
            rail(Frame,V(I*2.8,-2.7*S,-2.1),V(I*2.8,-2.05*S,-2.82),.125f,Toast);
        // Broken triangular gable with alternating cladding.
        for (int32 I = 0; I < 10; ++I)
            Art.box(X-3.08f,Y,3.24f+I*.17f,.17f,4.35f-I*.4f,.162f,I%2 ? Bark : Oak);
    }

    void portal(B* Art)
    {
        auto& Stage = Art[Yard];
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const float S = Side ? 1.f : -1.f;
            auto& Door = Art[GateL+Side];
            Stage.box(14,4.13f*S,2.58f,.79f,.72f,5.27f,Bark);
            for (float H : {.38f,.71f,3.91f,4.74f,5.24f})
                Stage.box(14,4.13f*S,H,.92f,.85f,.19f,Iron);
            Stage.box(14,7.22f*S,2.05f,.62f,5.9f,4.13f,Cinder);
            for (int32 J = 0; J < 9; ++J)
            {
                const float Y = 4.64f+.63f*J;
                Stage.box(13.57f,Y*S,2.16f,.23f,.38f,4.14f,Bark);
                Stage.cone(13.57f,Y*S,4.43f,.46f,.46f,.78f,Toast);
            }
            for (int32 J = 0; J < 10; ++J)
            {
                const float Y = -S*(.18f+J*.367f);
                Door.box(0,Y,2.23f,.25f,.352f,4.46f,J%2 ? Bark : Oak);
                for (float Z : {.58f,3.91f}) Door.ball(-.226f,Y,Z,.096f,.096f,.096f,Brass);
            }
            for (float Z : {.58f,3.91f}) Door.box(-.15f,-1.83f*S,Z,.143f,3.68f,.28f,Iron);
            rail(Door,V(-.15,-.15*S,.58),V(-.15,-3.55*S,3.89),.18f,Toast);
            Door.box(-.22f,-2.8f*S,2.23f,.053f,.91f,2.75f,Cloth);
            Door.box(-.257f,-2.8f*S,2.18f,.041f,.53f,.53f,Gold,0,0,45);
            Door.box(-.284f,-2.8f*S,2.18f,.035f,.31f,.31f,Wine,0,0,45);
            for (int32 J = 0; J < 4; ++J)
                Door.box(-.21f,-(2.49f+J*.21f)*S,.8f,.06f,.215f,.45f,Wine,0,0,28);
        }
        auto& Beam = Art[Lintel];
        Beam.box(0,0,0,.54f,8.17f,.41f,Oak);
        Beam.box(.12f,0,.38f,.46f,8.9f,.36f,Bark);
        for (int32 J = -4; J <= 4; ++J) Beam.box(.01f,J*.89f,.03f,.55f,.09f,.44f,Iron);
        B& Chime = Art[Bell];
        Chime.tube(0,0,-.27f,.087f,.087f,.53f,Iron);
        Chime.cone(0,0,-.97f,1.21f,1.21f,1.43f,Brass);
        Chime.ball(0,0,-.92f,.89f,.89f,.87f,Brass);
        for (float H : {-1.59f,-1.48f,-1.22f})
            Chime.tube(0,0,H,H < -1.45f ? 1.2f : .93f,H < -1.45f ? 1.2f : .93f,.063f,Gold);
        Chime.tube(0,0,-1.62f,.98f,.98f,.043f,Ink);
        Chime.ball(0,0,-1.78f,.26f,.26f,.39f,Brass);

        // The distant tree line parts along a wound. Keep the central
        // opening clear of detail so the eye remains the brightest point.
        for(int32 Side=0;Side<2;++Side)
        {
            B& Split=Art[TearL+Side];
            B& Floating=Art[DriftL+Side];
            const double S=Side ? 1. : -1.;
            auto Edge=[S](int32 I)
            {
                const double Curve=FMath::Sin(I*UE_DOUBLE_PI/12.);
                return V(.271*FMath::Sin(I*2.1),S*(.32+4.02*Curve+.53*FMath::Sin(I*2.6+S)),.808*I);
            };
            for(int32 I=0;I<12;++I)
            {
                const V Start=Edge(I),End=Edge(I+1);
                rail(Split,Start,End,.297f,Deep);
                rail(Split,Start-V(.17,0,0),End-V(.17,0,0),I%3 ? .062f : .118f,Jade,true);
                if(I%3==1)
                {
                    const V Fork=Start+V(.13,.663*S,.373);
                    rail(Split,Start,Fork,.054f,Jade,true);
                    rail(Split,Fork,Fork+V(.05,.411*S,-.12),.026f,Current,true);
                }
                const float Z=float(Start.Z)+.28f;
                Floating.box(float(Start.X),float(Start.Y),Z,.419f,.337f,.664f,Abyss,I*31.f,21.f,17.f*I);
                Floating.box(float(Start.X)-.246f,float(Start.Y),Z,.046f,.105f,.309f,Jade,0,0,17.f*I,true);
                for(int32 J=0;J<4;++J)
                    Floating.ball(-.5f+.25f*J,float(Start.Y)+.63f*FMath::Sin(J*2.32f+I),
                        Z-.162f*J,.048f,.052f,.132f,Current,0,-24,4*I,true);
            }

            // Two distant sets of ribs and lamps follow the decoy off
            // the landing. Lower bodies vanish behind the broken lintel.
            B& Scout=Art[ScoutA+Side];
            Scout.ball(0,0,.85f,.44f,.586f,1.312f,Abyss);
            Scout.ball(.046f,0,1.583f,.283f,.279f,.392f,Bone);
            Scout.ball(.152f,0,1.594f,.093f,.227f,.138f,Ink);
            for(float H:{-1.f,1.f})
            {
                Scout.ball(.196f,H*.049f,1.611f,.063f,.073f,.052f,Current,0,0,0,true);
                for(int32 I=0;I<4;++I)
                    rail(Scout,V(.239,H*.029,1.201-.11*I),V(.113,H*.287,1.31-.118*I),.048f,Bone);
                rail(Scout,V(0,.18*H,1.269),V(-.109,.326*H,.944),.089f,Fin);
                rail(Scout,V(-.109,.326*H,.944),V(.232,.356*H,1.085),.085f,Bone);
            }
            Scout.ball(.221f,0,1.17f,.144f,.183f,.247f,Jade,0,0,0,true);
            Scout.tube(.22f,.353f,1.293f,.061f,.061f,1.958f,Ink);
            Scout.ball(.22f,.353f,2.18f,.212f,.212f,.306f,Current,0,0,0,true);
            Scout.tube(.22f,.353f,2.306f,.216f,.214f,.067f,Brass);
        }
    }

    void wreckage(B* Art)
    {
        for (int32 I = 0; I < 14; ++I)
        {
            Art[Chimney].box(.03f*(I%2),0,I*.206f,.81f,.79f,.198f,I%3 ? Ash : Cinder);
            Art[Chimney].box(-.42f,.12f*((I%3)-1),I*.206f,.068f,.13f,.059f,Orange,0,0,0,true);
        }
        Art[Chimney].box(0,0,2.86f,1,1,.24f,Iron);
        for (int32 I = 0; I < 6; ++I)
        {
            auto& Burst = Art[Shard0+I];
            for (int32 J = 0; J < 5; ++J)
            {
                const float A = J*2.4f;
                Burst.box(.21f*FMath::Cos(A),.46f*FMath::Sin(A),.15f*(J-2),
                    .45f+.18f*J,.08f,.079f,J == 0 ? Orange : Toast,14.f*J,37.f*J,12.f*I,J == 0);
            }
        }
        for (int32 I = 0; I < 8; ++I)
        {
            B& Fire = Art[Flame0+I];
            // Build a flickering silhouette from overlapping, curved strokes.
            // The white-hot core stays low against the sill or fallen beam.
            for (int32 J = 0; J < 11; ++J)
            {
                const float A = 2.4f*J+I;
                const float X = .84f*FMath::Cos(A), Y = .39f*FMath::Sin(A);
                const float H = .63f+.263f*((I+5*J)%8);
                const float Wind = .13f+.057f*FMath::Sin(1.7f*A);
                const float Bend = FMath::Sin(A*3.31f), Front = I < 2 || I == 4 || I == 6 ? 1.f : -1.f;
                const float W = .263f+.057f*(J%4);
                Fire.ball(X,Y,.137f*H,W+.16f,W,.44f*H,CoalRed,0,6.f,8.f*Bend,true);
                Fire.cone(X-.07f,Y+.055f*Front,.348f*H,1.47f*W,1.14f*W,.779f*H,Orange,0,12.f,11.f*Bend,true);
                Fire.cone(X-.11f,Y+.16f*Front,.203f*H,W*.731f,W*.623f,.43f*H,Hot,0,9.f,8.f*Bend,true);
                Fire.ball(X-Wind*H,Y+.071f*H*Bend,.56f*H,.57f*W,.45f*W,.59f*H,
                    J%3 ? Orange : CoalRed,0,8.f,6.f*Bend,true);
                Fire.cone(X-(Wind+.012f)*H,Y+.046f*H*Bend,.813f*H,.354f*W,.32f*W,.478f*H,
                    Orange,0,-9.f,-12.f*Bend,true);
                Fire.box(X-.136f,Y+.21f*Front,.018f*H,.51f,.073f,.088f,J%2 ? Cinder : Coal,9.f*I,17.f*Bend);
                if (J%3)
                    Fire.ball(X-Wind*H,Y+.023f*H*Bend,1.152f*H,.044f,.039f,.136f,
                        J%2 ? Hot : Orange,0,23.f,13.f*Bend,true);
            }
        }
        for (int32 I = 0; I < 2; ++I)
        {
            B& Smoke = Art[Smoke0+I];
            // The wind combs the smoke out toward the two banks. Avoid a
            // continuous solid ceiling over the face and the rising hand.
            const float Bank = I ? 1.f : -1.f;
            for (int32 J = 0; J < 7; ++J)
            {
                const float A = 2.4f*J+I, Drift = .18f+.05f*J;
                for (int32 K = 0; K < 5; ++K)
                {
                    const float H = .13f*J+1.77f*K;
                    const float D = (.41f+.12f*(J%4))*(1.1f+.16f*K);
                    const float X = 1.26f*FMath::Cos(A)+.137f*H+.33f*FMath::Sin(K+A);
                    const float Y = .51f*FMath::Sin(A)+Bank*Drift*H;
                    Smoke.ball(X,Y,H,D*1.22f,D,3.3f+.36f*FMath::Cos(A),
                        K == 0 ? Cinder : J%3 ? Ash : Ink,0,-7.f-10.f*FMath::Cos(K+A),Bank*Drift*52.f);
                    if (J%3 == 1)
                        Smoke.ball(X+.36f,Y-.289f*Bank,H+.03f,.096f,.123f,1.33f,
                            K < 2 ? CoalRed : Ash,0,-16.f,16.f*Bank,K < 2);
                }
            }
        }
        for (int32 I = 0; I < 3; ++I)
        {
            B& Sparks = Art[Cinders0+I];
            for (int32 J = 0; J < 108; ++J)
            {
                const float A = (I+J)*2.4f;
                const float Z = ((J*37+I*17)%101)*.108f;
                Sparks.box(1.4f+.115f*J+2.1f*FMath::Sin(A),5.35f*FMath::Cos(A),Z,.016f,.023f,
                    .028f+.015f*(J%5),J%3 ? Orange : Hot,12.f*J,21.f+14.f*FMath::Sin(A),12.f*I,true);
            }
        }
    }

    void ferryman(B* Art)
    {
        namespace Tailor=Watch::SurvivorArt::Wardrobe;
        namespace Form=Watch::Sculpt;
        // The alarm shot and the village use the same sculpture library.
        // Keep Kit's original running rig and the chain in his right palm.
        const auto Carve=[](B& Group,int Kind,float X,float Y,float Z,float DX,float DY,float DZ,
                            uint32 Dye,float Yaw=0,float Pitch=0,float Roll=0)
        {
            Group.pieces.push_back({Kind,X,Y,Z,DX,DY,DZ,Dye,Yaw,Pitch,Roll,false});
        };
        constexpr uint32 Skin=0xbe7753;
        // Kit has Ada's eyes, cuff stitching and three net floats. The
        // coat must stand apart from the fire when his face turns away.
        B& Man=Art[Keeper];
        Carve(Man,Form::KeeperCoat,0,0,.279f,.336f,.472f,.619f,Cloth);
        Carve(Man,Form::Smock,.018f,0,.577f,.153f,.149f,.195f,Skin,0,-5);
        Carve(Man,Form::Wrap,.002f,0,.071f,.388f,.462f,.114f,Bark);
        Man.box(.193f,.006f,.074f,.022f,.092f,.067f,Brass);
        Carve(Man,Form::Pack,.119f,.181f,.023f,.141f,.158f,.221f,Wine);
        Man.box(.18f,.182f,.053f,.039f,.152f,.081f,Bark);
        Man.ball(.209f,.183f,.033f,.025f,.03f,.03f,Brass);
        Carve(Man,Form::Pack,-.179f,0,.271f,.233f,.382f,.417f,Bark,180);
        Carve(Man,Form::Roll,-.186f,0,.493f,.138f,.141f,.494f,Chalk,0,0,90);
        Carve(Man,Form::Wrap,.012f,0,.561f,.299f,.391f,.145f,Deep);
        Carve(Man,Form::HoodTail,.138f,-.072f,.48f,.07f,.136f,.239f,Jade,18,15,173);
        Carve(Man,Form::HoodTail,.132f,.086f,.433f,.061f,.111f,.189f,Deep,9,-8,-171);
        for(int32 I=0;I<4;++I)
        {
            const float Z=.18f+.063f*I;
            const float Front=I<1 ? .126f : I<2 ? .136f : .153f;
            Man.ball(Front,.027f,Z,.026f,.031f,.029f,Gold);
            if(I<3) Man.ball(.158f,.104f,.461f-.033f*I,.034f,.032f,.034f,I==1 ? Cloth : Gold);
        }
        B& Face=Art[KitFace];
        B& Eyes=Art[KitEyes];
        const Tailor::Look Look{Tailor::Linesman,Skin,0x964834,Tailor::Charcoal,Tailor::Hide,
            Cloth,Wine,Gold,Tailor::Teal};
        Tailor::features(Look,Face,Eyes,Eyes,Face,Face);
        for(B* Part:{&Face,&Eyes}) for(auto& P:Part->pieces) P.z-=1.632f;
        Carve(Face,Form::HairCap,-.024f,0,.037f,.235f,.222f,.246f,Coal);
        Carve(Face,Form::HairCap,-.011f,0,.108f,.251f,.243f,.119f,Coal,0,-7,7);
        Carve(Face,Form::Lock,.088f,.041f,.084f,.053f,.075f,.145f,Coal,0,17,139);
        Carve(Face,Form::Lock,.094f,-.021f,.075f,.041f,.047f,.096f,Coal,0,18,153);
        // Mouth open at the second alarm. The top edge overlaps the
        // upper lip on the shared profile, just below the nose.
        Face.ball(.114f,0,-.077f,.012f,.048f,.023f,Ink);
        Face.ball(.119f,0,-.072f,.004f,.034f,.006f,Bone);
        for(int32 Side=0;Side<2;++Side)
        {
            const float S=Side ? 1.f : -1.f;
            Carve(Face,Form::Lock,.031f,.091f*S,.042f,.058f,.044f,.147f,Coal,0,16,180);
            Carve(Man,Form::WristCuff,-.187f,S*.147f,.493f,.149f,.149f,.049f,Bark,0,0,90);
            Man.ball(.094f,S*.149f,.38f,.053f,.07f,.352f,Bark,0,8,S*5);
            B& Flap=Art[KitTail];
            Carve(Flap,Form::HoodTail,-.067f,.124f*S,-.134f,.268f,.212f,.389f,Cloth,0,-11,180-9*S);
            Carve(Flap,Form::HoodTail,-.153f,.132f*S,-.219f,.152f,.17f,.25f,Wine,180,15,180);
            B& Leg=Art[CoatL+Side];
            Carve(Leg,Form::Trouser,0,0,-.193f,.196f,.178f,.511f,Iron,0,0,180);
            Carve(Leg,Form::WristCuff,0,0,-.391f,.157f,.156f,.128f,Ink,0,0,180);
            B& Shoe=Art[BootL+Side];
            Carve(Shoe,Form::Smock,0,0,-.184f,.149f,.147f,.427f,Bark,0,0,180);
            Carve(Shoe,Form::WristCuff,0,0,-.089f,.162f,.161f,.062f,Oak);
            Carve(Shoe,Form::FieldBoot,.05f,0,-.398f,.293f,.161f,.166f,Bark);
            Shoe.box(.044f,0,-.457f,.263f,.159f,.058f,Coal);
            B& Upper=Art[SleeveL+Side];
            Carve(Upper,Form::Smock,0,0,-.126f,.171f,.165f,.442f,Cloth,0,0,180);
            Carve(Upper,Form::WristCuff,0,0,-.294f,.151f,.151f,.143f,Wine,0,0,180);
            Upper.tube(0,0,-.189f,.175f,.173f,.04f,Gold);
            B& Lower=Art[ElbowL+Side];
            Carve(Lower,Form::Forearm,0,0,-.137f,.139f,.137f,.369f,Cloth,0,0,180);
            Carve(Lower,Form::WristCuff,0,0,-.233f,.136f,.136f,.097f,Deep,0,0,180);
            Lower.tube(0,0,-.199f,.141f,.141f,.018f,Gold);
            B& Hand=Art[Stop+Side];
            Carve(Hand,Form::GlovePalm,0,0,0,.091f,.112f,.131f,Skin,180);
            Carve(Hand,Form::ThumbWeb,.024f,-.049f,.009f,.052f,.055f,.074f,Skin,0,16,-21);
            for(int32 I=0;I<4;++I)
            {
                float D=I-1.5f;
                Carve(Hand,Form::FingerPad,Side ? .035f : 0,.027f*D,Side ? .018f : .072f,
                    .03f,.025f,Side ? .083f : .104f-.014f*FMath::Abs(D),Skin,0,Side ? -9.f : 8.f,D*12);
            }
        }
        for(int32 I=Chain0;I<=Chain6;++I)
        {
            // Interlocking pairs. A brass repair catches the light among
            // the older dark steel links.
            auto& Pair=Art[I];
            rim(Pair,0,0,-.062f,.042f,.077f,.023f,I%2 ? Brass : Gold,10);
            for(int32 J=0;J<10;++J)
            {
                const float A=J*UE_PI*.2f, Next=A+UE_PI*.2f;
                rail(Pair,V(.044*FMath::Cos(A),0,-.188+.077*FMath::Sin(A)),
                          V(.044*FMath::Cos(Next),0,-.188+.077*FMath::Sin(Next)),.023f,Iron);
            }
        }
    }

    void hands(B* Art)
    {
        Giant::glove(Art[Palm],Art[Fingers]);
        // The transfer starts inside the knot on the back of the glove.
        B& Knot = Art[Brace];
        Knot.box(0,0,0,.024f,.024f,.004f,White,45,0,0,true);
        for (int32 I = 0; I < 12; ++I)
        {
            const float A = I*UE_PI/6.f;
            Knot.box(.031f*FMath::Cos(A),.031f*FMath::Sin(A),.002f,.019f,.0017f,.002f,Current,30.f*I,0,0,true);
        }
        B& Fragments = Art[Splinters];
        for (int32 I = 0; I < 40; ++I)
        {
            const float A = 2.4f*I, Radius = .047f+.015f*(I%7);
            Fragments.box(.009f*I,Radius*FMath::Sin(A),Radius*FMath::Cos(A),
                          .006f,.008f,.026f+.012f*(I%4),I%4 ? Current : White,37.f*I,19.f*I,-137.f*I,true);
        }
    }

    void light(FFrame& Out, int32 I, const V& Point, uint32 Rgb, float Radius, float Intensity)
    {
        Out.Lights[I] = {Point*100.,Rgb,Radius*100.f,Intensity};
    }

    // Timed free fall followed by a damped bounce. A time sample never
    // depends on the number of render frames that preceded it.
    float crash(float At, float Release, float Travel)
    {
        const float D = (At-Release)/Travel;
        if (D < 0) return 0;
        if (D < 1) return D*D;
        return 1.f-.12f*FMath::Abs(FMath::Sin((D-1.f)*13.f))*FMath::Exp(-6.1f*(D-1.f));
    }

    void ruins(float At, FFrame& Out)
    {
        T* P = Out.Pose;
        P[Yard] = T::Identity;
        const float Tremor = beat(2.23f,2.42f,3.78f,At) + beat(4.39f,5.1f,6.35f,At);
        P[Boat] = pose(V(-1.02+.015*FMath::Sin(At*4.f),-.89,1.037+.005*FMath::Cos(At*4.f)),
            R((2+6*Tremor)*FMath::Sin(At*3.6f),-7+5*FMath::Sin(At*1.8f),3*FMath::Sin(At*2.8f)));
        P[Lamp] = pose(V(-.58,-1.263,2.05),R(4*FMath::Cos(At*3.9f),0,(4+25*Tremor)*FMath::Sin(At*3.9f)));
        light(Out,0,here(P[Lamp],V(-.16,.11,-.56)),0xffbf6c,3.8f,3.3f+.25f*FMath::Sin(At*21.f));

        const float Break = smooth(6.35f,7.05f,At);
        const float FallBeam = crash(At,6.46f,1.05f);
        P[Lintel] = pose(V(13.88-3.5*FallBeam,-1.08*FallBeam,4.92-4.54*FallBeam),
            R(117*FallBeam,14*FallBeam,9*Break*(1-FallBeam)));
        const float Ring = smooth(2.25f,2.45f,At)*FMath::Sin((At-2.25f)*6.7f);
        const float Drop = crash(At,6.39f,.88f);
        const float Swing = smooth(6.36f,7.04f,At);
        P[Bell] = pose(V(13.28-4.2*Drop,-2.38*Swing,4.81-4.18*Drop),
            R(Ring*36*(1-Drop)+266*Drop,-21*Swing,11*Drop+19*Swing*(1-Drop)));
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const float S = Side ? 1.f : -1.f;
            const float Step = smooth(6.33f+.04f*Side,7.05f+.08f*Side,At);
            P[GateL+Side] = pose(V(13.81-.73*Step,S*(3.72+.67*Step),-.11*Step),
                R(8*Step,-S*(119*Step-9*FallBeam),S*9*Step));
            const float Start = Side ? 7.18f : 3.86f;
            const float Tear = smooth(Start-.15f,Start+.86f,At);
            const float DropTiles = crash(At,Start+.21f,1.02f);
            const float DropTruss = crash(At,Start+.05f,.95f);
            const float X = Side ? 8.3f : 4.1f;
            P[RoofL+Side] = pose(V(X-.49*DropTiles,S*(6.18-1.28*Tear),5.24-4.13*DropTiles),
                R(3*Tear,9*S*DropTiles,S*(28*DropTiles-7*Tear*(1-DropTiles))));
            P[RaftersL+Side] = pose(V(X-.92*Tear,S*(6.18-1.45*Tear),5.24-3.95*DropTruss),
                R(-6*DropTruss,-11*S*DropTruss,26*S*DropTruss));
        }
        const float Stack = crash(At,4.25f,1.04f);
        P[Chimney] = pose(V(4.8-1.63*Stack,-5.27+2.62*Stack,3.49-3.04*Stack),R(91*Stack,53*Stack,-3*Stack));
        for (int32 I = 0; I < 6; ++I)
        {
            const bool Left = I < 2;
            const bool Center = I == 2 || I == 3;
            const float Start = (Left ? 4.03f : Center ? 6.47f : 7.34f)+.15f*(I%2);
            const float Life = FMath::Clamp((At-Start)/1.38f,0.f,1.f);
            const float EaseOut = 1.f-(1.f-Life)*(1.f-Life);
            const V Origin = Left ? V(4.8,-3.5,3.4) : Center ? V(13.8,0,3.9) : V(8.1,4.1,3.9);
            const V Velocity = Left ? V(-2.2,1.43,0) : Center ? V(-6.17,I%2 ? -2.02 : 2.41,0) : V(-3.5,-1.85,0);
            V Point = Origin+Velocity*EaseOut;
            Point.Z = FMath::Max(.12,Origin.Z+2.9*Life-9.4*Life*Life);
            if(Left) Point.Y-=1.84*EaseOut;
            P[Shard0+I] = pose(Point,R(400*Life,130*I+282*Life,220*Life),V(.001f+.995f*smooth(Start,Start+.06f,At)));
        }
        constexpr float FireX[] = {2.6f,5.3f,7.2f,9.3f,12.8f,13.3f,3.9f,8.2f};
        constexpr float FireY[] = {-3.81f,-3.79f,3.76f,3.87f,-4.42f,4.3f,-2.46f,2.61f};
        for (int32 I = 0; I < 8; ++I)
        {
            const float W = 2.39f*I+At*(5.7f+.79f*I);
            const float Swell = .94f+.17f*FMath::Sin(W)+.087f*FMath::Sin(1.89f*W);
            const float Spread = I == 6 ? smooth(4.65f,5.29f,At) : I == 7 ? smooth(7.75f,8.48f,At) : 1.f;
            const float H = I < 4 ? 1.51f : I < 6 ? 1.16f : .62f;
            const V ScaleFire(1.13f-.11f*Swell,.95f,Swell*H);
            P[Flame0+I] = pose(V(FireX[I],FireY[I],I < 4 ? 1.21 : .19),R(4*Swell,4*I,5*FMath::Sin(W)),
                ScaleFire*(.001+.999*Spread));
        }
        for (int32 I = 0; I < 2; ++I)
            P[Smoke0+I] = pose(V(I ? 8.61 : 4.56,I ? 4.43 : -4.6,3.76+.33*FMath::Sin(At*1.6f+I)),
                               R(-7.f,10.f*FMath::Sin(At*.34f+I),3.7f*FMath::Sin(At*.77f+I)));
        for (int32 I = 0; I < 3; ++I)
        {
            // Recycle each drift only after it has risen out of shot.
            const float Phase = FMath::Frac(At*(.086f+.012f*I)+.33f*I);
            P[Cinders0+I] = pose(V(-.5-1.25*Phase,FMath::Sin(Phase*5+I),-11.2+Phase*27.4),
                R(1,3*FMath::Sin(Phase*6),5*Phase));
        }
        const float Flicker = .1f*FMath::Cos(At*12.2f)+.06f*FMath::Cos(At*20.9f);
        light(Out,1,V(3.8,-3.24,2.47),0xff702c,10.8f,86.f*(1+Flicker+.29f*beat(3.85f,4.74f,6.1f,At)));
        light(Out,2,V(7.78,2.71,2.76),0xff8a38,12.2f,126.f*(1-Flicker+1.4f*beat(7.1f,8.05f,9.37f,At)));
        light(Out,3,V(14.1,0,3.24),0x84caff,14.6f,28.f+106*Break+127*beat(6.31f,6.5f,7.44f,At));
    }

    // Each link is built down its local Z axis. The two-link solve gives
    // planted steps and a real elbow arc on the reaching arm.
    T link(const V& A, const V& C, double Length)
    {
        const V Axis = C-A;
        return T(Q::FindBetweenNormals(-V::UpVector,Axis.GetSafeNormal()),A*100.,V(1,1,Axis.Size()/Length));
    }

    void chain(T& Top, T& Bottom, const V& Start, const V& End, const V& Bend, double A, double C)
    {
        const V Axis = End-Start;
        const double Span = FMath::Max(.01,Axis.Size());
        const V D = Axis/Span;
        const V Pole = (Bend-D*V::DotProduct(Bend,D)).GetSafeNormal();
        const double ScaleFactor = FMath::Max(1.,(Span+.018)/(A+C));
        const double Along = .5*(Span+(A*A-C*C)*ScaleFactor*ScaleFactor/Span);
        const double Height = FMath::Sqrt(FMath::Max(0.,A*A*ScaleFactor*ScaleFactor-Along*Along));
        const V Middle = Start+D*Along+Pole*Height;
        Top = link(Start,Middle,A);
        Bottom = link(Middle,End,C);
    }

    void flee(float At, FFrame& Out)
    {
        // The path crosses the landing on a diagonal, taking Kit away
        // from the line of the evacuation. Only the tape gives the reason.
        const float Clip=smooth(3.03f,3.23f,At)*(1.f-smooth(6.61f,6.87f,At));
        const float Progress=FMath::Clamp((At-3.17f)/3.57f,0.f,1.f);
        const float Stride=Progress*5.5f, Beat=2.f*UE_PI*Stride;
        const float Glance=smooth(4.02f,4.57f,At)*(1.f-smooth(4.96f,5.46f,At));
        const float Warn=smooth(4.14f,4.63f,At)*(1.f-smooth(4.9f,5.29f,At));
        const float Bob=.039f*FMath::Sin(2*Beat);
        const V Hip(4.93-2.423*Progress,-4.326+9.146*Progress,.897+Bob-3*(1-Clip));
        const R Path(0,104.84,0);
        T* P=Out.Pose;
        const double Turn=104.84+28*Glance+5*FMath::Cos(Beat);
        P[Keeper]=pose(Hip,R(-14+9*Glance,Turn,4*FMath::Sin(Beat)));
        P[KitTail]=pose(Hip,R(-22-8*FMath::Cos(2*Beat),105+6*FMath::Cos(Beat-.31f),3*FMath::Sin(Beat)));
        const V Head=here(P[Keeper],V(.025,0,.72));
        const R Meet=(Out.Eye*.01-Head).Rotation();
        const double FaceYaw=Turn+Glance*FMath::Clamp(FMath::FindDeltaAngleDegrees(Turn,Meet.Yaw),-60.,65.);
        P[KitFace]=pose(Head,R(-8+8*Glance+1.5*FMath::Sin(Beat),FaceYaw,3-9*Glance));
        const float Blink=beat(4.1f,4.16f,4.26f,At)+beat(5.18f,5.24f,5.31f,At);
        P[KitEyes]=pose(V::ZeroVector,R::ZeroRotator,V(1,1,1.-.92*Blink))*P[KitFace];
        for (int32 Side=0;Side<2;++Side)
        {
            const float S=Side ? 1.f : -1.f;
            const float Phase=FMath::Frac(Stride+.5f*Side);
            const float Air=smooth(.49f,1.f,Phase);
            const V Boot=Hip+Path.RotateVector(V(1.72*(.24-Phase+Air),
                .132*S,-.821+.247*FMath::Sin(UE_PI*Air)-Bob));
            const V Joint=here(P[Keeper],V(0,.117*S,0));
            chain(P[CoatL+Side],P[BootL+Side],Joint,Boot,V(-.256,.965,0),.438,.411);
            const V Shoulder=here(P[Keeper],V(0,.207*S,.45));
            V Palm;
            if(!Side)
            {
                Palm=Hip+Path.RotateVector(V(.243+.23*FMath::Cos(Beat),-.234,.137+.135*FMath::Cos(Beat)));
                Palm=mix(Palm,Hip+V(-.277,.473,.627+.035*FMath::Cos(Beat)),Warn);
            }
            else
                Palm=Hip+Path.RotateVector(V(-.236+.08*FMath::Sin(Beat),.431,.041+.05*FMath::Sin(Beat)));
            chain(P[SleeveL+Side],P[ElbowL+Side],Shoulder,Palm,V(-.32,-.71*S,-1.),.313,.297);
            P[Stop+Side]=pose(Palm,R(Side ? 0 : -9,Side ? 179 : 112+57*Warn,Side ? 18 : -17));
        }

        // Each pair has a fixed travel length. As the bottom of the run
        // settles, the remaining links skim the boards behind the heel.
        V Start=here(P[Grip],V(0,0,-.024));
        const double Floor=.059-3.*(1.-Clip);
        const double Height=Start.Z-Floor;
        for(int32 I=0;I<=Chain6-Chain0;++I)
        {
            const double Drop=FMath::Max(0.,1.-(I+1)/5.9);
            const double Z=Floor+Height*FMath::Pow(Drop,1.268)+.018*FMath::Sin(I*2.5+Beat);
            const double DZ=Z-Start.Z;
            const double Run=FMath::Sqrt(FMath::Max(.001,.25*.25-DZ*DZ));
            const V End=Start+R(0,282.+9.*FMath::Sin(Beat-.71*I),0).RotateVector(V(Run,0,DZ));
            P[Chain0+I]=link(Start,End,.25);
            Start=End;
        }
        // Warm reflected light from the hanging lantern moves across
        // the runner as he passes it. It is reused for the glove later.
        if(Glance>0)
            light(Out,5,Head+V(-1.26,.45,.56),0xffdfa7,3.65f,4.95f*Glance);
    }

    void openingSplit(float At,FFrame& Out)
    {
        const float Burst=smooth(5.71f,6.62f,At);
        const float Fade=1.f-smooth(11.63f,14.45f,At);
        const double Size=.001+.999*Burst*Fade;
        for(int32 I=0;I<2;++I)
        {
            const double Side=I ? 1. : -1.;
            const V Gap(19.,.14*Side,0.);
            Out.Pose[TearL+I]=pose(Gap,R(0,0,Side*2.8*FMath::Sin(At*1.17+I)),V(1,Size,Size));
            Out.Pose[DriftL+I]=pose(Gap+V(-.75,.2*Side,.3*FMath::Sin(At*3.7+I)),
                R(4.*FMath::Sin(At+I),4*Side,6*Side),V(Size));
            const float Pivot=smooth(8.12f+.41f*I,9.55f+.45f*I,At);
            // One hangs back before chasing the leader. They crest the
            // ramp between the keeper's arm and the right-hand fires,
            // then veer off behind the house in the wake of Kit's chain.
            const double Move=I ? smooth(8.63f,12.16f,At) : smooth(9.47f,12.02f,At);
            const double Turn=smooth(10.49f+.19f*I,11.67f+.24f*I,At);
            const double Ramp=smooth(8.15f,9.68f,At)*(1.-Turn);
            const double High=.194+.35*Ramp+.064*FMath::Cos(At*8.+I*1.34);
            const double Hide=1.-smooth(11.25f+.39f*I,11.93f+.4f*I,At);
            const V Point(16.24+.787*I-6.44*Move,2.61+.61*I+.36*Pivot+2.12*Turn,High-3*(1.-Hide));
            Out.Pose[ScoutA+I]=pose(Point,R(-6,178-29*Pivot-28*Turn,4*FMath::Sin(At*7.+I)),V(.957+.118*I));
        }
    }

    struct FTake
    {
        float Time;
        float Stoop, Draw, Slash;
        V Eye, Look, Hand;
    };

    // Four heavy footfalls, with a longer toe-off than the keeper's sprint.
    V foot(float At, int32 Side)
    {
        const float First = Side ? 11.1f : 9.4f;
        const float StepA = smooth(First-1.28f,First,At);
        const float StepB = smooth(First+2.12f,First+3.4f,At);
        const float Lift = FMath::Sin(StepA*UE_PI) + FMath::Sin(StepB*UE_PI);
        const float Drag = Side ? 0 : smooth(14.71f,15.86f,At);
        const float S = Side ? 1.f : -1.f;
        const float X = Side ? 17.01f-5.4f*StepA-5.80f*StepB : 18.83f-4.35f*StepA-5.81f*StepB-.73f*Drag;
        return V(X,S*(1.121f+Lift*.183f+Drag*.38f),.56f*Lift*Lift+.15f*FMath::Sin(Drag*UE_PI));
    }

    void approach(FTake& Take, FFrame& Out)
    {
        T* P = Out.Pose;
        const float At = Take.Time;
        const float Rise = smooth(6.39f,8.41f,At);
        const float Walking = smooth(7.87f,8.73f,At)*(1-smooth(14.21f,15.27f,At));
        const float Wave = (At-9.4f)*UE_PI/1.7f;
        const float Stride = FMath::Cos(Wave)*Walking;
        const float Sway = -FMath::Cos(Wave-.74f)*Walking;
        const float Breath = FMath::Sin(At*2.1f);
        const float Kneel = Take.Stoop - .63f*Take.Draw + .61f*Take.Slash;
        const float High = 1.16f + 2.f*Rise - 1.52f*Kneel - .16f*Stride*Stride + .044f*Breath;
        const V Left = foot(At,0), Right = foot(At,1);
        const V Hip((Left.X+Right.X)*.5-.73*Take.Slash,.21*Sway-.18*Kneel,High);
        P[Body] = pose(Hip,R(8+44*(1-Rise)+46*Kneel-1.4f*Breath,
            7*Stride-15*Take.Draw+19*Take.Slash,3*Sway-6*Take.Draw+8*Take.Slash));

        // A mask held apart from the chest lets the eye stay trained on
        // the viewer as the body shifts from a walk onto a supporting hand.
        const V Head = here(P[Body],V(-.561,0,3.105));
        const float Study = beat(16.91f,18.96f,21.92f,At);
        const float Turn = beat(17.87f,18.98f,21.56f,At);
        R Face = (Head-Take.Eye).Rotation();
        // Lesser creatures peel right after Kit's chain. The larger one
        // almost follows before it catches sight of the viewer.
        const float Listen=smooth(7.74f,9.49f,At)*(1.f-smooth(10.18f,10.85f,At));
        Face.Yaw -= 17.f*Listen+3.1f*Study;
        Face.Pitch += 3.6f*Take.Draw-1.3f*Breath+2.9f*Study;
        Face.Roll = 14*Turn-7*Take.Draw+2.3f*Stride;
        P[Mask] = pose(Head,Face);
        Take.Look = here(P[Mask],V(-1.21,0,.09));
        const float Open = beat(7.71f,9.06f,11.3f,At)+.92f*Take.Draw;
        P[Jaw] = pose(V(-.261,0,-.679),R(6+24*Open+2.3f*Breath,0,0))*P[Mask];
        const float Blink = FMath::Max(beat(13.34f,13.45f,13.62f,At),beat(19.06f,19.165f,19.37f,At));
        const float Shutter = .13f+.84f*Blink+.32f*Take.Draw;
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const double S = Side ? 1. : -1.;
            P[LidTop+Side] = pose(V(-1.352,0,.09+S*(Shutter-1)*.58),
                R::ZeroRotator,V(1,1,Shutter))*P[Mask];
            P[FrillL+Side] = pose(here(P[Mask],V(.27,1.169*S,-.02)),
                R(4+7*Stride+11*Take.Slash,Face.Yaw,7*S+2*Breath));
        }
        const float WatchPalm = beat(19.71f,20.13f,21.6f,At);
        const float Answer=beat(20.36f,20.84f,21.73f,At);
        const float Focus = .92f-.26f*Study+.095f*Breath-.232f*Answer;
        P[Iris] = pose(V(-1.219,-.079*WatchPalm+.016*Stride+.085*Listen,.09-.077*WatchPalm+.012*Breath),
            R::ZeroRotator,V(1,Focus,Focus))*P[Mask];
        P[Blades] = pose(V(-1.227,0,.09),R(0,0,11*At+58*Turn-80*Take.Draw))*P[Mask];
        light(Out,4,here(P[Mask],V(-1.87,.35,.18)),0x5cfce9,4.8f,
                Rise*(7.6f+2.2f*Breath+11*Study+19*Take.Draw)*(1-.8f*Blink));

        for (int32 Side = 0; Side < 2; ++Side)
        {
            const double S = Side ? 1. : -1.;
            const V Boot = Side ? Right : Left;
            P[FootL+Side] = pose(Boot,R(0,-11*S,0));
            chain(P[ThighL+Side],P[ShinL+Side],here(P[Body],V(0,.765*S,.025)),
                Boot+V(0,0,.53),V(-1,.56*S,.03),1.71,1.58);
            const V Joint = here(P[Body],V(0,1.706*S,2.08));
            P[ShoulderL+Side] = pose(Joint,R(.26*Face.Pitch,-7*S,4*S+8*S*Stride));
            V Fist = Joint+V(-.47-1.28*S*Stride,.41*S,-3.91+.217*Stride*Stride);
            Fist.Z = FMath::Max(.87,Fist.Z);
            R HandAngle(22-12*S*Stride,-10*S,8*S);
            if (Side == 0)
            {
                const float Plant = smooth(14.86f,17.71f,At);
                Fist = mix(Fist,V(2.87,-2.19,.557),Plant);
                Fist.Z += .654*FMath::Sin(Plant*UE_PI);
                HandAngle = R(17-19*Plant,-9,8-8*Plant);
            }
            else
            {
                Fist = mix(Fist,V(4.28,2.36,.81),Take.Stoop);
                Fist = mix(Fist,V(6.16,3.51,6.13),Take.Draw);
                Fist = mix(Fist,Take.Eye+V(1.88,.39,.91),Take.Slash);
                Fist.Y += .63*FMath::Sin(Take.Slash*UE_PI);
                Fist.Z += .48*FMath::Sin(Take.Slash*UE_PI);
                const R StrikeAxis = (Fist-Take.Eye).Rotation();
                HandAngle = R(12+12*Take.Draw+Take.Slash*(StrikeAxis.Pitch-24),
                    22*Take.Draw+Take.Slash*(StrikeAxis.Yaw-22),9+27*Take.Draw-49*Take.Slash);
            }
            const float Curl = Side ? 20.f-46*Take.Draw+8*Take.Slash : 17.f-21*Take.Stoop;
            // Fit the palm to the planks before solving the elbow. At the
            // kneel the left hand stays loaded while the right draws back.
            if(Fist.Z<2.35)
            {
                const double Limit=Giant::clearance(Side,HandAngle,Curl);
                const double Load=Side ? 0. : smooth(16.65f,17.71f,At);
                Fist.Z=FMath::Lerp(FMath::Max(Fist.Z,Limit),Limit,Load);
            }
            chain(P[ArmL+Side],P[WristL+Side],Joint,Fist,V(1,1.43*S,.18),2.,2.31);
            P[ClawL+Side] = pose(Fist,HandAngle);
            P[TalonL+Side] = pose(V(-.594,0,0),R(Curl,0,0))*P[ClawL+Side];
            if (Side) Take.Hand = here(P[ClawR],V(-.73,0,0));
        }
    }

    float quake(float At)
    {
        float Force = .38f*beat(2.27f,2.39f,2.69f,At) + beat(4.81f,5.09f,5.72f,At)
                    + 1.42f*beat(6.31f,6.49f,7.31f,At) + 1.51f*beat(8.18f,8.31f,8.83f,At)
                    + .66f*beat(17.63f,17.73f,18.07f,At);
        for (int32 I = 0; I < 4; ++I)
        {
            const float Footfall = 9.4f+1.7f*I;
            Force += (.29f+.097f*I)*beat(Footfall-.087f,Footfall,Footfall+.32f,At);
        }
        return Force;
    }

    V observer(float At)
    {
        const float Run = smooth(2.79f,3.48f,At)*(1-smooth(5.62f,6.07f,At));
        V Eye = mix(V(-2.13,.009,1.522),V(-2.023,-.064,1.464),smooth(0,2.3f,At));
        Eye = mix(Eye,V(-1.79,.232,1.679),smooth(2.33f,2.97f,At));
        Eye = mix(Eye,V(2.064,.471,1.614),smooth(2.86f,6.16f,At));
        Eye += V(0,.041*FMath::Sin(At*7.12f),.058*FMath::Sin(At*14.24f))*Run;
        Eye = mix(Eye,V(1.71,.099,1.479),smooth(6.33f,6.88f,At));
        Eye = mix(Eye,V(.805,-.223,.537),smooth(7.56f,8.298f,At));
        Eye = mix(Eye,V(.693,-.158,.767),smooth(8.31f,9.432f,At));
        Eye = mix(Eye,V(.474,.012,.812),smooth(13.2f,18.32f,At));
        Eye = mix(Eye,V(.422,.109,.698),smooth(22.4f,24.7f,At));
        Eye += V(0,.013*FMath::Sin(At*2.21f),.015*FMath::Sin(At*3.08f));
        Eye += V(.011*FMath::Sin(At*51),.018*FMath::Sin(At*41),.029*FMath::Sin(At*56))*quake(At);
        return Eye;
    }

    void camera(const FTake& Take, FFrame& Out)
    {
        const float At = Take.Time;
        V Aim(-1.015,-.88,1.172);
        Aim = mix(Aim,V(4.21,-4.087,3.51),smooth(2.33f,3.29f,At));
        // First catch the roof coming down. Follow Kit across the landing
        // long enough to see his raised palm before the gate bursts.
        const float Across=FMath::Clamp((At-3.17f)/3.57f,0.f,1.f);
        const V Crossing(4.93-2.423*Across,-4.376+8.84*Across,1.034);
        Aim = mix(Aim,Crossing,smooth(3.73f,4.56f,At));
        Aim = mix(Aim,V(13.8,0,3.639),smooth(5.18f,6.22f,At));
        Aim = mix(Aim,V(7.76,3.999,2.61),smooth(6.89f,7.87f,At));
        Aim = mix(Aim,Take.Look-V(0,0,1.32),smooth(8.11f,9.54f,At));
        Aim.Z += 1.32*smooth(12.f,16.17f,At);
        Aim = mix(Aim,Take.Look,smooth(15.24f,17.11f,At));
        Aim = mix(Aim,Take.Hand,.32f*Take.Draw+.46f*Take.Slash);
        Out.Eye = Take.Eye*100.;
        Out.View = (Aim-Take.Eye).Rotation();
        const float Shake = quake(At);
        Out.View.Roll = -1.6f+2.3f*FMath::Sin(At*.73f)-12*beat(7.43f,8.33f,11.01f,At)
            + 1.4f*Shake*FMath::Sin(At*51)+6.f*Take.Slash;
        Out.View.Yaw += 1.11f*Shake*FMath::Sin(At*31);
        Out.View.Pitch += .95f*Shake*FMath::Sin(At*41);
        Out.Fov = 64.f+18.f*smooth(2.3f,3.6f,At)+8.f*beat(6.35f,8.32f,10.8f,At)
            -17.f*beat(3.69f,4.71f,5.8f,At)
            -23.f*smooth(14.8f,19.23f,At)+32.f*Take.Draw+6.f*Take.Slash;
        Out.Night = .92f;
        Out.FogRgb = 0x4f3855;
        Out.FogDensity = .134f+.062f*smooth(4.31f,8.24f,At);
        Out.Flash = smooth(25.29f,25.442f,At)*(1.f-smooth(25.87f,26.56f,At));
        Out.Black = 1.f-smooth(.06f,.74f,At)+smooth(25.89f,26.55f,At);
        Out.Subtitle = TEXT("");
        if (At >= .77f && At < 3.17f) Out.Subtitle = TEXT("Who rang the ferry bell?");
        if (At >= 3.58f && At < 6.02f) Out.Subtitle = TEXT("Kit! The boats are this way!");
        if (At >= 9.85f && At < 12.67f) Out.Subtitle = TEXT("They hear the chain. They're following Kit.");
        if (At >= 15.91f && At < 18.15f) Out.Subtitle = TEXT("Why did it stop?");
    }

    void shield(const FTake& Take, FFrame& Out)
    {
        const float At = Take.Time;
        const float Reach = smooth(18.88f,20.08f,At);
        const float Cover = smooth(24.63f,25.29f,At);
        const float Pulse = smooth(24.82f,25.38f,At);
        const float Omen = beat(20.08f,20.62f,21.67f,At);
        const T View(Out.View,Out.Eye);
        V PalmAt = mix(V(.321,-.144,-.547),V(.371,-.127,-.141),Reach);
        PalmAt = mix(PalmAt,V(.286,-.119,-.124),smooth(21.71f,23.36f,At));
        PalmAt = mix(PalmAt,V(.359,-.025,-.088),Cover);
        PalmAt += V(.003*FMath::Sin(At*17),.003*FMath::Sin(At*12),.004*FMath::Cos(At*11));
        T* P = Out.Pose;
        P[Palm] = pose(PalmAt,R(64+18*Cover,22-17*Cover,6+23*Cover))*View;
        P[Fingers] = pose(V(.092,0,.001),R(-24+6*FMath::Sin(At*5.1f)+28*Cover,1,0))*P[Palm];
        P[Brace] = pose(V(.051,0,.044),R(0,110*Pulse,0),V(.001+.88*Omen+1.51*Pulse))*P[Palm];
        P[Splinters] = pose(V(.32,-.021,0),R(0,0,326*Pulse),V(.001+Pulse*1.92))*View;
        light(Out,5,here(View,V(.23,-.05,.07)),0x67fff5,6.8f,
              (.031f*Omen+Pulse*(.22f+212*Out.Flash))*(1.f-Out.Black));
    }
}

void Build(Watch::Brush* Art)
{
    using namespace Detail;
    for (int32 I = 0; I < Count; ++I) Art[I].pieces.clear();
    backdrop(Art[Yard]);
    road(Art[Yard]);
    desk(Art[Yard],Art[Boat],Art[Lamp]);
    house(Art[Yard],Art[RoofL],Art[RaftersL],4.1f,-1.f);
    house(Art[Yard],Art[RoofR],Art[RaftersR],8.3f,1.f);
    portal(Art);
    wreckage(Art);
    ferryman(Art);
    Giant::build(Art);
    hands(Art);
}

void Sample(float Seconds, FFrame& Frame)
{
    using namespace Detail;
    const float At = FMath::Clamp(Seconds,0.f,Duration);
    FTake Take{At,smooth(14.65f,18.26f,At),smooth(21.66f,24.24f,At),smooth(24.83f,25.38f,At),
        observer(At),V::ZeroVector,V::ZeroVector};
    ruins(At,Frame);
    openingSplit(At,Frame);
    approach(Take,Frame);
    camera(Take,Frame);
    shield(Take,Frame);
    flee(At,Frame);
}
}
