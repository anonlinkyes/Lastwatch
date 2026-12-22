#pragma once

#include "SurvivorArt.h"
#include "LandscapeRegions.h"

// Use the same local frame as the building. The road faces the +X end
// of the ridge, so each extension has a silhouette from that direction.
// Keep the red and green signs unobstructed in the middle of the gable.
namespace Watch::TownRoofs
{
    using namespace SurvivorArt::Salvage;

    inline void line(Brush& B,float X,float Y,float Z,float A,float V,float H,float Gauge,float Drop)
    {
        // A sag between two actual fastenings. Put knots and weights on
        // the centre joint, rather than at the height of the endpoints.
        const float U=.5f*(X+A), D=.5f*(Y+V), K=.5f*(Z+H)-Drop;
        strut(B,X,Y,Z,U,D,K,Gauge,Char);
        strut(B,U,D,K,A,V,H,Gauge,Char);
    }

    inline void pennant(Brush& B,float X,float Y,float Z)
    {
        // A split pennant, its end worked loose from the hem.
        B.box(X,Y+.239f,Z,.051f,.502f,.318f,Rust,6,0,7);
        B.box(X+.016f,Y+.106f,Z+.016f,.058f,.076f,.321f,Canvas,6,0,7);
        B.box(X-.023f,Y+.619f,Z-.021f,.049f,.312f,.205f,Rust,-9,0,-15);
        B.box(X-.041f,Y+.552f,Z-.179f,.039f,.235f,.098f,Rust,-14,0,15);
        B.box(X-.024f,Y+.793f,Z+.042f,.038f,.156f,.125f,Rust,13,0,-19);
    }

    inline void stove(Brush& B,float X,float Y,float Base,float Side)
    {
        // Turn an existing rain cap into an elbow where a second-hand
        // pipe takes the smoke up past the lee of the new roof.
        B.tube(X,Y,Base,.428f,.428f,.573f,Iron);
        B.box(X,Y+.23f*Side,Base+.147f,.36f,.671f,.356f,Zinc,0,0,-13*Side);
        B.tube(X,Y+.514f*Side,Base+.632f,.358f,.358f,.831f,Zinc);
        for(int I=0;I<3;++I)
            B.tube(X,Y+.514f*Side,Base+.363f+.308f*I,.387f,.387f,.067f,I==1 ? Rust : Iron);
        B.tube(X,Y+.514f*Side,Base+1.081f,.265f,.265f,.122f,Char);
        B.cone(X,Y+.514f*Side,Base+1.212f,.626f,.634f,.225f,Zinc,0,7,5*Side);
        strut(B,X,Y+.514f*Side,Base+.7f,X+.819f,Y-.08f*Side,Base-1.727f,.048f,Iron);
    }

