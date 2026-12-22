#include "GateMotion.h"
#include "TownGuard.h"
#include "HouseFronts.h"

namespace Watch::GateMotion
{
namespace Fracture
{
using V=FVector;
using R=FRotator;
using namespace SurvivorArt::Salvage;

V anchor(int Lane) { return V(1000,600*(Lane-1),0); }

double ramp(double A,double B,double T)
{
    const double U=FMath::Clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}

// The centre sleeper, stone curb and raised sockets remain in the static
// open variant. Blend down their edges so a sliding end never drops a step.
double ground(double X,double Y)
{
    X=FMath::Abs(X);
    Y=FMath::Abs(Y);
    const double Stud=FMath::Min(FMath::Abs(Y-69.5),FMath::Abs(Y-208.5));
    const double Socket=(1.-ramp(11.,19.,Stud))*(1.-ramp(20.,31.,X));
    const double Paving=7.*(1.-ramp(34.,47.,X))+2.2*(1.-ramp(19.,31.,X));
    return 1.55+(Paving+2.55*Socket)*(1.-ramp(223.,237.,Y));
}

// One transform for a whole plank, including its pegs and ragged ends.
// Cache support samples once. Pitch and roll can change which corner
// lands first. The gate is too long for a centre-height ground clamp.
struct Timber
{
    Brush Art;
    TArray<V> Points;
    V Pivot=V::ZeroVector;
    V Launch=V::ZeroVector;
    R Impact=R::ZeroRotator, Rest=R::ZeroRotator;
    double Touch=.3, Bounce=.14, Delay=0., Skid=0.;
    FTransform Landed=FTransform::Identity;

    void sample(const Piece& P)
    {
        const V Offset=V(P.x,P.y,P.z)*100.-Pivot;
        const V Half=V(P.sx,P.sy,P.sz)*50.;
        const auto Q=R(P.pitch,P.yaw,P.roll).Quaternion();
        if(P.kind==0)
        {
            for(int I=0;I<8;++I)
                Points.Add(Offset+Q.RotateVector(V(I&1?1:-1,I&2?1:-1,I&4?1:-1)*Half));
            return;
        }
        for(int I=0;I<8;++I)
        {
            const double A=I*(UE_DOUBLE_PI/4.);
            const double X=FMath::Cos(A),Y=FMath::Sin(A);
            Points.Add(Offset+Q.RotateVector(V(X,Y,-1)*Half));
            if(P.kind==3) Points.Add(Offset+Q.RotateVector(V(X,Y,1)*Half));
        }
        if(P.kind==1) Points.Add(Offset+Q.RotateVector(V(0,0,Half.Z)));
    }

    double floorAt(const V& Position,const FQuat& Turn) const
    {
        double Z=0.;
        for(const auto& Corner:Points)
        {
            const V U=Turn.RotateVector(Corner);
            Z=FMath::Max(Z,ground(Position.X+U.X,Position.Y+U.Y)-U.Z);
        }
        return Z;
    }

    V airborne(double T) const
    {
        // Rapid initial separation and a short skid as the broken ends
        // dig in. The vertical component follows gravity up to impact.
        const double Slide=T<=.27 ? T:.27+.129*(1.-FMath::Exp(-7.75*(T-.27)));
        // Only the split rails slide outward as the broken scarf joint
        // releases. Leave the heavy posts and ironwork on their own arcs.
        const double Across=Launch.Y*Slide+Skid*ramp(.135,.51,T);
        return Pivot+V(Launch.X*Slide,Across,T*(Launch.Z-490.*T));
    }

    void prepare()
    {
        Points.Reserve(int32(Art.pieces.size())*10);
        for(const auto& P:Art.pieces) sample(P);
        // Solve the landing for the first leaning edge. All assembly
        // work happens once, never in the live damage path.
        const auto Q=Impact.Quaternion();
        double Low=FMath::Max(0.,Launch.Z/980.),High=.72;
        for(int Step=0;Step<13;++Step)
        {
            const double T=.5*(Low+High);
            const V At=airborne(T);
            if(At.Z>floorAt(At,Q)) Low=T; else High=T;
        }
        Touch=High;
        Landed=flight(1.1);
    }

