#pragma once

#include "VergeFlora.h"
#include "WagonRoad.h"

// Ground dressing shares the ordinary sand, shale and rooted foliage
// sections. No height here feeds movement, collision or the scatter RNG.
namespace Watch::TownGround
{
    using V=FVector;
    using Mesh=Valley::FCanvasMesh;
    namespace Plants=Valley::VergeFlora;
    using Plants::direction;
    using Plants::across;
    using Plants::up;

    struct FSoil
    {
        bool Shore;
        uint32 Sand;
        FLinearColor Dust,Track,Hardpan,Light;

        static FLinearColor pigment(uint32 RGB)
        {
            return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
        }

        explicit FSoil(bool Coast)
            : Shore(Coast), Sand(Coast ? 0xf8dd9f : 0xeab266),
              Dust(pigment(Sand)), Track(pigment(Coast ? 0xc69a69 : 0xc7804c)),
              Hardpan(pigment(Coast ? 0x8b6651 : 0x924336)),
              Light(pigment(Coast ? 0xffefbc : 0xfbc782)) {}
    };

    struct FCorner
    {
        V P;
        FLinearColor Tint;
    };

    inline void skin(Mesh& B,uint32 Sand,const FCorner& A,const FCorner& D,const FCorner& E)
    {
        const int32 First=B.Positions.Num();
        B.Face(A.P,D.P,E.P,Sand);
        if (First==B.Positions.Num()) return;
        const bool Forward=B.Positions[First+1].Equals(D.P*100.,.001);
        B.Colors[First]=A.Tint;
        B.Colors[First+1]=Forward ? D.Tint : E.Tint;
        B.Colors[First+2]=Forward ? E.Tint : D.Tint;
        for (int32 I=First;I<First+3;++I)
        {
            B.Normals[I]=FMath::Lerp(B.Normals[I],V::UpVector,.47).GetSafeNormal();
            B.Colors[I].A=1.f;
        }
    }

    // Compacted sand darkens under the wheels, with loose pale material
    // pushed to either side. One set of tracks drifts across older ones.
    // Taper the approach into the stone roundel below the beacon.
    inline void traffic(Mesh& B,const FSoil& Soil,FRandomStream& Dye,int32 Lane,uint32 Seed)
    {
        constexpr int32 Rows=112, Half=8;
        const float Begin=Lane==0 ? 3.17f : 5.38f;
        const float Finish=Lane==0 ? 46.61f : 43.31f;
        const float Phase=Dye.FRandRange(-2.7f,2.7f);
        const auto Kind=Regions::biome(Seed);
        const auto Shoulder=FSoil::pigment(Kind==Regions::Autumn ? 0x849956 :
            Kind==Regions::Boreal ? 0xc4d6e7 : Soil.Shore ? 0xe1c785 : 0xd58248);
        FCorner Prior[Half*2+1];
        for (int32 I=0;I<=Rows;++I)
        {
            const float X=FMath::Lerp(Begin,Finish,float(I)/Rows);
            const auto Rut=WagonRoad::course(Seed,X,Lane);
            const float Blend=Road::ramp(X,Begin,Begin+1.7f)*(1.f-Road::ramp(X,Finish-2.f,Finish));
            const float Drift=.224f*FMath::Sin(.41f*X+Phase)+.127f*FMath::Sin(.88f*X+Lane);
            const float Powder=.5f+.27f*FMath::Sin(1.26f*X+Phase)+.18f*FMath::Sin(2.88f*X+Lane);
            FCorner Row[Half*2+1];
            for (int32 J=-Half;J<=Half;++J)
            {
                const int32 K=FMath::Abs(J);
                const float S=J<0 ? -1.f : 1.f;
                const float Line=.751f+.061f*FMath::Sin(X*1.1f+S+Phase);
                const float Scuff=.5f+.42f*FMath::Sin(.96f*X+S*1.12f+Phase);
                const float Wheel=Drift+S*Line;
                const float Side=1.69f+.113f*FMath::Cos(.93f*X+S)+.071f*Scuff;
                const float Edge=2.39f+.181f*FMath::Sin(X*.743f+S*Phase)+Dye.FRandRange(-.124f,.136f);
                const float Y[]={Drift,Wheel-S*.247f,Wheel-S*.093f,Wheel-S*.041f,
                    Wheel+S*.078f,Wheel+S*.19f,S*Side,S*(1.968f+.095f*Scuff),S*Edge};
                constexpr float Height[]={.032f,.031f,.035f,.022f,.024f,.036f,.029f,.017f,-.006f};
                FLinearColor Tint=FMath::Lerp(Soil.Track,Soil.Dust,.11f+.35f*Powder);
                if (K==3 || K==4)
                    Tint=FMath::Lerp(Tint,Soil.Hardpan,(K==3 ? .62f : .37f)*Scuff+.12f);
                else if (K==2 || K==5)
                    Tint=FMath::Lerp(Tint,Soil.Light,.081f+.19f*Scuff);
                else if (K>=6)
                {
                    // Let earth and grass interleave at the edge of the
                    // ruts. The verge wash follows the drift of the road.
                    Tint=FMath::Lerp(Tint,Soil.Dust,K==6 ? .31f*Scuff : K==7 ? .64f : 1.f);
                    const float Tuft=.47f+.26f*FMath::Sin(2.46f*X+Phase*S+Lane)
                        +.19f*FMath::Cos(4.03f*X+Lane-S)+.08f*FMath::Sin(7.1f*X);
                    Tint=FMath::Lerp(Tint,Shoulder,K==8 ? .73f+.27f*Tuft : K==7 ? .82f*Tuft : .26f*Tuft);
                }
                const float Z=Height[K]+Dye.FRandRange(-.0013f,.002f)+(K==3 ? 0.f : Powder*.003f);
                Row[J+Half]={V(X,Rut.at(Y[K]),-.005f+Blend*(Z+.005f)),
                    Tint*Dye.FRandRange(.89f,1.072f)};
            }
            for (int32 J=0;I>0 && J<Half*2;++J)
            {
                skin(B,Soil.Sand,Prior[J],Prior[J+1],Row[J+1]);
                skin(B,Soil.Sand,Prior[J],Row[J+1],Row[J]);
            }
            for (int32 J=0;J<=Half*2;++J) Prior[J]=Row[J];
        }
    }

