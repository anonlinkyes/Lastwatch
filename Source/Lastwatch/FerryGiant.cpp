#include "FerryGiant.h"
#include "FallOfHome.h"
#include "SculptSurface.h"
#include "Math/RotationMatrix.h"

namespace FallOfHome::Giant
{
namespace Carving
{
    namespace Form=Watch::Sculpt;
    using V=FVector;
    using R=FRotator;
    using B=Watch::Brush;
    using Part=Watch::Piece;
    static const V Out(-1,0,0);
    constexpr unsigned Hollow=0x101922, Iron=0x263245, Bright=0xd2a359, Tarnish=0x926c49;
    constexpr unsigned Bone=0xd1b488, Aged=0xa4876f, Sinew=0x87413c, Liver=0x48303c;
    constexpr unsigned Tide=0x234456, Patina=0x346d78, Mist=0x568d92, Foam=0xb1d3ca;
    constexpr unsigned Jade=0x28747f, Current=0x57fff3, White=0xc5ffff;

    static Part fitted(int Kind,V Centre,V Size,unsigned Tint,R Angle=R::ZeroRotator,bool Glow=false)
    {
        return {Kind,float(Centre.X),float(Centre.Y),float(Centre.Z),float(Size.X),float(Size.Y),
            float(Size.Z),Tint,float(Angle.Yaw),float(Angle.Pitch),float(Angle.Roll),Glow};
    }

    static void place(B& Art,int Kind,V Centre,V Size,unsigned Tint,R Angle=R::ZeroRotator,bool Glow=false)
    {
        Art.pieces.push_back(fitted(Kind,Centre,Size,Tint,Angle,Glow));
    }

    static Part fittedSpan(int Kind,V A,V Z,double Depth,double Width,unsigned Tint,
                           V Dorsal=Out,double Excess=.005,bool Glow=false)
    {
        const V Axis=Z-A;
        return fitted(Kind,(A+Z)*.5,V(Depth,Width,Axis.Size()+Excess),Tint,
                      FRotationMatrix::MakeFromZX(Axis,Dorsal).Rotator(),Glow);
    }

    static void span(B& Art,int Kind,V A,V Z,double Depth,double Width,unsigned Tint,
                     V Dorsal=Out,double Excess=.005,bool Glow=false)
    {
        Art.pieces.push_back(fittedSpan(Kind,A,Z,Depth,Width,Tint,Dorsal,Excess,Glow));
    }

    static void disk(B& Art,V At,double Diameter,double Thickness,unsigned Tint)
    {
        place(Art,3,At,V(Diameter,Diameter,Thickness),Tint,R(90,0,0));
    }

    static V radial(double Angle,double Length)
    {
        return V(0,Length*FMath::Sin(Angle),Length*FMath::Cos(Angle));
    }

    static void rim(B& Art,V At,double Radius,double Thick,unsigned Tint,int Sides,bool Glow=false)
    {
        const double Pitch=2.*UE_DOUBLE_PI/Sides;
        for(int I=0;I<Sides;++I)
            span(Art,0,At+radial(I*Pitch,Radius),At+radial((I+1)*Pitch,Radius),
                 Thick,Thick,Tint,Out,Thick*.19,Glow);
    }

    // Dark enamel in an old punched bezel. Only the small centre lights.
    static void seal(B& Art,V At,double D,double Depth)
    {
        place(Art,0,At,V(Depth,D,D),Tarnish,R(0,0,45));
        place(Art,0,At+Out*(Depth*.5),V(Depth*.31,D*.813,D*.813),Hollow,R(0,0,45));
        place(Art,0,At+Out*(Depth*.656),V(Depth*.19,D*.57,D*.57),Patina,R(0,0,45));
        place(Art,0,At+Out*(Depth*.749),V(Depth*.071,D*.367,D*.367),Current,R(0,0,45),true);
    }

