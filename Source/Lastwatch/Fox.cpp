#include "Fox.h"
#include "SculptSurface.h"
#include "Math/RotationMatrix.h"

namespace Watch::Pip
{
namespace Fur
{
    using V=FVector;
    using R=FRotator;
    namespace Form=Sculpt;
    // Same hues as the ear tips and collar fittings, with a lacquered
    // finish for moist surfaces instead of combed hair or metal.
    constexpr unsigned Jet=0x231c29, Sunlit=0xf4b34a;

    static void shape(Brush& Art,int Kind,V At,V Size,unsigned Dye,R Angle=R::ZeroRotator)
    {
        Art.pieces.push_back({Kind,float(At.X),float(At.Y),float(At.Z),float(Size.X),
            float(Size.Y),float(Size.Z),Dye,float(Angle.Yaw),float(Angle.Pitch),float(Angle.Roll),false});
    }

    // Fur direction follows +Z from the root to the fine point. The
    // raised side faces the local outside of the ruff, tail or haunch.
    static void tuft(Brush& Art,int Kind,V Root,V End,double Depth,double Width,unsigned Dye,
                     V Outside=V::UpVector,double Extra=.004)
    {
        const V Span=End-Root;
        shape(Art,Kind,(Root+End)*.5,V(Depth,Width,Span.Size()+Extra),Dye,
            FRotationMatrix::MakeFromZX(Span,Outside).Rotator());
    }

    struct FSkin
    {
        int Kind;
        V At,Size;
        FQuat Turn;
        void draw(Brush& Art,unsigned Dye) const
        {
            shape(Art,Kind,At,Size,Dye,Turn.Rotator());
        }
        V spot(double Y,double Z,double Lift=0) const
        {
            const double X=Form::Front(Kind,Y,Z);
            return At+Turn.RotateVector(V(FMath::Max(-.5,X)*Size.X+Lift,Y*Size.Y,Z*Size.Z));
        }
        V normal(double Y,double Z) const
        {
            const V Across=spot(Y+.02,Z)-spot(Y-.02,Z);
            const V Above=spot(Y,Z+.012)-spot(Y,Z-.012);
            return V::CrossProduct(Across,Above).GetSafeNormal();
        }
    };

    static FSkin skull()
    {
        return {Form::FoxHead,V(.326,0,.584),V(.377,.314,.269),FQuat::Identity};
    }

