#pragma once

#include "WorldArt.h"
#include "KeeperArt.h"
#include "HouseFronts.h"
#include "MarketArt.h"
#include "Valley.h"
#include <cmath>
#include <cstddef>

// Alternative set dressing for the same three approaches. The expanded
// autumn market shares lot coordinates with collision and services. The
// small relic has its own local origin so it can be picked up independently.
namespace Watch::SurvivorArt
{
namespace Salvage
{
    inline constexpr unsigned KettleBlue=0x183b62, KettleRim=0xe0edda;

    inline void drum(Brush& B,float X,float Y,unsigned Finish)
    {
        B.tube(X,Y,.471f,.655f,.655f,.942f,Finish);
        B.tube(X,Y,.584f,.66f,.66f,.119f,Canvas);
        for (int I=0; I<4; ++I)
            B.tube(X,Y,.037f+I*.301f,.691f,.691f,.047f,I==2 ? Rust : Iron);
        B.tube(X,Y,.963f,.629f,.629f,.019f,Zinc);
        B.tube(X+.185f,Y,.984f,.102f,.102f,.033f,Iron);
    }

    inline void crate(Brush& B,float X,float Y,float Z,float Yaw)
    {
        const auto First=B.pieces.size();
        B.box(0,0,Z+.263f,.615f,.779f,.507f,Beam);
        for (int I=0; I<4; ++I)
        {
            B.box(.316f,0,Z+.064f+.129f*I,.027f,.777f,.114f,I==2 ? Fir : Oak);
            B.box(0,(I-1.5f)*.197f,Z+.517f,.625f,.182f,.032f,Greywood);
        }
        for (int Side : {-1,1})
        {
            B.box(.337f,.353f*Side,Z+.263f,.052f,.089f,.528f,Split);
            B.box(0,.241f*Side,Z+.54f,.641f,.042f,.019f,Iron);
        }
        B.box(.345f,0,Z+.265f,.053f,.755f,.076f,Fir,0,0,31);
        place(B,First,X,Y,Yaw);
    }

    inline void wheel(Brush& B,float X,float Y)
    {
        hoop(B,X,Y,.52f,.48f,.082f,Beam,16);
        hoop(B,X,Y,.52f,.525f,.035f,Iron,16);
        for (int I=0; I<6; ++I)
            B.box(X,Y,.52f,.034f,.946f,.043f,Fir,0,0,30.f*I+7);
        B.tube(X,Y,.52f,.168f,.168f,.228f,Oak,0,90);
        B.tube(X+.119f,Y,.52f,.102f,.102f,.064f,Zinc,0,90);
    }

    inline void woodpile(Brush& B,float X,float Y)
    {
        B.box(X,Y,.083f,1.039f,1.53f,.166f,Beam);
        for (int Row=0; Row<4; ++Row)
        {
            for (int I=0; I<6-Row; ++I)
            {
                const float D=Y+(I-2.5f+.5f*Row)*.234f;
                const float Z=.272f+.201f*Row;
                const float Length=.82f+.057f*((I+Row*3)%5);
                B.tube(X,D,Z,.227f,.227f,Length,Beam,0,90);
                B.tube(X+Length*.5f,D,Z,.184f,.184f,.018f,(I+Row)%3==0 ? Sap : Split,0,90);
            }
        }
        // A piece of roofing keeps the cut ends dry.
        B.box(X,Y,1.054f,1.164f,1.576f,.049f,Zinc,0,-6);
        B.box(X+.203f,Y-.097f,1.107f,.23f,1.414f,.072f,Beam,7,-6);
    }

    inline void sideWindow(Brush& B,int Seed,bool Windward)
    {
        constexpr float Y=-.479f;
        const bool Lit=Windward && (Seed==4 || Seed==2 || Seed==5);
        const float Slant=Seed%2 ? 14.f:-9.f;
        B.box(2.53f,Y,1.502f,.137f,1.316f,1.103f,Char);
        B.box(2.613f,Y,1.5f,.057f,1.119f,.912f,Lit ? Wick : Iron,0,0,0,Lit);
        B.box(2.656f,Y,1.524f,.062f,1.205f,.069f,Beam);
        for(float S:{-1.f,1.f})
        {
            B.box(2.645f,Y+.18f*S,1.5f,.053f,.047f,.945f,Beam);
            B.box(2.638f,Y+.612f*S,1.5f,.134f,.101f,1.132f,Greywood);
            B.box(2.619f,Y,1.505f+.54f*S,.271f,1.499f,.101f,Fir);
            B.tube(2.809f,Y+.622f*S,1.328f+.622f*S*std::tan(Slant*.7f*Radians),
                   .038f,.038f,.021f,Iron,0,90);
        }
        B.box(2.718f,Y,1.572f,.066f,1.554f,.159f,Seed==3 ? Rust:Oak,0,0,Slant);
        B.box(2.775f,Y+.019f,1.328f,.061f,1.412f,.168f,Greywood,0,0,-.7f*Slant);
        if(!Windward) return;
        // A section of a door has been used to cover the broken pane.
        // The original hinge, head of a nail and band of tin are still on.
        const float S=Seed%2 ? 1.f:-1.f;
        B.box(2.809f,Y+.428f*S,1.592f,.075f,.25f,1.143f,Seed%2 ? Beam:Petrol,0,0,5*S);
        B.box(2.865f,Y+.413f*S,1.883f,.047f,.331f,.086f,Zinc,0,0,7*S);
        B.tube(2.884f,Y+.565f*S,1.866f,.063f,.063f,.151f,Rust);
        B.tube(2.887f,Y+.314f*S,1.899f,.041f,.041f,.035f,Iron,0,90);
        B.box(2.859f,Y+.476f*S,1.09f,.038f,.238f,.114f,Fir,0,0,-4*S);
        if(!Lit) B.box(2.649f,Y-.357f*S,1.754f,.029f,.037f,.41f,Wick,0,0,0,true);
    }

    inline void door(Brush& B,float Y,unsigned Paint,int Seed)
    {
        B.box(2.062f,Y,1.274f,.118f,1.219f,2.183f,Char);
        for (int I=0; I<6; ++I)
        {
            const float U=Y+(I-2.5f)*.165f;
            const float Chip=.019f*((I+3*Seed)%4);
            const bool Repair=(I+Seed)%5==0;
            B.box(2.142f,U,1.25f+.5f*Chip,.051f,.151f,1.971f-Chip,Repair ? Fir:Paint);
            if(Repair)
                B.box(2.175f,U-.012f,.462f,.033f,.125f,.316f,Beam,0,0,5);
        }
        for (int Side : {-1,1})
        {
            B.box(2.134f,Y+.569f*Side,1.295f,.152f,.111f,2.202f,Greywood);
            B.box(2.195f,Y-.243f,1.265f+Side*.732f,.083f,.612f,.081f,Iron);
            B.tube(2.246f,Y-.463f,1.265f+Side*.732f,.036f,.036f,.031f,Tin,0,90);
        }
        B.box(2.189f,Y,1.856f,.055f,.506f,.206f,Char);
        const bool Open=Seed==3 || Seed==6;
        B.box(2.225f,Y,1.854f,.03f,.443f,.132f,Open ? Wick:Zinc,0,0,0,Open);
        B.box(2.255f,Y,1.907f,.119f,.504f,.046f,Iron,0,Open ? -9:-47);
        for(float S:{-1.f,1.f})
            B.box(2.243f,Y+.119f*S,1.831f,.037f,.043f,.153f,Beam);
        const float Cut=Seed%2 ? -14.f:12.f;
        B.box(2.18f,Y,.868f,.048f,.968f,.136f,Seed==5 ? Greywood:Beam,0,0,Cut);
        for(float S:{-1.f,1.f})
            B.tube(2.21f,Y+.367f*S,.868f-.367f*S*std::tan(Cut*Radians),.041f,.041f,.026f,Zinc,0,90);
        B.box(2.198f,Y,.374f,.054f,.942f,.119f,Seed==2 ? Rust:Zinc,0,0,-1.3f);
        B.box(2.2f,Y+.326f,1.405f,.047f,.194f,.134f,Oak,0,0,4);
        B.box(2.227f,Y+.327f,1.229f,.071f,.121f,.259f,Iron);
        B.ball(2.294f,Y+.327f,1.235f,.116f,.109f,.112f,Brass);
        B.box(2.344f,Y,.101f,.641f,1.373f,.202f,Slate);
        B.box(2.387f,Y,.215f,.667f,1.433f,.036f,Fieldstone);
        B.box(2.562f,Y,2.438f,1.162f,1.811f,.089f,Zinc,0,-10);
        B.box(3.112f,Y,2.331f,.097f,1.864f,.123f,Beam);
        for (int Side : {-1,1})
            B.box(2.57f,Y+.751f*Side,2.062f,1.128f,.099f,.107f,Fir,0,30);
        for (int I=-3; I<=3; ++I)
            B.box(2.556f,Y+I*.249f,2.49f,1.199f,.04f,.054f,Tin,0,-10);
    }