    static void instrument(B* Groups)
    {
        B& Face=Groups[Mask];
        // Porthole centred nine centimetres above the mask origin. The
        // moving lens and the two shutters each have their own depth.
        disk(Face,V(-.908,0,.09),1.609,.347,Tide);
        disk(Face,V(-1.031,0,.09),1.507,.201,Tarnish);
        disk(Face,V(-1.096,0,.09),1.354,.151,Patina);
        disk(Face,V(-1.142,0,.09),1.218,.101,Hollow);
        rim(Face,V(-1.148,0,.09),.727,.047,Bright,40);
        rim(Face,V(-1.172,0,.09),.621,.026,Bright,40);
        rim(Face,V(-1.182,0,.09),.594,.025,Tide,40);
        place(Face,2,V(-1.144,0,.09),V(.159,1.144,1.144),Hollow);
        for(int I=0;I<24;++I)
        {
            const double A=I*UE_DOUBLE_PI/12.;
            const V At=V(-1.165,0,.09)+radial(A,.671);
            if(I%3)
            {
                disk(Face,At,.052,.048,Tarnish);
                place(Face,2,At+Out*.021,V(.021,.041,.041),Bright);
            }
            else
            {
                place(Face,0,At,V(.044,.069,.069),Bright,R(0,0,45+I*15));
                place(Face,0,At+Out*.022,V(.013,.042,.042),Tide,R(0,0,45+I*15));
                place(Face,0,At+Out*.03,V(.008,.019,.019),Foam,R(0,0,45+I*15));
            }
        }

        B& Lens=Groups[Iris];
        disk(Lens,V(0,0,0),.85,.097,Patina);
        rim(Lens,V(-.052,0,0),.402,.028,Bright,36);
        rim(Lens,V(-.066,0,0),.363,.053,Current,36,true);
        place(Lens,2,V(-.061,0,0),V(.082,.663,.663),Current,R::ZeroRotator,true);
        // Hand-cut radial fibres trace the lens dome. Gaps and a dark
        // limbus preserve the narrow silhouette of the vertical pupil.
        const auto Dome=[](double Phi,double D)
        {
            const double X=-.062-.041*FMath::Sqrt(1.-FMath::Square(D/.3315));
            return V(X,0,0)+radial(Phi,D);
        };
        for(int I=0;I<60;++I)
        {
            const double A=I*UE_DOUBLE_PI/30.;
            const double Length=.038+.061*FMath::Abs(FMath::Sin(I*5.461));
            const V Start=Dome(A,.319);
            const V End=Dome(A+.016*FMath::Sin(I*17.),.319-Length);
            span(Lens,2,Start,End,.006,I%4 ? .008 : .015,I%3 ? Foam : Jade,Out,.002);
        }
        place(Lens,2,V(-.101,0,0),V(.017,.207,.574),Tide);
        place(Lens,2,V(-.109,0,0),V(.019,.158,.562),Hollow);
        place(Lens,2,V(-.115,.128,.157),V(.016,.087,.095),White,R::ZeroRotator,true);
        place(Lens,2,V(-.111,.18,.077),V(.011,.034,.035),White,R::ZeroRotator,true);
        place(Lens,2,V(-.113,-.05,-.168),V(.009,.011,.048),Mist,R(0,0,6));

        B& Wheel=Groups[Blades];
        for(int I=0;I<32;++I)
        {
            const double A=I*UE_DOUBLE_PI/16.;
            const V At=radial(A,.488);
            const R Angle(0,0,I*11.25+13.);
            if(I%4)
                place(Wheel,0,At,V(.019,.028,.091),I%2 ? Jade : Mist,Angle);
            else
            {
                place(Wheel,0,At,V(.033,.066,.15),Bright,Angle);
                place(Wheel,0,At+Out*.017,V(.007,.031,.116),I%8 ? Foam : Current,Angle,true);
            }
        }
        for(int J=0;J<2;++J)
        {
            B& Lid=Groups[LidTop+J];
            const double Sign=J ? -1. : 1.;
            // The closed shell overlaps at the equator. The brass rail
            // follows the thin moving edge all the way through a blink.
            for(int I=-5;I<=5;++I)
            {
                const double H=FMath::Sqrt(.34-.01*I*I);
                place(Lid,0,V(-.019,.1*I,(.5*H-.014)*Sign),V(.033,.113,H+.027),Tide);
                place(Lid,Form::Scale,V(-.036,.1*I,.49*H*Sign),V(.039,.125,H),I%3 ? Patina : Tide,
                      R(0,180,J ? 180 : 0));
            }
            place(Lid,0,V(-.049,0,.024*Sign),V(.052,1.165,.042),Bright);
            place(Lid,0,V(-.075,0,.033*Sign),V(.009,1.148,.018),Hollow);
        }
    }

