#pragma once

#include "LandscapeMesh.h"
#include "Canopy.h"
#include "MailRun.h"

namespace Valley
{
namespace Trees
{
    constexpr float Turn = 6.28318530718f;
    constexpr float Spiral = 2.39996323f;

    // A curved road can carry the low branches of a tree over the
    // shoulder, even when its trunk clears the post by a metre. Check
    // the actual triangles of each plant or boulder, then translate the
    // entire object without changing the distribution further uphill.
    inline void ClearPost(FCanvasMesh& B,int32 First,float X,float Side)
    {
        double Shift=0.;
        for (const auto& Pair : Watch::MailRun::Stops)
            for (const float Site : Pair)
            {
                if (FMath::Abs(X-Site)>9.f) continue;
                const double Y=100.*(Watch::Road::center(Site)+Side*(Watch::Road::width(Site)+.6f));
                for (int32 K=First;K<B.Positions.Num();K+=3)
                {
                    const FVector& A=B.Positions[K];
                    const FVector& D=B.Positions[K+1];
                    const FVector& E=B.Positions[K+2];
                    if (FMath::Min3(A.Z,D.Z,E.Z)>225. || FMath::Max3(A.Z,D.Z,E.Z)<0. ||
                        FMath::Max3(A.X,D.X,E.X)<Site*100.-121. || FMath::Min3(A.X,D.X,E.X)>Site*100.+121.) continue;
                    const double Margin=FMath::Min3(Side*(A.Y-Y),Side*(D.Y-Y),Side*(E.Y-Y));
                    Shift=FMath::Max(Shift,109.-Margin);
                }
            }
        if (Shift>0.)
            for (int32 K=First;K<B.Positions.Num();++K) B.Positions[K].Y+=Shift*Side;
    }

    inline FVector Ray(float Angle)
    {
        float Sine, Cosine;
        FMath::SinCos(&Sine, &Cosine, Angle);
        return FVector(Cosine, Sine, 0);
    }

    // Taper around the actual branch axis. A consistently aligned cross
    // section lets successive lengths blend into a single bent trunk.
    inline void Limb(FCanvasMesh& B, const FVector& Start, const FVector& Tip,
                     float BaseWidth, float EndWidth, uint32 Bark, int32 Sides = 5)
    {
        const FVector Axis = (Tip-Start).GetSafeNormal();
        const FVector U = FVector::CrossProduct(Axis, FMath::Abs(Axis.X)<.91 ?
            FVector::ForwardVector : FVector::RightVector).GetSafeNormal();
        const FVector V = FVector::CrossProduct(Axis,U);
        FVector Edge = U;
        for (int32 J=1; J<=Sides; ++J)
        {
            const float A = Turn*J/Sides;
            const FVector Next = U*FMath::Cos(A) + V*FMath::Sin(A);
            B.Quad(Start+Edge*BaseWidth, Start+Next*BaseWidth, Tip+Next*EndWidth,
                   Tip+Edge*EndWidth, Bark, Edge+Next, B.Span(.69f,1.13f));
            Edge = Next;
        }
    }

    // Folded sprays have a light-catching crest, a dark underside and two
    // asymmetrical shoulders. The same construction scales down to leaves.
    inline void Spray(FCanvasMesh& B, const FVector& Start, const FVector& End,
                      const FVector& Wing, float Depth, uint32 Color, float Light)
    {
        const FVector Centre = Start+(End-Start)*.46f;
        const FVector Lift(0,0,Depth);
        const FVector Left = Centre+Wing;
        const FVector Right = Centre-Wing*.81f + (End-Start)*.11f;
        const FVector Crest = Centre+Lift;
        const FVector Shade = Centre-Lift*.42f;
        const FVector& Up = FVector::UpVector;
        B.Face(Start,Left,Crest,Color,Up,Light*.83f);
        B.Face(Crest,Left,End,Color,Up,Light*1.08f);
        B.Face(Start,Crest,Right,Color,Up,Light*.76f);
        B.Face(Crest,End,Right,Color,Up,Light);
        B.Face(Start,Left,Shade,Color,-Up,Light*.63f);
        B.Face(Shade,Left,End,Color,-Up,Light*.83f);
        B.Face(Start,Shade,Right,Color,-Up,Light*.55f);
        B.Face(Shade,End,Right,Color,-Up,Light*.76f);
    }

