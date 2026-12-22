#include "WatchWeather.h"
#include "Valley.h"
#include "LandscapeRegions.h"

namespace Watch::Weather
{
namespace Fronts
{
enum EFront
{
    Fair, Breeze, LeafFall, Mist, Drizzle, Rain, Thunderhead, Flurry,
    Snow, WhiteWind, Dunes, Sirocco, DustStorm, SeaAir, SeaMist, Showers
};

struct FProfile
{
    const TCHAR* Name;
    float Rain, Snow, Dust, Wind, Storm, Cloud, Haze;
};

constexpr FProfile Profile[]={
    {TEXT("Clear"),       0,    0,    0,    .15f, 0,    .00f, .00f},
    {TEXT("Breeze"),      0,    0,    0,    .49f, 0,    .13f, .04f},
    {TEXT("Leaf fall"),   0,    0,    0,    .72f, 0,    .22f, .08f},
    {TEXT("Mist"),        0,    0,    0,    .17f, 0,    .63f, .93f},
    {TEXT("Drizzle"),     .31f, 0,    0,    .28f, 0,    .96f, .68f},
    {TEXT("Rain"),        .72f, 0,    0,    .45f, 0,    .99f, .87f},
    {TEXT("Storm"),       1,    0,    0,    .90f, 1,    1,    1},
    {TEXT("Flurries"),    0,    .36f, 0,    .41f, 0,    .35f, .23f},
    {TEXT("Snow"),        0,    .74f, 0,    .26f, 0,    .63f, .64f},
    {TEXT("Snow squall"), 0,    1,    0,    .86f, .88f, .92f, 1},
    {TEXT("Dry wind"),    0,    0,    .26f, .47f, 0,    .09f, .22f},
    {TEXT("Dust"),        0,    0,    .64f, .64f, .11f, .28f, .47f},
    {TEXT("Dust storm"),  0,    0,    1,    .91f, 1,    .76f, 1},
    {TEXT("Salt breeze"), 0,    0,    0,    .55f, 0,    .06f, .16f},
    {TEXT("Sea mist"),    0,    0,    0,    .37f, 0,    .49f, .86f},
    {TEXT("Showers"),     .42f, 0,    0,    .58f, 0,    .97f, .71f}
};
static_assert(Showers+1==UE_ARRAY_COUNT(Profile));

// Time advances continuously even across back-to-back days. Each front
// eases into the next, including the transition across the cycle seam.
constexpr int Cells=8;
constexpr EFront Route[Regions::BiomeCount][Cells]={
    {Fair,LeafFall,Drizzle,Rain,Thunderhead,Mist,Fair,Breeze},
    {Snow,Flurry,Fair,Breeze,Mist,Snow,WhiteWind,Flurry},
    {Dunes,Fair,Breeze,Dunes,Sirocco,DustStorm,Sirocco,Fair},
    {Rain,Showers,Fair,SeaAir,SeaMist,Rain,Thunderhead,SeaAir}
};

inline float ramp(float A,float B,float V)
{
    const float U=FMath::Clamp((V-A)/(B-A),0.f,1.f);
    return U*U*(3-2*U);
}
}

FState sample(unsigned Seed,float Time,int Biome,float Night)
{
    using namespace Fronts;
    FState W;
    W.Seed=Seed;
    W.Time=FMath::IsFinite(Time) ? FMath::Clamp(Time,0.f,1.e8f) : 0.f;
    W.Biome=Biome>=0 && Biome<Regions::BiomeCount ? Biome : Regions::Autumn;
    W.Night=FMath::IsFinite(Night) ? FMath::Clamp(Night,0.f,1.f) : 0.f;

    const uint32 Variant=(Seed>>2)*2654435761u;
    const int Shift=int(Variant>>29);
    const int Direction=(Variant & 0x10000u) ? -1 : 1;
    const auto Front=[&](int Cell)
    {
        return Route[W.Biome][(Shift+Cells+Direction*Cell)%Cells];
    };
    const int Length=25+int((Variant>>4)%10u);
    constexpr float Blend=8.f;
    const int Index=int(double(W.Time)/Length);
    const int Cell=Index%Cells;
    const float Seconds=float(double(W.Time)-double(Index)*Length);
    const float U=FMath::Clamp((Seconds+Blend-Length)/Blend,0.f,1.f);
    const float K=U*U*(3-2*U);
    const FProfile& A=Profile[Front(Cell)];
    const FProfile& B=Profile[Front(Cell+1)];
    W.Name=K<.5f ? A.Name : B.Name;
    W.Rain=FMath::Lerp(A.Rain,B.Rain,K);
    W.Snow=FMath::Lerp(A.Snow,B.Snow,K);
    W.Dust=FMath::Lerp(A.Dust,B.Dust,K);
    W.Storm=FMath::Lerp(A.Storm,B.Storm,K);
    // The deck beats the first drops to the village and lingers over
    // the road after the last one. Evaluate from the clock so late joins
    // and both directions across the route seam see the same ceiling.
    const FProfile& Previous=Profile[Front((Cell+Cells-1)%Cells)];
    constexpr float Lead=5.f, Tail=4.f;
    const bool Clearing=Previous.Rain>0 && A.Rain==0 && Seconds<Tail;
    const FProfile& From=Clearing ? Previous : A;
    const FProfile& To=Clearing ? A : B;
    const float WeatherMix=Clearing ? ramp(0,Tail,Seconds) :
        A.Rain==0 && B.Rain>0 ? ramp(Length-Blend-Lead,Length-Blend,Seconds) :
        A.Rain>0 && B.Rain==0 ? 0.f : K;
    const float Cloud=FMath::Lerp(From.Cloud,To.Cloud,WeatherMix);
    const float Haze=FMath::Lerp(From.Haze,To.Haze,WeatherMix);
    const float Deck=FMath::Lerp(From.Rain>0 ? 1.f:0.f,To.Rain>0 ? 1.f:0.f,WeatherMix);
    W.Clear=1.f-Cloud;

    // Integrate the smoothstep analytically. A gust adds to distance
    // travelled instead of multiplying the entire elapsed match time.
    double Period=0., Prefix=0.;
    for (int I=0; I<Cells; ++I)
    {
        const double Strength=Profile[Front(I)].Wind;
        Period+=Strength;
        if (I<Cell) Prefix+=Strength;
    }
    const double Phase=(Variant%997u)*.0063;
    const double Fast=1.45*W.Time+Phase, Slow=.37*W.Time+Phase;
    W.Wind=FMath::Lerp(A.Wind,B.Wind,K)+float(.059*FMath::Sin(Fast)+.029*FMath::Sin(Slow));
    W.WindSeconds=Length*(Period*(Index/Cells)+Prefix)
        +.5*Blend*(double(A.Wind)-Profile[Front(0)].Wind)
        +double(A.Wind)*Seconds+Blend*(double(B.Wind)-A.Wind)*U*U*U*(1.-.5*U)
        +(.059/1.45)*(FMath::Cos(Phase)-FMath::Cos(Fast))
        +(.029/.37)*(FMath::Cos(Phase)-FMath::Cos(Slow));

    if (W.Biome==Regions::Autumn)
        W.Leaves=FMath::Clamp(.24f+.97f*W.Wind-.69f*W.Rain,0.f,1.f);
    if (W.Biome==Regions::Island) W.Spray=.19f+.72f*W.Wind;
    if (W.Biome==Regions::Autumn || W.Biome==Regions::Island)
        W.Fireflies=W.Night*W.Clear*(1.f-W.Rain)*(1.f-.49f*W.Wind);

    // A single distant light behind cloud, then its delayed rumble.
    // Never alternate bright and dark frames or flash during dust/snow.
    if (Front(Cell)==Thunderhead)
    {
        const float Peak=Length*(.315f+.018f*float(((Variant>>14)+uint32(Index/Cells))%11u));
        const float T=Seconds-Peak;
        W.Flash=ramp(-1.12f,0,T)*(1.f-ramp(0,1.8f,T));
        W.Thunder=ramp(.87f,1.09f,T)*(1.f-ramp(1.77f,3.33f,T));
    }
    const float Shade=Deck*(1.f-.73f*W.Night);
    W.SunScale=1.f-Cloud*(.35f-.13f*W.Night)-.006f*Shade+.041f*W.Flash;
    W.SkyScale=1.f-Cloud*(.14f-.09f*W.Night)-.016f*Shade+.026f*W.Flash;
    W.FogScale=1.f+.44f*Haze*(1.f-.51f*W.Night);
    const float Damp=(W.Biome==Regions::Desert ? 0.f : Cloud)*(.97f-.37f*W.Night);
    W.Tint=FLinearColor(1.f-.21f*Damp+.08f*W.Dust,
                        1.f-.092f*Damp-.16f*W.Dust,
                        1.f+.048f*Damp+.038f*W.Snow-.37f*W.Dust);
    // Mute the blue above a wet street without crushing the night fill.
    const float Weight=Shade*(.62f+.38f*W.Rain);
    W.Tint*=FLinearColor(1.f-.18f*Weight,1.f-.24f*Weight,1.f-.29f*Weight);
    return W;
}

namespace Air
{
using Fronts::ramp;
enum EColour { Slate, Silver, Powder, Clay, Sand, Copper, Ochre, Russet, Amber, Foam };
static_assert(Foam+1==SwatchCount);
enum ELayer { Rain, Snow, Dust, Leaves, Fireflies, Spray };

// Each layer wraps a field fixed in world space. Panning or moving the
// eye cannot turn or drag the particles. The wrap lies outside the faded
// spherical volume, so the seam never crosses the visible part of a field.
constexpr double Radius=1210.;
inline double wrap(double V,double Centre)
{
    return V-2.*Radius*FMath::FloorToDouble((V-Centre+Radius)/(2.*Radius));
}

inline double fall(double Distance,double Period)
{
    return Distance-Period*FMath::FloorToDouble(Distance/Period);
}

struct FCloud
{
    FEmit Emit;
    const FState& W;
    FVector Eye, Forward;