    // Mud through last autumn's leaves, or the violet-grey grit where a
    // cart has pressed through fresh snow. Use the regional map's own
    // shader swatch. All wheel shading and compacted edges are per vertex.
    inline void upland(Mesh& B,uint32 Seed)
    {
        const auto Climate=Regions::biome(Seed);
        if(!Seed || (Climate!=Regions::Autumn && Climate!=Regions::Boreal)) return;
        const bool Snow=Climate==Regions::Boreal;
        FSoil Earth(false);
        Earth.Sand=Snow ? 0xaba4a0 : 0x85634e;
        Earth.Dust=FSoil::pigment(Snow ? 0xd1dce4 : 0x7d734f);
        Earth.Track=FSoil::pigment(Snow ? 0x999298 : 0xa87954);
        Earth.Hardpan=FSoil::pigment(Snow ? 0x6b6166 : 0x543b32);
        Earth.Light=FSoil::pigment(Snow ? 0xe1eefc : 0xd6a56e);
        FRandomStream R(int32(Seed^0x403b6c81u));
        for (int32 Lane=-1;Lane<=1;++Lane) traffic(B,Earth,R,Lane,Seed);
    }

    // Long, low tongues of blown sand. Their leading lip is brighter
    // and dies away at a sharper angle than the sheltered bank.
    inline void spill(Mesh& B,const FSoil& Soil,FRandomStream& R,const V& P,
                      float Spin,float Length,float Width,float Height,bool Damp)
    {
        const V D=direction(Spin),W=across(D);
        FCorner Prior[5];
        constexpr float Edge[]={-1.f,-.41f,.32f,.64f,1.f};
        constexpr float Rise[]={0.f,.43f,1.f,.72f,0.f};
        for (int32 I=0;I<=9;++I)
        {
            const float T=I/9.f, Lobe=FMath::Sin(T*UE_PI);
            const float Reach=Width*(.115f+.91f*Lobe)*R.FRandRange(.91f,1.12f);
            const V Mid=P+D*((T-.5f)*Length)+W*(Width*(.41*Lobe-.71*T));
            FCorner Row[5];
            for (int32 J=0;J<5;++J)
            {
                const float Z=Lobe*Rise[J]*R.FRandRange(.84f,1.16f);
                const V At=Mid+W*(Edge[J]*Reach)+up(Height*Z-.007);
                const auto Tint=FMath::Lerp(Soil.Dust,Damp ? Soil.Hardpan :
                    J==3 ? Soil.Track : Soil.Light,(Damp ? .76f : .61f)*Z);
                Row[J]={At,Tint};
                if (!I || !J) continue;
                skin(B,Soil.Sand,Prior[J-1],Prior[J],Row[J]);
                skin(B,Soil.Sand,Prior[J-1],Row[J],Row[J-1]);
            }
            for (int32 J=0;J<5;++J) Prior[J]=Row[J];
        }
    }

