#pragma once

#include "ArsenalWorkshop.h"

namespace Watch::ArsenalArt::Workshop
{
inline void pistolMagazine(Brush& B,const FSockets& S,const FFinish& F)
{
    Pen G{B};
    const auto First=B.pieces.size();
    G.block(0,0,56,43,27,126,Steel);
    G.block(0,-14,53,32,3,93,Scale);
    G.block(0,0,0,58,41,17,Ink);
    G.block(0,0,-8,60,42,5,F.enamel);
    G.block(0,-21,-1,24,4,6,F.trim);
    for (int I=0; I<4; ++I)
    {
        G.disk(0,-16,26+19.f*I,2,9,Ink);
        G.disk(0,-17,26+19.f*I,2,5,Band);
    }
    G.axle(0,0,119,36,13,Band);
    G.oval(18,0,119,16,12,12,Tarnish);
    place(B,First,FTransform(S.primaryFrame,S.packGrip));
}

inline void bellman(Pen& G,Pen& Slide,const FFinish& F,float End,int Barrel)
{
    // A matte sea-green signal pistol. The keeper's bell is painted on
    // the scarred slide, with a chipped line of ivory around the shoulder.
    bevel(Slide,449,0,12,167,51,44,8,F.enamel,Scale);
    Slide.block(450,0,34,155,26,5,Steel);
    Slide.block(469,0,37,89,9,2,Ink);
    Slide.block(490,0,38,38,4,1.5f,Webbing);
    Slide.block(443,-26,14,141,4,24,Steel);
    for (int I=0; I<5; ++I)
        Slide.block(383+I*8.f,-29,14,4,4,21,Scale,0,17);
    Slide.block(465,-28,14,63,5,22,F.enamel);
    Slide.stroke(443,21,457,21,-31,2.8f,Canvas);
    Slide.stroke(445,21,441,9,-31,2.8f,Canvas);
    Slide.stroke(455,21,459,9,-31,2.8f,Canvas);
    Slide.stroke(439,9,461,9,-31,2.8f,Canvas);
    Slide.disk(450,-32,6,3,4,Band);
    Slide.block(481,-31,14,23,2,4,Canvas,0,9);
    Slide.block(489,-32,15,5,2,3,F.enamel);
    Slide.block(368,0,11,9,32,29,Ink);
    Slide.block(363,0,11,4,21,21,Band,0,0,45);
    Slide.block(360,0,11,4,14,14,F.enamel,0,0,45);
    Slide.axle(356,0,11,5,6,Scale);
    Slide.block(365,0,25,7,25,6,Scale);
    Slide.block(361,-5,27,4,11,3,Pewter);
    Slide.block(361,9,26,4,5,4,Tarnish);
    scuff(Slide,422,-28,24,22,-2);
    scuff(Slide,473,-28,4,18,1);
    for (float S : {-1.f,1.f})
        Slide.block(402,17*S,31,62,4,4,F.trim,0,0,17*S);
    G.axle((End+478)*.5f,0,0,End-478,28,Ink);
    G.axle(517,0,0,48,35,Scale);
    G.axle(536,0,0,12,37,F.enamel);
    G.axle(End-13,0,0,26,39,Steel);
    G.axle(End-20,0,0,4,40,F.trim);
    G.axle(End-3,0,0,6,41,Ink);
    if (Barrel==1)
    {
        G.axle(625,0,0,133,34,Steel);
        for (int I=0; I<3; ++I) G.axle(579+12.f*I,0,0,6,36,F.enamel);
    }
    else if (Barrel==0) G.axle(568,0,0,39,32,F.enamel);
    G.block(End-30,0,15,28,14,11,Steel);
}

inline void hearthbrand(Pen& G,Pen& Slide,const FFinish& F,float End,int Barrel)
{
    // Old stove enamel, a pilot burner and an offset copper return pipe.
    bevel(Slide,436,0,12,149,59,48,7,F.shade,Tarnish);
    Slide.axle(377,0,13,34,42,Scale);
    Slide.axle(361,0,13,9,36,Ink);
    Slide.axle(356,0,13,5,21,Tarnish);
    Slide.axle(352,0,13,4,9,F.light,true);
    for (float Side : {-1.f,1.f})
    {
        Slide.block(365,15*Side,21,16,7,14,Steel,0,0,24*Side);
        Slide.axle(356,14*Side,21,5,5,Scale);
        Slide.block(354,14*Side,21,2,4,1.5f,Ink,0,0,39*Side);
    }
    scuff(Slide,413,-34,22,36,-2);
    scuff(Slide,472,-34,2,22,1);
    Slide.block(437,0,36,126,38,5,F.enamel);
    Slide.block(456,0,39,69,11,4,Ink);
    Slide.block(456,0,41,52,4,2,F.light,0,0,0,true);
    Slide.block(440,-31,12,128,6,26,F.enamel);
    Slide.block(459,-35,12,68,5,19,Ink);
    for (int I=0; I<4; ++I)
        Slide.block(439+14.f*I,-38,12,6,3,15,I==3?F.trim:F.light,0,-25,0,I<3);
    for (float X : {384.f,415.f}) screw(Slide,X,-34,12,7,16);
    G.axle((End+493)*.5f,0,0,End-493,43,Ink);
    G.axle(528,0,0,49,56,Scale);
    G.axle(533,0,0,29,59,F.enamel);
    G.axle(553,0,0,9,61,Band);
    G.axle(End-21,0,0,42,54,F.shade);
    G.axle(End-8,0,0,16,58,Band);
    G.axle(End-11,0,0,5,59,Ink);
    if (Barrel!=2)
    {
        const int Fins=Barrel==1?7:3;
        for (int I=0; I<Fins; ++I)
            G.axle(569+I*15.f,0,0,9,52,I%2 ? Band : F.enamel);
    }
    G.axle(506,0,-32,69,21,Tarnish);
    G.axle(515,0,-32,37,23,F.light,true);
    G.axle(516,0,-32,6,26,Steel);
    G.axle(535,0,-32,8,27,F.trim);
    seam(G,420,-30,-17,444,-39,-28,7,Band);
    seam(G,444,-39,-28,507,-33,-23,7,Band);
    seam(G,507,-33,-23,528,-18,-7,7,Band);
    G.block(End-33,0,26,29,18,11,Steel);
}

inline void icehouse(Pen& G,Pen& Cylinder,Pen& Shell,const FFinish& F,float End,int Barrel)
{
    // Open frame with an icehouse compressor drum. The visible six cold
    // cores are one group so a fresh set can travel with the glove.
    G.axle(399,0,-10,63,72,F.shade);
    G.axle(383,0,-10,7,74,Scale);
    G.axle(423,0,-10,12,75,F.enamel);
    G.axle(376,0,-10,9,72,Steel);
    G.axle(372,0,-10,5,60,Ink);
    G.axle(369,0,-10,4,46,F.shade);
    for (float Side : {-1.f,1.f})
    {
        stake(G,368,17*Side,-8,5,31*Side);
        G.block(382,18*Side,22,29,12,9,Scale,0,0,27*Side);
        G.block(380,19*Side,26,19,8,4,Steel,0,0,27*Side);
    }
    G.block(397,0,22,57,49,19,F.shade);
    G.block(466,0,30,198,35,11,Steel);
    G.block(460,0,36,139,22,5,Pewter);
    G.block(480,0,38,68,6,3,F.enamel);
    G.block(471,0,-53,144,29,14,F.shade);
    G.block(533,0,-13,33,42,78,F.enamel);
    G.block(537,-25,-22,28,13,28,Scale,0,45);
    screw(G,537,-32,-22,12,44);
    G.disk(398,-34,-8,9,38,Ink);
    G.disk(398,-40,-8,6,29,F.trim);
    G.disk(398,-44,-8,5,21,F.enamel);
    G.block(398,-48,-8,9,4,9,F.light,0,45,0,true);
    Cylinder.axle(474,0,-12,79,65,F.enamel);
    Cylinder.axle(442,0,-12,15,71,Pewter);
    Cylinder.axle(505,0,-12,12,70,Steel);
    Cylinder.axle(436,0,-12,6,63,Ink);
    Cylinder.axle(431,0,-12,8,19,F.trim);
    for (int I=0; I<6; ++I)
    {
        const float Angle=I*1.04719755f;
        const float Y=std::cos(Angle), Z=std::sin(Angle);
        Cylinder.axle(474,27*Y,-12+27*Z,51,18,F.shade);
        Cylinder.axle(474,34*Y,-12+34*Z,31,6,F.light,true);
        Cylinder.axle(451,34*Y,-12+34*Z,9,7,Steel);
        Cylinder.axle(433,21*Y,-12+21*Z,5,18,Ink);
        cartridge(Shell,F,451,21*Y,-12+21*Z,43,13);
    }
    G.axle((End+523)*.5f,0,0,End-523,35,F.shade);
    G.block((End+530)*.5f,0,13,End-530,29,24,F.enamel);
    G.block((End+530)*.5f,0,25,End-530,18,5,Pewter);
    G.axle(573,0,-23,74,24,Steel);
    G.axle(573,0,-23,43,26,F.trim);
    G.axle(573,0,-23,33,27,F.enamel);
    G.axle(End-17,0,0,34,49,Ink);
    G.axle(End-22,0,0,9,51,F.trim);
    if (Barrel==1)
        for (int I=0; I<4; ++I) G.axle(633+I*17.f,0,0,7,46,F.enamel);
}

inline void pistol(Brush* Parts,const FSockets& S,int Id,int Barrel,int Optic)
{
    Pen G{Parts[Fixed]}, Slide{Parts[Bolt]}, Mag{Parts[Pack]};
    const FFinish F=finish(Id);
    const float End=float(10*S.muzzle.X);
    grip(Parts[Fixed],Parts[Loop],S,true);
    G.block(403,0,-25,87,46,35,F.shade);
    G.block(395,0,-19,94,49,8,Scale);
    G.block(443,0,-49,12,11,28,Steel,0,26);
    G.block(396,-25,-20,63,4,4,Ink);
    G.block(387,-27,-19,22,2,3,Scale);
    G.block(378,-28,-19,9,2,1.9f,Pewter);
    G.block(444,0,-60,15,11,6,Pewter,0,-21);
    screw(G,397,-25,-30,7,-38);
    if (Id==5)
    {
        icehouse(G,Slide,Mag,F,End,Barrel);
        sight(G,F,Optic,399,End-36,36,26);
        return;
    }
    pistolMagazine(Parts[Pack],S,F);
    G.block(467,0,-20,136,45,23,Steel);
    G.block(471,-24,-19,112,4,9,F.enamel);
    G.block(471,0,-29,73,37,12,F.shade);
    G.disk(418,-27,-24,11,19,Ink);
    G.disk(418,-33,-24,4,11,F.trim);
    if (Id==3) bellman(G,Slide,F,End,Barrel);
    else hearthbrand(G,Slide,F,End,Barrel);
    // Rounded side tab under the supporting fingers. It travels with the
    // slide, keeping the glove clear of the sights and the receiver.
    Slide.disk(403,-34,12,19,13,Scale);
    Slide.block(403,-43,12,36,10,14,F.shade,0,5);
    Slide.block(403,-47,13,32,4,6,Steel,0,5);
    screw(Slide,402,-50,13,7,-22);
    // Worn serrations at the heel of the slide catch oblique light
    // when the support hand closes on it during a reload.
    for (float Side : {-1.f,1.f})
    {
        const float Y=(Id==3 ? 22.f : 26.f)*Side;
        for (int I=0; I<4; ++I)
            Slide.block(378+8.f*I,Y,27,3,5,9,Scale,0,-21,34*Side);
        Slide.block(393,9*Side,35,44,2,1.9f,F.trim);
    }
    Pen Hammer{Parts[Loop]};
    Hammer.axle(329,0,25,4,6,Steel);
    Hammer.axle(327,0,25,2,3,F.trim);
    for (int I=0; I<3; ++I)
        Hammer.block(332+I*4.f,0,28.4f,2,17,2,Ink,0,-14);
    sight(Slide,F,Optic,390,End-28,Id==3?35.f:37.f,Id==3?19.f:29.f,&G);
}

inline void stickMag(Pen& G,const FFinish& F,bool Iced)
{
    G.block(403,0,-109,55,35,145,Steel);
    G.block(403,-18,-112,43,6,113,F.enamel);
    G.block(403,-22,-119,15,4,79,F.shade);
    for (int I=0; I<4; ++I)
        G.block(403,-25,-142+I*14.f,8,3,4,Iced?F.light:Band,0,0,0,Iced);
    G.axle(403,0,-37,48,14,Band);
    if (Iced)
    {
        G.block(403,0,-179,61,41,14,F.trim);
        G.block(403,0,-187,57,40,8,Ink);
        G.block(403,0,-151,58,44,8,Pewter);
    }
    else
    {
        G.block(411,0,-198,55,36,55,Steel,0,18);
        G.block(411,-18,-199,41,5,48,F.enamel,0,18);
        G.block(418,0,-221,61,40,12,Ink,0,18);
        G.block(413,0,-207,59,43,13,Tarnish,0,18);
    }
}

inline void fireDrum(Pen& G,const FFinish& F)
{
    // Lengthen the neck so the drum rim clears the knuckle when the
    // index finger rolls out of the trigger guard.
    constexpr float Center=-147.f;
    G.block(403,0,-79.5f,55,31,73,Ink);
    G.axle(403,0,-43,43,14,Band);
    G.disk(403,0,Center,68,123,F.shade);
    for (float S : {-1.f,1.f})
    {
        G.disk(403,34*S,Center,7,128,Steel);
        G.disk(403,39*S,Center,8,111,F.enamel);
        G.disk(403,44*S,Center,5,88,Ink);
    }
    G.disk(403,-48,Center,9,47,Band);
    G.disk(403,-54,Center,7,26,Tarnish);
    for (int I=0; I<8; ++I)
    {
        const float A=.7853982f*I;
        G.block(403+34*std::cos(A),-47,Center+34*std::sin(A),14,5,7,
                I%2 ? F.trim : F.light,0,45.f*I,0,I%2==0);
    }
}

inline void stitcher(Pen& G,Pen& Slide,const FFinish& F,float End,int Barrel)
{
    // The old sewing-machine enamel still has a running stitch around it.
    bevel(G,355,0,-8,194,62,57,7,F.enamel,Scale);
    G.block(344,-32,-6,135,5,36,F.shade);
    G.block(344,-35,-6,119,4,27,Ink);
    for (int I=0; I<7; ++I)
        G.block(294+16.f*I,-38,1,9,1.7f,3,Canvas,0,15);
    G.block(344,-38,-12,94,1.8f,2,Webbing);
    G.disk(420,-35,-4,16,46,Ink);
    G.disk(420,-44,-4,9,38,Scale);
    G.disk(420,-49,-4,7,26,Band);
    screw(G,420,-53,-4,11,41);
    Slide.axle(349,0,15,204,35,Steel);
    Slide.axle(262,0,15,19,38,Scale);
    Slide.axle(251,0,15,6,39,F.enamel);
    Slide.axle(246,0,15,6,26,Ink);
    Slide.axle(242,0,15,4,18,F.trim);
    Slide.block(240,0,15,3,13,3,Ink,0,0,30);
    Slide.block(311,0,32,67,11,5,Scale);
    Slide.block(295,-3,34,23,4,3,Ink);
    Slide.block(302,-3,35,7,3,2,Tarnish);
    Slide.block(259,-12,27,28,13,6,Steel,0,0,-46);
    Slide.block(256,-14,29,14,9,4,Scale,0,0,-46);
    scuff(G,287,-34,10,43,-2);
    scuff(G,373,-35,-21,20,1);
    G.axle(516,0,0,148,45,Scale);
    for (int I=0; I<4; ++I)
    {
        G.block(471+I*29.f,-21,6,17,5,13,Ink,0,0,-18);
        G.block(471+I*29.f,0,21,17,13,4,Ink);
    }
    G.block(509,0,-19,144,47,17,Oak);
    G.axle(507,0,-35,122,46,Dark);
    G.axle(562,0,-34,11,48,Band);
    G.axle((End+537)*.5f,0,0,End-537,28,Ink);
    G.axle(End-17,0,0,34,39,Steel);
    G.axle(End-11,0,0,6,41,F.enamel);
    if (Barrel==1) G.axle(658,0,0,137,32,F.enamel);
    G.block(End-26,0,17,27,16,12,Steel);
}

inline void sleet(Pen& G,Pen& Slide,const FFinish& F,float End)
{
    // A pale enamel spine over two offset frost rails and a ribbed grip.
    bevel(G,350,0,-11,213,58,55,7,F.shade,F.enamel);
    G.block(365,-31,-8,133,10,36,F.trim);
    for (int I=0; I<4; ++I)
        G.block(323+I*22.f,-37,-8,11,5,28,F.enamel,0,-30);
    G.block(366,-41,-7,127,5,11,Ink);
    G.block(371,-44,-7,95,2,4,F.light,0,0,0,true);
    Slide.block(330,0,16,184,42,28,Pewter);
    Slide.block(243,0,16,19,46,35,F.enamel);
    Slide.block(232,0,16,7,34,22,Ink);
    Slide.block(228,0,16,4,11,11,F.light,0,0,45,true);
    Slide.block(273,0,31,42,17,5,F.shade);
    Slide.block(273,0,34,34,5,2,F.trim);
    Slide.block(233,0,28,9,39,9,Steel);
    Slide.block(229,-6,32,5,21,3,Scale);
    for (float Side : {-1.f,1.f})
    {
        stake(Slide,229,14*Side,15,5,37*Side);
        Slide.block(290,19*Side,29,92,5,5,Steel,0,0,35*Side);
        Slide.block(276,20*Side,30,19,3,4,Scale,0,0,35*Side);
    }
    scuff(G,308,-36,8,31,1);
    scuff(G,369,-36,-23,26,1);
    G.axle((End+409)*.5f,0,0,End-409,31,F.shade);
    G.block(504,0,-23,141,52,27,F.enamel);
    G.block(515,0,-42,127,44,25,F.shade);
    for (int I=0; I<6; ++I)
        G.block(469+18.f*I,0,-39,6,52,35,Steel,0,6);
    for (float Side : {-1.f,1.f})
    {
        G.axle(517,20*Side,11,191,23,Pewter);
        G.axle(511,20*Side,11,122,24,F.light,true);
        for (int I=0; I<4; ++I)
            G.axle(460+I*35.f,20*Side,11,9,29,F.shade);
    }
    G.block(510,0,19,192,14,16,F.trim);
    G.axle(End-29,0,0,58,45,Steel);
    G.axle(End-14,0,0,28,47,F.enamel);
    G.axle(End-13,0,0,6,49,F.trim);
}

inline void firefly(Pen& G,Pen& Slide,const FFinish& F,float End)
{
    // A low pressure vessel with glowing inspection holes and a brass line
    // running back to the furnace drum.
    G.axle(353,0,-5,211,66,Steel);
    G.axle(418,0,-5,63,68,F.enamel);
    G.axle(435,0,-5,12,71,Band);
    G.block(367,0,-31,174,47,24,F.shade);
    Slide.axle(310,0,6,148,49,Tarnish);
    Slide.axle(244,0,6,15,54,Band);
    Slide.axle(235,0,6,9,42,Ink);
    Slide.axle(228,0,6,8,27,F.enamel);
    Slide.axle(223,0,6,5,12,F.light,true);
    for (int I=0; I<5; ++I)
    {
        const float T=I*.82f-1.58f;
        Slide.block(232,18*std::sin(T),6+18*std::cos(T),6,6,7,Steel,0,0,47.f*I-91);
    }
    Slide.block(263,-14,25,39,12,5,Ink,0,0,-35);
    Slide.block(258,-15,26,17,9,5,Scale,0,0,-35);
    G.block(407,-23,21,46,9,5,Scale,0,0,-42);
    G.block(411,-24,22,21,6,4,Tarnish,0,0,-42);
    G.axle(340,-31,2,101,16,Band);
    G.axle(345,-31,2,65,18,Ink);
    G.axle(345,-31,2,51,19,F.light,true);
    G.axle(355,-31,2,8,23,Scale);
    G.block(375,0,26,122,43,12,Ink);
    G.block(389,0,32,97,29,7,F.enamel);
    seam(G,390,-31,1,411,-35,-25,7,Band);
    seam(G,411,-35,-25,411,-25,-47,7,Band);
    G.axle((End+447)*.5f,0,0,End-447,43,F.shade);
    G.axle(517,0,-32,128,47,Oak);
    G.block(517,0,-21,112,45,26,Hide);
    G.axle(569,0,-32,17,49,Tarnish);
    G.axle(493,0,0,92,48,Ink);
    for (int I=0; I<5; ++I)
    {
        G.axle(471+I*19.f,0,0,11,56,F.enamel);
        G.axle(480+I*19.f,0,0,5,48,F.light,true);
    }
    G.axle(End-33,0,0,66,51,Scale);
    G.axle(End-13,0,0,26,56,Ink);
    G.axle(End-22,0,0,7,58,Band);
}

inline void compact(Brush* Parts,const FSockets& S,int Id,int Barrel,int Optic)
{
    Pen G{Parts[Fixed]}, Slide{Parts[Bolt]}, Mag{Parts[Pack]};
    const FFinish F=finish(Id);
    const float End=float(10*S.muzzle.X);
    grip(Parts[Fixed],Parts[Loop],S,false);
    // Wire butt and a pair of mismatched shoulder plates.
    for (float Side : {-1.f,1.f})
    {
        G.block(207,23*Side,-21,128,11,14,Scale,0,7);
        G.block(211,23*Side,-51,142,9,11,Steel,0,23);
        G.block(267,25*Side,-16,29,15,38,F.enamel);
    }
    G.block(151,0,-53,23,58,89,Ink,0,-8);
    G.block(412.5f,0,-41,60,52,38,Steel);
    G.block(413.5f,0,-56,61,56,11,Ink);
    G.block(404,-27,-38,61,6,12,F.enamel);
    if (Id==11) fireDrum(Mag,F);
    else stickMag(Mag,F,Id==10);
    if (Id==9) stitcher(G,Slide,F,End,Barrel);
    else if (Id==10) sleet(G,Slide,F,End);
    else firefly(G,Slide,F,End);
    Slide.disk(356,-35,15,45,12,Pewter);
    Slide.block(356,-55,15,33,16,19,F.shade,0,-8);
    Slide.block(356,-64,15,18,5,7,F.trim,0,-8);
    G.block(348,0,32,91,33,8,Ink);
    for (float Side : {-1.f,1.f})
        G.block(348,15*Side,36,91,5,4,F.enamel);
    sight(G,F,Optic,328,End-26,35,Id==9 ? 22.f : Id==10 ? 23.f : 25.f);
}
}
