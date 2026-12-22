#pragma once
#include "CoreMinimal.h"

namespace Watch::SixTicket
{
    // A punched tag on 2.7 cm of wool. Track its suspension point in
    // world space. The wrist, the player's movement and the recoil of the
    // gun all contribute to the acceleration felt in the frame of the pin.
    // Keep local stops inside the measured stock and magazine clearances.
    struct Pendulum
    {
        FVector At=FVector::ZeroVector, Velocity=FVector::ZeroVector;
        FVector Angle=FVector::ZeroVector, Speed=FVector::ZeroVector;
        FQuat Frame=FQuat::Identity;
        bool Attached=false;

        void release() { Attached=false; }
        FRotator attitude() const { return FRotator(Angle.X,Angle.Y,Angle.Z); }

        FTransform swing(const FTransform& Mount,const FVector& Hinge,double Dt)
        {
            const FQuat Facing=Mount.GetRotation();
            const FVector Tip=Mount.TransformPosition(Hinge);
            const FVector Travel=Tip-At;
            const bool Jump=!Attached || Dt>.12 || Travel.SizeSquared()>100.*100. ||
                FMath::Abs(Facing|Frame)<.59;
            const bool Advance=Dt>1.e-5 && !Jump;
            const FVector Gravity=Facing.UnrotateVector(FVector(0,0,-981));
            FVector Acceleration=FVector::ZeroVector;
            double Torque=0;
            if(Advance)
            {
                const FVector V=Travel/Dt;
                const double Follow=1.-FMath::Exp(-26.*Dt);
                Acceleration=Facing.UnrotateVector(V-Velocity)*(Follow/Dt);
                Velocity+=Follow*(V-Velocity);
                Torque=FMath::Clamp(-.027*(Frame.Inverse()*Facing).Rotator().Yaw/Dt,-13.,13.);
            }
            const FVector Down=Gravity-Acceleration.GetClampedToMaxSize(1670.)*.64;
            const double Drop=FMath::Max(440.,-Down.Z);
            const FVector Aim(
                FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Down.X,Drop)),-19.4,19.4),
                Torque,
                FMath::Clamp(3.-FMath::RadiansToDegrees(FMath::Atan2(Down.Y,Drop)),-5.,18.));
            if(Jump)
            {
                Angle=Aim;
                Speed=Velocity=FVector::ZeroVector;
            }
            else if(Advance)
            {
                // Exact damped oscillator at a fixed goal during each sample.
                // Friction about the swivel damps yaw sooner than the bob.
                const auto Axis=[Dt](double& A,double& V,double Goal,double Drag,double K,
                                     double Low,double High)
                {
                    const double X=A-Goal;
                    const double F=FMath::Sqrt(K-Drag*Drag);
                    const double S=FMath::Sin(F*Dt)/F, C=FMath::Cos(F*Dt), Fade=FMath::Exp(-Drag*Dt);
                    A=Goal+(X*C+(V+X*Drag)*S)*Fade;
                    V=(V*C-(X*K+Drag*V)*S)*Fade;
                    if(A<Low || A>High)
                    {
                        A=FMath::Clamp(A,Low,High);
                        V*= -.128;
                    }
                };
                Axis(Angle.X,Speed.X,Aim.X,6.4,981./2.7,-23.,23.);
                Axis(Angle.Y,Speed.Y,Aim.Y,9.4,220.,-15.,15.);
                Axis(Angle.Z,Speed.Z,Aim.Z,7.1,981./2.7,-8.,22.);
            }
            Attached=true;
            At=Tip;
            Frame=Facing;
            return FTransform(attitude(),Hinge);
        }
    };
}
