#include "LandscapeRegions.h"
#include "Forest.h"
#include "Road.h"
#include "TownGround.h"

namespace Watch::Regions
{
namespace Terrain
{
    using Mesh = Valley::FCanvasMesh;
    using V = FVector;
    namespace Botany = Valley::Trees;
    namespace Cut = Valley::Leaves;
    using Botany::Ray;
    using Botany::Turn;
    using Botany::Spiral;
    using Botany::Limb;
    using Botany::Spray;
    constexpr int32 Bands = 16;
    constexpr int32 Seam = 53;
    constexpr float Tide = -.75f;
    constexpr uint32 Frost = 0xe1edf5, ShadeIce = 0x759bbb, Needle = 0x224148;
    constexpr uint32 Sand = 0xe6ad61, Ochre = 0xb75031, Limestone = 0xf7cb84;
    constexpr uint32 Shell = 0xffebbc, Reef = 0x489b96, Teal = 0x106578;

    struct FCountry
    {
        Biome Kind;
        float Phase;
        bool ShortRoad;
        explicit FCountry(unsigned Seed, bool Quick = false)
            : Kind(biome(Seed)), Phase(((Seed >> 2)*31271u % 4093u)*(Turn/4093.f)),
              ShortRoad(Quick) {}

        // Width of the level ground, including the cottage foundations at
        // the west end and the three lanes outside the watch posts.
        float apron(float X) const
        {
            const float Town = 22.3f-5.9f*Road::ramp(X,24.f,36.f);
            return Town+(Road::width(X)-Town)*Road::ramp(X,46.f,55.f);
        }

        // A continuous cross-section shared by the two mesh sections.
        // Even the phase of waves matches exactly at their common edge.
        V point(float X, float S, int32 Band) const
        {
            constexpr float Offsets[Bands] = {0,.46f,.81f,1.19f,1.68f,0,.64f,1.61f,
                2.69f,4.94f,7.73f,12.2f,18.4f,27.6f,43.f,70.f};
            // Long ridges fold more slowly than the bank beside the road.
            // Blend to broad shelves before the last widely spaced strips.
            const float Distant = Road::ramp(float(Band),8.f,14.f);
            const float PhaseX = X*(.192f-.121f*Distant)+Phase+S*1.56f;
            const float Width = apron(X);
            const float Drift = FMath::Sin(PhaseX*.61f)*.51f+FMath::Cos(PhaseX*1.77f)*.29f;
            const float Crinkle = FMath::Sin(X*1.27f+Band*.54f+S+Phase);
            const float Edge = Band >= 6 ? 1.f+Drift*(.298f-.18f*Distant)+.033f*Crinkle*(1.f-Distant) : 1.f;
            const float Track = Band > 0 && Band <= 4 ?
                .059f*FMath::Sin(X*.99f+S+Phase)+.034f*FMath::Cos(X*1.77f+S+Band)+.021f*Crinkle : 0.f;
            const float Lateral = (Band >= 5 ? Width : 0.f)+Offsets[Band]*Edge+Track;
            const float Y = Road::center(X)+S*Lateral;
            // Ride a few millimetres over the edge of the village ground
            // plate and feather back under the pavers on either side.
            const float Bed = -.031f+.038f*Road::ramp(X,40.f,45.5f)-.013f*Road::ramp(X,47.f,55.f);
            const float End = (ShortRoad ? Road::ramp(X,71.f,83.f) : Road::ramp(X,146.f,162.f))+
                1.f-Road::ramp(X,-36.f,-20.f);
            const float Wave = FMath::Sin(PhaseX)*.41f+FMath::Sin(PhaseX*1.72f)*.21f;
            if (Kind == Island)
            {
                constexpr float H[Bands] = {0,0,0,0,0,.022f,.13f,.23f,-.16f,Tide,
                    Tide,Tide,Tide,Tide,Tide,Tide};
                const float Sea = Tide+.041f*FMath::Sin(PhaseX*1.86f-Band)+.017f*Crinkle;
                if (Band >= 9) return V(X,Y,Sea);
                const float Shore = Bed+H[Band]*(1.f+.43f*Wave)+
                    (Band == 7 ? .4f*FMath::Max(0.f,Drift) : 0.f);
                return V(X,Y,Shore+(Sea-Shore)*Road::ramp(End,0.f,.82f));
            }
            constexpr float Snow[Bands] = {0,0,0,0,0,.046f,.26f,.43f,.97f,1.31f,2.14f,
                3.73f,5.44f,7.12f,9.8f,13.1f};
            constexpr float Dune[Bands] = {0,0,0,0,0,.024f,.1f,.19f,.37f,.68f,1.26f,
                2.3f,2.97f,2.11f,4.9f,7.2f};
            const float Shelves = FMath::Sin(PhaseX+Band*.31f+Wave)*.38f+
                FMath::Cos(PhaseX*1.92f+Band*.18f)*.21f+.056f*Crinkle*(1.f-Distant);
            const float Height = Kind == Boreal ? Snow[Band]*(1.f+Shelves) :
                Dune[Band]*(1.f+FMath::Sin(PhaseX*.44f+Band*1.17f)*.67f+.23f*Wave);
            const float Shoulder = 1.f+.36f*FMath::Cos(Y*.173f+Phase)+.16f*FMath::Sin(Y*.37f+X*.04f);
            return V(X,Y,Bed+Height+End*Shoulder*(Kind == Boreal ? 3.41f : 1.65f));
        }

        uint32 paint(int32 Band, double Z) const
        {
            constexpr uint32 Winter[Bands] = {0xa6978d,0x83787a,0xaba4a0,0xc6c5c3,0xd1dce4,
                Frost,0xc4d6e7,Frost,0xc3d7e6,0xabc3d8,0x728fa6,0x59778d,
                0x7997ae,0x4f6e87,0x91a9ba,Frost};
            constexpr uint32 Canyon[Bands] = {0xcf8b54,0xb46e46,0xcf8553,0xe4995a,0xeab266,
                0xe3a25b,0xf7c575,0xe6af62,0xd78948,0xf1b16e,0xe4995a,0xe9ab68,
                0xc97744,0xaa613c,0xf7bb80,0xd48b5e};
            constexpr uint32 Coast[Bands] = {0xb99469,0x9c7e58,0xb99562,0xdab677,0xf8dd9f,
                0xf5dda8,0xefcd88,0xffe4a4,0xbe9e69,0x9edcc1,0x50caba,0x24ada9,
                0x1a929e,0x137490,0x145d80,0x174568};
            if (Kind == Island) return Z < -.57 && Band < 9 ? 0x68b6a9 : Coast[Band];
            if (Kind == Desert) return Canyon[Band];
            return Z > 14. ? Frost : Winter[Band];
        }
    };

    void beach(Mesh& B, const V* Last, const V* Next, int32 Row)
    {
        // Three separate laces of surf, with gaps opening above the troughs.
        for (int32 I = 0; I < 3; ++I)
        {
            const int32 Band = 9+I;
            auto Crest = [&](const V* Strip)
            {
                const double Factor = I == 0 ? .026 : .42+.28*FMath::Sin(Strip[0].X*.73+I);
                return Strip[Band]+(Strip[Band+1]-Strip[Band])*Factor+V(0,0,.028);
            };
            const V A = Crest(Last), D = Crest(Next);
            const V W = (Last[Band+1]-Last[Band])*B.Span(.018f,.116f);
            if (!I || FMath::Sin(Row*.21f+I) > .14f)
            {
                B.Face(A,D,A+W,I ? 0xacedd9 : 0xe9fff0);
                B.Face(A+W,D,D+W*.54,I ? 0x89dbd2 : 0xabefe3);
            }
            for (int32 J = 0; J < 2; ++J)
            {
                const V Ripple = A+W*B.Span(.38f,2.14f)+V(B.Span(-.17f,.47f),0,.031);
                B.Face(Ripple,Ripple+V(.47,0,.016),Ripple+W*.26,0x90ded4);
            }
        }
    }

    void ribbon(Mesh& B, const FCountry& Land, int32 From, int32 Until)
    {
        for (float S : {-1.f,1.f})
        {
            V Last[Bands];
            for (int32 Row = 0; Row <= 2*(Until-From); ++Row)
            {
                const float X = From+.5f*Row;
                V Next[Bands];
                for (int32 I = 0; I < Bands; ++I) Next[I] = Land.point(X,S,I);
                if (Row)
                {
                    for (int32 I = 0; I < Bands-1; ++I)
                    {
                        const double Z = (Last[I].Z+Next[I].Z+Last[I+1].Z+Next[I+1].Z)*.25;
                        const uint32 Tint = Land.paint(I,Z);
                        const float Light = .998f+.031f*FMath::Sin(X*.47f+S+.76f*I)+B.Span(-.026f,.02f);
                        const int32 Start = B.Positions.Num();
                        B.Quad(Last[I],Last[I+1],Next[I+1],Next[I],Tint,V::UpVector,Light);
                        if (X > 134 && I < 8)
                        {
                            // Soot radiates from the broken knot beneath the
                            // survivor. The outer tips follow the blast rays.
                            for (int32 Id = Start; Id < B.Positions.Num(); ++Id)
                            {
                                const V D = B.Positions[Id]*.01-V(141.25,0,0);
                                const float A = float(FMath::Atan2(D.Y,D.X));
                                const float R = 3.63f+.58f*FMath::Sin(A*5)+.53f*FMath::Cos(A*9);
                                const float Weight = Road::ramp(float(D.Size()),R-1.1f,R+1.02f);
                                B.Colors[Id] = FMath::Lerp(FLinearColor(.056f,.043f,.043f),
                                                          B.Colors[Id],Weight);
                            }
                        }
                    }
                    if (Land.Kind == Island) beach(B,Last,Next,Row);
                }
                for (int32 I = 0; I < Bands; ++I) Last[I] = Next[I];
            }
        }
    }