    inline FVector Rise(float H) { return FVector(0,0,H); }

    // The shared axis kinks twice below the crown. Branches use this
    // same interpolation so side shoots stay embedded in the wood.
    struct FSpine
    {
        FVector P[5];

        FVector At(float T) const
        {
            const int32 I=FMath::Clamp(int32(T*4),0,3);
            return FMath::Lerp(P[I],P[I+1],double(T*4-I));
        }

        void Draw(FCanvasMesh& B,float Thick,uint32 Color,int32 Sides) const
        {
            constexpr float Width[]={1.38f,.87f,.59f,.32f,.048f};
            for (int32 I=0;I<4;++I)
            {
                const FVector Shaft=P[I+1]-P[I];
                Limb(B,P[I]-Shaft*.031,P[I+1]+Shaft*.029,Thick*Width[I],
                     Thick*Width[I+1],Color,Sides);
            }
        }
    };

    inline void Buttress(FCanvasMesh& B,const FSpine& Wood,float Radius,uint32 Color)
    {
        const float A=B.Span(0,Turn);
        for (int32 I=0;I<6;++I)
        {
            const FVector D=Ray(A+Turn*(I/6.f)+B.Span(-.28f,.28f));
            const FVector Ankle=Wood.P[0]+D*(Radius*1.52)+Rise(.235f);
            const FVector Foot=Wood.P[0]+D*(Radius*B.Span(3.57f,6.7f));
            Limb(B,Wood.At(B.Span(.047f,.11f)),Ankle,Radius*.57f,Radius*.65f,Color,4);
            Limb(B,Ankle-D*(Radius*.35),Foot,Radius*.71f,.039f,Color,4);
        }
    }

    // The terrain stream is shared with the mail stops, boulders and
    // following trees. Use a private copy for fine detail and advance by
    // the original number of draws for this piece of the forest. Changing
    // the number of shoots can no longer move a later object.
    inline FRandomStream stream(FCanvasMesh& B,int32 Draws)
    {
        const FRandomStream Local=B.Random;
        for (int32 I=0;I<Draws;++I) B.Random.GetUnsignedInt();
        return Local;
    }

    // A branch has an arched woody spine, a twisted comb of paired
    // shoots and hanging tips that turn down on either side. Only the
    // exposed lower limbs near the road carry the third layer of needles.
    inline void Bough(FCanvasMesh& B,const FVector& P,const FVector& D,float L,
                      float Drop,float Wide,float Light,uint32 Base,uint32 Tip,
                      int32 Detail,int32 Fronds)
    {
        const int32 Steps=2+Detail;
        FRandomStream Local=stream(B,3+Steps*12);
        const FVector W(-D.Y,D.X,0);
        const FVector Axis=D*L+W*(L*Local.FRandRange(-.13f,.13f))-Rise(Drop);
        const FVector Top=Rise(L*Local.FRandRange(.051f,.176f))+W*(L*Local.FRandRange(-.09f,.095f));
        const FVector Up=(FVector::UpVector+D*(Drop/L+.08)).GetSafeNormal();
        const double Fold=Wide*Local.FRandRange(.38f,.79f);
        const double Roll=Local.FRandRange(-.7f,.7f);
        const int32 Pattern=Local.RandRange(Leaves::Fir,Leaves::Spruce);
        const FVector Wing=W*(Wide*Local.FRandRange(1.05f,1.44f));
        Leaves::frond(B,Pattern,P,P+Axis,Wing,Top,Up,Fold,Base,Tip,Light*1.21f,Steps,Roll,Roll<0.);
        if (Fronds>0)
        {
            const double Side=Roll>.0 ? 1. : -1.;
            const FVector Origin=P+Axis*.19+Top*.6156;
            const FVector End=P+Axis*.83+Wing*(Side*.46)-Rise(L*.219f);
            Leaves::frond(B,Leaves::Hemlock,Origin,End,(W*.61+D*.29)*Wide,
                Rise(.039f*L),Up+W*(Side*.67),Fold*.5,Base,Tip,Light*.98f,2,-Roll);
        }
        if (Fronds<2) return;
        for (double Side : {-1.,1.})
        {
            const double T=Side>0 ? .43 : .57;
            const FVector Fork=P+Axis*T+Top*(4*T*(1.-T));
            const FVector Point=Fork+Axis*.28+Wing*(Side*.71)-Rise(.21f*L);
            const FVector Width=(W*.42-D*(Side*.64))*Wide;
            Leaves::frond(B,Leaves::Spruce,Fork,Point,Width,Axis*.026,Up+W*Side,
                Fold*.36,Base,Tip,Light*1.19f,2,Roll*.61,Side<0.);
        }
    }

