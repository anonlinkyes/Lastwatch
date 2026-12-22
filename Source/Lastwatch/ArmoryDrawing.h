#pragma once

#include "CoreMinimal.h"

namespace Watch::ArmoryDrawing
{
    // A watchkeeper's shaded working drawing. The art source is the actual
    // first-person weapon laid down on the counter. Fit all variations
    // of a model to one scale so the barrel actually grows on the page.
    inline constexpr int32 Width=1680, Height=312;
    enum Accent { None, Tube, Sight, Chamber };
    struct Record
    {
        int32 First=Width, Last=-1, Top=Height, Bottom=-1;
        int32 Pieces=0, Pixels=0;
    };
    bool make(int32 Model,int32 Parts,Accent Selection,bool Tag,bool Coil,
              TArray<FColor>& Paper,Record& Bounds,bool Primed=false);
}
