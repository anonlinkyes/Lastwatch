#pragma once

#include "CoreMinimal.h"
#include "SurvivorArt.h"
#include "Valley.h"
#include "PortraitMotion.h"

// Local scene detail. Only Ada occupies an interaction site. The two workers
// are behind the existing yard rail, at the very tools heard in WorldFoley.
namespace Watch::TownLife
{
    enum Worker { Ada, Jo, Bram, Workers };
    enum Bone { Legs, Coat, Head, Eyes, UpperL, UpperR, LowerL, LowerR, PalmL, PalmR, Tool,
                Focus, Brows, Mouth, LowerLip, Bones };
    enum Extra { FishSign=int(Workers)*int(Bones), Fly, CookBlind, ShopBlind, Bucket, Bag, Chalk, WillowThigh, WillowShank, Count };
    constexpr int first(int Who) { return Who*Bones; }

    namespace Detail
    {
        namespace Dye=SurvivorArt::Wardrobe;
        constexpr unsigned Skin[]={0xbe7753,0x995b40,0xda9369};
        constexpr unsigned Shade[]={0x964834,0x714237,0xb96c4d};
        constexpr unsigned Wool[]={Dye::Pine,Dye::Brick,Dye::Sage};
        constexpr unsigned Scarf[]={Dye::Gold,Dye::Linen,Dye::Hide};

        inline FVector willowAnkle() { return FVector(.11,-.248,.091); }
        constexpr double WillowLength=.426;

        inline void worker(Brush* B,int Who)
        {
            using namespace Dye;
            KeeperArt::worker(B,Who);
            auto& Work=B[Tool];
            if(Who==Jo)
            {
                // A second wooden spoon, set against the back of the pot.
                Work.tube(0,0,-.124f,.028f,.028f,.46f,Hide);
                Work.ball(0,0,-.308f,.087f,.041f,.131f,Hazel);
                B[PalmR].tube(.061f,0,.027f,.186f,.186f,.068f,Pine);
                B[PalmR].tube(.061f,0,.064f,.193f,.193f,.022f,Linen);
                B[PalmR].ball(.061f,0,.074f,.173f,.173f,.018f,Bronze);
            }
            else if(Who==Bram)
            {
                // Drawknife with two handles, spanning the gate timber.
                Work.box(0,0,0,.086f,.36f,.025f,Gunmetal);
                for(float S:{-1.f,1.f})
                {
                    Work.tube(0,S*.161f,.041f,.032f,.032f,.099f,Gunmetal);
                    Work.tube(0,S*.219f,.086f,.043f,.043f,.148f,Hide,0,0,90);
                }
            }
            else
            {
                // Diamond mesh and corks across her lap, a red shuttle
                // that passes under the outer selvage in her right hand.
                for(int I=0;I<5;++I)
                {
                    float Y=(I-2)*.059f;
                    for(float S:{-1.f,1.f}) Work.tube(0,Y,-.082f,.007f,.007f,.206f,Flax,0,-13,S*19);
                    Work.ball(.005f,Y,0,.037f,.047f,.036f,I==2 ? Brick : Gold);
                }
                Work.tube(0,0,0,.016f,.016f,.376f,Flax,0,0,90);
                Work.tube(-.04f,0,-.176f,.015f,.015f,.376f,Flax,0,0,90);
                B[PalmR].ball(0,-.034f,0,.025f,.193f,.026f,Red,0,0,14);
                B[PalmR].ball(0,-.105f,.018f,.036f,.043f,.043f,Flax);
            }
        }
    }

