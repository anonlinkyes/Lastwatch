#include "RoadArt.h"
#include "LandscapeMesh.h"
#include "LandscapeRegions.h"
#include "Forest.h"
#include "VergeFlora.h"

namespace Watch::Road
{
namespace Gorge
{
    using Mesh = Valley::FCanvasMesh;
    namespace Pine = Valley::Trees;
    using V = FVector;
    using Rot = FRotator;
    constexpr uint32 Char = 0x30262b, Beam = 0x58372e, Fir = 0x92532f, Split = 0xc78648;
    constexpr uint32 Board = 0x946344, Charcoal = 0x3b3841, Zinc = 0x55687a, Pale = 0xb4ada0;
    constexpr uint32 Black = 0x202532, Blue = 0x204658, Red = 0xa53526, Orange = 0xf35922;
    constexpr uint32 Rust = 0x864632, Brass = 0xd89a54, Enamel = 0xffe4b2, Wick = 0xffc04f;
    constexpr uint32 Vein = 0x2aabbe, Ice = 0x80fff1, White = 0xc2ffff, Moss = 0x60753b;
    constexpr uint32 Crust = 0x463b42, Clay = 0xa67d5b, Gravel = 0x83604f, Bog = 0x486040;
    constexpr uint32 Gold = 0xf4b759, Bronze = 0xb56a39, Ink = 0x26232a;

    void stroke(Brush& Art, const V& A, const V& B, float Size, uint32 Rgb, bool bLit = false)
    {
        const V Mid = (A+B)*.5, Axis = B-A;
        const Rot Turn = Axis.Rotation();
        Art.box(float(Mid.X),float(Mid.Y),float(Mid.Z),float(Axis.Size())+.176f*Size,Size,Size,
                Rgb,float(Turn.Yaw),float(Turn.Pitch),0,bLit);
    }

    void hoop(Brush& Art, float X, float Y, float Z, float Radius, float Gauge, uint32 Tint)
    {
        for (int32 I = 0; I < 18; ++I)
        {
            const float A = I*UE_PI/9.f, B = (I+1)*UE_PI/9.f;
            stroke(Art,V(X,Y+Radius*FMath::Cos(A),Z+Radius*FMath::Sin(A)),
                   V(X,Y+Radius*FMath::Cos(B),Z+Radius*FMath::Sin(B)),Gauge,Tint);
        }
    }

    // The walk surface stays flat. The bank, gully and both skyline ridges
    // share the same section boundaries so the camera can see between trees
    // without ever looking through the underside of the world.
    constexpr int32 Bands = 18;
    float margin(float X, int32 Band)
    {
        constexpr float Lateral[Bands] = {0,.54f,.79f,1.14f,1.68f,0,.77f,1.65f,2.83f,4.57f,
                                         6.8f,9.4f,12.7f,16.2f,20.5f,26.6f,33.4f,46.f};
        return Lateral[Band] + (Band >= 5 ? width(X) : 0.f);
    }

    float height(float X, float S, int32 Band)
    {
        constexpr float Hill[Bands] = {0,0,0,0,0,.046f,.24f,.55f,1.28f,2.41f,3.62f,5.6f,
            9.f,10.f,8.2f,15.7f,23.8f,31.f};
        const float Rear = 18.f*ramp(X,147.f,168.f);
        const float Approach = ramp(X,45.f,57.f);
        const float Floor = -.045f+.052f*ramp(X,40.f,45.5f)-.013f*ramp(X,47.f,55.f);
        if (Band <= 4) return Floor + Rear;
        const float Fold = X+.82f*Band+S*1.46f;
        const float Strata = .81f+.22f*FMath::Sin(.36f*Fold)+.24f*FMath::Cos(.125f*Fold+S*4.5f)
            +.12f*FMath::Cos(1.63f*Fold)+.09f*FMath::Sin(.83f*Fold);
        float Rock = Hill[Band]*FMath::Max(.26f,Strata);
        if (Band>11)
        {
            // These farther ridges stand several times taller than the
            // roadside stone. Broaden their folds to match their scale,
            // then let the top edge run down behind the end of the gorge.
            const float Spur=.792f+.192f*FMath::Sin(.127f*Fold+S*1.13f)
                +.169f*FMath::Cos(.067f*Fold+S*3.8f)+.067f*FMath::Sin(.381f*Fold)
                +.019f*FMath::Cos(.803f*Fold);
            const float Taper=1.f-.967f*ramp(X,138.f,173.5f);
            Rock=FMath::Lerp(Rock,Hill[Band]*Spur*Taper,ramp(float(Band),11.f,14.f));
            if (X>48.f)
            {
                const float Y=center(X)+S*margin(X,Band);
                const float Offset=FMath::Abs(Y/(X-6.f)+.17f);
                const float Pass=1.f-ramp(Offset,.124f,.293f);
                const float Ceiling=1.f+.177f*(X-10.f);
                const float Ridge=Rock+Rear;
                const float Lower=Ceiling*Ridge/FMath::Sqrt(Ceiling*Ceiling+Ridge*Ridge);
                Rock=FMath::Lerp(Rock,Lower-Rear,Pass*ramp(X,48.f,55.f));
            }
        }
        const float Vista = S > 0 ? ramp(X,59.f,69.f)*(1.f-ramp(X,77.f,86.f)) : 0.f;
        const float Dip = Band > 6 && Band < 12 ? Vista : 0.f;
        const float Profile = Rock*(1.f-Dip)-(.94f+.11f*(Band-7))*Dip;
        return Floor + Rear + Approach*Profile;
    }

    void profile(Mesh& Ground, float S)
    {
        V Prior[Bands];
        constexpr uint32 Tints[Bands] = {Clay,0x967254,Gravel,0xac835e,0x927152,0x7a8046,
            Moss,Bog,0x446046,0x415446,0x46504b,0x556065,0x394d54,0x364e57,0x475969,
            0x617186,0x8296a5,0xb1c1c9};
        for (int32 Row = 0; Row <= 190; ++Row)
        {
            const float X = Finish+Row*.75f;
            V Next[Bands];
            for (int32 I = 0; I < Bands; ++I)
            {
                const float Ruffle = I == 0 ? 0.f : I <= 5 ? .071f : I < 10 ? .23f : .74f;
                const float L = margin(X,I)+Ruffle*FMath::Sin(1.3f*Row+3.1f*I+S);
                Next[I] = V(X,center(X)+S*L,height(X,S,I));
                if (!Row || !I) continue;
                const float Lift = float(Next[I].Z+Prior[I].Z)*.5f;
                const uint32 Tint = Lift > 23.f ? 0xe5ecdf : Tints[I-1];
                const float Light = Ground.Span(.93f,1.065f);
                const int32 First = Ground.Positions.Num();
                Ground.Quad(Prior[I-1],Prior[I],Next[I],Next[I-1],Tint,V::UpVector,Light);
                if (X > 134 && I < 9)
                    for (int32 K = First; K < Ground.Positions.Num(); ++K)
                    {
                        const V D = Ground.Positions[K]*.01-V(141.25,0,0);
                        const float A = float(FMath::Atan2(D.Y,D.X));
                        const float R = 3.63f+.58f*FMath::Sin(A*5)+.53f*FMath::Cos(A*9);
                        Ground.Colors[K] = FMath::Lerp(FLinearColor(.056f,.043f,.043f),Ground.Colors[K],
                            ramp(float(D.Size()),R-1.1f,R+1.02f));
                    }
            }
            for (int32 I = 0; I < Bands; ++I) Prior[I] = Next[I];
        }
    }

    // Flat facets on a skewed, moss-capped outcrop. Larger versions are
    // the vertical granite ribs at the turns of the gorge.
    void crag(Mesh& Ground, const V& Base, float Radius, float Height, uint32 Face, uint32 Top)
    {
        constexpr int32 Corners = 7;
        V Toes[Corners], Edges[Corners], Caps[Corners];
        const float Spin = Ground.Span(0,Pine::Turn);
        const V Lean = Pine::Ray(Spin)*(.26*Radius);
        const V Peak = Base+Lean+V(0,0,Height);
        for (int32 I = 0; I < Corners; ++I)
        {
            const V Ray = Pine::Ray(Spin+I*Pine::Turn/Corners)*Radius;
            Toes[I] = Base+Ray*Ground.Span(.93f,1.28f)-V(0,0,.45*Height);
            Edges[I] = Base+Ray*Ground.Span(.75f,1.06f)+V(0,0,Height*Ground.Span(.49f,.75f));
            Caps[I] = Peak+Ray*Ground.Span(.35f,.74f)-V(0,0,Height*Ground.Span(.045f,.18f));
        }
        for (int32 I = 0; I < Corners; ++I)
        {
            const int32 J = (I+1)%Corners;
            const V Out = (Edges[I]+Edges[J])*.5-Base;
            const int32 First=Ground.Positions.Num();
            Ground.Quad(Toes[I],Toes[J],Edges[J],Edges[I],Face,Out,Ground.Span(.61f,.94f));
            Ground.Quad(Edges[I],Edges[J],Caps[J],Caps[I],Face,Out,Ground.Span(.87f,1.24f));
            Ground.Face(Caps[I],Caps[J],Peak,Top,V::UpVector,Ground.Span(.89f,1.19f));
            if (Height<2. || Radius<1.) continue;

            // Follow the rock bed over the change in slope. Dark water
            // stains vary with world height and run into a pale upper seam.
            for (int32 K=First;K<Ground.Positions.Num();++K)
            {
                const V N=Ground.Normals[K],P=Ground.Positions[K]*.01;
                const float Lift=float((P.Z-Base.Z)/Height);
                const float Striation=float(FMath::Cos(.71*P.X-.61*P.Y+2.3*P.Z));
                const float Value=.68f+.36f*Lift+.18f*Striation;
                FLinearColor& Pigment=Ground.Colors[K];
                Pigment.R*=Value;
                Pigment.G*=Value+.026f;
                Pigment.B*=Value+.058f;
                if (FMath::Abs(N.Z)<.68)
                    Ground.UV[K]=FVector2D(FMath::Abs(N.X)>FMath::Abs(N.Y) ? P.Y : P.X,
                        P.Z+.105*P.Y);
            }
            const V A=Toes[I], C=Edges[J], D=Edges[I];
            const V Normal=V::CrossProduct(C-A,D-A).GetSafeNormal();
            const V Lift=Normal*((Normal|Out)>0 ? .013 : -.013);
            const double Cut=.51+.12*FMath::Sin(I*3.02+Base.X);
            const V Near=FMath::Lerp(A,D,Cut)+Lift;
            const V Far=FMath::Lerp(A,C,Cut+.037)+Lift;
            const V UpperLip=FMath::Lerp(A,D,Cut+.029)+Lift;
            Ground.Face(Near,UpperLip,Far,I%2 ? Zinc : 0x758087,Out,.81f);
            const V Crack=FMath::Lerp(D,C,.21)+Lift;
            const V Knee=FMath::Lerp(A,C,Cut+.25)+Lift;
            Ground.Face(Crack,Knee,FMath::Lerp(Crack,C,.039),0x24323a,Out,.76f);
            Ground.Face(Knee,Far,FMath::Lerp(Knee,D,.061),0x233142,Out,.84f);
            if (Top==Moss || Top==Bog || Top==0x486237 || Top==0x4c6039)
            {
                // A tuft growing out of the joint drapes over the lip.
                const V Root=FMath::Lerp(Caps[I],Caps[J],.32);
                const V Across=(Caps[J]-Caps[I]).GetSafeNormal();
                const V Front=Out.GetSafeNormal2D();
                for (int32 K=0;K<3;++K)
                {
                    const V Bud=Root+Across*(.123*(K-1));
                    const V Elbow=Bud+Front*(.144+.077*K)+V(0,0,.072-.023*K);
                    const V Down=Bud+Front*(.252+.066*K)-V(0,0,.264+.144*((I+K)%3));
                    Ground.Face(Bud-Across*.13,Elbow,Bud+Across*.13,0x78894a);
                    Ground.Face(Elbow,Down,Bud+Across*.13,K==1 ? 0x63763b : 0x354936,Front);
                    Ground.Face(Elbow,Down,Bud-Across*.13,0x405941,Front);
                }
            }
        }
    }