    static void mantle(Brush* Parts)
    {
        Brush& Coat=Parts[Body];
        // A warm saddle over a pale belly. The long guard hairs lie
        // along the flanks and break the edge where the shoulders turn.
        tuft(Coat,Form::FoxBrush,V(.268,0,.362),V(-.336,0,.334),.245,.247,Russet);
        tuft(Coat,Form::FoxBrush,V(.201,0,.394),V(-.308,0,.362),.189,.217,Copper);
        tuft(Coat,Form::FoxBrush,V(.136,0,.283),V(-.232,0,.271),.129,.193,Buff);
        tuft(Coat,Form::FoxBrush,V(-.312,0,.335),V(-.042,0,.371),.247,.241,Russet);
        tuft(Coat,Form::FoxBrush,V(.156,0,.522),V(.174,0,.191),.264,.255,Copper,V::ForwardVector);

        Brush& Ruff=Parts[Neck];
        tuft(Ruff,Form::FoxBrush,V(.282,0,.61),V(.155,0,.311),.233,.223,Copper,V::ForwardVector);
        tuft(Ruff,Form::FoxBrush,V(.217,0,.5),V(.278,0,.246),.202,.201,Ivory,V::ForwardVector);
        Brush& Bib=Parts[ChestTuft];
        tuft(Bib,Form::FoxBrush,V(.259,0,.425),V(.306,0,.238),.14,.131,Ivory,V::ForwardVector);
        for (double S:{-1.,1.})
        {
            const V Outer(0,S,.5);
            tuft(Coat,Form::Lock,V(.104,.072*S,.387),V(-.084,.119*S,.371),.059,.071,Copper,Outer);
            tuft(Coat,Form::Lock,V(.067,.078*S,.356),V(-.099,.112*S,.312),.042,.062,Russet,Outer);
            tuft(Coat,Form::Lock,V(.129,.051*S,.436),V(-.049,.097*S,.416),.038,.048,Copper,Outer);
            tuft(Coat,Form::Lock,V(-.119,.064*S,.405),V(-.262,.109*S,.362),.056,.073,Copper,Outer);
            tuft(Ruff,Form::Lock,V(.203,.064*S,.468),V(.062,.133*S,.386),.095,.111,Russet,Outer);
            tuft(Ruff,Form::Lock,V(.207,.078*S,.458),V(.097,.132*S,.411),.047,.047,Copper,Outer);
            tuft(Ruff,Form::Lock,V(.214,.065*S,.431),V(.148,.143*S,.334),.075,.093,Buff,Outer);
            tuft(Ruff,Form::Lock,V(.258,.054*S,.416),V(.174,.139*S,.315),.09,.108,Ivory,Outer);
            tuft(Bib,Form::Lock,V(.277,.047*S,.403),V(.233,.105*S,.266),.071,.082,Ivory,Outer);
            tuft(Bib,Form::Lock,V(.296,.042*S,.378),V(.289,.073*S,.288),.057,.052,Buff,Outer);
        }

        // Worn teal webbing, two rows of rolled edges and a fixed
        // diamond keeper. Only the pendant is a reward-dependent joint.
        const R Tilt(-24,0,0);
        shape(Ruff,Form::WristCuff,V(.235,0,.464),V(.271,.275,.055),Teal,Tilt);
        Ruff.tube(.235f,0,.464f,.268f,.267f,.036f,Teal,0,-24);
        Ruff.tube(.227f,0,.446f,.269f,.268f,.006f,Brass,0,-24);
        Ruff.box(.356f,0,.410f,.022f,.051f,.051f,Brass,0,-24,45);
        Ruff.box(.367f,0,.405f,.011f,.032f,.032f,Amber,0,-24,45);
        Ruff.ball(.373f,0,.403f,.009f,.014f,.014f,Teal);
        Brush& Charm=Parts[Bell];
        Charm.tube(.371f,0,.379f,.022f,.022f,.054f,Amber,0,8);
        Charm.ball(.376f,0,.357f,.068f,.068f,.07f,Brass);
        Charm.tube(.376f,0,.349f,.069f,.069f,.016f,0x6ee6cf,0,0,0,true);
        Charm.tube(.376f,0,.336f,.08f,.08f,.014f,Amber);
        Charm.ball(.376f,0,.325f,.027f,.027f,.03f,Brass);
        Charm.box(.411f,0,.355f,.008f,.022f,.022f,Ivory,0,0,45,true);
    }

