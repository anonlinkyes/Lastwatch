#pragma once

#include "LandscapeMesh.h"
#include "Canopy.h"
#include "LandscapeRegions.h"
#include "Road.h"
#include "Valley.h"

namespace Valley::VergeFlora
{
using V=FVector;
namespace Country=Watch::Regions;
namespace Trail=Watch::Road;
namespace Sites=Watch::Wild;

// The paint is sRGB in the low three bytes. The high bit tells the
// terrain uploader this triangle carries a local, rooted bend weight.
inline constexpr uint32 Rooted=0x80000000u;
inline constexpr float Turn=6.2831853f, Spiral=2.3999632f;

inline V direction(float T) { return V(FMath::Cos(T),FMath::Sin(T),0); }
inline V across(const V& D) { return V(-D.Y,D.X,0); }
inline V up(double H) { return V(0,0,H); }

// Trunk and leaf corners must feed the same phase to the wind material.
// Use the existing vertical bark grain projection on the entire tree.
inline FVector2D surfaceUV(ELayer Layer,bool Tree,const V& P,const FVector2D& DefaultUV)
{
    if (Tree) return FVector2D(P.X*.69+P.Y*.71,P.Z);
    if (Layer==Foliage || Layer==Tide) return FVector2D(P.X,P.Y);
    return DefaultUV;
}

struct FPaint
{
    uint32 Shadow,Blade,Sun,Spike,Petal,Light;
};

inline FPaint palette(Country::Biome Kind,float Sun)
{
    if (Kind==Country::Boreal) return {0x284c47,0x55746c,0x93b5a9,0xc8c3a4,0xbd3730,0xe6edf1};
    if (Kind==Country::Island) return {0x1a5136,0x539348,0xa6c452,0xeebb52,0xe97638,0xffea9a};
    if (Kind==Country::Desert) return {0x485f42,0x85945d,0xb4b869,0xe6ad56,0xe86231,0xffc453};
    if (Sun>.58f) return {0x526035,0x8e9f41,0xc5bc51,0xe5b559,0xf0b23e,0xffdd77};
    if (Sun<-.38f) return {0x264c32,0x477237,0x81a34e,0xb49e4e,0xb194d1,0xe2ccdf};
    return {0x384f2a,0x68893e,0x9dae49,0xd0a453,0xf0e4b4,0xfff7d9};
}

// A blade with a narrow base, bent knee and a tapering tip. The first
// pair of faces catches less light than the exposed edge.
inline void grass(FCanvasMesh& B,FRandomStream& R,const V& P,float H,float Spin,
                  const FPaint& C,int32 Count)
{
    for (int32 I=0;I<Count;++I)
    {
        const V D=direction(Spin+I*Spiral);
        const float L=H*R.FRandRange(.46f,1.1f);
        const V Out=D*(L*R.FRandRange(.32f,.98f));
        const V Rim=across(D)*R.FRandRange(.008f,.016f);
        const V Base=P+D*R.FRandRange(.004f,.045f)-up(.012);
        const V Arch=Base+Out*.32+up(.68*L);
        const V End=Base+Out+up(.91*L)+Rim*R.FRandRange(-1.8f,1.8f);
        const float Light=R.FRandRange(1.06f,1.34f);
        // Just a few solid blades in the foreground, with the fine
        // blades and seed heads coming from the curved sward below.
        // Keep the same seed sequence for subsequent planting sites.
        if (I>=Count/3) continue;
        B.Quad(Base-Rim*.42,Base+Rim*.42,Arch+Rim*.61,Arch-Rim*.61,I%3 ? C.Blade : C.Shadow);
        B.Face(Arch-Rim*.61,Arch+Rim*.61,End,I%4 ? C.Blade : C.Sun,V::UpVector,Light);
    }
}

// Two unequal folds down a blade-like leaf. A handful of wider leaves
// provides a different silhouette in the same patch as the fine grasses.
inline void leaf(FCanvasMesh& B,const V& P,const V& End,const V& Side,
                 uint32 Dark,uint32 Pale)
{
    const V Mid=P+(End-P)*.46;
    const V Rib=Mid+up(Side.Size()*.96);
    const V A=Mid+Side+up(Side.Size()*.51), D=Mid-Side*.82+up(Side.Size()*.38);
    B.Face(P,A,Rib,Dark);
    B.Face(Rib,A,End,Pale,V::UpVector,.91f);
    B.Face(P,Rib,D,Dark,V::UpVector,.84f);
    B.Face(Rib,End,D,Dark,V::UpVector,1.12f);
}

inline void rosette(FCanvasMesh& B,FRandomStream& R,const V& P,float H,float Spin,
                    const FPaint& C,Country::Biome Kind)
{
    const float Span=Kind==Country::Desert ? .092f : Kind==Country::Island ? .234f : .157f;
    for (int32 I=0;I<7;++I)
    {
        const V D=direction(Spin+I*Spiral);
        const float L=H*R.FRandRange(.73f,1.19f);
        const V Tip=P+D*(L*(.35+.094*I))+up(L*(1.-I*.113));
        if (I%2==0)
            leaf(B,P,Tip,across(D)*(L*.69*Span),I%4 ? C.Blade : C.Shadow,I%3 ? C.Sun : C.Blade);
    }
}

inline void bracken(FCanvasMesh& B,const V& P,float H,float Spin,const FPaint& C)
{
    // Paired leaflets shrink and turn forward along a bowed stem. The
    // terminal blade meets both halves of the last pair at the rachis.
    for (int32 Arm=0;Arm<3;++Arm)
    {
        const V D=direction(Spin+Arm*Spiral), W=across(D);
        const float Size=H*(1.41f-.16f*Arm);
        const auto Arch=[&](double T)
            { return P+D*(T*T*.87*Size)+up(Size*T*(1.49-.93*T)); };
        V Start=P;
        for (int32 I=1;I<=5;++I)
        {
            const double T=.18*I;
            const V Node=Arch(T);
            B.Quad(Start-W*.006,Start+W*.006,Node+W*.004,Node-W*.004,C.Blade);
            for (double S : {-1.,1.})
            {
                const double L=Size*(.23-.13*T);
                const V Tip=Node+(W*S+D*(.32+T*.37))*L+up(L*(.31-.14*T));
                const V Crest=Node+D*(.28*L)+up(.32*L);
                B.Face(Node,Crest,Tip,I<3 ? C.Shadow : C.Blade);
                B.Face(Node,Tip,Node-D*(.24*L)+up(.05*L),C.Blade,V::UpVector,1.17f);
            }
            Start=Node;
        }
        B.Face(Start-W*.019,Start+W*.019,Arch(1.08),C.Sun);
    }
}

inline void flowering(FCanvasMesh& B,const V& P,float H,float Spin,
                      const FPaint& C,bool bOat,bool bWinter)
{
    const V D=direction(Spin), W=across(D);
    const V Base=P-up(.012), Knee=P+D*(.12*H)+up(.72*H);
    const V Head=Knee+D*(.27*H)+up(.47*H);
    for (V Edge : {D*.005,W*.005})
    {
        B.Quad(Base-Edge,Base+Edge,Knee+Edge,Knee-Edge,C.Blade);
        B.Quad(Knee-Edge,Knee+Edge,Head+Edge*.58,Head-Edge*.58,bOat ? C.Spike : C.Blade);
    }
    for (int32 I=0;I<2;++I)
    {
        const V Stem=FMath::Lerp(Base,Knee,.43+I*.38);
        B.Face(Stem,Stem+W*((I ? -.54 : .51)*H)+up(.121*H),Stem+D*(.11*H)+up(.13*H),C.Sun);
    }
    if (bOat || bWinter)
    {
        for (int32 I=0;I<6;++I)
        {
            const V A=FMath::Lerp(Knee,Head,.33+.129*I);
            const V Side=direction(Spin+I*Spiral);
            const V Bunch=A+Side*(H*.11)+up(H*(bWinter ? .044 : .17));
            const V Wing=across(Side)*(bWinter ? .016 : .012);
            const V M=(A+Bunch)*.5+up(.009);
            B.Face(A,M-Wing,Bunch,bWinter ? C.Petal : C.Spike);
            B.Face(A,Bunch,M+Wing,bWinter ? C.Petal : C.Spike,V::UpVector,1.27f);
            if (bWinter) B.Face(M-Wing,M+Wing,Bunch,C.Light);
        }
        return;
    }
    const float Radius=FMath::Clamp(H*.22f,.029f,.061f);
    for (int32 I=0;I<6;++I)
    {
        const V Ray=direction(Spin+I*Turn/6);
        const V Tip=Head+Ray*Radius+up(Radius*(I%2 ? .41 : .22));
        const V Edge=across(Ray)*(.37*Radius), Fold=Tip-Ray*(.32*Radius);
        B.Face(Head,Fold-Edge,Tip,C.Petal);
        B.Face(Head,Tip,Fold+Edge,C.Light);
        B.Face(Head+up(.014),Head+Ray*(.33*Radius),Head+direction(Spin+(I+1)*Turn/6)*(.33*Radius),0xe7992a);
    }
}

inline float warmth(const V& P)
{
    return FMath::Sin(float(.89*P.X+.33*P.Y))*.65f+FMath::Cos(float(.31*P.X-1.67*P.Y))*.51f;
}

// Interleaved, wind-combed patches with seed heads clustered in the sun.
// The cards grow from their own soil, including the slanted gorge banks.
// All are below boot or calf height within the settlement.
inline void sward(FCanvasMesh& B,const V& P,float H,float Spin,const FPaint& C,
                  Country::Biome Kind,bool Bloom,bool Full,float Choice)
{
    const bool Snow=Kind==Country::Boreal;
    const bool Sand=Kind==Country::Desert;
    const bool Coast=Kind==Country::Island;
    const bool Herb=Choice<(Coast ? .69f : .34f);
    const double Heat=warmth(P);
    const bool Tall=P.X>53. || FMath::Abs(P.Y)>8.61;
    const double Size=H*(Tall ? 1.04 : .91)*(1.+.097*Heat);
    const int32 N=Full ? 3 : 2;
    for(int32 I=0;I<N;++I)
    {
        const V Forward=direction(Spin+I*1.883f);
        const V W=across(Forward);
        const double Twist=FMath::Sin(Spin+I*4.72);
        const double Length=Size*(1.16-.137*I);
        const bool Arch=Herb && !Snow && I!=1;
        const double Bow=Arch ? .61 : .23;
        const double Height=Arch ? .82 : 1.02;
        const double Spread=Arch ? .49 : .793;
        const V Root=P+Forward*(.068*Size)-up(.014);
        const V End=P+Forward*(Length*Bow)+up(Length*Height)+V(.086*Length,0,0);
        const V Bend=Arch ? up(.296*Length) : Forward*(-.103*Length);
        const uint32 Tone=Snow || (Sand && Heat>.08) ? C.Spike : C.Sun;
        const int32 Tile=Arch ? (Sand ? Leaves::Sage : Coast ? Leaves::Bramble : Leaves::Fern)
            : (I==1 && (Snow || Heat>.56)) ? Leaves::SeedHeads :
            (I==0 && Bloom && Full) ? Leaves::Flowers : Leaves::Grass;
        // Roll the faces upward to keep a little reflected light in
        // the shaded ground cover when viewed from the firing line.
        Leaves::frond(B,Tile,Root,End,W*(Spread*Length),Bend,
            Forward+up(Arch ? 1.3 : .61),Length*.087,
            I==1 ? C.Shadow : C.Blade,Tone,1.28f,Full || Arch ? 2 : 1,Twist*.53,I==0);
    }
}

inline void patch(FCanvasMesh& B,FRandomStream& R,const V& Base,float H,
                  Country::Biome Kind,bool Bloom,bool Full)
{
    const int32 First=B.Positions.Num();
    const float Spin=R.FRandRange(0,Turn);
    const FPaint C=palette(Kind,warmth(Base));
    const float Choice=R.FRand();
    if (Full && Choice<.156f && Kind==Country::Autumn) bracken(B,Base,H,Spin,C);
    else if (Choice<(Kind==Country::Island ? .69f : .34f)) rosette(B,R,Base,H,Spin,C,Kind);
    else grass(B,R,Base,H,Spin,C,Full ? 10 : 7);
    if (Bloom)
        flowering(B,Base,H,Spin,C,Choice>.42f,Kind==Country::Boreal);

    // Dark at the roots. Anchor each patch to its own bank, including
    // slopes above the road, before applying the shared wind in the shader.
    for (int32 I=First;I<B.Positions.Num();++I)
    {
        const float Lift=float(B.Positions[I].Z*.01-Base.Z);
        const float Light=.57f+.53f*FMath::Clamp(Lift/(H*.78f),0.f,1.f);
        auto& Paint=B.Colors[I];
        Paint.R*=Light; Paint.G*=Light; Paint.B*=Light;
        B.UV[I].Y=FMath::Clamp((Lift-.015f)*1.25f,0.f,.43f);
        if (I%3==0) B.Swatches[I/3]|=Rooted;
    }
    sward(B,Base,H,Spin,C,Kind,Bloom,Full,Choice);
}

inline bool room(const Sites::Layout& Map,const V& P)
{
    const Sites::Point Root{float(P.X),float(P.Y)};
    bool Free=true;
    Sites::Detail::obstacles(Map,[&](Sites::Point Site,float Radius)
    {
        Free &= Sites::Detail::distance2(Root,Site)>(Radius+.23f)*(Radius+.23f);
    });
    return Free;
}

inline void town(FCanvasMesh& B,uint32 Seed)
{
    const auto Kind=Country::biome(Seed);
    const auto Map=Sites::layout(Seed);
    FRandomStream R(int32(Seed^0x652aae3du));
    // Colonies spread from the untrodden side of each verge. Leave gaps
    // at the salvage sites, crossings and gate foundations.
    for (float Side : {-1.f,1.f})
        for (int32 I=0;I<42;++I)
        {
            const bool Outer=I%2==1;
            const float X=R.FRandRange(Outer ? -4.6f : 8.2f,35.7f);
            if (FMath::Abs(X-10)<1.62 || FMath::Abs(X-31)<1.16) continue;
            const float Y=Side*(Outer ? R.FRandRange(8.70f,10.75f) : R.FRandRange(2.69f,3.29f));
            const float H=R.FRandRange(.142f,Outer ? .27f : .208f)*(Kind==Country::Boreal ? .73f : 1.f);
            const bool Flower=R.FRand()<.53f;
            for (int32 J=0;J<5;++J)
            {
                const V P(X+R.FRandRange(-.57f,.57f),Y+R.FRandRange(-.24f,.24f),-.009);
                if (room(Map,P)) patch(B,R,P,H*(1.f-.126f*J),Kind,Flower && J<3,J==0);
            }
        }
}

inline bool bankFace(uint32 Color,Country::Biome Kind)
{
    // Sample the actual cut banks laid by RoadArt and LandscapeRegions,
    // avoiding the beach water, bridges, fallen tree and cliff faces.
    if (Kind==Country::Boreal) return Color==0xe1edf5 || Color==0xc4d6e7;
    if (Kind==Country::Island) return Color==0xf5dda8 || Color==0xefcd88;
    if (Kind==Country::Desert) return Color==0xe3a25b || Color==0xf7c575;
    return Color==0x927152 || Color==0x7a8046 || Color==0x60753b || Color==0x486040;
}

inline void banks(FCanvasMesh& B,uint32 Seed,int32 First)
{
    const auto Kind=Country::biome(Seed);
    const bool Autumn=Kind==Country::Autumn;
    FRandomStream R(int32(Seed^0xea0bd43u));
    const int32 Last=B.Swatches.Num();
    // Bound the density per metre and per bank so a tight bend or a
    // finely subdivided ledge cannot consume the rest of the valley.
    uint8 Occupied[2][90]{};
    for (int32 I=First;I<Last;++I)
    {
        if (!bankFace(B.Swatches[I],Kind) || B.Normals[I*3].Z<.72) continue;
        const V A=B.Positions[I*3]*.01, D=B.Positions[I*3+1]*.01, C=B.Positions[I*3+2]*.01;
        const V Mid=(A+D+C)/3.;
        if (Mid.X<53.4 || Mid.X>138.5 || Mid.Z<-.079 || Mid.Z>1.4) continue;
        const float Cover=FMath::Sin(float(1.47*Mid.X-.7*Mid.Y))+.6f*FMath::Sin(float(.36*Mid.X+Mid.Y));
        if (R.FRand()>(Autumn ? .69f : .212f)+Cover*(Autumn ? .25f : .091f)) continue;
        const int32 Count=Autumn ? (Cover>.63f ? 3 : 2) : 1;
        for (int32 J=0;J<Count;++J)
        {
            float U=R.FRand(), W=R.FRand();
            if (U+W>1.f) { U=1.f-U; W=1.f-W; }
            // Barycentric placement keeps the base on its exact triangle.
            const V Root=A+(D-A)*U+(C-A)*W;
            const float X=float(Root.X), Y=float(Root.Y)-Trail::center(X);
            const float Margin=FMath::Abs(Y)-Trail::width(X);
            if (Margin<-.315f || Margin>2.16f || Root.Z<-.058 || Root.Z>1.33) continue;
            if (Y>0 && FMath::Abs(X-Trail::SatchelX)<1.47f && Margin<.31f) continue;
            uint8& Plants=Occupied[Y>0 ? 1 : 0][FMath::Clamp(int32(X)-52,0,89)];
            if (Plants>=(Autumn ? 6 : 2)) continue;
            ++Plants;
            const bool Edge=Margin<.18f;
            const bool InShade=Margin>.56f;
            const float H=R.FRandRange(.143f,Edge ? .264f : InShade ? .566f : .42f)
                *(Kind==Country::Boreal ? .68f : 1.f);
            patch(B,R,Root-up(.014),H,Kind,R.FRand()<.226f+Cover*.125f,!Edge && J==0);
        }
    }
}
}
