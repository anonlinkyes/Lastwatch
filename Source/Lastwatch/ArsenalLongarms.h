#pragma once

#include "ArsenalWorkshop.h"

namespace Watch::ArsenalArt::Workshop
{
inline void stock(Pen& G,const FFinish& F,bool Wire)
{
    if (Wire)
    {
        // Flat iron from a seat bracket, with a strip of torn upholstery.
        G.block(176,0,-58,31,45,92,Ink,0,-9);
        for (float Side : {-1.f,1.f})
        {
            G.block(217,17*Side,-21,122,9,13,Scale,0,15);
            G.block(213,17*Side,-63,113,9,13,Steel,0,25);
        }
        G.block(220,0,-10,91,54,29,F.shade,0,15);
        G.block(220,0,5,88,54,7,Dark,0,15);
        G.block(236,0,-3,17,56,41,Webbing,0,15);
        G.block(239,0,-2,4,57,42,Bark,0,15);
        return;
    }
    G.block(168,0,-43,209,48,81,Oak,0,11);
    G.oval(188,0,-41,186,57,91,Oak,0,11);
    G.block(208,0,-1,117,39,16,Dark,0,11);
    G.block(254,0,-21,12,59,88,Tarnish,0,7);
    G.block(258,0,-20,6,61,87,F.trim,0,7);
    for (int I=0; I<3; ++I)
    {
        G.stroke(156,-23-I*9.f,205,-15-I*8.f,-26,2,Heart);
        G.stroke(205,-15-I*8.f,249,-12-I*8.f,-26,1.8f,Dark);
    }
    G.block(227,0,-21,19,59,78,Bark,0,13);
    G.block(229,0,-21,9,60,79,Hide,0,13);
    // A narrow splinter running into the leather and its repair wire.
    G.stroke(180,-16,208,-8,-23,2.5f,Dark);
    G.stroke(208,-8,223,-12,-25,2.4f,Bark);
    G.stroke(203,-10,211,-16,-26,2,Heart);
    G.block(237,0,-4,4,61,45,Steel,0,11);
    G.block(241,0,-4,3,62,46,Scale,0,16);
    G.block(239,-30,-3,13,6,9,Tarnish,0,13);
}

inline void riflePack(Pen& G,int Id,const FFinish& F)
{
    const float Depth=Id==1 ? 97.f : 125.f;
    const float Middle=-45-.5f*Depth;
    G.block(397,0,Middle,73,38,Depth,Steel);
    G.block(397,0,Middle,65,41,Depth-25,F.enamel);
    G.block(397,0,-45-Depth,79,46,11,Ink);
    G.block(397,0,-40-Depth,77,47,4,F.trim);
    for (float S : {-1.f,1.f})
        G.block(397+S*26,0,Middle,4,45,Depth-21,F.shade);
    G.block(397,-21,Middle,13,3,Depth-36,Ink);
    for (int I=0; I<5; ++I)
        G.block(397,-23,Middle-19+I*9.5f,8,1.8f,3,I==4?F.light:F.trim,0,0,0,I==4);
    G.axle(397,0,-42,61,16,Band);
    G.oval(429,0,-42,23,13,13,Tarnish);
}

// A cold glass salvaged from a boat. The lens, off-white pressure ticks
// and frayed rope stand out against the dark of the central receiver.
inline void saltglass(Pen& G,Pen& Slide,const FFinish& F,float End,int Barrel)
{
    bevel(G,350,0,-7,192,62,65,9,F.shade,Scale);
    G.block(397,0,-46,94,56,19,Ink);
    G.block(397,-28,-45,87,6,9,F.enamel);
    G.block(328,-32,-8,119,6,47,F.enamel);
    G.block(320,-36,-7,79,4,33,F.shade);
    G.block(322,-39,-12,39,6,6,F.trim);
    G.block(320,-39,-4,58,6,4,F.trim);
    screw(G,276,-35,4,8,-38);
    scuff(G,291,-37,10,31,-1);
    scuff(G,351,-36,-23,17,4);
    G.block(332,-41,-5,11,3,6,F.shade,0,17);
    G.block(355,-39,-14,6,3,5,Tarnish,0,31);
    // Pressure needle, raised boss and the paired sea-green hoses.
    G.disk(403,-33,-5,16,68,Ink);
    G.disk(403,-42,-5,7,61,Band);
    G.disk(403,-47,-5,5,53,Canvas);
    G.disk(403,-50,-5,3,38,F.shade);
    for (int I=-3; I<=3; ++I)
    {
        const float A=I*.538f;
        G.block(403+22*std::sin(A),-51,-5+22*std::cos(A),2,2,6,Ink,0,-31.f*I);
    }
    seam(G,399,-53,-10,416,-53,9,2.7f,F.light,true);
    G.disk(403,-54,-5,4,8,Band);
    G.axle(407,0,20,73,29,F.shade);
    for (float S : {-1.f,1.f})
    {
        G.block(351,19*S,26,172,6,4,F.enamel);
        G.block(345,20*S,28,123,2,2,F.trim);
        G.axle(416,19*S,25,38,12,Pewter);
        G.axle(415,19*S,25,27,13,F.light,true);
        G.axle(410,19*S,25,4,15,F.shade);
        G.axle(440,19*S,25,6,15,F.shade);
    }
    // The moving lens cap reads as a second cold glass while aiming.
    Slide.axle(316,0,17,162,31,Steel);
    Slide.axle(300,0,17,78,34,Scale);
    Slide.block(300,0,34,66,8,2.6f,F.shade);
    Slide.axle(249,0,17,21,36,F.enamel);
    Slide.axle(236,0,17,9,37,F.trim);
    Slide.axle(230,0,17,7,33,Ink);
    Slide.axle(226,0,17,3,25,F.shade);
    Slide.axle(224,0,17,3,16,F.enamel);
    Slide.axle(222,0,17,2,7,F.light,true);
    // Old lens ring and quarter-turn index, visible at the cheek.
    for (float Sign : {-1.f,1.f})
    {
        Slide.block(223,10*Sign,17,4,6,11,Steel,0,0,13*Sign);
        Slide.axle(221,11*Sign,17,4,4.6f,Pewter);
        Slide.block(219,11*Sign,17,2,3.8f,1.5f,Ink,0,0,-21*Sign);
        Slide.block(269,9*Sign,30,36,4,4,F.shade,0,0,32*Sign);
    }
    Slide.block(224,-3,29,4,9,3,Scale,0,0,-16);
    Slide.block(222,-1,29,2,3,4,Webbing,0,0,-16);
    Slide.disk(353,-34,8,54,13,Scale);
    Slide.oval(353,-57,9,30,27,32,Dark);
    Slide.disk(353,-70,9,7,19,Band);

    G.axle((427+End)*.5f,0,0,End-427,25,Steel);
    G.axle(536,0,0,198,32,Pewter);
    G.axle(546,0,0,160,33,F.enamel);
    G.axle(550,0,-31,216,49,Oak);
    G.block(549,0,-22,213,46,26,Dark);
    G.block(551,-23,-21,213,6,17,Heart,0,0,-18);
    G.stroke(465,-20,619,-24,-26,2.5f,Dark);
    bindings(G,580,-31,53,F.enamel);
    for (float X : {454.f,643.f})
    {
        G.block(X,0,-19,16,53,65,Scale);
        G.axle(X,0,0,16,38,Scale);
        G.axle(X,0,0,6,39,F.trim);
        screw(G,X,-27,-21,7,28);
    }
    G.block(550,0,16,146,11,3,Ink);
    G.block(550,0,18,117,3,2,F.light,0,0,0,true);
    // Coolant flask nested under the long tube.
    G.axle(695,0,-26,101,25,F.shade);
    G.axle(697,0,-26,83,26,F.light,true);
    for (float X : {657.f,684.f,731.f})
    {
        G.axle(X,0,-26,8,32,Pewter);
        G.block(X,0,-11,8,22,25,F.shade);
    }
    G.axle(747,0,-26,16,26,F.shade);
    G.axle(707,0,0,99,28,Scale);
    G.axle(722,0,0,35,30,F.shade);
    G.axle(754,0,0,6,30,F.trim);
    if (Barrel==1)
    {
        G.axle(904,0,0,144,28,F.enamel);
        G.axle(894,0,0,38,31,Steel);
        G.axle(894,0,0,14,32,F.trim);
    }
    G.axle(End-36,0,0,72,Barrel==2 ? 38 : 33,F.shade);
    G.axle(End-64,0,0,7,39,Band);
    G.axle(End-13,0,0,26,39,Ink);
    G.axle(End-8,0,0,6,40,Pewter);
}

inline void railLance(Pen& G,Pen& Slide,const FFinish& F,float End,int Barrel)
{
    bevel(G,350,0,-9,202,65,65,8,F.shade,Steel);
    G.block(397,0,-46,98,61,21,Scale);
    G.block(397,0,-52,99,64,7,Ink);
    G.block(329,-33,-9,134,9,41,F.enamel);
    G.block(339,-39,-9,97,6,34,Ink);
    // Remnant of an old warning flash painted across the enamel.
    G.stroke(316,2,351,2,-43,4,F.trim);
    G.stroke(351,2,331,-18,-43,4,F.trim);
    G.stroke(331,-18,369,-18,-43,4,F.trim);
    G.block(351,-44,-18,9,3,6,Ink,0,22);
    G.block(346,-44,-19,3,3,5,Tarnish,0,18);
    scuff(G,297,-37,10,33,1);
    scuff(G,340,-37,-29,29,2);
    G.block(292,-37,-16,21,5,12,Steel,0,6);
    G.block(292,-40,-16,13,2,5,Scale,0,6);
    for (float X : {271.f,384.f}) screw(G,X,-39,-4,8,-31);
    G.disk(417,-36,-7,19,51,Steel);
    G.disk(417,-47,-7,12,44,F.trim);
    G.disk(417,-56,-7,10,28,F.shade);
    G.block(417,-62,-7,13,3,13,F.light,0,45,0,true);
    G.axle(391,0,18,104,33,Steel);
    G.block(346,0,34,58,11,4,F.trim);
    for (float S : {-1.f,1.f})
    {
        G.block(349,S*22,25,183,10,10,Ink);
        G.block(352,S*22,31,150,7,4,F.enamel);
        G.block(405,S*22,34,41,3,3,F.light,0,0,0,true);
    }
    Slide.axle(294,0,16,112,32,F.enamel);
    Slide.axle(277,0,16,57,33,F.light,true);
    for (int I=0; I<6; ++I)
        Slide.axle(248+I*10.f,0,16,7,36,I%2==0 ? Ink : F.trim);
    Slide.axle(239,0,16,12,39,Steel);
    Slide.block(232,0,16,7,25,25,F.trim,0,0,45);
    Slide.block(228,0,16,4,18,18,F.shade,0,0,45);
    Slide.block(225,0,16,3,7,7,F.light,0,0,45,true);
    for (float Sign : {-1.f,1.f})
    {
        Slide.block(228,12*Sign,16,7,7,12,Steel,0,0,39*Sign);
        Slide.axle(224,13*Sign,16,4,5,F.enamel);
        Slide.block(238,8*Sign,32,13,6,5,Scale,0,0,26*Sign);
        Slide.block(241,8*Sign,34,5,5,2,Ink,0,0,26*Sign);
    }
    Slide.block(227,0,29,5,8,4,Steel);
    Slide.block(358,-32,10,19,45,14,F.trim);
    Slide.block(358,-54,10,47,13,22,Steel,0,8);
    Slide.block(358,-62,10,29,5,6,F.enamel,0,8);

    // The meeting edges of the salvaged rails form a long violet slit.
    G.axle((End+436)*.5f,0,0,End-436,27,Ink);
    const float Run=End-476;
    G.block(434+Run*.5f,0,14,Run,18,7,F.shade);
    G.block(434+Run*.5f,0,18,Run-6,5,3,F.light,0,0,0,true);
    for (float S : {-1.f,1.f})
    {
        G.block(434+Run*.5f,20*S,4,Run,14,35,Steel);
        G.block(434+Run*.5f,20*S,22,Run,17,6,Scale);
        G.block(434+Run*.5f,20*S,26,Run-4,8,3,Pewter);
        G.block(434+Run*.5f,27*S,4,Run-6,5,11,F.enamel);
    }
    for (int I=0; I<6; ++I)
    {
        const float X=458+I*9.f;
        G.block(X,0,6,6,61,47,I%3==0?Tarnish:Band);
        G.block(X,0,29,5,44,3,Heart);
    }
    G.block(553,0,-31,213,48,37,Dark);
    G.axle(547,0,-34,196,44,Hide);
    G.block(562,-24,-27,149,5,25,F.enamel);
    for (int I=0; I<4; ++I)
        G.block(594+I*9.f,-28,-26,4,5,21,Ink,0,-29);
    for (float X : {585.f,651.f})
    {
        G.block(X,0,-11,13,66,76,F.shade);
        G.block(X,0,27,9,66,6,Band);
        screw(G,X,-33,-26,7,26);
    }
    if (Barrel==1)
    {
        for (int I=0; I<4; ++I)
            G.block(815+I*13.f,0,2,8,63,55,I==2 ? F.light : F.trim,0,0,0,I==2);
    }
    bevel(G,End-27,0,0,54,63,57,9,F.shade,Scale);
    G.block(End-29,0,29,47,23,6,F.trim);
    G.block(End-24,-32,0,34,5,17,Ink);
    for (int I=0; I<3; ++I)
        G.block(End-36+I*10.f,-35,0,4,3,13,F.light,0,-15,0,true);
}

inline void rifle(Brush* Parts,const FSockets& S,int Id,int Barrel,int Optic,int Caliber)
{
    Pen G{Parts[Fixed]}, Slide{Parts[Bolt]}, Mag{Parts[Pack]};
    const FFinish F=finish(Id);
    const float End=float(10*S.muzzle.X);
    stock(G,F,Id==2);
    grip(Parts[Fixed],Parts[Loop],S,false);
    riflePack(Mag,Id,F);
    if (Id==1) saltglass(G,Slide,F,End,Barrel);
    else railLance(G,Slide,F,End,Barrel);
    // Pale tape singles out the alternate chamber on both long guns.
    const unsigned Tape=Caliber==1 ? Canvas : F.enamel;
    G.block(432,-20,30,8,13,5,Tape,15);
    G.block(441,-20,30,4,13,5,Tape,15);
    sight(G,F,Optic,336,End-45,33,Id==1?16.f:31.f);
}

// Timber stock and brass side lock remain in the firing hand. Every piece
// ahead of the hinge, including the iron bead, folds with the fore-end.
inline void lock(Pen& G,Pen& Latch,const FFinish& F,int Id)
{
    stock(G,F,false);
    bevel(G,315,0,-7,120,82,77,10,Id==6?Dark:F.shade,Scale);
    G.block(344,0,28,58,45,11,Steel);
    // Recess the hinge plate above the trigger opening.
    G.block(380.5f,0,-43,46,63,18,Ink);
    G.block(419,0,-55,92,39,15,Steel);
    G.block(311,-41,-8,101,8,47,F.enamel);
    G.block(311,-46,-8,89,5,38,Id==6?Oak:F.shade);
    for (float X : {275.f,348.f}) screw(G,X,-49,-8,8,28);
    G.disk(311,-50,-8,7,28,Band);
    G.disk(311,-54,-8,5,20,Tarnish);
    G.block(311,-57,-8,9,3,9,F.light,0,45,0,true);
    // Aging at the load-bearing corners. One side retains a hand-cut
    // inventory mark. The wooden coach plate is split at the rear screw.
    if (Id==6)
    {
        G.stroke(269,-22,291,-14,-49,2.6f,Dark);
        G.stroke(284,-17,299,-18,-49,1.9f,Bark);
        G.stroke(274,-1,290,3,-49,2,Heart);
        G.stroke(322,3,351,7,-49,2,Dark);
        G.stroke(339,4,352,3,-49,1.5f,Heart);
    }
    else
    {
        scuff(G,267,-49,8,20,-1);
        scuff(G,331,-49,-24,19,3);
    }
    for (int I=0; I<3; ++I)
        G.block(329+5.f*I,-49,-13+I*1.2f,2.4f,2,13-I*2,Id==6 ? Bark : Scale,0,24);
    G.block(334,-50,-11,21,2,1.8f,Id==6 ? Dark : Steel,0,-14);
    G.block(263,0,27,11,55,11,Steel);
    G.block(260,-4,32,8,34,3,Scale);
    G.block(258,-12,33,4,12,2,Tarnish);
    for (float Sign : {-1.f,1.f})
    {
        G.block(268,25*Sign,32,16,12,7,Ink,0,0,13*Sign);
        G.block(265,26*Sign,35,10,7,4,Scale,0,0,13*Sign);
        stake(G,257,22*Sign,25,5,33*Sign);
    }
    for (float S : {-1.f,1.f})
    {
        G.block(304,23*S,30,75,9,8,F.enamel);
        G.block(304,23*S,34,64,4,3,F.trim);
        G.block(366,36*S,5,13,12,59,Scale);
        G.block(367,36*S,29,13,11,9,Band);
        G.block(298,33*S,25,21,11,23,Ink,0,-34);
    }
    Latch.disk(462,0,-42,84,24,Scale);
    Latch.disk(462,-43,-42,7,19,Band);
    Latch.block(426,-42,-45,81,11,14,Steel,0,6);
    Latch.block(394,-43,-49,34,16,19,F.enamel,0,6);
    for (int I=0; I<3; ++I)
        Latch.block(386+I*8.f,-52,-49,3,2,15,Ink,0,-12);
}

inline void coach(Pen& Front,Pen& Shell,const FFinish& F,float End,int Barrel)
{
    for (float Side : {-1.f,1.f})
    {
        const float Y=19.5f*Side;
        cartridge(Shell,F,406,Y,0,58,27);
        Front.axle((378+End)*.5f,Y,0,End-378,38,Steel);
        Front.axle(432,Y,0,106,43,Scale);
        Front.axle(438,Y,0,12,44,Tarnish);
        Front.axle(431,Y,0,3,45,Band);
        Front.axle(395,Y,0,27,45,Ink);
        Front.axle(378,Y,0,1.2f,34,Ink);
        Front.axle(End-13,Y,0,26,41,Ink);
        Front.axle(End-21,Y,0,5,42,Band);
        Front.block((End+485)*.5f,Y+8*Side,17,End-511,5,3,Scale);
    }
    Front.block((End+378)*.5f,0,9,End-378,11,27,Ink);
    Front.block((End+388)*.5f,0,23,End-402,7,2,Pewter);
    Front.block(451,0,-24,138,52,21,Dark);
    Front.block(540,0,-29,222,60,22,Oak);
    Front.stroke(480,-25,635,-33,-30,2,Dark);
    for (int I=0; I<6; ++I)
        Front.block(588+I*8.f,-31,-29,3,3,18,Bark,0,-33);
    if (Barrel==1)
        Front.block(810,0,0,12,81,12,Scale);
}

inline void kiln(Pen& Front,Pen& Shell,const FFinish& F,float End,int Barrel)
{
    // A removable five-pocket cinder canister and a terracotta stove
    // jacket. Small gaps let the glow peek through the black iron ribs.
    Shell.axle(413,0,0,67,55,Tarnish);
    Shell.axle(382,0,0,9,61,Band);
    for (int I=0; I<5; ++I)
    {
        const float A=I*1.2566371f;
        Shell.axle(376,18*std::cos(A),18*std::sin(A),8,14,Ink);
        Shell.axle(371,18*std::cos(A),18*std::sin(A),4,9,F.light,true);
    }
    Front.axle((End+378)*.5f,0,0,End-378,56,Ink);
    Front.axle(415,0,0,74,72,Tarnish);
    Front.axle(392,0,0,20,74,Scale);
    Front.axle(456,0,0,36,71,F.enamel);
    Front.axle(469,0,0,7,73,Band);
    Front.axle(554,0,0,156,63,F.light,true);
    for (int I=0; I<7; ++I)
        Front.axle(482+I*24.f,0,0,17,69,I%2==0 ? Ink : F.shade);
    Front.block(557,0,31,177,33,8,F.enamel);
    Front.block(554,0,35,153,11,4,Tarnish);
    Front.block(543,-32,-8,152,9,15,F.enamel);
    Front.block(567,-38,-7,76,6,4,F.trim);
    Front.axle(End-34,0,0,68,62,Steel);
    Front.axle(End-17,0,0,34,69,F.enamel);
    Front.axle(End-6,0,0,12,74,Ink);
    if (Barrel==1) Front.axle(754,0,0,92,61,F.shade);
}

inline void stormBell(Pen& Front,Pen& Shell,const FFinish& F,float End)
{
    for (int I=-1; I<=1; ++I)
    {
        const float Y=19.f*I, Z=I==0 ? -18.f : 12.f;
        cartridge(Shell,F,406,Y,Z,58,25);
        Front.axle((End+378)*.5f,Y,Z,End-378,32,Steel);
        Front.axle(426,Y,Z,94,37,F.enamel);
        Front.axle(389,Y,Z,21,38,F.trim);
        Front.axle(378,Y,Z,1.2f,30,Ink);
        Front.axle(454,Y,Z,9,39,F.trim);
    }
    Front.axle(432,0,0,14,79,Ink);
    for (float X : {502.f,613.f})
    {
        Front.axle(X,0,0,26,76,F.enamel);
        Front.axle(X,0,0,9,78,F.trim);
        Front.axle(X+9,0,0,5,77,F.light,true);
    }
    for (float S : {-1.f,1.f})
    {
        Front.axle(557,18*S,29,145,12,F.trim);
        Front.axle(556,18*S,29,62,13,F.light,true);
        Front.block(556,36*S,-7,142,7,17,F.shade);
    }
    // Flared profile of the bell, with a narrow band of charged enamel.
    Front.axle(End-42,0,0,82,71,F.shade);
    Front.axle(End-28,0,0,42,75,Band);
    Front.axle(End-27,0,0,10,76,F.light,true);
    Front.axle(End-6,0,0,12,79,Tarnish);
}

inline void shotgun(Brush* Parts,const FSockets& S,int Id,int Barrel,int Optic)
{
    Pen G{Parts[Fixed]}, Latch{Parts[Loop]}, Front{Parts[Bolt]}, Shell{Parts[Pack]};
    const FFinish F=finish(Id);
    const float End=float(10*S.muzzle.X);
    grip(Parts[Fixed],Parts[Loop],S,false);
    lock(G,Latch,F,Id);
    if (Id==6) coach(Front,Shell,F,End,Barrel);
    else if (Id==7) kiln(Front,Shell,F,End,Barrel);
    else stormBell(Front,Shell,F,End);
    Front.axle(545,0,-45,189,43,Oak);
    Front.block(546,0,-38,188,51,28,Dark);
    Front.axle(632,0,-45,16,48,F.enamel);
    Front.block(598,-26,-43,58,5,17,Oak);
    Front.stroke(571,-38,607,-42,-29,2,Dark);
    Front.stroke(584,-46,610,-45,-29,2,Heart);
    Front.block(608,-28,-48,20,3,4,Dark,0,9);
    screw(Front,615,-29,-42,7,-38);
    // The rear sight stays with the cheek piece. The front post must
    // travel down with the barrels when the hinge opens.
    sight(G,F,Optic,310,End-39,33,Id==6?23.f:37.f,&Front);
}
}