    // A broad tapered brush with a much paler, feathery end. Long
    // overlapping lobes straddle the moving hinge at (-47,-8,27) cm.
    static void brush(Brush& Root,Brush& End)
    {
        tuft(Root,Form::FoxBrush,V(-.189,.019,.411),V(-.547,-.095,.231),.16,.147,Chestnut);
        tuft(Root,Form::FoxBrush,V(-.264,.012,.366),V(-.628,-.127,.226),.186,.19,Russet);
        tuft(Root,Form::Lock,V(-.292,.011,.38),V(-.60,-.095,.295),.148,.159,Copper);
        tuft(Root,Form::Lock,V(-.209,-.04,.43),V(-.448,-.113,.366),.091,.075,Copper);
        tuft(Root,Form::Lock,V(-.349,-.063,.288),V(-.509,-.165,.218),.075,.084,Chestnut);
        tuft(End,Form::FoxBrush,V(-.356,-.015,.289),V(-.75,-.292,.288),.216,.204,Copper);
        tuft(End,Form::FoxBrush,V(-.533,-.111,.264),V(-.824,-.374,.44),.192,.191,Ivory);
        tuft(End,Form::Lock,V(-.488,-.074,.314),V(-.703,-.226,.367),.099,.108,Honey);
        tuft(End,Form::Lock,V(-.473,-.118,.305),V(-.651,-.295,.31),.122,.093,Russet);
        tuft(End,Form::Lock,V(-.507,-.134,.221),V(-.684,-.271,.24),.069,.105,Buff);
        tuft(End,Form::Lock,V(-.559,-.145,.254),V(-.646,-.324,.268),.077,.086,Copper);
        tuft(End,Form::Lock,V(-.5,-.075,.254),V(-.719,-.114,.266),.052,.122,Russet);
        tuft(End,Form::Lock,V(-.676,-.211,.332),V(-.784,-.35,.445),.082,.096,Ivory);
        tuft(End,Form::Lock,V(-.654,-.249,.262),V(-.801,-.357,.353),.091,.102,Buff);
        tuft(End,Form::Lock,V(-.681,-.226,.302),V(-.822,-.284,.373),.064,.085,Ivory);
    }

    // Leg meshes are socket-local, pointing down -Z. Hold the change
    // from red to black above each carpal joint. One white stocking
    // stays on the leading forepaw whether standing, running or waiting.
    static void leg(Brush* Parts,int I)
    {
        Brush& Upper=Parts[FrontLeft+I];
        Brush& Lower=Parts[ShinFL+I];
        Brush& Foot=Parts[PawFL+I];
        const double S=I%2 ? 1. : -1.;
        const V Outer(0,S,0);
        if (I<2)
        {
            tuft(Upper,Form::FoxBrush,V(.002,0,.078),V(-.006,0,-.192),.132,.112,Copper,Outer);
            tuft(Upper,Form::Lock,V(.005,.018*S,.004),V(-.04,.042*S,-.134),.066,.066,Russet,Outer);
            shape(Upper,2,V(0,0,-.131),V(.085,.082,.12),Chestnut);
            shape(Lower,2,V(0,0,-.025),V(.084,.079,.109),Sable);
            shape(Lower,Form::Finger,V(0,0,-.094),V(.067,.066,.169),Coal,R(180,0,0));
            tuft(Lower,Form::Lock,V(0,0,-.012),V(-.017,.036*S,-.094),.039,.052,Sable,Outer);
            if (!I)
            {
                shape(Lower,2,V(0,0,-.137),V(.074,.071,.086),Ivory);
                tuft(Lower,Form::Lock,V(.012,0,-.151),V(.018,-.022,-.081),.039,.038,Ivory,Outer);
            }
        }
        else
        {
            tuft(Upper,Form::FoxBrush,V(-.024,0,.082),V(.035,0,-.18),.197,.142,Russet,Outer);
            tuft(Upper,Form::Lock,V(-.022,.042*S,.036),V(-.075,.054*S,-.093),.067,.093,Copper,Outer);
            shape(Upper,2,V(.017,0,-.105),V(.121,.106,.153),Copper);
            tuft(Lower,Form::FoxBrush,V(0,0,.034),V(0,0,-.163),.098,.104,Chestnut,Outer);
            shape(Lower,2,V(0,0,-.123),V(.084,.084,.105),Sable);
            Brush& Ankle=Parts[HockLeft+I-2];
            shape(Ankle,Form::Finger,V(0,0,-.036),V(.072,.063,.132),Coal,R(180,0,0));
        }
        shape(Foot,Form::FoxPaw,V(.018,0,.035),V(.118,.078,.070),I ? Coal : Ivory);
        for (int Digit=-1;Digit<=1;++Digit)
        {
            const double X=Digit ? .057 : .063;
            shape(Foot,2,V(X,.021*Digit,.022),V(.038,.027,.033),I ? Sable : Buff);
            tuft(Foot,Form::Lock,V(X+.008,.021*Digit,.023),V(X+.024,.022*Digit,.01),
                .008,.009,I ? Chestnut : Sable,V::UpVector,0);
        }
    }