    // Strata have a common ragged outline with ledges and intermittent
    // undercuts. At a distance the same shape reads as a flat-topped mesa,
    // an outcrop of sea stacks or a blue, snow-capped granite buttress.
    V stack(Mesh& B, Biome Kind, const V& Base, float Width, float H, bool Tall)
    {
        constexpr int32 N = 14;
        constexpr uint32 Red[] = {0x99462f,0xb95132,0x8b4537,0xd1774a,0xcf7147,0xc6603d,0x8e422d,0xe79a5b};
        constexpr uint32 Slate[] = {0x395569,0x446275,0x516a7e,0x48617a,0x7691a9,0xaac3d4,0xe1eefc,0xd0e1ea};
        constexpr uint32 Stone[] = {0x29585b,0x325256,0x54605b,0x65665b,0x60764d,0x4e732f,0x669144,0x72994d};
        constexpr float Height[] = {-.63f,.17f,.24f,.51f,.56f,.67f,.9f,.92f,1.f};
        constexpr float Rim[] = {1.33f,1.01f,.88f,.75f,.83f,.71f,.69f,.75f,.65f};
        const float Spin = B.Span(0,Turn);
        const float Dip = B.Span(-.28f,.19f);
        const float Slender = B.Span(.49f,1.16f);
        const float Cap = B.Span(.52f,1.27f);
        const float Tilt = B.Span(.09f,.51f);
        const float Tone = B.Span(.83f,1.12f);
        const V Lean = Ray(Spin)*double(Tilt*Width);
        const V Along = Ray(Spin+1.34f), Across(-Along.Y,Along.X,0);
        V Radial[N], Prior[N];
        float Cracks[N];
        for (int32 I = 0; I < N; ++I)
        {
            const V D = Ray(Turn*I/N);
            Radial[I] = (Along*D.X+Across*(D.Y*Slender))*Width*B.Span(.79f,1.24f);
            Cracks[I] = B.Span(-.043f,.037f)+Dip*float(D.X)*.54f;
        }
        const int32 Rows = Tall ? 8 : 3;
        for (int32 Row = 0; Row <= Rows; ++Row)
        {
            const int32 Layer = Tall ? Row : Row == 0 ? 0 : Row == 1 ? 3 : Row == 2 ? 6 : 8;
            V Ring[N];
            for (int32 I = 0; I < N; ++I)
            {
                const float Z = Height[Layer]+Cracks[I]*(.49f+.51f*Height[Layer]);
                const float Ledge = Rim[Layer]*(1.f+(Cap-1.f)*FMath::Max(0.f,Z));
                Ring[I] = Base+Lean*Z+Radial[I]*(Ledge+B.Span(-.048f,.041f))+V(0,0,H*Z);
            }
            if (Row)
            {
                const uint32 Color = Kind == Desert ? Red[Layer-1] :
                    Kind == Boreal ? Slate[Layer-1] : Stone[Layer-1];
                for (int32 I = 0; I < N; ++I)
                {
                    const int32 J = (I+1)%N;
                    const V Normal = (Radial[I]+Radial[J]).GetSafeNormal();
                    const int32 Start=B.Positions.Num();
                    B.Quad(Prior[I],Prior[J],Ring[J],Ring[I],Color,Normal,Tone*B.Span(.84f,1.09f));
                    if (Width>3.1f && H>3.8f)
                    {
                        // Each flank has a separate sunward face and cool
                        // stains that run from the cap down to the talus.
                        for (int32 K=Start;K<B.Positions.Num();++K)
                        {
                            const V P=B.Positions[K]*.01;
                            const float Groove=float(FMath::Sin(.41*P.X+.632*P.Y+.18*P.Z));
                            const float Edge=float(FMath::Cos(1.37*P.Z+.18*P.Y+.5*Groove));
                            const float Angle=float(.116*Normal.Y-.092*Normal.X);
                            const float T=.93f+.126f*Groove+.053f*Edge+Angle;
                            FLinearColor& C=B.Colors[K];
                            C.R*=T;
                            C.G*=T+.036f;
                            C.B*=T+.087f-.069f*Groove;
                        }
                        if ((Layer==3 || Layer==6) && I%3)
                        {
                            // A narrow streak follows the actual face of
                            // the wall, so its edge stays put in profile.
                            const V A=Prior[I], C=Ring[J], D=Ring[I];
                            const double Cut=I%2 ? .61 : .38;
                            const V U=FMath::Lerp(A,D,Cut);
                            const V Tip=FMath::Lerp(A,C,Cut+.11);
                            const V Rise=Normal*.032;
                            const uint32 SeamTint=Kind==Boreal ? 0xaccad9 :
                                Kind==Desert ? 0xdb8b57 : 0x80946d;
                            B.Face(U+Rise,Tip+Rise,FMath::Lerp(U,D,.18)+Rise,SeamTint,Normal,.91f);
                        }
                    }
                    if (Tall && I%3 == 0 && Layer < 6)
                    {
                        const V Heel = (Prior[I]+Prior[J])*.5+Normal*(.14*Width);
                        const V Shoulder = (Ring[I]+Ring[J])*.5+Normal*(.073*Width);
                        B.Quad(Prior[I],Heel,Shoulder,Ring[I],Color,Normal,Tone*.89f);
                        B.Quad(Prior[J],Heel,Shoulder,Ring[J],Color,Normal,Tone*.63f);
                        B.Face(Ring[I],Ring[J],Shoulder,Color,V::UpVector,Tone*1.12f);
                    }
                    if (Row == Rows)
                    {
                        const V Peak = Base+Lean+V(0,0,H*(Kind == Desert ? 1.031 : 1.14));
                        B.Face(Ring[I],Ring[J],Peak,Kind == Boreal ? Frost :
                            Kind == Desert ? Limestone : 0x94ac52,V::UpVector,B.Span(.86f,1.13f));
                    }
                }
            }
            for (int32 I = 0; I < N; ++I) Prior[I] = Ring[I];
        }
        return Base+Lean+V(0,0,H*(Kind == Desert ? 1.031 : 1.14));
    }

    void fir(Mesh& B, const V& Foot, float H, bool Close)
    {
        const float Spin = B.Span(0,Turn);
        const float Spread = B.Span(.142f,.224f);
        const float Droop = B.Span(.054f,.138f);
        const float Loading = B.Span(.24f,.98f);
        const uint32 Fir = Loading > .56f ? Needle : 0x335c53;
        const V Axis = V(0,0,H)+Ray(Spin)*(H*B.Span(.024f,.089f));
        Limb(B,Foot,Foot+Axis*.98,H*.023f,H*.003f,0x523932,6);
        const int32 Whorls = Close ? B.Random.RandRange(7,9) : B.Random.RandRange(5,6);
        const int32 Arms = Close ? 6 : 5;
        const float Lower = B.Span(.154f,.348f);
        for (int32 I = 0; I < 5; ++I)
        {
            const V D = Ray(Spin+I*Spiral);
            const V Base = Foot+Axis*(Lower*(.26+.129*I));
            Limb(B,Base,Base+D*(H*.068)-Axis*B.Span(.013f,.045f),H*.009f,.013f,0x493830,4);
        }
        for (int32 J = 0; J < Whorls; ++J)
        {
            const float T = float(J)/Whorls;
            const float Level = Lower+(1.f-Lower)*T;
            for (int32 I = 0; I < Arms; ++I)
            {
                if (J > 0 && J+2 < Whorls && B.Span(0,1) < .12f) continue;
                const V F = Ray(Spin+Spiral*J+Turn*I/Arms+B.Span(-.23f,.23f));
                const V W(-F.Y,F.X,0);
                const float Reach = FMath::Min(Close ? 2.07f : 3.22f,
                    H*Spread*(1.f-.74f*T)*B.Span(.74f,1.21f));
                const V Fork = Foot+Axis*(Level+B.Span(-.034f,.044f));
                const V End = Fork+F*Reach-Axis*(Droop*(1.f-.78f*T)*B.Span(.77f,1.14f));
                const float Depth = H*(.037f-.021f*T);
                const float Light = B.Span(.72f,.98f)+.21f*T;
                // The dark needles overhang the individual lobes of snow.
                // Two different profiles share the same curved keel.
                const V Up=V::UpVector+F*.39;
                const double Curl=.44*FMath::Sin(2.48*I+.76*J);
                Cut::frond(B,(I+J)%3,Fork,End,W*(Reach*.545),V(0,0,Depth*.85),Up,Depth*.69,
                           Fir,0x588873,Light*1.13f,Close ? 3 : 2,Curl,I%2!=0);
                if (Close && J < Whorls-2)
                {
                    // Small drooping fans catch the light through gaps
                    // in the snow, breaking up the edge of each bough.
                    for (int32 Tuft = 0; Tuft < 3; ++Tuft)
                    {
                        const V Root = Fork+(End-Fork)*(.33+.184*Tuft);
                        const V Tip = Root+(F*.33+W*(Tuft%2 ? .247 : -.235))*Reach-Axis*.044;
                        Cut::frond(B,Cut::Hemlock,Root,Tip,(W*.72-F*(Tuft%2 ? .41 : -.43))*(Reach*.227),
                                   V(0,0,Depth*.22),Up+W*(Tuft%2 ? .76 : -.61),Depth*.2,
                                   Fir,0x4f7961,Light*1.22f,1,Curl);
                    }
                }
                if (J+2 < Whorls && B.Span(0,1) > Loading+.24f*T) continue;
                // The ends of the boughs stay exposed under the snow cap.
                const V Start = Fork+Axis*.037, Peak = (Fork+End)*.5+V(0,0,Depth*(1.51+Loading*.42));
                const V Lip = End-F*(Reach*B.Span(.059f,.243f))+Axis*.014;
                for (float S : {-1.f,1.f})
                {
                    const V Edge = (Fork+End)*.5+W*(Reach*B.Span(.29f,.418f)*S)+V(0,0,Depth*.51);
                    // A broken snow line curves around the branch. Keep
                    // icicles anchored at its outer edge.
                    if(S<0.f)
                    {
                        const V Arch=Peak-(Start+Lip)*.5;
                        Cut::frond(B,Cut::SnowFir,Start,Lip,W*(Reach*.49),Arch*.68,Up,
                                   Depth*.79,0xb8d4e6,Frost,Light*1.31f,Close ? 3 : 2,-Curl,J%2!=0);
                    }
                    if (Close && J < 3 && B.Span(0,1) < .36f)
                    {
                        const V Icicle = Edge-Axis*B.Span(.027f,.073f);
                        B.Face(Edge,Edge+F*.043,Icicle,0xbad8eb,W*S);
                        B.Face(Edge,Edge+W*.034,Icicle,Frost,F);
                    }
                }
            }
        }
        for (int32 I = 0; I < 4; ++I)
        {
            const V D = Ray(Spin+I*Spiral);
            Cut::frond(B,Cut::SnowFir,Foot+Axis*.84,Foot+Axis*1.044+D*(H*.036),
                V(-D.Y,D.X,0)*(.052*H),D*(H*.023),D,.021*H,ShadeIce,Frost,1.24f,2);
        }
    }