    inline void build(Brush* B)
    {
        using namespace SurvivorArt::Wardrobe;
        for(int Who=0; Who<Workers; ++Who) Detail::worker(B+first(Who),Who);
        KeeperArt::willow(B[WillowThigh],B[WillowShank]);
        // Repeated bell-shaped floats identify Ada's stall from the road.
        Brush& Sign=B[FishSign];
        Sign.tube(.045f,-.756f,.948f,.052f,.052f,1.896f,Hide);
        Sign.box(.047f,-.755f,1.631f,.075f,.59f,.312f,Pine,0,0,-6);
        Sign.ball(.097f,-.718f,1.631f,.036f,.306f,.153f,Linen,0,0,-6);
        Sign.box(.097f,-.9f,1.622f,.031f,.113f,.113f,Linen,0,0,39);
        Sign.ball(.115f,-.626f,1.649f,.022f,.027f,.027f,Ink);
        for (int I=0;I<3;++I)
            Sign.ball(.106f,-.752f,1.39f-.091f*I,.088f,.085f,.094f,I==1 ? Linen : Brick);
        // The upper seam is the fixed edge while the canvas drops.
        // Overlap the angled strips like bellows so there are no holes
        // when seen sideways. One short repair is lit from behind.
        for(int Group:{Fly,CookBlind,ShopBlind})
        {
            const bool Tent=Group==Fly, Mill=Group==ShopBlind;
            const int Width=Tent ? 5 : 7;
            const float Panel=Tent ? .304f : .68f;
            const float Drop=Tent ? .956f : 1.836f;
            const unsigned Dye=Mill ? Pine : Sage;
            const float S=Mill ? -1.f:1.f;
            const float Size=Tent ? .51f:1.f;
            Brush& Cover=B[Group];
            for(int I=0;I<Width;++I)
            {
                const float U=float(I-Width/2)*Panel;
                const float H=Drop*(1.f+.012f*((I+Group)%3));
                const float Fold=(I%2 ? 1.f:-1.f)*S;
                Cover.box(.009f*(I%2),U,-.5f*H,.049f,Panel*1.036f,H,I==1 ? Flax:Dye,Fold*8.f);
            }
            Cover.box(.059f,0,-Drop,.097f,Width*Panel,.071f,Hide);
            Cover.box(.068f,0,-.89f*Drop,.055f,Width*Panel,.074f,Mill ? Flax:Brick);
            const float Split=-.5f*Panel*S;
            Cover.box(.068f,Split,-.464f*Drop,.045f,.032f*Size,.532f*Drop,Honey,0,0,0,true);
            Cover.box(.085f,Split-.056f*S*Size,-.454f*Drop,.049f,.09f*Size,.712f*Drop,Hide);
            for(float End:{-1.f,1.f})
            {
                const float Z=-(.431f+.158f*End)*Drop;
                Cover.box(.104f,Split+.014f*S*Size,Z,.058f,.318f*Size,.062f*Size,Brick);
                Cover.box(.116f,Split+.117f*S*Size,Z,.057f,.067f*Size,.088f*Size,Bronze);
            }
            // A flour sack protects the cook's stove. A strip of blue
            // thread from the repair bench marks the carpenter's side.
            const float Patch=Panel*S*(Tent ? 1.18f:1.694f);
            Cover.box(.058f,Patch,-.547f*Drop,.062f,.911f*Size,.537f*Size,Tent ? Brick:Flax,0,0,6*S);
            Cover.box(.092f,Patch,-.604f*Drop,.035f,.853f*Size,.088f*Size,Mill ? 0x297aaf:Tent ? Linen:Brick,0,0,6*S);
            for(int I=0;I<3;++I)
                Cover.box(.099f,Patch+S*(I*.139f-.235f)*Size,(-.782f-I*.015f)*Size,.028f,
                          .032f*Size,.137f*Size,Hide,0,0,-16*S);
            Cover.box(.092f,Patch+.306f*S*Size,-1.247f*Size,.024f,.031f*Size,.144f*Size,Hide,0,0,16*S);
        }
        auto& Pail=B[Bucket];
        // Camp gifts share a short upturned stool. Keep the water and
        // bandages clear of the firepit and visible over the cookpot.
        for (auto* Load:{&Pail,&B[Bag]})
        {
            Load->tube(0,0,-.147f,.442f,.442f,.287f,Hide);
            Load->tube(0,0,-.022f,.478f,.478f,.046f,Flax);
            Load->tube(0,0,-.222f,.456f,.456f,.052f,Gunmetal);
        }
        Pail.tube(0,0,.18f,.36f,.36f,.338f,Pine);
        Pail.tube(0,0,.343f,.378f,.378f,.049f,Flax);
        Pail.tube(0,0,.372f,.34f,.34f,.009f,Teal);
        Pail.tube(0,0,.121f,.369f,.369f,.049f,Brick);
        for(float S:{-1.f,1.f}) Pail.tube(0,S*.18f,.41f,.017f,.017f,.29f,Gunmetal);
        Pail.tube(0,0,.555f,.037f,.037f,.387f,Hide,0,0,90);
        auto& Pack=B[Bag];
        Pack.box(0,0,.183f,.248f,.452f,.349f,Hide);
        Pack.box(.056f,0,.186f,.178f,.426f,.278f,Linen);
        for(float S:{-1.f,1.f}) Pack.tube(0,S*.155f,.346f,.097f,.097f,.219f,Brick);
        Pack.tube(.121f,0,.403f,.083f,.083f,.457f,Linen,0,0,90);
        Pack.box(.15f,0,.18f,.022f,.145f,.145f,Brick,0,0,45);
        Pack.ball(.168f,0,.18f,.021f,.063f,.063f,Linen);
        auto& Message=B[Chalk];
        // Reserve keeps the camp obstacle. The discarded notice and the
        // bare tent skids make its existing footprint legible to players.
        Message.box(0,0,.041f,.961f,1.51f,.078f,Hide);
        for(float S:{-1.f,1.f})
            Message.box(0,S*.837f,.113f,.105f,.759f,.089f,Hide,0,0,8*S);
        Message.box(.1f,0,.487f,.073f,.908f,.623f,Ink,0,-13);
        Message.box(-.067f,0,.432f,.061f,.129f,.793f,Hide,0,16);
        // Follow the slope of the board. Leave a ragged line ending, a
        // broken chalk stub and the same cork colours as Ada's net.
        for(int I=0;I<4;++I)
        {
            float Z=.676f-I*.102f;
            float X=.146f+.231f*(Z-.487f);
            Message.ball(X,.203f,Z,.018f,.323f,.021f,Flax,0,-13,2*I-3);
            Message.ball(X,I==3 ? -.05f : -.127f,Z,.017f,I==3 ? .13f : .279f,.023f,Flax,0,-13,-4);
        }
        Message.box(.095f,0,.176f,.117f,.931f,.051f,Hide);
        Message.tube(.113f,.237f,.219f,.027f,.027f,.147f,Flax,6,0,90);
        for(int I=0;I<3;++I)
            Message.ball(.184f,-.352f+.058f*I,.746f,.043f,.053f,.046f,I==1 ? Brick : Gold);
    }

