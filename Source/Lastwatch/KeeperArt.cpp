#include "KeeperArt.h"
#include "VillagerMotion.h"
#include "TownLife.h"
#include "SculptSurface.h"
#include "Math/RotationMatrix.h"

namespace Watch::KeeperArt::Detail
{
    using namespace SurvivorArt::Wardrobe;
    using V=FVector;

    // Panels use full dimensions in metres. Strips use a +Z axis from
    // the sewn end to the loose end, with +X on the outside of a fold.
    static void part(Brush& B,int Kind,V At,V Size,unsigned Dye,FRotator R=FRotator::ZeroRotator)
    {
        B.pieces.push_back({Kind,float(At.X),float(At.Y),float(At.Z),
            float(Size.X),float(Size.Y),float(Size.Z),Dye,float(R.Yaw),float(R.Pitch),float(R.Roll),false});
    }

    static void strip(Brush& B,int Kind,V From,V To,double Thick,double Width,unsigned Dye,
                      V Normal=V::ForwardVector,double Extra=.003)
    {
        const V Span=To-From;
        const FRotator R=FRotationMatrix::MakeFromZX(Span,Normal).Rotator();
        part(B,Kind,(From+To)*.5,V(Thick,Width,Span.Size()+Extra),Dye,R);
    }

    // Embedding details at measured sculpture depth keeps buttons sewn
    // to cloth and prevents a detached gaze in the three-quarter view.
    struct FPanel
    {
        int Kind;
        V Centre,Size;
        double Orientation=1.;

        void draw(Brush& B,unsigned Dye) const
        {
            part(B,Kind,Centre,Size,Dye,FRotator(0,Orientation<0 ? 180 : 0,0));
        }
        V at(double Y,double Height,double Lift=0) const
        {
            const double U=(Y-Centre.Y)*Orientation/Size.Y, W=(Height-Centre.Z)/Size.Z;
            const double Front=Sculpt::Front(Kind,U,W);
            return V(Centre.X+Orientation*((Front<-.5 ? 0 : Front)*Size.X+Lift),Y,Height);
        }
        FRotator tilt(double Y,double Height) const
        {
            const double Slope=(at(Y-.008,Height).X-at(Y+.008,Height).X)/.016;
            return FRotator(0,FMath::RadiansToDegrees(FMath::Atan(Slope)),0);
        }
        void tape(Brush& B,V A,V End,int Segments,double Width,unsigned Dye) const
        {
            V Start=at(A.Y,A.Z,.002);
            for(int I=1;I<=Segments;++I)
            {
                const V Mark=FMath::Lerp(A,End,double(I)/Segments);
                const V Finish=at(Mark.Y,Mark.Z,.002);
                strip(B,0,Start,Finish,.012,Width,Dye,V(Orientation,0,0));
                Start=Finish;
            }
        }
    };

    static FPanel portrait(const Look& Fit,const Hinges& FaceParts)
    {
        // The orbit line is the common reference for both skeletons.
        // The temple breadth, jaw depth and length of each chin differ.
        if(!FaceParts.Lower)
            return {Sculpt::KeeperFace,V(.027,0,1.632),V(.235,.195,.26)};
        const V Sizes[]={
            V(.222,.182,.253),V(.241,.209,.268),V(.23,.192,.252),V(.242,.202,.263),V(.228,.186,.264),
            V(.226,.193,.244),V(.232,.203,.251),V(.242,.211,.265)
        };
        const int Index=FaceParts.Worker>=0 ? 5+FMath::Clamp(FaceParts.Worker,0,2):int(Fit.Shape);
        const auto& Size=Sizes[Index];
        return {Sculpt::KeeperFace,V(.027+(.235-Size.X)*.31,0,1.632),Size};
    }

    static void portraitEyes(const Look& Fit,const FPanel& Mask,Brush& Face,Brush& Eyes,
                             Brush& Focus,Brush& Brows,const Hinges& FaceParts)
    {
        const bool Worn=Fit.Shape==Cooper || Fit.Shape==Fisher;
        const bool Close=FaceParts.Worker<1;
        const bool Older=FaceParts.Worker==0 || Fit.Shape==Fisher;
        const double EyeY=Mask.Size.Y*(Worn ? .187:.184);
        for (double S:{-1.,1.})
        {
            const double Y=S*EyeY;
            const FRotator Line=Mask.tilt(Y,1.632);
            const V Normal=Line.Vector();
            const V Across=Line.RotateVector(V(0,S,0));
            const V Eye=Mask.at(Y,1.632)+Normal*.0008;
            const double Width=Worn ? .035:.033;
            const double H=(Older ? .0102:Worn ? .0108:.0117)+S*.00024;
            part(Eyes,2,Eye,V(.0121,Width+.004,H+.0026),Umber,Line);
            part(Eyes,2,Eye+Normal*.0008,V(.0122,Width,H),Linen,Line);
            const V Gaze=Eye+Normal*.00652+V(0,0,.00065);
            part(Focus,2,Gaze,V(.0033,.0126,H*.953),Fit.Iris,Line);
            part(Focus,2,Gaze+Normal*.0013,V(.0025,.0073,H*.691),Charcoal,Line);
            if(Close)
                part(Focus,2,Gaze+Normal*.00244+V(0,-.00167,.00175),V(.00128,.00203,.0021),Linen,Line);
            // Two arcs form the upper lid. They turn into the socket at
            // the corners, with the outer lash a little heavier. Both
            // close with the white. The crease above stays in the skin.
            const V Peak=Eye+Normal*.00633+Across*.0018+V(0,0,H*.423);
            const V NearCorner=Eye+Across*(-.437*Width)+Normal*.0027+V(0,0,-.00018);
            const V FarCorner=Eye+Across*(.488*Width)+Normal*.00245+V(0,0,.00155);
            strip(Eyes,2,NearCorner,Peak,.00291,.00275,Umber,Normal,.0041);
            strip(Eyes,2,Peak,FarCorner,.00314,.00334,Charcoal,Normal,.0041);
            if(Close)
            {
                const V Lid=Mask.at(Y,1.6421,.00022);
                strip(Face,2,Mask.at(Y-.011*S,1.639,.0002),Lid,.00261,.00175,Fit.Shade,Normal);
                strip(Face,2,Lid,Mask.at(Y+.014*S,1.639,.0002),.00249,.00187,Fit.Shade,Normal);
                strip(Eyes,2,Eye+Normal*.0047+V(0,0,-H*.39),FarCorner,
                      .00326,.00388,Fit.Skin,Normal,.0037);
                if(Older || Worn)
                    strip(Face,2,Mask.at(Y+.003*S,1.621,-.00033),Mask.at(Y+.018*S,1.623,-.00051),
                          .00213,.00166,Fit.Shade,Normal);
            }

            // The eyebrow is rooted in three points on the actual ridge.
            // Its inner segment can turn up independently during a reply.
            const double Lift=S>0 && Fit.Shape==Courier ? .00142 : 0.;
            const V Start=Mask.at(S*.015,Worn ? 1.649:1.651,.0011);
            const V Root=Mask.at(Y-S*.003,1.654+Lift,.00154);
            const V Arch=Mask.at(Y+S*.011,1.655+Lift,.00107);
            const V End=Mask.at(Y+S*.025,1.649+Lift,.0007);
            Brush& Inside=FaceParts.Inner ? *FaceParts.Inner:Brows;
            strip(Inside,2,Start,Root,.0066,Worn ? .0082:.0066,Fit.Hair,Normal,.0061);
            strip(Brows,2,Root,Arch,.0068,Worn ? .008:.0064,Fit.Hair,Normal,.0083);
            strip(Brows,2,Arch,End,.0057,Worn ? .0059:.0044,Fit.Hair,Normal,.0068);
        }
    }

