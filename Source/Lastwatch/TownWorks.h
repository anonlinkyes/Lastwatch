#pragma once
#include "SurvivorArt.h"
#include "LandscapeRegions.h"
#include "TownRoofs.h"

// Dress the actual Mercy lots after the ground and roof climate pass. These
// additions are visual only. They never occupy the yard or the road lanes.
namespace Watch::TownWorks
{
    constexpr float TankX=19.248f, TankY=-21.181f, HeadHeight=9.62f;
    constexpr float Bearing=119.f, Shaft=.74f, Crank=.18f;

    namespace Detail
    {
        using namespace SurvivorArt::Salvage;

        enum Trade { Grain, Mail, Fuel, Wireless, Tailor, Landing, Kitchen, Carpenter };
        struct Lot
        {
            Trade Sign;
            float X,Y,Yaw,Scale;
        };
        // Local +X faces out. Keep the ordering of the first six gables in
        // step with the original roof seeds, which determine their pitches.
        constexpr Lot Lots[]={
            {Grain,-10.802f,-5.046f,9,1},
            {Mail,-11.273f,4.716f,-5,1.07f},
            {Fuel,12.046f,-16.443f,94,1},
            {Wireless,22.337f,-16.627f,99,1.056f},
            {Tailor,2.628f,16.425f,-83,.993f},
            {Landing,22.86f,16.614f,-100,1.074f},
            {Kitchen,2.88f,-15.37f,90,1},
            {Carpenter,12.063f,15.829f,-96,1}
        };

        inline void entrance(Brush& B)
        {
            // The old blazes are on the town-facing side. The road needs a
            // second set large enough to read from the ruined toll booths.
            for (float Y : {-9.f,-3.f,3.f,9.f})
            {
                const float S=Y<0 ? -1.f : 1.f;
                const float Z=std::abs(Y)<4 ? 2.09f : 1.79f;
                B.box(31.984f,Y,Z,.065f,.47f,.755f,Rust,0,0,3*S);
                for (float T : {-1.f,1.f})
                {
                    B.box(32.024f,Y+.007f*S*T,Z+.117f*T,.026f,.372f,.116f,Canvas,0,0,3*S);
                    B.tube(32.026f,Y,Z+.296f*T,.049f,.049f,.032f,Iron,0,90);
                }
                // Split collars of old oil pipe keep the post together.
                B.box(31.844f,Y,Z-.487f,.265f,.266f,.057f,Zinc);
                B.box(31.844f,Y,Z+.508f,.271f,.27f,.078f,Iron);
                if (std::abs(Y)>4) continue;
                B.box(31.843f,Y,3.92f,.352f,.354f,.153f,Oak);
                B.box(31.844f,Y,4.022f,.397f,.405f,.067f,Zinc);
            }
        }