    // Standing seams run down the pitch. Short replacements lap the original
    // sheets and are pinned with spare timbers.
    inline void roof(Brush& B,float Slope,unsigned Finish,int Seed)
    {
        const float Ridge=2.598f+2.5f*Slope;
        const float Angle=std::atan(Slope)/Radians;
        const float Run=std::sqrt(1.f+Slope*Slope);
        for (int Side : {-1,1})
        {
            const float S=float(Side);
            B.box(0,S*1.437f,Ridge-1.437f*Slope,4.761f,2.889f*Run,.117f,Char,0,0,Angle*S);
            for (int I=0; I<9; ++I)
            {
                const float X=(I-4)*.527f;
                const int N=Seed*13+I*7+Side;
                const float Overhang=2.899f+.018f*(N%6);
                const unsigned Skin=N%5==1 ? Rust : (N%4==0 ? Zinc : Finish);
                B.box(X,S*Overhang*.5f,Ridge+.089f-Slope*Overhang*.5f,
                      .524f,Overhang*Run,.053f,Skin,0,0,Angle*S);
                B.box(X-.251f,S*1.46f,Ridge+.131f-Slope*1.46f,
                      .039f,2.91f*Run,.062f,Skin,0,0,Angle*S);
                if (N%4==0)
                {
                    const float D=.866f+.505f*(N%3);
                    B.box(X,S*D,Ridge+.165f-Slope*D,.482f,.91f,.036f,
                          Skin==Rust ? Tin : Rust,0,0,Angle*S);
                }
            }
            B.box(.321f,S*1.892f,Ridge+.22f-1.892f*Slope,3.46f,.137f,.083f,
                  Greywood,0,0,Angle*S);
            B.box(0,2.839f*S,Ridge-.074f-2.839f*Slope,4.91f,.122f,.154f,Beam);
            B.box(-2.393f,1.449f*S,Ridge-1.449f*Slope,.109f,2.954f*Run,.158f,Fir,0,0,Angle*S);
            // Use the side opposite the tarpaulin to show exposed rafter
            // tails, a broken bargeboard and the bent outer sheet.
            const bool Leeward=Side==(Seed==1 || Seed==3 || Seed==4 ? -1:1);
            const float BreakAt=Leeward ? 1.423f+.206f*(Seed%3):2.954f;
            const float Midpoint=BreakAt*.5f-.028f;
            B.box(2.393f,Midpoint*S,Ridge-Midpoint*Slope,.109f,BreakAt*Run,.158f,Fir,0,0,Angle*S);
            if(!Leeward) continue;
            const float Join=BreakAt+.212f;
            const float Lower=(Join+2.985f)*.5f;
            B.box(2.381f,Lower*S,Ridge-.067f-Lower*Slope,.13f,(2.985f-Join)*Run,.207f,
                  Greywood,0,0,S*(Angle+5));
            B.box(2.422f,Join*S,Ridge-.022f-Join*Slope,.071f,.703f,.068f,Beam,0,0,S*(Angle+14));
            B.box(2.455f,Join*S,Ridge-.075f-Join*Slope,.06f,.147f,.261f,Rust,0,0,S*(Angle-8));
            B.tube(2.495f,Join*S,Ridge-.07f-Join*Slope,.052f,.052f,.046f,Iron,0,90);
            for(float D:{.615f,1.374f,2.334f})
            {
                B.box(2.261f,S*D,Ridge-.149f-D*Slope,.539f,.132f,.163f,Beam,0,0,Angle*S);
                B.box(2.536f,S*D,Ridge-.149f-D*Slope,.023f,.114f,.136f,D>2 ? Fir:Oak,0,0,Angle*S);
            }
            B.box(2.228f,S*2.935f,Ridge+.055f-2.935f*Slope,.527f,.423f,.046f,Zinc,0,3,S*(Angle+27));
            B.box(2.401f,S*3.08f,Ridge-.203f-2.935f*Slope,.172f,.335f,.05f,Rust,0,7,S*(Angle+41));
        }
        B.tube(0,0,Ridge+.121f,.221f,.221f,4.909f,Iron,0,90);
        for (int I=0; I<5; ++I)
            B.tube(-2.f+I,0,Ridge+.121f,.244f,.244f,.058f,Rust,0,90);
    }

    inline void flue(Brush& B,float Y,float Ridge,float Slope,bool Stove)
    {
        // Meet the stove's own pipe or terminate inside the pitched roof.
        // A fixed pipe length left a blind stub above several counters.
        const float X=Stove ? -1.628f:-.911f;
        const float Cap=Ridge+.771f, Sheet=Ridge-Slope*std::abs(Y);
        const float Bottom=Stove ? 2.701f : Sheet-.022f;
        B.tube(X,Y,(Bottom+Cap)*.5f,.254f,.254f,Cap-Bottom,Zinc);
        B.tube(X,Y,Cap-.391f,.291f,.291f,.086f,Iron);
        B.tube(X,Y,Cap-.919f,.283f,.283f,.065f,Rust);
        B.tube(X,Y,Cap,.339f,.339f,.112f,Iron);
        B.tube(X,Y,Cap+.092f,.194f,.194f,.131f,Char);
        B.cone(X,Y,Cap+.208f,.387f,.387f,.209f,Iron);
        strut(B,X,Y,Cap-.346f,X+1.088f,Y,Sheet+.034f,.034f,Iron);
    }

