#include "WatchScene.h"
#include "WatchGame.h"
#include "SurfaceSpray.h"
#include "WatchMagicArt.h"
#include "BladeImpact.h"
#include "Components/PointLightComponent.h"

namespace
{
    FLinearColor strikeTint(int Element,int Combo,float Age)
    {
        namespace R=Watch::Resonance;
        const auto Dye=[](int Index)
        {
            const auto Hue=Watch::MagicArt::Swatches[Index].rgb;
            return FLinearColor::FromSRGBColor(FColor(uint8(Hue>>16),uint8(Hue>>8),uint8(Hue)));
        };
        const FLinearColor Base=Dye(FMath::Clamp(Element,0,4));
        // One continuous change of hue in the existing lamp. No extra
        // flashes when a target reacts or a chain reaches another body.
        const float Rise=FMath::SmoothStep(.008f,.138f,Age);
        switch(Combo)
        {
        case R::Steam: return FMath::Lerp(Base,Dye(2),.47f*Rise);
        case R::Fracture: return FMath::Lerp(Base,Dye(1),.41f*(1.f-Rise));
        case R::Flashover: return FMath::Lerp(Base,Dye(1),.71f*Rise);
        case R::Conduction: return FMath::Lerp(Base,Dye(2),.78f*Rise);
        default: return Base;
        }
    }

    // Keep arcs in the group actually struck. Don't connect to uninjured
    // passers-by just because they wandered into range after the discharge.
    void ContactGroup(TArray<FVector>& Out,const Watch::Match& Match,const FVector& Point,float Reach)
    {
        for(const auto& E:Match.enemies)
        {
            if(!E.alive || E.flash<=0.f) continue;
            const FVector At(E.x*100,E.y*100,E.kind==2?181:119);
            const double Distance=FVector::Dist2D(Point,At);
            if(Distance>68. && Distance<=Reach*100.+48.) Out.Add(At);
        }
    }
}