        // A painted board made from two old planks. Broad light marks can
        // still be read across the yard when the lamps have gone out.
        inline void boardSign(Brush& B,Trade T,float X,float Y,float Z)
        {
            const auto First=B.pieces.size();
            const unsigned Paint=(T==Kitchen || T==Fuel || T==Mail || T==Tailor) ? Rust : Petrol;
            B.box(0,0,0,.101f,1.52f,.759f,Char);
            for (float S : {-1.f,1.f})
            {
                B.box(.049f,.013f*S,.169f*S,.045f,1.455f,.327f,Paint);
                B.box(.08f,.658f*S,0,.041f,.056f,.734f,Oak);
            }
            auto Mark=[&](float U,float V,float W,float H,float Tilt=0.f,unsigned Tint=Canvas)
            {
                B.box(.084f,U,V,.036f,W,H,Tint,0,0,Tilt);
            };
            if (T==Kitchen)
            {
                Mark(0,-.062f,.866f,.089f);
                Mark(0,-.157f,.612f,.146f);
                Mark(0,-.241f,.388f,.057f);
                for (float U : {-.212f,0.f,.212f}) Mark(U,.145f,.076f,.201f,-17);
            }
            else if (T==Carpenter)
            {
                Mark(-.014f,-.044f,.102f,.571f,-40);
                Mark(.159f,.148f,.494f,.144f,40);
                Mark(.323f,.013f,.103f,.226f,40);
                Mark(-.223f,-.21f,.127f,.136f,-40,Sap);
            }
            else if (T==Wireless)
            {
                Mark(0,-.053f,.084f,.412f);
                B.ball(.096f,0,.13f,.051f,.211f,.199f,Canvas);
                for (float S : {-1.f,1.f})
                {
                    Mark(.239f*S,.117f,.064f,.227f);
                    Mark(.395f*S,.111f,.073f,.398f);
                    Mark(.088f*S,-.115f,.059f,.303f,-26*S);
                }
            }
            else if (T==Grain)
            {
                Mark(0,-.068f,.054f,.471f);
                for (float S : {-1.f,1.f})
                    for (int I=0;I<3;++I)
                        Mark(.112f*S,-.096f+.149f*I,.207f,.082f,-32*S);
            }
            else if (T==Tailor)
            {
                Mark(-.104f,0,.297f,.337f);
                for (float S : {-1.f,1.f}) Mark(-.102f,.215f*S,.492f,.096f);
                Mark(.297f,.009f,.059f,.583f,-26);
                Mark(.4f,.211f,.101f,.113f,-26);
            }
            else if (T==Mail)
            {
                Mark(0,0,.827f,.468f);
                for (float S : {-1.f,1.f})
                    B.box(.105f,S*.192f,.08f,.023f,.475f,.054f,Paint,0,0,-34*S);
                B.ball(.129f,0,-.045f,.04f,.127f,.138f,Brass);
            }
            else if (T==Landing)
            {
                B.ball(.081f,.091f,.012f,.067f,.686f,.346f,Canvas);
                Mark(-.323f,.014f,.234f,.226f,45);
                B.ball(.112f,.277f,.052f,.036f,.063f,.066f,Char);
                Mark(.036f,-.243f,.734f,.053f);
            }
            else
            {
                // Three round cut ends crossed by a hatchet.
                for (float U : {-.309f,-.104f})
                    B.ball(.083f,U,-.136f,.058f,.184f,.184f,Canvas);
                B.ball(.083f,-.206f,.027f,.058f,.184f,.184f,Canvas);
                Mark(.197f,-.015f,.067f,.526f,-34);
                Mark(.312f,.136f,.293f,.181f,29);
            }
            for (auto I=First;I<B.pieces.size();++I)
            {
                auto& P=B.pieces[I];
                P.x+=X;
                P.y+=Y;
                P.z+=Z;
            }
        }

        inline void roofFix(Brush& B,int Number,Regions::Biome Climate)
        {
            const float Slope=.475f+.083f*(Number%4);
            const float Ridge=2.598f+2.5f*Slope;
            const float Side=Number==1 || Number==3 || Number==4 ? 1.f : -1.f;
            const float Angle=Side*std::atan(Slope)/Radians;
            const float Run=std::sqrt(1.f+Slope*Slope);
            const float X=Number%2 ? 1.341f : -.028f;
            // A torn tarpaulin, a recovered sheet and two battens cut to
            // different lengths. Tuck one end beneath the old ridge cap.
            const float Rise=Climate==Regions::Boreal ? .309f : .215f;
            const unsigned Tarp=Climate==Regions::Desert ? Canvas : Number%2 ? Olive : Petrol;
            const float D=Number%2 ? 1.296f : .958f;
            const float Top=Ridge+Rise-Slope*D;
            B.box(X,D*Side,Top,1.459f,1.562f*Run,.056f,Tarp,0,0,Angle);
            B.box(X-.354f,(D+.204f)*Side,Top+.045f-.204f*Slope,.657f,1.181f*Run,.051f,
                Number==3 ? Zinc : Rust,0,0,Angle);
            for (float K : {-1.f,1.f})
            {
                const float V=D+.581f*K;
                B.box(X+.044f*K,V*Side,Ridge+Rise+.091f-V*Slope,
                    1.767f+.153f*K,.119f,.09f,K<0 ? Fir : Greywood,0,0,Angle);
            }
        }