    inline bool freeSpace(const Wild::Layout& Layout,const V& P,float Clearance)
    {
        const Wild::Point At{float(P.X),float(P.Y)};
        bool Clear=FMath::Abs(At.x-10.f)>.73f+Clearance && FMath::Abs(At.x-31.83f)>.48f+Clearance;
        Wild::Detail::obstacles(Layout,[&](Wild::Point Site,float Radius)
        {
            Clear &= Wild::Detail::distance2(At,Site)>FMath::Square(Radius+Clearance);
        });
        for (float Y : {-4.f,4.f})
            Clear &= Wild::Detail::distance2(At,{3.f,Y})>FMath::Square(1.47f+Clearance);
        return Clear && P.SizeSquared2D()>FMath::Square(3.25+Clearance);
    }

    // Only a few of the old pavers are still exposed. The upper edge
    // catches light above the darker, partly buried sides.
    inline void cobble(Mesh& B,FRandomStream& R,const V& P,float Radius,float H,uint32 Tint)
    {
        constexpr int32 Corners=6;
        V Edge[Corners],Rim[Corners];
        const float Spin=R.FRandRange(-.62f,.62f);
        const V D=direction(Spin),W=across(D);
        const V Crown=P+D*(Radius*.11)+up(H);
        for (int32 I=0;I<Corners;++I)
        {
            const V A=direction(I*Plants::Turn/Corners+R.FRandRange(-.17f,.19f));
            const V Side=(D*A.X+W*(.71*A.Y))*Radius*R.FRandRange(.76f,1.17f);
            Edge[I]=P+Side-up(.017);
            Rim[I]=Crown+Side*R.FRandRange(.71f,.93f)-up(H*R.FRandRange(.045f,.28f));
        }
        const float Light=R.FRandRange(.82f,1.12f);
        for (int32 I=0;I<Corners;++I)
        {
            const int32 J=(I+1)%Corners;
            B.Quad(Edge[I],Rim[I],Rim[J],Edge[J],Tint,Edge[I]+Edge[J]-P*2.,Light*.69f);
            B.Face(Rim[I],Rim[J],Crown,Tint,V::UpVector,Light);
        }
    }

    inline void wear(Mesh& B,const FSoil& Soil,FRandomStream& R,const V& P,float Spin,float Size)
    {
        const V D=direction(Spin)*Size,W=across(D);
        if (Soil.Shore)
        {
            // A low-ridged fan shell with alternating radial pleats.
            const V Hinge=P+up(.017);
            V Last=P+D*.61-W*.69;
            for (int32 J=1;J<=9;++J)
            {
                const double Angle=J*.193-.89;
                const V Lip=P+D*FMath::Cos(Angle)+W*(.81*FMath::Sin(Angle))+
                    up(Size*(J%2 ? .145 : .041));
                B.Face(Hinge,Last,Lip,J%3==1 ? 0xe0a68e : 0xffecba);
                Last=Lip;
            }
        }
        else
        {
            // A chip of glazed clay exposes a paler fired core.
            const V Edge=P+D*.56+W*.38+up(.016);
            const V Toe=P+D-W*.08;
            B.Face(P,Edge,Toe,R.FRand()>.65f ? 0x428785 : 0xb45335);
            B.Face(P,Edge,Edge+W*.116-up(.011),0xedac6b);
        }
    }