    void birch(Mesh& B, const V& P, float H)
    {
        const float Spin = B.Span(0,Turn);
        const V Lift = V(0,0,H)+Ray(Spin)*(.11*H);
        Limb(B,P,P+Lift,H*.019f,H*.004f,0xb6ad99,6);
        for (int32 I = 0; I < 12; ++I)
        {
            const V Axis = Ray(Spin+I*Spiral);
            const V Cross(-Axis.Y,Axis.X,0);
            const V Mark = P+Lift*(.07+.069*I);
            const float Girth = (.02f-.001f*I)*H;
            Limb(B,Mark,Mark+Lift*.007,Girth,Girth+.002f,0x544a4a,6);
            if (I < 2) continue;
            const V Upper = Mark+Lift*.163+Axis*(H*B.Span(.087f,.169f));
            Limb(B,Mark,Upper,H*.009f,H*.003f,0x806e62,5);
            Limb(B,Mark+V(0,0,.035),Upper+V(0,0,.036),H*.006f,H*.002f,Frost,4);
            for (int32 Tip = -1; Tip <= 1; ++Tip)
            {
                const V Bud=Upper+Cross*(H*Tip*.081)+Lift*B.Span(.052f,.19f)+Axis*(H*.024);
                Limb(B,Upper,Bud,H*.004f,H*.001f,0x534049,3);
                if (Tip)
                    Cut::frond(B,Cut::WinterTwig,Upper,Bud+Lift*.067,
                        (Cross+Axis*(Tip*.36))*(H*.097),Axis*(.035*H),Axis,H*.011,
                        0x766c6a,0xb8c7cf,.97f,1,.44*Tip);
            }
        }
    }

    void cactus(Mesh& B, const V& Foot, float H)
    {
        const float Spin = B.Span(0,Turn);
        const V Across = Ray(Spin);
        const V Lift(0,0,H);
        const float R = H*B.Span(.033f,.065f);
        auto Bud = [&](const V& Root, const V& Tip, float Radius)
        {
            const V D = Tip-Root;
            Limb(B,Root,Tip,Radius,Radius*.92f,0x47755a,9);
            Limb(B,Tip,Tip+V(0,0,Radius),Radius*.92f,Radius*.11f,0x74a15e,9);
            for (int32 I = 0; I < 9; ++I)
            {
                const V Ridge = Ray(Turn*I/9)*Radius;
                const V E = Root+Ridge;
                B.Quad(E,E+V(-Ridge.Y,Ridge.X,0)*.087,E+D-Ridge*.078+V(-Ridge.Y,Ridge.X,0)*.079,
                       E+D-Ridge*.078,0xabc36f,Ridge);
            }
            const V Flower = Tip+V(0,0,Radius*.77);
            for (int32 I = 0; I < 6; ++I)
                Spray(B,Flower,Flower+Ray(Spin+I*Turn/6)*(Radius*.67)+V(0,0,Radius*.76),
                    Ray(Spin+I*Turn/6+1.57f)*(Radius*.29),.18f*Radius,I%2 ? 0xf44634 : 0xff9734,1.2f);
        };
        Bud(Foot,Foot+Lift,R);
        const int32 Branches = B.Random.RandRange(0,3);
        for (int32 I = 0; I < Branches; ++I)
        {
            const V Dir = I == 0 ? Across : Ray(Spin+Spiral*I);
            const V Start = Foot+Lift*B.Span(.23f,.57f);
            const V Curve = Start+Dir*(H*B.Span(.083f,.126f))+Lift*.012;
            const V Elbow = Curve+Dir*(H*.062)+Lift*.068;
            Limb(B,Start,Curve,.79f*R,.81f*R,0x547651,7);
            Limb(B,Curve-Dir*.026,Elbow,.82f*R,.76f*R,0x547651,7);
            Bud(Elbow-V(0,0,.3*R),Elbow+Lift*B.Span(.12f,.324f),.74f*R);
        }
    }

    void acacia(Mesh& B, const V& P, float H)
    {
        const V Lift(0,0,H);
        const float Spin = B.Span(0,Turn);
        const V Knot = P+Lift*B.Span(.29f,.49f)+Ray(Spin)*(H*.119);
        const float Reach = B.Span(.74f,1.32f);
        const V Wind = Ray(Spin+.41f)*(H*B.Span(.017f,.219f));
        Limb(B,P,Knot,H*.041f,H*.029f,0x512f27,8);
        for (int32 I = 0; I < 7; ++I)
        {
            const V D = Ray(I*Spiral+Spin);
            const V Elbow = Knot+D*(H*.18)+Lift*B.Span(.072f,.21f);
            const V Branch = P+Wind+D*(I == 0 ? .054*H : B.Span(.33f,.51f)*H*Reach)+Lift*B.Span(.71f,.99f);
            Limb(B,Knot,Elbow,H*.025f,H*.018f,0x5c392d,5);
            Limb(B,Elbow,Branch,H*.018f,H*.005f,0x6d432e,5);
            for (int32 J = 0; J < 9; ++J)
            {
                const V Tip = Ray(Spin+J*Turn/9);
                const V Edge = Branch+Tip*(H*B.Span(.173f,.317f))+Lift*B.Span(-.024f,.061f);
                const V Across(-Tip.Y,Tip.X,0);
                Cut::frond(B,Cut::Acacia,Branch-Lift*.053,Edge+Tip*(H*.033),
                    Across*(H*.154),Lift*.071,V::UpVector+Tip*.42,.067*H,
                    0x585c33,I%3 ? 0x97aa4b : 0xb0bf61,B.Span(.87f,1.31f),2,.43*FMath::Sin(Spin+I+J));
                if ((I+J)%3 == 0)
                {
                    const V Offshoot = Edge-Wind*.13+Tip*(H*.053)-Lift*.089;
                    Limb(B,Branch-Lift*.073,Offshoot,.027f,.012f,0x56372c,4);
                    Cut::frond(B,Cut::Acacia,Offshoot,Offshoot+Wind*.18+Tip*(H*.155)-Lift*.082,
                        Across*(H*.089),Lift*.043,Tip+V::UpVector,.047*H,0x7c7b46,0xc6b765,1.1f,1);
                }
            }
        }
    }

    void palm(Mesh& B, const V& P, float H, bool Close)
    {
        // A bent, ringed trunk and curved fronds. Each blade separates into
        // leaflets with a folded ridge in the canopy closest to the player.
        const float Spin = B.Span(0,Turn);
        const V Lean = Ray(Spin)*(H*B.Span(.071f,.397f));
        const V Curve = Ray(Spin+1.571f)*(H*B.Span(-.114f,.111f));
        V Crown = P;
        const int32 Rings = Close ? 14 : 7;
        for (int32 I = 0; I < Rings; ++I)
        {
            const float T = float(I+1)/Rings, R = H*(.033f-.021f*T+.009f*T*T);
            const V Next = P+Lean*(T*(1.8-T))+Curve*FMath::Sin(T*UE_PI)+V(0,0,H*T);
            Limb(B,Crown,Next,R*1.17f,R*.982f,I%3 ? 0x916541 : 0x73462e,6);
            if (Close) Limb(B,Crown,Crown+(Next-Crown)*.12,R*1.2f,R*1.18f,0xc79258,6);
            Crown = Next;
        }
        const int32 Arms = Close ? B.Random.RandRange(11,15) : 9;
        const float Fan = B.Span(.82f,1.23f);
        const float Curl = B.Span(.43f,.62f);
        const uint32 Green = B.Span(0,1) < .47f ? 0x497b45 : 0x65902d;
        for (int32 I = 0; I < Arms; ++I)
        {
            const V D = Ray(Spin+I*Spiral);
            const V W(-D.Y,D.X,0);
            const float Tier = I/float(Arms);
            const float Reach = H*B.Span(.317f,.481f)*(1.f-.44f*Tier)*Fan;
            const int32 Sections = Close ? 10 : 4;
            const uint32 Color = I < 2 ? 0x436732 : I%3 == 0 ? 0x96ae3c : Green;
            auto Midrib = [&](float T)
            {
                return Crown+D*(Reach*T)+Curve*(T*T)+V(0,0,H*T*(.344+.32*Tier-Curl*T));
            };
            // A long feathered blade follows a rising arc and then
            // droops past the tip. A solid, pale midrib remains visible
            // through the cuts in the leaf and from the underside.
            FRandomStream Local=Botany::stream(B,Sections*6);
            const V End=Midrib(1.f);
            const V Arch=Midrib(.5f)-(Crown+End)*.5;
            const double Fold=Reach*Local.FRandRange(.067f,.175f);
            Cut::frond(B,Cut::Palm,Crown,End,W*(Reach*Local.FRandRange(.197f,.293f)),
                       Arch,V::UpVector+D*.45,Fold,0x325837,Color,1.32f,
                       Close ? 7 : 4,Local.FRandRange(-.74f,.74f),I%2==1);
            for (int32 J = 0; J < Sections; ++J)
            {
                const float T = float(J)/Sections, U = float(J+1)/Sections;
                const V A = Midrib(T), Next = Midrib(U);
                const float Rib = .0032f*H*(1.1f-T);
                B.Quad(A-W*Rib,Next-W*Rib,Next+W*Rib,A+W*Rib,0x9ea452);
            }
            if (I < 4 && Close)
            {
                const V Nut = Crown+D*(H*.036)-V(0,0,.16);
                Limb(B,Nut,Nut+V(0,0,.18),.064f,.133f,0x8f5c2b,6);
                Limb(B,Nut+V(0,0,.18),Nut+V(0,0,.27),.133f,.053f,0xaf8034,6);
            }
        }
    }

    // Stilt roots and curved strap leaves give the low coastal canopy
    // a different silhouette from the taller wind-bent palms.
    void pandanus(Mesh& B, const V& P, float H)
    {
        const float Turn0 = B.Span(0,Turn);
        const V Fork = P+V(.09,-.033,.37*H);
        for (int32 I = 0; I < 7; ++I)
        {
            const V D = Ray(Turn0+Spiral*I);
            const V Root = P+D*(H*.22);
            const V Arch = Root+V(0,0,H*.19)-D*(H*.051);
            Limb(B,Root,Arch,.053f,.083f,0x6e503f,5);
            Limb(B,Arch,Fork,.084f,.09f,0x88664c,5);
        }
        for (int32 I = 0; I < 3; ++I)
        {
            const V Crown = Fork+Ray(Turn0+I*Spiral)*(.131*H)+V(0,0,(.31-.071*I)*H);
            Limb(B,Fork,Crown,.123f,.079f,0x76513e,7);
            for (int32 J = 0; J < 15; ++J)
            {
                const V F = Ray(Turn0+J*Spiral);
                const V W(-F.Y,F.X,0);
                const V Mid = Crown+F*(.171*H)+V(0,0,H*(.078+.011*J));
                const V Tip = Crown+F*(H*B.Span(.31f,.46f))+V(0,0,H*(-.17+.023*J));
                Cut::frond(B,J%3 ? Cut::Palm : Cut::Sage,Crown,Tip,W*(.086*H),
                           Mid-(Crown+Tip)*.5,V::UpVector+F*.6,H*.031,
                           0x376d46,J%3 ? 0x77a953 : 0xb6c43c,1.26f,3,.41*FMath::Cos(3.7*J));
            }
            const V Fruit = Crown-V(0,0,H*.102);
            Limb(B,Fruit,Crown,.09f,.02f,0x6b8031,5);
            for (int32 J = 0; J < 8; ++J)
            {
                const V F = Ray(J*Turn/8);
                Spray(B,Fruit-V(0,0,.11),Fruit+F*.122+V(0,0,.073),
                    V(-F.Y,F.X,0)*.062,.049f,J%3 ? 0xf68b2e : 0xc35324,1.1f);
            }
        }
    }

