#pragma once

#include "ArtTypes.h"

// Metres. A gate and a garden are local brushes. The entrance ornaments
// append to the existing village brush after its four lamp posts are in.
namespace Watch::TownGuard
{
    void gate(Brush& B,int Stage,int Lane);
    void plot(Brush& B,bool bRipe);
    void entrance(Brush& B,unsigned Seed);
}