    // Small sections of raised plank walk survive where the wet tracks
    // needed bridging. One end of each board sinks back under the sand.
    inline void sleeper(Mesh& B,FRandomStream& R,const V& P,float Spin,float Length)
    {
        const V D=direction(Spin),W=across(D)*R.FRandRange(.080f,.136f);
        const V A=P-D*(Length*.5)+up(R.FRandRange(.023f,.047f));
        const V C=P+D*(Length*.5)+up(R.FRandRange(.047f,.069f));
        const V Down=up(-.074);
        const uint32 Tone=R.FRand()>.55f ? 0x96816b : 0x816c59;
        B.Quad(A-W,A+W,C+W,C-W,Tone);
        B.Quad(C-W,C+W,C+W+Down,C-W+Down,0x766047,D);
        B.Quad(A-W,A-W+Down,A+W+Down,A+W,0x694e40,-D);
        for (int32 Side : {-1,1})
        {
            const V Lip=W*Side;
            B.Quad(A+Lip,C+Lip,C+Lip+Down,A+Lip+Down,0x574636,Lip);
            const V Nail=FMath::Lerp(A,C,Side<0 ? .074 : .872)+W*.16+up(.0032);
            const V V1=D*.016,V2=W*.16;
            B.Quad(Nail-V1,Nail+V2,Nail+V1,Nail-V2,0x443638);
            const V Heel=A+Lip*.68+up(.0019);
            B.Face(Heel,Heel+W*.13,Heel+(C-A)*R.FRandRange(.18f,.73f),0x6c5145);
        }
    }

    inline void repair(Mesh& B,const FSoil& Soil,FRandomStream& R,const V& Root,float Spin)
    {
        const V D=direction(Spin),W=across(D);
        const int32 Count=R.RandRange(3,6);
        for (int32 I=0;I<Count;++I)
        {
            const V At=Root+D*((I-2)*.251)+W*R.FRandRange(-.21f,.17f);
            if (Soil.Shore && I!=3)
                sleeper(B,R,At,Spin+R.FRandRange(1.38f,1.59f),R.FRandRange(.67f,1.38f));
            else
            {
                for (int32 J=-1;J<=1;++J)
                {
                    if (I!=2 && R.FRand()<.29f) continue;
                    const V Block=At+W*(J*.318)+D*R.FRandRange(-.053f,.052f);
                    cobble(B,R,Block,R.FRandRange(.15f,.27f),R.FRandRange(.052f,.087f),
                        (I+J)%3==0 ? 0xca986e : 0xaa7957);
                }
            }
        }
        spill(B,Soil,R,Root+W*.42,Spin-.69f,2.14f,.369f,.072f,false);
    }

