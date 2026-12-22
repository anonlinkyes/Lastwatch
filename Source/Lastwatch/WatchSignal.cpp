#include "WatchScene.h"
#include "WatchGame.h"
#include "MercySignal.h"
#include "Components/PointLightComponent.h"

void AWatchScene::PoseSignal(const Watch::Match& State)
{
    namespace M=Watch::MercySignal;
    if(Lanterns.IsEmpty()) return;
    const float Time=bTitle ? TitleSeconds:State.clock;
    const float Health=bTitle ? 100.f:State.core;
    const int Links=bTitle ? 0:State.relics;
    const float Risk=1.f-FMath::Clamp(Health*.01f,0.f,1.f);
    const float Strain=FMath::Square(FMath::Square(FMath::Sin(Time*6.31f)*FMath::Cos(Time*2.3f)));
    const float Flutter=1.f+.063f*FMath::Cos(Time*2.432f)-Risk*Strain*.64f;
    const float Strength=Health>0 ? Flutter*(1.f-Risk*.36f)*(15.f+LastNight*27.f):0;
    auto* Lamp=Lanterns[0].Get();
    Lamp->SetIntensity(Strength);
    Lamp->SetLightColor(FMath::Lerp(FLinearColor(1.f,.415f,.09f),FLinearColor(1.f,.082f,.019f),Risk));
    if(FVector::DistSquared(Viewpoint,FVector(0,0,213))>7300.*7300. || Health<=0) return;

    FTransform Axes[M::Count];
    for(int I=0;I<M::Count;++I)
    {
        const auto A=M::pose(I,Time,Health,Links);
        Axes[I]=FTransform(FRotator(A.pitch,A.yaw,A.roll),FVector(A.x,A.y,A.z),FVector(A.scale));
    }
    for(const auto& Part:SignalParts)
        if(Axes[Part.Joint].GetScale3D().X>.001)
            Poses[Part.Slot].Add(Part.Rest*Axes[Part.Joint]);

    // Small flecks pass through the broken crown then drift on the wind.
    // Integrate the wind so flecks stay in world space as the view turns.
    const float Count=Links==7 ? 21.f:14.f;
    for(int I=0;I<int(Count);++I)
    {
        const float T=FMath::Frac(Time*(.231f+.017f*(I%4))+I*.618034f);
        const float A=I*2.39996f+T*3.4f;
        const float Rad=39.f+T*104.f;
        const float Size=FMath::Sin(T*UE_PI)*(.011f+.008f*(I%3))*(1.f-.65f*Risk);
        const FVector Here(Rad*FMath::Cos(A)+T*T*(.5f+Air.Wind)*25.f,Rad*FMath::Sin(A),
            168.f+T*253.f+12.f*FMath::Sin(A*3.f));
        Poses[MoteSlot].Add(FTransform(FRotator(38,110.f*T,Time*19.f),Here,FVector(Size,Size,Size*1.63f)));
    }
}