    inline void grain(Brush& B,float Ridge,Regions::Biome Province)
    {
        stove(B,-.911f,-1.334f,Ridge+.85f,-1);
        // The old attic hatch and a block and tackle over the outside
        // wall. A suspended bag and a patched flour sack shield the line.
        for(float X : {.632f,1.927f})
        {
            B.box(X,-1.596f,Ridge+.121f,.168f,.179f,2.404f,Beam,2,0,-2);
            strut(B,X,-.231f,Ridge-.096f,X,-1.58f,Ridge+.986f,.124f,Fir);
            strut(B,X,-1.606f,Ridge+.651f,X,-2.51f,Ridge-.746f,.119f,Beam);
        }
        const float High=Ridge+1.192f;
        B.box(1.743f,-1.596f,High,2.725f,.181f,.231f,Oak,0,3);
        B.box(3.014f,-1.596f,High+.169f,.248f,.228f,.089f,Iron);
        strut(B,1.937f,-1.619f,Ridge+.351f,2.891f,-1.614f,High+.026f,.136f,Fir);
        for(int I=0;I<3;++I) B.box(2.818f+.065f*I,-1.596f,High+.078f,.044f,.211f,.269f,Sap,0,3);
        B.tube(3.007f,-1.597f,High-.162f,.354f,.346f,.218f,Char,0,0,90);
        B.tube(3.007f,-1.597f,High-.162f,.206f,.198f,.261f,Split,0,0,90);
        // The valley granary has a projecting sign. Haul the sack above
        // its top rail, keeping the top of the rope fixed in the pulley.
        const float Lift=Province==Regions::Autumn ? .93f : 0.f;
        const float Load=Ridge-1.096f+Lift;
        B.box(3.012f,-1.597f,Ridge+.154f+.5f*Lift,.043f,.047f,1.742f-Lift,Sap);
        line(B,2.833f,-1.596f,High-.18f,2.809f,-2.383f,2.356f,.032f,.182f);
        B.ball(3.015f,-1.598f,Load,.516f,.607f,.755f,Canvas,0,2,7);
        B.ball(3.031f,-1.552f,Load+.362f,.248f,.285f,.239f,Sap);
        B.tube(3.015f,-1.577f,Load+.293f,.256f,.261f,.081f,Beam);
        B.tube(3.014f,-1.596f,Load-.067f,.532f,.613f,.109f,Rust,0,4,7);
        // Fold the awning away from the hoist. Stitches cross the
        // ragged edge where two different sacks meet at the eave.
        for(int I=0;I<5;++I)
        {
            const float X=.41f+.422f*I;
            B.box(X,-2.072f,High-.351f,.438f,2.04f,.078f,I==3 ? Olive:Canvas,0,0,-35);
            B.box(X,-2.889f,High-1.1f,.431f,.071f,.403f+.08f*(I%3),I==3 ? Olive:Canvas,0,0,-8);
        }
        if(Province==Regions::Boreal)
            B.box(1.124f,-2.204f,High-.353f,1.884f,1.504f,.148f,0xd1dce4,0,0,-35);
        B.box(1.229f,-2.886f,High-.91f,2.364f,.142f,.153f,Beam);
        B.box(2.265f,-2.092f,High-.438f,.15f,2.156f,.113f,Oak,0,0,-35);
        B.box(.213f,-2.092f,High-.439f,.15f,2.156f,.113f,Oak,0,0,-35);
        for(float X : {.288f,2.203f})
        {
            B.box(X,-2.678f,3.171f,.147f,.129f,2.284f,Fir);
            line(B,X,-2.873f,High-.874f,X,-2.618f,1.677f,.039f,.118f);
        }
        B.box(2.119f,1.896f,1.452f,.126f,.194f,2.039f,Greywood,0,0,-9);
        B.box(2.268f,1.984f,2.563f,.153f,.181f,1.449f,Fir,0,0,32);
        B.box(2.355f,2.052f,2.604f,.081f,.864f,.201f,Split,0,0,-18);
        B.box(2.347f,2.12f,2.349f,.092f,.566f,.163f,Beam,0,0,-8);
        B.box(2.418f,2.053f,2.559f,.048f,.165f,.327f,Iron,0,0,-17);
    }