    static void antler(B& Face,int Side)
    {
        const double S=Side ? 1. : -1.;
        const V Root(.11,.741*S,.566), Fork(.195,1.511*S,1.161);
        const V Break(.651,1.701*S,Side ? 1.984 : 1.866);
        const V Crown(.518,1.446*S,Side ? 2.646 : 2.392);
        const V End(.196,1.141*S,Side ? 2.934 : 2.51);
        const V Axis=(Break-Fork).GetSafeNormal();
        const V Bend(0,S,.36);
        // The two tips broke at different heights. Hammered sleeves
        // and a piece of green binding hold the upper tine in place.
        span(Face,Form::LongBone,Root,Fork,.614,.52,Aged,Bend,.291);
        span(Face,Form::Horn,Root-V(.13,.013*S,.131),Fork+V(.11,.147*S,.229),
            .573,.613,Tide,Out,.065);
        span(Face,Form::Horn,Fork,Break+Axis*.411,.447,.46,Iron,Bend,.217);
        span(Face,Form::Horn,Break-Axis*.222,Crown,.284,.331,Aged,Bend,.144);
        span(Face,Form::Tusk,Crown-V(.011,-.09*S,.092),End,.178,.171,Bone,Bend,.042);
        const V Branch(.461,2.031*S,1.177);
        span(Face,Form::LongBone,Fork,Branch,.241,.231,Tide,V::UpVector,.202);
        span(Face,Form::Tusk,Branch,V(.654,(Side ? 2.413 : 2.638)*S,Side ? 1.399 : 1.704),
            .187,.217,Bone,V(0,S,-.081),.176);
        span(Face,Form::Tusk,Branch,V(.377,2.102*S,1.419),.147,.116,Aged,Out,.059);
        for(int I=0;I<4;++I)
        {
            const V Centre=FMath::Lerp(Fork,Break,.107+.147*I);
            const double D=.504-.037*I;
            span(Face,Form::Bandage,Centre-Axis*.069,Centre+Axis*.069,D,D,
                 I==2 ? Patina : I%2 ? Tarnish : Bright);
        }
        // A hooked bone spur splits the silhouette nearer the temple.
        span(Face,Form::Tusk,V(.009,.905*S,.718),V(.152,1.101*S,1.635),
            .292,.261,Aged,V(0,S,0));
    }

    static void gills(B& Face,B& Flap,int Side)
    {
        const double S=Side ? 1. : -1.;
        // Blade tips descend in a fan. Pins are fitted to the actual
        // relief so even the outermost plates hold their enamel studs.
        for(int J=0;J<5;++J)
        {
            const double Arc=FMath::Sin(J*.701);
            const V At(-.724-.044*Arc,(.819+Arc*.14+.021*J)*S,.574-.254*J+.011*S);
            const V Size(.287,.479-.017*J,.506-.024*J);
            const R Turn(8.-3.*J,180.+S*(9.+1.7*J),180.-S*(21.+3.*J));
            const FQuat Rotation=Turn.Quaternion();
            const auto Mark=[&](double Y,double Z,double Lift)
            {
                const double X=Form::Front(Form::Scale,Y,Z);
                return At+Rotation.RotateVector(V(Size.X*X+Lift,Y*Size.Y,Z*Size.Z));
            };
            // An enamel leaf, a bone lamella and a tiny amber dowel.
            span(Face,Form::Tusk,At+V(.287,-.07*S,.064),At+V(.459,.459*S,-.394),
                .24,.169,Iron,V(-1,.13*S,0),.204);
            place(Face,Form::Scale,At+V(.174,.101*S,.052),V(.336,.49,.60),Tide,Turn);
            place(Face,Form::Scale,At,Size,Side==0 && J==3 ? Aged : Bone,Turn);
            const V L=Mark(-.263,-.10,.006), M=Mark(0,-.103,.008), U=Mark(.263,-.1,.006);
            const V Normal=Rotation.GetForwardVector();
            span(Face,0,L,M,.032,.055,Tarnish,Normal,.004);
            span(Face,0,M,U,.032,.055,Tarnish,Normal,.004);
            span(Face,0,FMath::Lerp(L,M,.32)+Normal*.017,M+Normal*.017,.008,.019,Mist,Normal,.002);
            span(Face,0,M+Normal*.017,FMath::Lerp(M,U,.68)+Normal*.017,.008,.019,Mist,Normal,.002);
            place(Face,2,Mark(.014,.136,.005),V(.038,.049,.05),Bright,Turn);
        }
        span(Face,Form::Rib,V(.126,.772*S,.175),V(.277,1.174*S,-.039),
             .294,.18,Aged,V::UpVector,.161);
        place(Flap,Form::Bandage,V(.019,0,.01),V(.257,.25,.231),Tarnish);
        span(Flap,Form::LongBone,V(-.046,0,.01),V(.296,.065*S,.017),.101,.108,Bright,V::UpVector);
        // The strings and their weights share endpoints in the swinging
        // frill frame. Two are shorter where the enamel has broken off.
        for(int J=0;J<3;++J)
        {
            const V Pin(.114*J,.023*J*S,.014);
            const V Mid=Pin+V(.038,.081*S,-.488-.027*J);
            const V Tip=Pin+V(.151+.014*J,.172*S,-1.074-.185*J+.079*S);
            span(Flap,Form::Tendon,Pin,Mid,.073,.054,J==1 ? Tarnish : Liver,Out,.049);
            span(Flap,Form::Tendon,Mid,Tip,.051,.051,J==1 ? Sinew : Bright,Out,.051);
            place(Flap,2,Mid,V(.087,.091,.094),Bright);
            place(Flap,Form::Bandage,Tip,V(.146,.149,.167),Bright,R(0,0,6*S));
            span(Flap,Form::Tooth,Tip,Tip+V(.032,.068*S,-.243+.043*J),.117,.108,J==1 ? Mist : Bone,Out,.04);
        }
    }

