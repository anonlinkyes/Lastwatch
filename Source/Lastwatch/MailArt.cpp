#include "MailArt.h"

#include <cmath>

namespace Watch::MailArt
{
namespace Detail
{
    constexpr float Rad=.01745329251994f;
    constexpr unsigned Iron=0x151e25, Zinc=0x78888b, Patina=0x2b5d5c, Copper=0xa26a32;
    constexpr unsigned Brass=0xe8af60, Light=0xffebbf, Paper=0xe7bf83, Ink=0x58372e;
    constexpr unsigned Red=0xb33224, Rust=0x964833, Wood=0x382d2d, Hide=0x835039;
    constexpr unsigned Sea=0x61e3cb, Snow=0xd1dce4;

    // A piece of bent tube between two points. The slight overlap keeps
    // the round joints soldered through the tight returns of the horn.
    void pipe(Brush& B,float X,float Y,float Z,float X1,float Y1,float Z1,float D,unsigned Tint)
    {
        const float U=X1-X,V=Y1-Y,W=Z1-Z,R=std::sqrt(U*U+V*V);
        B.tube(.5f*(X+X1),.5f*(Y+Y1),.5f*(Z+Z1),D,D,std::sqrt(R*R+W*W)+.31f*D,
            Tint,std::atan2(V,U)/Rad,-std::atan2(R,W)/Rad);
    }

    void loop(Brush& B,float X,float Y,float Z,float R,float D,int Sides,unsigned Tint)
    {
        for(int I=0;I<Sides;++I)
        {
            const float A=360.f*I*Rad/Sides,C=360.f*(I+1)*Rad/Sides;
            pipe(B,X,Y+std::cos(A)*R,Z+std::sin(A)*R,
                 X,Y+std::cos(C)*R,Z+std::sin(C)*R,D,Tint);
        }
    }

    // A pair of small feathers beside every wax seal. The same mark
    // faces a traveller at the postbox, in three caches and on the bag.
    void letter(Brush& B,float X,float Y,float Z)
    {
        B.box(X,Y,Z,.024f,.235f,.147f,Light,0,0,0,true);
        for(float S:{-1.f,1.f})
        {
            pipe(B,X+.012f,Y+.113f*S,Z+.067f,X+.012f,Y,Z-.007f,.009f,Ink);
            pipe(B,X+.012f,Y+.11f*S,Z-.065f,X+.012f,Y+.046f*S,Z+.008f,.007f,Copper);
            for(int I=0;I<2;++I)
                B.box(X,Y+(.157f-.008f*I)*S,Z+.036f-.039f*I,.031f,
                    .103f-.018f*I,.026f,Brass,0,0,-17.f*S);
        }
        B.ball(X+.02f,Y,Z-.008f,.022f,.061f,.058f,Red);
        B.tube(X+.033f,Y,Z-.007f,.023f,.023f,.008f,Brass,0,-90.f);
    }

    // The three stops have matching red streamers. Punched brass discs
    // count up along the road even on the backs of the folded flags.
    void flag(Brush& B,float X,float Y,float Top,int Punches)
    {
        B.box(X,Y,.49f*Top,.075f,.071f,Top,Wood);
        B.box(X,Y,Top-.194f,.094f,.087f,.369f,Rust);
        B.tube(X,Y,Top,.103f,.103f,.047f,Brass);
        B.ball(X,Y,Top+.045f,.08f,.08f,.091f,Light,0,0,0,true);
        B.box(X,Y+.124f,Top-.173f,.042f,.224f,.207f,Red,0,0,-3);
        B.box(X-.014f,Y+.28f,Top-.154f,.037f,.124f,.208f,Red,13,0,-7);
        for(float S:{-1.f,1.f})
            B.box(X-.011f,Y+.355f,Top-.139f+.071f*S,.032f,.127f,.06f,Rust,-19,0,-14.f*S);
        for(float H:{.069f,.257f})
            B.tube(X,Y,Top-H,.128f,.128f,.027f,Brass);
        for(int I=0;I<Punches;++I)
            B.tube(X,Y+.085f+.069f*I,Top-.176f+.004f*I,.041f,.041f,.049f,Brass,0,-90.f);
    }