    void yucca(Mesh& B, const V& P, float H)
    {
        const V Lift(0,0,H);
        const float Spin = B.Span(0,Turn);
        const V Fork = P+Lift*.38+Ray(Spin)*(.071*H);
        Limb(B,P,Fork,.156f,.101f,0x70503c,7);
        for (int32 I = 0; I < 4; ++I)
        {
            const V D = Ray(Spin+I*Spiral);
            const V Joint = Fork+D*(.194*H)+Lift*.061;
            const V Tip = Joint+Lift*B.Span(.129f,.411f);
            Limb(B,Fork,Joint,.09f,.076f,0x69412e,6);
            Limb(B,Joint,Tip,.08f,.051f,0x986741,6);
            for (int32 J = 0; J < 21; ++J)
            {
                const V Axis = Ray(I+J*Spiral);
                const V Wing(-Axis.Y,Axis.X,0);
                const V Blade = Tip+Axis*(H*.149)+Lift*(J*.014-.127);
                if (J%3==0)
                    Cut::frond(B,Cut::Sage,Tip,Blade+Axis*(H*.027),Wing*(H*.062),Lift*.026,
                               V::UpVector+Axis,.02*H,0x54764b,0x9aa755,1.23f,2,.42);
                else Spray(B,Tip,Blade,Wing*(H*.032),.017f*H,J<6 ? 0xb07036 : 0x688853,1.05f);
            }
            if (I%2) continue;
            Limb(B,Tip,Tip+Lift*.234,.023f,.012f,0x8e8534,5);
            for (int32 J = 0; J < 13; ++J)
            {
                const V Axis = Ray(Spin+J*Spiral);
                const V FlowerHead = Tip+Lift*(.153+.007*J);
                Spray(B,FlowerHead,FlowerHead+Axis*(.042*H)+Lift*.037,
                    V(-Axis.Y,Axis.X,0)*.051,.035f,0xffe4a0,1.14f);
            }
        }
    }

    void grove(Mesh& B, Biome Kind, const V& P, int32 I, bool Close)
    {
        float H = B.Span(4.9f,Close ? 10.3f : 15.4f);
        if (Kind==Boreal && P.X>48.)
        {
            const float Offset=float(FMath::Abs(P.Y/(P.X-6.)+.17));
            const float Opening=1.f-Road::ramp(Offset,.125f,.236f);
            const float Limit=FMath::Max(4.26f,float(.18*(P.X-10.)-P.Z+1.41));
            H=FMath::Lerp(H,FMath::Min(H,Limit),Opening);
        }
        if (Kind == Island)
        {
            if (I%4 == 2) pandanus(B,P,FMath::Min(4.2f,H*.431f));
            else palm(B,P,H*.94f,Close);
        }
        else if (Kind == Desert)
        {
            if (I%4 == 1) acacia(B,P,H*.54f);
            else if (I%5 == 0) yucca(B,P,H*.41f);
            else cactus(B,P,H*B.Span(.24f,.49f));
        }
        else if (I%5 == 3) birch(B,P,H*.75f);
        else fir(B,P,H,Close);
    }

    void mound(Mesh& B, const V& P, float Length, float Width, float H, uint32 Color)
    {
        const float Spin = B.Span(-.31f,.31f);
        const V X = Ray(Spin)*Length, Y = Ray(Spin+1.571f)*Width;
        const int32 First=B.Positions.Num();
        const double Phase=P.X*1.77+P.Y*.83;
        const V Peak = P+X*(.143+.23*FMath::Cos(Phase))+V(0,0,H);
        auto Edge = [&](int32 I)
        {
            const double T=double(I%8)*.785398163397;
            const double Lobe=1.+.17*FMath::Sin(3.*T+Phase)+.13*FMath::Cos(2.*T-Phase*.89);
            return P+(X*FMath::Cos(T)+Y*FMath::Sin(T))*Lobe-V(0,0,.016);
        };
        for (int32 I = 0; I < 8; ++I)
        {
            const V A = Edge(I), D = Edge(I+1);
            const V U = (A+Peak)*.5+V(0,0,.29*H), W = (D+Peak)*.5+V(0,0,.29*H);
            B.Quad(A,D,W,U,Color,V::UpVector,.96f);
            B.Face(U,W,Peak,Color,V::UpVector,B.Span(.96f,1.07f));
        }
        for (int32 I=First;I<B.Positions.Num();++I)
        {
            const V Offset=B.Positions[I]*.01-Peak;
            const auto Gradient=V(Offset.X,Offset.Y,.83*Length).GetSafeNormal();
            B.Normals[I]=FMath::Lerp(B.Normals[I],Gradient,.78).GetSafeNormal();
        }
    }

    void verge(Mesh& B, Biome Kind, const V& P, float H, bool Bloom)
    {
        const float Spin = B.Span(0,Turn);
        const uint32 Root = Kind == Island ? 0x366538 : Kind == Desert ? 0x6e814b : 0x66644f;
        const uint32 Blade = Kind == Island ? 0x87a83d : Kind == Desert ? 0x9da65b : 0xccdded;
        const int32 Tile=Kind==Island ? Cut::Fern : Kind==Desert ? Cut::Sage : Cut::SeedHeads;
        for (int32 I = 0; I < 7; ++I)
        {
            const V F = Ray(Spin+Spiral*I), W(-F.Y,F.X,0);
            const V End = P+F*(H*B.Span(.27f,.79f))+V(0,0,H*B.Span(.43f,1.1f));
            if (I>=3 && (I>=5 || H<.34f)) continue;
            const bool Low=Kind==Boreal || I==2;
            const V Bow=V(0,0,H*(Low ? .093 : .241));
            Cut::frond(B,I==2 ? Cut::Grass : Tile,P-V(0,0,.016),End,
                W*(H*(Low ? .62 : .41)),Bow,F+V::UpVector*.84,H*.082,Root,Blade,
                Kind==Boreal ? 1.13f : 1.39f,H>.34f ? 2 : 1,.51*FMath::Cos(Spin+I));
        }
        if (!Bloom) return;
        const V Top = P+V(.03,.013,1.35*H);
        Limb(B,P,Top,H*.024f,H*.012f,Root,3);
        if (Kind == Boreal)
        {
            for (int32 I = 0; I < 4; ++I)
            {
                const V Berry = Top+Ray(Spin+I*Spiral)*(.068*H)-V(0,0,H*I*.082);
                Limb(B,Berry,Berry+V(0,0,H*.097),.063f*H,.048f*H,0xd02b32,4);
                B.Face(Berry+V(.026,0,.085*H),Berry+V(0,.02,.095*H),Berry+V(-.021,0,.125*H),Frost);
            }
        }
        else
        {
            for (int32 I = 0; I < 7; ++I)
            {
                const V D = Ray(Spin+I*Spiral);
                const V Axis = Top-V(0,0,I*H*.069);
                Spray(B,Axis,Axis+D*(H*.15)+V(0,0,H*.157),V(-D.Y,D.X,0)*(H*.098),
                    H*.057f,I%3 ? 0xe64422 : 0xffbf3d,1.24f);
            }
        }
    }

    void grit(Mesh& B, Biome Kind, const V& P, int32 I)
    {
        const float Angle = B.Span(-.33f,.33f);
        const V L = Ray(Angle), W(-L.Y,L.X,0);
        if (Kind == Island && I%6 == 0)
        {
            // Radial pleats catch light on the outer lips of scallop shells.
            for (int32 J = 0; J < 8; ++J)
            {
                const V A = P+Ray(Angle-.61f+J*.16f)*.084+V(0,0,J%2 ? .009 : .018);
                const V D = P+Ray(Angle-.61f+(J+1)*.16f)*.084+V(0,0,J%2 ? .018 : .009);
                B.Face(P,A,D,J%2 ? Shell : 0xdf8265);
            }
            return;
        }
        if (Kind == Desert && I%5 == 0)
        {
            const V Long = W*B.Span(.19f,.41f);
            for (int32 J = 0; J < 4; ++J)
            {
                const V Start = P+L*(J*.064);
                B.Face(Start-Long,Start+Long,Start+L*.036,0xb06545);
                B.Face(Start-Long,Start-Long*.28+V(.044,0,.003),Start+L*.036,Limestone);
            }
            return;
        }
        const V Extent = L*B.Span(.036f,.16f), Edge = W*B.Span(.012f,.048f);
        const uint32 Tint = Kind == Island ? 0xbb8156 : Kind == Desert ? 0xbd693f :
            I%3 ? 0xc7d5e4 : 0x7695af;
        B.Face(P+Extent,P+Edge,P-Extent,Tint);
        B.Face(P+Extent,P-Edge,P-Extent,Tint,V::UpVector,.69f);
    }