    inline void shack(Brush& B,float X,float Y,float Yaw,int Seed,float Scale,bool Open=false)
    {
        const auto First=B.pieces.size();
        const float NearSide=Yaw>0 ? 1.f : -1.f;
        const float Slope=.475f+.083f*(Seed%4);
        const float Ridge=2.598f+2.5f*Slope;
        const unsigned Paint=Seed%2==0 ? Petrol : Rust;
        B.box(0,0,.162f,4.179f,5.089f,.324f,Slate);
        // Keep the original back wall. A half metre recess takes the
        // shop shelf and lets the front bars cast a shadow onto the goods.
        constexpr float Rear=-1.9715f;
        if(!Open)
            B.box((Fronts::Back+Rear)*.5f,0,1.424f,Fronts::Back-Rear,4.94f,2.269f,Char);
        for (int End : {-1,1})
        {
            const float S=float(End);
            // The individual boards follow the roof line. Short crosspieces
            // cover their joints and some are braced with salvaged shutters.
            for (int I=0; I<20; ++I)
            {
                const float D=(I-9.5f)*.247f;
                const float Top=Ridge-Slope*std::abs(D);
                const bool Cut=End>0 && I>=Fronts::FirstBoard && I<=Fronts::LastBoard;
                const bool Entry=Open && End>0 && I>=3 && I<=8;
                const float Start=Entry ? 2.46f : Cut ? Fronts::Lintel:.29f;
                const float BoardX=1.992f*S+.003f*((I*5+Seed)%3-1);
                // Rotate the cut, not the wall. The stock cube runs its
                // grain along Y. Stretching Z gave the entire back wall
                // identical wavy cross-grain behind the counter.
                if(Open && End<0)
                    B.box(BoardX,D,(Top+Start)*.5f,.084f,Top-Start,.247f,board(I*7+Seed),0,0,90);
                else B.box(BoardX,D,(Top+Start)*.5f,.084f,.247f,Top-Start,board(I*7+Seed));
                if(Cut)
                    B.box(BoardX,D,(Fronts::Sill+.29f)*.5f,.084f,.247f,Fronts::Sill-.29f,board(I+Seed));
                if(I%3==0)
                    B.box(2.045f*S,D+.115f,(Top+Start+.07f)*.5f,.047f,.045f,Top-Start-.171f,Beam);
            }
            B.box(1.737f,2.414f*S,1.424f,.478f,.094f,2.269f,Char);
            B.box(2.048f*S,0,2.493f,.19f,5.249f,.142f,Beam);
            B.box(2.044f*S,0,(Ridge+2.525f)*.5f,.134f,.123f,Ridge-2.525f,Oak);
            for (int I=0; I<10; ++I)
            {
                B.box(2.073f*S,.493f*(I-4.5f),.184f,.173f,.471f,.297f,
                      (I+Seed)%3==0 ? Ash : Fieldstone);
                if(Open && I>=3 && I<=8)
                {
                    for(float E:{-1.f,1.f})
                        B.box(E*1.377f,2.491f*S,.411f+.221f*I,1.368f,.087f,.205f,board(I+Seed));
                }
                else B.box(0,2.491f*S,.411f+.221f*I,4.122f,.087f,.205f,board(I+Seed));
            }
            for (int Corner : {-1,1})
            {
                B.box(1.997f*Corner,2.475f*S,1.438f,.182f,.194f,2.369f,Beam);
                B.box(2.136f*Corner,2.487f*S,2.558f,.571f,.154f,.179f,Fir);
                B.box(2.107f*Corner,2.484f*S,2.259f,.593f,.117f,.116f,Oak,0,55.f*Corner);
            }
            if(Open)
            {
                // Thin windproof lining between the original plank courses,
                // with a real opening on both sides of the room.
                for(float E:{-1.f,1.f})
                    B.box(E*1.363f,2.433f*S,1.39f,1.327f,.035f,2.206f,Char);
                B.box(0,2.438f*S,.665f,1.43f,.04f,.754f,Beam);
                B.box(0,2.438f*S,2.344f,1.43f,.04f,.35f,Beam);
                MarketArt::light(B,Seed,S);
            }
            else
            {
                const auto Wall=B.pieces.size();
                sideWindow(B,Seed,S==NearSide);
                B.box(2.575f,1.21f,1.235f,.126f,.137f,2.311f,Beam,0,0,-31);
                B.box(2.617f,0,.417f,.129f,4.128f,.195f,Fir);
                place(B,Wall,0,0,90.f*S);
            }
        }
        if(Open && Seed>6)
        {
            B.box(1.821f,1.107f,1.133f,.746f,1.419f,.131f,Oak);
            B.box(1.733f,1.107f,.693f,.474f,1.198f,.772f,Beam);
            B.box(2.031f,1.114f,1.739f,.11f,1.346f,.075f,Beam);
            for(float S:{-1.f,1.f})
                B.box(2.048f,1.114f+.273f*S,1.727f,.101f,.065f,1.209f,Fir);
            if(Seed==8)
            {
                B.box(2.135f,1.123f,1.729f,.101f,.498f,.503f,Canvas);
                B.box(2.203f,1.123f,1.729f,.048f,.366f,.121f,Rust);
                B.box(2.207f,1.123f,1.729f,.048f,.121f,.366f,Rust);
            }
            else lamp(B,1.854f,1.514f,1.411f);
        }
        else
        {
            Fronts::bay(B,Seed);
            if(Open)
            {
                B.box(1.486f,Fronts::Mid,1.716f,.041f,1.279f,1.19f,Beam);
                B.box(1.737f,Fronts::Mid,.731f,.502f,1.252f,.813f,Oak);
            }
        }
        Fronts::shutter(B,Seed);
        Fronts::footings(B,Seed);
        if(Open)
        {
            const auto Trade=Market::Lots[Seed-1].Sign;
            MarketArt::porch(B,Trade);
            MarketArt::room(B,Trade);
        }
        else door(B,-.974f,Paint,Seed);
        B.box(2.104f,.971f,2.897f,.085f,.642f,.337f,Char);
        for (int I=0; I<4; ++I)
        {
            const bool Broken=I==Seed%4;
            B.box(2.173f,Broken ? 1.107f:.971f,2.785f+I*.075f,.118f,Broken ? .389f:.661f,.043f,
                  Broken ? Oak:Greywood,0,-19,Broken ? 11:0);
        }
        if(Seed==3 || Seed==5)
            B.box(2.15f,.763f,2.783f+(Seed%4)*.075f,.026f,.18f,.06f,Wick,0,0,0,true);
        roof(B,Slope,Seed%3==0 ? Petrol : (Seed%3==1 ? Zinc : Rust),Seed);
        const bool Stove=Open && (Seed==Market::Fuel+1 || Seed==Market::Forge+1);
        flue(B,Stove ? -1.457f:-NearSide*1.334f,Ridge,Slope,Stove);
        if (!Open && Seed%2==0) lamp(B,2.967f,-1.563f,1.936f);
        if (Seed==4)
        {
            // A patched aerial and a ladder against the repair shack.
            B.tube(1.806f,.334f,Ridge+.683f,.061f,.061f,2.576f,Zinc);
            for (int I=0; I<4; ++I)
                B.box(1.806f,.334f,Ridge+1.282f+.192f*I,.049f,1.896f-.367f*I,.042f,
                      I==1 ? Rust : Iron,32.f+2.f*I);
            for (int Sign : {-1,1})
            {
                strut(B,1.806f,.334f,Ridge+1.183f,1.109f,2.134f*Sign,
                      Ridge-2.134f*Slope,.019f,Iron);
                if(!Open) strut(B,.186f+.329f*Sign,3.728f,0,.186f+.329f*Sign,2.769f,2.961f,.081f,Fir);
            }
            for (int I=0; !Open && I<9; ++I)
                B.box(.186f,3.647f-.102f*I,.248f+.314f*I,.728f,.068f,.064f,
                      I%3==0 ? Greywood : Oak);
        }
        if (Seed==6 && !Open)
        {
            // One wall is still missing its outer skin. Weighted canvas
            // hangs from a pole, with an old grain sack sewn over the split.
            B.tube(.759f,-2.856f,2.141f,.091f,.091f,2.439f,Beam,0,90);
            for (int Sign : {-1,1})
                B.box(.759f+1.061f*Sign,-2.718f,2.178f,.103f,.464f,.087f,Fir);
            for (int I=0; I<8; ++I)
            {
                const float U=-.063f+.239f*I;
                const float Depth=I%2==0 ? -2.878f : -2.91f;
                B.box(U,Depth,1.46f,.253f,.049f,1.392f-.051f*(I%3),I==1 ? Olive : Petrol,0,0,-3);
                B.tube(U,-2.945f,2.116f,.041f,.041f,.023f,Brass,0,0,90);
            }
            B.box(.613f,-2.962f,1.543f,.688f,.044f,.449f,Canvas,0,6,-3);
            B.box(.625f,-2.99f,1.472f,.527f,.031f,.05f,Ochre,0,6,-3);
            B.box(.779f,-2.959f,.838f,2.1f,.086f,.081f,Beam);
        }
        if (Open && Seed%2==1)
        {
            if(Seed==7) woodpile(B,2.873f,1.31f);
            if(Seed==9) wheel(B,2.282f,1.548f);
        }
        else if (Seed%2==1)
        {
            woodpile(B,1.182f,NearSide*3.37f);
            wheel(B,2.291f,1.964f);
        }
        else
        {
            drum(B,2.626f,1.813f,Petrol);
            crate(B,2.628f,.901f,0,-6);
            crate(B,2.623f,.903f,.542f,7);
        }
        // Catchment gutter and drain supply a repurposed oil drum.
        B.tube(-.086f,NearSide*2.948f,2.386f-.41f*Slope,.145f,.145f,4.662f,Zinc,0,90);
        for (int I=-1; I<=1; ++I)
            B.box(1.72f*I,NearSide*2.917f,2.465f-.41f*Slope,.056f,.19f,.225f,Iron);
        if(!Open)
        {
            B.tube(-1.639f,NearSide*2.948f,1.531f,.117f,.117f,1.235f,Zinc);
            B.tube(-1.639f,NearSide*2.948f,1.775f,.159f,.159f,.072f,Iron);
            drum(B,-1.643f,NearSide*3.061f,Seed%2==0 ? Rust : Zinc);
        }
        place(B,First,X,Y,Yaw,Scale);
    }