    inline void Spruce(FCanvasMesh& B,float X,float Y,float H,int32 Detail,float BankSide=0.f)
    {
        // Detail levels correspond to a backdrop, an exposed mid-distance
        // tree or a walk-up specimen. All three retain the bent leader and
        // staggered branching right up to the tip.
        const float Phase=B.Span(0,Turn);
        const FVector Foot(X,Y,-.067f);
        const FVector Pull=Ray(Phase)*H*B.Span(.028f,.092f);
        const FSpine Wood{{Foot,Foot+Rise(.25f*H)+Pull*.09,
            Foot+Rise(.50f*H)+Pull*.29+Ray(Phase+1.8f)*(.011*H),
            Foot+Rise(.75f*H)+Pull*.69,Foot+Rise(.995f*H)+Pull}};
        const float Girth=H*B.Span(.012f,.019f);
        Wood.Draw(B,Girth,0x51312a,4+Detail);
        if (Detail==2) Buttress(B,Wood,Girth,0x67402f);
        const float Radius=FMath::Min(3.12f,H*B.Span(.181f,.248f));
        const float Start=B.Span(.138f,.249f);
        const int32 Race=B.Random.RandRange(0,3);
        constexpr uint32 Shade[]={0x204435,0x204344,0x263e39,0x354a30};
        constexpr uint32 Middle[]={0x376540,0x33675e,0x305e53,0x4b713e};
        constexpr uint32 Fresh[]={0x669046,0x5a9180,0x5e8764,0x849c4e};
        const int32 Branches=Detail==0 ? 43 : Detail==1 ? 61 : 79;
        const float Lopsided=B.Span(.09f,.21f);
        for (int32 I=0;I<Branches;++I)
        {
            const float Age=(I+B.Span(.04f,.86f))/Branches;
            const float A=Phase+I*Spiral+B.Span(-.37f,.37f);
            const FVector D=Ray(A);
            const float T=Start+(.982f-Start)*Age;
            const FVector Base=Wood.At(T);
            const float Shape=FMath::Pow(1.f-Age,.646f)*(.85f+.15f*FMath::Min(1.f,Age*9));
            const float L=Radius*(.065f+.97f*Shape)*B.Span(.72f,1.18f)*
                          (1.f+Lopsided*FMath::Cos(A-Phase)+.074f*FMath::Sin(20*Age));
            const float Drop=(.31f-.32f*Age+B.Span(-.11f,.102f))*L-H*(.006f+.015f*Age*Age);
            const float Light=(.77f+.44f*Age)*B.Span(.84f,1.15f);
            if (Detail && I%(Detail==2 ? 3 : 7)==0 && Age<.78f)
            {
                const FVector Knob=Base+D*(L*.71)-Rise(Drop*.66f);
                Limb(B,Base,Knob,Girth*.27f,.014f,0x67402f,3);
            }
            const uint32 Body=Age<.34f || I%6==0 ? Shade[Race] : Middle[Race];
            const uint32 Young=Age>.61f || I%5==0 ? Fresh[Race] : Middle[Race];
            const bool Close=BankSide!=0.f && D.Y*BankSide<-.09 && T<.64f;
            const int32 Fronds=Close ? 3 : Detail && I%3==0 ? 1 : 0;
            Bough(B,Base,D,L,Drop,L*B.Span(.302f,.402f),Light,Body,Young,Detail,Fronds);
            // Short down-swept older needles fill part of the gap between
            // boughs. They grow from the trunk and meet just under the keel.
            if (I%(Detail ? 3 : 2))
            {
                const FVector Across(-D.Y,D.X,0);
                const float Inner=FMath::Min(.112f*H,L*.62f);
                const FVector End=Base+D*(Inner*1.19)-Rise(Inner*(.82f+.11f*FMath::Cos(A)));
                const FVector Shoulder=Base+D*(L*.12)-Rise(Inner*.55f);
                B.Face(Base,Shoulder+Across*(Inner*.72),End,Body,D+Across,Light*.89f);
                B.Face(Base,Shoulder-Across*(Inner*.62),End,Body,D-Across,Light*.72f);
            }
        }
        // A crooked spire finishes with short young shoots. No empty pole
        // or disconnected star above the last branch.
        for (int32 I=0;I<6;++I)
        {
            const FVector D=Ray(Phase+I*Spiral);
            const FVector P=Wood.At(.925f+.011f*I);
            const FVector Q=Wood.At(.971f+.006f*I)+D*(H*(.019f-.0021f*I));
            const FVector Wing(-D.Y*H*.008,D.X*H*.008,0);
            B.Face(P-Wing,P+Wing,Q,Fresh[Race],D,.95f);
        }
    }

