#pragma once

#include "CoreMinimal.h"
#include "SurvivorArt.h"
#include "PortraitMotion.h"

// Local poses in centimetres. The scene supplies the actor's world transform,
// including jump height. Every instance uses Rest * Bones[Joint] * Floor.
namespace Watch::Villager
{
    enum Joint
    {
        Pelvis, Chest, Head, Eyes, Mouth,
        ThighL, ThighR, ShinL, ShinR, BootL, BootR,
        ArmL, ArmR, SleeveL, SleeveR, HandL, HandR,
        Book, Gun, MagazineWell, Bolt, Muzzle, FingersL, FingersR, Scarf,
        Focus, Brows, Braid, InnerBrows, LowerLip, LipCorners, Count
    };
    inline constexpr int32 AppearanceCount=SurvivorArt::Wardrobe::Variants;

    struct State
    {
        int32 SeenShots = -1;
        float ShotAge = 10.f, GreetAge = 10.f;
        float Cycle = 0.f, Effort = 0.f, Speed = 0.f, TravelYaw = 0.f;
        float Duck = 0.f, Tuck = 0.f, Land = 0.f, Gaze = 0.f, Attend = 0.f;
        float Sight = 0.f, Carry = 0.f, LastHurt = 0.f, HitSide = 1.f;
        float ClothPitch = 0.f, ClothVelocity = 0.f;
        float Comfort=0.f, Concern=0.f, Resolve=0.f, Spoken=0.f, LookElevation=0.f;
        bool bInAir = false, bWelcomed = false;
    };

    inline void Build(Brush* Parts, bool bMilitia, int32 Variant=0)
    {
        using namespace Woodcut;
        for (int32 I = 0; I < Count; ++I) Parts[I].pieces.clear();
        namespace Ward=SurvivorArt::Wardrobe;
        const auto& Fit=Ward::outfit(bMilitia,Variant);
        Ward::features(Fit,Parts[Head],Parts[Eyes],Parts[Focus],Parts[Brows],Parts[Mouth],
                       {&Parts[LowerLip],&Parts[InnerBrows],&Parts[LipCorners],-1});
        Ward::hair(Fit,Parts[Head],Parts[Braid]);
        Ward::coat(Fit,Parts[Chest],Parts[Pelvis],Parts[Scarf]);
        KeeperArt::limbs(Fit,Parts,bMilitia);
        if (!bMilitia)
        {
            Ward::ledger(Parts[Book]);
            return;
        }

        // Butt at the origin, barrel along +X. Separate receiver slide and
        // magazine make the reload readable even across the village.
        Brush& R = Parts[Gun];
        R.box(.108f,0,-.038f,.241f,.082f,.121f,oak,0,7);
        R.box(.005f,0,-.051f,.034f,.098f,.136f,ink,0,7);
        R.box(.304f,0,-.014f,.259f,.088f,.106f,iron);
        R.box(.251f,0,-.098f,.059f,.069f,.129f,timber,0,-17);
        R.box(.486f,0,-.018f,.184f,.096f,.095f,oak);
        R.tube(.689f,0,0,.042f,.042f,.374f,steel,0,90);
        R.tube(.868f,0,0,.062f,.062f,.051f,iron,0,90);
        R.box(.799f,0,.034f,.023f,.019f,.079f,iron);
        R.box(.29f,0,.052f,.166f,.066f,.037f,ink);
        R.tube(.302f,0,.089f,.062f,.062f,.158f,steel,0,90);
        R.tube(.384f,0,.089f,.052f,.052f,.011f,jade,0,90);
        for (float X : {.422f,.471f,.522f,.563f}) R.box(X,0,-.018f,.018f,.101f,.101f,timber);
        Parts[MagazineWell].box(.016f,0,-.078f,.095f,.074f,.169f,steel,0,10);
        Parts[MagazineWell].box(.031f,0,-.153f,.105f,.086f,.029f,ink,0,10);
        Parts[Bolt].box(0,0,0,.08f,.026f,.025f,steel);
        Parts[Bolt].ball(.03f,-.015f,0,.028f,.027f,.026f,brass);
        Parts[Muzzle].ball(.049f,0,0,.138f,.091f,.091f,0xffecbd,0,0,0,true);
        for (int32 I = 0; I < 3; ++I)
            Parts[Muzzle].cone(.129f,0,0,.063f,.043f,.231f,0xffb948,0,-79,120.f*I,true);
    }