    static void ear(Brush& Art,double S)
    {
        const R Posture(8,14*S,19*S);
        const FSkin Cup={Form::FoxEar,V(.263,.117*S,.731),V(.123,.152,.207),Posture.Quaternion()};
        Cup.draw(Art,Coal);

        // A black tip and dark border frame a warmer inner cup. Its
        // creases run up from the root and taper away below the point.
        const V Forward=Posture.Vector();
        const V Base=Cup.spot(0,-.275,-.006);
        const V Inside=Cup.spot(-.084*S,.148,-.005);
        tuft(Art,Form::Lock,Base,Inside,.021,.058,Sable,Forward);
        for (double Edge:{-1.,1.})
        {
            const V Outer=Cup.spot(.306*Edge,-.27,-.012);
            const V Ridge=Cup.spot(.228*Edge,.145,-.01);
            tuft(Art,Form::Lock,Outer,Ridge,.021,.035,Chestnut,Forward);
            tuft(Art,Form::Lock,Cup.spot(.166*Edge,-.281,-.007),Cup.spot(.087*Edge,.033,.004),
                 .024,.036,Buff,Forward);
        }
        tuft(Art,Form::Lock,Base,Cup.spot(-.078*S,-.023,.012),.024,.037,Ivory,Forward);
    }

    static void eye(Brush* Parts,const FSkin& Face,double S)
    {
        Brush& Brow=Parts[Head];
        Brush& Lids=Parts[Eyes];
        Brush& Iris=Parts[Pupil];

        // Locate the deepest crease, then fit a tapered brow on top
        // of the ridge above it. The eyes close around the same line.
        const V Socket=Face.spot(.24*S,.108,.009);
        const V Outer=Face.normal(.287*S,.184);
        const R Gaze(12,16*S,-8*S);
        const auto Detail=[&](V P){return Socket+Gaze.RotateVector(P);};
        tuft(Brow,Form::Lock,Face.spot(.159*S,.188,-.009),Face.spot(.344*S,.213,-.006),
             .019,.018,Honey,Outer);
        tuft(Brow,Form::Lock,Face.spot(.193*S,.194,-.001),Face.spot(.315*S,.203,-.002),
             .008,.013,Ivory,Outer);
        tuft(Brow,Form::Lock,Face.spot(.272*S,.04,-.005),Face.spot(.382*S,.099,-.005),
             .022,.021,Chestnut,V(1,S,0));
        tuft(Brow,Form::Lock,Face.spot(.183*S,.052,-.002),Face.spot(.237*S,.003,-.001),
             .01,.01,Sable,V(1,S,1));
        // Flatten the exposed cornea and set the iris slightly up,
        // tucked under the lid. Catchlights stay within the iris.
        shape(Lids,2,Socket,V(.043,.066,.04),Jet,Gaze);
        shape(Iris,2,Detail(V(.015,-.002*S,.0005)),V(.017,.044,.035),Sunlit,Gaze);
        shape(Iris,2,Detail(V(.02,-.004*S,.002)),V(.012,.026,.031),Jet,Gaze);
        shape(Iris,2,Detail(V(.025,-.007,.009)),V(.006,.008,.008),Ivory);
        shape(Iris,2,Detail(V(.023,.005,-.007)),V(.004,.004,.004),Ivory);
    }