    void stream(Mesh& Ground)
    {
        // This short reach is visible through the trees beside the spark.
        // Broken ribbons of pale water follow the inside of the bend.
        for (int32 I = 0; I < 38; ++I)
        {
            const float X = 62.f+I*.59f, Next = X+.59f;
            const float Y = center(X)+width(X), Y2 = center(Next)+width(Next);
            Ground.Quad(V(X,Y+.73,-.41),V(Next,Y2+.73,-.41),V(Next,Y2+11.4,-.41),
                V(X,Y+11.4,-.41),I%3 ? 0x489b96 : 0x275377);
            for (int32 J = 0; J < 7; ++J)
            {
                const V A(X,Y+Ground.Span(1.16f,10.16f),-.397);
                const V D(Ground.Span(.29f,1.25f),Ground.Span(-.21f,.17f),0);
                Ground.Face(A,A+D,A+D*.5+V(0,.065,.003),J%2 ? 0x90ded4 : 0x9ee5da);
            }
            if (I%3 == 0 && X >= 68.f && X < 80.f)
                crag(Ground,V(X,Y+Ground.Span(2.2f,8.1f),-.66),.86f,1.08f,Zinc,Moss);
        }

        // Water spills through a broken shelf above the far bank. Thin
        // separate ribbons reveal dark rock between the two drops.
        const V Fall(64.44,13.21,0);
        crag(Ground,Fall+V(-1,1.4,-1),2.67f,8.04f,0x425062,Moss);
        crag(Ground,Fall+V(.09,-.04,-.52),1.83f,3.07f,0x475664,Bog);
        crag(Ground,Fall+V(.78,1.34,-1.17),1.28f,5.39f,0x3c434d,Bog);
        for (int32 I=0;I<11;++I)
        {
            const double Offset=(I-5)*.151;
            const V Lane(.731*Offset,.618*Offset,.091*FMath::Sin(I*3.4f));
            const V W(.066,.056,0);
            const V Edge=Fall+Lane;
            const V Sheets[]={Edge+V(-1.37,1.234,5.98),Edge+V(.12,-.63,5.863),
                Edge+V(.305,-.835,5.691),Edge+V(.504,-1.097,2.46),
                Edge+V(1.028,-1.549,2.29),Edge+V(1.173,-1.783,2.01),
                Edge+V(1.49,-2.11,-.446)};
            for (int32 J=1;J<UE_ARRAY_COUNT(Sheets);++J)
                Ground.Quad(Sheets[J-1]-W,Sheets[J-1]+W,Sheets[J]+W,Sheets[J]-W,
                    J==2 || J==4 ? 0xacedd9 : I%3 ? 0x68b6a9 : 0x90ded4,V(1,-1,1),.72f);
        }
    }

    void forest(Mesh& Trees, Mesh& Ground, float S)
    {
        for (int32 Row = 0; Row < 3; ++Row)
        {
            const int32 Band = Row == 0 ? 7 : Row == 1 ? 9 : 12;
            for (int32 I = 0; I < 36; ++I)
            {
                const float X = 52.f+I*2.81f+Trees.Span(-.91f,.91f)+Row*.76f;
                // Give the broken crossing room against the sky. Pull the
                // closest branches back from the wagon, stones and water.
                const float Opening=ramp(X,94,102)*(1-ramp(X,110,118));
                const float Edge=ramp(X,62,65)*(1-ramp(X,70,74))+
                    (S>0 ? ramp(X,110,113)*(1-ramp(X,116,119)) : 0.f);
                const float L = margin(X,Band)+(Row==0 ? 3.51f*Opening+2.15f*Edge :
                    Row==1 ? 1.62f*Opening : 0.f);
                const float Y = center(X)+S*L;
                const float Base = height(X,S,Band);
                if (Base < -.19f || (Row == 0 && X > 137.f)) continue;
                float H = Trees.Span(5.8f,11.14f)+Row*2.43f;
                if (Row>0)
                {
                    // Only the crowns above the road can intrude on
                    // the eastern pass. Keep the two upper tree rows in
                    // scale with it without reseeding the forest.
                    const float Offset=FMath::Abs(Y/(X-6.f)+.17f);
                    const float Pass=1.f-ramp(Offset,.119f,.231f);
                    const float Limit=FMath::Max(4.29f,1.62f+.175f*(X-10.f)-Base);
                    H=FMath::Lerp(H,FMath::Min(H,Limit),Pass);
                }
                const int32 First = Trees.Positions.Num();
                if (Row == 0 && (I+int32(S))%9 == 3)
                    Pine::Hardwood(Trees,X,Y,H*.72f,I%3 ? Pine::Aspen : Pine::Maple,true,false);
                else Pine::Spruce(Trees,X,Y,H,Row==0 ? 1 : 0,Row==0 ? S : 0.f);
                const float Rise = Base-(Row == 2 ? 1.68f : Row == 1 ? .67f : .14f);
                for (int32 J = First; J < Trees.Positions.Num(); ++J) Trees.Positions[J].Z += 100.*Rise;
                Pine::ClearPost(Trees,First,X,S);
                if (Row == 1 && (I%3 || X > 135.f))
                {
                    const int32 StartRock=Ground.Positions.Num();
                    crag(Ground,V(X,Y,Base-.78f),Trees.Span(1.56f,3.12f),Trees.Span(2.2f,6.8f),
                         I%3 ? 0x4e5666 : 0x665857,0x486237);
                    Pine::ClearPost(Ground,StartRock,X,S);
                }
            }
        }
        // Dead snags all lean away from the point where the player woke.
        for (int32 I = 0; I < 10; ++I)
        {
            const float X = 136.f+I*1.37f;
            const V Base(X,center(X)+S*(width(X)+Trees.Span(.51f,2.f)),0);
            const V Axis((X-141)*.42,S*Trees.Span(1.45f,3.87f),Trees.Span(2.81f,6.38f));
            const int32 SnagStart=Trees.Positions.Num();
            Pine::Limb(Trees,Base,Base+Axis,.33f,.063f,Char,7);
            for (int32 J = 0; J < 5; ++J)
            {
                const V Branch = Base+Axis*(.35+.11*J);
                Pine::Limb(Trees,Branch,Branch+Pine::Ray(J*2.4f)*Trees.Span(.38f,1.6f)+Axis*.19,
                           .083f,.009f,I%3 ? Char : Board);
            }
            Pine::ClearPost(Trees,SnagStart,X,S);
        }
    }

    // Loose leaves and mossy fragments stay low along the tread. Live
    // plants take their actual root heights from the banks once built.
    void litter(Mesh& Ground, float S)
    {
        for (int32 I = 0; I < 370; ++I)
        {
            const float X = Ground.Span(52.f,139.f);
            const float Near = Ground.Span(.025f,.38f);
            const V Root(X,center(X)+S*(width(X)-Near),.009f);
            const V Leaf(X,center(X)+S*Ground.Span(.31f,width(X)),.009);
            const V Dir = Pine::Ray(I*2.4f)*Ground.Span(.045f,.13f);
            const V Cross(-Dir.Y*.48,Dir.X*.48,.008);
            Ground.Quad(Leaf-Dir,Leaf+Cross,Leaf+Dir,Leaf-Cross*.7,
                        I%4 ? 0x8e6438 : 0xc99040);
            if (I%3 == 0 && FMath::Cos(X*1.86f+S)>-.68f)
                crag(Ground,Root+V(0,S*Ground.Span(.04f,.48f),0),Ground.Span(.11f,.31f),Ground.Span(.06f,.24f),Zinc,
                    I%2 ? Moss : Pale);
        }
    }

    // Fine sediment spills across the junction in shallow, irregular fans.
    // Their edges sit below the old slabs, exposed only where a stone is
    // missing. No part of the walking surface or the curb collision changes.
    void drift(Mesh& B, const V& P, float Along, float Across, float Rise, uint32 Tint)
    {
        const float Turn = B.Span(-.53f,.53f);
        const V F = Pine::Ray(Turn)*Along, W = Pine::Ray(Turn+1.5708f)*Across;
        constexpr int32 Corners = 10;
        V Foot[Corners], Lip[Corners];
        const V Peak = P+F*.193+V(0,0,Rise);
        for (int32 I = 0; I < Corners; ++I)
        {
            const V D = Pine::Ray(Pine::Turn*I/Corners);
            const V R = F*D.X+W*D.Y;
            Foot[I] = P+R*B.Span(.83f,1.16f)-V(0,0,.034);
            Lip[I] = P+R*B.Span(.38f,.59f)+V(0,0,Rise*B.Span(.63f,.88f));
        }
        for (int32 I = 0; I < Corners; ++I)
        {
            const int32 J = (I+1)%Corners;
            B.Quad(Foot[I],Foot[J],Lip[J],Lip[I],Tint,V::UpVector,.91f);
            B.Face(Lip[I],Lip[J],Peak,Tint,V::UpVector,B.Span(.94f,1.05f));
        }
    }