    float weight(FVector Pt) const
    {
        const FVector Delta=Pt-Eye;
        const double D2=Delta.SizeSquared();
        if (D2<100.*100. || D2>=Radius*Radius) return 0;
        const float Distance=float(FMath::Sqrt(D2));
        const float Facing=float(FVector::DotProduct(Delta,Forward)/Distance);
        if (Facing<.28f) return 0;
        if (Wild::westStreet(W.Seed) && Market::underRoof(float(Pt.X*.01),float(Pt.Y*.01),float(Pt.Z*.01)))
            return 0;
        // Thin out at the muzzle and in the centre of the aiming cone.
        const float Reticle=1.f-.79f*ramp(.975f,.9998f,Facing);
        return Reticle*ramp(.28f,.46f,Facing)*ramp(100,216,Distance)
             *(1.f-ramp(955,1210,Distance))*(.62f+.00064f*Distance);
    }

    void scatter(ELayer Layer,int Capacity,float Strength) const
    {
        if (Strength<.001f) return;
        FRandomStream Noise(int32(W.Seed*198491317u+uint32(Layer)*1836311903u+941u));
        const double T=W.Time;
        const float Requested=Capacity*Strength;
        for (int I=0; I<Requested; ++I)
        {
            // Fixed draws per candidate preserve the stream through all
            // occlusion decisions, rain splashes and changes in density.
            const double X=Noise.GetFraction()*2.*Radius;
            const double Y=Noise.GetFraction()*2.*Radius;
            const float Phase=Noise.GetFraction();
            const float A=Noise.GetFraction(), B=Noise.GetFraction(), C=Noise.GetFraction();
            const float Fade=ramp(0,1,Requested-I);
            const double Drive=(.74+.48*A)*W.WindSeconds;
            const double Osc=T*(.87+.73*B)+Phase*6.2831853;
            FVector Pt;
            if (Layer==Rain)
            {
                const double Speed=841.+291.*B;
                const double Drift=33.*T+201.*Drive;
                const double Z=699.-fall(792.*Phase+T*Speed,792.);
                const double Rate=33.+201.*(.74+.48*A)*W.Wind;
                const double Along=Drift+Rate*FMath::Min(0.,Z-9.)/Speed;
                Pt=FVector(wrap(X+.37*Along,Eye.X),wrap(Y+Along,Eye.Y),FMath::Max(Z,9.));
                const float Size=Fade*weight(Pt);
                if (Size<.11f) continue;
                if (Z<9.)
                {
                    // The last 100 ms form two small ballistic kicks where
                    // the streak meets the dirt. Avoid a flat sheet of spray.
                    if (C<.42f) continue;
                    const double P=(9.-Z)/102.;
                    const double H=P*(1.-P);
                    if (H<.028) continue;
                    Pt.Z=4.+H*(18.+14.*A);
                    const FVector Spread=FVector(1.-2.*A,1.-2.*C,0)*(P*6.4);
                    for (int Side : {-1,1})
                    {
                        const FVector Grain=Pt+Spread*Side;
                        Emit(Silver,FTransform(FRotator(0,0,31.*Side),Grain,
                            FVector(.65,.65,1.66)*(.04*Size*H)));
                    }
                }
                else
                {
                    const FVector D=FVector(.37*Rate,Rate,-Speed).GetSafeNormal();
                    const double L=FMath::Min(2.*(Z-2.),13.+11.*C+5.*W.Storm);
                    const double Width=(.32+.29*C)*Size;
                    Emit(B>.76f ? Silver : Slate,FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D),
                         Pt,FVector(Width,Width,L)*.01));
                }
                continue;
            }