    static void skull(B* Groups)
    {
        B& Face=Groups[Mask];
        B& Lower=Groups[Jaw];
        // The face of the giant is turned toward -X, unlike the keeper.
        place(Face,Form::Caul,V(.118,0,.085),V(2.018,2.294,2.081),Tide,R(0,180,0));
        place(Face,Form::WardenMask,V(-.283,0,.064),V(1.389,2.121,1.891),Aged,R(0,180,0));
        place(Face,Form::Mandible,V(-.545,0,-.419),V(.835,1.477,.432),Liver,R(0,180,180));
        place(Face,Form::Tendon,V(-.891,0,-.571),V(.235,.174,1.186),Liver,R(0,0,90));
        place(Lower,Form::Mandible,V(-.304,0,-.207),V(1.088,1.436,.551),Tide,R(0,180,0));
        place(Lower,Form::Mandible,V(-.604,0,-.241),V(.453,1.119,.420),Bone,R(7,180,0));
        place(Lower,Form::Tendon,V(-.606,0,-.189),V(.229,.286,1.098),Liver,R(0,0,90));
        for(int Side=0;Side<2;++Side)
        {
            const double S=Side ? 1. : -1.;
            antler(Face,Side);
            gills(Face,Groups[FrillL+Side],Side);
            span(Face,Form::Rib,V(-.781,.026*S,.788),V(-.524,.976*S,1.104),
                .235,.254,Bone,Out,.102);
            span(Face,Form::Tendon,V(-.917,.067*S,.801),V(-.631,.911*S,1.104),
                .075,.087,Tarnish,Out,.09);
            span(Face,Form::Tusk,V(-.763,.572*S,-.428),
                V(-.887,.564*S,Side ? -1.234 : -1.117),.232,.227,Bone,V(-1,.42*S,0),.056);
            span(Lower,Form::Rib,V(-.72,.234*S,-.325),V(-.299,.616*S,-.104),
                .164,.174,Aged,V(-1,S,-.41),.042);
            place(Lower,3,V(-.402,.637*S,-.118),V(.227,.227,.091),Bright,R(0,0,90));
            place(Lower,3,V(-.402,.687*S,-.118),V(.149,.149,.033),Iron,R(0,0,90));
            for(int I=0;I<4;++I)
            {
                const double Y=(.063+.116*I)*S;
                const V Gum(-.961+.112*Y*Y,Y,-.581+.088*FMath::Abs(Y));
                const V Tip=Gum+V(-.064,-.018*S,-.245-.043*I+.026*S*(I%2));
                span(Face,Form::Tooth,Gum,Tip,.133,.112,(I+Side)%3 ? Bone : Aged,Out,.083);
            }
        }
        for(int I=-4;I<=4;++I)
        {
            const double Y=.108*I;
            const V Root(-.719+.155*Y*Y,Y,-.18);
            const double Height=.244+.083*FMath::Abs(Y)+.027*FMath::Sin(5.31*I);
            span(Lower,Form::Tooth,Root,Root+V(-.022,.013*I,Height),.107,.112,I%3 ? Bone : Aged,Out,.071);
            span(Lower,Form::Scale,V(-.787,Y,-.211),V(-.838+.15*Y*Y,Y,-.387),.067,.104,I%3 ? Bright : Tarnish);
        }
        seal(Face,V(-.714,0,1.042),.427,.398);
        instrument(Groups);
    }