    // Taller features grow in colonies above the verge. Their low branches
    // and driftwood never occupy the walkable route or the house foundations.
    void colony(Mesh& B, Biome Kind, const V& P, float Size, int32 Index)
    {
        const float Spin = B.Span(-.51f,.51f);
        const V Along = Ray(Spin), Across(-Along.Y,Along.X,0);
        if (Kind == Boreal)
        {
            mound(B,P-V(0,0,.041),1.08f*Size,.54f*Size,.236f*Size,Frost);
            if (Index%3 == 1)
            {
                // Birch trunk half in the snow, broken stub and peeled bark.
                const V Start = P-Along*Size+V(0,0,.106), Axis = Along*(1.86*Size)+V(0,0,.087);
                Limb(B,Start,Start+Axis,.186f,.141f,0xc0b296,8);
                Limb(B,Start+Axis,Start+Axis*1.018,.14f,.002f,0x74513f,8);
                for (int32 I = 0; I < 6; ++I)
                {
                    const V A = Start+Axis*(.083+.16*I);
                    Limb(B,A,A+Axis*.021,.19f-.008f*I,.19f-.008f*I,0x5f5351,7);
                }
                Limb(B,Start+Axis*.34,Start+Axis*.41+Across*.21+V(0,0,.31),.069f,.032f,0x876d5c,6);
                mound(B,Start+Axis*.58+V(0,0,.09),Size*.72f,.138f,.142f,Frost);
            }
            else
            {
                // Each fork of the winter rose carries a few red hips.
                for (int32 I = 0; I < 5; ++I)
                {
                    const V Base = P+Along*((I-2.f)*.157);
                    const V Tip = Base+Ray(I*Spiral)*(.386*Size)+V(0,0,Size*B.Span(.47f,.85f));
                    Limb(B,Base,Tip,.019f,.008f,0x703a37,4);
                    for (int32 J = 0; J < 3; ++J)
                    {
                        const V Bud = Tip+Ray(Spin+J*2.09f)*.105+V(0,0,.126-J*.031);
                        Limb(B,Tip,Bud,.009f,.005f,0x8e4536,3);
                        Limb(B,Bud,Bud+V(0,0,.068),.035f,.025f,0xce2831,5);
                        B.Face(Bud+V(.021,0,.069),Bud+V(-.026,.024,.067),Bud+V(-.026,-.021,.073),Frost);
                    }
                }
            }
        }
        else if (Kind == Desert)
        {
            // A rosette of two-toned blue agave leaves wrapped around a
            // stalk of yellow blooms. Some colonies have shed their spikes.
            const V Base = P+V(0,0,.043);
            for (int32 I = 0; I < 21; ++I)
            {
                const V D = Ray(Spin+I*Spiral), Wing(-D.Y,D.X,0);
                const V Tip = Base+D*(Size*(.73-.024*I))+V(0,0,Size*(.21+.032*I));
                const V Bend = (Base+Tip)*.5+V(0,0,.089*Size);
                const V Rib = Bend+V(0,0,.107*Size);
                for (float S : {-1.f,1.f})
                {
                    const V Edge = Bend+Wing*(S*.142*Size);
                    B.Face(Base,Edge,Rib,S < 0 ? 0x336951 : 0x5a907b);
                    B.Face(Tip,Edge,Rib,S < 0 ? 0x579c86 : 0x9aac58);
                    B.Face(Tip,Edge,Base,0x3f624a,-V::UpVector);
                }
            }
            if (Index%2)
            {
                const V Stem = Base+V(.052,.034,Size*1.54);
                Limb(B,Base,Stem,.026f,.016f,0x9c7b3e,5);
                for (int32 I = 0; I < 12; ++I)
                {
                    const V D = Ray(I*Spiral);
                    const V Spike = Stem-V(0,0,.033*I);
                    Spray(B,Spike,Spike+D*(.039+.011*I)+V(0,0,.073),
                        V(-D.Y,D.X,0)*.04,.038f,I%3 ? 0xfadc63 : 0xee7331,1.09f);
                }
            }
        }
        else
        {
            const V Start = P+Along*(Size*.71)+V(0,0,.033), Tip = P-Along*(Size*.83)+V(0,0,.14);
            if (Index%3 == 0)
            {
                // A salt-bleached branch catches shell fragments in the wrack.
                Limb(B,Start,Tip,.087f,.123f,0xb7a385,6);
                for (int32 I = 0; I < 4; ++I)
                {
                    const V Root = Tip+(Start-Tip)*(.058+.211*I);
                    Limb(B,Root,Root+Across*(I%2 ? .24 : -.27)+V(0,0,.26),.065f,.017f,0xd8c195,5);
                }
            }
            for (int32 I = 0; I < 11; ++I)
            {
                const V Base = Tip+(Start-Tip)*B.Span(.02f,.995f);
                const V D = Ray(Spin+I*Spiral), Wing(-D.Y,D.X,0);
                const V Fold = Base+D*(Size*.22)+V(0,0,Size*.38);
                const V Edge = Fold+D*(Size*.39)+V(0,0,Size*B.Span(-.22f,.192f));
                Spray(B,Base-V(0,0,.15),Fold,Wing*(.114*Size),.04f*Size,0x1f7444,.89f);
                Spray(B,Fold-D*.093,Edge,Wing*(.126*Size),.041f*Size,0x78ac36,.92f);
                if (I%3 == 0)
                    Spray(B,Fold,Fold+D*.092+V(0,0,.155),Wing*.057,.043f,0xf56247,1.18f);
            }
        }
    }

    void village(Mesh& Floor, Mesh& Trees, const FCountry& Land,unsigned Seed)
    {
        const Biome Kind = Land.Kind;
        const uint32 Verge = Kind == Boreal ? Frost : Kind == Island ? Shell : Sand;
        const uint32 Paving = Kind == Boreal ? 0x8ea5b6 : Kind == Desert ? 0x9d5f42 : 0xc49c76;
        for (float S : {-1.f,1.f})
        {
            // Broad crowns stand only in the gaps between the cottages.
            constexpr float GapX[] = {-5.5f,7.74f,17.29f,28.98f,33.4f,37.5f,44.3f};
            for (int32 I = 0; I < 7; ++I)
            {
                const float Y=S*Trees.Span(14.73f,15.91f);
                grove(Trees,Kind,V(GapX[I],S>0 && I==0 ? 19.4f : Y,-.09),I+(S < 0 ? 2 : 0),true);
            }
            const int32 Cover = Kind == Island ? 7 : Kind == Desert ? 14 : 23;
            for (int32 I = 0; I < Cover; ++I)
            {
                const float X = -17.f+(60.f*I)/Cover+Trees.Span(-1.18f,1.18f);
                const V At = Land.point(X,S,Kind == Island ? 7 : 8);
                grove(Trees,Kind,At-V(0,0,.43),I,false);
            }
            for (int32 I = 0; I < 35; ++I)
            {
                const float X = -5.26f+I*1.43f;
                if (S < 0 && X > -.2f && X < 7.f) continue;
                const float Y=S*Floor.Span(12.24f,13.09f);
                const V Root(X,S>0 && X< -2.59f ? 18.2f : Y,-.024);
                verge(Floor,Kind,Root,Floor.Span(.37f,1.12f),I%3 == 0);
                if (I%2 == 0)
                    mound(Floor,Root,.98f,.62f,Floor.Span(.29f,.64f),Verge);
                if (I%4 == 0 || I%7 == 3)
                    colony(Floor,Kind,Root+V(0,S*.26,0),Floor.Span(.61f,1.11f),I);
            }
            // Keep the interior under ankle height. Relic pedestals, lore
            // scenes, the planted rows and gate interactions remain legible.
            for (int32 I = 0; I < 255; ++I)
            {
                const float X = Floor.Span(-5.5f,39.6f);
                const float Y = S*Floor.Span(8.23f,11.1f);
                if (I%6 == 2)
                    mound(Floor,V(X,Y,-.012),.54f,.38f,Floor.Span(.067f,.136f),Verge);
                else verge(Floor,Kind,V(X,Y,.008),Floor.Span(.063f,.142f),I%9 == 0);
            }
            for (int32 Lane = -1; Lane <= 1; ++Lane)
            {
                const float Start = Lane == 0 ? 3.56f : 7.3f;
                for (float X = Start; X < 40.f; X += Floor.Span(.25f,.71f))
                {
                    const V Edge(X,WagonRoad::course(Seed,X,Lane).at(S*(2.f+.094f*FMath::Sin(X*1.76f))),.002);
                    if (Floor.Span(0,1) < .67f)
                        mound(Floor,Edge,Floor.Span(.23f,.5f),Floor.Span(.121f,.316f),
                              Floor.Span(.049f,.113f),Kind == Boreal || X < 10 ? Verge : Paving);
                    else verge(Floor,Kind,Edge,Floor.Span(.09f,.184f),false);
                }
                for (int32 I = 0; I < 154; ++I)
                {
                    const float Z=Floor.Span(.032f,.039f);
                    const float D=S*Floor.Span(.24f,1.98f);
                    const float X=Floor.Span(Start,39.f);
                    grit(Floor,Kind,V(X,WagonRoad::course(Seed,X,Lane).at(D),Z),I);
                }
            }
        }
        for (int32 I = 0; I < 7; ++I)
            grove(Trees,Kind,V(Trees.Span(-18.9f,-16.62f),-13.5+I*4.64+Trees.Span(-.94f,.94f),-.17),I,false);
        if (Kind == Boreal)
        {
            for (int32 I = 0; I < 24; ++I)
            {
                const float X = Trees.Span(-33.4f,-22.14f), Y = -29.f+2.52f*I+Trees.Span(-1.f,1.f);
                fir(Trees,V(X,Y,.83*Road::ramp(-X,20.f,36.f)),Trees.Span(4.96f,16.7f),false);
            }
            // One continuous trail of alternately angled boot prints.
            for (int32 I = 0; I < 41; ++I)
            {
                const float X = 8.62f+.627f*I;
                const float S = I%2 ? 1.f : -1.f;
                const V P(X,1.21+.11*S+.21*FMath::Sin(X*.54f),.03);
                const V L = Ray(-.12f*S), W(-L.Y,L.X,0);
                for (int32 Tread = 0; Tread < 5; ++Tread)
                {
                    const V A = P+L*(.059*Tread);
                    if (Tread == 1) continue;
                    Floor.Quad(A-W*.054,A+W*.054,A+W*.054+L*.041,A-W*.054+L*.041,0x758798);
                }
            }
        }
    }