    struct Frame
    {
        FTransform Poses[Count];
        bool Show[Count]={};

        void place(int Index,const FTransform& Pose)
        {
            Poses[Index]=Pose;
            Show[Index]=true;
        }
    };

    namespace Detail
    {
        inline FTransform at(const FVector& P, double Pitch=0, double Yaw=0, double Roll=0)
        {
            return FTransform(FRotator(Pitch,Yaw,Roll),100.*P);
        }

        inline FTransform sleeve(const FVector& Start,const FVector& End)
        {
            const FVector Span=End-Start;
            return FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Span.GetSafeNormal()),
                              100.*Start,FVector(1,1,Span.Size()));
        }

        inline void arm(Frame& Out,int Base,int Side,const FVector& Shoulder,const FVector& Hand,
                        const FTransform& Root)
        {
            const double S=Side ? 1. : -1.;
            const FVector Reach=Hand-Shoulder;
            const FVector Axis=Reach.GetSafeNormal();
            const FVector Rest(-.52,.43*S,-1.);
            const FVector Bend=(Rest-Axis*FVector::DotProduct(Rest,Axis)).GetSafeNormal();
            // Equal segments preserve the shape of the elbow as the ladle
            // goes round or the hands draw back along the timber.
            const double Drop=FMath::Sqrt(FMath::Max(.0016,.339*.339-.25*Reach.SizeSquared()));
            const FVector Joint=(Shoulder+Hand)*.5+Bend*Drop;
            Out.place(Base+UpperL+Side,sleeve(Shoulder,Joint)*Root);
            Out.place(Base+LowerL+Side,sleeve(Joint,Hand)*Root);
            Out.place(Base+PalmL+Side,at(Hand)*Root);
        }

        inline void work(Frame& Out,int Who,const FTransform& Anchor,double Time,double Close,const FVector& Viewer,
                         Portrait::Cue Delivery)
        {
            const bool Camp=Who==Ada;
            const int Base=first(Who);
            // Duck under the fly as the cloth closes. No disconnected
            // limbs remain visible when the daytime pose is retired.
            const double Tuck=FMath::SmoothStep(.0,.75,Close);
            const FTransform Root=at(Camp ? FVector(-.372*Tuck,0,0) : FVector(-.28*Tuck,0,0))*Anchor;
            const double Beat=Time*1.61+.9*Who;
            const double Breath=FMath::Sin(Beat);
            const double Step=Time*(Camp ? 3.48 : Who==Jo ? 2.5 : 4.9)+.24*FMath::Sin(Beat);
            const double Pause=FMath::SmoothStep(.42,.89,FMath::Sin(Time*.78+2.14*Who));
            const double Pull=(1.-Pause)*FMath::Sin(Step);
            // Ada can put her work down. The cook and carpenter glance
            // up from their tools on a pause, then settle into the task.
            const FVector Eye=Root.InverseTransformPosition(Viewer)*.01;
            // Bram also watches the board on the far side of the rail.
            const double Distance=Eye.Size2D();
            const double Near=Camp ? 1.-FMath::SmoothStep(2.5,4.1,Distance) :
                Who==Bram ? 1.-FMath::SmoothStep(6.5,8.8,Distance) :
                            1.-FMath::SmoothStep(4.7,6.75,Distance);
            const double Visitor=Near*FMath::SmoothStep(-.9,.4,Eye.X);
            auto Feeling=Portrait::reading(Delivery,Who,Visitor);
            const double Attend=Camp ? Visitor : FMath::Max(Feeling.Talk,Visitor*(.33+.59*Pause));
            const double Rest=Camp ? FMath::Max(Attend,.5*Pause) : Pause;
            const FVector Seat=Camp ? FVector(.284,.215,0) : Who==Jo ?
                FVector(1.315,-.122,.252) : FVector(1.236,.775,.252);
            Out.place(Base+Legs,at(Seat)*Root);
            FVector Hip=Seat+FVector(.006*Pull,.011*Breath,(Camp ? .46 : .938)+.005*Breath-(Camp ? .127 : .049)*Tuck);
            if(Who==Bram) Hip+=FVector(.016*Pull,-.012*Pull,.005*Pull);
            const double Lean=(Camp ? -7.+7.*Rest : Who==Jo ? -9.+4.*Rest : -12.-6.*Pull)-(Camp ? 34. : 11.)*Tuck;
            const double Turn=Camp ? -8. : Who==Jo ? -31.+6.*Pull : -8.+2.*Pull;
            const FTransform Torso=at(Hip,Lean,Turn,1.3*Breath);
            Out.place(Base+Coat,Torso*Root);
            if(Who==Bram)
            {
                // His left shoe stays flat as he leans into each cut.
                // Roll the rigid shank about its copper ankle pin and
                // take up the changing reach only above the knee.
                const FVector Pin=Seat+willowAnkle();
                const FVector Axis=FVector(.103+.074*Pull-.08*Pause,.091-.021*Pull,1).GetSafeNormal();
                const FVector Knee=Pin+Axis*WillowLength;
                const FVector Socket=Torso.TransformPosition(FVector(0,-9.8,0))*.01;
                const FQuat Swivel=FQuat::FindBetweenNormals(FVector::UpVector,Axis);
                Out.place(WillowThigh,sleeve(Socket,Knee)*Root);
                Out.place(WillowShank,FTransform(Swivel,100.*Pin)*Root);
            }
            const FVector HeadPoint=Torso.TransformPosition(FVector(3,0,69))*.01;
            const FRotator ToGuest=(Eye-HeadPoint).Rotation();
            const double Look=FMath::Lerp(Turn+2.8*Breath,FMath::Clamp(ToGuest.Yaw,-48.,48.),Attend);
            const double Pitch=FMath::Lerp(-22.+3.*Pull+18.*Pause,FMath::Clamp(ToGuest.Pitch,-13.,29.),Attend);
            const double Phrase=Time+.84*Who;
            const double Nod=Feeling.Talk*(1.75*FMath::Sin(4.74*Phrase)+.59*FMath::Sin(7.3*Phrase));
            const FTransform Face=at(HeadPoint,Pitch+Nod,Look,
                2.4*Breath+3.1*Feeling.Worry-1.8*Feeling.Warm)*Root;
            Out.place(Base+Head,Face);
            const double BeatEye=FMath::Fmod(Time+.9*Who,3.89+.15*Who);
            const double Blink=1.-FMath::SmoothStep(.01,.094,FMath::Abs(BeatEye-.13));
            const double Glance=FMath::Clamp((ToGuest.Yaw-Look)*.018,-.18,.18)*Visitor;
            Feeling.Set+=.33*(1.-Attend)*(1.-Pause);
            const auto Acting=Portrait::sample(Phrase,0.,Feeling,Blink,Glance,(1.-Attend)*(1.-Pause));
            Out.place(Base+Eyes,Acting.Eyes*Face);
            Out.place(Base+Focus,Acting.Focus*Face);
            Out.place(Base+Brows,Acting.Brow*Face);
            Out.place(Base+Mouth,Acting.Mouth*Face);
            Out.place(Base+LowerLip,Acting.Lower*Face);
            FVector L,R;
            FTransform Task;
            if(Camp)
            {
                const double PullCord=(1.-.83*Attend)*Pull;
                const FVector Knot(.627,.194,.752+.024*PullCord);
                Task=at(Knot,0,6.+7.*PullCord,4.*PullCord);
                L=Task.TransformPosition(FVector(0,-17,0))*.01;
                R=Task.TransformPosition(FVector(3,17,0))*.01+
                    FVector(.025*PullCord,.057*PullCord,.061*(1.-Rest)*FMath::Cos(Step));
            }
            else if(Who==Jo)
            {
                const FVector Tip(1.79+.048*Pull,-.989+.07*(1.-Pause)*FMath::Cos(Step),1.367+.086*Rest);
                L=Tip+FVector(-.115,.156+.052*Pull,.247+.026*Pull);
                Task=FTransform(FQuat::FindBetweenNormals(FVector::UpVector,(L-Tip).GetSafeNormal()),100.*L);
                R=FVector(1.623,.121-.135*Rest,1.455+.08*Rest);
            }
            else
            {
                const double Return=FMath::Max(0.,FMath::Cos(Step))*(1.-Pause);
                Task=at(FVector(1.761+.128*Pull,.716,1.226+.07*Return+.09*Rest),-6.*Return,-3.+5.*Pull);
                L=Task.TransformPosition(FVector(0,-22,8.6))*.01;
                R=Task.TransformPosition(FVector(0,22,8.6))*.01;
            }
            Out.place(Base+Tool,Task*Root);
            for(int I=0;I<2;++I)
            {
                const FVector Shoulder=Torso.TransformPosition(FVector(0,I ? 19 : -19,43))*.01;
                arm(Out,Base,I,Shoulder,I ? R : L,Root);
            }
        }

        inline void blind(Frame& Out,int Index,const FTransform& Root,const FVector& Beam,double Close)
        {
            if(Close<=0) return;
            // Run the carpenter's fly out over the row of chisel heads
            // on the front rail. Its upper edge stays pinned to the beam.
            FTransform Screen=at(Beam,Index==ShopBlind ? 5.6:0.);
            Screen.SetScale3D(FVector(1,1,FMath::Max(.025,Close)));
            Out.place(Index,Screen*Root);
        }
    }

    inline void sample(Frame& Out,Wild::Point Camp,bool bSeeded,int Choice,float Night,float Time,
                       const FVector& Viewer,Portrait::Cue Delivery={})
    {
        using Detail::at;
        const auto Cook=at(FVector(2.88,-15.37,0),0,90);
        const auto Shop=at(FVector(12.063,15.829,0),0,-96);
        const auto Tent=at(FVector(Camp.x,Camp.y,0),0,Camp.y>0 ? -90 : 90);
        const double Closed=FMath::SmoothStep(.05,.86,double(Night));
        if(Closed<.97)
        {
            Detail::work(Out,Jo,Cook,Time,Closed,Viewer,Delivery);
            Detail::work(Out,Bram,Shop,Time,Closed,Viewer,Delivery);
        }
        Detail::blind(Out,CookBlind,Cook,FVector(2.348,0,2.44),Closed);
        Detail::blind(Out,ShopBlind,Shop,FVector(2.376,0,2.44),Closed);
        if(!bSeeded) return;
        if(Choice==2)
        {
            Out.place(Chalk,Tent);
            return;
        }
        Out.place(FishSign,Tent);
        if(Choice==1) Out.place(Bucket,at(FVector(.359,-.79,.298))*Tent);
        if(Choice==3) Out.place(Bag,at(FVector(.359,-.79,.298),0,10)*Tent);
        if(Closed<.97) Detail::work(Out,Ada,Tent,Time,Closed,Viewer,Delivery);
        Detail::blind(Out,Fly,Tent,FVector(.213,0,1.116),Closed);
    }
}