    static void hairline(const FPanel& Mask,const Look& Fit,Brush& Face,bool Silver)
    {
        // Carry a loose wave below the cap or kerchief. Roots tuck up
        // under the brim. Fit each bend to the forehead and the temples.
        const double S=Silver ? 1.:-1.;
        const double H=Silver ? -.006:.0;
        const V Start=Mask.at(-S*.023,1.709+H,.001);
        const V Bend=Mask.at(S*.022,1.693+H,.003);
        const V Tip=Mask.at(S*.067,1.677+H);
        const V Other=Mask.at(-S*.061,1.689+H,.004);
        const V Down=Mask.at(-S*.079,1.664+H);
        strip(Face,Sculpt::Lock,Start,Bend,.034,.041,Fit.Hair,V(1,0,.21),.032);
        strip(Face,Sculpt::Lock,Bend,Tip,.026,.031,Fit.Hair,V(1,.3*S,.14),.026);
        strip(Face,Sculpt::Lock,Start,Other,.031,.047,Fit.Hair,V(1,-.35*S,.26),.031);
        strip(Face,Sculpt::Lock,Other,Down,.028,.034,Fit.Hair,V(1,-.78*S,0),.022);
        strip(Face,Sculpt::Lock,Start+V(.013,0,.002),Bend+V(.017,0,-.003),
              .007,Silver ? .011:.005,Fit.Streak,V(1,0,.22),.012);
        strip(Face,Sculpt::Lock,Bend+V(.016,0,-.003),Tip+V(.005,0,-.008),
              .006,Silver ? .009:.004,Fit.Streak,V(1,.47*S,.11),.009);
    }

    static void expression(const Look& Fit,const FPanel& Mask,Brush& Face,Brush& Lips,
                           const Hinges& FaceParts)
    {
        const bool Close=FaceParts.Worker<1;
        const double Spread=Fit.Shape==Cooper ? .027:Fit.Shape==Courier ? .024:.025;
        // The thin opening grows down from the stationary upper lip. A
        // separate lower lip moves with the jaw and settles on the seam.
        // A long straight seam would float clear of both cheeks when
        // seen from the side. Bend the outer thirds toward the corners.
        part(Lips,2,Mask.at(0,1.5588,.00155),V(.00523,Spread*.97,.00322),Umber);
        for(double S:{-1.,1.})
        {
            const double Half=S*Spread*.548;
            part(Lips,2,Mask.at(Half,1.5588,.00124),V(.00487,Spread*.77,.00285),Umber,
                 Mask.tilt(Half,1.5588));
            const V Peak=Mask.at(S*.008,1.5617,.00162);
            const V Seam=Mask.at(S*.017,1.5589,.00152);
            const V Edge=Mask.at(S*Spread,1.55943+S*.00047,.00131);
            if(Close)
                strip(Face,2,Mask.at(-.0017*S,1.561,.00157),Peak,.0051,.00392,Fit.Shade,
                      V::ForwardVector,.0049);
            strip(Face,2,Peak,Edge,.00482,.00417,Fit.Shade,V::ForwardVector,.0058);
            Brush& Corner=FaceParts.Corners ? *FaceParts.Corners:Face;
            strip(Corner,2,Seam,Edge,.0041,.00293,Umber,V::ForwardVector,.0043);
            strip(*FaceParts.Lower,2,Mask.at(-S*.001,1.5553,.0014),Mask.at(S*.018,1.5569,.0013),
                  .00532,.00482,Fit.Shade,V::ForwardVector,.0067);
        }
        if(Close)
            part(*FaceParts.Lower,2,Mask.at(0,1.5554,.00323),V(.00273,.017,.00229),Fit.Skin);
    }
}