    inline void post(Brush& B,float Ridge,Regions::Biome Province)
    {
        // A courier sleeps above the outgoing mail. The lookout is
        // cantilevered off one slope and held by the chimney guy wire.
        const float Deck=Ridge+.048f;
        for(float X : {.273f,1.998f})
        {
            B.box(X,1.174f,Deck-.125f,.169f,2.398f,.181f,Beam);
            B.box(X,2.078f,Deck-.706f,.144f,.162f,1.535f,Fir,0,0,-3);
            strut(B,X,.929f,Deck-.038f,X,2.093f,Deck-1.184f,.136f,Oak);
            B.box(X,1.24f,Deck+1.294f,.143f,2.684f,.149f,Beam,0,0,9);
            for(float Y : {.218f,2.116f})
            {
                const float H=Y>1 ? 1.234f:1.579f;
                B.box(X,Y,Deck+H*.47f,.113f,.128f,H,Fir,0,0,Y>1 ? -2.f:3.f);
                B.box(X,Y,Deck+H*.146f,.144f,.163f,.086f,Iron);
            }
        }
        for(int I=0;I<8;++I)
            B.box(1.143f,.198f+.267f*I,Deck+.018f,2.052f+.083f*(I%3),.263f,.09f,I%3 ? Greywood:Oak);
        B.box(.231f,1.139f,Deck+.713f,.092f,2.092f,1.329f,Char);
        B.box(1.116f,2.157f,Deck+.528f,1.793f,.083f,1.013f,Petrol);
        B.box(1.114f,2.213f,Deck+.593f,1.816f,.064f,.127f,Beam,0,-15);
        B.box(1.169f,.208f,Deck+.431f,1.889f,.073f,.835f,Beam);
        // Lapped tin above a sagging oilskin, with one square of the
        // old mailbag stitched over a hole and torn ends at the windward lip.
        for(int I=0;I<6;++I)
        {
            const float Y=.055f+.461f*I;
            const float H=Deck+1.57f-Y*.159f;
            const unsigned Color=I<2 ? Rust : I==3 ? Olive : Petrol;
            B.box(1.138f,Y,H,2.467f,.492f,.08f,Color,0,0,9);
            const float Drop=I==2 ? .338f : I==5 ? .532f : .096f+.068f*(I%2);
            B.box(2.348f,Y,H-.45f*Drop,.08f,.46f,Drop,Color,0,8,8);
            B.box(1.069f,Y-.217f,H+.04f,2.576f,.045f,.036f,Beam,0,0,9);
        }
        if(Province==Regions::Boreal)
            B.box(.992f,1.277f,Deck+1.472f,2.114f,2.379f,.144f,0xd1dce4,0,0,9);
        B.box(2.407f,2.331f,Deck+.964f,.04f,.314f,.196f,Canvas,0,9,-16);
        B.box(2.031f,1.211f,Deck+.514f,.102f,2.154f,.115f,Greywood,0,0,2);
        for(int I=0;I<5;++I)
            B.box(2.11f,.441f+.341f*I,Deck+.267f,.083f,.313f,.435f+.08f*(I%3),
                  I==1?Fir:Beam,0,0,-4+3.f*I);
        B.box(2.144f,.613f,Deck+.351f,.054f,.762f,.126f,Oak,0,0,-17);
        B.ball(1.501f,1.797f,Deck+.456f,.612f,.47f,.74f,Sap);
        B.tube(1.615f,1.809f,Deck+.805f,.256f,.232f,.174f,Beam);
        B.box(1.426f,.651f,Deck+.261f,.732f,.589f,.424f,Canvas);
        B.tube(1.653f,.736f,Deck+.548f,.306f,.319f,.723f,Olive,0,0,90);
        B.tube(2.027f,2.095f,Deck+1.109f,.098f,.098f,2.313f,Fir);
        B.ball(2.027f,2.095f,Deck+2.312f,.139f,.149f,.156f,Brass);
        pennant(B,2.027f,2.111f,Deck+2.074f);
        line(B,2.014f,2.086f,Deck+1.754f,-.906f,1.331f,Deck+.65f,.034f,.186f);
        // Front ladder and hooked rain sheet. Neither crosses the little
        // envelope on the wall or the path into the ground-floor door.
        for(float Y : {1.541f,2.049f})
        {
            const float Mid=.5f*Deck+.097f;
            strut(B,3.314f,Y,.051f,2.755f,Y,Mid,.085f,Fir);
            strut(B,2.755f,Y,Mid,2.196f,Y,Deck+.143f,.085f,Greywood);
            B.box(2.755f,Y,Mid,.13f,.134f,.251f,Iron,0,14);
        }
        for(int I=0;I<12;++I)
            B.box(3.267f-.086f*I,1.789f,.252f+.342f*I,.079f,.671f,.076f,I%3 ? Greywood:Split,0,0,3-I%5);
        B.box(2.156f,-1.875f,2.6f,.101f,.732f,.637f,Petrol,0,0,11);
        B.box(2.212f,-1.917f,2.89f,.083f,1.066f,.12f,Beam,0,0,10);
        B.box(2.217f,-2.04f,2.494f,.053f,.241f,.409f,Olive,0,0,-7);
        line(B,2.363f,-2.718f,2.485f,2.849f,-2.076f,.931f,.041f,.143f);
    }

