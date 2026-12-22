#pragma once

#include "FallOfHome.h"

// World-space optical volumes for the fire on Bracken Ferry's two quays.
// Keep the camera outside their entry faces. The stage still supplies
// falling beams, scattered coals, cinders and the timing of ignition.
namespace FerryWind
{
    using Frame=FallOfHome::FFrame;
    inline constexpr int32 First=FallOfHome::Flame0, Last=FallOfHome::Smoke1;

    struct FVolume
    {
        FVector Centre, Radius;
        float Bank=0;
        bool Soot=false;

        FTransform Pose(const FVector& Root) const
        {
            // The engine cube is one metre wide.
            return FTransform(FQuat::Identity,Centre+Root,Radius*.02);
        }
    };

    inline FVolume Sample(const Frame& Film,int32 Joint)
    {
        const auto& Base=Film.Pose[Joint];
        const bool Smoke=Joint>=FallOfHome::Smoke0;
        const FVector Point=Base.GetTranslation();
        const float Bank=(Joint-First+1)*(Point.Y>0?1.f:-1.f);
        if(Smoke)
        {
            const FVector Radius(316,186,474);
            return {Point+FVector(15,Point.Y>0?51.:-51.,353),Radius,Bank,true};
        }
        // Preserve the timing of the blown-out roof, then feed its loose
        // embers to the new fire on the planking below. Only the base of
        // the column follows the collapse. Hot gas still rises vertically.
        const FVector Scale=Base.GetScale3D();
        const double Rise=Scale.Z*142.;
        const double Width=Scale.X*154.;
        const double Depth=Scale.Y*97.;
        const FVector Radius(Width,Depth,Rise);
        const FVector Heel=Point+FVector(-5.,0.,Rise*.893);
        return {Heel,Radius,Bank,false};
    }
}
