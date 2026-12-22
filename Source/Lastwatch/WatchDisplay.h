#pragma once
#include "CoreMinimal.h"

namespace Watch::Display
{
    struct Mode
    {
        FIntPoint size;
        bool borderless;
    };
    // Native and oversized presets must never create a decorated window
    // against a desktop edge. Leave room for the title bar at high scale.
    inline Mode fit(FIntPoint request, FIntPoint screen, FIntPoint work, float dpi)
    {
        if (screen.X <= 0 || screen.Y <= 0) screen = FIntPoint(1920,1080);
        if (work.X <= 0 || work.Y <= 0) work = screen;
        const int32 margin = FMath::CeilToInt(24.f*FMath::Max(dpi,1.f));
        const bool full = request.X <= 0 || request.Y <= 0 ||
            request.X > work.X-margin || request.Y > work.Y-margin*3;
        return { full ? screen : request, full };
    }
}