    inline void shelter(Brush& B,float X,float Y,float Yaw,bool Kitchen)
    {
        const auto First=B.pieces.size();
        const unsigned Cover=Kitchen ? Olive : Petrol;
        B.box(0,0,.111f,4.13f,5.253f,.222f,Beam);
        for (int I=0; I<18; ++I)
        {
            const float D=(I-8.5f)*.288f;
            B.box(0,D,.218f,4.113f,.273f,.064f,board(I));
            B.box(-1.974f,D,1.303f,.087f,2.297f,.279f,board(I+4),0,0,90);
        }
        for (int Side : {-1,1})
        {
            const float S=float(Side);
            for (int I=0; I<3; ++I)
            {
                const float Height=I==0 ? 2.496f : (I==1 ? 3.524f : 2.638f);
                B.tube((I-1)*1.94f,2.482f*S,Height*.5f,.156f,.156f,Height,Beam);
                for (int J=0; J<3; ++J)
                    B.tube((I-1)*1.94f,2.482f*S,Height-.234f+.046f*J,.18f,.18f,.04f,Sap);
                B.box((I-1)*1.94f,0,Height-.088f,.169f,5.334f,.142f,Oak);
            }
            strut(B,-1.91f,2.469f*S,.342f,.036f,2.469f*S,2.549f,.133f,Fir);
            strut(B,1.9f,2.488f*S,1.8f,1.295f,2.488f*S,2.891f,.114f,Fir);
            for (int I=0; I<8; ++I)
                B.box(-1.038f,2.478f*S,.371f+.239f*I,1.817f,.069f,.214f,board(I));
        }
        // Three short runs per slope form the sag in a patched canvas fly.
        for (int Side : {-1,1})
        {
            const float S=float(Side);
            for (int Run=0; Run<3; ++Run)
            {
                const float A=Run*.799f, D=A+.8f;
                const float Upper=3.61f-.47f*A-.141f*std::sin(A*1.31f);
                const float Lower=3.61f-.47f*D-.141f*std::sin(D*1.31f);
                const float Angle=S*std::atan2(Lower-Upper,.8f)/Radians;
                const float Length=std::sqrt(.64f+(Upper-Lower)*(Upper-Lower))+.019f;
                for (int I=0; I<9; ++I)
                {
                    const float Front=(A+D)*.5f*S, Centre=(Upper+Lower)*.5f;
                    const float Across=(I-4)*.627f;
                    B.box(Front,Across,Centre,Length,.629f,.073f,I==2 || I==8 ? Canvas : Cover,0,Angle);
                    B.box(Front,Across-.309f,Centre+.032f,Length,.034f,.059f,Beam,0,Angle);
                    if ((I+3*Run)%7==0)
                        B.box(Front,Across,Centre+.058f,.435f,.389f,.032f,Run==0 ? Rust : Olive,0,Angle);
                }
            }
        }
        Fronts::valance(B,Kitchen);
        Fronts::backWall(B,Kitchen);
        B.tube(0,0,3.613f,.161f,.161f,5.948f,Beam,0,0,90);
        B.box(1.883f,0,1.071f,.849f,3.966f,.119f,Fir);
        for (int Side : {-1,1})
        {
            B.box(1.881f,1.713f*Side,.651f,.595f,.133f,.829f,Beam);
            B.box(2.25f,1.298f*Side,.682f,.072f,1.221f,.621f,Cover);
        }
        lamp(B,1.941f,1.543f,2.092f);
        if (Kitchen)
        {
            // Salvaged enamel stockpot, ladle, tins and low camp stove.
            B.tube(1.886f,-.936f,1.237f,.554f,.554f,.214f,KettleBlue);
            B.tube(1.886f,-.936f,1.325f,.559f,.559f,.016f,KettleRim);
            B.tube(1.886f,-.936f,1.362f,.582f,.582f,.038f,Tin);
            B.tube(1.886f,-.936f,1.379f,.522f,.522f,.008f,Ochre);
            // The working spoon moves in Jo's hand. Clip the spare to
            // the far handle rather than leaving a second upright stick.
            for(float S:{-1.f,1.f})
            {
                B.box(1.886f,-.936f+S*.326f,1.291f,.153f,.031f,.031f,Iron);
                for(float D:{-1.f,1.f})
                    B.box(1.886f+D*.078f,-.936f+S*.287f,1.291f,.023f,.097f,.031f,Iron);
            }
            B.tube(1.901f,-1.267f,1.316f,.025f,.025f,.426f,Split,0,90);
            B.ball(2.103f,-1.267f,1.318f,.123f,.074f,.031f,Oak);
            for(int I=0;I<14;++I)
            {
                const float A=I*2.4f,R=.069f+.013f*I;
                B.ball(1.886f+R*std::cos(A),-.936f+R*std::sin(A),1.382f,.038f,.022f,.012f,
                       I%3==0?Olive:I%3==1?Sap:Rust,32.f*I);
            }
            B.box(-.611f,-1.58f,.627f,.853f,.883f,.764f,Iron);
            B.box(-.176f,-1.58f,.623f,.036f,.614f,.436f,Char);
            for (int I=0; I<4; ++I)
                B.box(-.147f,-1.783f+I*.133f,.619f,.019f,.063f,.211f,Wick,0,0,0,true);
            B.tube(-.848f,-1.594f,2.609f,.177f,.177f,3.266f,Zinc);
            B.cone(-.848f,-1.594f,4.343f,.387f,.387f,.203f,Iron);
            for (int I=0; I<6; ++I)
            {
                const float Row=.124f+I*.239f, X0=1.993f-.048f*(I%3),H=I==3?.159f:.197f+.023f*(I%3);
                B.tube(X0,Row,1.131f+H*.5f,.157f,.157f,H,I%2==0 ? Rust : Zinc);
                B.tube(X0,Row,1.131f+H*.42f,.159f,.159f,.084f,KettleRim);
                B.tube(X0,Row,1.14f+H,.168f,.168f,.023f,Tin);
                B.box(X0+.079f,Row,1.131f+H*.42f,.005f,.039f,.039f,I%3==0?KettleBlue:Rust,0,0,45);
            }
        }
        else
        {
            B.box(-.664f,.198f,.569f,2.112f,.884f,.227f,Canvas);
            B.tube(-1.449f,.198f,.767f,.281f,.281f,.859f,Olive,0,0,90);
            // Bottom on the bench. The top meets the drawknife on the pull
            // with a fraction of a millimetre of bite before the return.
            constexpr float Bench=1.071f+.119f*.5f, Cut=1.213f;
            B.box(1.842f,.583f,(Bench+Cut)*.5f,.456f,1.124f,Cut-Bench,Sap,9);
            B.tube(1.821f,-.266f,1.154f,.09f,.09f,.494f,Canvas,0,90);
            for (int I=0; I<4; ++I)
                B.box(-1.899f,-.881f+I*.604f,1.626f,.039f,.497f,.65f,I==0 ? Canvas : Sap,0,0,I*4.f-6);
            wheel(B,2.275f,-1.758f);
        }
        crate(B,.668f,1.931f,.243f,-7);
        crate(B,.664f,1.932f,.788f,11);
        place(B,First,X,Y,Yaw);
    }