        inline void extensions(Brush& B,Trade T,Regions::Biome Climate)
        {
            if(T==Kitchen) { TownRoofs::cookhouse(B); return; }
            if(T==Carpenter) { TownRoofs::sawmill(B); return; }
            // The first six lots keep the original shack seeds, which
            // determine the height and orientation of the steel sheets.
            const int House=int(T)+1;
            const float Slope=.475f+.083f*(House%4);
            const float Ridge=2.598f+2.5f*Slope;
            const float Side=T==Mail || T==Tailor || T==Landing ? -1.f:1.f;
            TownRoofs::stormCloth(B,Ridge,Slope,Side,House,Climate);
            switch(T)
            {
            case Grain: TownRoofs::grain(B,Ridge,Climate); break;
            case Mail: TownRoofs::post(B,Ridge,Climate); break;
            case Fuel: TownRoofs::kiln(B,Ridge); break;
            case Wireless: TownRoofs::relay(B,Ridge); break;
            case Tailor: TownRoofs::laundry(B,Ridge); break;
            case Landing: TownRoofs::net(B,Ridge); break;
            default: break;
            }
        }

        inline void woodStore(Brush& B,Regions::Biome Climate)
        {
            // The new lean-to hangs off the old lintel. One upright is
            // spliced, the other has a stock of spare nails hammered in.
            for (float Y : {.367f,2.328f})
            {
                B.box(3.467f,Y,.957f,.127f,.132f,1.923f,Fir);
                B.box(3.467f,Y,.124f,.252f,.227f,.248f,Fieldstone);
                B.box(2.823f,Y,2.078f,1.552f,.133f,.136f,Beam,0,-14);
                strut(B,3.464f,Y,1.442f,3.04f,Y,1.959f,.088f,Greywood);
            }
            B.box(3.538f,.368f,.918f,.044f,.182f,.63f,Split);
            for (float Z : {.707f,1.119f})
                B.box(3.478f,.368f,Z,.203f,.211f,.061f,Zinc);
            B.box(3.451f,1.351f,1.944f,.127f,2.312f,.139f,Oak);
            for (int I=0;I<5;++I)
            {
                const float Y=.391f+.473f*I;
                B.box(2.918f,Y,2.162f,1.766f,.476f,.071f,
                    I==2 ? Rust : Climate==Regions::Desert ? Canvas : Zinc,0,-14);
                B.box(2.918f,Y-.221f,2.202f,1.766f,.042f,.046f,Tin,0,-14);
            }
            if (Climate==Regions::Boreal) B.box(2.684f,1.341f,2.346f,1.251f,2.363f,.167f,0xd1dce4,0,-14);
            // Cross-laid billets with bark round the split faces. The top
            // course has been started at one end and left unfinished.
            B.box(2.921f,.949f,.098f,.884f,.914f,.184f,Beam);
            for (int Row=0;Row<8;++Row)
                for (int I=0;I<(Row==7 ? 1 : 3);++I)
                {
                    const int Index=I*67+Row*11;
                    const float X=2.97f+.014f*(Index%7);
                    const float Y=.684f+.269f*I-.017f*(Row%3);
                    const float Z=.261f+.156f*Row;
                    const float Turn=float(Index%13)-6.f;
                    B.box(X,Y,Z,.708f,.256f,.159f,Index%4 ? Beam : Greywood,0,0,Turn);
                    B.box(X+.352f,Y,Z+.003f,.031f,.224f,.135f,Index%3 ? Split : Sap,0,0,Turn);
                }
            // An axe caught mid split, with three chips still on the block.
            B.tube(3.058f,1.817f,.381f,.614f,.591f,.765f,Beam);
            B.tube(3.058f,1.817f,.762f,.597f,.579f,.059f,Sap);
            B.tube(3.058f,1.817f,.797f,.429f,.408f,.026f,Split);
            B.box(3.084f,1.804f,.893f,.241f,.235f,.195f,Oak,0,0,-4);
            B.box(3.093f,1.802f,1.013f,.147f,.262f,.173f,Iron,0,0,-13);
            B.box(3.094f,1.804f,.958f,.172f,.305f,.066f,Tin,0,0,-13);
            strut(B,3.087f,1.784f,1.06f,3.514f,2.178f,1.627f,.066f,Split);
            for (int I=0;I<3;++I)
                B.box(3.233f-.063f*I,1.721f-.048f*I,.835f,.125f,.036f,.042f,Sap,38.f*I);
        }

