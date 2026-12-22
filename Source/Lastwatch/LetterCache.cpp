#include "LetterCache.h"
#include "ArtTypes.h"

#include <cmath>

namespace Watch::Letters
{
namespace Workshop
{
    constexpr float Turn=6.28318530718f, Degrees=360.f/Turn;
    constexpr unsigned Ash=0x807263, Cedar=0x92532f, Softwood=0xc78648, Brown=0x58372e;
    constexpr unsigned Pitch=0x172637, Steel=0x586474, Brass=0xe2a250, Pewter=0xb4ada0;
    constexpr unsigned Wax=0xad3023, DarkRed=0x752229, Coal=0x30262b, Copper=0xa85933;
    constexpr unsigned Paper=0xffe4b2, Ink=0x463b42, Tide=0x1b5761, Green=0x34958a;
    constexpr unsigned Heat=0xfb712c, Honey=0xffc04f, Snow=0xc2ffff, Cold=0x80fff1;

    void line(Brush& B,float Ax,float Ay,float Az,float Bx,float By,float Bz,
              float W,unsigned Color,bool Lit=false)
    {
        const float U=Bx-Ax, V=By-Ay, H=Bz-Az, L=std::sqrt(U*U+V*V);
        B.box(.5f*(Ax+Bx),.5f*(Ay+By),.5f*(Az+Bz),std::sqrt(L*L+H*H)+.22f*W,
              W,W,Color,std::atan2(V,U)*Degrees,std::atan2(H,L)*Degrees,0,Lit);
    }

    // Arcs stand upright facing the reader. A half turn forms a bail.
    void arc(Brush& B,float X,float Y,float Z,float W,float H,float Width,unsigned Tint,
             int Segments=16,float Start=0,float Portion=1.f)
    {
        for (int I=0;I<Segments;++I)
        {
            const float A=Turn*(Start+I*Portion/Segments), D=A+Turn*Portion/Segments;
            line(B,X,Y+W*std::cos(A),Z+H*std::sin(A),X,Y+W*std::cos(D),Z+H*std::sin(D),
                Width,Tint);
        }
    }

    // Every site has the same folded dispatch and punched brass button.
    // The visual echo in the journal identifies a find without a marker.
    void letter(Brush& B,float X,float Y,float Z)
    {
        B.box(X,Y,Z,.018f,.297f,.186f,Paper);
        for (float Side : {-1.f,1.f})
        {
            line(B,X+.011f,Y+Side*.144f,Z+.088f,X+.011f,Y,Z-.014f,.009f,Brown);
            line(B,X+.01f,Y+Side*.139f,Z-.089f,X+.01f,Y+Side*.04f,Z+.012f,.005f,Softwood);
        }
        B.tube(X+.014f,Y,Z-.014f,.072f,.072f,.019f,DarkRed,0,90);
        B.tube(X+.026f,Y,Z-.014f,.061f,.061f,.012f,Wax,0,90);
        B.box(X+.034f,Y,Z-.014f,.011f,.024f,.024f,Brass,0,0,45,true);
        B.tube(X+.01f,Y,Z+.069f,.033f,.033f,.013f,Brass,0,90);
    }

    void chest(Brush& B,float Top)
    {
        B.box(0,0,.5f*Top,.48f,.59f,Top,Brown);
        for (int Row=0;Row<3;++Row)
            B.box(.245f,0,Top*(.23f+Row*.269f),.019f,.565f,Top*.257f,Row==1 ? Cedar : Ash);
        for (float S : {-1.f,1.f})
        {
            B.box(0,.296f*S,.49f*Top,.512f,.042f,Top,Cedar);
            B.box(.263f,.219f*S,.49f*Top,.037f,.049f,Top,Pitch);
            for (float Z : {.09f,.82f}) B.ball(.282f,.218f*S,Z*Top,.023f,.031f,.033f,Brass);
        }
        for (int I=0;I<4;++I)
            B.box((I-1.5f)*.144f,0,Top-.028f,.14f,.658f,.056f,I%2 ? Softwood : Cedar);
        letter(B,.278f,0,.61f*Top);
    }

    void rim(Brush& B,float X,float Y,float Z,float D,float H,unsigned Tint,bool Lit=false)
    {
        B.tube(X,Y,Z,D,D,H,Tint,0,90,0,Lit);
    }

    void icicles(Brush& B,float X,float Y,float Z)
    {
        for (int I=0;I<4;++I)
        {
            const float H=.054f+.021f*((I+2)%4);
            B.cone(X,Y+.033f*I,Z-.5f*H,.025f,.026f,H,I%2 ? Cold : Snow,0,180,0,I==2);
        }
    }