    inline void cistern(Brush& B,float X,float Y)
    {
        const auto First=B.pieces.size();
        for (int I=0; I<4; ++I)
        {
            const auto Side=B.pieces.size();
            B.box(1.17f,1.17f,2.04f,.264f,.264f,4.081f,Beam);
            B.box(1.17f,1.17f,.275f,.481f,.481f,.55f,Slate);
            B.box(1.229f,0,3.809f,.213f,2.859f,.319f,Oak);
            strut(B,1.164f,-1.172f,.514f,1.164f,1.17f,3.79f,.174f,Fir);
            place(B,Side,0,0,90.f*I);
        }
        B.box(0,0,4.031f,3.514f,3.517f,.216f,Greywood);
        B.tube(0,0,5.587f,3.09f,3.09f,2.916f,Zinc);
        for (int I=0; I<6; ++I)
            B.tube(0,0,4.23f+I*.542f,3.176f,3.176f,.088f,I%3==0 ? Rust : Iron);
        B.cone(0,0,7.501f,3.564f,3.564f,.965f,Rust);
        B.tube(0,0,7.997f,.413f,.413f,.197f,Iron);
        for (int Side : {-1,1}) B.box(1.809f,.337f*Side,2.244f,.078f,.079f,4.48f,Zinc);
        for (int I=0; I<14; ++I) B.box(1.823f,0,.224f+I*.303f,.074f,.766f,.063f,Tin);
        B.tube(-.586f,1.827f,2.728f,.166f,.166f,5.421f,Rust);
        B.tube(-.586f,1.546f,5.425f,.166f,.166f,.734f,Rust,0,0,90);
        place(B,First,X,Y,102);
    }
}

inline void buildings(Brush& B,bool West=false)
{
    using namespace Salvage;
    // Use the former building pads between the trees. The cook tent also
    // takes the place of the bright striped market behind Mira.
    if(West)
    {
        for(const auto& L:Market::Lots)
        {
            if(L.Sign<=Market::Guard)
                shack(B,L.X,L.Y,L.Yaw,int(L.Sign)+1,L.Scale,true);
            else
                MarketArt::building(B,L);
        }
        for(const auto& Stall:Market::Stalls)
        {
            const bool Food=Stall.Sign==Market::Kitchen || Stall.Sign==Market::Canteen ||
                            Stall.Sign==Market::Smokehouse;
            shelter(B,Stall.X,Stall.Y,Stall.Yaw,Food);
            const auto Start=B.pieces.size();
            MarketArt::sign(B,Stall.Sign,MarketArt::StallX,0,MarketArt::StallZ);
            for(float S:{-1.f,1.f}) B.box(2.213f,.823f*S,2.537f,.687f,.094f,.103f,Iron);
            if(Stall.Sign==Market::Wheelwright) wheel(B,2.216f,1.227f);
            if(Stall.Sign==Market::Smokehouse)
            {
                B.tube(1.718f,.025f,2.44f,.097f,.097f,2.126f,Beam,0,0,90);
                for(int I=-2;I<=2;++I)
                {
                    const float Y=I*.423f;
                    B.tube(1.713f,Y,2.251f,.026f,.026f,.399f,Sap);
                    B.ball(1.71f,Y,1.912f,.193f,.247f,.471f,Rust,0,0,9.f*I);
                }
            }
            place(B,Start,Stall.X,Stall.Y,Stall.Yaw);
        }
        cistern(B,19.248f,-21.181f);
        return;
    }
    shack(B,-10.802f,-5.046f,9,1,1.f);
    shack(B,-11.273f,4.716f,-5,2,1.07f);
    shelter(B,2.88f,-15.37f,90,true);
    shack(B,12.046f,-16.443f,94,3,1.f);
    shack(B,22.337f,-16.627f,99,4,1.056f);
    shack(B,2.628f,16.425f,-83,5,.993f);
    shelter(B,12.063f,15.829f,-96,false);
    shack(B,22.86f,16.614f,-100,6,1.074f);
    cistern(B,19.248f,-21.181f);
}

// The fence follows the existing walk limits. Lanterns hang on rough posts
// at the old light positions. There is no overhead bunting or gate lintel.
inline void boundary(Brush& B,bool West=false)
{
    using namespace Salvage;
    auto Rail = [&](float X,float Y,float Length,int Bays,float Turn,int Seed)
    {
        const auto First=B.pieces.size();
        const float Span=Length/Bays;
        for (int I=0; I<=Bays; ++I)
        {
            const int N=I*13+Seed;
            const float U=I*Span;
            const float Height=1.169f+.063f*(N%6);
            const float Lean=(N%5-2)*1.55f;
            B.box(U,0,Height*.5f,.171f,.162f,Height,Beam,0,Lean);
            B.box(U,-.008f,Height-.207f,.196f,.186f,.083f,N%2==0 ? Zinc : Oak,0,Lean);
            if (I==Bays) continue;
            for (int Row=0; Row<2; ++Row)
            {
                B.box(U+Span*.5f,.092f,.389f+.531f*Row,Span+.076f,.086f,.146f,
                      N%3==0 ? Greywood : Oak,0,(N%3-1)*2.f);
            }
            if (I%4==1)
                strut(B,U,.174f,.264f,U+Span,.174f,1.019f,.114f,Fir);
            if(N%5==0 && !(Seed==5 && I==0 && Y>0))
            {
                B.box(U+Span*.562f,.025f,.634f,Span*.719f,.057f,.922f,Zinc,0,-3);
                for (int J=-3; J<=3; ++J)
                    B.box(U+Span*(.562f+.093f*J),-.011f,.629f,.038f,.051f,.937f,
                          J==2 ? Rust : Tin,0,-3);
            }
            else if (N%3==1)
            {
                for (int J=0; J<4; ++J)
                {
                    const float H=1.053f+.081f*((J+N)%4);
                    B.box(U+.32f+.231f*J,.009f,.5f*H,.196f,.088f,H,board(J+N),0,J*3.f-6.f);
                }
            }
        }
        place(B,First,X,Y,Turn);
    };
    if(West)
    {
        // Follow the outer flood wall. Only the angler's race and Jo's
        // serving shelf retain rails along the old market edge.
        for(float S:{-1.f,1.f})
            Rail(-38.8f,29.8f*S,70.27f,25,0,S>0 ? 9:6);
        Rail(-38.8f,-29.8f,59.6f,21,90,12);
        Rail(31.47f,-29.8f,18.32f,7,90,13);
        Rail(31.47f,11.48f,18.32f,7,90,14);
        Rail(-6.49f,11.48f,2.7114f,1,0,5);
        Rail(2.09f,-11.48f,2.07f,1,0,7);
    }
    else
    {
        Rail(-6.49f,-11.48f,37.96f,14,0,7);
        Rail(-6.49f,11.48f,37.96f,14,0,5);
        Rail(-6.49f,-11.48f,22.96f,9,90,12);
    }
    for (int Side : {-1,1})
    {
        const float S=float(Side);
        for (int X : {0,12,24})
        {
            const float At=float(X);
            B.tube(At,12.23f*S,1.664f,.157f,.157f,3.329f,Beam);
            B.tube(At,12.23f*S,.331f,.262f,.262f,.662f,Iron);
            B.box(At,11.953f*S,3.051f,.117f,1.198f,.113f,Greywood);
            strut(B,At,12.237f*S,2.567f,At,11.821f*S,3.041f,.083f,Fir);
            B.tube(At,12.23f*S,3.119f,.188f,.188f,.111f,Iron);
            lamp(B,At,11.6f*S,2.6f);
        }
        for (int I : {3,9})
        {
            const float Y=S*I;
            B.box(31.843f,Y,1.929f,.235f,.237f,3.859f,Beam);
            B.box(31.842f,Y,.308f,.552f,.536f,.616f,Slate);
            B.box(31.842f,Y,.653f,.598f,.588f,.107f,Fieldstone);
            B.box(31.656f,Y,3.724f,1.262f,.126f,.139f,Greywood);
            B.box(31.826f,Y,3.613f,.269f,.278f,.115f,Iron);
            strut(B,31.84f,Y,3.228f,31.44f,Y,3.674f,.101f,Oak);
            lamp(B,31.247f,Y,3.25f);
            // Hand-painted two-bar trail blazes survive on the old poles.
            B.box(31.714f,Y,1.739f,.052f,.24f,.406f,Rust);
            B.box(31.681f,Y,1.786f,.023f,.183f,.061f,Canvas);
            B.box(31.681f,Y,1.669f,.023f,.183f,.061f,Canvas);
        }
        B.box(31.792f,10.349f*S,.386f,.441f,2.451f,.761f,Beam);
        B.box(31.673f,10.349f*S,.817f,.409f,2.487f,.142f,Greywood);
    }
}

// A ruined toll road continues beyond the spawn line at X=40. The remnants
// stand outboard of all three lanes so the mountains show through the gap.
inline void road(Brush& B)
{
    using namespace Salvage;
    B.box(50.6f,0,-.102f,10.6f,3.791f,.222f,0x85634e);
    B.box(50.6f,0,-.067f,10.6f,3.427f,.162f,0xa67d5b);
    for (int Row=0; Row<17; ++Row)
    {
        const float X=40.912f+Row*.696f;
        for (int I=-2; I<=2; ++I)
        {
            const int N=((Row+1)*31+(I+3)*47+Row*(I+4))%97;
            if (N%5==1 || (Row>9 && N%3==2)) continue;
            B.box(X+.016f*(N%5),.679f*I+.019f*(N%7-3),.006f,
                  .626f,.654f,.082f+.007f*(N%5),N%3==0 ? Ash : Fieldstone,
                  (N%7-3)*1.1f,N%3-1.f,(N%5-2)*.71f);
        }
    }
    for (int Side : {-1,1})
    {
        const float S=float(Side);
        const float X=43.935f+.387f*S, Y=8.986f*S;
        const int Courses=Side<0 ? 10 : 6;
        const float Top=.68f+.39f*Courses;
        B.box(X,Y,.31f,2.331f,2.057f,.62f,Slate);
        B.box(X,Y,.622f,2.512f,2.157f,.185f,Ash);
        B.box(X,Y,.68f+.194f*Courses,1.768f,1.56f,.388f*Courses,Slate);
        for (int I=0; I<Courses; ++I)
        {
            const float Z=.884f+.39f*I;
            const float SplitAt=I%2==0 ? .225f : -.231f;
            for (int J : {-1,1})
            {
                const float D=J*.441f+SplitAt*.5f;
                B.box(X-.917f,Y+D,Z,.219f,.861f-J*SplitAt,.361f,
                      (J+I)%3==0 ? Ash : Fieldstone);
                B.box(X+D,Y-.811f*S,Z,.861f-J*SplitAt,.213f,.365f,
                      (I+J+Side)%4==0 ? Ash : Fieldstone);
            }
        }
        B.box(X+.062f,Y,Top+.067f,2.123f,1.857f,.193f,Fieldstone,2*S);
        B.box(X+.071f,Y+.423f*S,Top+.243f,1.554f,.933f,.269f,Ash,9*S,0,5*S);
        B.box(X-.345f,Y+.596f*S,Top+.417f,.851f,.658f,.188f,Moss,11*S);
        B.box(X-1.059f,Y,1.832f,.096f,.907f,.93f,Char);
        B.box(X-1.12f,Y,1.832f,.071f,.761f,.771f,Zinc);
        B.box(X-1.162f,Y,1.832f,.041f,.423f,.424f,Canvas,0,0,45);
        B.box(X-1.188f,Y,1.832f,.026f,.216f,.216f,Zinc,0,0,45);
        for (int I=0; I<4; ++I)
        {
            B.box(X+.173f,I*.738f*S+Y+1.437f*S,.241f,.951f,.803f,.482f,Slate);
            B.box(X+.134f,I*.738f*S+Y+1.437f*S,.807f-.088f*I,
                  .896f,.753f,.784f-.185f*I,Fieldstone,6*S);
        }
        for (int I=0; I<12; ++I)
        {
            const float Dx=.736f*(I%5)-1.552f;
            const float Dy=(.404f*(I%6)+.261f*(I/6))*S;
            B.box(X-1.586f+Dx,Y+Dy,.131f,.605f,.395f,.297f,
                  I%3==0 ? Slate : Fieldstone,I*53.f,7.f*(I%3),13.f*S);
        }
        // Low curbs mark the old wheel ruts between the center and side roads.
        for (int I=0; I<9; ++I)
        {
            if ((I+Side)%4==0) continue;
            B.box(41.513f+I*1.014f,(2.53f+.087f*(I%3))*S,.108f,
                  .964f,.558f,.248f,I%3==1 ? Slate : Fieldstone,I%3*7.f,1,4*S);
        }
        for (int I=0; I<3; ++I)
        {
            const float P=X-1.04f, Q=Y+S*(.44f+.177f*I);
            for (int J=0; J<4+I; ++J)
                B.ball(P-.027f*J,Q+.076f*std::sin(float(J)),Top-.153f*J,
                       .134f,.301f,.305f,Moss,0,0,25*S);
        }
    }
    // Old direction board, cut off halfway up. No lit portal or skyline beam.
    B.box(42.836f,10.347f,1.931f,.169f,.192f,3.942f,Beam,0,0,-5);
    B.box(42.733f,10.036f,3.412f,.118f,2.197f,.493f,Fir,0,0,7);
    B.box(42.634f,10.068f,3.423f,.081f,1.32f,.069f,Canvas,0,0,7);
    B.box(42.622f,9.532f,3.604f,.076f,.37f,.068f,Canvas,0,0,-34);
    B.box(42.622f,9.521f,3.352f,.076f,.37f,.068f,Canvas,0,0,47);
}

// Grounded brass compass. The amber seed is visible from either face of
// the bronze frame. Place the brush's origin at the pickup's ground point.
inline void relic(Brush& B)
{
    using namespace Salvage;
    B.tube(0,0,.014f,.168f,.168f,.028f,Iron);
    B.tube(0,0,.032f,.142f,.142f,.012f,Brass);
    B.tube(0,0,.047f,.09f,.09f,.022f,Petrol);
    hoop(B,0,0,.157f,.104f,.016f,Brass,16);
    const auto First=B.pieces.size();
    hoop(B,0,0,.157f,.083f,.009f,Petrol,14);
    place(B,First,0,0,68);
    for (int Side : {-1,1})
    {
        B.tube(0,0,.157f+.064f*Side,.011f,.011f,.083f,Brass);
        B.ball(0,.104f*Side,.157f,.029f,.032f,.03f,Iron);
        B.ball(0,0,.157f+.102f*Side,.033f,.033f,.029f,Brass);
    }
    B.box(0,0,.157f,.049f,.067f,.067f,Wick,0,0,45,true);
    for (int Side : {-1,1})
        B.box(.026f*Side,0,.157f,.009f,.036f,.036f,Glow,0,0,45,true);
    B.tube(0,0,.278f,.014f,.014f,.026f,Iron);
    B.ball(0,0,.291f,.031f,.031f,.031f,Brass);
}

// Keep the stones and pickup in separate groups. The flat cap ends at 56 cm
// so the cairn stays in the landscape when the compass has been collected.
inline void pedestal(Brush& B)
{
    using namespace Salvage;
    B.ball(0,0,.058f,.679f,.594f,.216f,Slate,21);
    B.ball(-.047f,.016f,.171f,.557f,.488f,.215f,Fieldstone,-14,3,-5);
    B.ball(.018f,-.017f,.26f,.572f,.466f,.152f,Ash,11,-2,4);
    B.ball(-.012f,.015f,.361f,.448f,.402f,.187f,Slate,-28,0,4);
    B.ball(.005f,-.013f,.451f,.397f,.469f,.146f,Fieldstone,17,4);
    B.tube(0,0,.517f,.346f,.346f,.086f,Ash);
    B.tube(0,0,.518f,.356f,.356f,.017f,Brass);
    for (int I=0; I<4; ++I)
    {
        const auto First=B.pieces.size();
        B.box(.204f,0,.366f,.026f,.111f,.111f,Petrol,0,0,45);
        B.box(.221f,0,.366f,.013f,.077f,.077f,Brass,0,0,45);
        B.box(.23f,0,.366f,.009f,.043f,.043f,Slate,0,0,45);
        place(B,First,0,0,90.f*I);
    }
    for (int I=0; I<7; ++I)
    {
        const float A=I*2.39996f;
        B.ball(.246f*std::cos(A),.243f*std::sin(A),.122f,
               .122f,.118f,.073f,Moss,A/Radians,19);
    }
}

namespace Salvage
{
    inline void bundle(Brush& B,float X,float Y,float Z,float Yaw,float Scale=1.f)
    {
        const auto First=B.pieces.size();
        B.ball(0,0,.201f,.417f,.526f,.409f,Beam);
        B.box(.052f,0,.227f,.288f,.424f,.224f,Olive);
        B.box(.164f,0,.228f,.114f,.4f,.155f,Fir,0,-9);
        B.tube(-.018f,0,.426f,.212f,.212f,.628f,Canvas,0,0,90);
        for (int Side : {-1,1})
        {
            B.tube(-.018f,.155f*Side,.426f,.229f,.229f,.046f,Beam,0,0,90);
            B.tube(-.018f,.317f*Side,.426f,.129f,.129f,.015f,Greywood,0,0,90);
            B.tube(-.018f,.326f*Side,.426f,.081f,.081f,.012f,Canvas,0,0,90);
            B.box(.214f,.127f*Side,.25f,.047f,.045f,.258f,Beam,0,12);
            B.box(.237f,.127f*Side,.207f,.024f,.075f,.062f,Brass);
            B.box(.253f,.127f*Side,.207f,.011f,.046f,.033f,Char);
        }
        place(B,First,X,Y,Yaw,Scale);
        for (auto I=First; I<B.pieces.size(); ++I) B.pieces[I].z+=Z;
    }