    inline void kiln(Brush& B,float Ridge)
    {
        // A cracked oil drum around a charcoal kiln flue. The split rim
        // and the second, much narrower stovepipe form a crooked pair.
        const float X=1.281f,Y=-1.098f;
        B.tube(X,Y,Ridge-.124f,1.174f,1.085f,1.783f,Char);
        for(int I=0;I<10;++I)
        {
            const float A=I*36.f+9;
            const float H=I==3 ? .93f : 1.365f+.11f*(I%3);
            B.box(X+.593f*std::cos(A*Radians),Y+.562f*std::sin(A*Radians),Ridge-.582f+H*.5f,
                  .059f,.397f,H,I==2 || I==4 ? Zinc:Rust,A,2-I%4);
        }
        for(int I=0;I<3;++I)
            B.tube(X,Y,Ridge-.414f+.508f*I,1.324f,1.264f,.084f,Iron);
        B.cone(X,Y,Ridge+.945f,1.511f,1.434f,.458f,Zinc,0,4,2);
        B.tube(X-.036f,Y,Ridge+1.292f,.41f,.41f,.476f,Iron,0,7);
        B.tube(X-.069f,Y,Ridge+1.523f,.476f,.476f,.124f,Rust,0,7);
        B.tube(X-.084f,Y,Ridge+1.592f,.361f,.361f,.021f,Char,0,7);
        line(B,X,Y+.5f,Ridge+.644f,.322f,1.82f,Ridge-1.146f,.037f,.116f);
        line(B,X,Y-.5f,Ridge+.638f,2.236f,-2.818f,2.741f,.041f,.177f);
        // Scorched boards feather out from a sheet of metal nailed
        // over a gap between the door and the roof truss.
        for(int I=0;I<5;++I)
            B.box(2.146f,-1.311f-.216f*I,2.976f-.106f*I,.116f,.237f,
                  .877f+.14f*(I%3),I==2 ? Greywood:Char,0,2,I-2.f);
        B.box(2.226f,-1.749f,2.749f,.07f,1.11f,.421f,Rust,0,0,-23);
        B.box(2.281f,-1.823f,2.819f,.062f,1.499f,.099f,Greywood,0,0,31);
        B.box(2.265f,-1.859f,2.661f,.073f,1.382f,.091f,Fir,0,0,-26);
        for(float V : {-1.382f,-2.121f}) B.tube(2.334f,V,2.814f,.089f,.091f,.076f,Iron,0,90);
    }

    inline void relay(Brush& B,float Ridge)
    {
        // A copper tuning loop lashed beside the old receiving aerial.
        const float Height=Ridge+.298f,Y=-1.611f;
        hoop(B,1.484f,Y,Height,.917f,.073f,Beam,12);
        hoop(B,1.502f,Y,Height,.833f,.049f,Brass,12);
        B.box(1.484f,Y,Height,.09f,1.926f,.116f,Fir,0,0,19);
        B.box(1.512f,Y,Height,.096f,1.926f,.116f,Fir,0,0,-71);
        B.box(1.572f,Y,Height,.331f,.29f,.32f,Iron,0,0,19);
        B.tube(1.756f,Y,Height,.217f,.217f,.138f,Rust,0,90);
        strut(B,1.441f,-1.602f,Height,.584f,-2.08f,2.711f,.119f,Greywood);
        strut(B,1.418f,-1.623f,Height,2.241f,-2.53f,2.89f,.094f,Beam);
        line(B,1.589f,Y,Ridge+.914f,1.817f,.334f,Ridge+1.512f,.036f,.237f);
        line(B,1.687f,Y,Height,2.421f,-2.869f,2.355f,.063f,.149f);
        line(B,2.421f,-2.869f,2.355f,2.279f,-2.249f,.983f,.063f,.124f);
        for(float Z : {1.95f,2.268f})
            B.box(2.208f,-2.304f,Z,.138f,.474f,.147f,Iron);
        B.box(2.279f,-2.302f,1.633f,.173f,.387f,.653f,Zinc,0,0,-4);
        for(int I=0;I<3;++I)
            B.box(2.375f,-2.303f,1.694f-.144f*I,.045f,.243f,.066f,Char,0,-26,-4);
    }