namespace Watch::SurvivorArt::Wardrobe
{
    void features(const Look& Fit,Brush& Face,Brush& Eyes,Brush& Focus,Brush& Brows,Brush& Lips,
                  Hinges FaceParts)
    {
        using namespace KeeperArt::Detail;
        const FPanel Mask=portrait(Fit,FaceParts);
        Mask.draw(Face,Fit.Skin);
        portraitEyes(Fit,Mask,Face,Eyes,Focus,Brows,FaceParts);
        const bool Beard=FaceParts.Worker<0 && (Fit.Shape==Cooper || Fit.Shape==Fisher);
        for(double S:{-1.,1.})
        {
            part(Face,2,V(.008,S*.494*Mask.Size.Y,1.607),V(.046,.032,.067),Fit.Skin,FRotator(12,S*7,0));
            part(Face,2,V(.012,S*.556*Mask.Size.Y,1.605),V(.025,.01,.04),Fit.Shade,FRotator(15,S*8,0));
            if(S<0 && (Fit.Shape==Courier || Fit.Shape==Linesman))
                part(Face,2,V(.011,-Mask.Size.Y*.537,1.575),V(.011,.009,.016),Gold);
            const double NoseZ=Mask.Centre.Z-.165*Mask.Size.Z;
            part(Face,2,Mask.at(S*.0101,NoseZ-.00063,-.00045),V(.00461,.0076,.00321),Fit.Shade,
                 FRotator(-5,S*19,S*17));
            if(FaceParts.Lower && FaceParts.Worker<1)
            {
                const V Ear(.014,S*Mask.Size.Y*.558,1.606);
                part(Face,2,Ear+V(.001,.001*S,.011),V(.023,.011,.036),Fit.Skin,FRotator(15,S*8,8*S));
                part(Face,2,Mask.at(S*.0139,NoseZ+.0031,-.00168),V(.0057,.0094,.00668),Fit.Skin,
                     Mask.tilt(S*.0139,NoseZ+.0031));
                if(FaceParts.Worker==0 || Fit.Shape==Fisher)
                    strip(Face,2,Mask.at(S*.0197,1.584,-.00025),Mask.at(S*.0276,1.573,-.00046),
                          .0019,.00144,Fit.Shade);
            }
            if(Fit.Shape==Courier || Fit.Shape==Ranger)
            {
                for(int I=0;I<3;++I)
                {
                    const double Y=S*(I==0 ? .033 : I==1 ? .046 : .053)+.003;
                    const double Z=1.606+(I==1 ? .003*S : I==0 ? -.003 : .001)-.002*S;
                    const double Size=I==1 ? .0032 : I==0 ? .0019:.0026;
                    part(Face,2,Mask.at(Y,Z,-.0003),V(.0023,Size,.83*Size),Fit.Shade,Mask.tilt(Y,Z));
                }
            }
            if(Beard)
            {
                // Merge the sideburn into the jaw below the cheekbone.
                // The grain follows the same direction as the hair above.
                const V Side(.049,.084*S,1.582), Jaw(.076,.062*S,1.532);
                strip(Face,Sculpt::Lock,V(.017,.093*S,1.642),Side,.028,.039,Fit.Hair,V(.3,S,0),.023);
                strip(Face,Sculpt::Lock,Side+V(-.014,0,.025),Jaw,.037,.067,Fit.Hair,V(.6,S,0),.038);
                strip(Face,Sculpt::Lock,Jaw+V(-.006,.005*S,.025),V(.081,S*.017,1.495),.049,.069,Fit.Hair);
                strip(Face,Sculpt::Lock,Mask.at(.004*S,1.57,.003),Mask.at(.045*S,1.548,.002),
                    .018,Fit.Shape==Fisher ? .021 : .016,Fit.Shape==Fisher ? Salt : Fit.Hair);
            }
        }
        if(Beard)
        {
            part(Face,Sculpt::HairCap,V(.063,0,1.516),V(.135,.159,Fit.Shape==Fisher ? .12 : .099),
                Fit.Hair,FRotator(0,0,180));
            strip(Face,Sculpt::Lock,V(.109,-.022,1.543),V(.122,-.013,1.498),.013,.012,Fit.Streak);
        }
        if(Fit.Shape==Courier)
            part(Brows,2,Mask.at(-.046,1.654,.0045),V(.0038,.0023,.0076),Fit.Skin,FRotator(0,-16,-12));
        if(Fit.Shape==Ranger)
            part(Face,0,Mask.at(0,1.605,.002),V(.01,.033,.008),Flax,FRotator(14,0,9));
        if(FaceParts.Lower)
        {
            if(Fit.Shape==Courier || FaceParts.Worker==0)
                hairline(Mask,Fit,Face,FaceParts.Worker==0);
            expression(Fit,Mask,Face,Lips,FaceParts);
            return;
        }
        // Kit in the prologue stays on the original two-piece head rig
        // with the alarm pose supplied by the scene.
        for(double S:{-1.,1.})
        {
            const V Outside=Mask.at(S*.024,1.561+S*.0006,.0006);
            strip(Lips,2,Mask.at(0,1.558,.0017),Outside,.0048,.0032,Umber);
            strip(Lips,2,Mask.at(-S*.003,1.56,.0005),Outside,.005,.0044,Fit.Shade);
        }
        part(Lips,2,Mask.at(0,1.555,.0006),V(.005,.039,.005),Fit.Shade);
    }