    namespace Detail
    {
        inline float Ease(float Time, float From, float To)
        {
            const float T = FMath::Clamp((Time-From)/(To-From),0.f,1.f);
            return T*T*(3.f-2.f*T);
        }

        inline FTransform Pivot(FVector Centre, FRotator Angles)
        {
            const FQuat Q = Angles.Quaternion();
            return FTransform(Q,Centre-Q.RotateVector(Centre));
        }

        // Solve shoulder/elbow or hip/knee against the actual moving target.
        // Keep the bend on the side of the supplied pole, including at full
        // extension, and absorb small reach errors in the sleeve or trouser.
        inline void Limb(FTransform& First, FTransform& Second, FVector A, FVector B,
                         FVector Pole, double Upper, double Lower)
        {
            const FVector Line = B-A;
            const double D = FMath::Max(Line.Size(), .001);
            const FVector Axis = Line/D;
            const FVector Bend = (Pole-Axis*(Pole|Axis)).GetSafeNormal();
            const double Stretch = FMath::Max(1.,(D+.35)/(Upper+Lower));
            const double Along = (D*D + (Upper*Upper-Lower*Lower)*Stretch*Stretch)/(2.*D);
            const double Height = FMath::Sqrt(FMath::Max(0.,Upper*Upper*Stretch*Stretch-Along*Along));
            const FVector JointPos = A + Axis*Along + Bend*Height;
            auto Segment = [](FVector Start, FVector End, double Length)
            {
                const FVector V = End-Start;
                return FTransform(FQuat::FindBetweenNormals(FVector::DownVector,V.GetSafeNormal()),
                                  Start,FVector(1,1,V.Size()/Length));
            };
            First = Segment(A,JointPos,Upper);
            Second = Segment(JointPos,B,Lower);
        }
    }

