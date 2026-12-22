#pragma once

#include "ArsenalWorkshop.h"

// Draw along the haft, then rotate fittings and hand contacts into camera
// space together. The fourth tool's poll is a railway bell clapper.
namespace Watch::ArsenalArt::Workshop
{
inline void strip(Pen& G,float X,float Z,float EndX,float EndZ,float Y,
                  float Depth,float Height,unsigned Tint,bool Lit=false)
{
    const float U=EndX-X, V=EndZ-Z;
    G.block(.5f*(X+EndX),Y,.5f*(Z+EndZ),std::sqrt(U*U+V*V)+1,
            Depth,Height,Tint,0,std::atan2(V,U)*57.29578f,0,Lit);
}

inline void tip(Pen& G,float X,float Y,float Z,float L,float Depth,float Width,
                unsigned Tint,float Tilt=0)
{
    G.art.cone(.001f*X,.16f+.001f*Y,-.14f+.001f*Z,.001f*Width,.001f*Depth,.001f*L,
               Tint,0,Tilt-90);
}

inline void haft(Pen& G,int Id,const FFinish& F)
{
    const float End=Id==14 ? 808.f : Id==12 ? 482.f : 536.f;
    const float H=Id==15 ? 48.f : 43.f;
    G.axle((End-131)*.5f,0,0,End+131,H,Oak);
    G.axle(-116,0,0,26,H+5,Ink);
    G.axle(-103,0,0,6,H+6,F.trim);
    for (float S : {-1.f,1.f})
    {
        G.block(126,S*.46f*H,5,222,4,6,Dark,0,1);
        G.block(133,S*.48f*H,-1,155,3,2,Heart,0,-2);
    }
    for (int I=0; I<5; ++I)
        G.axle(-42+I*17.f,0,0,18,H+3.f+float(I%2),I==3 ? Hide : Bark);
    const float Hand=Id==14 ? 302 : Id==15 ? 225 : 208;
    G.axle(Hand,0,0,136,H+3,F.shade);
    bindings(G,Hand-64,0,H+7,F.enamel);
    G.axle(Hand+57,0,0,14,H+8,F.trim);
    G.axle(Hand+63,0,0,5,H+9,Tarnish);
    G.axle(Hand-21,0,0,8,H+6,Dark);
    G.axle(Hand+22,0,0,8,H+6,Dark);
    // A split running along the haft disappears under the standing
    // wraps. Each line is partly buried so the wood grain stays legible.
    const float Back=-.5f*H;
    G.stroke(79,1,108,4,Back,2.7f,Dark);
    G.stroke(108,4,139,1,Back,2.1f,Bark);
    G.stroke(103,3,123,-3,Back-.3f,1.9f,Heart);
    G.block(112,0,.5f*H,58,4,2.8f,Bark,2);
    G.block(98,-2,.5f*H+.6f,19,3,2.4f,Heart,2);
    if (Id!=14)
    {
        G.axle(Hand+96,0,0,22,H+4,Bark);
        G.axle(Hand+92,0,0,8,H+6,Hide);
        G.block(Hand+98,Back-2,0,24,7,14,Dark,0,-22);
        G.disk(Hand+96,Back-5,1,4,7,Tarnish);
    }
}

inline void backPick(Pen& G)
{
    // A bent tine seated in a salvaged socket on the old poll. Its
    // shoulder is heavy and pitted. Only the last inch is filed bright.
    strip(G,444,79,442,108,0,48,63,Steel);
    strip(G,444,97,437,128,0,41,52,Scale);
    strip(G,439,118,427,151,0,34,43,Steel);
    strip(G,430,141,410,171,0,27,33,Scale);
    strip(G,415,161,389,189,0,21,24,Steel);
    strip(G,396,180,380,195,0,16,17,Pewter);
    const float X=388.f,Z=187.f,DX=PickX-X,DZ=PickZ-Z;
    tip(G,(X+PickX)*.5f,0,(Z+PickZ)*.5f,std::sqrt(DX*DX+DZ*DZ),16,19,
        Pewter,std::atan2(DZ,DX)*57.29578f);
    G.block(443,0,87,74,56,11,Ink);
    G.block(443,0,89,72,58,8,Tarnish);
    G.block(444,0,94,65,52,4,Steel);
    for (float Sign : {-1.f,1.f})
    {
        // Scarf ends overlap the plate. The two sides carry different
        // paint losses so the orientation of the tool is readable.
        strip(G,432,45,438,103,30*Sign,8,24,Steel);
        strip(G,436,76,438,98,34*Sign,3,13,Scale);
        G.disk(435,35*Sign,61,5,11,Ink);
        G.disk(435,38*Sign,61,3,8,Pewter);
        G.block(439,31*Sign,95,26,9,7,Hide,0,3*Sign);
        G.stroke(424,102,422,119,21*Sign,2.9f,Ink);
        G.stroke(422,119,414,138,17*Sign,2.8f,Scale);
        G.stroke(414,138,403,157,13*Sign,2.4f,Pewter);
        G.stroke(403,157,387,178,10*Sign,2.7f,Pewter);
        G.stroke(429,129,433,121,17*Sign,2.3f,Tarnish);
        G.stroke(428,128,420,141,17*Sign,2.1f,Tarnish);
    }
    G.block(411,3,102,5,31,12,Ink,0,6);
    G.block(409,2,103,4,14,5,Scale,0,6,12);
    G.block(441,36,81,10,3,13,0xab3c29,0,-17);
    G.block(438,-36,75,8,3,15,0x812d28,0,21);
    G.block(434,-36,83,5,3,9,0xab3c29,0,12);
}

inline void woodAxe(Pen& G)
{
    // Worn steel cheek, a repurposed poll and a freshly honed bit.
    // The heel near the hand is undercut, leaving the head a swept beard.
    bevel(G,440,0,1,105,73,87,14,Steel,Scale);
    G.block(443,0,51,79,62,43,Scale);
    G.block(443,0,73,82,64,12,Steel);
    G.block(443,0,81,74,57,5,Pewter);
    G.block(450,0,-51,109,49,63,Scale);
    G.block(446,0,-91,127,37,77,Scale);
    G.block(433,0,-109,154,27,44,Scale);
    G.block(431,0,-130,105,24,29,Scale);
    strip(G,388,-71,349,-120,0,29,28,Scale);
    strip(G,491,-38,510,-116,0,31,19,Scale);
    for (float S : {-1.f,1.f})
    {
        G.block(444,27*S,-43,91,13,52,Steel,0,5);
        G.block(436,30*S,-48,77,9,33,Tarnish,0,-8);
        G.block(461,25*S,-66,71,10,27,Steel,0,16);
        G.block(444,37*S,-6,62,6,47,Ink);
        G.block(440,40*S,-4,46,7,38,Scale);
        G.disk(423,44*S,-5,6,13,Pewter);
        G.disk(454,44*S,-5,6,13,Pewter);
        G.block(451,19*S,-93,70,6,8,Pewter,0,9);
    }
    constexpr float Edge[][2]={{338,-112},{359,-132},{395,-146},{444,-151},{491,-145},{520,-125}};
    for (int I=0; I<5; ++I)
    {
        const auto& A=Edge[I];
        const auto& B=Edge[I+1];
        strip(G,A[0],A[1]+9,B[0],B[1]+9,0,25,24,I%2 ? Scale : Pewter);
        strip(G,A[0],A[1],B[0],B[1],0,17,7,Tin);
    }
    G.stroke(397,-119,414,-101,-19,3,Pewter);
    G.stroke(406,-118,417,-109,-19,2,Pewter);
    G.stroke(478,-118,485,-91,-19,3,Steel);
    G.block(446,-35,-53,29,2,6,Heart,0,8);
    // Steel peened flat on the crown. The back, cheek and poll all
    // show a different edge when the head rolls through a swing.
    G.block(402,0,56,8,49,24,Steel);
    G.block(398,0,62,5,48,8,Ink);
    G.block(397,3,64,5,24,6,Scale,0,0,7);
    G.block(395,6,65,4,12,3,Pewter,0,0,7);
    for (float Sign : {-1.f,1.f})
    {
        stake(G,398,16*Sign,52,6,-25*Sign);
        G.block(443,30*Sign,69,72,7,8,Ink,0,0,35*Sign);
        G.block(424,32*Sign,71,27,5,5,Scale,0,0,35*Sign);
        G.stroke(392,-121,418,-116,15*Sign,2.7f,Steel);
        G.stroke(418,-116,435,-118,15*Sign,2,Steel);
        G.stroke(413,-117,420,-124,15*Sign,2.3f,Pewter);
    }
    backPick(G);
    G.block(409,-34,-55,13,4,19,Ink,0,-29);
    G.block(418,-35,-59,12,3,7,Bark,0,-15);
    G.stroke(430,-34,453,-37,-35,2.8f,Scale);
    G.stroke(443,-36,458,-32,-35,2,Steel);
    G.stroke(467,-102,480,-94,-19,3,Ink);
    G.stroke(475,-98,475,-90,-19,2,Pewter);
    G.stroke(461,-100,466,-97,-19,2,Steel);
    G.axle(385,0,0,8,64,Ink);
    G.axle(388,0,0,4,63,Bark);
    G.axle(373,0,0,34,54,Hide);
    G.axle(383,0,0,11,61,Steel);
    G.axle(348,0,0,25,52,0xab3c29);
    G.axle(347,0,0,9,54,0x812d28);
    G.oval(349,-23,0,22,19,29,0xab3c29);
    strip(G,349,0,299,-40,-28,11,13,0xab3c29);
    strip(G,299,-40,261,-51,-30,10,13,0x812d28);
    strip(G,349,0,322,-56,-21,8,11,0x812d28);
}

inline void cinderSaber(Pen& G,Pen& Fire,const FFinish& F)
{
    // The back of the blade retains dark scale from the forge. A narrow
    // strip of hot metal follows the curve to the cut-off point.
    G.axle(-25,0,0,249,42,Dark);
    G.axle(-153,0,0,22,59,Ink);
    G.axle(-166,0,0,13,49,Band);
    G.axle(-174,0,0,9,29,F.enamel);
    // The back of the pommel faces the camera during the sweeping cut.
    // A buried, darkened rivet surrounded by three dents breaks up the disc.
    G.axle(-179,0,0,5,21,Tarnish);
    stake(G,-182,0,0,12,-28);
    G.block(-174,0,17,5,13,5,Ink,0,0,7);
    G.block(-174,16,-7,5,11,6,Steel,0,0,114);
    G.block(-174,-14,-11,5,9,5,Steel,0,0,-129);
    for (int I=0; I<10; ++I)
        G.axle(-137+I*20.f,0,0,15,45,I%3==0 ? F.shade : Bark);
    G.axle(54,0,0,22,58,Band);
    G.axle(81,0,0,26,71,Steel);
    G.block(76,0,-13,31,52,187,F.shade,0,-9);
    G.block(76,-23,-13,15,9,184,F.trim,0,-9);
    G.disk(76,0,0,78,76,Ink);
    G.disk(76,-41,0,12,64,Band);
    G.disk(76,-49,0,8,51,F.enamel);
    G.block(76,-54,0,27,7,27,F.shade,0,45);
    G.block(76,-59,0,16,6,16,F.light,0,45,0,true);
    strip(G,65,-93,21,-111,0,24,21,Band);
    strip(G,21,-111,-116,-100,0,23,18,Tarnish);
    strip(G,-116,-100,-156,-26,0,24,17,Band);
    strip(G,-115,-94,26,-105,-12,6,5,F.trim);
    G.oval(91,0,77,37,42,39,Band);
    G.disk(90,-19,78,9,23,Tarnish);
    screw(G,90,-24,78,12,-19);
    G.axle(73,0,77,9,18,Steel);
    G.axle(67,0,77,7,12,F.shade);
    G.block(63,0,77,4,8,6,Scale,0,0,24);
    for (float Sign : {-1.f,1.f})
    {
        G.block(78,29*Sign,12,24,7,36,Steel,0,9);
        G.stroke(168,12,217,16,12*Sign,3.6f,Ink);
        G.stroke(200,15,224,12,12*Sign,2.2f,Scale);
    }
    G.axle(121,0,0,64,78,F.shade);
    G.axle(147,0,0,12,79,Band);
    constexpr float Spine[][2]={{148,2},{262,1},{398,9},{531,31},{613,52}};
    for (int I=0; I<4; ++I)
    {
        const auto& A=Spine[I];
        const auto& B=Spine[I+1];
        strip(G,A[0],A[1],B[0],B[1],0,23,54,Steel);
        strip(G,A[0],A[1]+21,B[0],B[1]+21,0,17,16,Scale);
        strip(G,A[0],A[1]-17,B[0],B[1]-17,0,25,13,F.enamel);
        strip(G,A[0],A[1]-26,B[0],B[1]-26,0,20,7,F.light,true);
        strip(G,A[0],A[1]-30,B[0],B[1]-30,0,12,3,Canvas);
        strip(G,A[0],A[1]+2,B[0],B[1]+2,-12,4,8,F.shade);
        strip(G,A[0]+11,A[1]+3,B[0]-9,B[1],-15,3,3,Band);
    }
    tip(G,644,0,67,96,23,62,Scale,24);
    strip(G,601,23,654,51,0,19,9,F.light,true);
    strip(G,654,51,686,86,0,9,5,F.light,true);
    // Temper lines are dull near the spine. Short hairline cracks reach
    // the warm edge in the three places where the existing fire shines.
    strip(G,238,14,287,17,-12,3.4f,4,Ink);
    strip(G,287,17,301,12,-12,3.4f,3,Scale);
    strip(G,319,12,336,19,-12,3.4f,3,Ink);
    strip(G,336,19,382,23,-12,3.4f,4,Scale);
    strip(G,373,19,389,26,-12,3.2f,3,Pewter);
    strip(G,465,34,539,48,-12,3.4f,3,Ink);
    strip(G,494,40,514,37,-12,3.4f,3,Scale);
    strip(G,319,-8,321,-1,-14,4,4,Tarnish);
    strip(G,315,-12,328,-10,-14,4,3,F.trim);
    strip(G,382,-2,378,7,-13,4,4,Tarnish);
    strip(G,384,-3,393,4,-14,4,3,F.trim);
    strip(G,527,19,534,23,-13,4,4,F.enamel);
    for (int I=0; I<3; ++I) G.block(177+I*15.f,0,11,6,29,26,F.trim,0,28);
    Fire.block(309,-14,-14,22,4,4,F.light,0,33,0,true);
    Fire.block(393,-14,-8,28,4,4,F.light,0,-27,0,true);
    Fire.block(524,-14,14,17,4,4,F.light,0,62,0,true);
}

inline void rimePike(Pen& G,Pen& Crystal,const FFinish& F)
{
    // A spliced pole insulated with unbleached cloth. Twin barbs surround
    // the narrow salt-ice point with a gap on each side.
    G.axle(538,0,0,297,46,F.shade);
    G.axle(519,0,0,189,48,F.enamel);
    G.block(523,-24,0,151,6,12,Ink);
    G.block(517,-28,0,119,3,5,F.light,0,0,0,true);
    // A worn salt gauge along the top of the shaft. Its broken pale
    // stripe points towards an ice shard and two mismatched barbs.
    G.block(521,-6,22,149,12,5,Steel,0,0,-16);
    G.block(513,-7,24,112,6,3,Ink,0,0,-16);
    G.block(489,-8,25,31,4,2.5f,F.trim,0,0,-16);
    G.block(517,-8,25,11,4,2.5f,Scale,0,0,-16);
    for (int I=0; I<5; ++I)
        G.block(478+20.f*I,-12,21,4,9,3,I==2 ? F.trim : Scale,0,0,-32);
    G.block(565,-9,24,27,4,3,F.trim,0,0,-16);
    G.block(572,-9,26,9,6,2,Scale,0,0,-16);
    for (float X : {406.f,621.f,695.f})
    {
        G.axle(X,0,0,24,58,Scale);
        G.axle(X-5,0,0,7,61,F.trim);
    }
    bindings(G,653,0,53,F.enamel);
    G.axle(734,0,0,71,67,F.shade);
    G.axle(764,0,0,25,84,Pewter);
    G.axle(781,0,0,17,73,F.enamel);
    tip(G,896,0,0,248,47,112,F.trim);
    tip(G,891,-6,0,229,47,79,F.enamel);
    tip(G,890,-17,0,215,31,35,F.shade);
    strip(G,778,0,1016,0,-5,14,6,F.light,true);
    for (float S : {-1.f,1.f})
    {
        strip(G,736,21*S,782,69*S,0,27,19,Steel);
        strip(G,782,69*S,840,53*S,0,24,16,Pewter);
        strip(G,840,53*S,879,21*S,0,17,9,F.trim);
        strip(G,753,36*S,782,66*S,-13,6,6,F.light,true);
        strip(G,782,66*S,818,56*S,-13,6,6,F.light,true);
        G.block(785,-14,67*S,21,12,21,F.enamel,0,45);
        G.block(785,-21,67*S,12,7,12,F.light,0,45,0,true);
    }
    G.block(787,-27,0,41,25,41,F.shade,0,45);
    for (float Sign : {-1.f,1.f})
    {
        G.block(739,22*Sign,23,58,13,10,Steel,0,0,44*Sign);
        G.block(742,23*Sign,25,22,11,9,Pewter,0,0,44*Sign);
        G.block(747,23*Sign,26,9,12,9,F.enamel,0,0,44*Sign);
        strip(G,811,39*Sign,862,21*Sign,-13,6,4,Scale);
        strip(G,839,28*Sign,867,22*Sign,-13,5,4,F.shade);
        strip(G,853,24*Sign,872,11*Sign,-12,5,4,Steel);
    }
    G.axle(731,-28,-5,37,13,Ink);
    G.axle(715,-28,-5,9,14,Scale);
    stake(G,710,-28,-5,7,34);
    Crystal.block(787,-42,0,23,10,23,F.light,0,45,0,true);
    Crystal.block(837,-30,0,11,7,11,F.light,0,45,0,true);
    Crystal.block(871,-26,0,8,6,8,F.light,0,45,0,true);
}

inline void tollHammer(Pen& G,Pen& Coil,const FFinish& F)
{
    // The striker retains the lathe grooves of a station bell clapper.
    // A violet coil is strapped to its squared iron jacket.
    G.axle(366,0,0,106,55,Steel);
    G.axle(336,0,0,34,57,F.enamel);
    G.axle(358,0,0,12,59,F.trim);
    G.axle(393,0,0,37,65,Ink);
    bevel(G,488,0,-1,155,114,134,20,F.shade,Scale);
    pin(G,491,0,67,124,29,Tarnish);
    pin(G,491,0,88,110,23,F.trim);
    pin(G,491,0,104,88,14,Ink);
    G.oval(491,0,109,74,74,43,F.enamel);
    pin(G,491,0,-68,112,43,Steel);
    pin(G,491,0,-89,144,27,Band);
    pin(G,491,0,-109,153,18,Tarnish);
    pin(G,491,0,-123,156,13,Pewter);
    // Three run-out marks on a bruised brass collar, visible from the
    // rear even when the side of the bell is turned away.
    G.block(427,0,-89,22,65,15,Tarnish);
    G.block(420,0,-89,9,51,9,Ink);
    G.block(416,7,-89,6,18,6,Band);
    G.block(417,-12,-89,6,9,5,Scale);
    G.block(414,5,-107,8,26,9,Steel);
    G.block(414,-6,-117,9,19,5,Scale);
    for (float Sign : {-1.f,1.f})
    {
        G.block(416,40*Sign,2,21,13,89,Steel,0,0,2*Sign);
        G.block(406,41*Sign,6,6,7,54,Scale,0,0,2*Sign);
        stake(G,407,38*Sign,-35,9,-30*Sign);
        stake(G,407,38*Sign,33,9,31*Sign);
        G.block(436,28*Sign,77,18,17,11,Ink,18*Sign);
        G.block(432,30*Sign,79,14,12,7,Scale,18*Sign);
    }
    G.block(427,0,71,11,18,16,Steel);
    G.block(423,0,73,7,12,11,Tarnish);
    G.axle(419,0,73,6,6,Scale);
    G.disk(491,0,0,128,104,F.enamel);
    G.disk(491,-67,0,16,91,Ink);
    G.disk(491,-76,0,15,74,F.trim);
    G.disk(491,-85,0,11,62,F.shade);
    seam(Coil,486,-92,22,509,-92,-1,7,F.light,true);
    seam(Coil,509,-92,-1,477,-92,1,7,F.light,true);
    seam(Coil,477,-92,1,493,-92,-22,7,F.light,true);
    for (float S : {-1.f,1.f})
    {
        const float X=491+S*63;
        G.block(X,0,-1,19,122,141,Ink);
        G.block(X,0,-1,12,126,144,F.trim);
        screw(G,X,-65,-42,11,31*S);
        screw(G,X,-65,42,11,-27*S);
    }
    G.axle(411,0,0,36,89,F.enamel);
    for (int I=0; I<4; ++I)
        G.axle(394+I*8.f,0,0,4,92,I==2 ? F.light : F.trim,I==2);
    G.block(566,0,0,19,84,101,F.shade);
    G.axle(578,0,0,16,78,Band);
    G.axle(588,0,0,9,66,Ink);
    G.axle(594,0,0,8,31,F.light,true);
}

inline void tool(Brush* Parts,const FSockets& S,int Id)
{
    Pen G{Parts[Fixed]}, Accent{Parts[Bolt]};
    const FFinish F=finish(Id);
    const FTransform Frame(S.primaryFrame,S.support);
    if (Id!=13) haft(G,Id,F);
    switch (Id)
    {
        case 12: woodAxe(G); break;
        case 13: cinderSaber(G,Accent,F); break;
        case 14: rimePike(G,Accent,F); break;
        case 15: tollHammer(G,Accent,F); break;
    }
    if(!S.held) return;
    place(Parts[Fixed],0,Frame);
    place(Parts[Bolt],0,Frame);
    // On the reversible axe this independent group is the right glove.
    // The solid head and its fastenings all turn together on the haft.
    mitten(Parts[Id==12 ? Bolt : Fixed],FTransform(S.primaryFrame,S.grip),1.f);
    sleeve(Parts[Loop]);
}
}