        inline void food(Brush& B)
        {
            // An overhead drying rack and its last few bunches of peppers.
            // Leave space for the original stovepipe, stockpot and lamp.
            B.tube(1.716f,-.556f,2.347f,.062f,.062f,2.679f,Fir,0,0,90);
            for (float Y : {-1.787f,.662f})
                B.tube(1.716f,Y,2.484f,.028f,.028f,.293f,Sap);
            for (int I=0;I<5;++I)
            {
                // Leave a gap for Jo to reach across the pot and to let
                // her see the queue from the back of the counter.
                const float Y=I<3 ? -1.765f+.278f*I : .432f+.266f*(I-3);
                const float Z=2.214f-.079f*(I%3);
                B.tube(1.724f,Y,(Z+2.36f)*.5f,.021f,.021f,2.36f-Z,Sap);
                B.tube(1.724f,Y,Z,.056f,.056f,.039f,Olive);
                for (int J=0;J<3;++J)
                {
                    const float S=float(J-1),X=1.747f+.045f*(J%2);
                    const float H=Z-.133f-.038f*(J%2);
                    // The upper tips turn in to the tied stem. Each
                    // stem extends inside its pepper, including the low one.
                    strut(B,1.724f,Y,Z,X-.015f,Y+.027f*S,H+.083f,.015f,Olive);
                    B.ball(X,Y+.062f*S,H,.082f,.092f,.227f,
                        J==1 ? Ochre : Rust,0,8,-19.f*S);
                    B.ball(X-.012f,Y+.034f*S,H+.093f,.066f,.063f,.039f,Moss,0,8,-19.f*S);
                }
            }
            for (int I=0;I<4;++I)
            {
                const float Z=1.194f+I*.059f;
                B.tube(1.832f,-.284f,Z,.321f,.321f,.115f,KettleBlue);
                B.tube(1.832f,-.284f,Z+.052f,.347f,.347f,.026f,KettleRim);
            }
            B.tube(1.832f,-.284f,1.44f,.299f,.299f,.018f,Char);
        }

        inline void workshop(Brush& B)
        {
            // The frame hammer lives by the gate workshop. Its sound also
            // comes from this bench during the day.
            // Keep the centre of the bench clear for Bram's drawknife.
            for (int I=0;I<3;++I)
                B.box(1.945f,1.604f,1.172f+.083f*I,.447f,.702f,.079f,I==1 ? Greywood : Split,3.f*I);
            B.box(1.984f,1.533f,1.418f,.098f,.563f,.078f,Oak,16);
            B.box(1.921f,1.722f,1.443f,.297f,.111f,.122f,Iron,16);
            B.box(2.049f,1.756f,1.443f,.069f,.147f,.164f,Tin,16);
            B.box(1.916f,-.852f,1.315f,.315f,.314f,.37f,Petrol);
            B.box(1.916f,-.852f,1.495f,.369f,.369f,.066f,Fir);
            for (int I=0;I<4;++I)
            {
                const float Y=-.952f+.059f*I;
                B.box(1.886f,Y,1.66f,.059f,.053f,.365f+.074f*(I%3),I%2 ? Tin : Zinc,0,6.f*I-9);
            }
            B.box(2.291f,1.142f,.72f,.109f,.864f,.205f,Beam);
            for (int I=0;I<5;++I)
            {
                const float Y=.819f+.164f*I;
                B.box(2.374f,Y,.605f,.078f,.073f,.379f,Split,0,-7);
                B.box(2.349f,Y,.808f,.072f,.141f,.178f,I%2 ? Iron : Zinc,0,-7);
            }
        }