    static void torso(B& Chest)
    {
        // Ribcage over wet, dark hide. The narrow central keel and the
        // broad collar carry the same diamond seen above the eye.
        place(Chest,Form::Belly,V(.044,0,1.02),V(1.693,2.322,2.646),Liver,R(0,180,0));
        place(Chest,Form::Breastplate,V(-.054,0,1.527),V(1.876,2.834,2.583),Tide,R(0,180,0));
        place(Chest,Form::OilCoat,V(.266,0,.464),V(1.779,2.478,1.713),Hollow,R(0,180,0));
        place(Chest,Form::Caul,V(-.286,0,2.53),V(1.36,1.627,1.672),Iron,R(0,180,0));
        place(Chest,Form::Scale,V(-.984,0,1.354),V(.389,.626,1.863),Tarnish,R(0,180,180));
        place(Chest,Form::Scale,V(-1.112,0,1.381),V(.237,.487,1.733),Iron,R(0,180,180));
        seal(Chest,V(-1.189,0,1.738),.414,.138);
        for(int Side=0;Side<2;++Side)
        {
            const double S=Side ? 1. : -1.;
            span(Chest,Form::LongBone,V(-.123,.334*S,2.14),V(-.037,1.761*S,2.115),
                 .643,.581,Liver,Out,.284);
            span(Chest,Form::Tendon,V(-.742,.299*S,2.04),V(-.239,1.563*S,2.191),
                 .262,.293,Aged,Out,.183);
            span(Chest,Form::Tendon,V(-.326,.751*S,1.984),V(-.211,.522*S,3.147),
                 .431,.462,Sinew,V(-1.4,S,0));
            for(int J=0;J<6;++J)
            {
                const double H=.592+.251*J;
                const double Reach=.798+.118*J;
                // One short bone exposes the tissue below the corslet.
                const bool Broken=Side==1 && J==2;
                const V Start(-.989-.032*J,.174*S,H);
                const V End(-.594,(Broken ? Reach*.697 : Reach)*S,H+.258);
                span(Chest,Form::Rib,Start,End,.247,.195,(J+Side)%4 ? Aged : Bone,Out,.13);
                span(Chest,Form::Tendon,Start-V(.023,0,.098),End-V(0,0,.096),.091,.112,
                     Broken ? Sinew : Liver,Out,.054);
                if(!Broken)
                    span(Chest,Form::Scale,Start+V(.011,0,.061),End+V(0,.087*S,.124),.186,.229,
                         J==4 ? Bright : Patina,Out,.089);
                place(Chest,2,Start+V(-.072,.009*S,.001),V(.104,.106,.107),J%3 ? Bright : Tarnish);
                const V Spine(.42,(.87+J*.062)*S,H);
                span(Chest,Form::Horn,Spine,Spine+V(.523,S*(.82-.04*J),.913-.07*J),
                     .377,.279,J%2 ? Iron : Tide,V(0,S,.04));
            }
            span(Chest,Form::Fringe,V(.696,1.18*S,-.79),V(.475,.614*S,1.913),
                 .467,1.415,Liver,V(1,.33*S,0),.012);
        }
    }