    void postbox(Brush& B)
    {
        // Attached to the town side of the left striped gate post. One
        // bracket leans into the old wood just below its lowest collar.
        B.box(-.116f,0,.873f,.76f,.211f,.074f,Wood);
        B.box(-.04f,0,.914f,.516f,.546f,.052f,Hide);
        B.box(-.208f,0,.689f,.589f,.088f,.092f,Ink,0,31.f);
        B.box(-.345f,0,.712f,.058f,.284f,.359f,Iron);
        B.box(0,0,1.098f,.433f,.459f,.328f,Rust);
        B.tube(-.011f,0,1.247f,.466f,.474f,.436f,Rust,0,-90);
        B.box(.216f,0,1.099f,.044f,.444f,.315f,Red);
        B.tube(.218f,0,1.25f,.433f,.442f,.041f,Red,0,-90);
        B.box(0,0,.967f,.463f,.483f,.064f,Iron);
        // Repaired rolled edges on the rain hood. Only the upper half
        // is exposed. The slot and letters sit below its dripping lip.
        for(int I=0;I<9;++I)
        {
            const float A=10.f+20.f*I;
            B.box(.013f,.24f*std::cos(A*Rad),1.25f+.24f*std::sin(A*Rad),
                .542f,.022f,.091f,I==2 ? Zinc:Iron,0,0,-A);
            B.box(.285f,.241f*std::cos(A*Rad),1.25f+.241f*std::sin(A*Rad),
                .026f,.023f,.09f,Brass,0,0,-A);
        }
        for(float S:{-1.f,1.f})
        {
            B.box(-.013f,.238f*S,1.124f,.459f,.027f,.282f,Red);
            for(float T:{-1.f,1.f})
                B.tube(.168f*T,.257f*S,1.044f,.031f,.031f,.022f,Brass,0,0,90);
            B.box(.25f,.19f*S,1.107f,.026f,.032f,.139f,Iron);
        }
        B.box(.246f,0,1.326f,.03f,.314f,.064f,Iron);
        B.box(.275f,0,1.371f,.112f,.335f,.022f,Brass,0,-8);
        B.box(.278f,-.031f,1.314f,.086f,.217f,.019f,Light,0,-12);
        B.box(.275f,.036f,1.301f,.083f,.196f,.018f,Paper,9,-23);
        letter(B,.254f,0,1.158f);
        B.tube(.263f,0,1.034f,.069f,.069f,.042f,Brass,0,-90);
        B.box(.286f,0,1.034f,.011f,.011f,.044f,Iron);
        B.tube(-.094f,.269f,1.157f,.126f,.126f,.054f,Iron,0,0,90);
        B.box(-.094f,.279f,1.463f,.054f,.046f,.617f,Copper,0,5);
        B.tube(-.094f,.297f,1.157f,.071f,.071f,.023f,Brass,0,0,90);
        B.box(.011f,.28f,1.696f,.246f,.052f,.159f,Red);
        B.box(.028f,.281f,1.696f,.153f,.063f,.03f,Light,0,0,0,true);
    }

    // A shallow shelf well above the seasonal snow line. Long straps and
    // the battered foot are shared by the two remaining outdoor posts.
    void shelf(Brush& B)
    {
        B.box(-.086f,0,.417f,.156f,.19f,.891f,Ink);
        B.box(-.109f,-.063f,.375f,.192f,.119f,.805f,Wood,0,0,-4);
        B.box(-.037f,0,.245f,.311f,.334f,.376f,Wood);
        for(float Z:{.235f,.376f,.738f})
            B.box(-.063f,0,Z,.277f,.347f,.047f,Z>.4f ? Copper:Iron);
        for(float S:{-1.f,1.f})
        {
            B.box(-.033f,.186f*S,.638f,.104f,.412f,.062f,Wood,0,0,-44*S);
            B.box(.018f,.181f*S,.811f,.423f,.349f,.088f,Hide,0,0,-S);
            B.box(.212f,.176f*S,.812f,.051f,.312f,.026f,Paper,0,0,-S);
            B.box(.228f,.275f*S,.819f,.061f,.072f,.098f,Iron);
            B.tube(.259f,.275f*S,.819f,.026f,.026f,.014f,Brass,0,-90);
        }
        B.box(-.062f,0,.856f,.364f,.759f,.043f,Iron);
    }