void AWatchScene::PoseMagic(const Watch::Match& State,float DeltaSeconds)
{
    namespace Art=Watch::MagicArt;
    auto Emit=[&](int32 Slot,const FTransform& Pose)
        { Poses[SpellSlots[Slot]].Add(Pose); };
    const FTransform Camera(ViewAngles,Viewpoint);
    float Light=0;
    struct FLightCue
    {
        FVector At=FVector::ZeroVector;
        int32 Element=0;
        float Intensity=0, Priority=0;
        int32 Combo=0;
        float Life=0;
    };
    FLightCue Pool[3];
    // Casters share three short-lived, unshadowed pools. Select by expected
    // contribution at the eye, not by slot, so a distant volley cannot wash
    // out the nearest contact. No new component is created during battle.
    auto Illuminate=[&](const FVector& At,int32 Element,float Candelas,int32 Combo=0,float Life=0.f)
    {
        if(Candelas<.015f || bTitle) return;
        const float Range2=float((At-Viewpoint).SizeSquared());
        if(Range2>3400.f*3400.f || Range2<85.f*85.f) return;
        FLightCue New{At,Element,Candelas,Candelas/(1.f+Range2/490000.f),Combo,Life};
        for(auto& Slot:Pool) if(New.Priority>Slot.Priority) Swap(Slot,New);
    };
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        const auto& P=State.players[I];
        auto& Cue=Prayers[I];
        if(!P.active || bTitle || P.hp<=0)
        {
            if(Cue.Casts!=INDEX_NONE) Cue=FMiracle();
            continue;
        }

        const bool bLocal=I==Viewer;
        const FVector At(P.x*100,P.y*100,P.z*100);
        const FVector Eye=bLocal ? Viewpoint : FVector(At.X,At.Y,P.eyeZ()*100);
        const FRotator Aim=bLocal ? ViewAngles : FRotator(P.pitch,P.yaw,0);
        const FVector D=Aim.Vector();
        const bool bFresh=Cue.Casts==INDEX_NONE;
        if(!bFresh && Cue.Casts!=P.casts && P.castLock>0)
        {
            Cue.Id=P.lastSpell;
            Cue.Age=FMath::Max(0.f,Art::HandTime-P.castLock);
            const bool bPractice=State.yard(I) && Watch::Oilskin::zone(P.notice)==Watch::Oilskin::Zone::Spell;
            Cue.bHit=P.castHit || bPractice;
            Cue.Start=Eye+Aim.RotateVector(FVector(50,-19,2));
            Cue.End=Eye+D*FMath::Max(14.,P.castDistance*100.);
            Cue.Links.Reset();
            const auto& ArtInfo=Watch::Resonance::spell(Cue.Id);
            Cue.Combo=P.castHit ? Art::reaction(ArtInfo.element,P.combo):Watch::Resonance::None;
            if(P.castHit && ArtInfo.element==3)
                ContactGroup(Cue.Links,State,Cue.End,Cue.Id==7 ? 10.f :
                    Cue.Combo==Watch::Resonance::Conduction ? 9.f:7.5f);
            if(P.castHit && Cue.Id==9)
                for(const auto& Friend:State.players)
                {
                    if(!Friend.active || &Friend==&P || Friend.hp<=0) continue;
                    const FVector Chest(Friend.x*100,Friend.y*100,Friend.eyeZ()*100-45);
                    if(FVector::DistSquared2D(At,Chest)<=500.*500.) Cue.Links.Add(Chest);
                }
            if(!bLocal)
                Audio.RemoteCast(Cue.Id,Cue.Start,Cue.End,Cue.bHit,Viewpoint,float(ViewAngles.Yaw),Cue.Age);
        }
        else Cue.Age+=DeltaSeconds;
        Cue.Casts=P.casts;
        if(P.magic.ward>0.f)
            Art::ward(Emit,P.lastSpell==4 ? 4 : 0,P.magic.ward,
                Watch::Resonance::passive(State.recovered(),State.choice).radius,At);
        if(Cue.Age<Art::SpellTime)
        {
            if(bLocal && Cue.Age<Art::HandTime)
            {
                FTransform Bones[Art::JointCount];
                const FVector Point=Camera.TransformPosition(Art::pose(Bones,Cue.Id,Cue.Age));
                for(auto& Bone:Bones) Bone*=Camera;
                for(const auto& Part:CastingHand) Poses[Part.Slot].Add(Part.Rest*Bones[Part.Joint]);
                Art::insignia(Emit,Cue.Id,Cue.Age,Bones[Art::Palm],P.practice);
                // The sign follows the fingers until release. The bolt continues
                // toward the original contact if the caster immediately turns.
                if(Cue.Age<.141f) Cue.Start=Point;
                const auto Hue=Art::Swatches[Watch::Resonance::spell(Cue.Id).element].rgb;
                RuneLight->SetLightColor(FLinearColor::FromSRGBColor(FColor(uint8(Hue>>16),uint8(Hue>>8),uint8(Hue))));
                RuneLight->SetWorldLocation(Point+D*18.);
                Light=.92f*FMath::SmoothStep(.03f,.119f,Cue.Age)*(1.f-FMath::SmoothStep(.131f,.47f,Cue.Age));
            }
            const int32 Element=Watch::Resonance::spell(Cue.Id).element;
            if(Cue.bHit && Element)
            {
                const float Contact=Art::contactDelay(Element);
                const float Life=FMath::Max(0.f,Cue.Age-Contact);
                const float Fade=FMath::SmoothStep(0.f,.032f,Life)*
                    (1.f-FMath::SmoothStep(.082f,Element==3?.304f:.53f,Life));
                const FVector Towards=(Cue.Start-Cue.End).GetSafeNormal();
                Illuminate(Cue.End+Towards*52.+FVector(0,0,13),Element,Fade*(Cue.Id>=5?12.f:8.4f),Cue.Combo,Life);
                if(Element==3)
                    for(const auto& Link:Cue.Links) Illuminate(Link+Towards*75.,3,Fade*6.5f);
            }
            Art::spell(Emit,Cue.Id,Cue.Age,Cue.Start,Cue.End,Cue.bHit,Cue.Combo,Cue.Casts+I*19);
            for(const auto& Next:Cue.Links)
                if(Cue.Id==9) Art::mend(Emit,Cue.Age,At+FVector(0,0,115),Next);
                else Art::chain(Emit,Cue.Id,Cue.Age-.128f,Cue.End,Next);
        }

        const bool bSwing=P.melee();
        const bool bStrike=!bFresh && ((P.shots>Cue.Shots && !bSwing) ||
            (bSwing && P.impact!=0 &&
             (P.shots!=Cue.Shots || !Cue.SeenImpact)));
        if(bStrike)
        {
            auto& Burst=Impacts.AddDefaulted_GetRef();
            Burst.Age=0.f;
            Burst.Id=P.shots;
            Burst.OwnerIndex=I;
            Burst.Element=P.lastRound;
            Burst.Combo=P.impact==2 ? Art::reaction(P.lastRound,P.combo):Watch::Resonance::None;
            Burst.SeenImpact=P.impact;
            if(P.impact==2 && Cue.Gift>=0 && P.practice.ready<0)
                Burst.Gift=Cue.Gift;
            Burst.Start=Eye+Aim.RotateVector(FVector(51,12,-14));
            Burst.End=Eye+D*P.aimDistance*100.;
            if(bSwing)
            {
                const FCapturedPose* Prior=Living.IsValidIndex(P.bladeTarget)?&Living[P.bladeTarget]:nullptr;
                const auto Mark=P.impact==2 ?
                    Watch::BladeImpact::enemy(State,P,Prior?Prior->Kind:INDEX_NONE,
                        Prior ? Prior->Frame.GetLocation() : FVector::ZeroVector) :
                    Watch::BladeImpact::obstacle(State,I);
                if(Mark.bValid)
                {
                    Burst.End=Mark.Point;
                    Burst.Surface=int32(Mark.Surface);
                    Burst.ContactNormal=Mark.Normal;
                    if(P.impact==2)
                    {
                        // The combat mark lies near the spine. Vent from the
                        // coat or cuirass, even on the last hit of the swing.
                        // BladeImpact has already validated the target index.
                        const auto& Struck=State.enemies[P.bladeTarget];
                        const int32 BodyKind=Struck.alive ? Struck.kind : (Prior ? Prior->Kind:INDEX_NONE);
                        const double Cover=BodyKind==1 ? 37. : BodyKind==2 ? 15. : 4.;
                        Burst.End+=Mark.Normal*FMath::Clamp(FVector::Dist2D(Mark.Point,At)-48.,0.,Cover);
                    }
                    // The haft moves near the wrist, not from the keeper's eyes.
                    Burst.Start=At+FRotator(0,P.yaw,0).RotateVector(FVector(19,18,111.-P.crouch*33.));
                }
                else Burst.SeenImpact=0;
            }
            else if(P.impact==1 && State.yard(I))
            {
                Burst.Surface=int32(Watch::Collision::Material::Cloth);
                Burst.ContactNormal=FVector(0,1,0);
            }
            else if(P.impact==1)
            {
                // The local interpolated camera can be a few cm away from
                // the simulation eye. Do not stick effects to a different
                // wall after someone has already turned or moved past it.
                const float Limit=P.aimDistance+.25f;
                const auto Contact=Watch::Collision::sweep(State,P.x,P.y,P.eyeZ(),
                    float(D.X)*Limit,float(D.Y)*Limit,float(D.Z)*Limit);
                if(Contact.hit() && FMath::Abs(Contact.fraction*Limit-P.aimDistance)<.28f)
                {
                    Burst.Surface=int32(Contact.material);
                    Burst.ContactNormal=FVector(Contact.nx,Contact.ny,Contact.nz);
                    Burst.End=FVector(At.X,At.Y,P.eyeZ()*100.)+D*(100.*Contact.fraction*Limit);
                }
            }
            if(Burst.Surface) Audio.SurfaceHit(P.weapon,Watch::Collision::Material(Burst.Surface),
                Burst.Start,Burst.End,Burst.ContactNormal,Viewpoint,float(ViewAngles.Yaw),bLocal,State);
            if(P.impact==2 && P.lastRound==3)
                ContactGroup(Burst.Links,State,Burst.End,Burst.Combo==Watch::Resonance::Conduction ? 9.f:7.5f);
        }
        Cue.Shots=P.shots;
        Cue.SeenImpact=P.impact;
        Cue.Gift=P.practice.ready;
    }
    RuneLight->SetIntensity(Light);

    for(int32 I=Impacts.Num()-1;I>=0;--I)
    {
        auto& Hit=Impacts[I];
        if(Hit.Age>.42f || bTitle)
        {
            Impacts.RemoveAtSwap(I,1,EAllowShrinking::No);
            continue;
        }
        const float T=Hit.Age;
        Hit.Age+=DeltaSeconds;
        const FVector Forward=(Hit.End-Hit.Start).GetSafeNormal(1.e-6,FVector::ForwardVector);
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward).GetSafeNormal();
        const float Seed=float(Hit.Id%73)*.813f;
        if(!Hit.SeenImpact) continue;
        const float Fade=1.f-FMath::SmoothStep(.017f,Hit.Element?.227f:.091f,T);
        if(!Hit.bGateStrike)
        {
            const bool bBlade=Hit.SeenImpact==2 && !Hit.ContactNormal.IsNearlyZero();
            Illuminate(Hit.End-Forward*(bBlade ? 13.:43.)+FVector(0,0,11),Hit.Element,
                       Fade*(Hit.Element?4.7f:1.46f),Hit.Combo,T);
            Art::roundHit(Emit,Hit.Element,T,Hit.End,Hit.Start,Hit.Combo,Hit.Id%101+Hit.OwnerIndex*19);
        }
        if(Hit.Gift>=0)
        {
            Art::gift(Emit,Hit.Gift,T,Hit.Start,Hit.End);
            const float Glow=FMath::SmoothStep(.05f,.115f,T)*(1.f-FMath::SmoothStep(.131f,.35f,T));
            Illuminate(Hit.End-Forward*54.,Hit.Gift,Glow*8.f);
        }
        for(const auto& Next:Hit.Links) Art::chain(Emit,3,T,Hit.End,Next);
        if(Hit.Surface)
        {
            const auto Material=Watch::Collision::Material(Hit.Surface);
            const int32 Splinters=Watch::Spray::count(Material)/(Hit.bGateStrike?2:1);
            for(int32 J=0;J<Splinters;++J)
            {
                const auto Chip=Watch::Spray::cast(Hit.Id,Material,J,Forward,Hit.ContactNormal);
                FTransform Out;
                if(Watch::Spray::sample(Chip,T,Hit.End,Hit.ContactNormal,Out))
                    Poses[StrikeSlots[Chip.ink]].Add(Out);
            }
            continue;
        }
        if(T>.34f) continue;
        for(int32 J=0;J<9;++J)
        {
            const float A=J*2.4f+Seed;
            const float Speed=86.f+132.f*FMath::Frac(A*.31f);
            const FVector V=(Side*FMath::Sin(A)-Forward*.57+FVector(0,0,.49+FMath::Cos(A)))*Speed;
            const FVector Point=Hit.End+V*T-FVector(0,0,490.*T*T);
            if(Point.Z<0) continue;
            const int32 Hue=Hit.SeenImpact==1 ? (J%3==0?1:2) : (J%3==0?4:3);
            const FVector Size=FVector(.041,.014,.012)*(1.-T/.34);
            Poses[StrikeSlots[Hue]].Add(FTransform(V.Rotation(),Point,Size));
        }
    }
    for(int32 I=0;I<ContactLights.Num() && I<UE_ARRAY_COUNT(Pool);++I)
    {
        auto* Source=ContactLights[I].Get();
        const auto& Cue=Pool[I];
        if(Cue.Intensity>0.f)
        {
            Source->SetLightColor(strikeTint(Cue.Element,Cue.Combo,Cue.Life));
            Source->SetWorldLocation(Cue.At);
        }
        Source->SetIntensity(Cue.Intensity);
    }
}