    struct FLeaves
    {
        uint32 Deep, Middle, Top, Edge;
    };

    constexpr FLeaves Aspen{0x99512b,0xe58b23,0xffbf35,0xffdf6d};
    constexpr FLeaves Maple{0x7c342f,0xb84621,0xf47425,0xffb345};
    constexpr FLeaves Birch{0x756528,0xb88824,0xeeb333,0xffde7a};
    constexpr FLeaves Hazel{0x324631,0x556a30,0x92a63a,0xc9c958};

    // A twig fans outward into one arching top and a pair of oblique
    // side sprays. Vary the planes to keep gaps between the leaves from
    // a low viewing angle. Each spray starts inside the crown.
    inline void LeafGroup(FCanvasMesh& B,const FVector& Centre,float Radius,float Height,
                          const FLeaves& Palette,float Bright,int32 Detail,float Tilt)
    {
        const int32 Corners=Detail==0 ? 5 : Detail==1 ? 6 : 8;
        FRandomStream Local=stream(B,1+3*Corners+(Detail==0 ? 0 : Detail==1 ? 9 : 24));
        const bool Shrub=Palette.Middle==Hazel.Middle;
        const bool Flame=Palette.Middle==Maple.Middle;
        const int32 Tile=Shrub ? Leaves::Bramble : Flame ? Leaves::Maple : Leaves::Birch;
        const float Spin=Tilt+Local.FRandRange(-.56f,.56f);
        const int32 Fans=Detail==2 ? 4 : 3;
        for (int32 I=0;I<Fans;++I)
        {
            const float A=Spin+I*Spiral+Local.FRandRange(-.32f,.32f);
            const FVector D=Ray(A), W(-D.Y,D.X,0);
            const float S=I==0 ? 1.05f : Local.FRandRange(.74f,1.13f);
            const float TipHeight=(I==0 ? .82f : I==1 ? -.71f : I==2 ? .46f : -.18f)*Height;
            const float Arc=Height*Local.FRandRange(.2f,.67f);
            const FVector From=Centre-D*(Radius*.64)-Rise(.37f*Height);
            const FVector To=Centre+D*(Radius*S*1.41)+Rise(TipHeight);
            const FVector Crest=Rise(Arc)+W*(Radius*Local.FRandRange(-.22f,.22f));
            const FVector Wing=W*(Radius*Local.FRandRange(.67f,1.12f));
            const FVector Up=FVector::UpVector+D*.47+W*Local.FRandRange(-.65f,.64f);
            const bool Young=I==0 || I==2;
            const float Sun=Bright*Local.FRandRange(.86f,1.17f)*(Young ? 1.27f : .99f);
            Leaves::frond(B,Tile,From,To,Wing,Crest,Up,Height*.49,
                Young ? Palette.Middle : Palette.Deep,Young ? Palette.Top : Palette.Middle,
                Sun,Detail==2 ? 2 : 1,Local.FRandRange(-1.14f,1.14f),I%2==0);
        }
        if (Detail==2 && Radius>.21f)
        {
            // One thin shoot hangs below the crown with the individual
            // leaf stems exposed against the sky. Its foot intersects
            // the middle of the larger spray.
            const FVector D=Ray(Spin+1.07f), W(-D.Y,D.X,0);
            Leaves::frond(B,Flame ? Leaves::Spray : Tile,Centre,Centre+D*Radius-Rise(Height*1.39f),
                W*(Radius*.71),D*(Radius*.29),D,.16*Height,
                Palette.Middle,Palette.Edge,Bright*1.08f,2,.47);
        }
    }

