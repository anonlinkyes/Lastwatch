#include "TownGuard.h"
#include "CoreMinimal.h"
#include "SurvivorArt.h"
#include "LandscapeRegions.h"
#include "SculptProfiles.h"
#include "Math/RotationMatrix.h"

namespace Watch::TownGuard
{
namespace Joinery
{
using namespace SurvivorArt::Salvage;
using V=FVector;

// At ground level keep the joints and metal tongues just proud of the
// paving. The base, uprights, planks and coping follow WatchCollision.
constexpr float stud(int I) { return I*1.39f-2.085f; }
constexpr unsigned Paint[]={Rust,Petrol,0x375363};

void pin(Brush& B,float X,float Y,float Z,float D,unsigned Dye)
{
    B.tube(X,Y,Z,D,D,.33f*D,Dye,0,90);
}

void footings(Brush& B,int Lane,bool bOpen)
{
    B.box(0,0,.037f,.79f,4.59f,.082f,Slate);
    // Split paving blocks either side of the original sleeper.
    for (int S:{-1,1})
    {
        float Start=-2.289f;
        for (int I=0; I<7; ++I)
        {
            const int K=I*11+3*S+5*Lane+6;
            const float End=I==6 ? 2.289f:-2.29f+.654f*(I+1)+.039f*((K%5)-2);
            const float H=.078f+.002f*(K%4);
            B.box(.312f*S,(Start+End)*.5f,H-.027f,.158f,End-Start-.009f,.054f,
                  K%3 ? Fieldstone:Slate);
            Start=End;
        }
    }
    B.box(0,0,.053f,.459f,4.566f,.066f,Beam);
    for (int I=0;I<4;++I)
    {
        const float Y=stud(I);
        B.box(0,Y,.088f,.512f,.303f,.034f,Iron);
        for (float S:{-1.f,1.f})
        {
            B.box(.196f*S,Y,.11f,.081f,.264f,.021f,Zinc);
            B.tube(.195f*S,Y,.12f,.048f,.048f,.023f,Iron);
        }
        if (!bOpen) continue;
        // An empty socket, rim picked out in the paint from the lamp posts.
        B.box(.007f,Y,.107f,.268f,.192f,.016f,Paint[Lane]);
        B.box(.01f,Y,.116f,.207f,.114f,.012f,Iron);
        for (float L:{-.057f,.057f})
            B.box(.008f,Y+L,.124f,.179f,.029f,.011f,Sap);
    }
    if (!bOpen) return;
    for (int I=0; I<3; ++I)
    {
        const float Y=stud(I)+.695f;
        B.box(.019f,Y,.086f,.395f,1.078f,.022f,I==Lane ? Oak:Beam);
        B.box(-.139f,Y,.098f,.055f,1.019f,.009f,Paint[Lane]);
        // Shallow gouges from pulling the last brace free.
        for (int J=0; J<4; ++J)
        {
            const int K=(I*3+J*7+Lane)%11;
            B.box(.041f*K-.159f,Y-.33f+.173f*J,.097f,.012f,.097f+.019f*K,.005f,
                  K%2 ? Oak:Sap,3.f*(K-5));
        }
    }
}

void rails(Brush& B,int Lane,bool bCapped)
{
    // The core under the scarf joints also stops thin sky lines showing
    // between the planks at night. The lighter face is toward the village.
    B.box(-.062f,0,.4085f,.137f,4.537f,.645f,Beam);
    for (int Row=0; Row<3; ++Row)
    {
        const float Y=stud(1+(Lane+Row)%2)+.051f*(Row-1);
        const float Z=.1935f+.215f*Row;
        const int N=3*Lane+Row;
        const unsigned Tones[]={Oak,Fir,Oak,Greywood,Oak,Beam,Fir,Greywood,Oak};
        for (int S:{-1,1})
        {
            const float End=2.27f*S;
            const float Mid=(Y+End)*.5f, Span=std::abs(End-Y)-.009f;
            const unsigned Hue=Tones[(N+(S>0 ? 2:0))%9];
            B.box(-.135f,Mid,Z,.038f,Span,.207f,Hue);
            // A knife-cut split, tar on the end grain and planing marks.
            B.box(-.155f,Mid,Z+.091f,.006f,Span-.03f,.014f,Row==2 ? Fir:Beam);
            const float Cut=Y+S*(.193f+.087f*(N%4));
            B.box(-.155f,Cut,Z-.012f,.008f,.327f,.013f,Beam,0,0,-2.2f*S);
            B.box(-.156f,Cut+.135f*S,Z-.002f,.008f,.115f,.008f,Sap,0,0,-5.f*S);
        }
    }
    for (int I=0; I<4; ++I)
    {
        const float Y=stud(I);
        B.box(.093f,Y,.4355f,.262f,.204f,.699f,Beam);
        B.box(.095f,Y,.728f,.274f,.216f,.094f,Iron);
        B.box(.091f,Y,.777f,.224f,.175f,.017f,Fir);
        // Short braces let the player approach the back of the gate.
        strut(B,-.344f,Y,.106f,-.152f,Y,.545f,.125f,Oak);
        B.box(-.316f,Y,.144f,.146f,.163f,.071f,Iron);
        B.box(-.174f,Y,.542f,.058f,.163f,.121f,Zinc);
        pin(B,-.208f,Y,.547f,.053f,Iron);
        B.box(.226f,Y,.329f,.029f,.214f,.098f,Zinc);
        pin(B,.252f,Y,.33f,.071f,Iron);
        for (int J:{-1,1})
            pin(B,-.158f,Y+.104f*J,I==3 ? .597f:.636f,.043f,Iron);
    }
    B.box(-.118f,0,.762f,.208f,4.576f,.076f,bCapped ? Iron:Beam);
    B.box(-.219f,0,.781f,.008f,4.557f,.018f,bCapped ? Zinc:Fir);
    for (int I=0;I<4;++I)
    {
        const float Y=stud(I);
        B.box(-.121f,Y,.777f,.219f,.172f,.048f,bCapped ? Zinc:Oak);
        B.box(-.225f,Y,.736f,.022f,.169f,.069f,Iron);
        B.tube(-.108f,Y,.803f,.055f,.055f,.014f,Iron);
    }
    // Preserve the oil lamp's stool at Y=2.048 and the fish rack above
    // the rail. These ragged bands face the defenders as well as the road.
    for (float S:{-1.f,1.f})
    {
        const float Y=S*1.947f;
        B.box(-.157f,Y,.411f,.019f,.085f,.632f,Paint[Lane]);
        B.box(.012f,Y,.411f,.019f,.085f,.632f,Paint[Lane]);
        for (float H:{.41f,.494f})
        {
            B.box(-.165f,Y,H,.011f,.078f,.037f,Sap);
            B.box(.021f,Y,H,.011f,.078f,.037f,Sap);
        }
    }
}

// The gate facing the forge is held together with workshop scrap. Two
// offcuts are joined by a butterfly key. Old hammer marks remain visible.
void forgePatch(Brush& B)
{
    B.box(-.177f,-1.306f,.39f,.042f,.835f,.426f,Iron,0,0,-2);
    for (int S:{-1,1})
    {
        const float Y=-1.31f+.195f*S;
        B.box(-.201f,Y,.386f+.017f*S,.033f,.359f,.393f,S<0 ? Zinc:Rust,0,0,-2);
        for (float H:{.254f,.51f}) pin(B,-.224f,Y+.089f*S,H+.017f*S,.049f,Iron);
        B.box(-.231f,Y-.073f*S,.381f,.032f,.068f,.218f,Iron,0,0,-2);
        for (float H:{-.048f,.048f})
            B.box(-.231f,Y-.13f*S,.381f+H,.036f,.162f,.067f,Iron,0,0,H*S*288);
        B.box(-.177f,Y,.17f,.039f,.074f,.116f,Zinc);
    }
    for (int I=0; I<6; ++I)
        B.box(-.219f,-1.169f+.026f*I,.482f-.023f*I,.009f,.016f,.08f-.006f*(I%3),Zinc,0,0,35);
    // Split clamp across the weak joint with its square nuts left inside.
    strut(B,-.199f,-.482f,.121f,-.199f,.359f,.699f,.092f,Rust);
    for (int I : {0,1,4,5})
        B.box(-.253f,-.416f+.141f*I,.17f+.097f*I,.031f,.064f,.069f,Iron,0,0,8.f*I);
    B.box(-.188f,1.052f,.384f,.057f,.277f,.556f,Zinc,0,0,3);
    for (float H:{.185f,.565f})
        B.box(-.218f,1.09f,H,.028f,.426f,.053f,Iron,0,0,2);
    // Three staggered straps cut from the same leaf spring.
    for (int J=0; J<3; ++J)
    {
        B.box(-.211f,1.335f+.134f*J,.337f,.072f,.095f,.35f+.044f*J,Rust,0,0,-9);
        pin(B,-.254f,1.35f+.134f*J,.43f,.041f,Iron);
    }
}

// The middle gate was put together with the old railway junction plates.
// Two white strokes recall the striped posts at the far end of the road.
void railPatch(Brush& B)
{
    for (float S:{-1.f,1.f})
    {
        const float Y=1.335f*S;
        // Paired ties and a perforated heel plate span the long joints.
        strut(B,-.196f,Y-.41f*S,.164f,-.196f,Y+.411f*S,.682f,.095f,Oak);
        B.box(-.221f,Y,.405f,.106f,.871f,.144f,Iron,0,0,32*S);
        B.box(-.275f,Y,.409f,.018f,.853f,.071f,Zinc,0,0,32*S);
        for (int I=-2;I<=2;++I)
            pin(B,-.283f,Y+.131f*I*S,.404f-.081f*I,.055f,Iron);
        // Remnants of the original white paint.
        B.box(-.157f,Y,.242f,.011f,.551f,.031f,Sap);
        B.box(-.158f,Y+.321f*S,.196f,.011f,.154f,.043f,Sap);
    }
    B.box(-.168f,-.053f,.413f,.039f,.681f,.556f,Beam,0,0,-3);
    B.box(-.19f,-.054f,.41f,.027f,.619f,.509f,Petrol,0,0,-3);
    for (float S:{-1.f,1.f})
    {
        B.box(-.193f,-.054f+.319f*S,.411f+.018f*S,.043f,.033f,.532f,Iron,0,0,-3);
        B.box(-.204f,-.052f-.092f*S,.416f+.067f*S,.013f,.311f,.069f,Sap,0,0,-3);
        B.box(-.204f,-.056f+.123f*S,.421f+.078f*S,.013f,.081f,.066f,Sap,0,0,-3);
        pin(B,-.214f,-.273f,.421f+.183f*S,.041f,Zinc);
        pin(B,-.214f,.156f,.441f+.18f*S,.041f,Zinc);
    }
    B.box(-.21f,.017f,.475f,.01f,.024f,.078f,Petrol,0,0,15);
}

// A broken oar, its white tip still visible, and two loops of spare
// painter tucked behind a cleat on the gate nearest the fish shed.
void riverPatch(Brush& B)
{
    const float Z=.426f;
    B.box(-.185f,-1.343f,Z,.064f,.39f,.543f,Paint[2],0,0,-6);
    B.box(-.248f,-1.334f,Z+.148f,.142f,.074f,.077f,Iron);
    B.box(-.308f,-1.334f,Z+.167f,.051f,.311f,.052f,Zinc,0,0,-5);
    for (int I:{-1,1})
    {
        V Previous=V::ZeroVector;
        for (int J=0; J<=14; ++J)
        {
            const double T=2.*UE_PI*J/14.;
            const auto Point=V(-.247+.008*I+.019*std::sin(T),-1.334+(.109+.019*I)*std::cos(T),
                               .403+(.211+.015*I)*std::sin(T));
            if (J>0) strut(B,float(Previous.X),float(Previous.Y),float(Previous.Z),
                           float(Point.X),float(Point.Y),float(Point.Z),.032f,I>0 ? Sap:Fir);
            Previous=Point;
        }
    }
    for (int I=0; I<3; ++I)
        B.box(-.308f,-1.392f+.053f*I,.569f,.047f,.039f,.113f,Sap,0,0,-7);
    strut(B,-.209f,-.809f,.607f,-.209f,1.655f,.251f,.067f,Fir);
    B.box(-.21f,.967f,.349f,.076f,.222f,.119f,Oak,0,0,8.22f);
    B.box(-.21f,1.391f,.29f,.082f,.706f,.216f,Paint[2],0,0,8.22f);
    B.box(-.211f,1.619f,.259f,.087f,.124f,.216f,Sap,0,0,8.22f);
    B.box(-.25f,1.302f,.311f,.019f,.518f,.035f,Fir,0,0,8.22f);
    for (int I:{0,1,2,3})
    {
        const float Y=-.622f+.47f*I;
        B.box(-.207f,Y,.481f-Y*.144f,.133f,.066f,.197f,I%2 ? Zinc:Iron,0,0,8.22f);
        pin(B,-.278f,Y,.53f-Y*.144f,.039f,Iron);
    }
}

void plate(Brush& B,int Lane)
{
    // Fish bait clips to the top of the *near* rail. Keep all raised
    // salvage on the other side, with a clear notch down the middle.
    for (int I=0;I<3;++I)
    {
        const float Y=stud(I)+.695f;
        B.box(.119f,Y,.388f,.056f,1.308f,.49f,Zinc);
        B.box(.077f,Y,.388f,.076f,1.38f,.452f,Beam);
        for (int J=-2;J<=2;++J)
            B.box(.155f,Y+.244f*J,.385f,.043f,.049f,.476f,Iron);
        for (float S:{-1.f,1.f})
            pin(B,.18f,Y+.488f*S,.51f,.052f,Iron);
    }
    constexpr float Spacing[]={-2.012f,-1.265f,-.55f,.493f,1.273f,1.964f};
    constexpr float Points[]={1.005f,.967f,.928f,.884f,1.014f,.989f};
    for (int I=0; I<6; ++I)
    {
        const float Y=Spacing[I]+.026f*(Lane-1);
        const bool Repair=I==1+Lane;
        const float H=Points[I]+.009f*((Lane+I)%3);
        const float A=22.f+((I+Lane*2)%5)*2.f, C=std::cos(A*Radians), S=std::sin(A*Radians);
        const float D=.626f;
        const float X=.157f+(H-.391f)*S/C;
        B.tube(X-S*(D*.5f+.168f),Y,H-C*(D*.5f+.168f),.103f,.105f,D,Beam,0,-A);
        B.tube(X-S*.24f,Y,H-C*.24f,.137f,.149f,.266f,Iron,0,-A);
        B.tube(X-S*.276f,Y,H-C*.276f,.154f,.171f,.048f,Repair ? Zinc:Iron,0,-A);
        B.tube(X-S*.169f,Y,H-C*.169f,.153f,.17f,.041f,Zinc,0,-A);
        B.cone(X-S*.095f,Y,H-C*.095f,.147f,Repair ? .213f:.158f,.19f,Zinc,0,-A);
    }
}

constexpr float PoleX=31.844f;

// The old line stops at the road gap. Only the two side approaches still
// carry wire. A shallow catenary is fixed to each pair of glass bells.
void wire(Brush& B,float X,float S,float High,float Low,float Drop)
{
    V Prev=V::ZeroVector;
    for (int I=0;I<=9;++I)
    {
        const double T=I/9.;
        const V At(X+.093*std::sin(UE_PI*T),S*(9.-6.*T),
                   High+(Low-High)*T-4.*Drop*T*(1.-T));
        if (I) strut(B,float(Prev.X),float(Prev.Y),float(Prev.Z),
                     float(At.X),float(At.Y),float(At.Z),.034f,Char);
        Prev=At;
    }
}

void telegraph(Brush& B,float Y,float H,bool Snow)
{
    const bool End=std::abs(Y)>7.f;
    const float Foot=End ? 3.766f:4.015f;
    const float X=PoleX;
    B.box(X,Y,(Foot+H)*.5f,.185f,.194f,H-Foot+.328f,End ? Beam:Greywood);
    B.box(X,Y,Foot+.147f,.264f,.226f,.166f,Iron);
    B.box(X,Y,H,1.597f,.162f,.137f,Oak);
    B.box(X,Y,H+.126f,.237f,.241f,.115f,Zinc);
    B.box(X,Y,H+.192f,.263f,.268f,.047f,Iron);
    for (float Side:{-1.f,1.f})
    {
        // Brace timbers reach back from both arms of the pole.
        strut(B,X,Y,H-.367f,X+.432f*Side,Y,H-.043f,.073f,Iron);
        B.tube(X+.58f*Side,Y,H+.125f,.088f,.088f,.211f,Iron);
        B.tube(X+.58f*Side,Y,H+.153f,.154f,.154f,.074f,Petrol);
        B.tube(X+.58f*Side,Y,H+.219f,.166f,.166f,.035f,Petrol);
        B.tube(X+.58f*Side,Y,H+.256f,.12f,.12f,.036f,Snow ? 0xc8d5dd:Canvas);
        B.box(X+.731f*Side,Y,H,.074f,.181f,.154f,Iron);
    }
    if (Snow)
    {
        B.box(X-.299f,Y,H+.091f,.438f,.171f,.061f,0xc8d5dd,0,1);
        B.box(X+.242f,Y,H+.088f,.489f,.167f,.049f,0xc8d5dd,0,-1);
    }
}

void bell(Brush& B)
{
    // A split iron yoke and a bronze alarm bell. The original post lamp
    // sits one level down. Bring the pull back along its offside cheek.
    constexpr float X=31.595f, Y=-8.236f;
    B.box(31.711f,-9,5.164f,.449f,.198f,.171f,Beam);
    B.box(X,-8.48f,5.123f,.135f,1.393f,.154f,Fir);
    B.box(X,-8.472f,5.196f,.157f,1.404f,.052f,Iron);
    strut(B,PoleX,-9,4.481f,X,-8.622f,5.092f,.115f,Oak);
    for (float U:{-9.f,-8.651f,-7.859f})
    {
        B.box(X,U,5.129f,.179f,.095f,.201f,Iron);
        pin(B,X-.092f,U,5.118f,.063f,Zinc);
    }
    B.tube(X,Y,4.957f,.161f,.161f,.227f,Iron);
    B.tube(X,Y,4.837f,.255f,.249f,.075f,Brass);
    B.ball(X,Y,4.723f,.415f,.415f,.308f,Ochre);
    B.tube(X,Y,4.636f,.439f,.439f,.18f,Ochre);
    B.tube(X,Y,4.692f,.461f,.461f,.038f,Brass);
    B.tube(X,Y,4.534f,.512f,.512f,.093f,Ochre);
    B.tube(X,Y,4.469f,.612f,.612f,.08f,Brass);
    B.tube(X,Y,4.434f,.532f,.532f,.031f,Char);
    B.tube(X,Y,4.347f,.056f,.056f,.216f,Iron);
    B.ball(X,Y,4.273f,.13f,.13f,.151f,Iron);
    strut(B,X,Y,4.269f,X,-8.832f,4.368f,.029f,Sap);
    strut(B,X,-8.832f,4.368f,X,-8.843f,2.284f,.027f,Sap);
    B.box(31.714f,-8.925f,4.366f,.37f,.274f,.075f,Beam);
    B.box(31.714f,-8.925f,2.281f,.37f,.274f,.069f,Beam);
    B.box(X,-8.833f,2.272f,.088f,.078f,.133f,Iron);
    hoop(B,X,-8.827f,2.106f,.139f,.034f,Brass,11);
    B.box(X,-8.825f,1.977f,.057f,.144f,.063f,Oak,0,0,-7);
    for (int I=0;I<3;++I)
        B.box(X,-8.831f,3.92f+.097f*I,.057f,.059f,.061f,Iron,0,0,I*26.f);
}

void brokenArm(Brush& B)
{
    // One old semaphore, hung askew. A short splintered counterweight
    // balances the much longer arm behind the red and white tip.
    const auto First=B.pieces.size();
    B.box(0,.655f,0,.12f,1.523f,.237f,Beam);
    B.box(-.068f,.66f,0,.033f,1.358f,.192f,Rust);
    B.box(-.009f,1.107f,0,.148f,.146f,.241f,Canvas);
    B.box(-.012f,1.276f,0,.152f,.062f,.246f,Canvas);
    B.box(-.005f,1.394f,0,.137f,.044f,.254f,Iron);
    for (int I=0;I<4;++I)
    {
        const float W=.193f+.051f*((I+2)%3);
        B.box(-.005f,-.073f-W*.5f,(I-1.5f)*.058f,.112f,W,.053f,I==2 ? Fir:Oak);
    }
    B.box(-.005f,-.161f,0,.136f,.085f,.232f,Iron);
    // Local +Y tilts up and in toward the road from the outer post.
    for (auto I=First;I<B.pieces.size();++I)
    {
        auto& P=B.pieces[I];
        const float Y=P.y, Z=P.z;
        constexpr float Angle=24.f;
        P.x+=31.665f;
        P.y=9.f-Y*std::cos(Angle*Radians)+Z*std::sin(Angle*Radians);
        P.z=4.423f+Y*std::sin(Angle*Radians)+Z*std::cos(Angle*Radians);
        P.yaw=180;
        P.roll=-Angle;
    }
    B.box(31.824f,9,4.423f,.283f,.266f,.459f,Iron);
    B.tube(31.635f,9,4.423f,.386f,.386f,.203f,Zinc,0,90);
    B.tube(31.515f,9,4.423f,.269f,.269f,.069f,Rust,0,90);
    B.tube(31.468f,9,4.423f,.094f,.094f,.074f,Iron,0,90);
    strut(B,31.62f,9.187f,4.367f,31.659f,9.095f,3.87f,.028f,Char);
    B.box(31.748f,9.069f,3.914f,.271f,.163f,.091f,Iron);
}

void breasting(Brush& B,float S,Regions::Biome Region)
{
    // All low additions stay against the solid return of the wall, clear
    // of the active lamp posts and of outpost banners out at the verge.
    for (int I=0; I<6; ++I)
    {
        const float D=9.482f+I*.336f, H=.809f-.053f*((I+int(S))%3);
        B.box(31.557f,D*S,H*.5f,.122f,.324f,H,I%2 ? Fir:Oak,0,0,1.5f*S*(I%3-1));
        if (I%2) B.box(31.499f,D*S,.404f,.021f,.169f,.29f,Paint[S<0 ? 0:1],0,0,I-4.f);
    }
    for (float D:{9.413f,10.994f})
    {
        B.box(31.515f,D*S,.42f,.188f,.138f,.838f,Beam);
        B.box(31.531f,D*S,.609f,.211f,.167f,.117f,Zinc);
        pin(B,31.419f,D*S,.608f,.054f,Iron);
    }
    strut(B,31.423f,9.39f*S,.131f,31.423f,11.063f*S,.689f,.095f,Greywood);
    if (Region==Regions::Boreal)
    {
        // The drift stays centred on the 10.349 m return wall. Keep
        // even the end of the drift off the approach to the outer post.
        B.ball(31.654f,10.349f*S,.906f,.47f,2.111f,.144f,0xc8d5dd);
        for (int I=0; I<4; ++I)
            B.cone(31.391f,(9.8f+.208f*I)*S,.827f,.072f,.083f,.17f+.06f*(I%3),
                   0xc8d5dd,0,180);
    }
}

namespace Garden
{
constexpr unsigned Earth=0x482f25, Clod=0x624230;
constexpr unsigned Shade=0x416034, Leaf=0x70913d, Tip=0xa5af43;
constexpr unsigned Wheat=0xffc04f, Husk=0xd88732, Sun=0xffdf82;

// Reclaimed wagon boards with the old hub irons still on both ends.
// The stakes, uncovered roots, bait tin and new shoots are separate
// groups. Leave the centre low and the two long planting rows bare.
void bed(Brush& B)
{
    B.box(0,0,.065f,1.827f,1.827f,.134f,Earth);
    for (float S:{-1.f,1.f})
    {
        B.box(.933f*S,0,.123f,.094f,1.962f,.246f,Beam);
        // The thin board at the back clears the bait tin at (.66,.74).
        const float Board=S>0 ? .068f:.094f;
        B.box(0,(.98f-Board*.5f)*S,.119f,1.774f,Board,.242f,Oak);
        B.box(.968f*S,0,.153f,.026f,1.784f,.136f,Fir);
        B.box(0,.971f*S,.091f,1.779f,.019f,.089f,Fir);
        B.box(.942f*S,.348f*S,.244f,.05f,.735f,.011f,Oak);
        B.box(.897f*S,-.332f*S,.209f,.023f,.71f,.052f,Earth);
        // Dark staining below two drainage holes.
        for (float Y:{-.411f,.374f})
        {
            B.box(.977f*S,Y,.069f,.019f,.084f,.11f,Beam);
            B.tube(.984f*S,Y,.109f,.052f,.052f,.024f,Iron,0,90);
        }
        B.tube(.977f*S,.106f,.129f,.19f,.19f,.025f,Zinc,0,90);
        B.tube(.99f*S,.106f,.129f,.131f,.131f,.034f,Iron,0,90);
        B.tube(1.007f*S,.106f,.129f,.064f,.064f,.027f,Zinc,0,90);
        for (float T:{-1.f,1.f})
        {
            B.box(.925f*S,.921f*T,.121f,.143f,.143f,.245f,Iron);
            B.box(.974f*S,.765f*T,.144f,.039f,.216f,.087f,Zinc);
            B.box(.779f*S,.971f*T,.138f,.222f,.034f,.081f,Zinc);
            B.box(.93f*S,.917f*T,.23f,.139f,.15f,.048f,Zinc);
            B.tube(.927f*S,.921f*T,.25f,.061f,.061f,.019f,Iron);
            B.tube(.983f*S,.691f*T,.143f,.044f,.044f,.031f,Iron,0,90);
            B.tube(.701f*S,.986f*T,.141f,.043f,.043f,.029f,Iron,0,0,90);
        }
    }
    // Low aggregate and a few pale chips at the sides of the furrows.
    // Tops sit below the spent roots on the separate turned-bed mesh.
    for (int I=0;I<47;++I)
    {
        const float X=((I*73)%167-83)*.0093f;
        const float Y=((I*31+67)%131-65)*.012f;
        B.ball(X,Y,.116f,.048f+.013f*(I%7),.061f+.018f*(I%6),.041f,
               I%8 ? Clod:Fieldstone,I*71.f);
    }
}

void can(Brush& B)
{
    constexpr float X=.04f,Y=.718f;
    B.tube(X,Y,.236f,.289f,.262f,.216f,Petrol);
    B.tube(X,Y,.14f,.303f,.275f,.025f,Iron);
    B.tube(X,Y,.325f,.303f,.274f,.043f,Zinc);
    B.tube(X,Y,.348f,.259f,.232f,.009f,Iron);
    B.tube(X,Y,.349f,.239f,.205f,.01f,Petrol);
    // An old bail with a short wooden grip.
    for (float S:{-1.f,1.f})
    {
        B.box(X+.139f*S,Y,.391f,.023f,.044f,.19f,Iron,0,-4*S);
        strut(B,X+.135f*S,Y,.48f,X+.078f*S,Y,.519f,.024f,Iron);
        pin(B,X+.151f*S,Y,.317f,.034f,Zinc);
    }
    B.tube(X,Y,.517f,.051f,.043f,.181f,Fir,0,90);
    strut(B,X+.095f,Y,.304f,X-.226f,Y,.346f,.015f,Zinc);
    B.tube(X-.194f,Y,.298f,.046f,.05f,.304f,Zinc,0,44);
    B.tube(X-.301f,Y,.409f,.111f,.115f,.038f,Iron,0,44);
    B.tube(X-.32f,Y,.425f,.095f,.101f,.012f,Zinc,0,44);
}

void tapered(Brush& B,int Profile,V From,V To,V Outside,float Depth,float Span,unsigned Dye)
{
    const auto Q=FRotationMatrix::MakeFromZX(To-From,Outside).Rotator();
    const V P=(From+To)*.5;
    B.ball(float(P.X),float(P.Y),float(P.Z),Depth,Span,float((To-From).Size()),Dye,
           float(Q.Yaw),float(Q.Pitch),float(Q.Roll));
    B.pieces.back().kind=Profile;
}

void reed(Brush& B,V P,int Index,bool bYoung)
{
    const double Phase=2.3999632*Index;
    const V Wind(.063+.045*std::cos(Phase),.048*std::sin(Phase),0);
    const double Stem=(.458+.039*((Index*5)%7))*(bYoung ? .68:1.);
    const V Joint=P+V(0,0,Stem*.48);
    const V Crown=P+Wind+V(0,0,Stem);
    tapered(B,Sculpt::Tendon,P,Joint+V(0,0,.046),V(1,0,0),.055f,.051f,Shade);
    tapered(B,Sculpt::Tendon,Joint,Crown+V(0,0,.058),V(1,0,0),.042f,.041f,Leaf);
    // Folded blades with a raised midrib, paired on alternating nodes.
    for (int I=0; I<6; ++I)
    {
        const double A=Phase+I*2.4;
        const V Out(std::cos(A),std::sin(A),0);
        const V Base=P+V(0,0,Stem*(.078+.118*I))+Wind*(I<4 ? 0.:(I-3)*.193);
        const double Spread=.206-.017*I;
        const V End=Base+Out*Spread+V(0,0,.156+.036*((I+Index)%5));
        tapered(B,Sculpt::Scale,Base,End,V::UpVector,.041f,.129f-.01f*I,I<2 ? Shade:I<5 ? Leaf:Tip);
    }
    const V Axis=(Wind*.74+V(0,0,.233+.009*(Index%4)))*(bYoung ? .81:1.);
    const V End=Crown+Axis;
    tapered(B,Sculpt::Tendon,Crown-V(0,0,.028),End,V(1,0,0),.095f,.093f,Husk);
    for (int I=0;I<7;++I)
    {
        const double A=Phase+I*2.29;
        const V Out(std::cos(A),std::sin(A),0);
        const V Node=Crown+Axis*(I*.123-.03);
        const V Peak=Node+Axis*.34+Out*(.079-.006*I);
        tapered(B,Sculpt::Scale,Node,Peak,Out,.051f,.079f-.003f*I,I>4 ? Sun:Wheat);
    }
    tapered(B,Sculpt::Scale,End-Axis*.222,End+Axis*.13,V(1,0,0),.04f,.055f,Sun);
}

void crop(Brush& B,bool bRipe)
{
    bed(B);
    can(B);
    if (!bRipe) return;
    // Two younger shoots fill the gaps in the cut rows. Keep the bail
    // accessible at the far side and leave the neighbouring tin clear.
    for (int I=0;I<12;++I)
    {
        if (I==10) continue;
        const V Root((I%3-1)*.533+.043*std::sin(I*2.49),
                     -.579+.359*(I/3)+.054*std::cos(1.66*I),.104);
        reed(B,Root,I,false);
    }
    reed(B,V(-.267,-.37,.102),16,true);
    reed(B,V(.279,.138,.109),19,true);
}
} // namespace Garden
} // namespace Joinery

void gate(Brush& B,int Stage,int Lane)
{
    if (Lane<0 || Lane>2 || Stage<0 || Stage>2) return;
    using namespace Joinery;
    footings(B,Lane,Stage==0);
    if (!Stage) return;
    rails(B,Lane,Stage==2);
    switch (Lane)
    {
    case 0: forgePatch(B); break;
    case 1: railPatch(B); break;
    case 2: riverPatch(B); break;
    }
    if (Stage==2) plate(B,Lane);
}

void entrance(Brush& B,unsigned Seed)
{
    using namespace Joinery;
    const auto Region=Regions::biome(Seed);
    for (float S:{-1.f,1.f})
    {
        const float High=S<0 ? 5.743f:5.254f;
        const float Low=S<0 ? 4.686f:4.781f;
        telegraph(B,9.f*S,High,Region==Regions::Boreal);
        telegraph(B,3.f*S,Low,Region==Regions::Boreal);
        wire(B,PoleX-.58f,S,High+.196f,Low+.196f,.564f);
        wire(B,PoleX+.58f,S,High+.196f,Low+.196f,.771f);
        breasting(B,S,Region);
    }
    bell(B);
    brokenArm(B);
}

void plot(Brush& B,bool bRipe)
{
    Joinery::Garden::crop(B,bRipe);
}
}
