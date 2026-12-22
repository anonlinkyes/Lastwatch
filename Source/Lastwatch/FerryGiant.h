#pragma once
#include "CoreMinimal.h"
#include "ArtTypes.h"

namespace FallOfHome::Giant
{
    // Fitted to the prologue's existing local poses. Units are metres.
    // The creature faces -X, the keeper's left hand reaches along +X.
    void build(Watch::Brush* Groups);
    void glove(Watch::Brush& PalmArt,Watch::Brush& FingerArt);
    double clearance(int Side,const FRotator& HandAngle,double Curl);
}