    inline void cookfire(Brush& B,float X,float Y)
    {
        // The camp-facing edge of the hearth is a straight course of narrow
        // stones. Keep the pot, sparks and sound on the same tripod centre.
        B.tube(X,Y-.05f,.035f,.568f,.45f,.066f,Char);
        for (int I=0; I<11; ++I)
        {
            const float A=I*360.f/11, U=std::cos(A*Radians), V=std::sin(A*Radians);
            const unsigned Stone=I%2==0 ? Slate : Fieldstone;
            if(V>.5f)
                B.ball(X+.309f*U,Y+.193f,.063f,.158f,.079f,.146f+.016f*(I%3),Stone);
            else
                B.ball(X+.309f*U,Y+.309f*V,.063f,.124f,.197f,.132f+.016f*(I%3),Stone,A,9*float(I%3));
            const float D=(V>.5f ? .041f : .058f)*(1+I%3);
            B.ball(X+D*U,Y+D*V,.078f,.117f,.084f,.07f,I%3==0 ? Wick : 0xdd531c,A,0,0,true);
        }
        for (int I=0; I<3; ++I)
        {
            const float A=(120.f*I+53.f)*Radians;
            strut(B,X+.393f*std::cos(A),Y+.393f*std::sin(A),.033f,
                  X-.046f*std::cos(A),Y-.046f*std::sin(A),.992f,.034f,Iron);
            B.box(X,Y,.109f+.029f*I,.419f,.074f,.067f,Char,I*48.f-41.f);
        }
        B.tube(X,Y,.895f,.088f,.088f,.082f,Fir);
        B.tube(X,Y,.768f,.018f,.018f,.224f,Iron);
        // A smaller travel pot clears the seated fisher's knee. The bail
        // still runs from the hook to both lugs under the rolled rim.
        for (int Side : {-1,1})
        {
            strut(B,X,Y,.678f,X,Y+.146f*Side,.474f,.022f,Zinc);
            B.tube(X,Y+.147f*Side,.453f,.051f,.051f,.036f,Brass,0,0,90);
        }
        B.ball(X,Y,.346f,.311f,.311f,.239f,Iron);
        B.tube(X,Y,.409f,.306f,.306f,.155f,Iron);
        B.tube(X,Y,.494f,.336f,.336f,.039f,Tin);
        B.tube(X,Y,.514f,.296f,.296f,.016f,Char);
        B.tube(X,Y,.524f,.259f,.259f,.009f,Ochre);
        B.tube(X-.111f,Y,.597f,.029f,.029f,.299f,Split,0,42);
    }

