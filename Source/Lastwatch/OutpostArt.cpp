#include "OutpostArt.h"

#include "LandscapeRegions.h"
#include "SurvivorArt.h"

// The relief settlements occupy Mercy's road and lots. Their working yards
// are outside the west corner of the rail fence, between the last cottage
// and the trees. The still uses the other corner to clear the water shade.
namespace Watch::OutpostArt
{
namespace Craft
{
using namespace SurvivorArt::Salvage;
using Regions::Biome;

constexpr unsigned Limewash=0xe6ddbb, Snow=0xe2edf2, SnowShade=0xc8d5dd;
constexpr unsigned Signal=0xb23b2e, Sea=0x376063;
// The windmill needs another 1.95 m to clear the mature aspen crown.
constexpr float yardX(Biome Climate) { return Climate==Regions::Autumn ? -11.85f:-9.9f; }
constexpr float side(Biome Climate) { return Climate==Regions::Desert ? 1.f:-1.f; }
constexpr float yardY(Biome Climate) { return 12.15f*side(Climate); }
constexpr float facing(Biome Climate) { return -43.f*side(Climate); }

void rotate(Brush& B,std::size_t First,float X,float Y,float Z,const FRotator& Angles)
{
    const FQuat Q=Angles.Quaternion();
    for (auto I=First;I<B.pieces.size();++I)
    {
        auto& P=B.pieces[I];
        const auto V=Q.RotateVector(FVector(P.x,P.y,P.z));
        const FRotator R=(Q*FRotator(P.pitch,P.yaw,P.roll).Quaternion()).Rotator();
        P.x=X+float(V.X); P.y=Y+float(V.Y); P.z=Z+float(V.Z);
        P.yaw=float(R.Yaw); P.pitch=float(R.Pitch); P.roll=float(R.Roll);
    }
}

// One strip per facet. The battens sit on the joins of the boards and
// converge with them where a timber body narrows towards the crown.
void staves(Brush& B,int Count,float Bottom,float Top,float Low,float High,
            unsigned Skin,unsigned Alternate,float Batten=0)
{
    const float Slope=Low-High;
    const float H=Top-Bottom;
    const float Turn=360.f/Count;
    const float Pitch=std::atan2(Slope,H)/Radians;
    const float W=2*FMath::Max(Low,High)*std::tan(.5f*Turn*Radians);
    const float L=std::sqrt(H*H+Slope*Slope);
    for (int I=0;I<Count;++I)
    {
        const float A=I*Turn;
        const auto First=B.pieces.size();
        B.box(.5f*(Low+High),0,.5f*(Bottom+Top),.13f,W+.021f,L+.022f,
              I%4==1 ? Alternate:Skin,0,Pitch);
        if (Batten>0)
        {
            const float C=std::cos(.5f*Turn*Radians);
            const float S=std::sin(.5f*Turn*Radians);
            strut(B,Low,Low*S/C,Bottom,High,High*S/C,Top,Batten,Beam);
        }
        place(B,First,0,0,A);
    }
}

// A little window set into a facet. The dark reveal and the shutters read
// from the lane in daylight even when the lamps are indistinct.
void window(Brush& B,float R,float Height,float Angle,unsigned Trim)
{
    const auto First=B.pieces.size();
    B.box(R,0,Height,.246f,.579f,1.064f,Char);
    B.box(R+.119f,0,Height,.034f,.437f,.897f,Wick,0,0,0,true);
    B.box(R+.158f,0,Height+.114f,.063f,.532f,.077f,Beam);
    B.box(R+.158f,0,Height,.061f,.047f,.966f,Beam);
    for (float S:{-1.f,1.f})
    {
        B.box(R+.092f,0,Height+.508f*S,.258f,.733f,.092f,Trim);
        B.box(R+.139f,.274f*S,Height,.098f,.067f,.951f,Trim);
    }
    place(B,First,0,0,Angle);
}

// The same trade marks fly at the ends of the gate and on smaller flags
// behind the yard lamps. They overhang the outer verge only. Broad shapes
// keep the motifs distinct at the far end of a lane.
void standard(Brush& B,Biome Climate,float Direction)
{
    const float D=Direction;
    constexpr unsigned Cloth[]={Petrol,Signal,Sea,Iron};
    const unsigned Dye=Cloth[Climate];
    const unsigned Ink=Climate==Regions::Autumn ? Sap:Limewash;
    B.box(0,.93f*D,0,.102f,2.052f,.098f,Beam);
    B.box(0,1.831f*D,0,.131f,.093f,.141f,Brass);
    strut(B,0,0,-.551f,0,.685f*D,0,.089f,Oak);
    for (float U:{.333f,1.573f})
        B.box(.033f,U*D,-.077f,.127f,.104f,.279f,Sap);
    B.box(.071f,.95f*D,-.977f,.049f,1.406f,1.727f,Dye);
    B.box(.105f,.95f*D,-.241f,.023f,1.399f,.065f,Ink);
    B.box(.105f,.95f*D,-1.676f,.023f,1.399f,.076f,Ink);
    for (int I=0;I<5;++I)
    {
        const float H=.11f+.124f*(2-std::abs(I-2));
        B.box(.07f,(.39f+.281f*I)*D,-1.827f-.5f*H,.058f,.278f,H,Dye,0,-3.f,2-I);
    }
    const auto Mark=[&](float U,float V,float W,float H,float Roll=0.f)
    {
        B.box(.131f,.95f*D+U,-.943f+V,.053f,W,H,Ink,0,0,Roll);
    };
    switch (Climate)
    {
    case Regions::Autumn:
        Mark(0,-.111f,.085f,.931f);
        for (float S:{-1.f,1.f})
            for (int I=0;I<3;++I) Mark(.207f*S,.278f-I*.226f,.393f,.12f,-28.f*S);
        Mark(0,.405f,.124f,.313f);
        break;
    case Regions::Boreal:
        // The pull ropes are crossed behind a tied rescue sledge.
        for (float S:{-1.f,1.f})
        {
            Mark(0,0,.125f,1.331f,S*39);
            Mark(S*.135f,0,.082f,.613f);
            Mark(0,S*.159f,.389f,.067f);
        }
        break;
    case Regions::Desert:
        B.tube(.134f,.95f*D,-.766f,.608f,.608f,.056f,Ink,0,90);
        Mark(0,-.219f,.934f,.102f);
        Mark(0,-.392f,.605f,.079f);
        Mark(0,-.52f,.27f,.061f);
        break;
    case Regions::Island:
        for (float S:{-1.f,1.f})
        {
            Mark(S*.281f,.11f,.692f,.136f,-S*23);
            Mark(S*.519f,.196f,.233f,.104f,S*12);
        }
        Mark(0,-.336f,.788f,.089f);
        Mark(0,-.489f,.451f,.059f);
        break;
    default: break;
    }
}

void standards(Brush& B,Biome Climate)
{
    for (float S:{-1.f,1.f})
    {
        const auto Gate=B.pieces.size();
        standard(B,Climate,-S);
        rotate(B,Gate,31.844f,9.f*S,3.59f,FRotator(0,180,0));
        const auto Court=B.pieces.size();
        standard(B,Climate,1.f);
        place(B,Court,12.f,12.23f*S,-90.f*S,.627f);
        for (auto K=Court;K<B.pieces.size();++K) B.pieces[K].z+=2.913f;
    }
}

// Alder Mill. The stone curb, hoist and drying gallery each have their
// own silhouette. A pale sack is still caught on the upper tackle.
constexpr float SailX=2.314f, SailZ=8.813f;

void flourSack(Brush& B,float X,float Y,float Z,float Scale)
{
    const auto First=B.pieces.size();
    B.ball(0,0,.431f,.733f,.664f,.873f,Limewash,-8,-5);
    B.tube(.008f,0,.783f,.301f,.291f,.129f,Beam);
    B.ball(-.03f,0,.901f,.481f,.306f,.237f,Canvas,0,-4,9);
    B.box(.337f,-.011f,.381f,.079f,.263f,.201f,Rust,0,-4,11);
    place(B,First,X,Y,0,Scale);
    for (auto I=First;I<B.pieces.size();++I) B.pieces[I].z+=Z;
}

void mill(Brush& B)
{
    B.tube(0,0,.259f,4.168f,4.168f,.648f,Slate);
    for (int I=0;I<15;++I)
    {
        const auto Base=B.pieces.size();
        B.box(2.063f,0,.291f,.181f,.843f,.59f,I%4 ? Fieldstone:Ash);
        place(B,Base,0,0,I*24.f);
    }
    staves(B,10,.518f,4.147f,1.881f,1.672f,Canvas,Sap,.143f);
    B.tube(0,0,.594f,4.163f,4.163f,.198f,Beam);
    B.tube(0,0,2.975f,3.878f,3.878f,.198f,Oak);
    // A double stile door and the iron key strap. The sack at its foot
    // leans into the jamb on the side away from the winch.
    B.box(1.881f,0,1.449f,.174f,1.337f,2.299f,Char);
    for (int I=0;I<6;++I)
        B.box(1.98f,.186f*(I-2.5f),1.467f,.066f,.171f,2.109f,Petrol);
    for (float H:{.763f,2.314f}) B.box(2.025f,0,H,.066f,1.151f,.127f,Beam);
    B.box(2.039f,0,1.38f,.086f,.443f,.102f,Iron);
    B.box(2.122f,0,2.663f,.797f,1.622f,.134f,Rust,0,-12);
    B.box(2.147f,0,.158f,.892f,1.433f,.316f,Fieldstone);
    flourSack(B,2.109f,-.941f,.023f,.89f);
    flourSack(B,1.748f,-1.592f,.023f,1.052f);
    window(B,1.805f,2.01f,36,Oak);
    window(B,1.805f,2.064f,-36,Oak);
    B.tube(0,0,4.063f,4.274f,4.274f,.236f,Beam);
    B.tube(0,0,4.229f,4.381f,4.381f,.132f,Fir);
    for (int I=0;I<12;++I)
    {
        const auto Bracket=B.pieces.size();
        strut(B,1.803f,0,3.061f,2.134f,0,4.05f,.136f,Oak);
        B.box(2.073f,0,4.109f,.149f,1.132f,.175f,I%3 ? Rust:Oak);
        place(B,Bracket,0,0,I*30.f);
    }

    staves(B,8,4.242f,7.879f,1.598f,1.169f,Rust,Oak,.143f);
    for (int I=0;I<8;++I)
    {
        const auto Brace=B.pieces.size();
        strut(B,1.682f,-.674f,4.404f,1.257f,.491f,7.672f,.096f,Beam);
        strut(B,1.682f,.674f,4.404f,1.257f,-.491f,7.672f,.102f,Fir);
        place(B,Brace,0,0,I*45.f);
    }
    B.tube(0,0,6.046f,3.233f,3.233f,.142f,Beam);
    B.tube(0,0,7.81f,2.926f,2.926f,.182f,Beam);
    // Cantilevered hoist at the open hatch, just beyond the left eave.
    B.box(0,-1.454f,5.334f,1.312f,.391f,2.09f,Beam);
    B.box(0,-1.656f,5.279f,1.081f,.056f,1.897f,Char);
    B.box(0,-2.048f,4.313f,1.352f,1.421f,.139f,Fir);
    B.box(0,-2.119f,6.542f,.201f,2.005f,.203f,Beam);
    strut(B,0,-1.419f,7.18f,0,-2.995f,6.577f,.082f,Iron);
    B.tube(0,-2.851f,6.435f,.438f,.438f,.264f,Iron,0,90);
    B.tube(.047f,-2.851f,6.435f,.278f,.278f,.219f,Brass,0,90);
    B.tube(0,-3.023f,5.817f,.059f,.059f,1.328f,Beam);
    flourSack(B,0,-3.023f,4.414f,.983f);
    strut(B,0,-1.624f,3.544f,0,-2.598f,4.275f,.123f,Beam);
    for (float S:{-1.f,1.f})
        B.box(.619f*S,-2.013f,5.261f,.138f,.919f,1.724f,Petrol,-S*17);

    staves(B,10,7.877f,9.612f,1.251f,1.251f,Canvas,Sap,.126f);
    window(B,1.252f,8.781f,72,Rust);
    window(B,1.252f,8.781f,-72,Rust);
    B.tube(0,0,9.634f,3.094f,3.094f,.211f,Beam);
    B.tube(0,0,9.789f,3.214f,3.214f,.143f,Petrol);
    B.cone(0,0,10.483f,3.172f,3.172f,1.422f,Petrol);
    for (int I=0;I<10;++I)
    {
        const auto Rib=B.pieces.size();
        strut(B,1.569f,0,9.832f,0,0,11.226f,.073f,Zinc);
        place(B,Rib,0,0,I*36.f);
    }
    B.tube(0,0,11.227f,.138f,.138f,.774f,Beam);
    B.ball(0,0,11.622f,.264f,.264f,.301f,Brass);
    B.box(1.302f,0,SailZ,.526f,.753f,.83f,Beam);
    B.tube(1.818f,0,SailZ,.323f,.323f,1.151f,Iron,0,90);
    B.tube(1.622f,0,SailZ,.574f,.574f,.218f,Brass,0,90);
}

void sails(Brush& B)
{
    for (int I=0;I<4;++I)
    {
        const auto First=B.pieces.size();
        // The pale sailcloth starts inboard of the leading spar. Narrow
        // uncovered panels and red repairs leave a visible wooden lattice.
        B.box(0,0,2.119f,.169f,.147f,3.997f,Beam);
        B.box(0,-.902f,2.678f,.068f,.076f,2.846f,Beam);
        B.box(.026f,-.457f,2.602f,.061f,.058f,2.989f,Beam);
        strut(B,0,0,.611f,0,-.901f,1.352f,.079f,Beam);
        for (int J=0;J<6;++J)
        {
            const float Z=1.388f+.482f*J;
            B.box(.074f,-.479f,Z,.074f,1.071f,.079f,Beam);
            if ((I==2 && J==3) || (I==1 && J==0)) continue;
            const bool Narrow=(I+J)%5==0;
            B.box(-.013f,Narrow ? -.221f:-.447f,Z+.219f,.054f,
                  Narrow ? .458f:.879f,.476f,J==5 || (I==3 && J==1) ? Signal:Limewash);
        }
        B.box(.084f,0,3.889f,.065f,.191f,.316f,Signal);
        B.box(.013f,0,.577f,.23f,.199f,.139f,Iron);
        rotate(B,First,0,0,0,FRotator(0,0,I*90.));
    }
    B.tube(0,0,0,.69f,.69f,.321f,Beam,0,90);
    B.tube(.181f,0,0,.596f,.596f,.106f,Iron,0,90);
    B.tube(.236f,0,0,.26f,.26f,.149f,Signal,0,90);
}

// Pinecross. The mine hoist straddles a broken roof. The red stretcher can
// hang clear of the snow even at the lowest point of its swing.
constexpr float HookX=2.489f, HookZ=8.622f;
constexpr float RescueTurn=27.f;
void avalanche(Brush& B)
{
    constexpr unsigned BlueIce=0xa9cbd8;
    // The ridge and the ends of two windows are all that show through
    // the drift. Two rafters on the right have broken away from the beam.
    const auto Cottage=B.pieces.size();
    B.box(0,0,1.127f,2.576f,3.709f,2.373f,Beam);
    for (int I=0;I<12;++I)
    {
        const float Y=.306f*(I-5.5f);
        const float H=3.174f-.511f*std::abs(Y);
        B.box(1.302f,Y,.5f*H,.089f,.301f,H,I%4 ? Greywood:Oak);
    }
    for (float S:{-1.f,1.f})
    {
        B.box(1.371f,.817f*S,1.724f,.103f,1.129f,.979f,Iron);
        for (int I=0;I<3;++I)
            B.box(1.429f,.815f*S+(I-1)*.298f,1.711f,.051f,.243f,.799f,Zinc);
        B.box(1.438f,.817f*S,1.829f,.056f,1.094f,.067f,Char);
        B.box(1.454f,.817f*S,2.257f,.207f,1.267f,.103f,Beam);
        for (int I=0;I<8;++I)
        {
            const float X=.454f*(I-3.5f);
            const bool SplitRoof=S>0 && I>5;
            const float Pitch=S*(SplitRoof ? 47.f:27.f);
            const float H=SplitRoof ? 2.142f-.133f*(I-6):2.72f;
            const float Mid=S*(SplitRoof ? .936f:1.067f);
            B.box(X,Mid,H,.45f,2.455f,.11f,I%2 ? Rust:Iron,0,0,Pitch);
            B.box(X,Mid,H+.173f,.464f,2.446f,.253f,I%4 ? Snow:SnowShade,0,0,Pitch);
            B.box(X-.185f,Mid,H-.117f,.094f,2.521f,.146f,Beam,0,0,Pitch);
            if (!SplitRoof && I%3)
                B.cone(X,S*2.145f,2.087f,.093f,.108f,.294f+.104f*(I%3),BlueIce,0,180);
        }
    }
    B.box(-.337f,0,3.337f,3.27f,.197f,.212f,Beam);
    B.ball(-.342f,0,3.491f,3.731f,.477f,.237f,Snow);
    rotate(B,Cottage,-.88f,0,-.133f,FRotator(-5,-4,11));
    // Build the snow up along the collapsed side of the house. The top
    // of the other window and a bent shutter remain visible under the winch.
    for (int I=0;I<11;++I)
    {
        const float Y=.446f*(I-5);
        const float Height=.613f+.151f*I+.227f*std::sin(I*2.41f);
        B.ball(.635f,Y,-.061f,3.171f,1.804f,2.f*Height,SnowShade,4.f*I,-8);
        B.ball(.719f,Y,Height*.49f,2.381f,1.553f,1.14f*Height,Snow,-3.f*I,-9);
    }
    B.box(.659f,-.869f,1.645f,.113f,1.064f,.152f,Beam,-4,-5,12);
    for (int I=0;I<4;++I)
    {
        const float Y=1.524f+.304f*I;
        B.box(.214f,Y,.69f,1.152f,.254f,1.807f,I%2 ? Fir:Greywood,5.f*I,-17.f*I,-13.f);
    }
    // Survival probes are striped at equal intervals. A pair of right
    // mittens hangs by the cuffs on the line between the two probes.
    for (float U:{-1.f,1.f})
    {
        const float Y=.693f*U-1.252f;
        B.tube(2.273f,Y,1.336f,.069f,.069f,2.703f,Beam);
        for (int I=0;I<6;++I)
            B.tube(2.273f,Y,1.412f+I*.219f,.084f,.084f,.186f,I%2 ? Limewash:Signal);
    }
    strut(B,2.273f,-1.946f,2.241f,2.273f,-.558f,2.104f,.039f,Iron);
    for (int I=0;I<2;++I)
    {
        const auto Glove=B.pieces.size();
        B.box(0,0,0,.087f,.091f,.16f,Fir);
        B.box(0,0,-.099f,.108f,.223f,.121f,Limewash);
        B.ball(0,0,-.287f,.159f,.256f,.396f,Signal);
        B.ball(.011f,-.142f,-.26f,.121f,.132f,.208f,Signal,0,0,37);
        B.box(.075f,0,-.233f,.024f,.096f,.103f,Limewash,0,0,45);
        rotate(B,Glove,2.273f,-1.497f+.516f*I,2.204f-.051f*I,FRotator(0,0,I ? -12:8));
    }
    // Turn the rescue frame across the roof. The front legs stand clear
    // of the probes and leave a view of the wheel from the central yard.
    const auto Hoist=B.pieces.size();
    for (float S:{-1.f,1.f})
    {
        strut(B,-2.48f,1.921f*S,-.09f,.14f,.511f*S,9.394f,.326f,Beam);
        strut(B,1.353f,2.309f*S,-.066f,.084f,.489f*S,9.692f,.309f,Oak);
        strut(B,-1.486f,1.396f*S,3.521f,.463f,1.012f*S,6.931f,.195f,Fir);
        strut(B,.906f,1.661f*S,3.372f,-.538f,.843f*S,6.999f,.161f,Beam);
        strut(B,-2.056f,.268f*S,7.658f,2.676f,.268f*S,8.688f,.264f,Oak);
        strut(B,.371f,.854f*S,6.439f,1.981f,.279f*S,8.518f,.179f,Fir);
        strut(B,.031f,.498f*S,9.316f,2.542f,.272f*S,8.704f,.068f,Iron);
        strut(B,-1.926f,.261f*S,7.758f,.053f,.483f*S,9.395f,.068f,Iron);
        for (float H:{4.127f,6.792f,8.164f})
        {
            const float X=1.344f-H*.131f;
            const float Y=S*(2.303f-H*.186f);
            B.box(X,Y,H,.372f,.363f,.217f,Iron);
            B.tube(X+.194f,Y,H,.134f,.134f,.084f,Tin,0,90);
        }
    }
    for (float H:{3.649f,7.008f,9.125f})
        B.box(-2.456f+.275f*H,0,H,.234f,4.006f-.298f*H,.21f,Fir);
    // The red guide wheel and the counterweight are at opposite ends.
    const auto Wheel=B.pieces.size();
    hoop(B,0,0,HookZ,.631f,.174f,Signal,16);
    hoop(B,0,0,HookZ,.742f,.066f,Iron,16);
    for (int I=0;I<4;++I)
        B.box(0,0,HookZ,.127f,.103f,1.237f,Signal,0,0,I*45.f);
    place(B,Wheel,HookX,0,90);
    B.tube(HookX,0,HookZ,.331f,.331f,.852f,Iron,0,0,90);
    for (float S:{-1.f,1.f})
        B.tube(HookX,.442f*S,HookZ,.268f,.268f,.074f,Brass,0,0,90);
    strut(B,-1.917f,0,7.763f,HookX-.214f,0,HookZ+.697f,.079f,Iron);
    B.box(-1.827f,0,7.018f,.717f,.772f,1.197f,Slate);
    for (float S:{-1.f,1.f}) B.box(-1.827f,.238f*S,7.056f,.792f,.107f,1.381f,Iron);
    B.box(.052f,0,9.427f,.318f,1.595f,.176f,Beam);
    B.tube(.044f,0,10.076f,.084f,.084f,1.507f,Iron);
    B.box(.06f,.633f,10.391f,.128f,1.272f,.669f,Signal,0,0,7);
    B.box(.146f,.597f,10.391f,.061f,.456f,.465f,Limewash,0,0,45);
    B.box(1.25f,-1.667f,3.482f,.979f,.133f,.109f,Beam);
    strut(B,.969f,-1.747f,3.082f,1.461f,-1.655f,3.447f,.086f,Fir);
    lamp(B,1.647f,-1.668f,3.048f);
    place(B,Hoist,0,0,RescueTurn);
}

void stretcher(Brush& B)
{
    for (float S:{-1.f,1.f})
    {
        strut(B,.706f*S,0,-.178f,.142f*S,0,-3.085f,.057f,Iron);
        strut(B,0,0,-3.038f,0,S*1.159f,-4.362f,.074f,Iron);
        B.box(0,1.04f*S,-4.597f,.82f,.331f,.14f,Beam,0,0,-S*31);
        B.box(0,1.151f*S,-4.496f,.804f,.111f,.279f,Signal,0,0,-S*19);
        B.box(.416f*S,0,-4.543f,.091f,2.264f,.282f,Signal);
        B.box(.416f*S,0,-4.376f,.096f,2.364f,.073f,Iron);
        B.box(0,.473f*S,-4.42f,.969f,.136f,.614f,Limewash);
    }
    B.box(0,-.051f,-4.325f,.701f,1.703f,.358f,Canvas);
    B.tube(0,.746f,-4.083f,.347f,.347f,.802f,Ochre,0,90);
    for (float S:{-1.f,1.f})
        B.tube(.235f*S,.746f,-4.083f,.377f,.377f,.077f,Beam,0,90);
    B.box(0,0,-4.649f,.836f,2.004f,.147f,Beam);
    B.tube(0,0,-3.04f,.406f,.406f,.213f,Signal,0,0,90);
    B.box(0,0,-3.18f,.193f,.142f,.246f,Iron);
}

// Glass Wash. Broken hand mirrors are clamped into a fan behind the
// alembic. The copper vapour pipe spirals around a cool inner barrel.
// The chained windlass stands idle beside the improvised salt pans.
constexpr float CupX=2.668f, CupZ=4.493f;
void evaporator(Brush& B)
{
    constexpr unsigned Glaze=0x32848a, Glass=0xa9cbd8;
    B.tube(0,0,.319f,4.372f,4.372f,.731f,Fieldstone);
    for (int I=0;I<12;++I)
    {
        const auto Plinth=B.pieces.size();
        B.box(2.073f,0,.292f,.351f,1.136f,.601f,I%3 ? Canvas:Ash);
        B.box(1.907f,0,1.161f,.147f,1.013f,1.076f,I%3 ? Ochre:Rust);
        B.box(1.985f,0,1.247f,.072f,.541f,.286f,Char);
        B.box(2.001f,0,1.401f,.109f,.706f,.106f,Canvas);
        place(B,Plinth,0,0,I*30.f);
    }
    B.tube(0,0,1.026f,3.713f,3.713f,1.301f,Beam);
    B.tube(0,0,1.754f,4.146f,4.146f,.188f,Canvas);
    B.tube(0,0,1.894f,3.884f,3.884f,.148f,Petrol);
    staves(B,12,1.935f,4.607f,1.735f,1.515f,Sea,Petrol);
    for (int I=0;I<12;++I)
    {
        const auto Tile=B.pieces.size();
        B.box(1.719f,0,2.836f,.151f,.817f,1.575f,I%4 ? Glaze:Petrol,0,5);
        B.box(1.811f,0,2.888f,.068f,.452f,.452f,Canvas,0,5,45);
        B.box(1.86f,0,2.888f,.052f,.237f,.237f,Petrol,0,5,45);
        B.box(1.691f,0,3.854f,.278f,.202f,.613f,Brass,0,5);
        place(B,Tile,0,0,I*30.f);
    }
    B.tube(0,0,3.741f,3.598f,3.598f,.146f,Brass);
    B.tube(0,0,4.38f,3.575f,3.575f,.165f,Iron);
    B.tube(0,0,4.618f,3.876f,3.876f,.351f,Rust);
    B.tube(0,0,4.79f,3.921f,3.921f,.126f,Brass);
    B.ball(0,0,5.191f,3.776f,3.776f,2.042f,Ochre);
    B.tube(0,0,5.341f,3.809f,3.809f,.14f,Brass);
    B.cone(0,0,6.591f,2.67f,2.67f,1.431f,Ochre);
    for (int I=0;I<10;++I)
    {
        const auto Seam=B.pieces.size();
        strut(B,1.319f,0,5.899f,.619f,0,6.643f,.057f,Brass);
        place(B,Seam,0,0,I*36.f);
    }
    B.tube(0,0,6.968f,1.179f,1.179f,.847f,Rust);
    for (float H:{6.55f,6.781f,7.197f})
        B.tube(0,0,H,1.326f,1.326f,.121f,Brass);
    // A broad, pale cold plate with its upturned rim.
    B.tube(0,0,7.315f,1.642f,1.642f,.158f,Iron);
    B.ball(0,0,7.429f,1.801f,1.801f,.718f,Tin);
    B.tube(0,0,7.469f,1.942f,1.942f,.126f,Limewash);
    B.tube(0,0,7.809f,.332f,.332f,.372f,Iron);
    B.ball(0,0,8.018f,.431f,.431f,.29f,Brass);

    // The silver backs have lost their polish in irregular stripes. The
    // outer panes turn in to catch light along the broken scalloped edge.
    B.box(-1.919f,0,3.83f,.253f,.319f,7.756f,Beam);
    for (float S:{-1.f,1.f})
    {
        strut(B,-2.148f,S*1.276f,-.031f,-1.961f,0,6.772f,.184f,Oak);
        strut(B,-1.921f,0,4.307f,-1.684f,S*2.717f,7.446f,.138f,Iron);
    }
    for (int I=-7;I<=7;++I)
    {
        const auto Pane=B.pieces.size();
        const float Tip=3.199f+(I%2==0 ? .409f:.012f);
        B.box(-.044f,0,1.801f,.122f,.137f,3.611f,Iron);
        B.box(.061f,0,1.639f,.149f,.421f,1.271f,I%4 ? Tin:Zinc,0,3);
        B.box(.247f,0,(2.249f+Tip)*.5f,.164f,.598f,Tip-2.17f,
              I%3 ? Glass:Limewash,0,-17);
        B.box(.207f,0,2.217f,.199f,.648f,.093f,Brass,0,-17);
        B.box(.415f,0,Tip,.227f,.644f,.091f,Iron,0,-17);
        B.box(.341f,-.291f,(2.249f+Tip)*.5f,.078f,.059f,Tip-2.17f,Brass,0,-17);
        rotate(B,Pane,-1.872f,0,7.171f,FRotator(0,0,13.75*I));
    }
    // Side condenser with a continuous descending coil and two pipe
    // joints. The outlet sits over a moving copper measure on a long bail.
    B.tube(.278f,-2.062f,2.614f,.812f,.812f,5.257f,Petrol);
    B.tube(.278f,-2.062f,5.483f,.316f,.316f,1.111f,Rust);
    strut(B,.271f,0,6.822f,.27f,-2.059f,6.014f,.288f,Brass);
    B.ball(.271f,-2.059f,6.009f,.36f,.357f,.348f,Brass);
    for (float H:{1.591f,4.114f,5.271f})
        B.tube(.278f,-2.062f,H,.967f,.967f,.164f,Iron);
    auto Coil=[&](int I)
    {
        const float A=I*36.f*Radians;
        return FVector(.278f+.517f*std::cos(A),-2.062f+.517f*std::sin(A),5.094f-.058f*I);
    };
    for (int I=0;I<30;++I)
    {
        const FVector From=Coil(I), To=Coil(I+1);
        strut(B,float(From.X),float(From.Y),float(From.Z),
              float(To.X),float(To.Y),float(To.Z),.138f,Brass);
    }
    const auto Outlet=Coil(30);
    strut(B,float(Outlet.X),float(Outlet.Y),float(Outlet.Z),2.253f,-1.484f,3.154f,.14f,Brass);
    strut(B,2.253f,-1.484f,3.154f,2.688f,-.043f,3.146f,.14f,Brass);
    B.tube(CupX,0,3.067f,.203f,.203f,.246f,Rust);
    B.box(2.267f,0,CupZ,1.513f,.177f,.219f,Beam);
    strut(B,1.674f,0,3.546f,CupX,0,CupZ,.127f,Oak);
    B.tube(CupX,0,CupZ,.379f,.379f,.911f,Iron,0,0,90);
    B.tube(CupX,0,.514f,1.029f,1.029f,1.031f,Sea);
    B.tube(CupX,0,1.061f,1.156f,1.156f,.119f,Glaze);
    B.tube(CupX,0,1.123f,.984f,.984f,.022f,Iron);
    // Trays of glistening salt cake, with a wooden rake left alongside.
    for (int I=0;I<3;++I)
    {
        const auto Tray=B.pieces.size();
        B.box(0,0,.231f,.996f,1.116f,.468f,Rust);
        B.box(0,0,.469f,.851f,1.018f,.048f,Limewash);
        for (int K=0;K<5;++K)
            B.ball(.101f*(K-2),.117f*(K%3-1),.507f,.339f,.451f,.287f+.117f*(K%3),Limewash);
        place(B,Tray,2.412f-.584f*I,1.228f+I*.864f,I*23.f);
    }
    strut(B,.779f,1.786f,2.774f,1.693f,2.78f,.26f,.074f,Beam);

    // The seized well stands alongside the salt trays. A shuttered shaft,
    // snapped drive spokes and the iron tether distinguish it from the still.
    const auto Well=B.pieces.size();
    B.tube(0,0,.473f,1.844f,1.844f,1.044f,Slate);
    B.tube(0,0,.991f,1.868f,1.868f,.091f,Char);
    for (int I=0;I<11;++I)
    {
        const auto Row=B.pieces.size();
        B.box(.929f,0,.315f,.235f,.527f,.722f,I%4 ? Ash:Fieldstone);
        B.box(.891f,.156f,.884f,.367f,.53f,.413f,I%3 ? Canvas:Ash,10);
        place(B,Row,0,0,I*360.f/11);
    }
    for (int I=0;I<5;++I)
        B.box(0,.276f*(I-2),1.052f,1.239f-.164f*std::abs(I-2),.25f,.083f,I%2 ? Fir:Greywood);
    for (float S:{-1.f,1.f})
    {
        B.box(.929f*S,0,1.918f,.214f,.247f,1.878f,Beam);
        B.box(.929f*S,0,2.636f,.309f,.428f,.271f,Iron);
        B.box(.929f*S,0,2.883f,.353f,.437f,.125f,Fir);
        strut(B,.788f*S,-.569f,1.072f,.902f*S,0,2.132f,.129f,Oak);
    }
    B.tube(.112f,0,2.653f,.202f,.202f,2.665f,Iron,0,90);
    B.tube(0,0,2.653f,.361f,.361f,1.622f,Oak,0,90);
    for (int I=0;I<8;++I)
        B.tube(-.428f+I*.091f,0,2.653f,.443f,.443f,.081f,Sap,0,90);
    B.tube(.228f,.18f,2.336f,.048f,.048f,.641f,Sap);
    for (float S:{-1.f,1.f})
        strut(B,.228f,.18f,2.039f,.228f,.18f+.266f*S,1.739f,.043f,Iron);
    B.tube(.228f,.18f,1.467f,.584f,.584f,.611f,Petrol);
    for (float H:{1.261f,1.737f})
        B.tube(.228f,.18f,H,.629f,.629f,.069f,Iron);
    hoop(B,1.213f,0,2.653f,.794f,.145f,Beam,16);
    hoop(B,1.213f,0,2.653f,.882f,.066f,Brass,16);
    for (int I=0;I<7;++I)
    {
        const float A=45.f*I;
        const float R=I==4 ? .196f:.418f;
        B.box(1.213f,R*std::sin(A*Radians),2.653f+R*std::cos(A*Radians),
              .097f,.103f,R*2.022f,I==4 ? Split:Oak,0,0,A);
    }
    B.tube(1.24f,0,2.653f,.434f,.434f,.315f,Iron,0,90);
    B.tube(1.407f,0,2.653f,.278f,.278f,.096f,Brass,0,90);
    B.tube(1.41f,.794f,2.653f,.108f,.108f,.417f,Oak,0,90);
    // A chain drops from the pin on the rim to the retaining iron.
    strut(B,1.534f,.797f,2.654f,1.534f,1.011f,.122f,.061f,Iron);
    for (int I=0;I<14;++I)
        B.box(1.534f,.801f+I*.015f,2.543f-I*.176f,.061f,.129f,.139f,
              I%2 ? Iron:Zinc,I%2 ? 19.f:78.f,0,4);
    B.box(1.534f,1.008f,.111f,.372f,.369f,.241f,Iron);
    B.tube(1.534f,1.009f,.273f,.218f,.218f,.167f,Brass);
    place(B,Well,-.894f,3.457f,-8);
}

void measure(Brush& B)
{
    for (float S:{-1.f,1.f})
    {
        strut(B,0,.389f*S,0,0,.461f*S,-1.917f,.058f,Iron);
        B.tube(0,.467f*S,-1.914f,.212f,.212f,.146f,Brass,0,0,90);
    }
    B.tube(0,0,-2.168f,.921f,.921f,.771f,Rust);
    B.tube(0,0,-1.792f,.983f,.983f,.127f,Brass);
    B.tube(0,0,-1.722f,.796f,.796f,.028f,Iron);
    B.tube(0,0,-2.463f,.978f,.978f,.144f,Brass);
}

// Gull Rock. The reflector has been lowered inside its opaque service drum.
// Only after all the lines are up does it rise into the lantern room.
constexpr float LanternZ=10.39f, DockZ=8.313f;
void shoreLight(Brush& B)
{
    for (int I=0;I<11;++I)
    {
        const float A=I*360.f/11;
        const auto Base=B.pieces.size();
        B.box(1.748f,0,.183f,1.142f,1.264f,.692f,I%3 ? Fieldstone:Slate,0,-12,7);
        place(B,Base,0,0,A);
    }
    // Gently battered masonry with distinct red daymarks. The steps
    // in the stonework each catch a line of shadow below the paint.
    B.tube(0,0,.691f,4.403f,4.403f,.446f,Slate);
    B.tube(0,0,.942f,4.261f,4.261f,.143f,Tin);
    constexpr float Heights[]={.947f,3.591f,5.538f,6.783f,7.942f};
    const auto Radius=[](float Z){ return 2.022f-.113f*Z; };
    for (int I=0;I<4;++I)
    {
        const float L=Heights[I], H=Heights[I+1];
        const float R=Radius(H);
        staves(B,14,L,H,Radius(L),R,I%2 ? Signal:Limewash,I%2 ? Rust:Canvas);
        B.tube(0,0,H-.033f,2*R+.266f,2*R+.266f,.138f,I%2 ? Rust:Canvas);
    }
    window(B,Radius(2.44f),2.44f,77.143f,Iron);
    window(B,Radius(2.44f),2.44f,-77.143f,Iron);
    window(B,Radius(4.583f),4.583f,0,Iron);
    window(B,Radius(6.913f),6.913f,51.429f,Iron);
    B.box(1.834f,0,2.221f,.351f,1.408f,2.453f,Iron);
    for (int I=0;I<6;++I)
        B.box(2.023f,.189f*(I-2.5f),2.181f,.079f,.181f,2.103f,Petrol);
    B.tube(2.085f,0,2.632f,.565f,.565f,.104f,Brass,0,90);
    B.tube(2.134f,0,2.632f,.44f,.44f,.059f,Zinc,0,90);
    B.box(2.204f,0,3.434f,1.198f,1.844f,.199f,Petrol,0,-6);
    B.box(2.241f,0,1.065f,1.637f,2.294f,.255f,Beam);
    for (float S:{-1.f,1.f})
    {
        strut(B,1.838f,.928f*S,.299f,2.952f,.928f*S,1.063f,.133f,Fir);
        for (float U:{2.185f,2.927f})
            B.box(U,1.009f*S,1.633f,.127f,.129f,1.203f,Beam);
        B.box(2.545f,1.009f*S,2.191f,.939f,.151f,.128f,Fir);
    }
    for (int I=0;I<4;++I)
    {
        const float U=1.216f+I*.301f;
        B.box(2.63f,U,.493f-.102f*I,.771f,.318f,.967f-.202f*I,Greywood);
        B.box(2.63f,U,.98f-.203f*I,.846f,.314f,.071f,Fir);
    }
    // A pair of tall sea boots on the keeper's landing.
    for (float S:{-1.f,1.f})
    {
        const auto Boot=B.pieces.size();
        B.tube(0,0,1.579f,.271f,.284f,.694f,Ochre);
        B.ball(.078f,0,1.322f,.498f,.312f,.234f,Ochre);
        B.box(.088f,0,1.226f,.487f,.296f,.073f,Iron);
        B.tube(0,0,1.867f,.297f,.306f,.117f,Rust);
        B.tube(0,0,1.935f,.241f,.236f,.022f,Char);
        place(B,Boot,2.638f,-.442f+.194f*S,S*8-13);
    }
    hoop(B,3.021f,.913f,1.779f,.331f,.105f,Signal,12);
    for (int I=0;I<4;++I)
    {
        const float A=I*90.f;
        B.box(3.022f,.913f+.331f*std::cos(A*Radians),1.779f-.331f*std::sin(A*Radians),
              .122f,.127f,.166f,Limewash,0,0,A);
    }

    for (int I=0;I<12;++I)
    {
        const auto Knee=B.pieces.size();
        strut(B,1.303f,0,7.433f,2.006f,0,8.698f,.116f,Iron);
        B.box(1.922f,0,8.641f,.236f,.174f,.344f,Sea);
        place(B,Knee,0,0,30.f*I);
    }
    B.tube(0,0,8.298f,2.461f,2.461f,1.467f,Iron);
    B.tube(0,0,8.739f,4.149f,4.149f,.239f,Iron);
    B.tube(0,0,8.924f,4.307f,4.307f,.138f,Sea);
    B.tube(0,0,9.241f,2.706f,2.706f,.587f,Petrol);
    B.tube(0,0,9.552f,2.842f,2.842f,.123f,Brass);
    B.tube(0,0,10.409f,.247f,.247f,1.904f,Zinc);
    for (int I=0;I<16;++I)
    {
        const auto Post=B.pieces.size();
        B.box(2.038f,0,9.458f,.067f,.061f,.973f,Iron);
        B.box(1.96f,.39f,9.932f,.082f,.829f,.076f,Iron,11.25f);
        B.box(1.96f,.39f,9.343f,.058f,.817f,.053f,Iron,11.25f);
        if (I%2)
        {
            B.box(1.271f,0,10.435f,.103f,.118f,1.815f,Iron);
            B.box(1.271f,0,11.105f,.157f,.187f,.252f,Brass);
        }
        place(B,Post,0,0,I*22.5f);
    }
    B.tube(0,0,11.269f,3.291f,3.291f,.198f,Iron);
    B.tube(0,0,11.449f,3.478f,3.478f,.193f,Signal);
    B.tube(0,0,11.594f,3.18f,3.18f,.284f,Rust);
    B.ball(0,0,11.757f,3.148f,3.148f,1.137f,Rust);
    B.tube(0,0,12.477f,.473f,.473f,.508f,Iron);
    B.tube(0,0,12.761f,.624f,.624f,.102f,Brass);
    B.tube(0,0,13.317f,.071f,.071f,1.153f,Iron);
    B.ball(0,0,13.83f,.237f,.237f,.261f,Brass);
    B.box(0,.606f,13.456f,.088f,1.241f,.382f,Signal,0,0,5);
    B.box(-.06f,1.391f,13.456f,.094f,.368f,.146f,Signal,14,0,-8);
    B.box(-.083f,1.392f,13.214f,.095f,.371f,.139f,Signal,24,0,7);
}

void fresnel(Brush& B)
{
    B.tube(0,0,0,.801f,.801f,1.161f,Glow,0,0,0,true);
    for (float S:{-1.f,1.f})
    {
        B.tube(0,0,.611f*S,1.572f,1.572f,.113f,Brass);
        B.box(-.026f,S*.721f,0,.259f,.106f,1.245f,Iron);
    }
    for (int I=-2;I<=2;++I)
    {
        const float D=1.367f-.122f*std::abs(I);
        B.tube(0,0,I*.207f,D,D,.159f,Wick,0,0,0,true);
    }
    B.tube(.684f,0,0,.945f,.945f,.187f,Brass,0,90);
    B.ball(.788f,0,0,.31f,.826f,.826f,Glow,0,0,0,true);
    B.box(-.696f,0,0,.161f,1.267f,1.197f,Iron);
}
}

void dress(Brush& Village,unsigned Seed)
{
    if (!Seed) return;
    const auto Climate=Regions::biome(Seed);
    Craft::standards(Village,Climate);
    const auto First=Village.pieces.size();
    switch (Climate)
    {
    case Regions::Autumn: Craft::mill(Village); break;
    case Regions::Boreal: Craft::avalanche(Village); break;
    case Regions::Desert: Craft::evaporator(Village); break;
    case Regions::Island: Craft::shoreLight(Village); break;
    default: return;
    }
    SurvivorArt::Salvage::place(Village,First,Craft::yardX(Climate),Craft::yardY(Climate),Craft::facing(Climate));
}

void moving(Brush& Machine,unsigned Seed)
{
    if (!Seed) return;
    switch (Regions::biome(Seed))
    {
    case Regions::Autumn: Craft::sails(Machine); break;
    case Regions::Boreal: Craft::stretcher(Machine); break;
    case Regions::Desert: Craft::measure(Machine); break;
    case Regions::Island: Craft::fresnel(Machine); break;
    default: break;
    }
}

FTransform pose(unsigned Seed,float Clock,bool Restored)
{
    if (!Seed) return FTransform::Identity;
    const auto Climate=Regions::biome(Seed);
    const double T=Clock;
    const float Facing=Craft::facing(Climate)+(Climate==Regions::Boreal ? Craft::RescueTurn:0.f);
    const auto Root=FRotator(0,Facing,0).Quaternion();
    const FVector At(Craft::yardX(Climate),Craft::yardY(Climate),0);
    FVector Axis=FVector::ZeroVector;
    FRotator Angles=FRotator::ZeroRotator;
    switch (Climate)
    {
    case Regions::Autumn:
        Axis=FVector(Craft::SailX,0,Craft::SailZ);
        // Wind tugs at the brake until the last line comes up.
        Angles.Roll=29.+(Restored ? FMath::Fmod(19.*T+4.*FMath::Sin(.631*T),360.):
                                   .351*FMath::Sin(1.91*T));
        break;
    case Regions::Boreal:
        Axis=FVector(Craft::HookX,0,Craft::HookZ);
        Angles.Pitch=2.14*FMath::Sin(1.472*T);
        Angles.Roll=1.61*FMath::Sin(1.403*T+.94);
        Angles.Yaw=3.71*FMath::Sin(.562*T);
        break;
    case Regions::Desert:
        Axis=FVector(Craft::CupX,0,Craft::CupZ);
        Angles.Pitch=(Restored ? 6.2:2.7)*FMath::Sin(2.118*T)+.67*FMath::Sin(1.913*T);
        break;
    case Regions::Island:
        Axis=FVector(0,0,Restored ? Craft::LanternZ:Craft::DockZ);
        if (Restored) Angles.Yaw=FMath::Fmod(T*26.,360.);
        break;
    default: break;
    }
    return FTransform(Root*Angles.Quaternion(),(At+Root.RotateVector(Axis))*100.);
}
}
