#pragma once
#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UMaterialInstanceDynamic;

namespace Valley
{
    enum ELayer : uint8 { Shale, Drift, Dune, Tide, Bark, Foliage, Canopy, CartTrack, LayerCount };
    using FLayers = TArray<TObjectPtr<UMaterialInstanceDynamic>>;

    // Input in metres and sRGB. The procedural section stores linear vertex
    // colours and sharp, correctly wound triangle normals in centimetres.
    struct FCanvasMesh
    {
        TArray<FVector> Positions;
        TArray<FVector> Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        TArray<uint32> Swatches; // Original sRGB before face lighting. One per triangle.
        TArray<FLinearColor> Colors;
        FRandomStream Random{970015};
        float Span(float Min, float Max) { return Random.FRandRange(Min, Max); }
        void Face(const FVector& A, FVector B, FVector C, uint32 Rgb,
                  const FVector& Outward = FVector::UpVector, float Brightness = 1.f);
        void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, uint32 Rgb,
                  const FVector& Outward = FVector::UpVector, float Brightness = 1.f)
        {
            Face(A,B,C,Rgb,Outward,Brightness);
            Face(A,C,D,Rgb,Outward,Brightness);
        }
    };

    struct FStream;
    void Request(TSharedPtr<FStream>& Stream,uint32 Seed,bool Journey);
    bool Advance(FStream& Stream,AActor* Scene,USceneComponent* Parent,const FLayers& Layers);
}
