#pragma once

// Deterministic village artwork, in metres. Local X points forward.
#include "ArtTypes.h"
#include "MercySignal.h"
#include "Homestead.h"
#include "WagonRoad.h"
#include "WatchGame.h"
#include <cmath>

namespace Watch {
namespace Woodcut {
constexpr unsigned timber = 0x58372e, oak = 0x92532f, pine = 0xc78648;
constexpr unsigned iron = 0x263245, steel = 0x586474, brass = 0xe2a250;
constexpr unsigned ink = 0x172637, ocean = 0x1b5761, jade = 0x278789;
constexpr unsigned clay = 0xb94732, wool = 0xf3ce91, sun = 0xffc04f;
constexpr unsigned stone = 0x706565, slate = 0x443e49;

inline void runner(Brush& b) {
    constexpr unsigned ivory = 0xeed8ad, aged = 0xb28b62, rope = 0x442d30;
    // Suspended skeleton. A winding cord holds the rib cage open.
    b.tube(0,0,1.2f,.115f,.12f,.73f,rope);
    b.box(0,0,.91f,.22f,.39f,.20f,aged);
    b.box(.04f,0,.96f,.24f,.43f,.085f,rope);
    b.box(.01f,.06f,.78f,.24f,.22f,.33f,clay,8,4,8);
    b.box(.01f,0,1.49f,.21f,.62f,.12f,aged);
    b.ball(.11f,0,1.73f,.37f,.39f,.39f,ivory);
    b.box(.2f,0,1.6f,.16f,.24f,.106f,aged);
    b.box(.26f,0,1.625f,.054f,.2f,.05f,ivory);
    b.box(.263f,0,1.705f,.092f,.316f,.102f,ink);
    b.box(.278f,0,1.785f,.079f,.299f,.06f,aged);
    for (int side : {-1,1}) {
        const float s = float(side);
        b.box(.315f,s*.088f,1.71f,.026f,.06f,.021f,clay);
        b.ball(0,s*.306f,1.47f,.21f,.184f,.2f,ivory);
        b.box(-.07f*s,.357f*s,1.3f,.1f,.12f,.4f,ivory,0,-s*21,9*s);
        b.ball(-.13f*s,.385f*s,1.12f,.146f,.159f,.151f,rope);
        b.box(.02f-.13f*s,.39f*s,1.09f,.37f,.092f,.116f,aged,0,-s*18,0);
        b.ball(.2f-.13f*s,.39f*s,1.09f-s*.062f,.144f,.114f,.18f,ivory);
        b.cone(.25f-.13f*s,.39f*s,1.005f-s*.062f,.08f,.087f,.24f,aged,0,194);
        for (int i=0;i<3;++i) {
            b.box(.04f,(.12f+.022f*i)*s,1.12f+.121f*i,.235f,.166f,.058f,
                  ivory,12*s,0,-12*s);
        }
        b.box(s*.086f,.136f*s,.687f,.115f,.124f,.45f,ivory,0,23*s,5*s);
        b.ball(.176f*s,.16f*s,.482f,.177f,.16f,.179f,rope);
        b.box(.115f*s-.076f,.16f*s,.286f,.103f,.117f,.44f,aged,0,-21-16*s,0);
        b.box(.065f*s-.074f,.16f*s,.091f,.29f,.16f,.135f,ivory,11*s);
    }
}

inline void drowned(Brush& b) {
    constexpr unsigned wax = 0x99aa77, rot = 0x647657, tar = 0x393b3b;
    b.ball(-.096f,0,1.26f,.97f,1.04f,1.02f,tar);
    b.ball(.1f,-.04f,1.21f,.8f,.91f,.76f,rot);
    b.ball(.22f,-.08f,1.225f,.61f,.744f,.63f,wax);
    b.tube(0,0,.94f,.813f,.95f,.123f,timber);
    b.box(.41f,0,.94f,.067f,.194f,.14f,brass);
    b.tube(0,0,.764f,.836f,.86f,.25f,tar);
    b.ball(.024f,-.097f,1.793f,.53f,.533f,.51f,rot);
    b.box(.214f,-.1f,1.8f,.168f,.355f,.22f,wax,0,5,9);
    b.box(.26f,-.1f,1.797f,.127f,.338f,.071f,tar,0,6,9);
    b.box(.241f,-.1f,1.666f,.164f,.229f,.107f,timber,0,-7,9);
    b.box(.321f,-.1f,1.704f,.033f,.151f,.053f,wool,0,0,9);
    b.box(.339f,-.183f,1.81f,.04f,.075f,.045f,sun);
    // Tangled anchors and fragments of an old diving suit.
    b.tube(-.3f,-.22f,1.564f,.44f,.44f,.31f,iron,0,11,9);
    b.tube(-.329f,-.202f,1.704f,.477f,.477f,.064f,brass,0,11,9);
    for (int side : {-1,1}) {
        const float s = float(side);
        b.ball(-.07f,.477f*s,1.378f,.444f,.345f,.48f,tar);
        b.box(-.02f,.568f*s,1.169f,.287f,.266f,.515f,rot,0,23+6*s,14*s);
        b.tube(.097f,.65f*s,.968f,.319f,.33f,.147f,timber,0,32,0);
        b.box(.234f,.65f*s,.93f,.419f,.204f,.22f,wax,0,14*s,0);
        b.ball(.452f,.65f*s,.932f+.061f*s,.26f,.236f,.266f,rot);
        b.box(.04f*s,.233f*s,.615f,.35f,.329f,.43f,tar,0,11*s,0);
        b.box(.051f*s,.248f*s,.322f,.296f,.296f,.38f,rot,0,-13*s,0);
        b.box(.146f*s,.257f*s,.326f,.367f,.356f,.135f,iron,0,-13*s,0);
        b.box(.071f+.037f*s,.25f*s,.126f,.445f,.314f,.233f,timber,13*s);
    }
}

inline void horned(Brush& b) {
    constexpr unsigned basalt = 0x3f2c44, plum = 0x6b3648, ember = 0xd6562b;
    b.ball(-.11f,0,1.78f,.89f,1.38f,1.173f,basalt);
    b.box(0,0,1.342f,.593f,.672f,.706f,plum);
    b.box(.101f,0,1.276f,.554f,.86f,.153f,iron);
    b.box(.08f,0,.971f,.54f,.451f,.54f,clay,0,11,0);
    b.ball(.09f,0,2.404f,.585f,.665f,.571f,plum);
    b.box(.328f,0,2.312f,.274f,.39f,.364f,basalt,0,-12,0);
    b.box(.465f,0,2.19f,.076f,.268f,.073f,ember);
    for (int side : {-1,1}) {
        const float s = float(side);
        b.box(.463f,.128f*s,2.443f,.087f,.17f,.058f,ember,0,0,-22*s);
        b.box(.389f,.144f*s,2.54f,.154f,.277f,.102f,iron,0,-18,-22*s);
        b.cone(.474f,.127f*s,2.193f,.081f,.082f,.231f,wool,0,-12,4*s);
        b.tube(.031f,.473f*s,2.631f,.298f,.297f,.51f,pine,0,6,66*s);
        b.cone(-.045f,.74f*s,2.87f,.279f,.275f,.581f,wool,0,17,17*s);
        b.box(.292f,.341f*s,1.986f,.225f,.581f,.283f,plum,0,-4,-19*s);
        b.box(.273f,.251f*s,1.719f,.183f,.506f,.073f,ember,0,0,-22*s);
        b.ball(0,.672f*s,2.011f,.659f,.654f,.617f,iron);
        b.cone(-.15f,.912f*s,2.26f,.302f,.307f,.628f,plum,0,16,42*s);
        b.box(-.041f,.811f*s,1.632f,.424f,.382f,.749f,plum,0,-11,13*s);
        b.tube(.076f,.878f*s,1.309f,.519f,.516f,.625f,iron,0,52,0);
        b.tube(.266f,.878f*s,1.16f,.553f,.547f,.096f,ember,0,52,0);
        b.ball(.411f,.851f*s,1.048f,.373f,.461f,.397f,basalt);
        b.cone(.499f,.807f*s,.918f,.205f,.199f,.516f,pine,0,207,-6*s);
        b.box(.019f*s,.315f*s,.905f,.401f,.392f,.735f,basalt,0,17*s,8*s);
        b.box(.03f*s,.383f*s,.423f,.362f,.385f,.616f,iron,0,-18*s,0);
        b.box(.211f+.076f*s,.389f*s,.601f,.198f,.252f,.265f,plum,0,0,45);
        b.box(.11f-.034f*s,.397f*s,.133f,.678f,.414f,.256f,basalt,17*s);
    }
}

inline void settler(Brush& b,bool militia) {
    const unsigned coat = militia ? ocean : clay, accent = militia ? jade : sun;
    constexpr unsigned skin = 0xc77d51;
    for (int side : {-1,1}) {
        const float s = float(side);
        b.box(.026f*s,.118f*s,.553f,.217f,.203f,.657f,ink,0,7*s,4*s);
        b.box(.025f*s,.142f*s,.24f,.233f,.203f,.38f,timber);
        b.box(.067f+.026f*s,.142f*s,.106f,.309f,.217f,.181f,timber,6*s);
        b.box(.025f*s,.142f*s,.361f,.235f,.23f,.053f,oak);
    }
    b.tube(0,0,.799f,.412f,.554f,militia?.324f:.535f,coat);
    b.box(0,0,1.142f,.365f,.463f,.572f,coat);
    b.box(0,0,.973f,.397f,.503f,.124f,timber);
    b.box(.2f,0,.973f,.031f,.136f,.092f,brass);
    b.box(.196f,0,1.211f,.055f,.079f,.546f,timber,0,0,39);
    b.box(.18f,.188f,1.013f,.143f,.155f,.189f,oak);
    b.box(.251f,.188f,1.039f,.017f,.142f,.036f,brass);
    b.tube(.021f,0,1.407f,.411f,.54f,.148f,accent,0,-8,0);
    b.box(.206f,-.158f,1.329f,.095f,.098f,.223f,accent,0,13,-18);
    b.ball(.039f,0,1.607f,.322f,.342f,.388f,skin);
    b.box(.11f,0,1.582f,.174f,.244f,.195f,skin);
    b.box(.199f,0,1.585f,.05f,.052f,.074f,0xad633f);
    b.box(.198f,0,1.527f,.016f,.065f,.012f,timber);
    for (int side : {-1,1}) {
        const float s = float(side);
        b.box(.199f,.065f*s,1.629f,.022f,.031f,.043f,ink);
        b.box(.018f,.29f*s,1.218f,.199f,.176f,.371f,coat,0,7,12*s);
        b.box(.121f,.306f*s,1.12f,.332f,.158f,.159f,militia?ink:oak,-23*s,19,0);
        b.ball(.279f,.215f*s,1.173f,.149f,.142f,.159f,militia?timber:skin);
    }
    b.ball(-.052f,0,1.637f,.259f,.363f,.369f,timber);
    b.tube(.026f,0,1.736f,.556f,.57f,.045f,militia?ink:oak,0,6,0);
    b.tube(0,0,1.789f,.349f,.373f,.154f,militia?ocean:pine,0,6,0);
    b.tube(0,0,1.781f,.371f,.39f,.048f,militia?brass:clay,0,6,0);
    if (militia) {
        b.box(.352f,0,1.259f,.818f,.103f,.13f,iron,0,7,0);
        b.box(.147f,0,1.21f,.42f,.123f,.169f,oak,0,11,0);
        b.tube(.785f,0,1.313f,.067f,.067f,.263f,steel,0,96,0);
        b.box(-.23f,0,1.222f,.175f,.395f,.42f,ink);
    } else {
        b.ball(-.177f,0,1.598f,.172f,.19f,.185f,timber);
        b.cone(-.05f,.211f,1.823f,.067f,.047f,.242f,clay,0,38,23);
        b.box(.324f,0,1.189f,.1f,.401f,.249f,ocean,0,22,0);
        b.box(.371f,0,1.211f,.029f,.332f,.191f,wool,0,22,0);
        b.box(.398f,0,1.214f,.024f,.068f,.069f,clay,0,22,45);
    }
}
} // namespace Woodcut

inline void foe(Brush& b,int kind) {
    if (kind == 0) Woodcut::runner(b);
    else if (kind == 1) Woodcut::drowned(b);
    else Woodcut::horned(b);
}

inline void villager(Brush& b) { Woodcut::settler(b,false); }
inline void defender(Brush& b) { Woodcut::settler(b,true); }

namespace Woodcut {
// Local dimensions are in millimetres, measured from the barrel centre.
// The camera at full aim looks along Y=0, Z=68, just over the front bead.
struct Repeater {
    Brush& art;
    static constexpr unsigned blue=0x203043, black=0x101922, nickel=0x899cb0;
    static constexpr unsigned bright=0xf7d593, bronze=0x9f6233, walnut=0x873f23;
    static constexpr unsigned grain=0xc5743a, dark=0x512a20, cyan=0x66f3df;