    static void armor(B* Groups,int Side)
    {
        const double S=Side ? 1. : -1.;
        B& Plate=Groups[ShoulderL+Side];
        B& Upper=Groups[ArmL+Side];
        B& Fore=Groups[WristL+Side];
        place(Plate,Form::Pauldron,V(0,0,0),V(1.533,1.655,1.681),Iron,R(0,180,0));
        place(Plate,Form::Pauldron,V(-.217,0,.035),V(1.123,1.581,1.55),Tide,R(9,180,-13*S));
        disk(Plate,V(-.644,0,0),1.113,.211,Tarnish);
        disk(Plate,V(-.753,0,0),1.014,.131,Patina);
        disk(Plate,V(-.813,0,0),.903,.075,Hollow);
        seal(Plate,V(-.855,0,0),.517,.081);
        for(int J=0;J<12;++J)
        {
            const double A=J*UE_DOUBLE_PI/6.;
            place(Plate,2,V(-.821,0,0)+radial(A,.481),V(.049,.056,.056),J%3 ? Bright : Bone);
        }
        for(int J=0;J<4;++J)
        {
            const V Socket(.13*J,(.442+.133*J)*S,.373-.17*J);
            const V Tip=Socket+V(.412,(.616+.131*J)*S,1.164-.336*J);
            const bool Chipped=Side==0 && J==1;
            span(Plate,Form::Tusk,Socket,Chipped ? FMath::Lerp(Socket,Tip,.571) : Tip,
                 .354,.393,J%2 ? Aged : Patina,V(-1,.17*S,.2),.214);
            span(Plate,Form::Scale,Socket+V(-.206,-.247*S,.056),Socket+V(-.089,.572*S,-.127),
                 .293,.55,Tide,Out,.134);
        }
        place(Upper,Form::LongBone,V(0,0,-1.01),V(.889,.866,2.253),Liver,R(0,180,180));
        place(Upper,Form::Bandage,V(0,0,-1.281),V(.897,.861,.256),Tarnish);
        place(Upper,Form::Pauldron,V(0,0,-1.94),V(.849,.843,.86),Tide,R(0,180,0));
        for(double Edge:{-1.,1.})
        {
            const V A(-.212,.226*Edge,-.301), Z(-.147,.262*Edge,-1.926);
            span(Upper,Form::Tendon,A,Z,.429,.291,Edge<0 ? Sinew : Aged,V(-1,Edge,0));
            span(Upper,Form::Tendon,A+V(.341,0,0),Z+V(.294,0,.173),.421,.332,Liver,V(1,Edge,0));
        }
        place(Fore,Form::Gauntlet,V(0,0,-1.123),V(.911,.952,2.467),Iron,R(0,180,0));
        place(Fore,Form::Bandage,V(0,0,-.418),V(1.063,1.023,.256),Tarnish,R(0,0,S*5));
        for(int J=0;J<3;++J)
        {
            const V A(-.283,-S*.141,-.186-.322*J);
            const V Z(-.347,.452*S,-.964-.31*J);
            span(Fore,Form::Scale,A,Z,.378,.769,J==1 ? Tide : Patina,Out,.076);
            span(Fore,Form::Claw,V(.061,.352*S,-.423-.288*J),
                 V(.163,.953*S,-.118-.314*J),.203,.19,Aged,Out,.127);
        }
        for(int J=0;J<4;++J)
        {
            const V At(0,0,-1.503-J*.174);
            const double Diameter=.917-.021*J;
            place(Fore,Form::Bandage,At,V(Diameter,Diameter,.16),J==2 ? Patina : Tarnish);
            if(J==2) place(Fore,3,At,V(Diameter+.014,Diameter+.014,.043),Jade);
        }
    }

    static void leg(B* Groups,int Side)
    {
        const double S=Side ? 1. : -1.;
        B& Femur=Groups[ThighL+Side];
        B& Lower=Groups[ShinL+Side];
        B& Foot=Groups[FootL+Side];
        place(Femur,Form::LongBone,V(0,0,-.854),V(1.035,1.081,2.043),Liver,R(0,180,180));
        place(Femur,Form::Scale,V(-.38,0,-.883),V(.443,.812,1.572),Tide,R(0,180,180));
        for(double Edge:{-1.,1.})
            span(Femur,Form::Tendon,V(-.09,.291*Edge,-.221),V(.023,.248*Edge,-1.573),
                .34,.398,Sinew,V(1,Edge,0),.137);
        for(int I=0;I<3;++I)
            place(Femur,Form::Bandage,V(0,0,-.586-.216*I),V(1.049,1.081,.095),I==1 ? Aged : Tarnish);
        place(Lower,Form::LongBone,V(0,0,-.786),V(.899,.893,1.829),Iron,R(0,180,180));
        place(Lower,Form::Pauldron,V(-.049,0,-.006),V(.961,.951,.935),Tide,R(0,180,0));
        place(Lower,Form::Scale,V(-.294,0,-.535),V(.357,.653,1.469),Patina,R(0,180,180));
        place(Lower,Form::Bandage,V(0,0,-1.285),V(.908,.913,.341),Iron);
        place(Lower,Form::Bandage,V(0,0,-1.231),V(.925,.924,.099),Bright);
        span(Lower,Form::Horn,V(.168,.292*S,-.048),V(.663,.602*S,.353),.255,.264,Aged);
        // All three talons sweep forward over the same boot sole. Local
        // Z=0 remains the contact plane for the four existing footfalls.
        place(Foot,Form::Boot,V(-.261,0,.418),V(1.614,1.14,.836),Iron,R(0,180,0));
        for(int I=-1;I<=1;++I)
        {
            const V Toe(-.809,.312*I,.297);
            const V Tip(-1.628+.159*FMath::Abs(I),.447*I,.117);
            span(Foot,Form::Claw,Toe,Tip,.295,.29,Bone,V::UpVector,.043);
            span(Foot,Form::Scale,V(-.435,.224*I,.609),V(-1.166,.361*I,.291),
                 .261,.434,Patina,V::UpVector,.071);
        }
    }