    void infirmary(Brush& B)
    {
        constexpr float Z=.52f;
        chest(B,Z);
        // Two padded cuffs still bound together through a worn silk bobbin.
        B.box(-.031f,0,Z+.039f,.321f,.601f,.077f,Tide);
        for (float S : {-1.f,1.f})
        {
            const float Y=S*.166f;
            B.box(-.067f,Y,Z+.158f,.092f,.073f,.19f,Copper);
            arc(B,.009f,Y,Z+.247f,.103f,.119f,.053f,DarkRed);
            arc(B,.045f,Y,Z+.247f,.109f,.121f,.02f,Brass);
            B.box(.063f,Y,Z+.119f,.031f,.081f,.071f,Green);
            B.box(.084f,Y,Z+.118f,.014f,.041f,.04f,Brass,0,0,45);
            line(B,.065f,Y,Z+.127f,.122f,Y*.6f,Z+.065f,.017f,Wax);
            line(B,.122f,Y*.6f,Z+.065f,.193f,0,Z+.098f,.014f,Wax);
            B.tube(.086f,Y*1.62f,Z+.113f,.073f,.073f,.205f,Tide);
            B.tube(.086f,Y*1.62f,Z+.221f,.038f,.038f,.063f,Green);
            B.tube(.086f,Y*1.62f,Z+.263f,.041f,.041f,.027f,Softwood);
            B.tube(.086f,Y*1.62f,Z+.108f,.077f,.077f,.081f,Paper);
        }
        B.tube(.191f,0,Z+.071f,.088f,.088f,.132f,Wax);
        for (float H : {.012f,.139f}) B.tube(.191f,0,Z+H,.128f,.128f,.024f,Brass);
        for (int I=0;I<5;++I) B.tube(.191f,0,Z+.034f+.019f*I,.099f,.099f,.009f,DarkRed);
        for (int I=0;I<3;++I) B.tube(.176f,.148f,Z+.008f+.013f*I,.076f,.076f,.013f,Brass);
        B.ball(.19f,0,Z+.189f,.052f,.058f,.061f,Wax);
        B.cone(.19f,0,Z+.219f,.051f,.051f,.088f,Wax);
    }

    void bell(Brush& B)
    {
        // The desk has a foot switch where the normal key would have been.
        B.box(0,0,.054f,.56f,.67f,.102f,Steel);
        B.box(0,0,.514f,.577f,.685f,.073f,Softwood);
        B.box(-.134f,0,.332f,.122f,.63f,.352f,Tide);
        B.box(.208f,0,.413f,.088f,.59f,.165f,Brown);
        for (float S : {-1.f,1.f})
        {
            B.box(.028f,.294f*S,.288f,.271f,.061f,.46f,Cedar);
            B.box(.14f,.294f*S,.292f,.043f,.075f,.463f,Pitch);
            rim(B,.175f,.294f*S,.33f,.051f,.027f,Brass);
            B.box(.115f,.131f*S,.158f,.246f,.027f,.123f,Steel,0,-13);
        }
        B.box(.096f,0,.187f,.355f,.234f,.056f,Brass,0,-13);
        for (int I=0;I<5;++I)
            B.box(-.028f+.067f*I,0,.247f-.015f*I,.043f,.222f,.022f,Pitch,0,-13);
        letter(B,.264f,0,.412f);
        B.tube(0,.112f,.691f,.148f,.148f,.291f,Pitch);
        for (int I=0;I<10;++I)
            B.tube(0,.112f,.584f+I*.024f,.174f,.174f,.016f,I%2 ? Brass : Copper);
        B.tube(0,.112f,.858f,.109f,.109f,.061f,Brass);
        B.ball(0,.112f,.923f,.084f,.084f,.088f,Cold,0,0,0,true);
        B.box(-.095f,-.177f,.784f,.064f,.056f,.455f,Brown);
        B.box(0,-.177f,.99f,.274f,.071f,.045f,Pitch);
        B.tube(.073f,-.177f,.934f,.022f,.022f,.129f,Brass);
        B.ball(.073f,-.177f,.875f,.139f,.139f,.152f,Brass);
        B.cone(.073f,-.177f,.845f,.192f,.193f,.206f,Brass);
        B.tube(.073f,-.177f,.751f,.214f,.214f,.035f,Copper);
        B.ball(.073f,-.177f,.711f,.061f,.061f,.071f,Brass);
        line(B,0,.112f,.921f,.036f,-.024f,1.023f,.014f,Cold,true);
        line(B,.036f,-.024f,1.023f,.073f,-.177f,1.002f,.014f,Cold,true);
    }