    void block(float x,float y,float z,float a,float w,float h,unsigned tint,
               float yaw=0,float pitch=0,float roll=0,bool glow=false) {
        art.box(x*.001f,.160f+y*.001f,-.140f+z*.001f,a*.001f,w*.001f,h*.001f,
                tint,yaw,pitch,roll,glow);
    }
    void oval(float x,float y,float z,float a,float w,float h,unsigned tint,
              float yaw=0,float pitch=0,float roll=0,bool glow=false) {
        art.ball(x*.001f,.160f+y*.001f,-.140f+z*.001f,a*.001f,w*.001f,h*.001f,
                 tint,yaw,pitch,roll,glow);
    }
    void axle(float x,float y,float z,float length,float diameter,unsigned tint,bool glow=false) {
        art.tube(x*.001f,.160f+y*.001f,-.140f+z*.001f,diameter*.001f,diameter*.001f,
                 length*.001f,tint,0,90,0,glow);
    }
    void disk(float x,float y,float z,float length,float diameter,unsigned tint) {
        art.tube(x*.001f,.160f+y*.001f,-.140f+z*.001f,diameter*.001f,diameter*.001f,
                 length*.001f,tint,0,0,90);
    }
    void rivet(float x,float y,float z,float size,float turn) {
        disk(x,y,z,2.1f,size+2,black);
        disk(x,y-1.1f,z,1.4f,size,nickel);
        block(x,y-1.95f,z,size*.78f,.46f,1.1f,black,0,turn);
    }
    void stroke(float x,float z,float endX,float endZ,float y,float width,unsigned tint) {
        const float dx=endX-x,dz=endZ-z;
        block((x+endX)*.5f,y,(z+endZ)*.5f,std::sqrt(dx*dx+dz*dz)+.38f,
              1.2f,width,tint,0,std::atan2(dz,dx)*57.29578f);
    }