    void hair(const Look& Fit,Brush& Face,Brush& Braid)
    {
        using namespace KeeperArt::Detail;
        // Locks sweep from a side part instead of radiating from a pole.
        // The nape is deep enough to meet the moving plait through a nod.
        part(Face,Sculpt::HairCap,V(-.018,0,1.663),V(.228,.217,.25),Fit.Hair);
        part(Face,Sculpt::HairCap,V(-.079,0,1.627),V(.123,.185,.18),Fit.Hair,FRotator(18,0,-6));
        for(double S:{-1.,1.})
        {
            strip(Face,Sculpt::Lock,V(.034,S*.075,1.726),V(.009,S*.095,1.612),
                .046,.049,Fit.Hair,V(.15,S,0));
            strip(Face,Sculpt::Lock,V(.057,S*.069,1.714),V(.032,S*.094,1.637),
                .019,.021,Fit.Streak,V(.5,S,0));
            strip(Face,Sculpt::Lock,V(-.049,S*.087,1.667),V(-.071,S*.082,1.557),
                .039,.066,Fit.Hair,V(-.4,S,0));
        }
        if(Fit.Shape!=Linesman && Fit.Shape!=Fisher)
        {
            strip(Face,Sculpt::Lock,V(.076,.038,1.714),V(.083,-.075,1.685),.055,.059,Fit.Hair);
            strip(Face,Sculpt::Lock,V(.091,.032,1.719),V(.091,-.064,1.687),.026,.014,Fit.Streak);
            strip(Face,Sculpt::Lock,V(.083,.025,1.716),V(.071,.08,1.679),.037,.051,Fit.Hair);
        }

        if(Fit.Shape==Courier || Fit.Shape==Ranger)
        {
            const bool Mira=Fit.Shape==Courier;
            const V Tie(-.11,-.06,1.58);
            const V Drop(-.021,-.018,Mira ? -.177 : -.137);
            V Start=Tie;
            for(int I=0;I<5;++I)
            {
                const double Bias=I%2 ? -.012 : .012;
                const V Next=Tie+Drop*((I+1)*.2)+V(Bias,-.004,0);
                const double Thick=.067-.006*I;
                strip(Braid,Sculpt::Lock,Start,Next,Thick,Thick*.93,Fit.Hair,V(0,-1,0),.038);
                strip(Braid,Sculpt::Lock,Start+V(0,-Thick*.39,.008),Next+V(.008,-Thick*.35,0),
                    Thick*.24,Thick*.41,Fit.Streak,V(0,-1,0));
                Start=Next;
            }
            part(Braid,Sculpt::Wrap,Start,V(.048,.048,.026),Mira ? Red : Gold,FRotator(6,9,-11));
            strip(Braid,Sculpt::Lock,Start,Start+V(.016,-.021,-.061),.032,.048,Fit.Hair);
            // Bent felt brim and ticket tucked into the band. The front
            // slopes up a little so amber light can get below the crown.
            const unsigned Felt=Mira ? Hide : Sage;
            part(Face,Sculpt::FeltHat,V(-.006,0,1.774),V(.274,.268,.157),Felt,FRotator(4,0,5));
            part(Face,Sculpt::Wrap,V(-.004,0,1.744),V(.292,.293,.048),Mira ? Brick : Ink,FRotator(4,0,5));
            if(Mira)
            {
                Face.ball(.004f,0,1.717f,.391f,.397f,.038f,Hide,0,4,5);
                Face.ball(.004f,0,1.721f,.383f,.394f,.04f,Hazel,0,4,5);
                Face.box(.115f,-.071f,1.762f,.008f,.05f,.046f,Honey,-32,5,-13);
                Face.box(.119f,-.073f,1.768f,.006f,.038f,.005f,Red,-32,5,-13);
                Face.tube(.121f,-.068f,1.746f,.019f,.019f,.01f,Gold,-32,89);
                strip(Face,Sculpt::Lock,V(.047,-.12,1.738),V(-.085,-.135,1.85),.016,.044,Brick,V(0,-1,0));
            }
            else
            {
                Face.ball(.09f,0,1.719f,.193f,.245f,.035f,Sage,0,-7,5);
                Face.box(.104f,.077f,1.751f,.026f,.043f,.046f,Gold,34,0,37);
            }
        }
        if(Fit.Shape==Cooper)
        {
            part(Face,Sculpt::FeltHat,V(-.018,0,1.764),V(.261,.252,.145),Ink,FRotator(-6,0,2));
            part(Face,Sculpt::Wrap,V(0,0,1.729),V(.27,.265,.046),Hide,FRotator(-3,0,2));
            Face.ball(.084f,0,1.692f,.188f,.248f,.033f,Ink,0,-6);
            for(float S:{-1.f,1.f})
            {
                Face.tube(.115f,S*.049f,1.734f,.084f,.084f,.042f,Bronze,21*S,95);
                Face.tube(.133f,S*.056f,1.733f,.069f,.069f,.012f,Graphite,21*S,95);
                Face.tube(.14f,S*.058f,1.733f,.058f,.058f,.006f,Teal,21*S,95);
                Face.box(.144f,S*.058f,1.748f,.004f,.033f,.006f,Flax,21*S,0,18);
            }
        }
        if(Fit.Shape==Linesman)
        {
            part(Face,Sculpt::HairCap,V(-.112,0,1.758),V(.17,.178,.159),Fit.Hair,FRotator(-23,0,-12));
            part(Face,Sculpt::Wrap,V(-.073,0,1.738),V(.10,.144,.095),Brick,FRotator(37,0,5));
            part(Face,Sculpt::Wrap,V(-.005,0,1.706),V(.252,.27,.066),Brick,FRotator(9,-5,-6));
            strip(Face,Sculpt::Lock,V(.079,.042,1.762),V(-.112,.077,1.797),
                .052,.051,Fit.Hair,V(.1,1,1));
            strip(Face,Sculpt::Lock,V(.077,-.058,1.765),V(-.156,-.038,1.794),
                .038,.057,Fit.Hair,V(.1,-1,1));
            Face.box(.077f,-.098f,1.705f,.024f,.037f,.036f,Honey,-51,0,37);
        }
        if(Fit.Shape==Fisher)
        {
            part(Face,Sculpt::HairCap,V(-.034,0,1.752),V(.288,.262,.181),Ink,FRotator(14,0,-8));
            part(Face,Sculpt::Wrap,V(-.001,0,1.715),V(.273,.259,.087),Pine,FRotator(5,0,-5));
            Face.box(.109f,.074f,1.72f,.015f,.046f,.045f,Honey,33,-8,39);
            Face.box(.116f,.08f,1.722f,.012f,.02f,.019f,Red,33,-8,39);
        }
    }