    void tollBanks(Mesh& Ground, Regions::Biome Region)
    {
        constexpr uint32 Drift[] = {0x857048,0xe1edf5,0xe6ad61,0xffebbc};
        constexpr uint32 Shade[] = {0x86634b,0xbdd4e4,0xce7840,0xd7ad76};
        constexpr uint32 Leaf[] = {0x818e32,0x788891,0x789745,0x378847};
        constexpr uint32 Petal[] = {0xf4b037,0xe83228,0xf5533c,0xf4e6db};
        const bool Cold = Region == Regions::Boreal;
        const bool Coast = Region == Regions::Island;
        for (float S : {-1.f,1.f})
        {
            // The two side roads peter out beside the tollhouse. Windblown
            // soil crosses their ends, softer and deeper at the old kerb.
            for (int32 J = 0; J < 21; ++J)
            {
                const float X = Ground.Span(45.91f,46.9f), Y = S*(2.12f+.354f*J);
                drift(Ground,V(X,Y,.003),Ground.Span(1.39f,2.72f),Ground.Span(.58f,1.08f),
                      Ground.Span(.044f,.116f),J%5 ? Drift[Region] : Shade[Region]);
            }
            for (int32 I = 0; I < 68; ++I)
            {
                const float X = Ground.Span(36.7f,54.99f);
                const float Y = S*(X < 50 ? Ground.Span(1.93f,3.83f) : Ground.Span(2.07f,2.94f));
                const float H = Ground.Span(.082f,.47f);
                if (I%3)
                    drift(Ground,V(X,Y,-.011),Ground.Span(.4f,1.21f),Ground.Span(.21f,.49f),
                        Ground.Span(.12f,Cold ? .412f : .25f),I%4 ? Drift[Region] : Shade[Region]);
                if (I%5 == 0)
                    crag(Ground,V(X,Y,.036),.26f,H*.72f,Crust,Shade[Region]);
                const V Root(X+.12,Y,.026);
                for (int32 J = 0; J < 8; ++J)
                {
                    const V D = Pine::Ray(Pine::Spiral*J+I*.31f);
                    const V W(-D.Y,D.X,0);
                    const V Tip = Root+D*(H*(Cold ? .39 : .71))+V(0,0,H*Ground.Span(.55f,1.16f));
                    const V Crease = (Root+Tip)*.5+V(0,0,H*.26);
                    const V Wing = W*(H*(Cold ? .034 : Coast ? .21 : .119));
                    Ground.Face(Root,Crease-Wing,Tip,Leaf[Region],V::UpVector,.77f);
                    Ground.Face(Root,Crease+Wing,Tip,Leaf[Region],V::UpVector,1.29f);
                }
                if (I%3) continue;
                const V FlowerHead = Root+V(.061,.017,H*1.45);
                Pine::Limb(Ground,Root,FlowerHead,.012f,.006f,Leaf[Region],4);
                for (int32 J = 0; J < 6; ++J)
                {
                    const V D = Pine::Ray(Pine::Turn*J/6);
                    const V Mid = FlowerHead-V(0,0,J*(Cold ? .033 : .008));
                    Pine::Spray(Ground,Mid,Mid+D*(Cold ? .045 : .081)+V(0,0,.045),
                        V(-D.Y,D.X,0)*.029,.032f,Petal[Region],1.22f);
                }
            }
            // Small fans of soil cross the wheel track, brushing over the
            // exposed corners of flagstones and filling gaps in the paving.
            for (int32 I = 0; I < 155; ++I)
            {
                const float X = Ground.Span(38.13f,56.9f);
                const float Y = center(X)+S*Ground.Span(.23f,2.13f);
                if (I%6 == 0)
                    drift(Ground,V(X,Y,.008),Ground.Span(.18f,.73f),.21f,
                        Ground.Span(.031f,.074f),I%4 ? Drift[Region] : Shade[Region]);
                const V At(X,Y,Ground.Span(.025f,.047f));
                const V Long = Pine::Ray(I*2.4f)*Ground.Span(.043f,.149f);
                const V Across(-Long.Y*.37,Long.X*.37,.011);
                const uint32 Fleck = Region == Regions::Autumn ? Petal[Region] : Drift[Region];
                Ground.Quad(At-Long,At+Across,At+Long,At-Across,I%3 ? Shade[Region] : Fleck);
            }
        }
    }

    // A split board caught by its iron strap. The painted face and its
    // exposed torn fibres are drawn as part of the bridge, so they need
    // no collision or separate shadow casters.
    void brokenBoard(Mesh& Ground,const V& BoardTop,const V& Toe,double Width,float Wear)
    {
        const V Down=Toe-BoardTop;
        const V N=V::CrossProduct(Down,V::RightVector).GetSafeNormal();
        const V Side=V::CrossProduct(N,Down).GetSafeNormal()*Width;
        const V Skin=N*.045;
        const V A=BoardTop-Side,B=BoardTop+Side,C=Toe+Side,D=Toe-Side;
        Ground.Quad(A+Skin,B+Skin,C+Skin,D+Skin,Board,N,Wear);
        Ground.Quad(A-Skin,B-Skin,C-Skin,D-Skin,Fir,-N,Wear);
        Ground.Quad(A-Skin,A+Skin,D+Skin,D-Skin,Split,-Side);
        Ground.Quad(B-Skin,B+Skin,C+Skin,C-Skin,Beam,Side);
        Ground.Quad(C-Skin,C+Skin,D+Skin,D-Skin,Split,Down);
        const V Paint=Skin*1.08;
        Ground.Quad(A+Paint,B+Paint,B+Down*.17+Paint,A+Down*.17+Paint,Zinc,N);
        for (int32 K=0;K<5;++K)
        {
            const V At=Toe+Side*((K-2)*.396);
            const V Tip=At+Down*(.064+.06*((K*3)%4))-N*.02;
            Ground.Face(At+Skin+Side*.22,At+Skin-Side*.21,Tip,K%2 ? Fir : Split,N);
            Ground.Face(At-Skin-Side*.21,At-Skin+Side*.22,Tip,Beam,-N);
            const V Scar=At-Down*(.72-.113*K)+Paint;
            Ground.Face(Scar,Scar+Side*.073,Scar+Down*(.33-.04*K),
                K%2 ? Beam : Split,N);
        }
    }

    // The broken stay hangs from the live cable. Individual strands
    // unravel near the end, catching a little brass on their frayed tips.
    void snapped(Mesh& Ground,const V& Anchor,const V& Offset,float Gauge)
    {
        V Last=Anchor;
        for (int32 I=1;I<=6;++I)
        {
            const double T=I/6.;
            const V Next=Anchor+Offset*T+V(.083,.137,-.046)*(4.*T*(1.-T));
            Pine::Limb(Ground,Last,Next,Gauge,Gauge*.91f,I==1 ? Bronze : Char,5);
            Last=Next;
        }
        for (int32 I=0;I<5;++I)
        {
            const V D=Pine::Ray(I*Pine::Spiral);
            const V Bend=Last+D*(.053+.018*(I%3))-V(0,0,.094);
            const V Thread=Bend+D*(.021-.053*I)-V(0,0,.039+.041*(I%3));
            Pine::Limb(Ground,Last,Bend,Gauge*.34f,Gauge*.245f,I%2 ? Bronze : Beam,3);
            Pine::Limb(Ground,Bend,Thread,Gauge*.245f,.004f,Split,3);
        }
    }

    // This lantern is still suspended beyond the missing deck plank.
    // Only the glass uses the same illuminated material as the wayposts.
    V signalPoint()
    {
        return V(104.25-.14*2.83+1.03,center(104.25f)-2.83-.14*1.03,4.064);
    }

    void signalFrame(Mesh& Ground,const V& Cable,const V& Out)
    {
        const V P=signalPoint(),Up(0,0,1);
        const V Arm=Cable+Out*.491;
        Pine::Limb(Ground,Cable-Out*.19,Arm,.084f,.066f,Fir,6);
        Pine::Limb(Ground,Cable-Up*.49,Arm-Out*.11,.037f,.049f,Split);
        Pine::Limb(Ground,Cable+Up*.074,Cable-Up*1.31,.067f,.057f,Beam,6);
        Pine::Limb(Ground,Arm-Out*.12,P+Up*.39,.026f,.026f,Black);
        Pine::Limb(Ground,P+Up*.222,P+Up*.443,.353f,.085f,Zinc,9);
        Pine::Limb(Ground,P+Up*.429,P+Up*.51,.083f,.064f,Brass,7);
        for (float S : {-1.f,1.f})
        {
            const V Ring=P+Up*(.221*S);
            Pine::Limb(Ground,Ring,Ring+Up*(S*.061),.29f,.287f,Brass,9);
        }
        Pine::Limb(Ground,P-Up*.275,P-Up*.349,.279f,.018f,Black,9);
        for (int32 I=0;I<6;++I)
        {
            const V Side=Pine::Ray(I*Pine::Turn/6.f)*.247;
            Pine::Limb(Ground,P+Side-Up*.228,P+Side+Up*.234,.021f,.021f,Black,4);
        }
    }