    void furniture() {
        // Walnut wrist with a rounded comb, silver tang, and brass wire edging.
        block(158,0,-34,210,46,79,walnut,0,8);
        oval(205,0,-24,162,60,85,walnut,0,12);
        block(223,0,-58,48,43,87,dark,0,23);
        for (int i=0;i<6;++i) {
            const float z=6-i*7.f;
            stroke(159,z-18,203,z-4,-25,2.2f,i%2?dark:grain);
            stroke(203,z-4,260,z,-26,1.75f,i%2?dark:grain);
        }
        block(209,0,13,101,20,6,blue,0,8);
        block(213,0,16,85,4,2,brass,0,8);
        block(249,0,-5,9,57,58,bronze,0,7);
        block(253,0,-5,3,58,59,bright,0,7);
        block(259,0,-5,8,59,60,blue,0,7);
    }
    void lever() {
        // Open finger loop with polished inner lip and a curved trigger.
        disk(359,-3,-34,42,23,blue);
        block(368,0,-45,47,13,10,blue,0,-40);
        block(379,0,-70,33,13,10,blue,0,65);
        block(357,0,-84,34,13,10,blue,0,3);
        block(298,0,-77,92,13,9,blue,0,-10);
        block(252,0,-64,23,13,10,blue,0,-60);
        stroke(259,-68,344,-83,-7,2,brass);
        stroke(344,-83,369,-82,-7,2,brass);
        stroke(369,-82,382,-59,-7,2,brass);
        block(321,0,-49,22,8,6,brass,0,65);
        block(321,0,-65,15,8,5,brass,0,-36);

    }
    void foreEnd() {
        // The fore-end cups the magazine tube. Long streaks taper at the ends.
        block(542,0,-24,216,44,36,walnut);
        axle(540,0,-26,208,47,walnut);
        block(542,-21,-17,207,7,12,grain,0,0,21);
        block(542,21,-17,207,7,12,grain,0,0,-21);
        for (int i=0;i<6;++i) {
            const float z=-13.f-4.13f*i;
            const unsigned stain=i%2 ? dark:grain;
            stroke(459,z+2,522,z-1,-24,1.34f,stain);
            stroke(522,z-1,579,z+1,-24,1.3f,stain);
            stroke(579,z+1,640-i*3.f,z-2,-24,1.06f,stain);
        }
        for (int i=0;i<8;++i)
            block(559+i*8.f,-24,-25,2.4f,1.77f,18,dark,0,-32);
        for (int side : {-1,1}) {
            const float x=542+side*98.f;
            block(x,0,-22,14,51,44,blue);
            block(x+side*4.f,0,-22,2.5f,52,45,brass);
            rivet(x,-25.5f,-22,6,29.f*side);
        }
    }

