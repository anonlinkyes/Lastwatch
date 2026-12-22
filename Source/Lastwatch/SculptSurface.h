#pragma once
#include "CoreMinimal.h"
#include "SculptProfiles.h"

namespace Watch::Sculpt
{
// Rest coordinates are in a unit box, centred at zero. The same mesh
// functions serve the offline artist's bake, ornament fitting and tests.
struct FMark
{
    FVector P=FVector::ZeroVector;
    FVector Normal=FVector::UpVector;
    FVector Tangent=FVector::ForwardVector;
    FVector2f UV=FVector2f::ZeroVector;
    float Value=1.f;
};
struct FModel
{
    TArray<FMark> Nodes;
    TArray<FIntVector> Triangles;
    void Build(int Kind);
};
void Samples(int Kind,TArray<FVector>& Result);
// Intersection along -X from outside the front of the sculpture.
double Front(int Kind,double Y,double Z); // returns -1 outside
}