    void coat(const Look& Fit,Brush& Chest,Brush& Hips,Brush& Tail)
    {
        using namespace KeeperArt::Detail;
        const bool Mira=Fit.Shape==Courier;
        const double Width=Mira ? .431 : Fit.Shape==Fisher ? .512 : .486;
        const FPanel Cloth{Sculpt::KeeperCoat,V(.001,0,1.22),V(.299,Width,.498)};
        Cloth.draw(Chest,Fit.Wool);
        part(Chest,Sculpt::Smock,V(.013,0,1.474),V(.144,.139,.201),Fit.Skin,FRotator(-6,0,0));
        Cloth.tape(Chest,V(0,0,1.063),V(0,0,1.375),5,.025,Fit.Seam);
        for(int I=0;I<5;++I)
            part(Chest,2,Cloth.at(.004,1.086+.065*I,.01),V(.018,.018,.018),Gold);
        for(double S:{-1.,1.})
        {
            const V Collar=Cloth.at(.108*S,1.372);
            const V Fold=Cloth.at(.044*S,1.277);
            strip(Chest,Sculpt::HoodTail,Collar,Fold,.034,.097,Fit.Seam,V(1,.52*S,0));
            // Split winter coat, with a cutaway front over the belt.
            const double Length=Mira ? .326 : .195;
            const V From(0,.091*S,1.006);
            const V To(-.018,.106*S,1.006-Length);
            strip(Hips,Sculpt::HoodTail,From,To,.315,.236,Fit.Wool);
            strip(Hips,Sculpt::HoodTail,From+V(-.081,0,.006),To-V(.049,0,.043),.163,.237,Fit.Seam,V(-1,0,0));
            part(Hips,Sculpt::Pack,V(.117,.111*S,.889),V(.076,.135,.139),Fit.Seam,FRotator(-4,14*S,-4*S));
            part(Hips,2,V(.155,.117*S,.886),V(.016,.021,.021),Bronze);
        }
        part(Hips,Sculpt::Wrap,V(0,0,.924),V(.309,Width*.91,.197),Fit.Wool);
        part(Hips,Sculpt::Wrap,V(.002,0,1),V(.331,Width*.973,.112),Hide);
        Hips.box(.161f,-.029f,1.002f,.034f,.095f,.067f,Gold,-5);
        Hips.box(.179f,-.029f,1.002f,.009f,.067f,.038f,Hide,-5);
        Hips.box(.186f,-.016f,1.002f,.009f,.053f,.007f,Gold,-5);
        part(Hips,Sculpt::Pack,V(.102,.179,.972),V(.125,.151,.154),Hazel,FRotator(0,35,6));
        Hips.ball(.152f,.211f,.973f,.024f,.026f,.026f,Gold);
        // Fitted shoulder belt. The brass slider rides above the strap.
        Cloth.tape(Chest,V(0,.166,1.388),V(0,-.138,1.046),8,.045,Hide);
        const V Hook=Cloth.at(.08,1.291,.014);
        part(Chest,0,Hook,V(.024,.063,.053),Gold,FRotator(0,14,-42));
        part(Chest,0,Hook+V(.013,.003,0),V(.011,.04,.03),Hide,FRotator(0,14,-42));
        part(Chest,Sculpt::Wrap,V(.009,0,1.438),V(.305,.36,.133),Fit.Scarf,FRotator(5,4,-7));
        part(Chest,Sculpt::Wrap,V(.024,0,1.402),V(.299,.333,.091),Fit.Scarf,FRotator(-11,1,11));
        part(Chest,Sculpt::Wrap,V(.118,-.108,1.398),V(.107,.097,.103),Fit.Scarf,FRotator(15,7,-33));
        Chest.box(.168f,-.113f,1.397f,.021f,.054f,.054f,Gold,-18,0,45);
        Chest.box(.18f,-.117f,1.397f,.009f,.032f,.032f,Pine,-18,0,45);
        strip(Tail,Sculpt::HoodTail,V(.12,-.11,1.397),V(.148,-.139,1.188),.049,.089,Fit.Scarf);
        strip(Tail,Sculpt::HoodTail,V(.117,-.11,1.392),V(.152,-.083,1.233),.041,.053,Fit.Scarf);
        Tail.box(.156f,-.136f,1.211f,.014f,.059f,.012f,Honey,-11,-4,6);

        if(Mira)
        {
            // A spool of the same red thread kept with Ivo's receipt.
            Hips.tube(.088f,-.199f,.947f,.081f,.081f,.102f,Red,0,7,-14);
            for(float S:{-1.f,1.f})
                Hips.tube(.088f-S*.007f,-.199f-S*.013f,.947f+S*.052f,.096f,.096f,.016f,Sand,0,7,-14);
            Hips.box(.099f,-.195f,1.015f,.038f,.072f,.075f,Hide,-33,0,-11);
            part(Chest,Sculpt::Pack,V(-.162,.043,1.2),V(.161,.278,.299),Hide,FRotator(0,180,13));
            Chest.ball(-.24f,.053f,1.222f,.025f,.032f,.026f,Gold);
            return;
        }

        // The carry straps wrap the pack onto the bedroll. Small kit hung
        // below the runner differentiates players even from behind.
        const FPanel Bag{Sculpt::Pack,V(-.194,0,1.205),V(.193,.386,.347),-1.};
        Bag.draw(Chest,Fit.Seam==Ink ? Sage : Fit.Seam);
        part(Chest,Sculpt::Roll,V(-.204,0,1.388),V(.154,.154,.461),Flax,FRotator(0,1,90));
        for(double S:{-1.,1.})
        {
            const double Y=.117*S;
            Bag.tape(Chest,V(0,Y,1.08),V(0,Y,1.343),5,.033,Hide);
            const V Catch=Bag.at(Y,1.237,.009);
            part(Chest,0,Catch,V(.022,.045,.049),Gold,FRotator(0,-17*S,0));
            part(Chest,0,Catch+V(-.011,.003*S,0),V(.01,.027,.029),Hide,FRotator(0,-17*S,0));
            part(Chest,3,V(-.204,Y,1.388),V(.158,.158,.031),Hide,FRotator(0,1,90));
            part(Chest,Sculpt::WristCuff,V(-.204,Y,1.388),V(.178,.178,.039),Hide,FRotator(0,1,90));
            part(Chest,3,V(-.204,.229*S,1.388),V(.074,.074,.007),Hazel,FRotator(0,0,90));
        }
        part(Chest,Sculpt::Pack,V(-.284,-.03,1.123),V(.084,.159,.13),Fit.Wool,FRotator(2,172,4));
        const V Kit(-.278,.142,1.135);
        if(Fit.Shape==Cooper)
        {
            strip(Chest,3,Kit-V(0,0,.143),Kit+V(0,0,.096),.034,.034,Hazel);
            part(Chest,3,Kit+V(0,0,.073),V(.081,.081,.174),Hide,FRotator(0,0,90));
        }
        else if(Fit.Shape==Linesman)
        {
            for(int I=0;I<3;++I)
                part(Chest,Sculpt::Wrap,Kit-V(.018*I,0,0),V(.159,.159,.045),I==1 ? Red : Bronze,FRotator(90,0,0));
            strip(Chest,0,Kit-V(.053,0,.092),Kit-V(.053,0,-.091),.019,.035,Hide);
        }
        else if(Fit.Shape==Fisher)
        {
            for(int I=0;I<3;++I)
            {
                const V Cork=Kit+V(-.024,.035*I-.034,.041-.043*I);
                strip(Chest,3,Cork,Cork+V(0,0,.079),.007,.007,Flax);
                part(Chest,2,Cork,V(.047,.042,.067),I==1 ? Brick : Honey);
            }
        }
        else
        {
            part(Chest,2,Kit,V(.101,.106,.164),Gunmetal,FRotator(0,0,9));
            part(Chest,3,Kit+V(0,.014,.082),V(.048,.048,.038),Bronze,FRotator(0,0,9));
            part(Chest,3,Kit,V(.105,.109,.043),Hazel,FRotator(0,0,9));
        }
    }
}