            if (Layer==Snow || Layer==Leaves)
            {
                const bool bLeaf=Layer==Leaves;
                const double Drift=(bLeaf?23.:12.)*T+(bLeaf?192.:149.)*Drive;
                const double Fall=(bLeaf?79.:61.)+66.*C;
                const double Sway=bLeaf?33.:15.;
                Pt=FVector(wrap(X+.37*Drift+Sway*FMath::Sin(Osc*1.71),Eye.X),
                           wrap(Y+Drift+Sway*FMath::Cos(Osc*1.29),Eye.Y),
                           679.-fall(679.*Phase+T*Fall,679.));
                const double Size=Fade*weight(Pt)*ramp(8,31,float(Pt.Z))*(1.-ramp(599,679,float(Pt.Z)));
                if (Size<.11) continue;
                const FQuat Turn=FRotator(52.*FMath::Cos(Osc*2.),Osc*103.,Osc*61.).Quaternion();
                if (bLeaf)
                {
                    // Two creased facets share a vein on their local X axis.
                    const double Scale=Size*(.0067+.0055*B);
                    const int Tint=A>.68f ? Copper : A>.23f ? Ochre : Russet;
                    for (int Side : {-1,1})
                    {
                        const FQuat Tilt=Turn*FQuat(FVector::ForwardVector,Side*.34);
                        const FVector Mid=Pt+Tilt.RotateVector(FVector(Side*.77,Side*1.1,0)*(Scale*100.));
                        Emit(Side==1 ? Tint : Tint==Ochre ? Copper : Russet,
                             FTransform(Tilt,Mid,FVector(6.6,2.2,.34)*Scale));
                    }
                }
                else
                {
                    const double Scale=Size*(.009+.012*A);
                    Emit(C>.78f ? Silver : Powder,FTransform(Turn,Pt,FVector(1.,.91,.43)*Scale));
                }
                continue;
            }