    void approach(Mesh& Ground, Mesh& Trees, const FCountry& Land, bool LongRoad)
    {
        const Biome Kind = Land.Kind;
        const float End = LongRoad ? 139.f : 71.f;
        const uint32 Gravel = Kind == Boreal ? 0xe1ecf7 : Kind == Desert ? 0xb56036 : 0xffe49d;
        for (float S : {-1.f,1.f})
        {
            for (int32 I = 0; I < 3; ++I)
            {
                // Palms keep open water between clumps. The inland profiles
                // grow a second tree line behind rock spurs above the road.
                if (Kind == Island && I > 0) break;
                const float Step = Kind == Island ? 6.6f : Kind == Desert ? 5.24f : 3.6f;
                for (float X = 55.f+I*1.76f; X < End; X += Step*Trees.Span(.71f,1.33f))
                {
                    const float At = X+Trees.Span(-1.06f,1.06f);
                    const int32 Index = int32(At*1.24f)+I;
                    if (!I && (FMath::Abs(At-Road::JumpX)<2.67f || FMath::Abs(At-Road::DuckX)<1.7f ||
                        FMath::Abs(At-Road::SparkX)<1.72f || FMath::Abs(At-Road::SatchelX)<1.36f)) continue;
                    V P = Land.point(At,S,I == 0 ? 8 : I == 1 ? 9 : 11);
                    // Reveal both halves of the collapsed span. Coastal
                    // palms need to stay on the sand above the tideline.
                    if (Kind!=Island && I<2)
                        P.Y+=S*1.93*Road::ramp(At,96.f,103.f)*(1.-Road::ramp(At,110.f,116.f));
                    if (I && (Index%4 == 1 || (I == 2 && Kind == Desert && Index%3)))
                    {
                        const float Width = I == 1 ? Trees.Span(1.3f,2.05f) : Trees.Span(3.3f,5.51f);
                        const float H = Width*Trees.Span(.73f,2.48f);
                        const int32 RockStart=Ground.Positions.Num();
                        stack(Ground,Kind,P-V(0,0,.41),Width,H,I == 2);
                        Botany::ClearPost(Ground,RockStart,At,S);
                    }
                    else
                    {
                        const int32 TreeStart=Trees.Positions.Num();
                        grove(Trees,Kind,P-V(0,0,I ? .68 : .17),Index,I == 0);
                        Botany::ClearPost(Trees,TreeStart,At,S);
                    }
                }
            }
            for (float X = 55.21f; X < End; X += Ground.Span(1.85f,4.37f))
            {
                float RootX=X;
                if (Kind==Island)
                {
                    // Moving a plant straight out from a post would put
                    // the roots above the water on the steep offshore
                    // drop. Follow the wrack line then sample both lips
                    // at the new position so the flowers touch the sand.
                    for (const auto& Pair : MailRun::Stops)
                        for (const float Site : Pair)
                            if (FMath::Abs(X-Site)<2.59f)
                                RootX=Site+(X<Site ? -2.59f : 2.59f)+(X-Site)*.21f;
                }
                const V Bank = Land.point(RootX,S,6);
                const V Edge = Land.point(RootX,S,5);
                const V P = Edge+(Bank-Edge)*Ground.Span(.24f,.91f);
                const float Scale = Ground.Span(.54f,1.28f);
                const int32 VergeStart=Ground.Positions.Num();
                colony(Ground,Kind,P-V(0,0,.043),Scale,int32(X*3.33f));
                if (Kind!=Island) Botany::ClearPost(Ground,VergeStart,X,S);
                if (Kind == Island) continue;
                for (int32 J = 0; J < 3; ++J)
                {
                    const V Origin = Land.point(X+.49f*J,S,7);
                    mound(Ground,Origin-V(0,0,.19),Ground.Span(.34f,1.74f),
                        Ground.Span(.28f,.81f),Ground.Span(.31f,.66f),Gravel);
                }
            }
            for (int32 I = 0; I < (LongRoad ? 317 : 63); ++I)
            {
                const float X = Ground.Span(53.25f,End);
                const V Root(X,Road::center(X)+S*(Road::width(X)-Ground.Span(.013f,.57f)),.005);
                if (I%4) verge(Ground,Kind,Root,Ground.Span(.1f,.44f),I%9 == 0);
                else mound(Ground,Root-V(0,0,.032),Ground.Span(.21f,.63f),.27f,Ground.Span(.081f,.24f),Gravel);
                grit(Ground,Kind,V(X,Road::center(X)+S*Ground.Span(.11f,1.9f),.011f),I);
            }
            if (!LongRoad) continue;
            for (int32 I = 0; I < 8; ++I)
            {
                // The same blast bent the surviving trunks on every shore.
                const float X = 137.f+1.15f*I;
                const V Root = Land.point(X,S,6)-V(0,0,.19);
                const V Axis((X-141.f)*.48,S*Trees.Span(1.86f,3.55f),Trees.Span(2.56f,5.41f));
                const int32 SnagStart=Trees.Positions.Num();
                Limb(Trees,Root,Root+Axis,.27f,.072f,0x30232a,7);
                for (int32 J = 0; J < 6; ++J)
                {
                    const V Cut = Root+Axis*(.28+J*.115);
                    Limb(Trees,Cut,Cut+Ray(I+Spiral*J)*.78+Axis*.19,.063f,.014f,0x422d2c);
                }
                Botany::ClearPost(Trees,SnagStart,X,S);
            }
        }
    }

    // Coherent folds sampled along the full circle. The two ends of the
    // panorama share a knot, including its slope. Small channels wrap and
    // converge across broader spurs instead of pinching every column.
    struct FRelief
    {
        float Values[256];
        explicit FRelief(int32 Seed)
        {
            FRandomStream Grain(Seed);
            for (float& Value : Values) Value=Grain.FRandRange(-1.f,1.f);
        }

        float Band(float Fraction,int32 Count,int32 Offset) const
        {
            const float X=Fraction*Count;
            const int32 A=FMath::FloorToInt(X);
            const float F=X-A;
            const float U=F*(.41f+.59f*F*(3.f-2.f*F));
            const int32 I=(A%Count+Count)%Count;
            return FMath::Lerp(Values[(Offset+I)&255],Values[(Offset+(I+1)%Count)&255],U);
        }
    };

    struct FRidgeKnot
    {
        V P,N;
        FLinearColor Color;
        float Channel;
        float Tone;
    };