    void cider(Brush& B)
    {
        chest(B,.39f);
        for (float S : {-1.f,1.f})
        {
            B.box(-.05f,.267f*S,.746f,.108f,.073f,.711f,Brown);
            B.box(-.05f,.267f*S,1.033f,.147f,.133f,.129f,Steel);
            rim(B,.029f,.267f*S,1.033f,.062f,.03f,Brass);
        }
        B.box(-.05f,0,1.035f,.111f,.638f,.094f,Cedar);
        B.tube(-.05f,0,1.001f,.074f,.074f,.492f,Steel);
        for (int I=0;I<10;++I) B.tube(-.05f,0,.791f+.042f*I,.09f,.09f,.018f,Pewter,0,0,6);
        B.tube(-.05f,0,1.226f,.046f,.046f,.556f,Brass,0,0,90);
        B.tube(-.05f,0,.762f,.344f,.344f,.057f,Cedar);
        B.tube(0,0,.525f,.41f,.41f,.267f,Brown);
        for (int I=0;I<14;++I)
        {
            const float A=I*Turn/14;
            B.box(.2f*std::cos(A),.2f*std::sin(A),.532f,.047f,.081f,.288f,
                I%2 ? Cedar : Softwood,A*Degrees);
        }
        for (float H : {.459f,.625f}) B.tube(0,0,H,.454f,.454f,.036f,Pitch);
        for (int I=0;I<9;++I)
        {
            const float A=I*Turn/9;
            B.ball(.148f*std::cos(A),.148f*std::sin(A),.682f,.102f,.105f,.096f,I%3 ? Wax : Honey);
        }
        icicles(B,.202f,-.074f,.652f);
    }

    void skates(Brush& B)
    {
        chest(B,.522f);
        for (float S : {-1.f,1.f})
        {
            const float Y=.143f*S;
            // A steel runner turned up at the toe under a stitched boot.
            B.box(-.011f,Y,.548f,.396f,.021f,.044f,Pewter);
            line(B,.184f,Y,.544f,.247f,Y,.581f,.027f,Pewter);
            for (float X : {-.128f,.108f}) B.box(X,Y,.595f,.058f,.035f,.082f,Steel);
            B.box(.006f,Y,.652f,.44f,.172f,.053f,Coal);
            B.ball(.102f,Y,.725f,.29f,.184f,.141f,DarkRed);
            B.box(-.075f,Y,.787f,.226f,.171f,.245f,Wax,0,-6);
            B.tube(-.089f,Y,.914f,.232f,.224f,.067f,Paper,0,-6);
            B.tube(-.089f,Y,.948f,.161f,.171f,.017f,Coal,0,-6);
            for (int I=0;I<3;++I)
                for (float T : {-1.f,1.f})
                    line(B,.046f,Y+.064f*T,.882f-.038f*I,.061f,Y-.064f*T,.848f-.038f*I,.011f,Paper);
        }
        arc(B,-.113f,0,.93f,.14f,.261f,.017f,Paper,10,0,.5f);
        icicles(B,.146f,-.171f,.766f);
    }

    void jar(Brush& B)
    {
        chest(B,.41f);
        B.tube(0,0,.428f,.562f,.562f,.048f,Brown);
        B.tube(0,0,.456f,.422f,.421f,.037f,Copper);
        B.ball(0,0,.707f,.465f,.465f,.562f,Copper);
        B.tube(0,0,.912f,.286f,.286f,.166f,Copper);
        for (float H : {.636f,.667f,.861f,.974f})
        {
            const float D=H<.7f ? .468f : H<.9f ? .407f : .354f;
            B.tube(0,0,H,D,D,.023f,Paper);
        }
        B.tube(0,0,1.009f,.338f,.338f,.061f,Tide);
        B.tube(0,0,1.041f,.284f,.284f,.011f,Ink);
        arc(B,0,-.189f,.846f,.149f,.121f,.044f,Copper,12,.15f,.66f);
        B.box(.228f,.004f,.751f,.021f,.074f,.091f,Tide,0,0,9);
        for (int I=0;I<4;++I)
            B.box(.208f,.03f-I*.023f,.814f,.021f,.015f,.063f-.008f*(I%2),Tide,0,-18,5);
        B.box(.221f,.064f,.763f,.019f,.023f,.074f,Tide,0,0,37);
        icicles(B,.138f,-.075f,1.025f);
    }

