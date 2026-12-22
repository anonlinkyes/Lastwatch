#pragma once

#include "CoreMinimal.h"
#include "FoeMotion.h"
#include "WatchMagicArt.h"

namespace Watch::Orra
{
    // Creature-side magic has a different palette and profile from keeper spells.
    // Use separate batches to keep it out of the weapon and spell swatches.
    enum Tint : int32 { Sinew, Cord, Brine, Bead, Salt, Cinder, Crack, Flint, Count };
    inline constexpr MagicArt::FSwatch Palette[]={
        {0,0x452e34,false},{0,0xffad51,true},{3,0x214758,false},{2,0x39a9a6,true},
        {0,0x85d8b6,true},{1,0x321d2c,false},{0,0xec4637,true},{1,0xcf3027,true}};
    static_assert(UE_ARRAY_COUNT(Palette)==Count);

    struct Link
    {
        FVector Base=FVector::ZeroVector;
        FVector Tip=FVector::ZeroVector;
        float Distance=0.f;
    };

    struct Echo
    {
        Link Hand[2];
        float Time=.25f;
        int32 Kind=INDEX_NONE;

        void reset() { *this=Echo{}; }
        // Returns the maximum conjured reach, once, on the frame of a hit.
        float capture(const FoeMotion::FState& S,const FTransform* Bones,const FTransform& Root,
            int32 Body,int32 Index,float Delta);
        void draw(MagicArt::FEmit Emit,const FoeMotion::FState& S,const FTransform* Bones,
            const FTransform& Root,int32 Body,int32 Index,float Clock,bool bEngaged=true) const;
    };
}