    inline void laundry(Brush& B,float Ridge)
    {
        // Pegging the line to the ridge across the narrow yard catches
        // more light than a line under the eaves. Leave the centre clear
        // so the spool and needle can still be seen from the gates.
        const float Z=Ridge+.653f,X=2.508f;
        B.box(2.222f,.146f,Ridge+.243f,.099f,.107f,1.202f,Beam);
        B.box(2.339f,.141f,Z,.412f,.103f,.107f,Fir);
        B.box(2.342f,2.578f,3.531f,.126f,.117f,2.589f,Fir,0,0,6);
        B.box(2.418f,2.697f,Z-.131f,.399f,.133f,.127f,Beam);
        strut(B,2.211f,1.956f,2.598f,2.353f,2.627f,3.591f,.095f,Oak);
        line(B,X,.152f,Z,X,2.711f,Z-.131f,.036f,.227f);
        line(B,X,2.711f,Z-.131f,.859f,2.726f,2.681f,.036f,.128f);
        auto LineHeight=[&](float Y)
        {
            const float T=(Y-.152f)/2.559f;
            return Z-.131f*T-.227f*(1.f-std::abs(2*T-1.f));
        };
        for(float Y : {.418f,.619f,.962f,1.493f,1.899f,2.463f})
            B.box(X+.063f,Y,LineHeight(Y),.06f,.048f,.163f,Split,0,8,8-Y*6);
        for(float Y : {.418f,.619f})
        {
            B.box(X,Y,LineHeight(Y)-.223f,.092f,.129f,.462f,Petrol,0,-8,-4);
            B.box(X+.028f,Y+.021f,LineHeight(Y)-.064f,.113f,.132f,.089f,Canvas,0,-8,-4);
            B.box(X-.027f,Y+.056f,LineHeight(Y)-.421f,.094f,.212f,.107f,Petrol,0,-8,-21);
        }
        // A patched shirt with the left sleeve inside out and a torn
        // striped blanket. Wind lifts the bottom away from the shingles.
        const float Shirt=LineHeight(1.228f);
        B.box(X+.03f,1.213f,Shirt-.333f,.097f,.512f,.744f,Canvas,0,-9,6);
        B.box(X+.062f,.932f,Shirt-.201f,.108f,.201f,.464f,Canvas,0,-7,23);
        B.box(X+.075f,1.552f,Shirt-.145f,.099f,.212f,.414f,Sap,0,-21,-34);
        B.box(X+.116f,1.345f,Shirt-.558f,.026f,.195f,.193f,Rust,0,-9,-4);
        B.box(X+.104f,1.204f,Shirt-.036f,.052f,.197f,.108f,Fir,0,0,6);
        for(int I=0;I<4;++I)
        {
            const float Y=1.903f+.178f*I,H=.825f+.108f*(I%3);
            B.box(X+.028f*(I%2),Y,LineHeight(Y)-H*.5f,.085f,.196f,H,I==2?Canvas:Rust,0,-7,-6);
        }
        B.box(X+.135f,2.141f,LineHeight(2.141f)-.714f,.036f,.694f,.097f,Sap,0,-7,-9);
        for(int I=0;I<3;++I)
            B.box(2.176f,-1.977f,1.387f+.352f*I,.118f,1.03f-.11f*I,.31f,
                I==1 ? Fir : Greywood,0,0,-9+I*6);
        B.box(2.261f,-2.211f,1.746f,.073f,.138f,1.258f,Beam,0,0,12);
    }