    void barrel() {
        // Blued steel with a narrow light-catching upper flat, two brass
        // ferrules and the slimmer parallel magazine below the muzzle.
        axle(618,0,0,401,29,blue);
        block(613,0,13,362,12,3.3f,nickel);
        block(613,-10.4f,9.4f,361,6,2,steel,0,0,-45);
        block(624,-14,0,359,1.5f,5,black);
        axle(526,0,0,202,32,steel);
        axle(716,0,-27,162,21,blue);
        axle(789,0,-27,18,24,black);
        axle(794,0,-27,3,25,brass);
        for (int i=0;i<3;++i) {
            const float x=445+i*99.f;
            axle(x,0,0,15,37,blue);
            axle(x-6,0,0,2,38,brass);
            axle(x+6,0,0,2,38,bronze);
        }
        block(745,0,-12,16,32,49,blue);
        block(745,-16,-12,16,2,24,bronze);
        rivet(745,-17,-15,7,-36);
        axle(745,0,0,17,35,blue);
        axle(745,0,-26,18,26,blue);
        axle(804,0,0,32,34,black);
        axle(794,0,0,4,35,brass);
        axle(805,0,0,12,35,steel);
        for (int i=0;i<4;++i) axle(801+3.f*i,0,0,1.15f,36,blue);
        axle(817,0,0,6,36,blue);
    }

    void receiver() {
        // Chamfered receiver between the tang and the fore-end.
        block(348,0,-8,181,59,56,blue);
        block(348,0,19,177,46,13,blue);
        block(348,0,-31,178,47,17,black);
        for (int side : {-1,1}) {
            const float s=float(side);
            block(348,25*s,19,179,13,10,steel,0,0,43*s);
            block(348,26*s,-32,179,10,10,steel,0,0,-45*s);
            block(350,22*s,25,174,3,2.4f,nickel);
            block(350,19*s,26,174,2,1.7f,brass);
            block(349,14*s,26,177,4,1.4f,black);
            for (int i=0;i<5;++i) {
                block(387+i*8.f,15*s,27,2.81f,9,2.1f,nickel,22*s);
            }
        }
        block(347,-30,-7,161,3,40,bronze);
        block(347,-32,-7,157,2,36,brass);
        block(347,-33,-7,151,1.6f,31,blue);
        block(348,-34,-7,127,1.2f,27,ocean);
        block(348,-34.7f,5,126,.7f,1.2f,bright);
        block(348,-34.7f,-19,126,.7f,1.2f,bronze);
        for (int side : {-1,1}) {
            const float s=float(side);
            rivet(347+s*69,-34,-7,7,36*s);
            // Hand-chased brass volutes flow out from the compass rose.
            float x=346+s*17, z=-6;
            for (int i=0;i<=18;++i) {
                const float t=i*.516f;
                const float radius=10.5f-.46f*i;
                const float endX=346+s*(40-std::cos(t)*radius*1.71f);
                const float endZ=-7+std::sin(t)*radius;
                stroke(x,z,endX,endZ,-35.42f,1.46f,bright);
                x=endX;
                z=endZ;
            }
            oval(346+s*26,-35.63f,-14,13,1.9f,4,brass,0,-16*s);
            oval(346+s*53,-35.63f,1,11,1.9f,3.3f,brass,0,19*s);
        }
        disk(346,-35,-7,5,43,black);
        disk(346,-38,-7,3,39,brass);
        disk(346,-40,-7,2.3f,34,bronze);
        disk(346,-41.4f,-7,1.9f,31,ocean);
        for (int i=0;i<8;++i) {
            const float a=i*.78539816f;
            block(346+std::cos(a)*10,-42.8f,-7+std::sin(a)*10,
                  i%2?5.f:10.f,1.47f,1.9f,bright,0,i*45.f);
        }
        block(346,-43,-7,12,3,12,brass,0,45);
        block(346,-45,-7,8,2,8,cyan,0,45,0,true);
        rivet(414,-31,-31,5,-42);
        rivet(290,-31,-31,5,38);

        // Breech, extractor and stepped rear bolt cap, prominently visible
        // while sighting. The dial repeats the village lantern's diamond.
        axle(398,0,18,64,32,blue);
        block(393,0,34,73,10,2.3f,steel);
        block(394,0,35.3f,56,2,.9f,brass);
        for (int i=0;i<5;++i) axle(365+i*4.f,0,19,1.9f,32,nickel);
    }
    void bolt() {
        axle(307,0,19,161,28,steel);
        axle(285,0,19,54,30,blue);
        axle(332,0,19,36,30,black);
        block(286,0,34.3f,44,8,2,brass);
        block(287,0,35.4f,30,2,1,black);
        axle(252,0,19,14,31,bronze);
        axle(246,0,19,3,32,bright);
        axle(237,0,19,15,33,blue);
        axle(230,0,19,5,34,nickel);
        axle(227,0,19,3,31,black);
        axle(225,0,19,2,26,brass);
        axle(223,0,19,2.5f,22,ocean);
        for (int i=0;i<12;++i) {
            const float t=i*.52359878f;
            block(225,13.86f*std::cos(t),19+13.86f*std::sin(t),
                  2,i%3?1.28f:2.57f,1.25f,bright,0,0,-30.f*i);
        }
        for (int i=0;i<4;++i) {
            const float t=i*1.57079633f;
            block(221.7f,7.5f*std::cos(t),19+7.5f*std::sin(t),
                  1.12f,4.21f,1.09f,brass,0,0,-90.f*i);
        }
        block(221.5f,0,19,2,8,8,bright,0,0,45);
        block(220,0,19,1.46f,5,5,cyan,0,0,45,true);
    }