        inline void stock(Brush& B,Trade T,Regions::Biome Climate)
        {
            if (T==Fuel) { woodStore(B,Climate); return; }
            if (T==Kitchen) { food(B); return; }
            if (T==Carpenter) { workshop(B); return; }
            if (T==Grain)
            {
                // The sacks bulge below the sewn mouths. Strips from the
                // same curtain as the kitchen mark those ready for issue.
                for (int I=0;I<3;++I)
                {
                    const float X=I==2 ? 3.357f : 2.849f;
                    const float Y=I==2 ? 1.466f : 1.173f+.697f*I;
                    const float D=I==2 ? .65f : .85f+.212f*I;
                    B.ball(X,Y,D*.452f,.639f,.664f,D,Canvas);
                    B.tube(X,Y,D*.424f,.644f,.672f,.092f,Olive,0,0,7);
                    B.tube(X,Y,D*.892f,.226f,.25f,.091f,Fir);
                    B.ball(X,Y,D*.981f,.349f,.41f,.173f,Sap);
                }
            }
            else if (T==Mail)
            {
                // The outgoing slot closes with a hasp. One note tied up
                // in Mira's red thread is still tucked under the flap.
                B.box(2.632f,.921f,1.391f,.556f,.767f,.634f,Rust);
                B.box(2.627f,.921f,1.729f,.635f,.839f,.083f,Zinc,0,-4);
                B.box(2.928f,.921f,1.516f,.046f,.578f,.117f,Char);
                B.box(2.962f,.921f,1.537f,.074f,.618f,.06f,Greywood,0,-9);
                B.box(2.962f,.893f,1.399f,.034f,.347f,.211f,Sap,0,3,-9);
                B.box(2.987f,.891f,1.393f,.021f,.033f,.214f,Rust,0,3,-9);
                B.box(2.985f,.899f,1.413f,.025f,.348f,.025f,Rust,0,3,-9);
                B.box(2.934f,1.211f,1.272f,.054f,.091f,.208f,Iron);
                B.tube(2.985f,1.211f,1.279f,.087f,.087f,.064f,Brass,0,90);
            }
            else if (T==Wireless)
            {
                // Backup batteries and a copper induction coil beside
                // the existing aerial. A loop of wire descends to the set.
                B.box(2.624f,.879f,1.321f,.537f,.696f,.462f,Iron);
                B.box(2.913f,.877f,1.314f,.057f,.614f,.343f,Greywood);
                B.box(2.949f,.738f,1.332f,.041f,.264f,.245f,Char);
                for (int I=0;I<4;++I)
                    B.box(2.974f,.738f,1.247f+.056f*I,.033f,.236f,.026f,Tin);
                for (float Z : {1.242f,1.393f}) B.tube(2.959f,1.037f,Z,.121f,.12f,.116f,Brass,0,90);
                B.tube(2.635f,.954f,1.74f,.227f,.227f,.375f,Char);
                for (int I=0;I<5;++I) B.tube(2.635f,.954f,1.613f+.064f*I,.294f,.294f,.046f,Brass);
                strut(B,2.635f,.954f,1.903f,2.408f,.5f,2.236f,.036f,Iron);
                strut(B,2.408f,.5f,2.236f,2.097f,.409f,2.512f,.036f,Iron);
            }
            else if (T==Tailor)
            {
                B.box(2.851f,1.159f,.824f,.733f,1.117f,.116f,Greywood);
                for (float S : {-1.f,1.f})
                {
                    B.box(2.851f,1.159f+.462f*S,.407f,.545f,.135f,.811f,Fir);
                    B.tube(2.891f,1.159f+.251f*S,1.151f,.334f,.334f,.531f,S<0 ? Rust : Petrol);
                    for (int I=0;I<2;++I)
                        B.tube(2.891f,1.159f+.251f*S,.902f+.548f*I,.409f,.409f,.059f,Sap);
                }
                B.box(3.19f,1.429f,.641f,.066f,.416f,.509f,Olive,0,4,-4);
                B.box(3.236f,1.429f,.473f,.03f,.416f,.055f,Canvas,0,4,-4);
            }
            else
            {
                // A row of split fish pinned above the crates catches the
                // offshore breeze. On the mainland these come from the river.
                for (float Y : {.309f,2.337f})
                    B.tube(3.121f,Y,1.092f,.091f,.091f,2.186f,Fir);
                B.tube(3.121f,1.328f,2.081f,.11f,.11f,2.273f,Beam,0,0,90);
                for (int I=0;I<5;++I)
                {
                    const float Y=.63f+.339f*I;
                    const float Height=.478f+.076f*(I%3);
                    B.box(3.163f,Y,2.05f,.036f,.069f,.209f,Split);
                    B.box(3.151f,Y,1.893f,.059f,.149f,.154f,Petrol,0,0,45);
                    B.ball(3.147f,Y,1.838f-.5f*Height,.119f,.237f,Height,Tin,0,0,6);
                    B.ball(3.196f,Y,1.853f-.53f*Height,.047f,.139f,.791f*Height,Canvas,0,0,6);
                }
            }
        }