    FLinearColor dye(uint32 Rgb)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Rgb>>16),uint8(Rgb>>8),uint8(Rgb)));
    }

    // Small conifers at the edge of the near ridge. Each of the folded
    // fans has an offset tip and drooping outer twigs. Keeping them in
    // the backdrop section avoids adding actors, shadows or wind work.
    void timberline(Mesh& B,const V& Root,const V& Inward,float H,
        bool Winter,FRandomStream& Grain)
    {
        const V W(-Inward.Y,Inward.X,0);
        const V Lift=V(0,0,H)+W*(H*Grain.FRandRange(-.18f,.18f));
        const V Depth=Inward*(H*.12);
        const bool Old=Grain.FRand()<.34f;
        const float Width=H*Grain.FRandRange(.19f,.33f);
        const float Tone=Grain.FRandRange(.77f,1.16f);
        const uint32 Dark=Winter ? 0x253e4e : 0x153536;
        const uint32 Tip=Winter ? 0x79969f : 0x405e4d;
        for (int32 I=0;I<4;++I)
        {
            const double Step=.194*I+.034*Grain.FRandRange(-1.f,1.f);
            const double Spread=1.-(Old ? .109 : .191)*I;
            const V Top=Root+Lift*(I==3 ? 1. : Step+.388);
            const V Rib=Root+Lift*(Step+.073)+Depth*Spread;
            for (int32 J : {-1,1})
            {
                const V Edge=Root+Lift*(Step+Grain.FRandRange(-.094f,.031f))+
                    W*(J*Spread*Width*Grain.FRandRange(.76f,1.29f));
                B.Face(Top,Rib,Edge,J==-1 || I==0 ? Dark : Tip,Inward,Tone*(.77f+.065f*I));
                if (Old && J==1 && I>1)
                {
                    const V Fork=Root+Lift*(Step+.36)+W*(Width*.46);
                    B.Face(Edge,Fork,Top,Tip,Inward,Tone*.85f);
                }
            }
        }
    }

    // The two discs sit just north of the road, about 17 degrees high.
    // A soft upper limit preserves relief through the saddle on both
    // lengths of map, without a flat cut across the tops of the peaks.
    float easternPass(const V& P)
    {
        if (P.X<=40.) return 0.f;
        const float Lateral=float(FMath::Abs(P.Y/(P.X-15.)+.157));
        return Road::ramp(float(P.X),40.f,55.f)*(1.f-Road::ramp(Lateral,.15f,.39f));
    }

    void ridge(Mesh& B,const FCountry& Land,int32 Layer)
    {
        const bool Winter=Land.Kind==Boreal, Rust=Land.Kind==Desert, Coast=Land.Kind==Island;
        const int32 Segments=Coast ? 288 : Layer==0 ? 320 : 416;
        const int32 Rows=Coast ? 7 : Layer==0 ? 10 : 12;
        const FRelief Noise(4291+Layer*7883+int32(Land.Kind)*1543);
        const float Phase=Land.Phase/Turn+.132f*Layer;
        const V Centre(Land.ShortRoad ? 16 : 63,0,0);
        const float RadiusX=(Land.ShortRoad ? 67.f : 128.f)+34.f*Layer+(Coast ? 54.f : 0.f);
        const float RadiusY=57.f+35.f*Layer+(Coast ? 71.f : 0.f);
        const float Tall=Coast ? 39.f : Rust ? (Layer ? 39.f : 22.f) :
            (Layer==0 ? 18.f : Layer==1 ? 39.f : 68.f)*(Winter ? 1.21f : 1.f);
        const float Depth=Coast ? 23.f : Rust ? 31.f : 16.f+11.f*Layer;
        TArray<FRidgeKnot> Grid;
        Grid.SetNum(Segments*(Rows+1));
        auto Knot=[&](int32 I,int32 J) -> FRidgeKnot&
        {
            return Grid[((I+Segments)%Segments)*(Rows+1)+FMath::Clamp(J,0,Rows)];
        };

        for (int32 I=0;I<Segments;++I)
        {
            const float S=float(I)/Segments;
            const V D=Ray(S*Turn);
            const float U=S+Phase;
            const float Bend=U+.016f*Noise.Band(U,7,133);
            const float Shoulder=Noise.Band(Bend,9,11);
            const float Spine=Noise.Band(Bend,19,39);
            const float Twin=Noise.Band(U,37,169);
            const float Brash=Noise.Band(U,89,82);
            float Profile=.734f+.21f*Shoulder+.174f*Spine+.101f*Twin+
                .049f*Brash+.029f*Noise.Band(U,184,32);
            if (!Rust && !Coast)
            {
                // The high range breaks into narrow ridges above broad
                // saddles. Offset every saddle from the next range's pass
                // so the slopes cross and recede when viewed up the road.
                const float Arc=Turn*S*(Layer==2 ? 6.f : Layer==1 ? 5.f : 8.f)+
                    .49f*Spine+.83f*Layer+.41f*Shoulder+.75f*Land.Phase+
                    .58f*Noise.Band(U,13,33)-.22f*Twin;
                const float Wear=FMath::Square(.16f+.13f*Spine);
                const float Relief=FMath::Sqrt(1.f+Wear)-FMath::Sqrt(FMath::Square(FMath::Sin(Arc))+Wear);
                const float Fold=FMath::Pow(FMath::Max(Relief,0.f),.74f);
                const float Spur=FMath::Max(0.f,.91f-FMath::Abs(FMath::Sin(Arc*2.f+1.14f+.52f*Spine)));
                const float Peak=FMath::Max(Fold*(1.04f+.22f*Twin),Spur*(.63f+.33f*Shoulder));
                Profile=(Layer==0 ? .64f : .31f)+Peak*(Layer==0 ? .47f : .65f)
                    +.155f*Shoulder+.11f*Spine+.11f*Twin+.087f*Brash+
                    .032f*Noise.Band(U,184,32);
                Profile=FMath::Max(.23f,Profile);
            }
            if (Rust)
            {
                // Sandstone has long high terraces separated by narrow cuts.
                Profile=.37f+.57f*Road::ramp(Profile,.49f,.94f)+.039f*Twin+.021f*Brash;
            }
            if (Coast)
            {
                // Open stretches of sea separate the distant volcanic islands.
                const float Arc=.56f*FMath::Sin(Turn*U*3+.33f)+.32f*FMath::Cos(Turn*U*7)+
                    .18f*FMath::Sin(Turn*U*11);
                Profile=FMath::Max(0.f,Arc*.88f+.69f*(Profile-.64f)-.057f);
            }
            const float Summit=Tall*FMath::Clamp(Profile,0.f,1.24f);
            const float Recess=6.1f*Noise.Band(Bend,12,73)+3.6f*Twin;
            const float Drift=Noise.Band(Bend,12,226)*.023f;
            for (int32 J=0;J<=Rows;++J)
            {
                const float T=float(J)/Rows;
                const float Channel=U+Drift*(1.f-T)+.0021f*FMath::Sin(5.1f*T+Turn*U*21);
                const float Stream=Noise.Band(Channel,49,163);
                const float Scree=Noise.Band(Channel,111,17);
                const float Cracks=Noise.Band(Channel+T*.017f,171,94);
                const float Erosion=.65f*Stream+.24f*Scree+.11f*Cracks;
                const float Groove=(2.7f+Layer*1.7f)*Erosion;
                const float Step=Rust ? .052f*FMath::Sin(15.9f*T+1.2f*Shoulder) : 0.f;
                const float Slope=Rust || Coast ? .41f : .04f;
                const float Distance=Recess+Depth*(T+Slope*T*(1.f-T)+Step)+Groove;
                const float FaceSlope=Rust || Coast ? .51f : .16f;
                const float Z=-3.6f+Summit*(T-FaceSlope*T*(1.f-T))-
                    T*(.72f*Groove-.7f*Cracks);
                FRidgeKnot& K=Knot(I,J);
                K.P=Centre+V(D.X*(RadiusX+Distance),D.Y*(RadiusY+Distance),Z);
                if (!Coast && !Rust && Z>0.f && K.P.X>40.)
                {
                    const float High=1.25f+float(K.P.X-31.)*(.182f+.017f*Twin+.007f*Spine);
                    const float Low=High*Z/FMath::Sqrt(High*High+Z*Z);
                    K.P.Z=FMath::Lerp(Z,Low,easternPass(K.P));
                }
                K.Channel=Erosion;
                K.Tone=.94f-.145f*Stream+.13f*Scree+.061f*Cracks;
            }
        }

        constexpr uint32 Pine[]={0x213e40,0x465978,0x75869f};
        constexpr uint32 Dusk[]={0x405867,0x476580,0x718ca6};
        constexpr uint32 Red[]={0x984b39,0xc58470,0xe4a984};
        constexpr uint32 Sunlit[]={0x617856,0x938b86,0xc4bbb3};
        const uint32 Stone=Rust ? Red[Layer] : Coast ? 0x658b8d : Winter ? Dusk[Layer] : Pine[Layer];
        const FLinearColor Base=dye(Stone);
        const FLinearColor Light=dye(Rust ? 0xf9bb73 : Coast ? 0xa0c2ac :
            Winter ? 0xb3c8de : Sunlit[Layer]);
        const FLinearColor Snow=dye(Winter ? 0xe5f0f4 : 0xf4e6d8);
        const FLinearColor Shade=dye(Winter ? 0x7badd2 : 0x8499b5);
        for (int32 I=0;I<Segments;++I)
        {
            for (int32 J=0;J<=Rows;++J)
            {
                FRidgeKnot& K=Knot(I,J);
                const V Across=Knot(I+1,J).P-Knot(I-1,J).P;
                const V Up=Knot(I,J+1).P-Knot(I,J-1).P;
                K.N=V::CrossProduct(Up,Across).GetSafeNormal();
                const float T=float(J)/Rows;
                const float Height=float(K.P.Z);
                const float Side=float(.54*K.N.Y-.62*K.N.X+.39*K.N.Z);
                const float Lit=FMath::Clamp(.48f+.49f*Side-.24f*K.Channel,0.f,1.f);
                const float Weathering=Rust ? .18f : Coast ? .34f : .46f;
                FLinearColor Color=FMath::Lerp(Base,Light,Weathering*Lit*T);
                if (Rust)
                {
                    const float SeamLevel=Height*.69f+.21f*K.Channel+float(K.P.X)*.017f;
                    const float Band=Road::ramp(FMath::Cos(SeamLevel),.12f,.98f);
                    Color=FMath::Lerp(Color,Light,Band*(.13f+.09f*Lit));
                }
                else if (!Coast && (Layer>0 || Winter))
                {
                    // Snow hangs lower inside the channels. Warm crests,
                    // cool seams and exposed vertical ribs keep the caps
                    // attached to the underlying rock even in silhouette.
                    const float Slope=float(K.N.Z);
                    const float Line=(Layer==0 ? 11.f : Layer==1 ? 25.f : 31.f)
                        -(Winter ? 7.5f : 0.f)+4.f*Side-10.f*K.Channel;
                    const float Chill=Road::ramp(Height,Line-4.f,Line+3.f);
                    const float Hold=Road::ramp(Slope+.31f*K.Channel,.041f,.53f);
                    const float Cover=Chill*(.09f+.91f*Hold);
                    Color=FMath::Lerp(Color,FMath::Lerp(Shade,Snow,.22f+.75f*Lit),Cover);
                }
                else if (Coast)
                {
                    Color=FMath::Lerp(Color,dye(0x9cc4d2),1.f-Road::ramp(Height,-.9f,10.f));
                }
                const float Haze=1.f-Road::ramp(T,0.f,.63f);
                K.Color=Color*(K.Tone*(.91f+.16f*Lit)+.14f*Haze);
                K.Color.A=1;
            }
        }

        auto Face=[&](const FRidgeKnot& A,const FRidgeKnot& D,const FRidgeKnot& E)
        {
            if (Coast && FMath::Max3(A.P.Z,D.P.Z,E.P.Z)<-1.) return;
            const int32 First=B.Positions.Num();
            B.Face(A.P,D.P,E.P,Stone,A.N+D.N+E.N);
            if (B.Positions.Num()==First) return;
            const bool SwapOrder=!B.Positions[First+1].Equals(D.P*100.,.001);
            for (int32 I=0;I<3;++I)
            {
                const auto& K=I==0 ? A : ((I==1)!=SwapOrder ? D : E);
                const int32 Index=First+I;
                const V Raw=B.Normals[Index];
                const double Blend=Raw.Z<.18 ? .31 : Layer==0 ? .56 : .62;
                B.Normals[Index]=FMath::Lerp(Raw,K.N,Blend).GetSafeNormal();
                B.Colors[Index]=K.Color;
            }
        };
        for (int32 I=0;I<Segments;++I)
            for (int32 J=1;J<=Rows;++J)
            {
                const auto& A=Knot(I,J-1);
                const auto& C=Knot(I,J);
                const auto& D=Knot(I+1,J);
                const auto& E=Knot(I+1,J-1);
                // Follow the shorter diagonal across each slope.
                if (V::DistSquared(A.P,D.P)<V::DistSquared(C.P,E.P))
                {
                    Face(A,C,D);
                    Face(A,D,E);
                }
                else
                {
                    Face(A,C,E);
                    Face(C,D,E);
                }
            }
        if (Layer==0 && !Coast && !Rust)
        {
            FRandomStream Timber(7791+int32(Land.Kind));
            for (int32 I=0;I<Segments;++I)
            {
                const float S=float(I)/Segments;
                const float Patch=.72f*Noise.Band(S+Phase,41,212)+.38f*Noise.Band(S+Phase,101,11);
                if (Patch<-.53f) continue;
                const V Inward=(Centre-Knot(I,0).P).GetSafeNormal2D();
                const int32 N=Patch>.24f ? 5 : Patch>-.26f ? 3 : 1;
                for (int32 J=0;J<N;++J)
                {
                    const int32 Level=Rows-(J>=2 ? Timber.RandRange(1,4) : J==0 && N==1 ? 1 : 0);
                    const float Alpha=J==0 ? Timber.FRandRange(.04f,.52f) :
                        J==1 ? Timber.FRandRange(.51f,.98f) : Timber.FRandRange(.06f,.94f);
                    const V TreeFoot=FMath::Lerp(Knot(I,Level).P,Knot(I+1,Level).P,double(Alpha));
                    if (TreeFoot.Z<.7 || (Winter && TreeFoot.Z>17.)) continue;
                    const float H=Timber.FRandRange(1.42f,4.47f)*(1.f+.41f*Patch)*
                        (1.f-.46f*easternPass(TreeFoot));
                    timberline(B,TreeFoot-V(0,0,H*.175),Inward,H,Winter,Timber);
                }
            }
        }
    }

    // Broken noses of bedrock below the high range. The toe spreads out
    // into the ground while the crown leans into a single prevailing dip.
    void outcrops(Mesh& B,const FCountry& Land)
    {
        constexpr int32 N=8;
        constexpr float Width[]={1.36f,1.f,.84f,.72f,.68f};
        constexpr float Height[]={-.32f,.21f,.36f,.77f,.87f};
        constexpr uint32 Shale[]={0x263d48,0x354e52,0x324858,0x485d65,0x607375};
        const V Centre(Land.ShortRoad ? 16 : 63,0,0);
        const float Rx=Land.ShortRoad ? 61.f : 122.f;
        const float Spin=Land.Phase*.18f;
        for (int32 Spur=0;Spur<21;++Spur)
        {
            const V D=Ray(Spin+Turn*Spur/21+B.Span(-.075f,.075f));
            const V W(-D.Y,D.X,0);
            const V Base=Centre+V(D.X*Rx,D.Y*B.Span(44.f,56.f),-.68);
            const float Tall=B.Span(5.5f,14.7f);
            const float Radius=B.Span(3.94f,7.15f);
            const float Dip=B.Span(-.146f,.187f);
            for (int32 Side=-1;Side<=1;++Side)
            {
                const float H=Side ? Tall*B.Span(.36f,.81f) : Tall;
                const float Size=Side ? Radius*B.Span(.47f,.8f) : Radius;
                const V Foot=Base+W*(Side*Radius*1.07)+D*B.Span(-2.4f,2.4f);
                const V Lean=D*(.24*Size)+W*(Dip*H);
                V Last[N],Rim[N];
                float Cuts[N];
                for (int32 I=0;I<N;++I)
                {
                    const V Q=Ray(Turn*I/N+B.Span(-.12f,.12f));
                    Rim[I]=(D*(.81*Q.X)+W*Q.Y)*Size*B.Span(.75f,1.34f);
                    Cuts[I]=B.Span(-.117f,.09f)+Dip*float(Q.Y);
                }
                for (int32 Row=0;Row<5;++Row)
                {
                    V Ring[N];
                    for (int32 I=0;I<N;++I)
                    {
                        const float Z=Height[Row]+Cuts[I]*(.5f+.125f*Row);
                        Ring[I]=Foot+Lean*Z+Rim[I]*(Width[Row]+B.Span(-.052f,.074f))+V(0,0,H*Z);
                    }
                    if (Row)
                        for (int32 I=0;I<N;++I)
                        {
                            const int32 J=(I+1)%N;
                            const V Normal=(Rim[I]+Rim[J]).GetSafeNormal();
                            const float Tone=.97f+.20f*float(Normal.Y)-.086f*float(Normal.X);
                            B.Quad(Last[I],Last[J],Ring[J],Ring[I],Shale[Row-1],Normal,Tone);
                            if (Row==4)
                            {
                                const V Top=Foot+Lean+V(0,0,H);
                                B.Face(Ring[I],Ring[J],Top,I%3==0 ? 0x4b614b : Shale[4],V::UpVector,Tone);
                            }
                        }
                    for (int32 I=0;I<N;++I) Last[I]=Ring[I];
                }
            }
        }
    }

    void skyline(Mesh& B, const FCountry& Land)
    {
        const bool Winter=Land.Kind==Boreal;
        const V Origin(Land.ShortRoad ? 19 : 57,0,0);
        const float Rx=Land.ShortRoad ? 69.f : 116.f;
        B.Quad(V(-219,-219,-3),V(283,-219,-3),V(283,219,-3),V(-219,219,-3),
               Winter ? ShadeIce : Land.Kind==Autumn ? 0x304d42 : Sand);
        for (int32 Layer=0;Layer<(Land.Kind==Desert ? 2 : 3);++Layer)
            ridge(B,Land,Layer);
        if (Land.Kind==Autumn)
        {
            outcrops(B,Land);
            return;
        }
        if (Winter)
        {
            // Clefts along a sloping shelf of glacial ice. The upper edge
            // rises near the head of the gorge and breaks up downstream.
            for (int32 I = 0; I < 14; ++I)
            {
                const float X = 37.f+I*3.66f;
                const V Toe(X,-38.-B.Span(0.f,5.f),1.6);
                const float H = B.Span(7.3f,11.8f)+8.1f*FMath::Sin(I*UE_PI/14.f);
                stack(B,Boreal,Toe,B.Span(5.3f,8.4f),H,true);
                const V Tip = Toe+V(.37,2,H*.82);
                const V Root = Toe+V(.25,3.5,.9);
                B.Face(Root,Tip,Root+V(1.33,.23,0),0x60aaba,V::RightVector);
                B.Face(Root,Tip,Root-V(.87,.24,0),0x95d2dd,V::RightVector);
            }
            return;
        }
        // Neighbouring sandstone ledges share a broad bench. Open sky
        // between them reveals the low apricot hills further inland.
        for (int32 I = 0; I < 18; ++I)
        {
            const V D = Ray(I*Turn/18.f+.076f*Land.Phase+B.Span(-.073f,.078f));
            const V Wedge(-D.Y,D.X,0);
            const V P = Origin+V(D.X*(Rx+19.),D.Y*B.Span(57.f,82.f),-.62);
            const float W = B.Span(11.6f,20.7f), H = B.Span(9.7f,26.1f);
            stack(B,Desert,P,W,H*.63f,false);
            if (I%4 == 1) continue;
            stack(B,Desert,P+D*(W*.47),W*B.Span(.47f,.86f),H*1.23f,true);
            for (int32 J = 0; J < 3; ++J)
            {
                const V At = P+Wedge*(W*(.68-.63*J))-D*(W*B.Span(.19f,.51f));
                stack(B,Desert,At,W*B.Span(.14f,.39f),H*B.Span(.34f,.99f),J == 0);
            }
        }
        // Eroded arch above the north lip of the pass.
        const V Base(48,26,-.47);
        for (float S : {-1.f,1.f})
            stack(B,Desert,Base+V(7.66*S,0,0),5.24f,13.6f,true);
        V Prior;
        for (int32 I = 0; I <= 12; ++I)
        {
            const V Current = Base+V((I-6)*1.48,0,10.41+5.4*FMath::Sin(I*UE_PI/12.f));
            if (I) Limb(B,Prior,Current,2.37f,2.26f,I%3 ? Ochre : 0xcc6839,8);
            Prior = Current;
        }
    }

    void sea(Mesh& B, const FCountry& Land)
    {
        ridge(B,Land,1);
        // The lee side remains relatively still. More pale broken crests
        // catch the light in the open channel toward the southern horizon.
        const V Origin(Land.ShortRoad ? 19 : 57,0,0);
        const float Rx = Land.ShortRoad ? 64.f : 111.f;
        B.Quad(V(-495,-495,-.92),V(495,-495,-.92),V(495,495,-.92),V(-495,495,-.92),0x275377);
        for (int32 I = 0; I < 490; ++I)
        {
            const float X = B.Span(-89.f,202.f), Y = B.Span(23.f,126.f)*(I%3 ? -1.f : 1.f);
            const V P(X,Y,-.625+B.Span(-.067f,.089f));
            const V D(B.Span(.88f,4.73f),B.Span(-.63f,.82f),0);
            const V Curl = P+D*.36+V(0,B.Span(.073f,.33f),.071);
            B.Face(P,P+D,Curl,I%5 ? Reef : 0x9ee5da);
            B.Face(P+D,Curl,Curl+D*.37-V(0,.42,.14),Teal);
        }
        // Where the sand gives way to rock, white water traces the exposed
        // ledges. Broken curves leave some of the green shallows visible.
        for (int32 I = 0; I < (Land.ShortRoad ? 14 : 26); ++I)
        {
            const float X = B.Span(-14.f,Land.ShortRoad ? 66.f : 134.f);
            const float S = I%2 ? -1.f : 1.f;
            const V Shelf = Land.point(X,S,10);
            const float Spin = B.Span(0,Turn);
            for (int32 J = 0; J < 4; ++J)
            {
                const V Rock = Shelf+Ray(Spin+J*Spiral)*(J*.74)-V(0,0,.371);
                const float R = B.Span(.47f,1.73f), H = B.Span(.48f,1.52f);
                stack(B,Island,Rock,R,H,false);
                for (int32 K = 0; K < 14; ++K)
                {
                    if ((K+J)%5 == 0) continue;
                    const V D = Ray(Spin+Turn*K/14), E = Ray(Spin+Turn*(K+1)/14);
                    const V Crest = Rock+V(0,0,.471);
                    const V A = Crest+D*(R*1.08), C = Crest+E*(R*1.08);
                    B.Face(A,C,A+D*B.Span(.094f,.46f),K%3 ? 0x9ee5da : 0xe9fff0);
                }
            }
        }
        for (int32 I = 0; I < 15; ++I)
        {
            const V D = Ray(I*Turn/15+Land.Phase+B.Span(-.13f,.13f));
            const V P = Origin+V(D.X*(Rx+23.),D.Y*B.Span(59.f,106.f),-1.14);
            const float H = B.Span(2.8f,13.7f), W = B.Span(6.3f,15.2f);
            const V Crown = stack(B,Island,P,W,H,false);
            const V Across(-D.Y,D.X,0);
            for (int32 J = 0; J < 3; ++J)
            {
                const V Toe = P+Across*((J-1.21)*W*.74)-D*(W*B.Span(.38f,.75f));
                const V Rise = stack(B,Island,Toe,W*B.Span(.23f,.68f),H*B.Span(.21f,.78f),false);
                if ((I+J)%3 == 2) pandanus(B,Rise-V(0,0,.49),B.Span(2.4f,4.1f));
            }
            if (I%4)
                for (int32 J = 0; J < 1+I%4; ++J)
                    palm(B,Crown+Ray(J*Spiral)*(.071*W)-V(0,0,H*.12),B.Span(3.8f,8.9f),false);
        }
        // A striped beacon on a sea stack marks the safe channel.
        const V Rock(63.,-16.5,-.82);
        const V Foot = stack(B,Island,Rock,5.41f,3.38f,false)-V(0,0,.573);
        for (int32 I = 0; I < 5; ++I)
            Limb(B,Foot+V(0,0,1.42*I),Foot+V(0,0,1.42*(I+1)),1.19f-.091f*I,
                1.19f-.091f*(I+1),I%2 ? 0xb03b2b : Shell,12);
        Limb(B,Foot+V(0,0,7.1),Foot+V(0,0,7.51),.76f,1.18f,0x244355,12);
        Limb(B,Foot+V(0,0,7.51),Foot+V(0,0,8.76),.74f,.74f,0xffc067,12);
        for (int32 I = 0; I < 6; ++I)
        {
            const V A = Foot+Ray(I*Turn/6)*.76+V(0,0,7.51);
            Limb(B,A,A+V(0,0,1.25),.051f,.051f,0x263e48,5);
        }
        for (int32 I = 0; I < 14; ++I)
        {
            const V Start = Foot+Ray(I*Turn/14)*1.086+V(0,0,7.45);
            const V End = Foot+Ray((I+1)*Turn/14)*1.086+V(0,0,7.45);
            Limb(B,Start,Start+V(0,0,.64),.032f,.032f,0x28424d,4);
            Limb(B,Start+V(0,0,.64),End+V(0,0,.64),.044f,.044f,Shell,4);
        }
        Limb(B,Foot+V(0,0,8.76),Foot+V(0,0,9.81),1.12f,.061f,0xad3924,12);
        const V Pole = Foot+V(0,0,9.67);
        Limb(B,Pole,Pole+V(0,0,1.81),.052f,.032f,0x263e48,5);
        B.Quad(Pole+V(0,0,1.79),Pole+V(-.19,1.24,1.51),Pole+V(-.19,1.24,.91),
               Pole+V(0,0,1.03),0xdc4a29,V::ForwardVector);
        B.Face(Pole+V(-.19,1.24,1.51),Pole+V(-.19,1.24,.91),Pole+V(.17,2.31,1.14),
               0xe98348,V::ForwardVector);
    }
}