    // The abandoned footbridge is set back from the cart. A surviving
    // cable spans the road while planks on either bank have fallen away.
    // The metalwork, rock and wood share the existing terrain section.
    void crossing(Mesh& Ground, Regions::Biome Region)
    {
        constexpr float X=104.25f, Y=center(X);
        constexpr uint32 Rock[]={0x394556,0x677e95,0x995638,0x4e4648};
        constexpr uint32 Crown[]={0x4c6039,0xe1edf5,0xe4995a,0x689247};
        const V Origin(X,Y,0), Out(1,-.14,0), Up(0,0,1);
        const auto Axis=[&](double Distance)
        {
            return Origin+V(.14*Distance,Distance,0);
        };
        const auto Handrail=[&](double Distance)
        {
            return Axis(Distance)+Up*(6.61+.031*Distance*Distance);
        };
        for (float S : {-1.f,1.f})
        {
            const V Bank=Axis(S*7.63);
            const int32 StartRock=Ground.Positions.Num();
            crag(Ground,Bank-Up*1.67,2.54f,8.45f,Rock[Region],Crown[Region]);
            crag(Ground,Bank+Out*1.54-Up*1.17,1.52f,5.55f,Rock[Region],Crown[Region]);
            Pine::ClearPost(Ground,StartRock,X,S);
            for (float R : {-1.f,1.f})
            {
                const V Foot=Axis(S*6.84)+Out*(R*.695);
                Pine::Limb(Ground,Foot-Up*.76,Foot+Up*8.61,.224f,.159f,Beam,7);
                Pine::Limb(Ground,Foot+Up*3.3,Axis(S*5.15)+Out*(R*.696)+Up*6.38,.158f,.137f,Fir);
                Pine::Limb(Ground,Foot+Up*7.81,Foot+Up*8.28,.191f,.187f,Charcoal);
                Pine::Limb(Ground,Foot+Up*7.93,Foot+Up*8.06,.202f,.197f,Brass);
                Pine::Limb(Ground,Foot+Up*8.07,Axis(S*10.39)+V(.11,0,1.6),.058f,.043f,Char);
                const V Jack=Foot+Up*4.23;
                const V Spur=Axis(S*3.95)+Out*(R*.633)+Up*5.562;
                Pine::Limb(Ground,Jack,Spur,.127f,.096f,Beam,6);
                Pine::Limb(Ground,Jack+Up*.31,Jack-Up*.14,.224f,.223f,Zinc,8);
                Pine::Limb(Ground,Jack+Up*.24,Jack+Up*.178,.239f,.238f,Bronze,8);
                if (R>0)
                {
                    // The winding drum has a recessed hub with short
                    // spokes and an iron tire. Two old turns of cable
                    // still lead from the groove up to the anchor pole.
                    const V Hub=Foot+Up*5.326+Out*.241;
                    Pine::Limb(Ground,Hub-Out*.19,Hub+Out*.074,.469f,.469f,Black,12);
                    for (int32 J=0;J<12;++J)
                    {
                        const auto Spoke=[&](int32 Index)
                        {
                            const V Q=Pine::Ray(Index*Pine::Turn/12.f);
                            return V(.14,1,0)*Q.X+Up*Q.Y;
                        };
                        const V U=Spoke(J),W=Spoke(J+1),Face=Hub+Out*.086;
                        Ground.Face(Face,Face+U*.466,Face+W*.466,Charcoal,Out);
                        Pine::Limb(Ground,Face+U*.458,Face+W*.458,.054f,.053f,Brass,4);
                        if (J%2==0)
                            Pine::Limb(Ground,Face+U*.112,Face+U*.43,.052f,.037f,Rust,4);
                    }
                    Pine::Limb(Ground,Hub,Hub+Out*.214,.163f,.136f,Bronze,8);
                    Pine::Limb(Ground,Hub+Out*.21,Hub+Out*.234,.136f,.001f,Brass,8);
                    for (float T : {-1.f,1.f})
                        Pine::Limb(Ground,Hub+V(0,T*.462,0),Foot+Up*8.01+V(0,T*.17,0),.043f,.042f,Char);
                }
            }
            for (int32 I=0;I<13;++I)
            {
                const double D=6.92-.422*I;
                const auto Deck=[&](double U)
                {
                    const double Fall=.023*(6.92-U)*(6.92-U)+(S>0 ? .24 : .08)*FMath::Max(0.,3.35-U);
                    return Handrail(S*U)-Up*(1.23+Fall);
                };
                const V A=Deck(D), B=Deck(D-.422);
                if (I==9 && S<0)
                {
                    const V Hinge=A-Out*.416-Up*.03;
                    brokenBoard(Ground,Hinge,Hinge+V(.384,.49,-1.24),.179,.94f);
                }
                if (I==11 && S>0)
                {
                    const V Hinge=A+Out*.627-Up*.06;
                    brokenBoard(Ground,Hinge,Hinge+V(-.41,.29,-.806),.164,.74f);
                }
                for (float R : {-1.f,1.f})
                {
                    const V Side=Out*(.633*R);
                    Pine::Limb(Ground,A+Side,B+Side,.077f,.077f,Char,5);
                    if (I%3==0 && I<11)
                    {
                        Pine::Limb(Ground,A+Side,Handrail(S*D)+Side,.029f,.028f,Split,4);
                        for (int32 T=0;T<3;++T)
                        {
                            const V Wrap=A+Side+Up*(.061+.036*T);
                            Pine::Limb(Ground,Wrap,Wrap+Up*.034,.061f,.059f,T==1 ? Brass : Bronze,6);
                        }
                    }
                    if (I==12 && R*S>0)
                        snapped(Ground,B+Side,V(.23,-.39*S,S>0 ? -.32 : -.52),.047f);
                }
                if (I==9 || (S<0 && I>10)) continue;
                const V Across=Out*.791+Up*((I>9 ? .237 : .024)*FMath::Sin(D*5));
                const V PlankEnd=(A+B*5)/6.;
                const V U=A-Across,W=A+Across,E=PlankEnd+Across,F=PlankEnd-Across;
                Ground.Quad(U,W,E,F,Region==Regions::Boreal ? Crown[Region] : Board,Up);
                Ground.Quad(U-Up*.091,W-Up*.091,E-Up*.091,F-Up*.091,I%3 ? Beam : Fir,-Up);
                Ground.Quad(W,E,E-Up*.091,W-Up*.091,I%2 ? Split : Board,Out);
                Ground.Quad(U,F,F-Up*.091,U-Up*.091,Board,-Out);
                Ground.Quad(E,F,F-Up*.091,E-Up*.091,Fir,V::RightVector*(-S));
                if (I%3)
                {
                    const V Seal=Up*.096;
                    const V Row=(E-W)*.107;
                    const V Heel=(U-W)*.094;
                    Ground.Quad(W+Heel-Seal,W+Heel+Row-Seal,U-Heel+Row-Seal,
                        U-Heel-Seal,Split,-Up,.79f);
                }
            }
        }
        for (int32 I=-14;I<14;++I)
        {
            const V A=Handrail(I*.494), B=Handrail((I+1)*.494);
            Pine::Limb(Ground,A+Out*.659,B+Out*.659,.039f,.039f,Char);
            if (FMath::Abs(I)>2)
                Pine::Limb(Ground,A-Out*.659,B-Out*.659,.036f,.036f,Beam);
        }
        snapped(Ground,Handrail(1.482)-Out*.659,V(.11,-.41,-1.83),.041f);
        snapped(Ground,Handrail(-.988)-Out*.659,V(-.18,.279,-.896),.038f);
        signalFrame(Ground,Handrail(-2.83)+Out*.659,Out);
        // A piece of courier cloth remains caught on the rail. The two
        // pale bars echo the last instruction on the note in the satchel.
        const V Fabric=Handrail(2.11)+Out*.78;
        for (float Side : {-1.f,1.f})
        {
            const V Tie=Fabric+V(.14,1.,0)*(Side*.344);
            Pine::Limb(Ground,Tie-Out*.153+Up*.084,Tie+Out*.05-Up*.141,.039f,.037f,Bronze);
            Pine::Limb(Ground,Tie+Out*.05-Up*.141,Tie+Out*.129-Up*.141,.056f,.024f,Brass,6);
        }
        for (int32 J=0;J<8;++J)
        {
            const auto Fold=[&](int32 Row)
            {
                return Fabric+V(.193*FMath::Sin(.88*Row),.042*Row,-.227*Row);
            };
            const V A=Fold(J),B=Fold(J+1);
            const V W(.083,.423,0);
            const uint32 Tint=J==2 || J==4 ? Enamel : Red;
            Ground.Quad(A-W,A+W,B+W,B-W,Tint,Out,J%2 ? 1.f : .74f);
            Ground.Quad(A-W,A+W,B+W,B-W,Tint,-Out,.54f);
            for (float Side : {-1.f,1.f})
            {
                const V Edge=W*Side+Out*.009;
                Ground.Quad(A+Edge,B+Edge,B+Edge-W*(Side*.071),A+Edge-W*(Side*.071),
                    J==4 || J==2 ? Split : Rust,Out);
            }
            if (J==7)
                for (int32 K=0;K<6;++K)
                {
                    const V Mid=B+W*((K-2.5)/3.);
                    Ground.Face(Mid-W/6.,Mid+W/6.,Mid+V(-.1,.087,-.19-.077*(K%3)),Red,Out);
                }
        }
    }