        // Salvaged wind pump on the Mercy water tower. Local +X points
        // through the shaft toward the village, with a slotted crank on the
        // back of the rotor. Moving parts are provided by TownMotion.
        inline void tower(Brush& B)
        {
            const auto First=B.pieces.size();
            B.tube(0,0,8.827f,.211f,.211f,1.753f,Zinc);
            B.tube(0,0,8.124f,.372f,.372f,.247f,Iron);
            for (float S : {-1.f,1.f})
            {
                strut(B,0,.741f*S,7.48f,0,0,8.991f,.072f,Iron);
                B.box(0,.696f*S,7.633f,.242f,.199f,.103f,Rust,0,0,20*S);
            }
            B.tube(.081f,0,HeadHeight,.161f,.161f,1.431f,Iron,0,90);
            B.box(0,0,HeadHeight,.384f,.327f,.417f,Petrol);
            B.box(-1.083f,0,HeadHeight,.997f,.077f,.084f,Beam);
            for (int I=0;I<3;++I)
                B.box(-1.378f-.284f*I,0,HeadHeight,.295f,.071f,.426f+.194f*I,I==1?Canvas:Rust);
            B.tube(Shaft-.31f,0,7.964f,.146f,.146f,1.112f,Zinc);
            B.tube(Shaft-.31f,0,8.519f,.224f,.224f,.103f,Rust);
            place(B,First,TankX,TankY,Bearing);
        }
    }

    inline void dress(Brush& B,unsigned Seed)
    {
        Detail::entrance(B);
        Detail::tower(B);
        for (const auto& Site : Detail::Lots)
        {
            const auto First=B.pieces.size();
            if (Site.Sign==Detail::Kitchen || Site.Sign==Detail::Carpenter)
            {
                B.box(2.172f,0,2.515f,.612f,.116f,.107f,SurvivorArt::Salvage::Beam);
                Detail::boardSign(B,Site.Sign,2.483f,0,2.511f);
            }
            else
            {
                Detail::boardSign(B,Site.Sign,2.184f,-.337f,3.015f);
                Detail::roofFix(B,int(Site.Sign)+1,Regions::biome(Seed));
            }
            Detail::extensions(B,Site.Sign,Regions::biome(Seed));
            Detail::stock(B,Site.Sign,Regions::biome(Seed));
            // Mercy moved the grain and post buildings when the west
            // street opened. Their roof repairs and goods travel too.
            if(Wild::westStreet(Seed) && Site.Sign<=Detail::Landing)
            {
                const auto& Actual=Market::Lots[int(Site.Sign)];
                SurvivorArt::Salvage::place(B,First,Actual.X,Actual.Y,Actual.Yaw,Actual.Scale);
            }
            else SurvivorArt::Salvage::place(B,First,Site.X,Site.Y,Site.Yaw,Site.Scale);
        }
    }
}