    static void grasp(B& Hand,B& Nails,int Side)
    {
        const double S=Side ? 1. : -1.;
        span(Hand,Form::GlovePalm,V(.229,0,0),V(-.82,0,0),.831,1.341,Iron,V::UpVector,.105);
        // Thick, yielding heel of the palm. Its lower contour takes the
        // weight from the nails at the end of the kneeling movement.
        place(Hand,Form::Pauldron,V(-.232,0,-.209),V(1.006,1.153,.693),Liver,R(0,180,0));
        place(Hand,Form::Scale,V(-.284,0,.289),V(.358,1.151,.945),Tide,R(90,0,0));
        const V Thumb(-.291,-.41*S,.009), Pad(-.518,-.793*S,-.113);
        span(Hand,Form::LongBone,Thumb,Pad,.318,.304,Patina,V::UpVector,.188);
        span(Hand,Form::Claw,Pad,V(-.959,-.963*S,-.47),.261,.258,Aged,V::UpVector,.126);
        for(int J=0;J<4;++J)
        {
            const double Y=(J-1.5)*.305;
            const double L=1.082-.146*FMath::Abs(J-1.5)+.016*S*(J-1);
            const V Knuckle(-.036,Y,.007);
            const V Hinge(-.341*L,1.138*Y,.008);
            const V Bed(-.59*L,1.252*Y,-.11);
            const V Point(-1.042*L,1.414*Y,-.626+.017*FMath::Abs(J-1.5));
            // Four fluted ridges end exactly at the curling knuckle pivot.
            span(Hand,Form::Tendon,V(.026,.562*Y,.267),V(-.661,Y,.137),
                 .152,.157,J%2 ? Tarnish : Aged,V::UpVector,.072);
            span(Nails,Form::LongBone,Knuckle,Hinge,.297,.282,Tide,V::UpVector,.139);
            span(Nails,Form::LongBone,Hinge,Bed,.26,.246,Liver,V::UpVector,.114);
            span(Nails,Form::Claw,Bed+V(.081,-.041*Y,.052),Point,
                 .263,.234,J==0 ? Aged : Bone,V::UpVector,.031);
            span(Nails,Form::Scale,Knuckle+V(.039,0,.102),Hinge+V(-.108,0,.098),
                 .168,.274,Patina,V::UpVector,.065);
            span(Nails,Form::Bandage,FMath::Lerp(Hinge,Bed,.38),FMath::Lerp(Hinge,Bed,.79),
                 .251,.254,Tarnish,V::UpVector,.03);
            place(Nails,2,Hinge+V(.093,0,.169),V(.076,.076,.049),Bright);
        }
    }