    inline void Tuft(FCanvasMesh& B, const FVector& Centre, float Size,
                     const FLeaves& Palette,float Light,int32 Shoots)
    {
        const int32 Detail=Shoots<4 ? 0 : Shoots<9 ? 1 : 2;
        const int32 Number=Shoots<=4 ? 3 : Shoots<=7 ? 4 : Shoots<=10 ? 5 : 7;
        const float Spin=B.Span(0,Turn);
        const float SizeFactor=Shoots<4 ? .64f : Shoots<10 ? .568f : .51f;
        for (int32 I=0;I<Number;++I)
        {
            const float A=Spin+I*Spiral+B.Span(-.24f,.24f);
            const float Lift=I ? B.Span(-.51f,.51f) : .124f;
            const float Radius=Size*SizeFactor*(I ? B.Span(.68f,1.22f) : 1.28f);
            const FVector P=Centre+Ray(A)*(I ? Size*B.Span(.34f,.86f) : 0.f)+Rise(Size*Lift);
            const float Lit=Light*(1.f+.225f*Lift)*B.Span(.83f,1.17f);
            LeafGroup(B,P,Radius,Radius*B.Span(.61f,.89f),Palette,Lit,Detail,A);
        }
    }

    inline void Hardwood(FCanvasMesh& B,float X,float Y,float H,
                         const FLeaves& Palette,bool bSilver,bool bNear)
    {
        const bool Hero=bNear && X< -8.f && FMath::Abs(Y)<1.f;
        const uint32 Bark=bSilver ? 0xd6bd94 : 0x67412d;
        const float Thick=H*(bSilver ? .018f : Hero ? .034f : .029f);
        const float Spread=FMath::Min(2.58f,H*(bSilver ? .176f : .269f));
        const float Phase=B.Span(0,Turn);
        const FVector Foot(X,Y,-.094f), Wind=Ray(Phase)*(H*.062f);
        const FVector Bow=Ray(Phase-1.1f)*(H*.043f);
        const FSpine Wood{{Foot,Foot+Rise(.229f*H)+Bow*.72,
            Foot+Rise(.453f*H)+Wind*.55-Bow*.27,Foot+Rise(.694f*H)+Wind*.72+Bow*.31,
            Foot+Rise(.92f*H)+Wind}};
        Wood.Draw(B,Thick,Bark,bNear ? 8 : 5);
        if (bNear)
        {
            Buttress(B,Wood,Thick,Bark);
            for (int32 I=0;I<(bSilver ? 23 : 12);++I)
            {
                const float T=B.Span(.033f,.418f);
                const FVector D=Ray(Phase+I*Spiral), Tangent(-D.Y,D.X,0);
                const FVector Spot=Wood.At(T)+D*(Thick*(1.3f-1.7f*T));
                const FVector Band=Tangent*(Thick*B.Span(.26f,.71f));
                const FVector Cut=Spot+Rise(B.Span(.027f,.071f));
                B.Face(Spot-Band,Spot+Band,Cut,0x533631,D);
                if (I%4==0)
                {
                    const FVector Knot=Wood.At(T)+D*(Thick*1.62f)+Rise(.154f);
                    Limb(B,Wood.At(T),Knot,.062f,.032f,0x67412d,5);
                }
            }
        }
        // One side forks lower than the other. Each large bough turns at
        // the elbow and subdivides again before the crown starts.
        const int32 Arms=Hero ? 11 : bNear ? 9 : 6;
        for (int32 J=0;J<Arms;++J)
        {
            const float T=(J+.27f)/Arms;
            const float A=Phase+J*Spiral+B.Span(-.212f,.212f);
            const FVector D=Ray(A), W(-D.Y,D.X,0);
            const float Length=Spread*(1.134f-.42f*T)*B.Span(.71f,1.17f);
            const float Climb=H*B.Span(.124f,.226f);
            const FVector Origin=Wood.At(.303f+T*.552f);
            const FVector Elbow=Origin+D*(Length*.37)+W*(Length*B.Span(-.21f,.13f))+Rise(Climb*.31f);
            const FVector Fork=Elbow+D*(Length*.34)+Rise(Climb*.47f);
            const FVector Crown=Origin+D*Length+Rise(Climb);
            const float Radius=Spread*B.Span(.369f,.559f)*(1.f-.17f*T)*(Hero ? 1.14f : 1.f);
            const float Size=Thick*(.54f-.221f*T);
            const float Sun=(.91f+.25f*T)*B.Span(.89f,1.12f);
            Limb(B,Origin,Elbow+(Elbow-Origin)*.05,Size,Size*.73f,Bark,5);
            Limb(B,Elbow,Fork+(Fork-Elbow)*.05,Size*.76f,Size*.49f,Bark,4);
            Limb(B,Fork,Crown,Size*.46f,.018f,Bark,4);
            Tuft(B,Crown,Radius,Palette,Sun,Hero ? 13 : bNear ? 10 : 3);
            if (Hero && J%3!=2)
            {
                // Higher small twigs fork back into the open space on
                // the inside of the crown. Keep the lower crotch visible.
                const FRandomStream Before=B.Random;
                const FVector Top=Elbow+W*((J%2 ? .26 : -.21)*Radius)+Rise(1.08f*Climb);
                const FVector Bend=FMath::Lerp(Elbow,Top,.46)+D*(Length*.17);
                Limb(B,Elbow,Bend,Size*.54f,Size*.26f,Bark,4);
                Limb(B,Bend,Top,Size*.27f,.014f,Bark,3);
                Tuft(B,Top,Radius*.76f,Palette,Sun*.95f,9);
                B.Random=Before;
            }
            if (J%4==2) continue;
            const int32 Forks=bNear && J%3!=1 ? 2 : 1;
            for (int32 I=0;I<Forks;++I)
            {
                const FVector Out=W*(I ? -1. : 1.);
                const FVector Knot=I ? Elbow : Fork;
                const FVector Side=Knot+Out*(Radius*B.Span(.67f,1.27f))+D*(Length*B.Span(.14f,.51f));
                const FVector Tip=Side+Rise(Climb*B.Span(.071f,.61f));
                const FVector Joint=FMath::Lerp(Knot,Tip,.46)+Rise(.13f);
                Limb(B,Knot,Joint,.41f*Size,.28f*Size,Bark,4);
                Limb(B,Joint,Tip,.31f*Size,.012f,Bark,3);
                Tuft(B,Tip,Radius*B.Span(.63f,.94f),Palette,Sun*B.Span(.76f,1.11f),Hero ? 9 : bNear ? 6 : 2);
                if (Hero)
                {
                    const FVector Bud=Joint+Out*(.64*Radius)-D*(.34*Radius)+Rise(B.Span(-.22f,.552f));
                    Limb(B,Joint,Bud,.025f,.008f,Bark,3);
                    Tuft(B,Bud,.438f*Radius,Palette,Sun,6);
                }
            }
        }
        Tuft(B,Wood.P[4],Spread*.39f,Palette,1.12f,Hero ? 11 : bNear ? 8 : 3);
    }

