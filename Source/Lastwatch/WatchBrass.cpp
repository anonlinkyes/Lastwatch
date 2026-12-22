#include "WatchScene.h"
#include "WatchGame.h"
#include "ArsenalRig.h"
#include "Components/SceneComponent.h"

void AWatchScene::PoseBrass(const Watch::Match& State,float DeltaSeconds)
{
    namespace B=Watch::CaseMotion;
    const auto& P=State.players[Viewer];
    const FVector Position(P.x*100.,P.y*100.,P.z*100.);
    if(bTitle || !P.active || !P.armed() || State.clock<BrassClock || BrassShots>P.shots || BrassShots==INDEX_NONE)
    {
        Casings.Reset();
        Spent={};
        BrassClock=State.clock;
        BrassShots=bTitle ? INDEX_NONE : P.shots;
        BrassLocation=Position;
        BrassCarry=FVector::ZeroVector;
        return;
    }
    const float Step=State.clock-BrassClock;
    if(Step>.0001f)
    {
        const FVector Travel=Position-BrassLocation;
        if(Travel.Size()>825.f*Step+3.f) BrassCarry=FVector::ZeroVector;
        else BrassCarry=FMath::VInterpTo(BrassCarry,Travel/Step,Step,19.f);
        BrassClock=State.clock;
        BrassLocation=Position;
    }
    const auto Socket=[&](int32 Id,int32 Chamber)
    {
        const FVector Port=Watch::ArsenalArt::ejectionPort(Id,Chamber);
        FTransform T=RifleRoot->GetComponentTransform();
        if(B::retained(Id) && Equipped.Magazine.IsValid()) T=Equipped.Magazine->GetComponentTransform();
        T.SetLocation(T.TransformPosition(Port));
        // The opening rotates with the cylinder. The ejector travels along the frame.
        if(Id==5) T.SetRotation(RifleRoot->GetComponentQuat());
        T.SetScale3D(FVector::OneVector);
        return T;
    };
    for(auto& Live:Casings) Live.tickAge(DeltaSeconds);
    const int32 Immediate=Spent.fired(P.weapon,P.shots-BrassShots);
    Spent.reconcile(P.weapon,P.ammo);
    Spent.reconcile(P.other,P.otherAmmo);
    const int32 Delayed=Spent.opened(P.weapon,ReloadPhase);
    BrassShots=P.shots;
    if(RifleRoot.IsValid())
    {
        for(int32 I=0;I<Immediate+Delayed;++I)
        {
            if(Casings.Num()>=B::MaxLive) Casings.RemoveAt(0,1,EAllowShrinking::No);
            const int32 Newer=Delayed ? 0 : Immediate-1-I;
            const int32 Chamber=Delayed ? I : 0;
            auto& New=Casings.Add_GetRef(B::Case::launch(P.weapon,Chamber,uint32(P.shots-Newer),
                P.caliber,Socket(P.weapon,Chamber),BrassCarry));
            New.synchronize(DeltaSeconds,Newer,P.shotDelay());
        }
    }
    for(int32 I=Casings.Num()-1;I>=0;--I)
    {
        auto& Piece=Casings[I];
        if(Piece.age>=B::Lifetime)
        {
            Casings.RemoveAt(I,1,EAllowShrinking::No);
            continue;
        }
        const double T=Piece.age;
        if(Piece.attached)
        {
            // Follow the weapon until the bolt opens. From there the previous
            // view can rotate or translate freely without dragging the case.
            if(RifleRoot.IsValid() && P.weapon==Piece.id)
            {
                const auto Here=Socket(Piece.id,Piece.chamber);
                const FQuat Change=Here.GetRotation()*Piece.start.Inverse();
                Piece.speed=Change.RotateVector(Piece.speed-BrassCarry)+BrassCarry;
                Piece.port=Here.GetLocation();
                Piece.start=Here.GetRotation();
            }
            if(T<0.) continue;
            Piece.attached=false;
        }
        if(Piece.motion.ticks<0) Piece.clearRelease(State,Viewpoint);
        B::Impact At;
        Piece.advance(State,T,At);
        const auto Pose=Piece.motion.display(T);
        if(At.gain>0.f)
        {
            Audio.CaseLand(Piece.id,At.location,Viewpoint,float(ViewAngles.Yaw),
                At.gain*(B::retained(Piece.id)?.72f:1.f),At.material,At.scrape);
#if WITH_DEV_AUTOMATION_TESTS
            if(!Piece.landed && FApp::IsUnattended() && (FParse::Param(FCommandLine::Get(),TEXT("WatchMotionStudy")) ||
                                       FParse::Param(FCommandLine::Get(),TEXT("WatchGallery"))))
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH BRASS model=%d chamber=%d drop=%.3f travel=%.1f"),
                    Piece.id,Piece.chamber,At.time,FVector::Dist2D(Piece.port,At.location));
#endif
            Piece.landed=true;
        }
        const double Size=1.-FMath::SmoothStep(double(B::Lifetime)-.34,double(B::Lifetime),T);
        const double Half=Piece.length*.5;
        const bool Hull=Piece.id>=6 && Piece.id<=8;
        // The engine cylinder is 100 cm high about its local Z axis.
        const FQuat Turn=Pose.rotation*FQuat(FVector::RightVector,UE_HALF_PI);
        auto Ring=[&](int32 Slot,double Offset,double Radius,double Length)
        {
            const FVector Scale=FVector(2*Radius,2*Radius,Length)*(.01*Size);
            const FVector Center=Pose.location+Pose.rotation.GetAxisX()*(Offset*Size);
            Poses[StrikeSlots[Slot]].Add(FTransform(Turn,Center,Scale));
        };
        Ring(Hull?8:5,0,Piece.radius,Piece.length);
        Ring(Hull?5:6,-Half+(Hull?.56:.085),Piece.radius*1.075,Hull?1.16:.19);
        if(!Pose.settled || FVector::DistSquared(Viewpoint,Pose.location)<270.*270.)
            Ring(7,Half,Piece.radius*.82,.04);
    }
}