    // Two different shoe sizes appear among the wheel ruts. Only the
    // deeper, longer stride continues from the broken cart, before the
    // smaller prints reappear on the other side of the hanging logs.
    void tracks(Mesh& Ground,Regions::Biome Region)
    {
        constexpr uint32 Mud[]={0x654339,0x8694a9,0xa95f36,0xc28b58};
        constexpr uint32 Light[]={0xbb8652,0xe1edf5,0xe4995a,0xffebbc};
        const auto Print=[&](float X,float Gap,float Size,float Side)
        {
            const V Origin(X,center(X)+Gap+.101*Size*Side,.005);
            const V F=V(-1,center(X-.5f)-center(X+.5f)+.12*Side,0).GetSafeNormal()*Size;
            const V W(-F.Y,F.X,0);
            const V Heel=Origin-F*.081;
            Ground.Quad(Heel-W*.041-F*.043,Heel+W*.041-F*.043,Heel+W*.046+F*.032,
                Heel-W*.046+F*.032,Mud[Region],V::UpVector,.88f);
            const V Toe=Origin+F*.053;
            Ground.Quad(Toe-W*.046-F*.072,Toe+W*.046-F*.072,Toe+W*.061+F*.046,
                Toe-W*.061+F*.046,Mud[Region]);
            Ground.Quad(Toe-W*.061+F*.046,Toe+W*.061+F*.046,Toe+W*.036+F*.104,
                Toe-W*.039+F*.104,Mud[Region],V::UpVector,.89f);
            Ground.Face(Toe+W*.036+F*.104,Toe-W*.039+F*.104,Toe+F*.129+V(0,0,.013),
                Light[Region],V::UpVector,.86f);
        };
        for (int32 I=0;I<19;++I)
        {
            const float Side=I%2 ? 1.f : -1.f;
            const float Shift=.214f*FMath::Sin(.42f*I);
            Print(138.05f-.433f*I,-.86f+Shift,1.f,Side);
            Print(137.76f-.344f*I,-1.31f+Shift,.69f,-Side);
            Print(124.78f-.524f*I,1.08f+Shift,1.f,-Side);
            Print(122.47f-.403f*I,1.6f-Shift,.69f,Side);
            Print(112.72f-.472f*I,.91f+Shift,1.19f,Side);
            Print(85.22f-.527f*I,-1.02f+Shift,1.f,Side);
            Print(85.22f-.438f*I,-1.47f+Shift,.69f,-Side);
            if (I<10)
            {
                Print(63.33f-.587f*I,.33f+Shift,1.f,-Side);
                Print(63.33f-.451f*I,-.21f+Shift,.69f,Side);
            }
        }
        // The wind has carried the remaining pages out of the cart.
        for (int32 I=0;I<10;++I)
        {
            const float X=I<5 ? 116.9f-I*1.34f : 101.74f-I*.814f;
            const V At(X,center(X)+(I<5 ? 1.6 : -2.09)+.487*FMath::Sin(2.41*I),.016);
            const V Fold=Pine::Ray(I*Pine::Spiral)*.164;
            const V W(-.76*Fold.Y,.76*Fold.X,0);
            const V Crest(0,0,.014+.016*(I%3));
            Ground.Quad(At-Fold-W,At+Fold-W,At+Fold+Crest,At-Fold+Crest,Enamel,V::UpVector,.87f);
            Ground.Quad(At-Fold+Crest,At+Fold+Crest,At+Fold+W,At-Fold+W,Pale);
            Ground.Face(At-Fold-W,At-Fold+Crest,At-Fold+W,Fir,-Fold);
            for (int32 J=1;J<=3;++J)
            {
                const V Line=At-Fold*(.933-.29*J)+Crest*.54-W*.46+V(0,0,.004);
                const V L=W*(.216+.049*(J%2))-Crest*(.216+.049*(J%2));
                Ground.Quad(Line-L,Line+L,Line+L+Fold*.039,Line-L+Fold*.039,Char);
            }
        }
    }

    // The same two chalk bars are still visible on Mercy's lamp posts.
    void marker(Brush& Art, float X, float S, bool Tall, Regions::Biome Region)
    {
        const float Y = center(X)+S*(width(X)+.41f), H = Tall ? 2.96f : 2.21f;
        Art.box(X,Y,H*.5f,.194f,.205f,H,Beam);
        Art.box(X,Y,.295f,.367f,.364f,.52f,Charcoal);
        Art.box(X,Y,.57f,.295f,.298f,.076f,Brass);
        Art.box(X,Y,H,.37f,.37f,.124f,Board);
        Art.box(X,Y-.235f*S,H-.22f,.139f,1.09f,.137f,Fir);
        stroke(Art,V(X,Y,H-.84),V(X,Y-.56*S,H-.22),.083f,Split);
        Art.box(X+.11f,Y,1.19f,.033f,.242f,.478f,Red);
        for (float Z : {1.12f,1.27f}) Art.box(X+.143f,Y,Z,.019f,.187f,.068f,Enamel,0,0,3);
        const float L = Y-.618f*S;
        Art.tube(X,L,H-.43f,.033f,.033f,.38f,Black);
        Art.cone(X,L,H-.593f,.397f,.397f,.188f,Zinc);
        Art.tube(X,L,H-.803f,.264f,.264f,.329f,Wick,0,0,0,true);
        for (float Up : {-.99f,-.66f}) Art.tube(X,L,H+Up,.357f,.357f,.049f,Brass);
        for (int32 J = 0; J < 4; ++J)
            Art.tube(X+.102f*(J%2 ? 1 : -1),L+.102f*(J<2 ? 1 : -1),H-.809f,.022f,.022f,.336f,Black);
        if (Tall)
        {
            Art.box(X,Y+.408f*S,H-.737f,.075f,.412f,1.061f,Red,0,0,4*S);
            Art.box(X+.048f,Y+.408f*S,H-.725f,.019f,.219f,.219f,Enamel,0,0,45);
            Art.box(X+.061f,Y+.408f*S,H-.725f,.019f,.122f,.122f,Rust,0,0,45);
            for (int32 J = 0; J < 4; ++J)
                Art.box(X,Y+(.258f+.097f*J)*S,H-1.313f,.076f,.086f,.17f+.069f*(J%2),Red,0,0,8*S);
        }
        if (Region == Regions::Boreal)
        {
            Art.ball(X,Y,H+.093f,.465f,.49f,.175f,0xe2eff7);
            Art.box(X,Y-.25f*S,H-.116f,.174f,1.08f,.082f,0xc8d8ee);
            for (int32 I = 0; I < 4; ++I)
                Art.cone(X+.068f,Y-S*(.18f+.081f*I),H-.36f-.041f*(I%3),.043f,.044f,
                    .156f+.087f*(I%3),0x91bfdf,0,180);
        }
        else if (Region == Regions::Desert)
        {
            // Clay water jars hang on the shaded side of each waypost.
            Art.box(X,Y+.224f*S,.978f,.287f,.456f,.046f,Board);
            Art.ball(X,Y+.31f*S,1.236f,.339f,.388f,.467f,0xcc6843);
            Art.tube(X,Y+.31f*S,1.42f,.165f,.168f,.179f,0xcc6843);
            Art.tube(X,Y+.31f*S,1.484f,.214f,.213f,.059f,Enamel);
            Art.tube(X,Y+.31f*S,1.51f,.127f,.125f,.02f,Char);
        }
        else if (Region == Regions::Island)
        {
            // Net floats and a salt-bleached grounding line.
            for (int32 I = 0; I < 5; ++I)
                Art.tube(X,Y,.708f+I*.052f,.325f,.331f,.046f,Split);
            for (int32 I = 0; I < 3; ++I)
            {
                stroke(Art,V(X,Y,.9),V(X+.11,Y+S*(.26+.115*I),.48+.14*I),.026f,Enamel);
                Art.ball(X+.11f,Y+S*(.26f+.115f*I),.48f+.14f*I,.187f,.197f,.205f,I == 1 ? Red : Vein);
            }
        }
    }

    void scar(Brush& Art)
    {
        // Shattered rings remain below boot height. The split brass knot
        // repeats the mark that flared on the glove at Bracken Ferry.
        constexpr float X = 141.25f;
        for (int32 I = 0; I < 29; ++I)
        {
            const float A = I*Pine::Turn/29.f;
            const V D = Pine::Ray(A), W(-D.Y,D.X,0);
            const float Radius = 1.52f+.52f*FMath::Sin(A*5)+.35f*FMath::Cos(A*9);
            const V Origin(X,0,.017);
            const V Joint = Origin+D*Radius, Tip = Joint+D*(1.02+.24*(I%5))+W*.42;
            stroke(Art,Origin+D*.55,Joint,.041f,I%3 ? Blue : Vein,I%3 == 0);
            stroke(Art,Joint,Tip,.037f,I%2 ? Charcoal : Vein,I%2 == 0);
            const V Edge = Origin+D*2.66f;
            Art.box(float(Edge.X),float(Edge.Y),.032f,.151f,.494f,.075f,I%3 ? Crust : Zinc,A*57.29578f);
            const V Knot = Origin+D*.841;
            if (I%7) Art.box(float(Knot.X),float(Knot.Y),.027f,.051f,.163f,.052f,
                I%5 ? Brass : Ice,A*57.29578f,0,0,I%5 == 0);
        }
        for (int32 I = 0; I < 30; ++I)
        {
            const float S = I%2 ? 1.f : -1.f;
            const float Xp = 137.f+.32f*I;
            const float Y = center(Xp)+S*(3.97f+.24f*(I%4));
            const float H = .625f+.18f*((I*5)%9);
            Art.box(Xp,Y,.34f*H,.39f,.324f,H,Charcoal,31.f*I,14.f,-31*S);
            Art.box(Xp+.183f,Y,.48f*H,.067f,.109f,H*.786f,I%4 ? Vein : Ice,31.f*I,14.f,-31*S,true);
        }
        Art.box(139.016f,center(139.f)+1.173f,.094f,.061f,1.027f,.061f,Split,-13,0,-7);
        Art.box(139.196f,center(139.f)+1.173f,.056f,.416f,.58f,.037f,Red,-13);
    }