namespace Watch::KeeperArt
{
    void limbs(const SurvivorArt::Wardrobe::Look& Fit,Brush* Parts,bool Militia)
    {
        using namespace Detail;
        using namespace SurvivorArt::Wardrobe;
        namespace Rig=Villager;
        const FRotator Down(0,0,180);
        for(int I=0;I<2;++I)
        {
            const double S=I ? 1. : -1.;
            Brush& Thigh=Parts[Rig::ThighL+I];
            Brush& Shin=Parts[Rig::ShinL+I];
            Brush& Boot=Parts[Rig::BootL+I];
            Brush& Arm=Parts[Rig::ArmL+I];
            Brush& Sleeve=Parts[Rig::SleeveL+I];
            Brush& Palm=Parts[Rig::HandL+I];
            Brush& Digits=Parts[Rig::FingersL+I];

            // Preserve the negative Z limb convention of the IK chain.
            // The two original sole pads meet the floor at local -8 cm.
            part(Thigh,Sculpt::Trouser,V(0,0,-.204),V(.197,.182,.516),Ink,Down);
            part(Thigh,Sculpt::WristCuff,V(0,0,-.356),V(.163,.158,.052),Fit.Seam,FRotator(-4,0,5*S));
            if(!I || Militia)
            {
                part(Thigh,Sculpt::Pack,V(.052,0,-.407),V(.09,.134,.154),Hide);
                part(Thigh,0,V(.094,0,-.402),V(.012,.057,.062),Gunmetal,FRotator(0,0,43));
            }
            part(Shin,Sculpt::Trouser,V(0,0,-.124),V(.154,.142,.358),Ink,Down);
            part(Shin,Sculpt::Smock,V(0,0,-.253),V(.141,.133,.343),Hide,Down);
            part(Shin,Sculpt::WristCuff,V(0,0,-.127),V(.155,.151,.061),Hazel,FRotator(-4,0,5*S));
            part(Shin,Sculpt::WristCuff,V(.003,0,-.329),V(.138,.121,.046),Hazel,FRotator(6,0,7*S));
            part(Shin,2,V(.061,.021*S,-.328),V(.022,.023,.021),Gold);
            for(int Lace=0;Lace<3;++Lace)
                part(Shin,0,V(.059,0,-.19-.034*Lace),V(.014,.056,.011),Bronze,FRotator(0,0,(Lace==1 ? -15 : 15)*S));
            part(Boot,Sculpt::FieldBoot,V(.061,0,.012),V(.302,.144,.17),Hide);
            Boot.box(-.018f,0,-.054f,.126f,.126f,.05f,Charcoal);
            Boot.box(.083f,0,-.061f,.225f,.132f,.038f,Ink);

            const unsigned Cuff=Militia ? Hide : Fit.Seam;
            part(Arm,Sculpt::Smock,V(0,0,-.135),V(.182,.175,.419),Fit.Wool,Down);
            part(Arm,Sculpt::WristCuff,V(0,0,-.242),V(.148,.143,.057),Fit.Seam,FRotator(5,0,4*S));
            part(Arm,Sculpt::WristCuff,V(0,0,-.307),V(.136,.134,.121),Cuff,Down);
            strip(Arm,Sculpt::HoodTail,V(0,.068*S,-.057),V(.012,.057*S,-.194),.036,.102,Fit.Seam,V(0,S,0));
            for(int Stripe=0;Stripe<2;++Stripe)
                part(Arm,0,V(.009,.08*S,-.106-.029*Stripe),V(.061,.012,.014),Honey,FRotator(6,7*S,S*4));
            part(Sleeve,Sculpt::Forearm,V(0,0,-.135),V(.134,.131,.347),Cuff,Down);
            part(Sleeve,Sculpt::WristCuff,V(0,0,-.242),V(.119,.118,.086),Fit.Wool,Down);
            part(Sleeve,Sculpt::WristCuff,V(0,0,-.214),V(.124,.123,.027),Fit.Scarf,Down);
            if(I && !Militia)
            {
                for(double Z:{-.236,-.247,-.257})
                    part(Sleeve,3,V(0,0,Z),V(.127,.126,.012),Red,FRotator(3,0,0));
                Sleeve.ball(.063f,.013f,-.251f,.025f,.029f,.028f,Red);
                strip(Sleeve,Sculpt::HoodTail,V(.062,.013,-.25),V(.069,.007,-.207),.014,.021,Red);
                Sleeve.ball(.071f,.01f,-.211f,.015f,.018f,.021f,Gold);
            }
            // The thumb is independent of the curling fingers, so the
            // moving knuckle line can point, wave and return to the grip.
            const unsigned Glove=Militia ? Hide : Fit.Skin;
            part(Palm,Sculpt::GlovePalm,V(0,0,0),V(.074,.099,.119),Glove,FRotator(0,180,0));
            strip(Palm,Sculpt::ThumbWeb,V(.01,-.023*S,-.017),V(.027,-.051*S,.035),
                .045,.039,Glove,V(0,-S,0));
            strip(Palm,Sculpt::FingerPad,V(.025,-.05*S,.026),V(.036,-.054*S,.057),
                .024,.023,Glove,V(0,-S,0));
            if(Militia) part(Palm,0,V(-.032,0,.003),V(.016,.067,.056),Graphite);
            for(int Digit=0;Digit<4;++Digit)
            {
                const double Y=(Digit-1.5)*.0205*S;
                const double Length=Digit==3 ? .051 : Digit==1 ? .076 : .064;
                const V Tip(.006,1.16*Y,.87*Length);
                const V Root(.002,Y,-.012);
                const V Bend(.008,1.1*Y,.42*Length);
                strip(Digits,Sculpt::Finger,Root,Bend,.022,.021,Glove,V(-1,0,0),.007);
                strip(Digits,Sculpt::FingerPad,Bend,Tip,.02,.019,Glove,V(-1,0,0),.006);
            }
        }
    }