    void cache(Brush& B,Regions::Biome Biome)
    {
        shelf(B);
        flag(B,-.118f,-.302f,1.91f,1);
        // Small storm lamp hung from the hook. The cold glass has split
        // on the right and been held with a strip of salvaged copper.
        B.box(-.114f,-.147f,1.552f,.074f,.416f,.049f,Iron,0,0,4);
        B.tube(-.117f,-.02f,1.488f,.023f,.023f,.128f,Brass);
        B.cone(-.117f,-.02f,1.412f,.235f,.235f,.092f,Patina);
        B.ball(-.117f,-.02f,1.311f,.134f,.141f,.159f,Light,0,0,0,true);
        B.tube(-.117f,-.02f,1.241f,.176f,.176f,.036f,Iron);
        B.tube(-.117f,-.02f,1.304f,.156f,.156f,.016f,Copper);
        for(float S:{-1.f,1.f})
            B.tube(-.117f,-.02f+.079f*S,1.303f,.013f,.013f,.161f,Brass);
        if(Biome==Regions::Desert)
        {
            B.ball(0,0,1.016f,.377f,.402f,.317f,Rust);
            B.tube(0,0,.909f,.281f,.289f,.064f,Hide);
            B.tube(0,0,1.152f,.213f,.213f,.087f,Patina);
            B.tube(0,0,1.197f,.252f,.252f,.024f,Copper);
            B.tube(0,0,1.216f,.176f,.176f,.024f,Wood);
            for(float S:{-1.f,1.f}) loop(B,0,.176f*S,1.079f,.065f,.024f,8,Rust);
        }
        else if(Biome==Regions::Island)
        {
            B.ball(0,0,1.038f,.348f,.363f,.341f,Patina);
            B.ball(.139f,.032f,1.119f,.044f,.095f,.037f,Sea,0,0,17,true);
            for(int I=0;I<3;++I)
                B.tube(0,0,.948f+.085f*I,I==1 ? .37f:.321f,I==1 ? .38f:.342f,.016f,Paper);
            loop(B,.014f,0,1.038f,.185f,.018f,14,Paper);
            B.tube(0,0,1.211f,.087f,.087f,.036f,Brass);
        }
        else
        {
            B.box(0,0,1.025f,.306f,.46f,.289f,Patina);
            B.box(0,0,1.167f,.326f,.481f,.051f,Iron);
            B.box(.158f,0,1.087f,.018f,.409f,.144f,Wood);
            B.box(.171f,0,1.137f,.044f,.419f,.018f,Brass);
            if(Biome==Regions::Boreal)
            {
                B.ball(.016f,.014f,1.189f,.349f,.484f,.08f,Snow);
                for(int I=0;I<3;++I)
                    B.cone(.171f,.208f-.029f*I,1.155f-.016f*I,.03f,.03f,.09f+.035f*I,Sea,0,180);
            }
            else
            {
                pipe(B,.014f,-.197f,1.204f,.049f,.163f,1.206f,.012f,Ink);
                for(int I=0;I<4;++I)
                    for(float S:{-1.f,1.f})
                        B.ball(.025f+.011f*I+.051f*S,-.059f+.057f*I,1.206f,
                            .159f-.018f*I,.067f,.018f,I%2 ? Copper:Brass,19*S);
            }
        }
        B.box(.188f,0,.962f,.042f,.359f,.186f,Rust,0,5);
        letter(B,.221f,0,.968f);
    }