            if (Layer==Fireflies)
            {
                Pt=FVector(wrap(X+39.*FMath::Sin(Osc),Eye.X),wrap(Y+47.*FMath::Cos(Osc*.49),Eye.Y),
                           68.+72.*C+31.*FMath::Sin(Osc*.76));
                const float Light=.53f+.47f*float(FMath::Sin(Osc*1.4));
                const float Size=Fade*weight(Pt)*Light*ramp(86,290,float(FMath::Abs(Pt.Y)));
                if (Size>.13f)
                    Emit(Amber,FTransform(FQuat::Identity,Pt,FVector(Size*(.014+.012*A))));
                continue;
            }

            // A dry wind lifts sand low along the road. The island wind
            // instead picks up pale sea spray, strongest by either shore.
            const bool bSea=Layer==Spray;
            const double Drift=(bSea?46.:74.)*T+(bSea?176.:314.)*Drive;
            const double Rise=1.+FMath::Sin(Osc);
            Pt=FVector(wrap(X+.37*Drift+11.*FMath::Cos(Osc*2.),Eye.X),wrap(Y+Drift,Eye.Y),
                       11.+Phase*Phase*(bSea?151.:289.)+Rise*(17.+41.*C));
            double Size=Fade*weight(Pt);
            if (bSea) Size*=.14+.86*ramp(305,1010,float(FMath::Abs(Pt.Y)));
            if (Size<.12) continue;
            const FRotator Heading(19.*FMath::Cos(Osc),69.7,71.*B);
            const double Streak=bSea ? 1.8 : C>.83f ? 5.+4.*W.Wind : 1.6;
            Emit(bSea ? Foam : C<.55f ? Clay : Sand,
                 FTransform(Heading,Pt,FVector(Streak,1.,.72)*(Size*(.006+.008*B))));
        }
    }
};
}

void weather(FEmit Emit,const FState& W,FVector Eye,FRotator Look)
{
    const Air::FCloud Field{Emit,W,Eye,Look.Vector()};
    Field.scatter(Air::Rain,810,W.Rain);
    Field.scatter(Air::Snow,720,W.Snow);
    Field.scatter(Air::Leaves,78,W.Leaves);
    Field.scatter(Air::Dust,311,W.Dust);
    Field.scatter(Air::Spray,119,W.Spray);
    Field.scatter(Air::Fireflies,74,W.Fireflies);
}
}