    void willow(Brush& Thigh,Brush& Shank)
    {
        using namespace Detail;
        using namespace SurvivorArt::Wardrobe;
        // The leg his mother made. A willow socket, two burnished copper
        // stays, a hinged shoe and a blue strap threaded through the buckle.
        // Only the trouser follows the changing reach. The carved piece
        // keeps its actual length as he leans into the drawknife.
        constexpr unsigned Timber=0x58372e, Copper=0xce8e43, Edge=0xa26a32;
        constexpr unsigned Blue=0x297aaf, Thread=0xa9cbd8;
        part(Thigh,Sculpt::Trouser,V(0,0,.46),V(.201,.173,1.183),Ink);
        part(Thigh,Sculpt::WristCuff,V(0,0,.907),V(.172,.167,.196),Graphite);
        part(Shank,Sculpt::Smock,V(0,0,.335),V(.153,.151,.197),Timber,FRotator(0,0,180));
        part(Shank,Sculpt::Bandage,V(0,0,.384),V(.16,.159,.041),Hide);
        part(Shank,Sculpt::Bandage,V(0,0,.307),V(.161,.158,.061),Blue);
        part(Shank,0,V(.074,-.019,.309),V(.019,.072,.046),Copper,FRotator(0,-14,0));
        part(Shank,0,V(.082,-.021,.309),V(.011,.047,.029),Blue,FRotator(0,-14,0));
        part(Shank,0,V(.089,-.017,.309),V(.007,.033,.005),Copper,FRotator(0,-14,0));
        for(int I=0;I<3;++I)
            part(Shank,0,V(.071,.025+.009*I,.326),V(.005,.005,.005),Thread);
        part(Shank,3,V(0,0,.164),V(.071,.078,.242),Copper);
        part(Shank,3,V(0,0,.244),V(.106,.111,.043),Edge);
        part(Shank,3,V(0,0,.046),V(.091,.094,.056),Timber);
        part(Shank,3,V(0,0,.067),V(.096,.097,.019),Copper);
        for(double Side:{-1.,1.})
        {
            strip(Shank,0,V(.011,.042*Side,.047),V(0,.063*Side,.27),.032,.012,Edge);
            part(Shank,3,V(.007,.049*Side,.034),V(.029,.029,.021),Copper,FRotator(0,0,90));
            part(Shank,2,V(.008,.061*Side,.034),V(.011,.005,.011),Gunmetal);
        }
    }