    void sign(Brush& Art)
    {
        constexpr float X = SatchelX-.48f, Y = center(SatchelX)+2.3f;
        Art.box(X,Y,.97f,.176f,.193f,1.94f,Beam);
        Art.box(X+.09f,Y,1.648f,.157f,2.17f,.582f,Fir,0,0,1.5f);
        Art.box(X+.18f,Y,1.639f,.022f,2.058f,.492f,Blue);
        Art.box(X+.11f,Y,1.963f,.313f,2.34f,.11f,Board,0,0,1.5f);
        // An older post has been splinted and pressed back into service.
        Art.box(X+.034f,Y-.124f,.434f,.134f,.091f,.92f,Fir,0,0,-6);
        for (float H : {.23f,.27f,.71f,.756f})
            Art.tube(X,Y-.039f,H,.322f,.415f,.036f,Split,0,3,-4);
        Art.box(X+.165f,Y+.67f,1.954f,.245f,.07f,.142f,Zinc,0,0,-8);
        Art.box(X+.18f,Y+.76f,1.954f,.218f,.089f,.144f,Char,0,0,-8);
        for (int32 Side : {-1,1})
        {
            Art.ball(X+.22f,Y+.973f*Side,1.638f,.06f,.07f,.071f,Brass);
            Art.box(X+.04f,Y+.68f*Side,1.27f,.067f,.074f,.462f,Char,0,0,-14.f*Side);
            Art.box(X+.197f,Y+.917f*Side,1.434f,.018f,.103f,.013f,Pale,0,0,6.f*Side);
            Art.box(X+.196f,Y+.83f*Side,1.862f,.016f,.232f,.009f,Brass,0,0,-2.f*Side);
            Art.ball(X+.135f,Y+.76f*Side,1.124f,.034f,.043f,.043f,Black);
        }
        // Hand-cut strokes spell MERCY on the face seen from the east.
        auto Paint = [&](int32 Letter, float U, float Z, float EndU, float EndZ)
        {
            auto Corner = [&](float At, float Height)
            {
                return V(X+.213,Y+.849-.351*Letter-.235*At-.019*Height,
                    1.475+.323*Height+.008*(Letter%2));
            };
            stroke(Art,Corner(U,Z),Corner(EndU,EndZ),.039f,Enamel);
        };
        Paint(0,0,0,0,1); Paint(0,0,1,.5f,.48f); Paint(0,.5f,.48f,1,1); Paint(0,1,1,1,0);
        for (int32 I : {1,2,3})
        {
            Paint(I,0,0,0,1); Paint(I,0,1,.94f,1);
            if (I != 2) Paint(I,0,0,.95f,0);
            if (I != 3) Paint(I,0,.52f,.81f,.52f);
        }
        Paint(2,.94f,1,.81f,.52f); Paint(2,.41f,.52f,1,0);
        Paint(4,0,1,.47f,.53f); Paint(4,1,1,.47f,.53f); Paint(4,.47f,.53f,.47f,0);
        Art.box(X+.036f,Y,1.026f,.15f,1.63f,.293f,Board);
        for (int32 I = -2; I <= 2; ++I)
        {
            const float Offset = Y+.286f*I;
            for (float S : {-1.f,1.f})
                stroke(Art,V(X+.13,Offset+.112*S,.958),V(X+.13,Offset,1.094),.033f,Enamel);
        }
        // Bark peels off the stump in strips. One opened dispatch remains
        // when the bag is taken, weighted against the wind with a lead slug.
        constexpr float SeatY = center(SatchelX)+SatchelOffset;
        Art.tube(SatchelX,SeatY,.294f,.71f,.788f,.593f,Beam);
        Art.tube(SatchelX,SeatY,.604f,.708f,.779f,.037f,Split);
        Art.tube(SatchelX-.035f,SeatY,.618f,.507f,.61f,.014f,Fir);
        Art.tube(SatchelX-.035f,SeatY,.622f,.47f,.58f,.011f,Clay);
        for (int32 I = 0; I < 12; ++I)
        {
            const float A = I*Pine::Turn/12;
            const float Top=.538f+.061f*FMath::Cos(3.8f*I);
            Art.box(SatchelX+.35f*FMath::Cos(A),SeatY+.382f*FMath::Sin(A),Top*.5f,
                    .072f,.104f+.032f*(I%3),Top,I%2 ? Fir : Char,I*30.f,4);
            if (I%2) continue;
            stroke(Art,V(SatchelX+.316*FMath::Cos(A),SeatY+.342*FMath::Sin(A),.307),
                V(SatchelX+.56*FMath::Cos(A+.17f),SeatY+.56*FMath::Sin(A+.17f),.002),.107f,Beam);
        }
        Art.box(SatchelX+.235f,SeatY-.187f,.641f,.206f,.264f,.012f,Enamel,-23);
        for (int32 I=0;I<3;++I)
            Art.box(SatchelX+.204f+.028f*I,SeatY-.188f-.012f*I,.649f,.006f,.161f-.018f*I,.004f,Beam,-23);
        Art.ball(SatchelX+.249f,SeatY-.119f,.664f,.058f,.043f,.04f,Charcoal);
    }

    void bag(Brush& Art)
    {
        // Oilskin satchel, swollen side gussets, double-stitched corners
        // and an old canteen hanging from the keeper's strap.
        Art.box(0,0,.155f,.231f,.46f,.302f,Beam);
        Art.ball(.046f,0,.127f,.211f,.483f,.238f,Rust);
        Art.ball(-.008f,0,.284f,.272f,.484f,.141f,Board);
        Art.box(.13f,0,.249f,.041f,.47f,.158f,Fir,0,-6);
        Art.box(.157f,0,.174f,.022f,.459f,.019f,Split);
        for (float S : {-1.f,1.f})
        {
            Art.ball(-.006f,.211f*S,.169f,.239f,.116f,.319f,Fir);
            Art.box(0,.15f*S,.324f,.238f,.041f,.036f,Char);
            Art.box(.163f,.149f*S,.171f,.023f,.049f,.311f,Char,0,2);
            Art.box(.179f,.148f*S,.167f,.024f,.078f,.071f,Brass);
            Art.box(.194f,.148f*S,.167f,.012f,.052f,.047f,Ink);
            Art.box(.204f,.148f*S,.158f,.01f,.008f,.039f,Gold);
            Art.ball(.166f,.222f*S,.306f,.019f,.022f,.022f,Split);
            Art.box(.103f,.209f*S,.035f,.085f,.063f,.064f,Char,0,-5,-11*S);
            stroke(Art,V(0,.157*S,.327),V(0,.107*S,.433),.032f,Char);
            for (int32 I=0;I<4;++I)
                Art.box(.155f,S*(.019f+I*.024f),.296f,.01f,.013f,.006f,Brass,0,0,7*S);
        }
        Art.tube(0,0,.431f,.043f,.04f,.237f,Char,0,0,90);
        Art.tube(0,0,.431f,.046f,.045f,.147f,Rust,0,0,90);
        Art.box(.166f,0,.237f,.024f,.108f,.107f,Brass,0,0,45);
        Art.box(.185f,0,.237f,.019f,.082f,.081f,Blue,0,0,45);
        Art.box(.199f,0,.237f,.014f,.052f,.052f,Wick,0,0,45,true);
        Art.ball(.022f,-.293f,.144f,.184f,.149f,.207f,Blue,0,0,14);
        Art.tube(.022f,-.27f,.252f,.072f,.069f,.062f,Zinc,0,0,14);
        Art.tube(.022f,-.26f,.287f,.081f,.079f,.026f,Brass,0,0,14);
        Art.box(.113f,-.29f,.141f,.02f,.113f,.035f,Char,0,4,14);
        stroke(Art,V(0,-.159,.331),V(.022,-.271,.222),.018f,Brass);
        // The last envelope is still tucked into the case.
        Art.box(-.071f,.181f,.348f,.028f,.181f,.142f,Enamel,0,-16,-11);
        Art.tube(-.044f,.19f,.373f,.048f,.046f,.018f,Red,0,78);
    }

    void wreck(Brush& Art)
    {
        // A low dropped tailgate, with an open margin on either side.
        constexpr float X = JumpX, Y = center(JumpX);
        Art.box(X-.066f,Y,.254f,.235f,2.31f,.421f,Char);
        for (int32 J = 0; J < 3; ++J)
        {
            // Splintered rear gate. Hinges and cleats still point upward
            // on its road side so the low jump reads at a distance.
            const float Z=.093f+.154f*J;
            const float Break=.072f*FMath::Cos(J*3.f);
            Art.box(X+.108f,Y+.554f+.5f*Break,Z,.155f,1.104f-Break,.143f,J%2 ? Board : Beam,0,0,-.9f);
            Art.box(X+.104f,Y-.579f+.5f*Break,Z-.007f,.156f,1.089f+Break,.134f,J%2 ? Beam : Board,0,0,.6f);
            for (int32 I=0;I<3;++I)
                Art.box(X+.174f,Y+Break-.017f*I,Z-.049f+.037f*I,.031f,.118f+.037f*I,.019f,
                    I==0 ? Char : Split,0,0,-11.f+I*8);
        }
        for (float S : {-1.f,1.f})
        {
            Art.box(X,Y+S*1.09f,CartHeight*.5f,.48f,.175f,CartHeight,Charcoal);
            Art.box(X+.215f,Y+S*.88f,.362f,.043f,.365f,.053f,Zinc,0,0,-4*S);
            Art.ball(X+.239f,Y+S*1.09f,.373f,.091f,.091f,.09f,Brass);
            Art.ball(X+.23f,Y+S*.804f,.361f,.058f,.055f,.055f,Charcoal);
            Art.tube(X+.205f,Y+S*.89f,.096f,.082f,.093f,.358f,Zinc,0,0,90);
            Art.box(X+.206f,Y+S*.91f,.151f,.043f,.114f,.129f,Zinc);
            Art.ball(X+.227f,Y+S*.91f,.179f,.034f,.041f,.041f,Brass);
            Art.box(X+.208f,Y+.47f*S,.263f,.053f,.268f,.39f,Red);
            for (float Z : {.109f,.418f})
                Art.ball(X+.239f,Y+.55f*S,Z,.022f,.029f,.03f,Brass);
            for (int32 J = 0; J < 2; ++J)
                stroke(Art,V(X+.249,Y+.47*S+.115*(J ? -1 : 1),.207),V(X+.249,Y+.47*S,.365),.039f,Enamel);
        }
        for (int32 I = 0; I < 8; ++I)
            Art.box(X-1.1f+.329f*I,Y+4.43f,.724f,.305f,1.944f-.162f*(I%3),.136f,I%2 ? Beam : Board,0,0,-16.f);
        for (int32 J = 0; J < 3; ++J)
            Art.box(X,Y+3.528f,1.098f+.178f*J,2.89f-.153f*J,.124f,.157f,J==2 ? Char : Fir,0,2-J*4.f);
        for (float S : {-1.f,1.f})
        {
            Art.box(X+S*1.217f,Y+3.53f,1.098f,.155f,.16f,1.392f,Beam,0,9*S);
            Art.box(X+.65f*S,Y+4.17f,1.262f,.98f,1.09f,.753f,S>0 ? Char : Board,21*S);
            Art.ball(X+.932f*S,Y+3.802f,.848f,.731f,.583f,.532f,Clay,42*S,7,22);
            Art.tube(X+.86f*S,Y+3.755f,.872f,.597f,.636f,.113f,Beam,32*S,90);
            Art.box(X+1.259f*S,Y+3.531f,1.13f,.213f,.218f,.089f,Black);
        }
        // One wheel rolled behind the burning cart and caught in the bank.
        // The other axle is exposed, with a length of tow rope still tied.
        constexpr float RimX = X-1.63f, RimY = Y+3.852f;
        hoop(Art,RimX,RimY,.706f,.639f,.118f,Charcoal);
        hoop(Art,RimX+.051f,RimY,.706f,.543f,.082f,Fir);
        for (int32 I = 0; I < 8; ++I)
        {
            const float A = I*UE_PI/4.f;
            const float Radius=I==3 ? .31f : .57f;
            stroke(Art,V(RimX,RimY,.706),V(RimX,RimY+Radius*FMath::Cos(A),.706+Radius*FMath::Sin(A)),.064f,Split);
            if (I%2) Art.ball(RimX+.109f,RimY+.538f*FMath::Cos(A),.706f+.538f*FMath::Sin(A),.052f,.061f,.061f,Brass);
        }
        Art.tube(RimX+.042f,RimY,.706f,.27f,.27f,.331f,Beam,0,90);
        Art.tube(RimX+.229f,RimY,.706f,.194f,.19f,.053f,Brass,0,90);
        Art.tube(X+.13f,Y+3.879f,.532f,.221f,.22f,3.607f,Beam,0,90);
        for (int32 I=0;I<4;++I) Art.tube(X+1.601f+.045f*I,Y+3.879f,.535f,.289f,.295f,.042f,Brass,0,90);
        stroke(Art,V(X+1.72,Y+3.77,.51),V(X+1.92,Y+3.46,.059),.045f,Brass);
        stroke(Art,V(X+1.92,Y+3.46,.059),V(X+2.13,Y+2.78,.034),.045f,Brass);
        // Broken bushel. A faded red cloth catches on its highest stave.
        const V Bushel(X+.29,Y+2.747,.172);
        for (int32 I=0;I<13;++I)
        {
            const float A=.587f+I*.322f;
            const float H=.287f+.068f*FMath::Sin(A*5);
            Art.box(float(Bushel.X)+.348f*FMath::Cos(A),float(Bushel.Y)+.331f*FMath::Sin(A),
                H*.5f,.036f,.108f,H,I%2 ? Board : Split,A*57.29578f,-14);
        }
        Art.tube(float(Bushel.X),float(Bushel.Y),.051f,.644f,.635f,.073f,Beam);
        Art.box(X+.12f,Y+3.03f,.225f,.336f,.043f,.264f,Red,8,-13,12);
        for (int32 I = 0; I < 18; ++I)
        {
            const float A = I*2.4f, Distance = .034f+.056f*I;
            const float U=X+.439f+.731f*Distance+.55f*Distance*FMath::Cos(A);
            const float W=Y+2.621f-.625f*Distance+.61f*Distance*FMath::Sin(A);
            const float Z=I<4 ? .158f : .062f;
            Art.ball(U,W,Z,.151f,.163f,.129f,I%3 ? Red : Wick,47.f*I,9,13);
            if (I%2) Art.ball(U+.041f,W,Z+.063f,.103f,.044f,.018f,Moss,23.f*I,16);
        }
    }