    inline void net(Brush& B,float Ridge)
    {
        // Retired spar propped on the gable to dry and mend sections
        // of a net. The corks also appear on the coat of the ferry man.
        const float Z=Ridge+1.184f;
        strut(B,2.185f,1.938f,2.457f,1.486f,1.592f,Z,.149f,Oak);
        strut(B,1.536f,1.606f,Z-.294f,.218f,2.071f,2.716f,.094f,Fir);
        line(B,1.518f,1.592f,Z-.017f,2.26f,-2.669f,2.619f,.034f,.211f);
        B.box(2.21f,1.788f,Z-.58f,1.696f,.115f,.122f,Beam,11,4);
        line(B,1.535f,1.637f,Z,2.846f,1.912f,Z-.566f,.044f,.029f);
        line(B,2.856f,1.912f,Z-.569f,2.846f,2.991f,Z-1.052f,.047f,.068f);
        strut(B,2.848f,2.976f,Z-1.083f,1.196f,2.504f,2.353f,.098f,Fir);
        // Sloping top edge and stepped strands leave air between the
        // knots. The lead weights pull the lower edge nearly straight.
        for(int I=0;I<7;++I)
        {
            const float Y=1.61f+.213f*I, Drop=.117f*I;
            const float H=Z-.493f-Drop;
            const float End=2.442f+.051f*(I%3);
            strut(B,2.835f,Y,H,2.806f,Y+.074f,End,.026f,Olive);
            B.ball(2.85f,Y,H,.137f,.143f,.153f,I%3 ? Rust : Sap);
            B.ball(2.808f,Y+.062f,End,.092f,.095f,.119f,Iron);
        }
        for(int I=0;I<5;++I)
        {
            const float T=I*.235f;
            strut(B,2.836f,1.61f+.075f*T,Z-.503f-T*(Z-2.948f),
                  2.81f,2.892f+.07f*T,Z-1.205f-T*(Z-3.673f),.029f,Olive);
        }
        strut(B,2.801f,1.644f,Z-.526f,2.842f,2.952f,2.441f,.039f,Sap);
        strut(B,2.837f,2.874f,Z-1.179f,2.819f,1.671f,2.514f,.034f,Olive);
        B.box(2.144f,-1.911f,2.512f,.087f,.938f,.491f,Greywood,0,0,-9);
        B.box(2.202f,-1.955f,2.56f,.144f,.933f,.103f,Oak,0,0,-27);
    }

    inline void stormCloth(Brush& B,float Ridge,float Slope,float Side,int House,Regions::Biome Province)
    {
        // One damaged corner per house. The strips turn the corner over
        // the end of the old roof sheets, then hang down over the gable.
        const float Roll=Side*std::atan(Slope)/Radians;
        const float Run=std::sqrt(1.f+Slope*Slope);
        const float Skin=Province==Regions::Boreal ? .367f : .273f;
        const unsigned Tones[]={Olive,Petrol,Rust,Canvas,Petrol,Greywood};
        const unsigned Cover=Tones[House-1];
        const unsigned Patch=Province==Regions::Desert ? Olive : House%2 ? Canvas : Rust;
        const float Start=1.417f+.144f*(House%3);
        const float End=3.005f+.087f*(House%2);
        const float Mid=(Start+End)*.5f;
        const float Depth=1.462f+.22f*(House%3);
        B.box(2.458f-Depth*.5f,Side*Mid,Ridge+Skin-Mid*Slope,Depth,(End-Start)*Run,
              .076f,Cover,0,0,Roll);
        const float H=Ridge+Skin;
        for(int I=0;I<5;++I)
        {
            const float Distance=Start+(End-Start)*(.1f+.2f*I);
            const float Drop=.356f+.135f*((House*3+I*2)%4);
            B.box(2.456f+.021f*(I%2),Side*Distance,H-Distance*Slope-.455f*Drop,
                  .063f,(End-Start)*.222f,Drop,I==3 ? Patch:Cover,0,7.f-(I%3)*9,Side*4);
        }
        B.box(2.181f,Side*Mid,H+.092f-Mid*Slope,.136f,(End-Start+.14f)*Run,.072f,Beam,0,0,Roll);
        B.box(2.51f,Side*(Mid-.086f),H-.166f-Mid*Slope,.068f,.741f,.135f,Greywood,0,0,Roll-9);
        B.box(2.546f,Side*(Mid+.091f),H-.282f-Mid*Slope,.067f,.357f,.221f,Patch,0,0,Roll+7);
        line(B,2.433f,Side*End,H-End*Slope,2.079f,Side*2.521f,1.181f,.031f,.114f);
        B.box(2.107f,Side*2.515f,1.186f,.16f,.171f,.111f,Iron);
        strut(B,2.131f,Side*2.46f,.81f,2.112f,Side*1.91f,1.727f,.102f,Fir);
    }