    void worker(Brush* Parts,int Who)
    {
        using namespace Detail;
        using namespace SurvivorArt::Wardrobe;
        namespace Shop=TownLife;
        const bool Ada=Who==Shop::Ada, Jo=Who==Shop::Jo;
        const Look Fit{Ada || Jo ? Linesman : Cooper, Shop::Detail::Skin[Who], Shop::Detail::Shade[Who],
            Ada ? Gunmetal : Jo ? Charcoal : Hazel, Salt, Shop::Detail::Wool[Who], Ink,
            Shop::Detail::Scarf[Who], Teal};
        Brush& Face=Parts[Shop::Head];
        Brush& Eyes=Parts[Shop::Eyes];
        Brush& Body=Parts[Shop::Coat];
        Brush& Legs=Parts[Shop::Legs];
        features(Fit,Face,Eyes,Parts[Shop::Focus],Parts[Shop::Brows],Parts[Shop::Mouth],
                 {&Parts[Shop::LowerLip],nullptr,nullptr,Who});
        if(!Ada)
            for(double S:{-1.,1.})
                strip(Face,Sculpt::Lock,V(.036,S*.081,1.728),V(.013,S*.099,1.625),
                      .044,.054,Fit.Hair,V(.25,S,0));
        for(int Index:{Shop::Head,Shop::Eyes,Shop::Focus,Shop::Brows,Shop::Mouth,Shop::LowerLip})
            for(auto& Item:Parts[Index].pieces) Item.z-=1.632f;
        part(Face,Sculpt::HairCap,V(-.02,0,.036),V(.239,.224,.237),Fit.Hair);
        if(Ada)
        {
            // A close brick kerchief, tucked on the right to keep the
            // trailing ends off the shuttle and the net on her lap.
            part(Face,Sculpt::HairCap,V(-.026,0,.064),V(.258,.249,.21),Brick,FRotator(13,0,-8));
            part(Face,Sculpt::Wrap,V(-.012,0,.054),V(.267,.263,.063),Brick,FRotator(12,0,4));
            part(Face,Sculpt::Wrap,V(-.129,.071,-.078),V(.089,.094,.099),Brick);
            strip(Face,Sculpt::HoodTail,V(-.129,.071,-.078),V(-.144,.152,-.223),.05,.096,Brick);
            strip(Face,Sculpt::HoodTail,V(-.129,.071,-.078),V(-.166,.065,-.191),.043,.081,Brick);
            for(double S:{-1.,1.})
            {
                strip(Face,Sculpt::Lock,V(.034,S*.069,.107),V(.014,S*.093,-.013),
                      .047,.05,Fit.Hair,V(.26,S,0));
                strip(Face,Sculpt::Lock,V(.055,S*.072,.074),V(.032,S*.098,.002),
                      .022,.018,Salt,V(.24,S,0));
            }
        }
        else if(Jo)
        {
            part(Face,Sculpt::HairCap,V(-.117,0,.128),V(.168,.179,.169),Fit.Hair);
            part(Face,Sculpt::Wrap,V(-.014,0,.082),V(.253,.268,.081),Linen,FRotator(7,0,-4));
            part(Face,Sculpt::Wrap,V(.034,.118,.096),V(.091,.068,.063),Red);
        }
        else
        {
            part(Face,Sculpt::FeltHat,V(.001,0,.129),V(.259,.259,.143),Ink);
            Face.ball(.048f,0,.076f,.302f,.307f,.037f,Ink,0,-4);
            strip(Face,Sculpt::Lock,V(.088,0,-.075),V(.066,0,-.181),.12,.164,Hazel);
            for(double S:{-1.,1.})
            {
                strip(Face,Sculpt::Lock,V(.052,.082*S,-.021),V(.077,.035*S,-.141),.064,.081,Hazel);
                strip(Face,Sculpt::Lock,V(.135,.004*S,-.061),V(.126,.064*S,-.088),.029,.032,Salt);
            }
        }
        const FPanel Cloth{Sculpt::KeeperCoat,V(0,0,.246),V(.311,.478,.594)};
        Cloth.draw(Body,Fit.Wool);
        part(Body,Sculpt::Smock,V(.017,0,.547),V(.148,.142,.204),Fit.Skin,FRotator(-5,0,0));
        part(Body,Sculpt::Wrap,V(.021,0,.51),V(.27,.326,.113),Fit.Scarf,FRotator(-7,0,6));
        strip(Body,Sculpt::HoodTail,V(.1,.06,.488),V(.126,.099,.362),.049,.078,Fit.Scarf);
        part(Body,Sculpt::Wrap,V(.019,0,.027),V(.285,.399,.264),Fit.Wool);
        if(Ada)
        {
            for(int I=0;I<4;++I)
                part(Body,2,Cloth.at(.021,.151+I*.075,.006),V(.019,.022,.022),Gold);
            part(Body,0,Cloth.at(-.102,.36,.004),V(.019,.082,.041),Teal,Cloth.tilt(-.102,.36));
            part(Body,2,Cloth.at(-.106,.335,.011),V(.021,.033,.035),Gold);
            Legs.tube(0,0,.194f,.346f,.346f,.374f,Hide);
            Legs.tube(0,0,.354f,.376f,.376f,.055f,Ink);
        }
        else
        {
            strip(Body,Sculpt::HoodTail,V(.161,0,.398),V(.169,0,-.123),.074,.324,Fit.Scarf);
            part(Body,Sculpt::Pack,V(.188,-.058,.285),V(.051,.106,.119),Jo ? Red : Hazel);
        }
        for(int I=0;I<2;++I)
        {
            const double S=I ? 1. : -1.;
            if(Ada)
            {
                const double Y=S*.086;
                strip(Legs,Sculpt::Trouser,V(-.057,Y,.457),V(.401,Y,.45),.177,.179,Ink,V(0,0,1));
                strip(Legs,Sculpt::Trouser,V(.333,Y,.488),V(.285,Y,.082),.154,.147,Ink);
                part(Legs,Sculpt::Smock,V(.29,Y,.176),V(.153,.148,.267),Hide,FRotator(0,0,180));
                part(Legs,Sculpt::FieldBoot,V(.336,Y,.083),V(.254,.147,.165),Hide);
                part(Legs,Sculpt::WristCuff,V(.29,Y,.235),V(.156,.15,.046),Hazel);
            }
            else
            {
                if(Who==Shop::Bram && I==0)
                {
                    const V Ankle=Shop::Detail::willowAnkle();
                    part(Legs,Sculpt::FieldBoot,Ankle+V(.045,-.007,-.008),V(.288,.151,.164),
                         Hide,FRotator(0,-9,0));
                    part(Legs,3,Ankle,V(.059,.059,.129),0xa26a32,FRotator(0,0,90));
                }
                else
                {
                    part(Legs,Sculpt::Trouser,V(0,.104*S,.505),V(.205,.184,.921),Ink,FRotator(0,0,180));
                    part(Legs,Sculpt::FieldBoot,V(.046,.104*S,.083),V(.289,.16,.164),Hide);
                }
                strip(Body,0,V(.162,.089*S,.327),V(.064,.14*S,.502),.033,.046,Fit.Scarf);
            }
            // Local Z is the shoulder-to-elbow or elbow-to-wrist distance.
            // Keep the transverse dimensions in metres through each bend.
            part(Parts[Shop::UpperL+I],Sculpt::Smock,V(0,0,.438),V(.171,.169,1.318),Fit.Wool);
            part(Parts[Shop::UpperL+I],Sculpt::WristCuff,V(0,0,.836),V(.152,.153,.256),Fit.Scarf);
            part(Parts[Shop::LowerL+I],Sculpt::Forearm,V(0,0,.427),V(.136,.138,1.143),Jo ? Fit.Skin : Fit.Wool);
            part(Parts[Shop::LowerL+I],Sculpt::WristCuff,V(0,0,.768),V(.126,.128,.246),Fit.Scarf);
            if(Who==Shop::Bram && I==0)
                part(Parts[Shop::LowerL],3,V(0,0,.768),V(.126,.13,.065),0x297aaf);
            Brush& Palm=Parts[Shop::PalmL+I];
            const unsigned Glove=Who==Shop::Bram ? Hide : Fit.Skin;
            part(Palm,Sculpt::GlovePalm,V(0,0,0),V(.097,.099,.113),Glove,FRotator(0,180,0));
            strip(Palm,Sculpt::ThumbWeb,V(.012,-.027*S,-.009),V(.029,-.048*S,.044),.046,.043,Glove);
            for(int Digit=0;Digit<(Ada ? 4 : 2);++Digit)
            {
                const double Z=.031-(Ada ? .02 : .033)*Digit;
                strip(Palm,Sculpt::FingerPad,V(.031,-.039*S,Z),V(.046,.03*S,Z-.01),
                    .024,Ada ? .021 : .034,Glove);
            }
        }
    }
}