    void wireStop(Brush& B)
    {
        shelf(B);
        flag(B,-.163f,-.325f,1.882f,2);
        B.box(-.149f,.288f,1.263f,.102f,.093f,.802f,Ink,0,0,-5);
        B.box(-.13f,.01f,1.626f,.099f,.745f,.092f,Wood,0,0,-3);
        for(float S:{-1.f,1.f})
        {
            B.tube(-.135f,.221f*S,1.735f+.012f*S,.054f,.054f,.162f,Copper);
            for(int I=0;I<3;++I)
                B.tube(-.135f,.221f*S,1.695f+.012f*S+.043f*I,.121f,.121f,.033f,Patina);
            B.ball(-.135f,.221f*S,1.799f+.012f*S,.091f,.091f,.095f,Sea,0,0,0,true);
            B.tube(0,.201f*S,1.118f,.488f,.488f,.041f,Ink,0,0,90);
            B.tube(0,.224f*S,1.118f,.396f,.396f,.027f,Copper,0,0,90);
            B.tube(0,.253f*S,1.118f,.164f,.164f,.071f,Iron,0,0,90);
        }
        // The wire pays out across the front of the drum. Green ink
        // follows it down from the two glass insulators to the envelope.
        B.tube(0,0,1.118f,.327f,.327f,.381f,Patina,0,0,90);
        for(int I=0;I<13;++I)
            B.tube(0,-.168f+.028f*I,1.118f,.343f,.343f,.018f,
                I==3 ? Sea:Copper,0,0,90,I==3);
        pipe(B,-.135f,.221f,1.799f,-.061f,.117f,1.463f,.017f,Sea);
        pipe(B,-.061f,.117f,1.463f,.104f,-.077f,1.257f,.015f,Sea);
        pipe(B,-.135f,-.221f,1.799f,-.044f,-.19f,1.452f,.02f,Copper);
        pipe(B,-.044f,-.19f,1.452f,.084f,-.131f,1.263f,.02f,Copper);
        B.box(.179f,0,1.064f,.038f,.406f,.197f,Rust,0,3);
        letter(B,.211f,0,1.076f);
        B.box(.184f,-.101f,1.192f,.036f,.034f,.099f,Patina,0,13);
        B.tube(.204f,-.095f,1.212f,.022f,.022f,.028f,Sea,0,-90,0,true);
    }

    // The mouth and rim turn towards the road. Keep the brass return
    // loops open so a player looking across them can see the background.
    void instrument(Brush& B,float X,float Z)
    {
        loop(B,X,-.047f,Z,.133f,.038f,15,Brass);
        loop(B,X+.007f,-.047f,Z,.082f,.024f,11,Copper);
        pipe(B,X,-.286f,Z+.081f,X,-.047f,Z+.081f,.029f,Brass);
        pipe(B,X,-.333f,Z+.081f,X,-.281f,Z+.081f,.046f,Copper);
        B.tube(X,-.336f,Z+.081f,.071f,.071f,.019f,Brass,0,0,90);
        pipe(B,X,-.053f,Z+.133f,X,.086f,Z+.133f,.041f,Brass);
        pipe(B,X,.083f,Z+.133f,X+.072f,.241f,Z+.133f,.061f,Copper);
        // A flared bell, rolled lip and inset dark throat. Both handheld
        // and installed versions use the same silhouette and valve dents.
        B.cone(X+.071f,.232f,Z+.133f,.248f,.248f,.258f,Brass,66,90);
        B.tube(X+.121f,.347f,Z+.133f,.274f,.274f,.033f,Copper,66,90);
        B.tube(X+.129f,.365f,Z+.133f,.272f,.272f,.019f,Brass,66,90);
        B.tube(X+.134f,.376f,Z+.133f,.237f,.237f,.009f,Ink,66,90);
        B.tube(X+.136f,.38f,Z+.133f,.122f,.122f,.009f,Iron,66,90);
        for(int I=0;I<2;++I)
        {
            const float Y=-.009f+.056f*I;
            B.tube(X+.019f,Y,Z+.121f,.037f,.037f,.129f,Patina);
            B.tube(X+.019f,Y,Z+.182f,.026f,.026f,.075f,Copper);
            B.tube(X+.019f,Y,Z+.211f,.046f,.046f,.016f,Brass);
        }
        B.tube(X,.091f,Z+.131f,.076f,.076f,.035f,Red,0,0,90);
        B.box(X+.017f,.123f,Z+.043f,.025f,.047f,.197f,Red,0,0,18);
        B.box(X+.036f,.11f,Z-.063f,.019f,.033f,.077f,Rust,0,0,-12);
    }