    inline void cookhouse(Brush& B)
    {
        stove(B,-.848f,-1.594f,4.313f,-1);
        // A barrel patch above the cooking fire. Old metal protects
        // the fabric roof. Its flanges are pinned down with stones.
        for(int I=0;I<4;++I)
        {
            const float Y=-2.479f+.414f*I;
            B.box(-1.272f,Y,2.974f,2.09f,.429f,.059f,I==2 ? Rust : Zinc,0,25);
            B.box(-1.267f,Y+.193f,3.036f,2.088f,.063f,.057f,Iron,0,25);
            B.ball(-1.943f,Y,2.746f,.396f,.264f,.171f,Fieldstone,7*I,24);
        }
        for(float X : {1.01f,2.012f})
            strut(B,X,2.721f,3.69f-.435f*X,X,3.339f,2.187f,.077f,Fir);
        // A hinged drip rail at the outer end, with three blackened
        // pot lids hung up beside Jo's work surface.
        B.box(1.904f,2.844f,2.219f,.146f,1.762f,.122f,Oak,0,0,3);
        for(int I=0;I<3;++I)
        {
            const float Y=2.443f+.487f*I;
            const float H=1.804f-.141f*(I%2);
            B.box(1.986f,Y,2.013f,.047f,.062f,.539f,Iron);
            B.tube(2.026f,Y,H,.482f,.482f,.102f,Iron,0,79);
            B.tube(2.09f,Y,H,.397f,.397f,.068f,I==1 ? Rust:Zinc,0,79);
            B.ball(2.151f,Y,H,.118f,.133f,.134f,Char);
        }
    }

    inline void sawmill(Brush& B)
    {
        // Bram stores the longest straight boards off the damp ground,
        // on two cradles lashed across the ridge. The torn end of his
        // red cover points down to the board where he takes orders.
        // Keep the front foot of each cradle outside Bram's work bay.
        // Its lower end extends below the lip of the canvas roof.
        constexpr float Supports[]={-1.799f,1.621f};
        for(float Y : Supports)
        {
            const float X=Y>0 ? .976f : 1.042f;
            B.box(X,Y,3.902f,2.29f,.182f,.174f,Beam);
            for(float Side : {-1.f,1.f})
            {
                const float U=X+.828f*Side;
                const float Low=3.478f-.478f*U;
                B.box(U,Y,(4.648f+Low)*.5f,.148f,.141f,4.648f-Low,Fir,0,-Side*6);
                B.box(U+.029f*Side,Y,4.381f,.202f,.206f,.142f,Sap);
                strut(B,U,Y,Low+.067f,X,Y,3.91f,.124f,Oak);
            }
        }
        for(int I=0;I<8;++I)
        {
            const float H=4.04f+.118f*(I/4);
            B.box(.497f+.349f*(I%4),.134f*(I%3)-.237f,H,
                  .337f,5.851f-.242f*((I*3)%4),.106f,I%3?Greywood:Split,I%3-1.f);
        }
        for(float Y : Supports) B.box(.996f,Y,4.294f,1.755f,.098f,.069f,Iron);
        B.box(1.008f,-1.963f,4.337f,1.819f,1.527f,.05f,Rust,0,0,-7);
        B.box(1.882f,-1.989f,3.917f,.069f,1.466f,.84f,Rust,0,-2,-6);
        B.box(1.919f,-1.641f,3.974f,.065f,.668f,.435f,Canvas,0,-2,4);
        B.box(1.967f,-1.639f,3.972f,.041f,.543f,.105f,Rust,0,0,-3);
        for(int I=0;I<4;++I)
        {
            const float Y=-2.51f+.316f*I;
            B.box(1.911f,Y,3.466f,.061f,.282f,.272f+.154f*(I%3),Rust,0,-4+3*I,9);
        }
        line(B,1.889f,-2.649f,3.803f,1.909f,-2.48f,2.168f,.037f,.176f);
        line(B,1.842f,-1.272f,3.632f,1.916f,-2.42f,2.361f,.044f,.074f);
    }
}