    // The contact hull follows the baked profiles, including the bend
    // at the very end of a nail. Cache only the underside of the pad and
    // the hooked ends. The wrist and first knuckle sit above both.
    struct FContacts
    {
        TArray<V> Heel[2],Tips[2];
        FContacts()
        {
            TArray<V> Pad,Hook;
            Form::Samples(Form::Pauldron,Pad);
            Form::Samples(Form::Claw,Hook);
            for(int Side=0;Side<2;++Side)
            {
                B Hand,Nails;
                grasp(Hand,Nails,Side);
                const auto Collect=[&](TArray<V>& Destination,const B& Shapes)
                {
                    for(const Part& P:Shapes.pieces)
                    {
                        if(P.kind!=Form::Pauldron && P.kind!=Form::Claw) continue;
                        const V Scale(P.sx,P.sy,P.sz);
                        const FQuat Angle=R(P.pitch,P.yaw,P.roll).Quaternion();
                        for(const V& Sample:(P.kind==Form::Claw ? Hook : Pad))
                        {
                            const V Dot=V(P.x,P.y,P.z)+Angle.RotateVector(Sample*Scale);
                            if(Dot.Z<.001) Destination.Add(Dot);
                        }
                    }
                };
                Collect(Heel[Side],Hand);
                Collect(Tips[Side],Nails);
            }
        }
    };
}

double clearance(int Side,const FRotator& HandAngle,double Curl)
{
    using namespace Carving;
    static const FContacts Contacts;
    const V PalmUp=HandAngle.Quaternion().UnrotateVector(V::UpVector);
    const V NailUp=R(Curl,0,0).Quaternion().UnrotateVector(PalmUp);
    double Low=0.,Tip=0.;
    for(const V& P:Contacts.Heel[Side]) Low=FMath::Min(Low,V::DotProduct(PalmUp,P));
    for(const V& P:Contacts.Tips[Side]) Tip=FMath::Min(Tip,V::DotProduct(NailUp,P));
    return .003-FMath::Min(Low,Tip-.594*PalmUp.X);
}

void build(Watch::Brush* Groups)
{
    using namespace Carving;
    skull(Groups);
    torso(Groups[Body]);
    for(int Side=0;Side<2;++Side)
    {
        armor(Groups,Side);
        leg(Groups,Side);
        grasp(Groups[ClawL+Side],Groups[TalonL+Side],Side);
    }
}

void glove(Watch::Brush& PalmArt,Watch::Brush& FingerArt)
{
    using namespace Carving;
    constexpr unsigned Leather=0x532c23, Welt=0x87503b, Pad=0x9f6040, Stitch=0xb9a57e;
    constexpr unsigned Lining=0x26424c;
    // Wrist lies along +X in the camera pose. Its raised mark remains
    // at (51,0,44) mm where the original light and fragments originate.
    span(PalmArt,Form::Forearm,V(-.389,0,-.006),V(-.018,0,0),.141,.142,Lining,V::UpVector);
    span(PalmArt,Form::WristCuff,V(-.1,0,0),V(-.011,0,0),.141,.142,Leather,V::UpVector);
    for(double X:{-.089,-.024})
        span(PalmArt,3,V(X-.002,0,0),V(X+.002,0,0),.13,.131,Bright,V::UpVector,.001);
    const V Centre(.032,0,.001), Size(.067,.112,.157);
    const FQuat Basis=FRotationMatrix::MakeFromZX(V::ForwardVector,V::UpVector).ToQuat();
    place(PalmArt,Form::GlovePalm,Centre,Size,Leather,Basis.Rotator());
    const auto LeatherAt=[&](double X,double Y,double Lift)
    {
        const double U=-Y/Size.Y, W=(X-Centre.X)/Size.Z;
        return V(X,Y,Centre.Z+Size.X*Form::Front(Form::GlovePalm,U,W)+Lift);
    };
    // A curved seam and pinheads lie directly on the knuckle leather.
    for(double S:{-1.,1.})
    {
        for(int I=0;I<8;++I)
        {
            const double A=(I-3.5)*.211;
            const double X=.046+.054*FMath::Sin(A), Y=S*.036*FMath::Cos(A);
            const double D=.0027, Off=-S*D*FMath::Tan(A)*.65;
            span(PalmArt,2,LeatherAt(X-D,Y-Off,.0002),LeatherAt(X+D,Y+Off,.0002),
                .0017,.0018,Stitch,V::UpVector,0);
        }
        place(PalmArt,2,V(-.056,.021*S,.058),V(.009,.009,.006),Bright);
        place(PalmArt,2,LeatherAt(.05,.028*S,.001),V(.005,.005,.003),Tarnish);
    }
    place(PalmArt,0,V(-.056,0,.061),V(.018,.019,.005),Welt,R(0,45,0));
    place(PalmArt,0,V(.051,0,.031),V(.05,.05,.01),Welt,R(0,45,0));
    place(PalmArt,0,V(.051,0,.037),V(.042,.042,.006),Bright,R(0,45,0));
    place(PalmArt,0,V(.051,0,.041),V(.032,.032,.004),Tide,R(0,45,0));
    span(PalmArt,Form::ThumbWeb,V(.005,.029,-.003),V(.073,.066,-.019),.044,.043,Leather,V::UpVector);
    span(PalmArt,Form::Finger,V(.045,.054,-.012),V(.072,.073,-.018),.036,.032,Welt,V::UpVector,.014);
    span(PalmArt,Form::FingerPad,V(.065,.07,-.018),V(.106,.086,-.037),.031,.03,Pad,V::UpVector,.009);
    for(int I=0;I<4;++I)
    {
        const double S=I-1.5, L=.086-.008*FMath::Abs(I-2.)-(I ? 0. : .006);
        const double Width=I ? .024 : .021;
        const V A(-.009,.023*S,0), CentreJoint(.406*L,.025*S,.001);
        const V Bend(.72*L,.028*S,-.006), Tip(L,.031*S,-.023);
        span(FingerArt,Form::Finger,A,CentreJoint,.031,Width+.002,Leather,V::UpVector,.014);
        span(FingerArt,Form::Finger,CentreJoint,Bend,.026,Width,Welt,V::UpVector,.009);
        span(FingerArt,Form::FingerPad,Bend,Tip,.023,Width-.001,Pad,V::UpVector,.009);
        span(FingerArt,Form::WristCuff,FMath::Lerp(A,CentreJoint,.678),FMath::Lerp(A,CentreJoint,.888),
            .032,Width+.004,Welt,V::UpVector,.001);
        place(FingerArt,2,FMath::Lerp(A,CentreJoint,.444)+V(0,0,.013),
              V(.017,.012,.006),Pad,R(0,7*S,0));
    }
}
}