    inline void Shrub(FCanvasMesh& B,float X,float Y,float H,const FLeaves& Palette)
    {
        const FVector Root(X,Y,-.05f);
        const float Spin=B.Span(0,Turn);
        for (int32 I=0; I<4; ++I)
        {
            const FVector Dir=Ray(Spin+I*Spiral);
            const FVector Bud=Root+Dir*(I==0?.08f:.41f)*H+FVector(0,0,H*B.Span(.52f,.89f));
            Limb(B,Root,Bud,H*.031f,.012f,0x644328,4);
            Tuft(B,Bud,H*.39f,Palette,B.Span(.86f,1.19f),4);
        }
        for (int32 I=0; I<9; ++I)
        {
            const FVector Dir=Ray(Spin+I*Spiral);
            const FVector Side(-Dir.Y,Dir.X,0);
            const FVector Tip=Root+Dir*(H*B.Span(.36f,.74f))+FVector(0,0,H*B.Span(.16f,.59f));
            Spray(B,Root,Tip,Side*(H*.113f),H*.116f,Hazel.Middle,B.Span(.8f,1.23f));
        }
    }
}

inline void Forest(FCanvasMesh& B,bool WestStreet=false)
{
    using namespace Trees;
    // The closest trees stand between the gables. Keep lamps, the market,
    // watchtower and the open sightline through the arch free of foliage.
    Hardwood(B,WestStreet ? -42.f:-9.8f,.25f,8.1f,Maple,false,true);
    for (int32 Side : {-1,1})
    {
        const float S=float(Side);
        // The market ring and all alleys into it must stay clear. Keep
        // the tree heights and species, with the trunks behind the rail.
        Hardwood(B,WestStreet?-27.f:-5.25f,WestStreet ? S*32.6f : Side>0?19.4f:14.54f*S,
                 7.6f,Side<0?Aspen:Maple,true,true);
        Hardwood(B,WestStreet?-35.f:7.74f,(WestStreet ? 31.8f:14.33f)*S,7.71f,Side<0?Birch:Maple,true,true);
        Hardwood(B,WestStreet?-15.6f:17.29f,(WestStreet ? 31.6f:15.48f)*S,Side>0?9.68f:7.6f,Side>0?Aspen:Maple,false,true);
        Hardwood(B,WestStreet?34.7f:28.98f,(WestStreet ? 22.1f:15.36f)*S,Side<0?11.7f:8.6f,Side<0?Aspen:Maple,false,true);
        Spruce(B,WestStreet?33.5f:26.88f,(WestStreet ? 25.4f:14.56f)*S,Side>0?10.12f:6.19f,2);
        Spruce(B,33.4f,14.76f*S,Side>0?8.44f:11.16f,2);
        Spruce(B,36.31f,13.47f*S,6.37f,2);
        Hardwood(B,39.54f,15.72f*S,8.72f,Birch,true,true);
        Spruce(B,44.31f,14.82f*S,Side>0?10.7f:8.4f,2);

        // Stagger the tree line behind the cottages. A sparser outer row
        // leaves gaps to see the high peaks and the glow of the sky.
        for (int32 I=0; I<26; ++I)
        {
            const float X=-17.4f+I*2.96f+B.Span(-.9f,.9f);
            const float Y=S*B.Span(24.5f,33.1f);
            Spruce(B,X,Y+(WestStreet && X<33.f?S*9.5f:0),B.Span(7.11f,16.4f),0);
        }
        for (int32 I=0; I<13; ++I)
        {
            const float X=-13.4f+I*5.63f+B.Span(-1.f,1.f);
            const float Y=S*B.Span(20.48f,23.65f);
            if (Side<0 && FMath::Abs(X-19.25f)<3.7f) continue;
            const float Line=Y+(WestStreet && X<33.f ? 11.5f*S:0.f);
            if (I%3==0) Hardwood(B,X,Line,B.Span(7,12),I%2==0?Aspen:Maple,false,false);
            else Spruce(B,X,Line,B.Span(7.23f,13.74f),1);
        }
        for (int32 I=0; I<7; ++I)
        {
            const float X=31.f+I*3.82f;
            const float Y=S*B.Span(15.93f,19.8f);
            Spruce(B,WestStreet && I==0 ? 33.4f:X,Y,B.Span(6.1f,12.8f),1);
        }
        for (int32 I=0; I<23; ++I)
        {
            const float X=-5.65f+I*2.12f+B.Span(-.41f,.41f);
            if (Side<0 && X>-.22f && X<8.f) continue;
            const float H=B.Span(.62f,1.51f);
            const float Y=S*(11.58f+H*.79f+B.Span(.1f,.45f));
            const float Line=WestStreet && X<32.f ? Y+S*18.7f :
                (Side>0 && X< -2.59f)?18.2f:Y;
            Shrub(B,X,Line,H,I%5==0?Maple:(I%7==0?Aspen:Hazel));
        }
    }
    for (int32 I=0; I<14; ++I)
        Spruce(B,B.Span(-23,-17)-(WestStreet?24.f:0.f),-21.f+I*3.22f,B.Span(7,15),1);
}
}