    FTransform flight(double T) const
    {
        const double Since=T-Touch;
        const double U=FMath::Min(1.,T/Touch);
        // After the first end catches, keep turning over that contact.
        // One short overshoot, followed by the much smaller second tap.
        const R Angle=Since<0. ? Impact*(U*(.86+.14*U)) :
            Rest+(Impact-Rest)*(FMath::Exp(-14.*Since)*FMath::Cos(31.*Since));
        const FQuat Q=Angle.Quaternion();
        V At=airborne(T);
        const double Surface=floorAt(At,Q);
        At.Z=Since<0 ? FMath::Max(At.Z,Surface):Surface;
        if(Since>0. && Since<1.46*Bounce)
        {
            const double Fall=Since<Bounce ? Since:Since-Bounce;
            const double Span=Since<Bounce ? Bounce:.46*Bounce;
            At.Z+=490.*Fall*(Span-Fall);
        }
        return FTransform(Q,At-Q.RotateVector(Pivot));
    }

    FTransform motion(double T,const V& Gate) const
    {
        FTransform Frame=T>=1.1 ? Landed:flight(T);
        Frame.AddToTranslation(Gate-V(0,0,54.*ramp(1.20+Delay,Duration-.025,T)));
        return Frame;
    }
};

bool nearValue(float A,float B) { return FMath::Abs(A-B)<.0006f; }

void cut(Brush& B,Piece P,float Start,float End)
{
    const float A=FMath::Max(Start,P.y-.5f*P.sy);
    const float D=FMath::Min(End,P.y+.5f*P.sy);
    if(D-A<.009f) return;
    P.y=(A+D)*.5f;
    P.sy=D-A;
    B.pieces.push_back(P);
}

void plank(Timber& Board,const Brush& Source,int Index,int Lane)
{
    Brush& B=Board.Art;
    const int Row=Index/2;
    const float Side=Index%2 ? 1.f:-1.f;
    const int Seed=(5*Lane+7*Index)%9;
    const float Edge=.41f+.041f*Row+.014f*Seed;
    const float Start=Side>0 ? Edge:-2.269f,End=Side>0 ? 2.269f:-Edge;
    const float Z=.1935f+.215f*Row;
    // The actual gate carries three rows of scarfed boards. Preserve
    // seams, lane tint and tool marks on each board up to its fresh cut.
    for(auto P:Source.pieces)
    {
        if(nearValue(P.x,-.062f) && P.sy>4.f)
        {
            P.z=Z;
            P.sz=.203f;
            cut(B,P,Start,End);
        }
        else if((nearValue(P.x,-.135f) || nearValue(P.x,-.155f) || nearValue(P.x,-.156f))
                && FMath::Abs(P.z-Z)<.098f)
            cut(B,P,Start,End);
        else if(nearValue(P.x,-.157f) && nearValue(P.sz,.632f) && P.y*Side>0)
        {
            P.z=Z; P.sz=.202f;
            B.pieces.push_back(P);
        }
        else if(Row==2 && (nearValue(P.x,-.118f) || nearValue(P.x,-.219f)) && P.sy>4.f)
            cut(B,P,Start,End);
        else if(Row==2 && P.y*Side>1.9f && P.z>.73f && P.x<0 && P.sy<.24f)
            B.pieces.push_back(P);
    }
    // Pale end grain and two uneven tongues split off with the face.
    B.box(-.075f,Side*Edge,Z,.151f,.012f,.193f,Split);
    for(int I=0;I<2;++I)
    {
        const float Length=.063f+.013f*((I*5+Seed)%7);
        B.box(I ? -.106f:-.049f,Side*(Edge-.44f*Length),Z+(I?.052f:-.038f),
              I?.072f:.092f,Length,I?.04f:.064f,I?Fir:Oak,3.f*Side,0,Side*(I?5.f:-6.f));
    }
    for(float Y:{.695f,2.085f})
        B.tube(-.16f,Side*Y,Z+.027f,.042f,.042f,.021f,Iron,0,90);

    Board.Pivot=V(-7.6,50.*(Start+End),Z*100.);
    Board.Launch=V(-54.-84.*Row-Seed,Side*(34.+2.*Seed),Row==0?72.:Row==1?22.:-53.);
    const double Turn=Side*(Seed%3-2.)*2.;
    const double Sweep=Side*((Row-1)*6.5+(Seed%4-1.5)*1.1);
    Board.Skid=Side*(26.5-1.8*Row);
    Board.Impact=R(-66.+Seed,Turn*.55+Sweep*.62,-Side*(4.+Seed*.36));
    Board.Rest=R(-90.,Sweep,0.);
    Board.Bounce=.126+.007*(Seed%4);
    Board.Delay=.055*(Seed%5);
}

void post(Timber& TimberPost,const Brush& Source,int Index,int Lane)
{
    const float Y=1.39f*Index-2.085f;
    for(const auto& P:Source.pieces)
        if(nearValue(P.y,Y) && P.x>.07f && P.z>.25f && P.sy<.23f)
            TimberPost.Art.pieces.push_back(P);

    const double Side=Y<0 ? -1.:1.;
    const double Swing=Side*(4.+3.*((Lane+Index)%4));
    TimberPost.Pivot=V(9.3,100.*Y,43.55);
    TimberPost.Launch=V(104.+7.*((Lane+Index)%4),Swing*2.,14.);
    TimberPost.Impact=R(-81.,Swing*.67,Side*9.);
    TimberPost.Rest=R(-98.,Swing,0.);
    TimberPost.Bounce=.104;
    TimberPost.Delay=.077*Index;
}

void brace(Timber& Chip,const Brush& Source,int Index,int Lane)
{
    const float Side=Index ? 1.f:-1.f;
    const float Y=Side*.695f;
    for(auto P:Source.pieces)
    {
        if(!nearValue(P.y,Y)) continue;
        if(nearValue(P.x,-.248f) && P.pitch>55.f)
        {
            // Only the nailed end follows the strap. The lower end
            // shatters at the foot, leaving the open sockets exposed.
            P.sx*=.6f; P.x+=.0384f; P.z+=.0878f;
            Chip.Art.pieces.push_back(P);
        }
        else if(nearValue(P.x,-.174f) || nearValue(P.x,-.208f))
            Chip.Art.pieces.push_back(P);
    }
    Chip.Art.box(-.269f,Y,.283f,.064f,.073f,.121f,Split,0,-19);
    Chip.Pivot=V(-21.,100.*Y,41.);
    Chip.Launch=V(-269.-18.*Lane,Side*(89.-11.*Lane),128.+Side*18.);
    Chip.Impact=R(-222.,Side*39.,Side*14.);
    Chip.Rest=R(-246.37,Side*56.,0.);
    Chip.Bounce=.172;
    Chip.Delay=.115*Index;
}

void crown(Timber& Rack,const Brush& Source,int Index,int Lane)
{
    const float Side=Index ? 1.f:-1.f;
    // Crop the sheared lower part of each shaft. Keep the actual iron
    // hoops, mismatched repair, spacing and tip angles of this lane.
    for(auto P:Source.pieces)
    {
        if(P.y*Side<.38f || P.z<.2f || P.x<.065f) continue;
        if((P.kind==3 || P.kind==1) && P.pitch<=-21.f)
        {
            if(P.sz>.6f)
            {
                const auto Rise=R(P.pitch,0,0).RotateVector(V(0,0,.117));
                P.x+=float(Rise.X); P.z+=float(Rise.Z); P.sz-=.234f;
            }
            Rack.Art.pieces.push_back(P);
        }
    }
    Rack.Art.box(.226f,Side*1.277f,.532f,.078f,1.627f,.108f,Beam);
    Rack.Art.box(.267f,Side*1.277f,.534f,.027f,1.61f,.059f,Zinc);
    Rack.Pivot=V(30.,127.7*Side,68.);
    Rack.Launch=V(234.+Lane*9.,Side*32.,-48.);
    Rack.Impact=R(-50.,Side*9.,-Side*2.5);
    Rack.Rest=R(-64.,Side*12.,0.);
    Rack.Bounce=.114;
    Rack.Delay=.073*(1.+Index);
}

struct Assembly
{
    Timber Bodies[Count];
    explicit Assembly(int Lane)
    {
        Brush Planks,Armour;
        TownGuard::gate(Planks,1,Lane);
        TownGuard::gate(Armour,2,Lane);
        for(int I=0;I<Count;++I)
        {
            Timber& T=Bodies[I];
            if(I<OuterL) plank(T,Planks,I,Lane);
            else if(I<BraceL) post(T,Planks,I-OuterL,Lane);
            else if(I<CrownL) brace(T,Planks,I-BraceL,Lane);
            else crown(T,Armour,I-CrownL,Lane);
            T.prepare();
        }
    }
};

const Assembly& drawing(int Lane)
{
    static const Assembly Designs[]={Assembly(0),Assembly(1),Assembly(2)};
    return Designs[Lane];
}
} // namespace Fracture

void State::advance(int Hp,float Dt,bool InBattle)
{
    Hp=FMath::Clamp(Hp,0,120);
    // Treat the first observation, repairs, restarts and leaving the
    // defence as snapshots. No impact is inferred from a missing gate.
    if(!watching || !InBattle || previous<0 || Hp>previous || Dt<0.f || !FMath::IsFinite(Dt))
    {
        *this=State{};
        previous=Hp;
        watching=InBattle;
        return;
    }

    iron=FMath::Min(Duration,iron+Dt);
    wood=FMath::Min(Duration,wood+Dt);
    age=FMath::Min(Duration,age+Dt);
    if(age>=RecoilTime)
        deflection=velocity=0.;
    else
    {
        // Exact damped spring step. Repeated blows add velocity rather
        // than snapping the rail back to the start of a canned shake.
        constexpr double W=34.,K=12.5;
        const double C=FMath::Cos(W*Dt),S=FMath::Sin(W*Dt)/W,D=FMath::Exp(-K*Dt);
        const double Old=deflection;
        deflection=D*(Old*C+(velocity+K*Old)*S);
        velocity=D*(velocity*C-(K*velocity+(W*W+K*K)*Old)*S);
    }
    if(Hp<previous)
    {
        age=0.f;
        if(previous>60 && Hp<=60) iron=0.f;
        if(!Hp)
        {
            wood=0.f;
            deflection=velocity=0.;
        }
        else velocity=FMath::Min(84.,velocity+20.+2.8*(previous-Hp));
    }
    previous=Hp;
}

bool State::visible(int Index) const
{
    return Index>=0 && Index<Count && (Index>=CrownL ? iron:wood)<Duration;
}

FTransform State::standing(int Lane) const
{
    const FVector Base=Fracture::anchor(Lane);
    if(!recoil()) return FTransform(Base);
    const double Pitch=FMath::Clamp(deflection,-.75,1.72);
    const FQuat Turn=FRotator(Pitch,(Lane-1)*.055*Pitch,0.).Quaternion();
    const FVector Pin(0,0,8.);
    return FTransform(Turn,Base+Pin-Turn.RotateVector(Pin));
}

void make(Brush (&Parts)[Count],int Lane)
{
    for(auto& B:Parts) B.pieces.clear();
    if(Lane<0 || Lane>=3) return;
    const auto& Build=Fracture::drawing(Lane);
    for(int I=0;I<Count;++I) Parts[I]=Build.Bodies[I].Art;
}

bool pose(FTransform (&Bones)[Count],int Lane,const State& S)
{
    if(Lane<0 || Lane>=3 || !S.debris()) return false;
    const auto& Build=Fracture::drawing(Lane);
    const auto At=Fracture::anchor(Lane);
    for(int I=0;I<Count;++I)
    {
        if(!S.visible(I)) continue;
        Bones[I]=Build.Bodies[I].motion(I>=CrownL ? S.iron:S.wood,At);
    }
    return true;
}
}
