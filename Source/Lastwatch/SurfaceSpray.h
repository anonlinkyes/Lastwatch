#pragma once

#include "CoreMinimal.h"
#include "WatchCollision.h"

// Short cosmetic fragments. The server decides what the shot stopped at.
// A game client estimates the surface normal there and never changes damage.
namespace Watch::Spray
{
using Type=Collision::Material;
struct Fleck
{
    FVector velocity=FVector::ZeroVector;
    FVector size=FVector::ZeroVector;
    float lifetime=0, turn=0;
    int32 ink=0;
    bool spark=false;
};

// First nine material slots belong to brass and enemy effects.
enum Ink : int32 { Chip=9, Oak, Fibre, Gravel, Powder, Rime, Canvas, Coal, Tangerine, RawSteel, End };
inline constexpr uint32 Dyes[]={0xd5995bu,0x754632u,0xf1d194u,0x857c72u,0xd1ac79u,
    0xc0eff9u,0x509995u,0x493837u,0xff762bu,0xffe792u};
static_assert(End-Chip==UE_ARRAY_COUNT(Dyes));

inline int32 count(Type Material)
{
    switch(Material)
    {
    case Type::Metal: return 15;
    case Type::Wood: return 11;
    case Type::Stone: case Type::Ice: return 12;
    case Type::Cloth: return 5;
    default: return 8;
    }
}

inline Fleck cast(int32 Serial,Type Material,int32 I,FVector Direction,FVector Normal)
{
    const FVector Up=Normal.GetSafeNormal(1.e-8,FVector::UpVector);
    const FVector Tangent=FVector::CrossProduct(FMath::Abs(Up.Z)>.88 ? FVector::RightVector : FVector::UpVector,Up).GetSafeNormal();
    const FVector Across=FVector::CrossProduct(Tangent,Up);
    const FVector Glance=Direction-Up*(Up|Direction);
    FRandomStream R(int32(uint32(Serial)*48571u+uint32(I)*9601u+uint32(Material)*23u));
    const float A=I*2.399963f+R.FRandRange(-.43f,.43f);
    const float Weight=R.FRandRange(.53f,1.18f);
    const float Kick=R.FRandRange(.68f,1.26f);
    const FVector Fan=(Tangent*FMath::Cos(A)+Across*FMath::Sin(A))*R.FRandRange(.38f,1.1f);
    Fleck F;
    F.turn=R.FRandRange(-39.f,39.f);
    double Speed=139.,Rise=.71,Side=.58;
    F.lifetime=R.FRandRange(.235f,.411f);
    switch(Material)
    {
    case Type::Metal:
        F.spark=(I%5!=0);
        F.ink=F.spark ? (I%3 ? Tangerine : RawSteel) : Gravel;
        Speed=F.spark ? 458. : 153.;
        Rise=.39; Side=1.16;
        F.lifetime=F.spark ? R.FRandRange(.067f,.167f) : .29f;
        F.size=F.spark ? FVector(.069,.005,.005) : FVector(.025,.016,.012);
        break;
    case Type::Wood:
        F.ink=I%4==0?Fibre:I%3==0?Oak:Chip;
        Speed=183.; Rise=.79;
        F.size=FVector(R.FRandRange(.021f,.068f),.009,.0055);
        break;
    case Type::Stone: case Type::Ice:
        F.ink=Material==Type::Ice ? Rime : (I%3 ? Gravel : Coal);
        if(I==0 && Material==Type::Stone) { F.spark=true; F.ink=Tangerine; F.lifetime=.074f; }
        Speed=F.spark ? 395. : 187.; Rise=.561;
        F.size=F.spark ? FVector(.044,.006,.005) : FVector(.024,.017,.016);
        break;
    case Type::Cloth:
        F.ink=I%2 ? Canvas:Fibre;
        F.size=FVector(.028,.009,.004);
        Speed=103.; Rise=.29;
        break;
    default:
        F.ink=Material==Type::Sand ? Powder : (I%3 ? Coal : Oak);
        F.size=FVector(.017,.013,.013);
        Speed=139.; Rise=1.25; Side=.68;
        break;
    }
    F.velocity=(Fan+Up*Rise+Glance*Side)*Speed*Kick;
    F.size*=Weight;
    return F;
}

inline bool sample(const Fleck& F,float T,const FVector& Origin,const FVector& Normal,FTransform& Transform)
{
    if(T<0 || T>=F.lifetime || !FMath::IsFinite(T)) return false;
    const double Age=T, Fraction=T/F.lifetime;
    FVector Flight=F.velocity*Age-FVector(0,0,490.3325*Age*Age);
    // A small shard that falls back against the same surface is spent.
    if((Flight|Normal)<-.05) return false;
    const FVector Point=Origin+Flight+Normal*.76;
    if(Point.Z<0) return false;
    const FVector Rate=F.velocity-FVector(0,0,980.665*Age);
    const FQuat Spin=F.spark ? FQuat::Identity : FQuat(FVector::RightVector,F.turn*Age);
    const FQuat Rotation=Rate.Rotation().Quaternion()*Spin;
    const double Scale=1.-Fraction*Fraction;
    Transform=FTransform(Rotation,Point,F.size*Scale);
    return true;
}
}