    void sights() {
        // Shallow dovetail, two small enamel dots and an open centre notch.
        block(342,0,34,41,29,7,black);
        block(337,0,38,24,35,5,steel);
        block(331,0,43,12,34,8,blue);
        block(324.7f,0,45,1.6f,29,1.2f,nickel);
        for (int side : {-1,1}) {
            const float s=float(side);
            block(331,12*s,49,11,8.4f,13,blue);
            axle(331,12*s,55,11,8.4f,blue);
            axle(325.1f,12*s,53.5f,1.27f,5.4f,bronze);
            axle(324.3f,12*s,53.5f,.98f,3.22f,bright,true);
            disk(336,18*s,41,4,8,black);
            disk(336,20*s,41,1.44f,5,brass);
            block(354,11*s,36,29,3.3f,5.4f,blue,0,-12);
        }
        axle(768,0,0,22,35,blue);
        block(768,0,18,38,13,11,blue);
        block(766,0,27,24,8,17,blue);
        block(769,0,43,14,4.5f,38,black);
        block(761.8f,0,51,1.5f,1.75f,15,brass);
        axle(768,0,61.6f,14,6.2f,black);
        axle(760.7f,0,61.6f,1.65f,4.1f,0xffdb70,true);
    }

    void sleeve() {
        // Rolled sleeve and cuff pivot independently from the fingers.
        oval(333,-126,-161,360,101,117,ocean,32,33);
        oval(402,-84,-114,136,100,104,ocean,32,33);
        for (int i=0;i<4;++i) {
            const float q=i*9.f;
            art.tube((410+q)*.001f,(81+.55f*q)*.001f,(-254+.56f*q)*.001f,
                     .113f,.113f,.017f,i==0?jade:dark,33,119);
        }
    }
    void gloves() {
        oval(475,-35,-73,124,95,93,dark,25,22);
        oval(511,-17,-62,101,81,67,oak,0,7);
        block(480,-55,-53,65,22,53,walnut,18,20,14);
        block(473,-62,-50,65,6,12,bronze,18,20,14);
        oval(460,-50,-34,63,36,41,dark,0,35);
        oval(486,-44,-19,69,32,33,walnut,0,17);
        oval(501,-44,-16,39,34,30,oak,0,18);
        for (int i=0;i<6;++i) {
            block(457+i*7.f,-62+i*.8f,-40+i*4.f,4.2f,1.8f,1.8f,bright,0,26);
            block(462+i*7.f,-41,-7+i*1.5f,2.3f,21,2,bronze,0,17,8);
        }
        disk(455,-75,-67,4,14,bronze);
        disk(455,-78,-67,3,9,brass);
        for (int i=0;i<4;++i) {
            const float x=487+i*17.f;
            oval(x,20,-42,23,36,55,walnut,0,6,18);
            oval(x,22,-33,22,33,27,oak,0,6,18);
            block(x,32,-45,17,5,4,dark,0,7);
        }
    }
    void triggerHand() {
        oval(175,70,-148,213,99,93,ocean,-31,32);
        oval(222,17,-94,111,117,109,dark);
    }
    void pack() {
        block(491,-8,-43,44,25,61,blue);
        block(486,-20,-45,39,4,54,bronze);
        block(491,-8,-72,46,27,6,black);
        for (int i=0; i<4; ++i) {
            axle(498,-10,-21-i*11.f,51,10,brass);
            axle(520,-10,-21-i*11.f,13,9,bronze);
            oval(528,-10,-21-i*11.f,13,8,8,bright);
        }
    }
};
} // namespace Woodcut

inline void rifle(Brush& b) {
    Woodcut::Repeater gun{b};
    gun.furniture();
    gun.foreEnd();
    gun.lever();
    gun.bolt();
    gun.triggerHand();
    gun.barrel();
    gun.receiver();
    gun.sights();
    gun.sleeve();
    gun.gloves();
}

inline void beacon(Brush& b) { MercySignal::housing(b); }

inline void gate(Brush& b,int stage) {
    using namespace Woodcut;
    b.box(0,0,.055f,.79f,4.59f,.061f,slate);
    for (int i=0;i<4;++i) {
        const float y = i*1.39f-2.085f;
        b.box(0,y,.127f,.55f,.31f,.102f,steel);
        if (stage==0) {
            b.box(0,y,.178f,.317f,.154f,.018f,brass);
            continue;
        }
        b.box(.093f,y,.438f,.262f,.204f,.741f,timber);
        b.box(.093f,y,.744f,.281f,.228f,.084f,iron);
        b.box(-.203f,y,.354f,.156f,.132f,.804f,oak,0,-34);
        b.box(-.161f,y,.558f,.026f,.139f,.132f,steel);
    }
    if (stage==0) return;
    for (int i=0;i<3;++i)
        b.box(-.072f,0,.23f+i*.218f,.164f,4.54f,.194f,i==1?pine:oak);
    b.box(-.118f,0,.763f,.208f,4.576f,.073f,stage==1?timber:iron);
    if (stage<2) return;
    for (int i=0;i<7;++i) {
        const float y = i*.666f-1.998f;
        b.tube(.19f,y,.609f,.137f,.137f,.602f,iron,0,-38);
        b.cone(.437f,y,.92f,.185f,.185f,.423f,steel,0,-38);
        b.tube(.327f,y,.784f,.158f,.158f,.056f,brass,0,-38);
    }
}

inline void plot(Brush& b,bool ripe) {
    using namespace Woodcut;
    b.box(0,0,.123f,1.93f,1.94f,.175f,timber);
    for (int side : {-1,1}) {
        b.box(.94f*side,0,.152f,.11f,1.99f,.254f,oak);
        b.box(0,.94f*side,.152f,1.747f,.11f,.254f,pine);
    }
    for (int i=0;i<3;++i) {
        const float x = .551f*(i-1);
        b.ball(x,0,.193f,.463f,1.732f,.175f,0x71432d);
        for (int j=0;j<4;++j) {
            const float y = (j-1.5f)*.414f;
            if (ripe) {
                const float h=.75f+.093f*((i+j)%3);
                b.tube(x,y,h*.5f+.126f,.058f,.057f,h-.25f,0x88a038);
                b.ball(x+.045f,y,h+.151f,.145f,.157f,.441f,
                       (j+i)%2==0?sun:0xff962a,0,-17);
            }
            b.ball(x-.086f,y-.055f,ripe?.481f:.309f,ripe?.532f:.327f,.186f,.094f,
                   i==1?0x88a038:0x528343,29,-32,0);
        }
    }
}

namespace Woodcut {
inline void market(Brush& b) {
    // Striped oilcloth stall on the far side of the fence, behind the guide.
    for (int side : {-1,1}) {
        b.box(3+2.135f*side,-11.864f,1.307f,.159f,.167f,2.643f,timber);
        b.box(3+2.135f*side,-13.726f,1.543f,.159f,.167f,3.128f,timber);
    }
    b.box(3,-12.168f,.636f,4.45f,.863f,1.181f,oak);
    b.box(3,-12.168f,1.247f,4.509f,1.005f,.115f,pine);
    for (int i=0;i<9;++i) {
        const float x = .92f+i*.52f;
        const unsigned cloth = ((i % 2) ?  wool : clay);
        b.box(x,-12.915f,2.894f,.52f,2.69f,.087f,cloth,0,0,14);
        b.box(x,-11.627f,2.457f,.52f,.065f,.28f,cloth);
        b.ball(x,-12.243f,1.439f,.45f,.559f,.39f,(i % 3) ? 0xe87924:0x88a038);
    }
    for (int i=0;i<2;++i) {
        const float x = 6.238f+.962f*i;
        b.tube(x,-12.17f,.636f,.786f,.786f,1.272f,oak);
        b.tube(x,-12.17f,1.067f,.835f,.835f,.1f,steel);
        b.tube(x,-12.17f,.201f,.835f,.835f,.1f,steel);
    }
}

// A fixed seed keeps the scenery identical for all players without sharing
// the match's random sequence or generating random data on the network.
struct Scatter {
    unsigned state = 102735u;
    float span(float low, float high) {
        state = state * 1664525u + 1013904223u;
        return low + float(state >> 8) * (1.f/16777216.f) * (high-low);
    }
};

inline void terrain(Brush& b, Scatter& r, unsigned Seed=0) {
    constexpr unsigned grass=0x607444, hay=0x858b4d, moss=0x5a6a3e;
    constexpr unsigned earth=0x85634e, dust=0xa67d5b, pebble=0xb28f72;
    b.box(0,0,-.55f,252,252,1.1f,grass);
    // Flattened, slightly overlapping trails at three distinct heights.
    b.tube(1.54f,0,-.025f,14.4f,18.7f,.068f,earth);
    b.tube(1.34f,0,-.021f,14.04f,18.2f,.064f,dust);
    b.tube(0,0,0,6.47f,6.47f,.042f,stone);
    for (int i=0;i<22;++i) {
        const float a=i*.28559933f;
        b.box(std::cos(a)*2.997f,std::sin(a)*2.997f,.028f,
              .465f,.781f,.044f,(i % 3) ? slate:stone,i*(360.f/22.f));
        b.box(std::cos(a)*2.29f,std::sin(a)*2.29f,.024f,
              .739f,.598f,.025f,(i % 3) ? 0x897870:0x9a8573,i*(360.f/22.f));
    }
    // The original wave map uses flattened ellipsoids for ground tint.
    // In a planted world their glancing normals produce black, oval pits
    // in the cart tracks. The new surface already paints these gradients.
    // Consume the same scatter stream so small pebbles stay where they are.
    auto OldTint=[&](float x,float y,float z,float w,float d,float h,unsigned color,float yaw)
    {
        if(!Seed) b.ball(x,y,z,w,d,h,color,yaw);
    };
    for (int lane=-1;lane<2;++lane) {
        const float y = 6.f*lane;
        // Seeded villages use a single triangulated surface for dirt,
        // shoulders and both ruts so the stonework follows the same bend.
        if (!Seed) {
            b.box(25.3f,y,-.044f,43,3.84f,.111f,earth);
            b.box(24.7f,y,-.045f,43,3.49f,.122f,dust);
        }
        if (lane!=0) b.box(5.735f,y*.742f,-.04f,8,2.41f,.116f,dust,lane*38.f);
        for (int side : {-1,1}) {
            // Faded wheel ruts and irregular soft edges.
            if (!Seed) b.box(24.6f,y+side*.877f,-.026f,41,.147f,.09f,0x976e50);
            for (int i=0;i<10;++i) {
                const float x = 8.f+3.56f*i+r.span(-1.f,1.f);
                OldTint(x,y+side*r.span(1.48f,1.87f),.008f,
                       r.span(1.54f,4.22f),r.span(.46f,1.f),.031f,(i % 3) ? earth:dust,
                       r.span(-8,8));
            }
        }
        for (int i=0;i<39;++i) {
            b.ball(r.span(3.67f,38),y+r.span(-1.73f,1.73f),.019f,
                   r.span(.147f,.61f),r.span(.112f,.31f),r.span(.015f,.048f),
                   (i % 4) ? pebble:earth,r.span(-34,34));
            auto& peb=b.pieces.back();
            peb.y=WagonRoad::course(Seed,peb.x,lane).at(peb.y-y);
        }
    }
    for (int i=0;i<25;++i) {
        b.ball(r.span(-3,6),r.span(-7,7),.016f,.416f,.249f,.051f,
               (i % 3) ? pebble:earth,r.span(-90,90));
    }
    for (int j : {-2,-1,1,2}) {
        const float y = float(j<0?-1:1)*(std::abs(j)==1?3.f:9.57f);
        for (int i=0;i<17;++i) {
            const float x=r.span(std::abs(j)==1?9.f:-5.f,34.f), yy=y+r.span(-.627f,.627f);
            OldTint(x,yy,.002f,r.span(.8f,2.9f),r.span(.46f,1.27f),.034f,
                   (i % 2) ? moss:hay,r.span(-12,12));
            b.cone(x,yy,.088f,.11f,.093f,.206f,hay,0,23,0);
            b.cone(x+.068f,yy,.081f,.128f,.115f,.177f,moss,0,-39,0);
            if (i%3==0) b.ball(x+.196f,yy,.134f,.084f,.085f,.071f,sun);
        }
    }
}

inline void boundary(Brush& b) {
    for (int side : {-1,1}) {
        const float s=float(side);
        for (int i=0;i<=13;++i) {
            const float x=-6.5f+i*2.93f;
            b.box(x,s*11.47f,.691f,.205f,.219f,1.382f,timber);
            b.box(x,s*11.47f,1.343f,.231f,.253f,.119f,pine);
            if (i<13) {
                b.box(x+1.46f,s*11.47f,.463f,2.915f,.135f,.174f,oak);
                b.box(x+1.46f,s*11.47f,1.066f,2.915f,.135f,.174f,oak);
            }
        }
        for (int i=0;i<3;++i) {
            const float x=i*12.f;
            b.tube(x,s*12.154f,1.751f,.205f,.205f,3.502f,timber);
            b.tube(x,s*12.154f,.537f,.381f,.381f,1.072f,stone);
            b.cone(x,s*12.154f,3.688f,.426f,.426f,.386f,brass);
            b.box(x,s*11.833f,3.236f,.132f,1.323f,.147f,oak);
            b.box(x,s*11.6f,3.063f,.057f,.057f,.277f,iron);
            b.tube(x,s*11.6f,2.601f,.38f,.38f,.538f,sun,0,0,0,true);
            b.cone(x,s*11.6f,2.969f,.586f,.586f,.257f,ink);
            b.tube(x,s*11.6f,2.329f,.432f,.432f,.102f,ink);
            b.tube(x,s*11.6f,2.517f,.392f,.392f,.047f,iron);
        }
        for (int i=0;i<2;++i) {
            const float y=s*(3+i*6.f);
            b.box(31.697f,y,.778f,1.205f,1.209f,1.554f,stone);
            b.box(31.697f,y,1.504f,1.317f,1.326f,.241f,slate);
            b.box(31.697f,y,2.934f,.654f,.667f,3.476f,timber);
            b.box(31.697f,y,4.487f,.783f,.795f,.272f,pine);
            b.box(31.697f,y,4.701f,1.066f,1.062f,.147f,ink);
            b.cone(31.697f,y,5.244f,1.519f,1.519f,.989f,ocean);
            b.box(31.69f,y,3.728f,1.301f,.172f,.181f,oak);
            b.box(31.261f,y,3.25f,.363f,.387f,.628f,0xff783e,0,0,0,true);
            b.box(31.261f,y,3.578f,.451f,.452f,.114f,iron);
            b.box(31.261f,y,2.934f,.451f,.452f,.114f,iron);
            b.box(31.375f,y,2.006f,.06f,.578f,.75f,clay);
            b.box(31.333f,y,2.066f,.054f,.252f,.252f,wool,0,0,45);
        }
        b.box(31.697f,10.517f*s,.581f,.78f,2.247f,1.161f,stone);
        // Town colours strung over the yard in a shallow catenary.
        b.tube(8,s*11.628f,3.51f,.214f,.214f,7.02f,timber);
        b.ball(8,s*11.628f,7.093f,.297f,.297f,.297f,brass);
        for (int i=0;i<10;++i) {
            const float u = (i+.5f)*.1f;
            const float y = s*11.628f*u, z = 4.876f+2.05f*u*u;
            b.box(8,y,z,.049f,1.261f,.05f,timber,0,0,-s*u*19.4f);
            b.cone(8,y,z-.434f,.073f,.814f,.921f,
                   i%3==0?clay:(i%3==1?jade:sun),0,180,-s*u*19.4f);
        }
    }
    for (int i=0;i<9;++i) {
        const float y=-11.44f+i*2.86f;
        b.box(-6.5f,y,.704f,.226f,.218f,1.408f,timber);
        if (i==8) continue;
        b.box(-6.5f,y+1.426f,.423f,.156f,2.848f,.152f,oak);
        b.box(-6.5f,y+1.426f,.986f,.156f,2.848f,.152f,oak);
    }
}

inline void breach(Brush& b,Scatter& r) {
    // Interrupted arch of displaced stone behind the three spawn lanes.
    constexpr unsigned voidRock=0x352941, patina=0x765573, cold=0x7eede3;
    for (int i=-9;i<=9;++i) {
        const float angle = 11.25f*i, a = angle*.01745329252f;
        const float s = std::sin(a), c = std::cos(a);
        const float shift = r.span(-.49f,.49f);
        const float radius = 8.f+r.span(-.15f,.21f);
        const float y=radius*s, z=.922f+radius*c;
        b.box(45.39f+shift,y,z,1.182f,1.414f,1.216f,voidRock,0,0,angle);
        b.box(44.694f+shift,y,z,.235f,.979f,.863f,patina,0,0,angle);
        b.box(44.547f+shift,y,z,.078f,.298f,.298f,cold,0,0,angle+45,true);
        b.box(45.383f+shift,y-.636f*s,z-.636f*c,1.026f,1.36f,.084f,jade,0,0,angle,true);
    }
    b.box(44.17f,0,9.338f,1.417f,2.097f,2.097f,voidRock,0,0,45);
    b.box(43.424f,0,9.338f,.141f,1.356f,1.356f,jade,0,0,45,true);
    b.box(43.308f,0,9.338f,.195f,1.016f,1.016f,voidRock,0,0,45);
    b.ball(43.126f,0,9.338f,.434f,.407f,.818f,cold,0,0,0,true);
    b.cone(44.131f,0,7.586f,.743f,.743f,2.816f,patina,0,180);
    for (int side : {-1,1}) {
        for (int i=0;i<8;++i) {
            const float x = r.span(38,48), y=side*r.span(9.743f,13.611f);
            const float h=r.span(1.77f,7.64f);
            b.cone(x,y,h*.405f,2.27f,2.139f,h,(i % 2) ? voidRock:patina,0,11,14*float(side));
            b.box(x,y,h+1.4f,.579f,.592f,.726f,(i % 3) ? patina:jade,31,38,45);
        }
    }
}
} // namespace Woodcut

inline void landscape(Brush& b) {
    using namespace Woodcut;
    Scatter r;
    terrain(b,r);
    Homestead::cottage(b,-10.802f,-5.046f,9,clay,1.029f);
    Homestead::cottage(b,-11.273f,4.716f,-5,ocean,1.176f);
    Homestead::cottage(b,1.734f,-17.266f,84,clay,1.062f);
    Homestead::cottage(b,12.046f,-16.443f,94,ocean,1.16f);
    Homestead::cottage(b,22.337f,-16.627f,99,clay,1.061f);
    Homestead::cottage(b,2.628f,16.425f,-83,ocean,1.116f);
    Homestead::cottage(b,12.063f,16.744f,-101,clay,1.219f);
    Homestead::cottage(b,22.86f,16.614f,-100,ocean,1.114f);
    Homestead::belfry(b,19.248f,-21.181f);
    market(b);
    boundary(b);
    breach(b,r);
}

} // namespace Watch