    inline void Update(State& S, bool bMilitia, float Dt, float Clock, float TravelCm, float Crouch01,
                       bool bAirborne, float MoveYawRelativeDegrees, float PitchDegrees, int32 Shots,
                       float Reload01, bool bNearby, float LookYawRelativeDegrees, FTransform* Bones,
                       bool bAiming=false, bool bSprinting=false, float HurtSeconds=0.f, int32 Variant=0,
                       Portrait::Cue Delivery={})
    {
        using namespace Detail;
        if (bMilitia) Clock+=float(unsigned(Variant)%AppearanceCount)*1.749f;
        for (int32 I=0; I<Count; ++I) Bones[I] = FTransform::Identity;
        Dt = FMath::Clamp(Dt,0.f,.1f);
        auto Follow = [Dt](float& Value, float Goal, float Rate)
        {
            Value += (Goal - Value) * (1.f - FMath::Exp(-Dt*Rate));
        };
        if (S.SeenShots < 0) S.Sight = bAiming ? 1.f : 0.f;
        S.ShotAge = S.SeenShots >= 0 && Shots > S.SeenShots ? 0.f : FMath::Min(10.f,S.ShotAge+Dt);
        S.SeenShots = Shots;
        S.GreetAge = bNearby && !S.bWelcomed ? 0.f : FMath::Min(10.f,S.GreetAge+Dt);
        S.bWelcomed = bNearby;
        S.Land = S.bInAir && !bAirborne ? 1.f : S.Land * FMath::Exp(-Dt*14.f);
        S.bInAir = bAirborne;
        const float Travel = bMilitia && TravelCm < 110.f ? FMath::Max(0.f,TravelCm) : 0.f;
        Follow(S.Speed,Dt > 0 ? FMath::Min(900.f,Travel/Dt) : 0.f,13.f);
        Follow(S.Duck,bMilitia ? FMath::Clamp(Crouch01,0.f,1.f) : 0.f,19.f);
        Follow(S.Tuck,bAirborne ? 1.f : 0.f,bAirborne ? 11.f : 27.f);
        Follow(S.Effort,Ease(S.Speed,3.f,115.f),16.f);
        Follow(S.Attend,bNearby ? 1.f : 0.f,6.f);
        const float Running = Ease(S.Speed,170.f,660.f);
        if (HurtSeconds > S.LastHurt+.1f) S.HitSide = -S.HitSide;
        S.LastHurt = HurtSeconds;
        const float Flinch = Ease(HurtSeconds,.21f,.48f);
        const float Twist = Flinch * S.HitSide;
        const bool bCarry = bMilitia && (bSprinting || S.Speed > 680.f) && !bAiming &&
                            Reload01 < 0.f && S.ShotAge > .24f && !bAirborne;
        Follow(S.Carry,bCarry ? Running : 0.f,bCarry ? 12.f : 20.f);
        Follow(S.Sight,bAiming && Reload01<0.f ? 1.f : 0.f,17.f);
        const float Move = S.Effort * (1.f - S.Tuck);
        if (Travel > .015f)
        {
            S.TravelYaw = S.Effort < .3f ? MoveYawRelativeDegrees :
                FMath::FixedTurn(S.TravelYaw,MoveYawRelativeDegrees,Dt*700.f);
        }
        const float Radians = FMath::DegreesToRadians(S.TravelYaw);
        const float Forward = FMath::Cos(Radians), Sideways = FMath::Sin(Radians);
        // Faster runs lengthen the airborne part of a step. Sidesteps get a
        // wider stance and shorter contact patch so neither foot skids.
        const float Lateral = FMath::Abs(Sideways);
        const float Stride = (129.f+.28f*FMath::Max(0.f,S.Speed-135.f)-S.Duck*17.f)*(1.f-.12f*Lateral);
        const float Contact = FMath::Min(.57f,(68.f+Running*6.f-24.f*Lateral-13.f*S.Duck)/Stride);
        S.Cycle = FMath::Fmod(S.Cycle+Travel/Stride,1.f);
        const float Beat = 2.f*UE_PI*S.Cycle;
        const float Rock = FMath::Sin(Beat+.35f)*Move;
        const float Bounce = Move * (.5f-.5f*FMath::Cos(2.f*Beat));
        const float Breath = FMath::Sin(Clock*1.81f+.18f*FMath::Sin(Clock*.83f)) +
            .24f*FMath::Sin(Clock*3.62f+.66f);
        const float Drift = FMath::Sin(Clock*1.06f);
        const float Kick = FMath::Exp(-21.f*S.ShotAge)*FMath::Cos(32.f*S.ShotAge);
        const float ShoulderKick = Kick*(1.f-FMath::Exp(-126.f*S.ShotAge))*1.8f;
        const float Aim = FMath::Clamp(PitchDegrees,-85.f,85.f);
        const float Loading = Ease(Reload01,0.f,.14f)*(1.f-Ease(Reload01,.84f,1.f));
        // Read down the ledger one line at a time. The gaze anticipates
        // the finger. A visitor interrupts the work without snapping it shut.
        const float Reading=FMath::Fmod(Clock+.56f,11.72f);
        const float Work = bMilitia ? 0.f : (1.f-S.Attend)*
            Ease(Reading,1.34f,2.47f)*(1.f-Ease(Reading,7.41f,8.31f));
        const float TraceLine=FMath::Fmod(Reading+1.16f,1.59f);
        const float Across=Ease(TraceLine,.04f,1.16f)*(1.f-Ease(TraceLine,1.2f,1.58f));
        const float NextLine=Ease(TraceLine,1.14f,1.36f)*(1.f-Ease(TraceLine,1.36f,1.58f));
        const float Hello = !bMilitia ? S.Attend*Ease(S.GreetAge,.06f,.45f)*
            (1.f-Ease(S.GreetAge,1.34f,1.94f)) : 0.f;
        const float Scan = 18.f*FMath::Sin(Clock*.54f)+7.f*FMath::Sin(Clock*1.31f);
        const float Interest=bNearby ? FMath::Clamp(LookYawRelativeDegrees,-68.f,68.f) :
            Scan*(1.f-Work)+(4.f+8.f*Across)*Work;
        Follow(S.Gaze,Interest,5.6f);
        const auto Signal=Portrait::reading(Delivery,-1,bMilitia ? 0. : S.Attend);
        Follow(S.Comfort,float(Signal.Warm),8.f);
        Follow(S.Concern,float(Signal.Worry),8.f);
        Follow(S.Resolve,float(Signal.Set),8.f);
        Follow(S.Spoken,float(Signal.Talk),18.f);
        Follow(S.LookElevation,bMilitia ? 0.f : S.Attend*FMath::Clamp(Delivery.LookPitch,-33.f,19.f),8.6f);

        // Lower hips and fold the spine together to follow the 57 cm change
        // in view height without shrinking the defender's limbs.
        const float Dip = -52.f*S.Duck - Move*(5.f+3.f*Running) + Bounce*(2.6f+2.9f*Running)
                        - S.Land*(9.f-6.f*S.Duck) - 2.f*S.Tuck;
        const float Balance=(1.f-Move)*(bMilitia ? .38f : 1.f)*FMath::Sin(Clock*.62f+.52f);
        const FVector Offset(-S.Duck*14.f-ShoulderKick*1.8f,Rock*2.2f+Drift*(1.f-Move)*.71f+2.37f*Balance,Dip);
        Bones[Pelvis] = Pivot(FVector(0,0,89),FRotator(0,Rock*5.f+2.1f*Balance,Rock*2.f-1.6f*Balance))*FTransform(Offset);
        const float Lean = bMilitia ? Aim*.11f-2.f-Move*(4.f+5.f*Running)*Forward
                         -S.Duck*18.f-S.Land*6.f+ShoulderKick*2.f+Flinch*6.f : -Work*6.f-Hello*2.f;
        const float Turn = bMilitia ? -Rock*4.f-Loading*7.f+Twist*7.f-S.Carry*5.f : S.Gaze*.28f-2.f*Balance;
        Bones[Chest] = Pivot(FVector(0,0,97),FRotator(Lean+.65f*Breath,Turn,Rock*2.f+Drift*.41f+Twist*5.f+1.63f*Balance))
                     * FTransform(Offset+FVector(0,0,.61f*Breath));
        // Closed-form damped spring lets the scarf lag strides and impacts.
        const float ClothTarget = 5.f + 3.f*Drift + S.Carry*19.f + S.Land*9.f + 8.f*Bounce + Kick*7.f;
        const float Error = S.ClothPitch-ClothTarget;
        const float Response = (S.ClothVelocity + 19.f*Error)*Dt;
        const float Decay = FMath::Exp(-19.f*Dt);
        S.ClothPitch = ClothTarget + (Error+Response)*Decay;
        S.ClothVelocity = (S.ClothVelocity-19.f*Response)*Decay;
        Bones[Scarf] = Pivot(FVector(12,-11,139),FRotator(S.ClothPitch,0,8.f*Rock-2.f*Breath))*Bones[Chest];
        const float Nod = Hello * FMath::Sin(7.f*S.GreetAge)*4.8f+
            S.Spoken*(1.46f*FMath::Sin(5.16f*Clock)+.57f*FMath::Sin(7.1f*Clock+.76f));
        const float LookUp = bMilitia ? .46f*Aim*(1.f-Loading)-Loading*18.f+ShoulderKick*2.f-Flinch*8.f :
                              -Work*(24.f+Reading*.7f)+Nod+1.1f*Breath+S.LookElevation-1.6f*S.Concern;
        Bones[Head] = Pivot(FVector(1,0,146),FRotator(LookUp-Lean*.74f,bMilitia ? -Turn : S.Gaze-Turn,
                            bMilitia ? -Rock*2.f+S.Sight*5.f : Drift*2.f-Hello*5.f+2.8f*S.Concern-1.8f*S.Comfort))*Bones[Chest];
        const float BeatEye=FMath::Fmod(Clock+.68f,8.71f);
        const float Close=FMath::Min(FMath::Abs(BeatEye-2.23f),FMath::Abs(BeatEye-5.61f));
        const float Blink = FMath::Max(Flinch,1.f-Ease(Close,.017f,.107f));
        const float Glance=bMilitia ? -.1f*Loading :
            FMath::Clamp((Interest-S.Gaze)*.026f+(Across-.5f)*Work*.44f,-.276f,.276f);
        Portrait::Expression Feeling;
        Feeling.Warm=FMath::Max(S.Comfort,.62f*Hello*(1.f-FMath::Max(S.Concern,S.Resolve)));
        Feeling.Worry=S.Concern;
        Feeling.Set=bMilitia ? .65f*S.Sight+.52f*Loading+.32f*Flinch : .21f*Work+S.Resolve;
        Feeling.Talk=S.Spoken;
        const auto Acting=Portrait::sample(Clock,163.2,Feeling,Blink,Glance,Work+Loading);
        Bones[Eyes]=Acting.Eyes*Bones[Head];
        Bones[Focus]=Acting.Focus*Bones[Head];
        Bones[Brows]=Acting.Brow*Bones[Head];
        Bones[InnerBrows]=Acting.Inner*Bones[Head];
        Bones[Mouth]=Acting.Mouth*Bones[Head];
        Bones[LowerLip]=Acting.Lower*Bones[Head];
        Bones[LipCorners]=Acting.Corners*Bones[Head];
        Bones[Braid]=Pivot(FVector(-11,-6,158),FRotator(-4+Drift*3-S.ClothPitch*.72f,
            bMilitia ? Rock*11 : -S.Gaze*.26f,Breath*3.f+Rock*13))*Bones[Head];

        // During ground contact the foot travels backwards exactly as far as
        // the root advances. The lifted half of the stride eases heel to toe.
        for (int32 I=0; I<2; ++I)
        {
            const float Side = I ? 1.f : -1.f;
            const float T = FMath::Fmod(S.Cycle+I*.5f,1.f);
            const float Swing = FMath::Max(0.f,(T-Contact)/(1.f-Contact));
            const float Lift = FMath::Square(FMath::Sin(Swing*UE_PI));
            const float Reach = (T<Contact ? Contact*.5f-T :
                Contact*(Ease(Swing,0.f,1.f)-.5f)) * Stride*Move;
            const float AnkleX = Forward*Reach + Side*((bMilitia ? 2.f : 5.f)+11.f*Lateral*Move) +
                                 S.Tuck*(I ? -15.f : 18.f);
            const float AnkleY = Side*((bMilitia ? 14.f : 11.f)+S.Duck*4.f+Lateral*Move*11.f)+Sideways*Reach;
            const float AnkleZ = 8.f + Lift*Move*(10.f+Running*16.f-S.Duck*3.f)
                                  + S.Tuck*(I ? 14.f : 22.f);
            const FVector Ankle(AnkleX,AnkleY,AnkleZ);
            const FVector Hip = Bones[Pelvis].TransformPosition(FVector(0,Side*11.f,89));
            Limb(Bones[ThighL+I],Bones[ShinL+I],Hip,Ankle,FVector(1,Side*.22,0),42.,41.);
            Bones[BootL+I] = FTransform(FRotator(Lift*Move*(Swing-.62f)*47.f-17.f*S.Tuck,
                                       Side*6.f+Sideways*Move*18.f,0),Ankle);
        }

        FVector Left, Right;
        float Release = 0.f;
        if (bMilitia)
        {
            // A shot interrupts the cross-body carry. After a burst the stock
            // stays shouldered briefly, then eases back to low ready.
            const float Raised = FMath::Max(S.Sight,1.f-Ease(S.ShotAge,.22f,.53f))*(1.f-Loading);
            const float Sprint = S.Carry*(1.f-Raised)*(1.f-Loading);
            const float Low = (1.f-Raised)*(1.f-Loading);
            const float Steep = FMath::Abs(Aim)/85.f*(1.f-Loading);
            const float Swing = Move*FMath::Sin(Beat+.93f);
            const float GunPitch = Aim*(1.f-Loading)*(1.f-.71f*Sprint) - Loading*17.f + Kick*5.f
                                   + .46f*Breath-S.Land*4.f-Low*7.f-Sprint*(13.f+Swing*4.f)-Flinch*4.f;
            const float GunYaw = -19.f*Loading + Rock*.68f - Sprint*(34.f-Swing*4.f) + Twist*5.f;
            const float Roll = Loading*32.f-Rock+Sprint*26.f+Twist*6.f;
            const FVector Butt = Bones[Chest].TransformPosition(FVector(12.f+Steep*15.f-Kick*3.f,
                                  12.f+Loading*5.f+Sprint*3.f-Raised*2.f,
                                  141.f-Loading*5.f+Raised*5.f-Sprint*9.f));
            Bones[Gun] = FTransform(FRotator(GunPitch,GunYaw,Roll),Butt);
            auto Grip = [&](double X,double Y,double Z) { return Bones[Gun].TransformPosition(FVector(X,Y,Z)); };
            Right = Grip(24,1,-10);
            Left = Grip(43-11*Steep,-4,-5);

            const float Extract = Ease(Reload01,.12f,.28f)*(1.f-Ease(Reload01,.39f,.54f));
            const float Catch = Ease(Reload01,.01f,.12f)*(1.f-Ease(Reload01,.56f,.66f));
            const float Rack = Ease(Reload01,.55f,.73f)*(1.f-Ease(Reload01,.82f,.97f));
            const float Drag = Ease(Reload01,.71f,.78f)*(1.f-Ease(Reload01,.79f,.84f));
            const float Seat = Ease(Reload01,.47f,.53f)*(1.f-Ease(Reload01,.53f,.56f));
            Release = Ease(Reload01,.54f,.615f)*(1.f-Ease(Reload01,.615f,.72f));
            const FVector Pocket = Bones[Pelvis].TransformPosition(FVector(29,0,100));
            const FVector Mag = FMath::Lerp(Grip(34,0,-5+Seat),Pocket,Extract)
                               + FVector(12,-8,-47)*(Extract*(1-Extract));
            const FQuat MagTurn = Bones[Gun].GetRotation()*FRotator(-20.f*Extract,0,-18.f*Extract).Quaternion();
            Bones[MagazineWell] = FTransform(MagTurn,Mag);
            Bones[Bolt] = FTransform(Bones[Gun].GetRotation(),Grip(29-Drag*10-Kick*6,-5,1));
            Left = FMath::Lerp(Left,Bones[MagazineWell].TransformPosition(FVector(2,-5,-10)),Catch);
            Left = FMath::Lerp(Left,Bones[Bolt].GetTranslation()+FVector(0,-5,0),Rack);
            Left += FVector(1,-7,-5)*Release;
            const float Fire = FMath::Max(.001f,1.f-S.ShotAge/.065f);
            Bones[Muzzle] = FTransform(FRotator(0,0,(Shots%12)*29.f),FVector(89,0,0),FVector(Fire))*Bones[Gun];
            Bones[HandL] = FTransform(FQuat::Slerp(Bones[Gun].GetRotation(),MagTurn,Catch),Left);
            Bones[HandR] = FTransform(Bones[Gun].GetRotation(),Right);
        }
        else
        {
            Bones[Book]=Pivot(FVector(33,0,117),FRotator(12+Work*23.f+Breath,Drift*3.f,-Work*4.f+5*Hello))
                       *FTransform(FVector(-Hello*4.f,-Hello*8.f,Work*7.f+Breath-Hello*3))*Bones[Chest];
            Left=Bones[Book].TransformPosition(FVector(30,-17.6,116.6));
            const FVector Trace(40.1-1.62*Reading,3.9+9*Across,125.5+NextLine*2.7);
            const FVector Hold=Bones[Book].TransformPosition(FMath::Lerp(FVector(30,17.6,116.6),Trace,Work));
            const float Wave=FMath::Sin((S.GreetAge-.36f)*10.3f);
            const FVector Lifted=Bones[Chest].TransformPosition(FVector(21,35+5*Wave,157+2*Breath));
            Right=FMath::Lerp(Hold,Lifted,Hello)+FVector(11,18,6)*(Hello*(1-Hello));
            Bones[HandL] = FTransform(Bones[Book].GetRotation(),Left);
            const FQuat Salute=Bones[Chest].GetRotation()*FRotator(9.f,16.f,Wave*21.f).Quaternion();
            Bones[HandR]=FTransform(FQuat::Slerp(Bones[Book].GetRotation(),Salute,Hello),Right);
        }
        for (int32 I=0; I<2; ++I)
        {
            const float Side = I ? 1.f : -1.f;
            const FVector Shoulder = Bones[Chest].TransformPosition(FVector(1,Side*(bMilitia ? 26.f : 21.f),135));
            Limb(Bones[ArmL+I],Bones[SleeveL+I],Shoulder,I ? Right : Left,
                 FVector(-.45,Side*1.08,-1.38),33.5,31.);
            const float Open = I ? Hello : Release;
            const float Point=I ? Work : 0.f;
            Bones[FingersL+I] = FTransform(FRotator(-128.f*(1.f-Open)-36.f*Point,Side*8.f-72.f*Point,0),
                                            FVector(2.6f-2.f*Open-1.9f*Point,-Point,4.3f-4.2f*Point))*Bones[HandL+I];
        }
    }
}