    void timber(Brush& Art)
    {
        // A snapped logging winch left an entire load hanging on the brake.
        constexpr float X = DuckX, Y = center(DuckX);
        for (float S : {-1.f,1.f})
        {
            Art.box(X,Y+3.81f*S,2.196f,.39f,.438f,4.38f,Beam);
            Art.box(X,Y+3.81f*S,.382f,.82f,.83f,.783f,Charcoal);
            Art.box(X,Y+3.81f*S,.825f,.643f,.674f,.104f,Brass);
            stroke(Art,V(X,Y+3.81*S,2.59),V(X,Y+2.31*S,4.07),.199f,Board);
            Art.box(X,Y+3.81f*S,4.083f,.564f,.634f,.56f,Zinc);
            for (float Z : {1.365f,1.479f})
                Art.box(X+.202f,Y+3.81f*S,Z,.021f,.433f,.062f,Enamel,0,0,8.f*S);
            // The brake cables run from the drums to a pair of brass
            // work lamps above the open banks on either side of the load.
            const float LampX = X+.347f, LampY = Y+2.31f*S;
            stroke(Art,V(X+.292,Y+1.032*S,3.728),V(LampX,Y+1.754*S,3.624),.038f,Char);
            stroke(Art,V(LampX,Y+1.754*S,3.624),V(LampX,LampY,3.96),.038f,Char);
            Art.box(X+.194f,LampY,3.993f,.496f,.141f,.169f,Black);
            Art.tube(LampX,LampY,3.681f,.042f,.042f,.548f,Brass);
            hoop(Art,LampX,LampY,3.354f,.094f,.023f,Brass);
            Art.cone(LampX,LampY,3.222f,.49f,.49f,.19f,Black);
            Art.tube(LampX,LampY,3.152f,.481f,.481f,.043f,Brass);
            Art.ball(LampX,LampY,2.993f,.265f,.265f,.409f,Wick,0,0,0,true);
            Art.tube(LampX,LampY,2.83f,.348f,.348f,.071f,Charcoal);
            Art.tube(LampX,LampY,2.865f,.367f,.367f,.018f,Brass);
            for (int32 I = 0; I < 6; ++I)
            {
                const float Angle = I*UE_PI/3.f+.42f;
                Art.tube(LampX+.16f*FMath::Cos(Angle),LampY+.16f*FMath::Sin(Angle),2.995f,
                         .018f,.018f,.316f,Black);
            }
            Art.tube(X,Y+1.032f*S,3.941f,.511f,.51f,.62f,Black,0,90);
            Art.tube(X+.33f,Y+1.032f*S,3.941f,.359f,.35f,.129f,Brass,0,90);
            Art.tube(X+.405f,Y+1.032f*S,3.941f,.213f,.214f,.053f,Black,0,90);
            Art.tube(X+.432f,Y+1.032f*S,3.941f,.096f,.096f,.056f,Zinc,0,90);
            for (float Dx : {-.181f,.181f})
            {
                Art.tube(X+Dx,Y+1.032f*S,2.814f,.043f,.043f,2.24f,Char);
                for (float Z : {2.363f,2.456f,3.514f})
                    Art.tube(X+Dx,Y+1.032f*S,Z,.072f,.072f,.068f,Brass);
            }
            Art.box(X,Y+.687f*S,1.583f,.506f,.327f,.342f,Red);
            for (int32 I = 0; I < 2; ++I)
            {
                const float Dx = I ? -.119f : .119f;
                stroke(Art,V(X+.281,Y+.687*S+Dx,1.674),V(X+.281,Y+.687*S,1.502),.039f,Enamel,true);
                Art.ball(X+.261f,Y+.687f*S+Dx,1.453f,.026f,.032f,.03f,Brass);
            }
        }
        Art.box(X,Y,4.066f,.461f,8.99f,.344f,Fir);
        Art.box(X,Y,4.303f,.511f,9.11f,.125f,Board);
        Art.tube(X,Y,LogClearance+.251f,.49f,.49f,2.52f,Fir,0,0,90);
        Art.tube(X,Y,2.018f,.445f,.445f,2.445f,Beam,0,0,90);
        // Split bark and stripped cambium catch light on the face of the
        // upper log. A snapped-off branch interrupts the straight edge.
        for (int32 J = 0; J < 9; ++J)
        {
            const float T = -.89f+.211f*J;
            const float Z = 2.018f+.142f*FMath::Sin(2.37f*J);
            const float Face = X+FMath::Sqrt(.223f*.223f-FMath::Square(Z-2.018f));
            Art.ball(Face,Y+T,Z,.031f,.261f+.061f*(J%3),.052f,J%3 ? Board : Split,0,0,8.f-J*1.5f);
        }
        stroke(Art,V(X+.071,Y-.383,2.157),V(X+.187,Y-.577,2.33),.101f,Beam);
        Art.ball(X+.187f,Y-.577f,2.33f,.087f,.102f,.061f,Split);
        for (float S : {-1.f,1.f})
        {
            Art.tube(X,Y+1.272f*S,LogClearance+.251f,.417f,.412f,.028f,Split,0,0,90);
            Art.tube(X,Y+1.288f*S,LogClearance+.245f,.223f,.227f,.016f,Board,0,0,90);
            Art.tube(X,Y+1.228f*S,2.018f,.388f,.391f,.029f,Split,0,0,90);
            Art.tube(X,Y+1.246f*S,2.029f,.159f,.158f,.02f,Board,0,0,90);
            Art.box(X,Y+1.032f*S,1.785f,.537f,.123f,.912f,Char);
            Art.box(X+.286f,Y+1.032f*S,1.793f,.046f,.159f,.104f,Brass);
            for (float Z : {1.464f,2.093f})
                Art.box(X+.271f,Y+1.032f*S,Z,.025f,.128f,.047f,Split);
        }
    }