    constexpr uint32 ClayMark=0xad684d;
    // One continuous skin follows the desire lines across Mercy. The
    // worn shoulders dissolve under the grass, even at three-way junctions.
    // Use a dedicated stream, so decoration cannot move a harvest or quest.
    inline void market(Mesh& B,uint32 Seed)
    {
        using namespace Watch::Market;
        struct Track { XY a,d; float inv,w; };
        TArray<Track,TInlineAllocator<64>> Routes;
        auto trail=[&](XY A,XY C,float Width)
        {
            const float Dx=C.x-A.x,Dy=C.y-A.y;
            Routes.Add(Track{A,{Dx,Dy},1.f/FMath::Max(.01f,Dx*Dx+Dy*Dy),Width*.5f});
        };
        for(float S:{-1.f,1.f})
        {
            trail({-30.55f,21.064f*S},{29.72f,21.064f*S},2.84f);
            trail({-21.49f,0},{-21.49f,21.03f*S},2.16f);
            trail({-21.5f,10.1f*S},{28.56f,10.1f*S},2.29f);
            for(float X:{-12.58f,-2.31f,7.62f,17.42f,28.43f})
                trail({X,S*9.71f},{X,S*21.39f},1.9f);
            trail({-14.2f,5.28f*S},{-21.49f,10.1f*S},2.02f);
            trail({-14.2f,5.28f*S},{-5.6f,9.8f*S},1.64f);
        }
        trail({-29.908f,-20.89f},{-29.908f,20.89f},2.54f);
        trail({-30.f,0},{-4.08f,0},3.12f);
        trail({-18.96f,-7.94f},{-18.96f,7.94f},1.96f);
        for(int I=0;I<Places;++I)
        {
            const auto& F=frame(I);
            const float Y=I<Count?DoorY:0.f;
            const auto A=F.world(I<Count?2.95f:2.2f,Y);
            trail(A,F.world(4.47f,Y),1.75f);
        }
        auto path=[&](float X,float Y)
        {
            float Depth=-2.f,Rut=0.f;
            for(const auto& Road:Routes)
            {
                const float Dx=X-Road.a.x,Dy=Y-Road.a.y;
                const float U=FMath::Clamp((Dx*Road.d.x+Dy*Road.d.y)*Road.inv,0.f,1.f);
                const float D2=FMath::Square(Dx-U*Road.d.x)+FMath::Square(Dy-U*Road.d.y);
                if(D2>FMath::Square(Road.w+1.2f))continue;
                const float Dist=FMath::Sqrt(D2);
                Depth=FMath::Max(Depth,Road.w-Dist);
                if(Road.w>1.f)
                    Rut=FMath::Max(Rut,1.f-FMath::SmoothStep(.04f,.32f,FMath::Abs(Dist-.47f*Road.w)));
            }
            return FVector2f(Depth,Rut);
        };
        FRandomStream Dye(int32(Seed^0x3d91b215u));
        constexpr int32 Columns=251,Rows=211;
        FCorner Prev[Columns],Current[Columns];
        const auto Pale=FSoil::pigment(0xcfa576),Clay=FSoil::pigment(0x925b40);
        const auto Earth=FSoil::pigment(0x5e4836),Moss=FSoil::pigment(0x65703e);
        const auto Climate=Regions::biome(Seed);
        auto distort=[](float X,float Y)
        {
            return .38f*FMath::Sin(X*1.84f+.97f*Y)+.26f*FMath::Sin(Y*4.11f-.73f*X)
                +.28f*FMath::Cos(X*2.61f+Y*3.24f);
        };
        for(int32 J=0;J<Rows;++J)
        {
            for(int32 I=0;I<Columns;++I)
            {
                const float X=-37.f+.28f*I+Dye.FRandRange(-.071f,.071f);
                const float Y=-29.4f+.28f*J+Dye.FRandRange(-.071f,.071f);
                const float Wave=distort(X,Y),Fine=Dye.FRandRange(-.09f,.09f);
                const auto Wear=path(X+.143f*Wave,Y-.198f*Wave);
                const float Depth=Wear.X+Fine+Wave*.296f;
                const float Inside=FMath::SmoothStep(-.31f,.29f,Depth);
                const float Shine=FMath::Clamp(.37f+.27f*distort(X*.4f,Y*.6f)+Fine,0.f,1.f);
                const FLinearColor Silt=FMath::Lerp(FMath::Lerp(Clay,Pale,Shine),Earth,.56f*Wear.Y);
                const auto Margin=FMath::Lerp(Moss,Earth,FMath::Clamp(.5f+Wave*.38f,0.f,1.f));
                const float Z=-.014f+Inside*(.043f-.011f*Wear.Y+.006f*Wave+.028f*Fine);
                Current[I]={V(X,Y,Z),FMath::Lerp(Margin,Silt,Inside)};
                if(I && J && FMath::Max(FMath::Max(Current[I].P.Z,Current[I-1].P.Z),
                    FMath::Max(Prev[I].P.Z,Prev[I-1].P.Z))>0.)
                {
                    skin(B,ClayMark,Prev[I-1],Current[I-1],Current[I]);
                    skin(B,ClayMark,Prev[I-1],Current[I],Prev[I]);
                }
                const bool WestYard=X< -5.6f || FMath::Abs(Y)>10.2f;
                if(!WestYard || Depth<-.95f || FMath::Abs(X+13.f)<1.25f)continue;
                if(Depth<-.05f && Dye.FRand()<.16f && !underRoof(X,Y,.39f))
                {
                    const bool Bloom=Dye.FRand()<.16f;
                    Plants::patch(B,Dye,V(X,Y,-.005),Dye.FRandRange(.096f,.25f),Climate,Bloom,false);
                }
                else if(Depth>.12f && Dye.FRand()<.045f)
                {
                    const V At(X,Y,Z+.0035);
                    const V D=direction(Dye.FRandRange(-3.14f,3.14f)),A=across(D);
                    const bool Leaf=Dye.FRand()<.6f;
                    const uint32 Hue=Leaf ? (I%3==0?0xa64723:0xd08026):0x775338;
                    B.Quad(At-D*.064,At+A*.034,At+D*.071,At-A*.031,Hue);
                    if(Leaf)B.Face(At-D*.064,At+A*.034,At+up(.012),0xe3ab46);
                }
                else if(Depth>-.21f && Depth<.18f && Dye.FRand()<.041f)
                {
                    cobble(B,Dye,V(X,Y,0),Dye.FRandRange(.047f,.123f),Dye.FRandRange(.03f,.056f),
                        I%3?0x857468:0x685b4e);
                }
            }
            for(int32 I=0;I<Columns;++I)Prev[I]=Current[I];
        }
    }