    inline void netStool(Brush& B)
    {
        // A cut-down packing stool. Ada's seated trousers rest at 36 cm.
        // Salvaged boat paint, square pegs and thread wound on the stretcher.
        constexpr float X=.284f,Y=.215f;
        for(int I=-1;I<=1;++I)
            B.box(X+I*.107f,Y,.339f,.104f,.426f,.042f,I==0 ? Greywood : Fir);
        for(float S:{-1.f,1.f})
        {
            for(float T:{-1.f,1.f})
                B.box(X+.11f*S,Y+.17f*T,.16f,.042f,.055f,.32f,Beam);
            B.box(X+.11f*S,Y,.274f,.049f,.396f,.076f,Petrol);
            B.box(X,Y+.17f*S,.133f,.243f,.033f,.045f,Oak);
            B.tube(X+.136f,Y+.17f*S,.274f,.021f,.021f,.014f,Brass,0,90);
        }
        B.tube(X+.11f,Y,.147f,.032f,.032f,.353f,Oak,0,0,90);
        for(int I=0;I<5;++I)
            B.tube(X+.11f,Y+.014f*(I-2),.147f,.053f,.053f,.013f,I==2 ? Rust : Canvas,0,0,90);
    }
}

// Roadside lean-to. Place its local +X opening toward the road. Guy lines,
// supplies and coals all fit in the same 1.35 m radius as the shelter.
inline void camp(Brush& B)
{
    using namespace Salvage;
    for (int Side : {-1,1})
    {
        const float Y=Side*.824f;
        strut(B,-.035f,Y,0,-.164f,Y,1.368f,.057f,Oak);
        strut(B,-.934f,Y,.036f,-.164f,Y,1.314f,.047f,Beam);
        strut(B,-.151f,Y,1.306f,.318f,Side*1.115f,.091f,.011f,Sap);
        B.box(.327f,Side*1.116f,.087f,.057f,.052f,.191f,Beam,0,0,Side*16.f);
        B.tube(-.148f,Y,1.256f,.095f,.095f,.066f,Canvas,0,6);
    }
    B.tube(-.156f,0,1.307f,.083f,.083f,1.929f,Beam,0,0,90);
    // The oilcloth is made from six sewn flour sacks. The repaired corner
    // stands out against the darker canvas of the windbreak.
    for (int I=0; I<6; ++I)
    {
        const float Y=(I-2.5f)*.296f;
        const unsigned Cloth=I==1 ? Canvas : Olive;
        B.box(-.529f,Y,.745f,1.387f,.301f,.042f,Cloth,0,56.7f);
        // Two panels roll back to clear Ada's cap when she looks up.
        if(I==3 || I==4)
        {
            B.box(-.0674f,Y,1.2743f,.244f,.301f,.04f,Cloth,0,-26);
            B.tube(.028f,Y,1.205f,.059f,.059f,.3f,Cloth,0,0,90);
            B.tube(.028f,Y,1.205f,.064f,.064f,.032f,I==4 ? Rust : Canvas,0,0,90);
        }
        else
        {
            B.box(.009f,Y,1.237f,.414f,.301f,.04f,Cloth,0,-26);
            B.box(.194f,Y,1.116f,.029f,.301f,.088f+.034f*(I%3),Cloth);
        }
        B.box(-.537f,Y+.146f,.765f,1.367f,.015f,.03f,Greywood,0,56.7f);
        const float Height=.189f+.169f*I;
        B.box(-.836f+I*.123f,-.816f,Height*.5f,.127f,.039f,Height,Petrol);
    }
    B.box(-.609f,.336f,.712f,.352f,.411f,.032f,Canvas,0,56.7f);
    B.box(-.409f,0,.062f,.592f,1.492f,.089f,Beam);
    B.box(-.404f,.074f,.128f,.569f,1.292f,.077f,Petrol);
    B.box(-.402f,.283f,.176f,.574f,.804f,.04f,Rust);
    B.box(-.404f,.005f,.196f,.58f,.093f,.027f,Canvas);
    B.tube(-.407f,-.566f,.207f,.226f,.226f,.554f,Canvas,0,90);
    B.tube(-.407f,-.565f,.207f,.233f,.233f,.049f,Beam,0,90);
    netStool(B);
    bundle(B,.37f,.8f,.014f,-8,.78f);
    B.tube(.73f,.69f,.112f,.159f,.159f,.218f,Tin);
    B.tube(.73f,.69f,.223f,.173f,.173f,.023f,Iron);
    B.tube(.73f,.69f,.238f,.128f,.128f,.008f,Char);
    B.tube(.071f,.556f,.378f,.037f,.037f,.794f,Beam,0,14);
    B.box(.137f,.555f,.135f,.053f,.164f,.245f,Zinc,0,11);
    cookfire(B,.694f,-.271f);
}

// A half-metre placement disc is enough for any of the four verge vignettes.
inline void decor(Brush& B,int Variant)
{
    using namespace Salvage;
    switch (static_cast<unsigned>(Variant)%4u)
    {
        case 0:
        {
            // A scavenged ration crate with two remaining tins.
            B.box(0,0,.028f,.594f,.578f,.052f,Beam);
            for (int Side : {-1,1})
            {
                for (int I=0; I<3; ++I)
                {
                    const float Length=Side<0 && I==2 ? .277f : .531f;
                    B.box(.264f*Side,0,.097f+.103f*I,.038f,Length,.089f,board(I+5));
                    B.box(0,.276f*Side,.097f+.103f*I,.579f,.037f,.091f,board(I+2));
                }
                for (int End : {-1,1})
                    B.box(.222f*Side,.224f*End,.21f,.051f,.051f,.361f,Oak);
                B.tube(.114f*Side,.067f,.232f,.204f,.204f,.36f,Side<0 ? Rust : Zinc);
                B.tube(.114f*Side,.067f,.414f,.214f,.214f,.023f,Tin);
            }
            B.box(.021f,-.142f,.384f,.688f,.128f,.038f,Greywood,17,4);
            break;
        }
        case 1:
        {
            // Axle, snapped spokes and the surviving arc of the wheel rim.
            B.tube(0,0,.115f,.179f,.179f,.23f,Beam);
            B.tube(0,0,.239f,.114f,.114f,.039f,Tin);
            for (int I=0; I<12; ++I)
            {
                const float A=I*22.5f;
                const float U=std::cos(A*Radians), V=std::sin(A*Radians);
                B.box(.392f*U,.392f*V,.069f,.073f,.159f,.097f,Fir,A);
                B.box(.432f*U,.432f*V,.069f,.021f,.174f,.058f,Iron,A);
                if (I%2==0) B.box(.207f*U,.207f*V,.081f,.378f,.047f,.045f,Oak,A);
            }
            B.box(.071f,-.143f,.091f,.24f,.047f,.04f,Split,-62);
            B.box(.167f,-.289f,.033f,.337f,.074f,.058f,Greywood,16);
            break;
        }
        case 2:
        {
            bundle(B,-.111f,0,.009f,20,.81f);
            B.ball(.202f,-.1f,.093f,.184f,.257f,.161f,Petrol);
            B.tube(.201f,.028f,.089f,.072f,.072f,.097f,Brass,0,0,90);
            B.tube(.211f,.208f,.071f,.128f,.128f,.136f,Tin);
            B.tube(.211f,.208f,.137f,.106f,.106f,.015f,Char);
            break;
        }
        default:
        {
            // Rusted water filter, split coupling and a spill of scrap.
            B.tube(.021f,.031f,.187f,.358f,.358f,.609f,Rust,11,90);
            for (int I : {-1,1})
                B.tube(.263f*I+.021f,.051f*I+.031f,.187f,.385f,.385f,.034f,Iron,11,90);
            B.tube(.324f,.089f,.189f,.265f,.265f,.021f,Zinc,11,90);
            B.tube(.351f,.092f,.186f,.147f,.147f,.059f,Char,11,90);
            B.box(-.04f,-.238f,.039f,.571f,.168f,.066f,Beam,-9);
            B.box(.029f,-.264f,.103f,.381f,.126f,.065f,Tin,5,-6);
            B.tube(-.177f,.291f,.089f,.115f,.115f,.231f,Zinc,7,90);
            break;
        }
    }
}

// A hand pump bolted into a reclaimed stone well. Spout and pail face +X.
// All pieces fit within 1.1 m of the origin. Highest point is the handle.
inline void well(Brush& B)
{
    using namespace Salvage;
    B.tube(0,0,.288f,1.143f,1.143f,.575f,Slate);
    B.tube(0,0,.587f,1.029f,1.029f,.039f,0x264555);
    for (int Course=0; Course<4; ++Course)
    {
        const bool Cap=Course==3;
        const int Count=Cap ? 12 : 14;
        for (int I=0; I<Count; ++I)
        {
            const float A=(I+.5f*(Course%2))*360.f/Count;
            const float U=std::cos(A*Radians), V=std::sin(A*Radians);
            const float R=.619f+.009f*((I*3+Course)%4);
            const unsigned Tone=(I+2*Course)%5==0 ? Slate : (Cap || I%3==0 ? Ash : Fieldstone);
            B.box(R*U,R*V,.104f+Course*.211f,Cap ? .328f : .268f,
                  Cap ? .353f : .304f,Cap ? .2f : .205f,Tone,A);
            if (Course<2 && I%4==0)
                B.ball(.757f*U,.757f*V,.201f+Course*.185f,.099f,.226f,.123f,Moss,A);
        }
    }
    for (int I=0; I<4; ++I)
        B.box(-.495f+I*.151f,0,.881f,.145f,1.591f,.102f,board(8+I));
    for (int S : {-1,1})
    {
        B.box(-.278f,S*.631f,.947f,.608f,.081f,.033f,Iron);
        for (int End : {-1,1})
            B.tube(-.276f+.201f*End,S*.631f,.971f,.042f,.042f,.022f,Tin);
    }
    // Old green enamel, bolted flanges, brass packing gland and iron yoke.
    const float X=-.254f, Y=-.164f;
    B.tube(X,Y,.976f,.373f,.373f,.09f,Iron);
    B.cone(X,Y,1.164f,.323f,.323f,.349f,Petrol);
    B.tube(X,Y,1.29f,.215f,.215f,.532f,Petrol);
    for (int I=0; I<6; ++I)
    {
        const float A=I*60.f*Radians;
        B.tube(X+.153f*std::cos(A),Y+.153f*std::sin(A),1.031f,.031f,.031f,.027f,Tin);
    }
    B.tube(X,Y,1.185f,.242f,.242f,.06f,Brass);
    B.tube(X,Y,1.517f,.264f,.264f,.094f,Iron);
    B.tube(X,Y,1.566f,.171f,.171f,.039f,Brass);
    B.tube(X,Y,1.628f,.063f,.063f,.138f,Tin);
    B.tube(X,Y,1.691f,.108f,.108f,.159f,Iron,0,90);
    B.tube(X+.086f,Y,1.691f,.067f,.067f,.019f,Brass,0,90);
    strut(B,X,Y,1.698f,X,.352f,1.766f,.066f,Iron);
    strut(B,X,.347f,1.766f,X,.716f,1.436f,.068f,Iron);
    strut(B,X,.686f,1.465f,X,.936f,1.351f,.084f,Oak);
    strut(B,X,-.082f,1.428f,X,.173f,1.717f,.05f,Zinc);
    B.tube(X,.169f,1.731f,.134f,.134f,.127f,Iron,0,90);
    B.tube(X+.071f,.169f,1.731f,.071f,.071f,.037f,Brass,0,90);
    B.tube(.112f,Y,1.379f,.123f,.123f,.706f,Petrol,0,90);
    B.tube(-.047f,Y,1.379f,.151f,.151f,.055f,Brass,0,90);
    B.ball(.454f,Y,1.373f,.146f,.138f,.147f,Petrol);
    B.tube(.456f,Y,1.307f,.13f,.13f,.157f,Petrol);
    B.tube(.456f,Y,1.227f,.151f,.151f,.042f,Brass);
    B.tube(.456f,Y,1.204f,.105f,.105f,.009f,Char);
    B.box(.464f,-.092f,.863f,.452f,1.368f,.061f,Greywood);
    B.tube(.466f,Y,1.008f,.324f,.324f,.236f,Zinc);
    B.tube(.466f,Y,1.128f,.349f,.349f,.036f,Tin);
    B.tube(.466f,Y,1.142f,.294f,.294f,.015f,Iron);
    B.tube(.466f,Y,1.152f,.272f,.272f,.009f,0x315968);
    for (int S : {-1,1})
    {
        B.tube(.462f,Y+.167f*S,1.061f,.044f,.044f,.052f,Brass,0,0,90);
        strut(B,.464f,Y+.177f*S,1.061f,.653f,Y+.147f*S,.978f,.012f,Iron);
    }
    B.tube(.653f,Y,.978f,.024f,.024f,.307f,Beam,0,0,90);
    // A little moss and a battered drinking cup at the base.
    B.ball(.691f,.355f,.059f,.277f,.281f,.127f,Moss);
    B.tube(.853f,.163f,.103f,.182f,.182f,.207f,Tin,0,6);
    B.tube(.842f,.163f,.209f,.157f,.157f,.016f,Char,0,6);
}

inline constexpr float Crossings[]={-18.8f,-12.25f,-5.85f};
inline constexpr double wire(double Y){return 3.72+Y*Y*.00485;}

inline void westStreet(Brush& B)
{
    using namespace Salvage;
    MarketArt::walks(B);
    // The old flood market was rebuilt on a plank causeway. Keep each
    // support beyond the rail, leaving the aisles and crossroads open.
    cistern(B,-23.2f,15.7f);
    for(int Plank=0;Plank<52;++Plank)
    {
        const float X=-19.84f+Plank*.292f;
        B.box(X,0,.014f,.282f,3.4f+.08f*(Plank%4),.043f,board(Plank+5),.31f*(Plank%5-2));
        for(float Side : {-1.f,1.f})
        {
            B.box(X,Side*1.43f,.039f,.026f,.031f,.008f,Iron);
            if(Plank%4==0)
                B.box(X,Side*1.87f,.022f,1.134f,.213f,.112f,Plank%3==0?Fieldstone:Slate);
        }
    }
    for(float Side : {-1.f,1.f})
    {
        B.box(-13.f,Side*6.45f,.003f,3.4f,9.17f,.016f,0x927454);
        for(int I=0;I<31;++I)
            B.box(-13.f+.08f*(I%4),Side*(2.1f+.278f*I),.021f,2.46f,.23f,.04f,board(I+3),I%5-2.f);
        for(float X : Crossings)
        {
            B.box(X,Side*11.68f,2.46f,.19f,.21f,4.92f,Beam);
            B.box(X,Side*11.19f,4.34f,.145f,1.7f,.125f,Oak);
            lamp(B,X,Side*10.59f,3.9f);
            strut(B,X,Side*11.65f,3.33f,X,Side*10.92f,4.36f,.09f,Fir);
            B.box(X,Side*10.88f,3.09f,.13f,1.83f,.12f,Beam);
            strut(B,X,Side*11.65f,2.37f,X,Side*10.78f,3.09f,.12f,Iron);
        }
        // Paired belt-driven fans ventilate the smokehouse and forge.
        for(float X : {-16.1f,-7.55f})
        {
            B.box(X,Side*12.18f,2.34f,.26f,.27f,4.68f,Beam);
            B.box(X,Side*12.18f,3.89f,1.7f,.24f,.21f,Oak);
            B.tube(X,Side*11.94f,3.98f,.181f,.181f,.95f,Iron,0,0,90);
            B.tube(X,Side*11.912f,3.98f,.357f,.357f,.146f,Brass,0,0,90);
            B.tube(X,Side*12.365f,3.98f,.357f,.357f,.124f,Rust,0,0,90);
            for(float D:{-1.f,1.f})
            {
                strut(B,X,Side*12.18f,2.52f,X+D*.74f,Side*12.18f,3.89f,.125f,Oak);
                B.box(X+D*.726f,Side*12.18f,3.89f,.092f,.283f,.248f,Iron);
                B.tube(X+D*.726f,Side*12.027f,3.89f,.085f,.085f,.044f,Brass,0,0,90);
                // Belt loop round the upper pulley and the low takeoff wheel.
                strut(B,X+D*.162f,Side*12.369f,3.98f,X+D*.234f,Side*12.369f,1.72f,.044f,Char);
            }
            B.tube(X,Side*12.353f,1.72f,.489f,.489f,.144f,Iron,0,0,90);
            B.tube(X,Side*12.444f,1.72f,.215f,.215f,.135f,Brass,0,0,90);
            for(float Z:{.23f,1.17f,2.56f,3.58f,4.56f})
                B.box(X,Side*12.18f,Z,.284f,.295f,.088f,Iron);
            B.box(X,Side*12.18f,.25f,.41f,.46f,.52f,Fieldstone);
        }
    }
    for(float X : Crossings)
    for(int N=0;N<26;++N)
    {
        const float Y=-11.7f+N*.9f;
        strut(B,X,Y,float(wire(Y)),X,Y+.9f,float(wire(Y+.9f)),.023f,Iron);
    }
}

inline void landscape(Brush& B,unsigned Seed=0)
{
    const bool West=Wild::westStreet(Seed);
    if(West) B.pieces.reserve(B.pieces.size()+15200);
    Woodcut::Scatter Scatter;
    Woodcut::terrain(B,Scatter,Seed);
    buildings(B,West);
    boundary(B,West);
    if(West) westStreet(B);
    road(B);
}

// Shared village wardrobe. Head and torso pieces use absolute rest positions
// in metres. The limb pieces below use the joint origin of each segment.
// Separate the moving features at construction, never by guessing swatches.
namespace Wardrobe
{
    enum Cut { Courier, Cooper, Linesman, Fisher, Ranger };
    struct Look
    {
        Cut Shape;
        unsigned Skin, Shade, Hair, Streak, Wool, Seam, Scarf, Iris;
    };
    constexpr unsigned Charcoal=0x30232a, Umber=0x422d2c, Salt=0xaba4a0, Hazel=0x92532f;
    constexpr unsigned Pine=0x1b5761, Brick=0xb94732, Gold=0xe2a250, Honey=0xf3ce91;
    constexpr unsigned Ink=0x172637, Teal=0x278789, Sage=0x72744f, Hide=0x58372e;
    constexpr unsigned Graphite=0x263245, Gunmetal=0x586474, Flax=0xb9a57e, Red=0xab3629;
    constexpr unsigned Russet=0x864632, Linen=0xffebce, Sand=0xc78648, Bronze=0xb56a39;
    constexpr Look Staff[]={
        {Courier, 0xda9369,0xb96c4d,Umber,Salt, Brick,Russet,Gold,Pine},
        {Cooper,  0xbe7753,0x964834,Hide,Hazel, Pine,Ink,Gold,Hazel},
        {Linesman,0x995b40,0x714237,Charcoal,Hide, Sage,Hide,Brick,Umber},
        {Fisher,  0xda9369,0xb96c4d,Gunmetal,Salt, Bronze,Hide,Ink,Teal},
        {Ranger,  0xbe7753,0x964834,Charcoal,Umber, Ink,Pine,Teal,Hazel}
    };
    constexpr int Variants=int(sizeof(Staff)/sizeof(Staff[0]))-1;
    inline constexpr const Look& outfit(bool Militia,int Index)
    {
        return Staff[Militia ? 1+int(unsigned(Index)%Variants) : 0];
    }