    void spark(Brush* Art)
    {
        auto& Stone = Art[Trail];
        const float X = SparkX, Y = center(X);
        for (float S : {-1.f,1.f})
        {
            // The pulse has sheared the old survey marks out of alignment.
            // The cut from the upper brass inlay lands on another stone.
            for (int32 I = 0; I < 4; ++I)
            {
                const float H = 3.1f-.493f*I+.23f*S;
                const float Step = Y+S*(3.84f+.379f*I);
                const float U=X-.113f*I;
                Stone.box(U,Step,H*.5f,.61f,.389f,H,I%2 ? Black : Charcoal,0,0,7*S);
                Stone.box(U,Step+S*.063f*H,H-.05f,.683f,.401f,.302f,Zinc,0,0,(I*5-6)*S);
                Stone.box(U,Step,.216f,.766f,.41f,.423f,Crust,0,0,7*S);
                Stone.box(U+.315f,Step,H*.544f,.049f,.103f,H*.68f,I%2 ? Brass : Vein,0,0,7*S,true);
                Stone.box(U+.345f,Step+S*.038f*H,H*.803f,.06f,.223f,.221f,Bronze,0,0,45);
                Stone.box(U+.379f,Step+S*.038f*H,H*.803f,.024f,.112f,.113f,I%2 ? Wick : Ice,0,0,45,true);
            }
            const float Plinth=Y+3.84f*S;
            for (int32 J=0;J<4;++J)
            {
                const float H=.86f+.54f*J;
                const V A(X+.366,Plinth+S*(H-1.56)*.12,H);
                const V B=A+V(.045,S*.23,.15);
                stroke(Stone,A,B,.033f,Ice,true);
                stroke(Stone,B,B+V(-.118,S*.275,-.05),.026f,Vein,true);
            }
            Stone.box(X+.347f,Plinth-S*.131f,.538f,.078f,.351f,.397f,Red,0,0,7*S);
            for (float H : {.467f,.607f})
                Stone.box(X+.397f,Plinth-S*.131f,H,.024f,.252f,.062f,Enamel,0,0,7*S);
            V Point(X+.06,Y,.019);
            for (int32 I=1;I<=11;++I)
            {
                const V Next(X+.245*FMath::Sin(I*1.63f),Y+S*.337*I,.016);
                stroke(Stone,Point,Next,I%2 ? .036f : .051f,I%4 ? Vein : Gold,true);
                if (I%3==1) stroke(Stone,Next,Next+V(.47,S*.19,.001),.022f,Vein,true);
                Point=Next;
            }
        }

        // A displaced echo of the ferry bell, the same crown and three
        // raised bands seen just before the gate fell. Part of the skirt
        // is missing. The light and clapper hang free beneath the split.
        auto& Jewel = Art[Spark];
        Jewel.tube(0,0,.387f,.076f,.074f,.172f,Charcoal);
        Jewel.tube(0,0,.389f,.123f,.127f,.038f,Gold);
        Jewel.ball(0,0,.175f,.474f,.465f,.389f,Bronze);
        Jewel.cone(0,0,.135f,.679f,.684f,.716f,Bronze);
        Jewel.tube(0,0,-.057f,.546f,.544f,.042f,Gold);
        Jewel.tube(0,0,-.178f,.668f,.667f,.036f,Gold);
        Jewel.tube(0,0,-.214f,.691f,.691f,.021f,Vein,0,0,0,true);
        Jewel.tube(0,0,-.226f,.512f,.509f,.016f,Black);
        Jewel.tube(0,0,-.283f,.067f,.066f,.169f,Ice,0,0,0,true);
        Jewel.ball(0,0,-.377f,.161f,.156f,.191f,White,0,0,0,true);
        Jewel.box(.243f,0,.113f,.061f,.188f,.188f,Blue,0,0,45);
        Jewel.box(.28f,0,.113f,.025f,.117f,.117f,White,0,0,45,true);
        const V Crack[]={{.101,.047,.351},{.216,-.032,.271},{.244,.034,.188},{.282,-.011,.112},
            {.237,.083,.009},{.289,.037,-.079},{.305,.131,-.143},{.344,.082,-.224}};
        for (int32 I=1;I<UE_ARRAY_COUNT(Crack);++I)
            stroke(Jewel,Crack[I-1],Crack[I],I%2 ? .024f : .031f,Ice,true);
        for (int32 I=1;I<15;++I)
        {
            const float A=I*Pine::Turn/16.f;
            const float D=.372f+.015f*FMath::Cos(A*3);
            Jewel.box(D*FMath::Cos(A),D*FMath::Sin(A),-.274f-.027f*FMath::Sin(4*A),
                .065f,.144f,.054f,I%4 ? Gold : Bronze,22.5f*I,6,9*FMath::Sin(A*4));
        }

        auto& Ring = Art[Halo];
        // The cracked line of light expands into two offset waves. Fragments
        // rotate across the gap between them, leaving the center visible.
        for (int32 I = 0; I < 32; ++I)
        {
            if (I%8==0 || I%8==7) continue;
            const float A=I*Pine::Turn/32.f;
            const float D=.612f+.064f*FMath::Sin(3*A);
            Ring.box(.149f*FMath::Sin(3*A),D*FMath::Sin(A),D*FMath::Cos(A),.039f,.119f,
                I%8==3 ? .079f : .024f,I%8==3 ? Gold : Ice,0,0,A*57.29578f,true);
            if (I%8<4)
                Ring.box(-.25f*FMath::Sin(A),.849f*FMath::Sin(A),.849f*FMath::Cos(A),
                    .028f,.139f,.024f,Vein,0,0,A*57.29578f,true);
        }
        for (int32 I = 0; I < 28; ++I)
        {
            const float A = I*.548f, D = .76f+(I%5)*.078f;
            Art[Motes].box(D*FMath::Cos(A),D*FMath::Sin(A),.073f*I-.957f,.018f,.021f,
                           I%4 ? .033f : .113f,I%2 ? Ice : Enamel,31*I,17*I,91*I,true);
            if (I%4==0)
                Art[Motes].box(1.17f*FMath::Cos(A),1.17f*FMath::Sin(A),.065f*I-.69f,
                    .056f,.08f,.143f,I%3 ? Bronze : Blue,I*29,23,-I*7);
        }
    }

    V hearthAt(int32 Index)
    {
        if (Index == 0) return V(139.36,center(139.36f)-3.56,.10);
        if (Index == 1) return V(JumpX-.63,center(JumpX)+4.07,1.64);
        return V(DuckX-1.42,center(DuckX)-3.99,.18);
    }

    void fire(Brush& Fuel, Brush& Art, const V& Base)
    {
        // The timbers stay still while the fire breathes above them.
        for (int32 I = 0; I < 7; ++I)
        {
            const float X = .346f*FMath::Cos(2.4f*I), Y = .28f*FMath::Sin(2.4f*I);
            const float H = .537f+.149f*((5*I)%7);
            const float Curl = FMath::Sin(I*1.35f);
            Fuel.box(float(Base.X)+X,float(Base.Y)+Y,float(Base.Z)-.053f,.778f,.194f,.173f,Char,137.f*I,6*Curl,13);
            Art.cone(X,Y,.312f*H,.439f,.387f,.683f*H,Orange,0,7,11*Curl,true);
            Art.cone(X+.093f,Y,.24f*H,.342f,.358f,.514f*H,Wick,0,14,6*Curl,true);
            Art.cone(X-.069f*H,Y+.052f*Curl,.522f*H,.229f,.244f,.662f*H,Orange,0,9,17*Curl,true);
            Art.cone(X-.084f*H,Y+.071f*Curl,.773f*H,.08f,.093f,.546f*H,Orange,0,-11,-9*Curl,true);
            Art.ball(X-.101f*H,Y+.067f*Curl,1.217f*H,.022f,.021f,.082f,Wick,0,22,11*Curl,true);
        }
    }
}

void ApplyTerrain(Valley::FCanvasMesh& Ground, Valley::FCanvasMesh& Trees, unsigned seed)
{
    const int32 FirstBank=Ground.Swatches.Num();
    if (Regions::biome(seed) != Regions::Autumn)
    {
        Regions::ApplyJourney(Ground,Trees,seed);
        Valley::VergeFlora::banks(Ground,seed,FirstBank);
        Gorge::tollBanks(Ground,Regions::biome(seed));
        Gorge::crossing(Ground,Regions::biome(seed));
        Gorge::tracks(Ground,Regions::biome(seed));
        return;
    }
    if (seed)
    {
        Ground.Random.Initialize(int32(seed ^ 0x3456a513u));
        Trees.Random.Initialize(int32(seed ^ 0x37a3d8f2u));
    }
    for (float S : {-1.f,1.f})
    {
        Gorge::profile(Ground,S);
        Gorge::forest(Trees,Ground,S);
        Gorge::litter(Ground,S);
    }
    Gorge::stream(Ground);
    Valley::VergeFlora::banks(Ground,seed,FirstBank);
    Gorge::tollBanks(Ground,Regions::Autumn);
    Gorge::crossing(Ground,Regions::Autumn);
    Gorge::tracks(Ground,Regions::Autumn);
}

void Build(Brush* Art, unsigned seed)
{
    using namespace Gorge;
    const Regions::Biome Region = Regions::biome(seed);
    for (int32 I = 0; I < Count; ++I) Art[I].pieces.clear();
    Brush& Main = Art[Trail];
    scar(Main);
    sign(Main);
    const V Glass=signalPoint();
    Main.tube(float(Glass.X),float(Glass.Y),float(Glass.Z),.421f,.421f,.487f,Wick,0,0,0,true);
    bag(Art[Satchel]);
    wreck(Main);
    timber(Main);
    spark(Art);
    for (float S : {-1.f,1.f})
    {
        // Frame the view of the village with the remains of a toll rail.
        marker(Main,50.f,S,true,Region);
        for (int32 I = 0; I < 5; ++I)
        {
            const float X = 51.14f+I*1.22f;
            Main.box(X,center(X)+S*2.38f,.489f,.162f,.197f,.934f,Beam);
            Main.box(X,center(X)+S*2.38f,.983f,.249f,.248f,.092f,Zinc);
            if (I > 0)
            {
                Main.box(X-.61f,S*2.38f,.692f,1.26f,.129f,.152f,Board);
                Main.box(X-.61f,S*2.38f,.359f,1.26f,.089f,.082f,Beam);
            }
        }
    }
    constexpr float LanternX[] = {58.f,65.3f,73.1f,82.f,94.8f,103.8f,111.f,118.8f,126.5f,131.5f,137.8f};
    for (int32 I = 0; I < 11; ++I)
        marker(Main,LanternX[I],I%2 ? -1.f : 1.f,I%3 == 0,Region);
    if (Region == Regions::Boreal)
    {
        Main.box(DuckX,center(DuckX),4.409f,.559f,9.17f,.12f,0xe2eff7);
        Main.box(SatchelX-.36f,center(SatchelX)+2.3f,2.06f,.364f,2.38f,.122f,0xe2eff7,0,0,1.5f);
        Main.ball(JumpX,center(JumpX),.475f,.362f,2.117f,.089f,0xc8d8ee);
    }
    for (int32 I = 0; I < 3; ++I) fire(Main,Art[Hearth+I],hearthAt(I));
}

void Sample(float Seconds, FTransform* Pose)
{
    using namespace Gorge;
    auto Transform = [](const V& Location, const Rot& Turn, const V& Scale = V::OneVector)
    {
        return FTransform(Turn,Location*100.,Scale);
    };
    Pose[Trail] = FTransform::Identity;
    Pose[Satchel] = Transform(V(SatchelX,center(SatchelX)+SatchelOffset,.624),Rot(0,-9,0),V(1.18,1.18,1.18));
    const V Float(SparkX,center(SparkX),1.25+.116*FMath::Sin(Seconds*2.231f));
    Pose[Spark] = Transform(Float,Rot(7*FMath::Sin(Seconds*1.57f),12*FMath::Cos(Seconds),13*FMath::Sin(Seconds*2.18f)));
    Pose[Halo] = Transform(Float,Rot(6,17*FMath::Sin(Seconds),-39*Seconds));
    Pose[Motes] = Transform(Float,Rot(11,Seconds*29,13));
    for (int32 I = 0; I < 3; ++I)
    {
        const float P = I*2.4f+Seconds*(4.33f+.87f*I);
        const float Heat = .91f+.22f*FMath::Sin(P)+.091f*FMath::Sin(2.24f*P);
        Pose[Hearth+I] = Transform(hearthAt(I),Rot(4+3*Heat,11*I,6*FMath::Cos(P)),
            V(1.1f-.115f*Heat,.89f,Heat)*(I == 1 ? 1.14 : .79));
    }
}
}