    static void mask(Brush* Parts)
    {
        Brush& Crown=Parts[Head];
        Brush& Snout=Parts[Muzzle];
        Brush& Chin=Parts[Jaw];
        const FSkin Face=skull();
        Face.draw(Crown,Copper);
        // The blaze is a thin wash on the bridge, laid into the
        // cheek contour. The swept crown only peeks out at the nape.
        tuft(Crown,Form::Lock,Face.spot(0,.161,-.011),Face.spot(0,-.046,-.007),
             .018,.023,Honey,V(1,0,1));
        tuft(Crown,Form::Lock,V(.307,.003,.684),V(.182,.021,.709),.034,.056,Russet);
        tuft(Crown,Form::Lock,V(.346,-.013,.661),V(.233,-.026,.712),.047,.058,Copper);

        for (double S:{-1.,1.})
        {
            eye(Parts,Face,S);
            ear(Parts[S<0 ? LeftEar : RightEar],S);
            // The angular white mask flares behind the cheek. Short
            // darker guard hairs break the contour under each ear.
            const V Outside(.55,S,.16);
            tuft(Crown,Form::Lock,Face.spot(.344*S,.017,-.025),V(.183,.192*S,.563),
                 .101,.087,Russet,Outside);
            tuft(Crown,Form::Lock,V(.333,.106*S,.572),V(.215,.172*S,.587),
                 .077,.061,Copper,Outside);
            tuft(Crown,Form::Lock,V(.327,.094*S,.518),V(.17,.171*S,.487),
                 .085,.089,Buff,Outside);
            tuft(Crown,Form::FoxBrush,V(.452,.055*S,.524),V(.21,.17*S,.508),
                 .116,.108,Ivory,Outside);
            tuft(Crown,Form::Lock,Face.spot(.284*S,-.09,-.019),V(.226,.196*S,.548),
                 .079,.072,Ivory,Outside);
            tuft(Crown,Form::Lock,V(.375,.093*S,.525),V(.227,.182*S,.469),
                 .089,.085,Ivory,Outside);
            tuft(Crown,Form::Lock,V(.318,.098*S,.501),V(.222,.126*S,.442),
                 .071,.059,Buff,Outside);

            // Small whisker pads and individual tapered whiskers.
            const V Pad=Face.spot(.147*S,-.209,-.004);
            shape(Snout,2,Pad,V(.116,.089,.07),Ivory,R(-9,-14*S,0));
            for (int I=0;I<3;++I)
            {
                const V Melanin=Pad+V(.029-.015*I,(I==0 ? .031 : .039)*S,.009-.009*I);
                shape(Snout,2,Melanin,V(.007,.008,.007),Sable);
                tuft(Snout,Form::Lock,Melanin,Melanin+V(-.032-.021*I,(.087+.022*I)*S,.011-.018*I),
                     .0025,.0025,Buff,V::UpVector,0.);
            }
        }
        // The nose and whiskers can investigate a scent while the
        // hinged lower jaw settles independently after a run.
        const V Nose=Face.spot(0,-.119,.004);
        shape(Snout,2,Nose,V(.056,.071,.044),Jet,R(-11,0,0));
        shape(Snout,2,Nose+V(.013,-.01,.017),V(.011,.018,.005),Buff,R(-21,0,0));
        for (double S:{-1.,1.})
            shape(Snout,2,Nose+V(.022,.018*S,-.002),V(.011,.016,.012),Sable,R(-5,30*S,0));
        shape(Crown,2,V(.359,0,.486),V(.177,.18,.068),Ivory,R(-1,0,0));
        shape(Chin,2,V(.421,0,.5),V(.169,.151,.023),Coal,R(-4,0,0));
        shape(Chin,2,V(.413,0,.48),V(.161,.144,.049),Ivory,R(-5,0,0));
        shape(Chin,2,V(.465,0,.499),V(.074,.064,.015),0xbd635d,R(-4,0,0));
    }
}

void make(Brush (&Parts)[Count])
{
    for (Brush& Part:Parts) Part.pieces.clear();
    Fur::mantle(Parts);
    Fur::mask(Parts);
    Fur::brush(Parts[Tail],Parts[Tip]);
    for (int I=0;I<4;++I) Fur::leg(Parts,I);
}
}