    void pouch(Brush& B)
    {
        flag(B,-.208f,-.316f,1.847f,3);
        B.box(-.077f,0,.262f,.392f,.541f,.562f,Wood,0,-4,1);
        B.box(-.061f,0,.575f,.416f,.572f,.108f,Zinc);
        B.box(-.092f,0,.628f,.494f,.652f,.071f,Iron);
        B.box(-.146f,0,.876f,.211f,.533f,.512f,Wood,0,0,-6);
        // An overfilled bag, the bent corner of June's log caught in
        // the flap and a bronze clasp polished by her thumb.
        B.ball(.047f,0,.842f,.463f,.654f,.43f,Ink);
        B.box(.044f,0,.872f,.329f,.561f,.387f,Hide,0,4);
        B.box(.094f,.039f,1.052f,.209f,.486f,.091f,Iron,3,0,-7);
        B.box(.109f,.039f,1.069f,.219f,.464f,.033f,Light,3,0,-7);
        B.box(.061f,0,1.098f,.353f,.603f,.073f,Rust,0,4);
        B.box(.229f,0,1.018f,.092f,.58f,.218f,Rust,0,13);
        for(float S:{-1.f,1.f})
        {
            B.box(.048f,.222f*S,1.149f,.398f,.064f,.029f,Ink,0,4);
            B.box(.272f,.222f*S,1.032f,.024f,.062f,.271f,Ink,0,11);
            B.box(.282f,.222f*S,.909f,.038f,.081f,.071f,Brass);
            B.box(.306f,.222f*S,.91f,.015f,.043f,.034f,Ink);
            B.ball(.306f,.222f*S,.971f,.013f,.024f,.024f,Brass);
            B.box(-.037f,.301f*S,.821f,.264f,.073f,.213f,Hide);
            pipe(B,-.102f,.317f*S,.911f,-.21f,.199f*S,1.328f,.054f,Ink);
        }
        pipe(B,-.21f,-.199f,1.328f,-.21f,.199f,1.328f,.054f,Ink);
        letter(B,.287f,0,.997f);
        instrument(B,.017f,1.296f);
    }
}

void site(Brush& B,unsigned Seed,int Step)
{
    if(!Seed) return;
    switch(Step)
    {
    case MailRun::Offered: Detail::postbox(B); break;
    case MailRun::First: Detail::cache(B,Regions::biome(Seed)); break;
    case MailRun::Second: Detail::wireStop(B); break;
    case MailRun::Pouch: Detail::pouch(B); break;
    default: break;
    }
}

void horn(Brush& B)
{
    const auto Start=B.pieces.size();
    // A spring catch across the unoccupied rib between the two frontal
    // sockets. The rotating signal and its stone skirt remain clear.
    B.box(.665f,0,.936f,.104f,.362f,.151f,Detail::Wood);
    B.box(.724f,0,.936f,.045f,.378f,.078f,Detail::Iron);
    for(float Y:{-.14f,.049f})
    {
        B.box(.76f,Y,.873f,.127f,.037f,.037f,Detail::Iron);
        B.box(.816f,Y,.907f,.036f,.038f,.089f,Detail::Copper);
        B.ball(.818f,Y,.956f,.043f,.043f,.042f,Detail::Brass);
    }
    Detail::instrument(B,.775f,.965f);
    for(auto I=Start;I<B.pieces.size();++I)
    {
        auto& P=B.pieces[I];
        const float X=P.x;
        P.x=.5f*X-.8660254f*P.y;
        P.y=.8660254f*X+.5f*P.y;
        P.yaw+=60.f;
    }
}
}