    inline void apply(Mesh& B,uint32 Seed)
    {
        const auto Climate=Regions::biome(Seed);
        if (Climate!=Regions::Island && Climate!=Regions::Desert) return;
        const FSoil Soil(Climate==Regions::Island);
        const Wild::Layout Sites=Wild::layout(Seed);
        FRandomStream R(int32(Seed^0x633db2d5u));
        for (int32 Lane=-1;Lane<=1;++Lane)
        {
            traffic(B,Soil,R,Lane,Seed);
            // A few old diagonals break up the long, straight approach.
            // The narrow gap between them keeps the lane direction clear.
            for (int32 I=0;I<4;++I)
            {
                const float X=6.7f+I*8.9f+R.FRandRange(-1.51f,2.63f);
                const float S=(Lane+I)%2 ? -1.f : 1.f;
                const V P(X,WagonRoad::course(Seed,X,Lane).at(S*R.FRandRange(.43f,1.18f)),0);
                if (freeSpace(Sites,P,.91f))
                    repair(B,Soil,R,P,R.FRandRange(-.28f,.52f));
            }
        }

        // Colonies collect on one shoulder of a drift. Keep vegetation
        // below boot height and outside the trampled tread. The old well,
        // shop sites, salvage, moving workers and barricades stay clear.
        for (const float Side : {-1.f,1.f})
            for (int32 I=0;I<38;++I)
            {
                const bool Outer=I%2==0;
                const float X=R.FRandRange(Outer ? -5.4f : 8.f,37.f);
                const float Y=Side*(Outer ? R.FRandRange(8.62f,10.90f) : R.FRandRange(2.71f,3.24f));
                const V P(X,Y,0.);
                if (!freeSpace(Sites,P,.75f)) continue;
                const float Spin=R.FRandRange(-.68f,.29f);
                const V D=direction(Spin),W=across(D);
                const float Length=R.FRandRange(1.41f,3.84f);
                const float Width=R.FRandRange(.38f,.79f);
                if (freeSpace(Sites,P,Length*.58f))
                    spill(B,Soil,R,P,Spin,Length,Width,R.FRandRange(.062f,.154f),false);
                for (int32 J=0;J<6;++J)
                {
                    const V At=P+D*R.FRandRange(-.91f,.76f)+W*R.FRandRange(-.24f,.39f);
                    const bool Margin=FMath::Abs(At.Y)>8.44 ||
                        (FMath::Abs(At.Y)>2.47 && FMath::Abs(At.Y)<3.53);
                    if (!Margin || !freeSpace(Sites,At,.36f)) continue;
                    if (J<2)
                        cobble(B,R,At,R.FRandRange(.09f,.254f),R.FRandRange(.051f,.132f),
                            Soil.Shore ? 0xbca491 : 0xa75738);
                    else
                        Plants::patch(B,R,At-up(.004),R.FRandRange(.082f,.172f),Climate,J==4,false);
                }
            }

        // Damp ground leading away from the pump turns into small chips
        // of ceramic in the desert and the broken edge of a shell bank
        // near the water. Leave the actual pump base uncovered.
        for (int32 I=0;I<4;++I)
        {
            const V Foot(Wild::Well.x+.73+.27*I,Wild::Well.y-1.41-.082*I,.012);
            spill(B,Soil,R,Foot,-.32f,2.31f-.39f*I,.61f-.091f*I,.048f-.005f*I,true);
        }
        for (int32 I=0;I<41;++I)
        {
            const int32 Lane=R.RandRange(-1,1);
            const V P(R.FRandRange(4.5f,36.4f),6*Lane+(I%2 ? 1.f : -1.f)*R.FRandRange(1.44f,1.84f),0.);
            if (!freeSpace(Sites,P,.76f)) continue;
            for (int32 J=0;J<7;++J)
            {
                const V At=P+V(R.FRandRange(-.49f,.46f),R.FRandRange(-.147f,.149f),.026);
                wear(B,Soil,R,At,R.FRandRange(-2.98f,3.06f),R.FRandRange(.034f,.122f));
            }
        }
    }
}