void ApplyLandscape(Valley::FCanvasMesh& Floor, Valley::FCanvasMesh& Trees,
                    Valley::FCanvasMesh& Ridges, unsigned seed, bool Journey)
{
    const Terrain::FCountry Land(seed,!Journey);
    Ridges.Random.Initialize(int32(seed ^ 0x593f326bu));
    if (Land.Kind==Autumn)
    {
        // The autumn street and orchard retain their own local drawings.
        // Only their horizon uses the same full road footprint.
        Terrain::skyline(Ridges,Land);
        return;
    }
    Floor.Random.Initialize(int32(seed ^ 0x32c176f3u));
    Trees.Random.Initialize(int32(seed ^ 0x74df6c9bu));
    Terrain::ribbon(Floor,Land,-36,Journey ? Terrain::Seam : 85);
    Terrain::village(Floor,Trees,Land,seed);
    TownGround::apply(Floor,seed);
    if (!Journey) Terrain::approach(Floor,Trees,Land,false);
    if (Land.Kind == Island) Terrain::sea(Ridges,Land);
    else Terrain::skyline(Ridges,Land);
}

void ApplyJourney(Valley::FCanvasMesh& Ground, Valley::FCanvasMesh& Trees, unsigned seed)
{
    if (biome(seed) == Autumn) return;
    const Terrain::FCountry Land(seed);
    Ground.Random.Initialize(int32(seed ^ 0x52c13579u));
    Trees.Random.Initialize(int32(seed ^ 0x71ba962du));
    Terrain::ribbon(Ground,Land,Terrain::Seam,166);
    Terrain::approach(Ground,Trees,Land,true);
}
}