    void diving(Brush& B)
    {
        chest(B,.482f);
        B.tube(0,0,.524f,.532f,.527f,.075f,Steel);
        B.tube(0,0,.595f,.457f,.457f,.096f,Brass);
        B.ball(-.014f,0,.814f,.486f,.509f,.535f,Copper);
        for (float S : {-1.f,1.f})
        {
            B.tube(0,.242f*S,.844f,.198f,.198f,.092f,Brass,0,0,90);
            B.tube(0,.289f*S,.844f,.156f,.156f,.021f,Tide,0,0,90);
        }
        rim(B,.188f,0,.813f,.361f,.09f,Brass);
        rim(B,.236f,0,.813f,.32f,.014f,Pitch);
        rim(B,.246f,0,.813f,.283f,.019f,Tide);
        for (int I=-1;I<=1;++I)
        {
            const float D=I ? .263f : .296f;
            B.box(.266f,I*.071f,.814f,.019f,.013f,D,Brass);
            B.box(.269f,0,.814f+I*.071f,.019f,D,.015f,Brass);
        }
        for (int I=0;I<12;++I)
        {
            const float A=I*Turn/12;
            rim(B,.237f,.17f*std::cos(A),.813f+.17f*std::sin(A),.021f,.012f,Steel);
        }
        arc(B,-.079f,.139f,1.037f,.151f,.134f,.039f,Pitch,12,-.08f,.6f);
        B.tube(-.079f,0,1.058f,.121f,.121f,.088f,Brass);
        line(B,-.079f,.282f,.999f,0,.274f,.862f,.042f,Cold);
        icicles(B,.036f,.201f,.954f);
    }

    void hearth(Brush& B)
    {
        B.tube(0,0,.095f,.656f,.656f,.156f,Coal);
        B.tube(0,0,.191f,.681f,.681f,.049f,Brass);
        B.tube(0,0,.464f,.544f,.544f,.556f,Pitch);
        B.tube(0,0,.769f,.645f,.645f,.073f,Steel);
        rim(B,.241f,0,.427f,.391f,.089f,Copper);
        rim(B,.291f,0,.427f,.337f,.039f,Heat,true);
        for (int I=-2;I<=2;++I)
            B.box(.321f,.064f*I,.432f,.022f,.024f,.365f-.027f*I*I,Pitch);
        B.box(.316f,0,.428f,.045f,.361f,.019f,Pitch);
        B.tube(-.131f,.152f,1.054f,.134f,.134f,.542f,Steel);
        for (float Z : {.833f,1.24f,1.334f})
            B.tube(-.131f,.152f,Z,.166f,.166f,.049f,Copper);
        B.tube(-.131f,.152f,1.358f,.112f,.112f,.011f,Pitch);
        B.ball(.036f,-.117f,.894f,.241f,.264f,.191f,Green);
        B.tube(.036f,-.117f,.974f,.179f,.179f,.035f,Brass);
        B.ball(.036f,-.117f,1.011f,.053f,.052f,.053f,Coal);
        arc(B,.035f,-.117f,.921f,.13f,.19f,.018f,Pitch,9,0,.5f);
        line(B,.044f,-.191f,.892f,.063f,-.32f,.955f,.047f,Green);
        letter(B,.322f,0,.679f);
    }

    void beaconLamp(Brush& B)
    {
        chest(B,.472f);
        B.box(-.185f,.198f,.891f,.081f,.078f,.917f,Cedar);
        B.box(-.086f,.091f,1.323f,.523f,.073f,.062f,Brown,-46);
        line(B,-.172f,.199f,1.091f,-.058f,.064f,1.301f,.042f,Softwood);
        arc(B,0,0,1.01f,.167f,.229f,.017f,Steel,12,0,.5f);
        B.tube(0,0,1.279f,.031f,.031f,.119f,Brass);
        B.tube(0,0,.714f,.316f,.316f,.118f,Tide);
        B.tube(0,0,.789f,.367f,.367f,.04f,Brass);
        B.ball(0,0,.929f,.251f,.251f,.294f,Honey,0,0,0,true);
        B.cone(0,0,1.153f,.416f,.416f,.188f,Wax);
        B.tube(0,0,1.055f,.398f,.398f,.037f,Copper);
        for (int I=0;I<6;++I)
        {
            const float A=Turn*(I+.5f)/6;
            B.tube(.158f*std::cos(A),.158f*std::sin(A),.914f,.021f,.021f,.31f,Steel);
        }
        B.box(.133f,-.207f,.573f,.133f,.116f,.192f,Green);
        B.tube(.133f,-.207f,.678f,.071f,.071f,.041f,Copper);
        B.tube(.133f,-.207f,.711f,.053f,.053f,.027f,Brass);
    }
}

void art(Brush& b, unsigned seed, int index)
{
    switch (object(seed,index))
    {
    case Thread:  Workshop::infirmary(b); break;
    case Treadle: Workshop::bell(b); break;
    case Press:   Workshop::cider(b); break;
    case Skates:  Workshop::skates(b); break;
    case Pitcher: Workshop::jar(b); break;
    case Helmet:  Workshop::diving(b); break;
    case Stove:   Workshop::hearth(b); break;
    case Lamp:    Workshop::beaconLamp(b); break;
    default: break;
    }
}
}