    inline void ledger(Brush& B)
    {
        // Two page blocks bound with twine. One folded report has been
        // pressed flat under the strap, with the ferry seal still intact.
        B.box(.331f,0,1.157f,.235f,.358f,.025f,Pine);
        B.tube(.331f,0,1.172f,.034f,.038f,.241f,Hide,0,90);
        for (float S : {-1.f,1.f})
        {
            B.box(.331f,.087f*S,1.177f,.219f,.152f,.024f,Honey,0,0,2*S);
            B.box(.331f,.087f*S,1.19f,.222f,.155f,.006f,Linen,0,0,2*S);
            for (int I=0;I<7;++I)
                B.box(.263f+.024f*I,.085f*S,1.194f,.0036f,.111f-.016f*(I%3),.003f,
                    I==6 ? Red : Gunmetal,0,0,2*S);
            B.box(.332f,.153f*S,1.144f,.228f,.016f,.013f,Bronze);
        }
        B.box(.325f,-.051f,1.141f,.156f,.129f,.01f,Flax,9);
        B.box(.312f,-.062f,1.133f,.039f,.037f,.009f,Red,41);
        B.box(.258f,0,1.14f,.029f,.35f,.018f,Hide);
        B.box(.237f,.039f,1.191f,.143f,.018f,.006f,Red,3,-7);
        B.box(.176f,.034f,1.179f,.058f,.018f,.007f,Red,4,-41);
        for (int I=0;I<3;++I)
            B.tube(.272f+.061f*I,0,1.172f,.043f,.044f,.012f,Bronze,0,90);
    }
}
}
