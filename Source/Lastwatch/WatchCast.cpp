#include "WatchCast.h"
#include "WatchScene.h"
#include "WatchGame.h"
#include "HunterStudy.h"
#include "TownLife.h"
#include "Animation/AnimSequence.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace WatchStage
{
    constexpr int32 Staff=Watch::PlayerCount+1;
    constexpr int32 Companion=Staff+Watch::TownLife::Workers;
    constexpr int32 Hunters=Companion+1;
    constexpr int32 Remains=Hunters+Watch::EnemyCount;

    template<class T> T* Find(const FString& Key)
    {
        const FString Path=TEXT("/Game/Art/Foundry/")+Key;
#if WITH_EDITOR
        // A newly regenerated group may not have been imported yet.
        if(!FPackageName::DoesPackageExist(Path)) return nullptr;
#endif
        ConstructorHelpers::FObjectFinder<T> Item(*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
        return Item.Object;
    }

    float loop(float Time) { return Time-FMath::FloorToFloat(Time); }
    float ease(float A,float B,float T) { return FMath::SmoothStep(A,B,T); }

    // Pose assets store *local* transforms, including Blender's bone-axis
    // frame. Remove the rest basis once when attaching a rigid game prop.
    FTransform socket(const UPoseableMeshComponent& ActorMesh,FName Name,FVector* BindOrigin=nullptr)
    {
        const auto& Ref=ActorMesh.GetSkinnedAsset()->GetRefSkeleton();
        int32 Bone=Ref.FindBoneIndex(Name);
        FTransform Home,Pose;
        for(; Bone!=INDEX_NONE; Bone=Ref.GetParentIndex(Bone))
        {
            Home*=Ref.GetRefBonePose()[Bone];
            Pose*=ActorMesh.BoneSpaceTransforms[Bone];
        }
        if(BindOrigin)*BindOrigin=Home.GetTranslation();
        return Home.Inverse()*Pose;
    }

    // Apply an offset in component space to one branch, keeping children
    // attached. Parents can already be animated or midway through a blend.
    void adjust(UPoseableMeshComponent& Skin,FName Name,const FTransform& Offset)
    {
        const auto& Ref=Skin.GetSkinnedAsset()->GetRefSkeleton();
        const int32 Target=Ref.FindBoneIndex(Name);
        if(Target==INDEX_NONE)return;
        auto& Bones=Skin.BoneSpaceTransforms;
        FTransform Parent;
        for(int32 I=Ref.GetParentIndex(Target);I!=INDEX_NONE;I=Ref.GetParentIndex(I))
            Parent*=Bones[I];
        auto& Local=Bones[Target];
        Local=((Local*Parent)*Offset).GetRelativeTransform(Parent);
        Local.NormalizeRotation();
    }

    // Wrist-space offsets and tool anchors use the same centimetre
    // coordinates as Keepers.grip and KeeperMotion.py.
    FVector gripOffset(double Sign)
    {
        return FVector(6.45,-2.72*Sign,0.);
    }

    // Blending local forearm rotations and a free tool independently can
    // separate them. Keep the animated rotation, then seat the handle in
    // the palm. Both hands share the rigid drawknife.
    void seatTools(UPoseableMeshComponent& Body,int32 Worker)
    {
        namespace Shop=Watch::TownLife;
        static const FVector Pick[Shop::Workers][2]={
            {FVector(.49,-16.41,-.04),FVector(-.19,.91,-.8)},    // net, shuttle
            {FVector(-.55,.14,0.),FVector(-3.4,0.,-3.76)},        // ladle, bowl
            {FVector(-.19,-22.1,7.85),FVector(-.19,22.1,7.85)}}; // grips
        const auto Palm=[&Body](FName Wrist,double Sign)
        {
            FVector Bind;
            const auto Motion=socket(Body,Wrist,&Bind);
            return Motion.TransformPosition(Bind+gripOffset(Sign));
        };
        const auto Tool=socket(Body,TEXT("Tool"));
        const bool Shared=Worker==Shop::Bram;
        const auto Other=Shared ? Tool : socket(Body,TEXT("Carry"));
        const FVector Left=Palm(TEXT("WristL"),-1.)-Tool.TransformPosition(Pick[Worker][0]);
        const FVector Right=Palm(TEXT("WristR"),1.)-Other.TransformPosition(Pick[Worker][1]);
        if(Shared) adjust(Body,TEXT("Tool"),FTransform(.5*(Left+Right)));
        else
        {
            adjust(Body,TEXT("Tool"),FTransform(Left));
            adjust(Body,TEXT("Carry"),FTransform(Right));
        }
    }

    FTransform turnAbout(FVector At,FRotator Rotation)
    {
        const auto Q=Rotation.Quaternion();
        return FTransform(Q,At-Q.RotateVector(At));
    }
}

void AWatchScene::LoadCast()
{
    namespace R=Watch::Cast;
    CastMeshes.SetNum(R::Actors);
    CastActions.SetNum(R::Actors*R::Stride);
    WeaponActions.SetNum(Watch::Arsenal::Count*R::HandCount);
    int32 Count=0,Actions=0,Grips=0;
    for(int32 Id=0;Id<R::Actors;++Id)
    {
        const FString Who=R::Names[Id];
        auto* Body=WatchStage::Find<USkeletalMesh>(TEXT("Cast/SK_")+Who);
        if(!Body)continue;
        bool Ready=true;
        for(int32 Take=0;Take<R::clips(Id);++Take)
        {
            auto* Clip=WatchStage::Find<UAnimSequence>(TEXT("Cast/A_")+Who+R::clip(Id,Take));
            CastActions[Id*R::Stride+Take]=Clip;
            Ready&=Clip && Clip->GetSkeleton()==Body->GetSkeleton();
        }
        if(!Ready)continue;
        CastMeshes[Id]=Body;
        ++Count;
        Actions+=R::clips(Id);
    }
    for(int32 Weapon=1;Weapon<Watch::Arsenal::Count;++Weapon)
    {
        bool Ready=FoundryArms!=nullptr;
        for(int32 I=0;I<R::HandCount;++I)
        {
            if(I==1 && Watch::Arsenal::melee(Weapon))continue;
            const auto Name=FString::Printf(TEXT("Weapons/A_W%02d%s"),Weapon,R::Hands[I]);
            auto* Clip=WatchStage::Find<UAnimSequence>(Name);
            WeaponActions[Weapon*R::HandCount+I]=Clip;
            Ready&=Clip && FoundryArms && Clip->GetSkeleton()==FoundryArms->GetSkeleton();
        }
        if(Ready)++Grips;
        else WeaponActions[Weapon*R::HandCount]=nullptr;
    }
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH CAST roles=%d takes=%d secondary=%d"),Count,Actions,Grips);
}

UPoseableMeshComponent* AWatchScene::Performer(int32 Slot,int32 CastId,const FTransform& Origin)
{
    if(!CastMeshes.IsValidIndex(CastId) || !CastMeshes[CastId])return nullptr;
    if(Slot>=ActorsOnStage.Num())
    {
        ActorsOnStage.SetNum(Slot+1);
        Performances.SetNum(Slot+1);
    }
    auto& State=Performances[Slot];
    auto& Body=ActorsOnStage[Slot];
    if(!Body)
    {
        Body=NewObject<UPoseableMeshComponent>(this);
        Body->SetupAttachment(GetRootComponent());
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetGenerateOverlapEvents(false);
        Body->SetCanEverAffectNavigation(false);
        Body->SetCastShadow(true);
        Body->SetBoundsScale(1.6f);
    }
    if(State.CastId!=CastId)
    {
        State={};
        State.CastId=CastId;
        auto* Model=CastMeshes[CastId].Get();
        Body->EmptyOverrideMaterials();
        Body->SetSkinnedAssetAndUpdate(Model);
        const auto& Slots=Model->GetMaterials();
        for(int32 I=0;I<Slots.Num();++I)
        {
            const uint32 Color=FCString::Strtoui64(*Slots[I].MaterialSlotName.ToString(),nullptr,16)&0xffffff;
            auto& Dye=CastDyes.FindOrAdd(Color);
            if(!Dye)
            {
                Dye=UMaterialInstanceDynamic::Create(Slots[I].MaterialInterface,this);
                SetSurface(Dye,Color,false,false);
            }
            Body->SetMaterial(I,Dye);
        }
    }
    Body->SetRelativeTransform(Origin);
    if(!Body->IsRegistered())Body->RegisterComponent();
    if(!Body->IsVisible())Body->SetVisibility(true);
    State.bUsed=true;
    return Body.Get();
}

void AWatchScene::SampleTake(int32 Slot,int32 Take,float Progress,float Weight)
{
    if(Weight<=.0001f)return;
    const int32 CastId=Performances[Slot].CastId;
    const auto* Clip=CastActions[CastId*Watch::Cast::Stride+Take].Get();
    auto& Bones=ActorsOnStage[Slot]->BoneSpaceTransforms;
    const auto& Rest=CastMeshes[CastId]->GetRefSkeleton().GetRefBonePose();
    const FAnimExtractContext Context(double(FMath::Clamp(Progress,0.f,1.f))*Clip->GetPlayLength());
    for(int32 I=0;I<Bones.Num();++I)
    {
        auto Local=Rest[I];
        Clip->GetBoneTransform(Local,FSkeletonPoseBoneIndex(I),Context,false);
        if(Weight>=.9999f) Bones[I]=Local;
        else Bones[I].BlendWith(Local,Weight);
    }
}

void AWatchScene::FinishTake(int32 Slot)
{
    auto* Body=ActorsOnStage[Slot].Get();
    Body->MarkRefreshTransformDirty();
    Body->RefreshBoneTransforms();
}

void AWatchScene::HideCast()
{
    for(int32 I=0;I<ActorsOnStage.Num();++I)
    {
        auto& Performance=Performances[I];
        if(!Performance.bUsed && ActorsOnStage[I] && ActorsOnStage[I]->IsVisible())
        {
            ActorsOnStage[I]->SetVisibility(false);
            const int32 CastId=Performance.CastId;
            Performance={};
            Performance.CastId=CastId;
        }
        Performance.bUsed=false;
    }
}

void AWatchScene::KeepWork(int32 Index,int32 Who,const FTransform& Base,float Clock,float Speech)
{
    using namespace WatchStage;
    const int32 Slot=Staff+Index;
    auto* Body=Performer(Slot,Who,Base);
    if(!Body)return;
    constexpr float Tempo[]={3.48f,2.5f,4.9f};
    const FVector Eye=Base.InverseTransformPosition(Viewpoint);
    const float Visitor=(1.f-ease(175,480,float(Eye.Size2D())))*ease(-85,55,float(Eye.X));
    const float Pause=ease(.57f,.94f,FMath::Sin(Clock*.78f+2.14f*Index));
    SampleTake(Slot,3,loop(Clock*(Tempo[Index]/UE_TWO_PI)));
    // Bram looks up at visitors without lifting the blade through a cut.
    const float Idle=Index==Watch::TownLife::Bram ? Pause : Pause*.62f+Visitor*.32f;
    SampleTake(Slot,0,loop((Clock+Index)*.20833333f),Idle);
    SampleTake(Slot,4,loop(Clock/3.4f),Speech);
    seatTools(*Body,Index);
    const auto Face=socket(*Body,TEXT("Head")).TransformPosition(FVector(0,0,150));
    const auto Near=(Eye-Face).Rotation();
    adjust(*Body,TEXT("Head"),turnAbout(Face,FRotator(
        Visitor*FMath::Clamp(Near.Pitch,-18.,29.)*.75,Visitor*FMath::Clamp(Near.Yaw,-39.,39.)*.86,0)));
    FinishTake(Slot);
}

namespace WatchStage
{

    // Clients receive jump height and simulation time, not vertical
    // velocity. Recover end-of-sample velocity under the same gravity as
    // Match::tick. Repeated renders of a packet can advance a little, but
    // cannot fabricate a landing or differentiate the same height twice.
    template<typename T>
    float jumpPhase(T& Actor,float Height,float Ground,float Clock,float Dt,bool Snap)
    {
        constexpr float Gravity=17.5f;
        const float Elapsed=Clock-Actor.JumpClock;
        bool Start=Snap || Actor.JumpClock<0.f || Elapsed<0.f || Elapsed>.24f || Dt>.14f;
        if(Start || Elapsed>.0005f)
        {
            float Speed=FMath::Sqrt(FMath::Max(0.f,5.5f*5.5f-2.f*Gravity*Height));
            if(!Start)
            {
                Speed=(Ground+Height-Actor.JumpHeight)/Elapsed-.5f*Gravity*Elapsed;
                // A fresh launch can follow a landing between packets.
                if(Speed>1.f && Actor.JumpSpeed< -1.f) Start=true;
            }
            Actor.JumpHeight=Ground+Height;
            Actor.JumpSpeed=FMath::Clamp(Speed,-6.f,5.5f);
            Actor.JumpClock=Clock;
            Actor.JumpAge=0.f;
        }
        else Actor.JumpAge=FMath::Clamp(Actor.JumpAge+Dt,0.f,.095f);
        const float Vertical=Actor.JumpSpeed-Gravity*Actor.JumpAge;
        const float Phase=FMath::Clamp(.475f-.058f*Vertical,.16f,.77f);
        Actor.Flight=Start ? Phase:FMath::Max(Phase,Actor.Flight);
        return Actor.Flight;
    }

    // Distance, support times and heel dimensions mirror KeeperMotion.py.
    // Turn the step, not the rifle. A shorter stance lets a keeper lead
    // with either foot when strafing without crossing their shins.
    struct FKeeperStride
    {
        float Front, Side, Move, Duck, Run, Length, Contact;

        FKeeperStride(float Yaw,float Effort,float Crouch,float Running)
            : Move(Effort), Duck(Crouch), Run(Running)
        {
            FMath::SinCos(&Side,&Front,FMath::DegreesToRadians(Yaw));
            const float Width=FMath::Abs(Side)*(.55f+.45f*FMath::Abs(Side));
            Length=FMath::Lerp(FMath::Lerp(129.f,270.f,Run),112.f,Duck)*(1.f-(.445f-.215f*Run*(1.f-Duck))*Width);
            Contact=FMath::Lerp(FMath::Lerp(68.f,74.f,Run),61.f,Duck)*(1.f-.485f*Width)/Length;
        }
    };

    struct FKeeperLeg
    {
        FVector Hip, Knee, Ankle, Goal;
        FQuat Boot, Toe;
        double Upper, Lower;
        float Swing=0.f;

        static double sole(const FQuat& Rotation)
        {
            const auto D=Rotation.Inverse().RotateVector(-FVector::UpVector);
            const double Heel=6.3*FMath::Sqrt(D.SizeSquared2D())-1.8*D.X;
            const double Ball=FMath::Sqrt(FMath::Square(11.25*D.X)+FMath::Square(6.6*D.Y))+8.3*D.X;
            return FMath::Max(Heel,Ball)-8.*D.Z;
        }

        void step(const FKeeperStride& Path,float Phase,double Sign)
        {
            Swing=Path.Move<.01f ? 0.f : FMath::Max(0.f,(Phase-Path.Contact)/(1.f-Path.Contact));
            const float Across=Path.Side*Path.Side;
            const double Passing=FMath::Square(FMath::Sin(UE_PI*Swing));
            const double Span=Path.Length*(.5*Path.Contact-Phase+ease(0.f,1.f,Swing));
            const double ContactWidth=8.55+.5*Path.Length*Path.Contact*FMath::Abs(Path.Side);
            const double Width=FMath::Max(14.+3.1*Path.Duck+8.*Across,ContactWidth)+(2.4+1.2*Path.Duck)*Passing;
            Goal.X=FMath::Lerp(-4.2*Sign,Span*Path.Front,Path.Move);
            Goal.Y=FMath::Lerp(14.*Sign,Width*Sign+Span*Path.Side,Path.Move);
            Goal.Y=Sign*FMath::Max(7.2,Goal.Y*Sign);
            // Keep the authored heel roll and toe clearance while the foot
            // is travelling. During double support the sole is fully flat.
            const float Release=ease(0.f,.10f,Swing)*(1.f-ease(.89f,1.f,Swing));
            const double Lift=FMath::Max(0.,Ankle.Z-sole(Boot));
            const double SwingHeight=FMath::Max(Lift,Passing*Path.Move*(4.+6.*Path.Run-1.6*Path.Duck));
            const FQuat Flat=FRotator(0,Sign*(5.+Path.Move*(6.*Path.Duck-2.))+15.*Path.Side*Path.Move,0).Quaternion();
            const FQuat Rolling=FRotator(0,15.*Path.Side*Path.Move,0).Quaternion()*Boot;
            Toe=FQuat::Slerp(Flat,Rolling,Release);
            Goal.Z=sole(Toe)+SwingHeight*Release;
        }

        template<typename T> void plant(T& Foot,const FTransform& Base,double Sign,float Dt)
        {
            const bool Support=Swing<=0.f;
            if(Foot.bPlanted)
            {
                const auto Fixed=Base.InverseTransformPosition(Foot.Anchor);
                const auto Heading=Base.GetRotation().Inverse()*Foot.Facing;
                const auto Error=Fixed-Goal;
                // A large correction, a respawn or a bad frame releases
                // immediately. Never reach back to a pre-teleport ankle.
                if(Error.SizeSquared()>65.*65. || Dt>.14f) Foot={};
                else if(Support && Error.SizeSquared2D()<16.*16. && FMath::Abs(Error.Z)<10. &&
                        Sign*Fixed.Y>6. && FMath::Abs(Heading | Toe)>.964)
                {
                    Foot.Release=Error;
                    Goal=Fixed;
                    Toe=Heading;
                    return;
                }
                else
                {
                    if(Support) Foot.Release=Error.GetClampedToMaxSize(16.);
                    Foot.bPlanted=false;
                    Foot.CatchUp=Support ? 1.f:0.f;
                }
            }
            const bool Shuffle=Foot.CatchUp>0.f;
            if(Shuffle)
            {
                Foot.CatchUp=FMath::Max(0.f,Foot.CatchUp-Dt/.145f);
                Goal.Z+=6.*FMath::Sin(UE_PI*Foot.CatchUp);
            }
            const float Hold=Shuffle ? ease(0.f,1.f,Foot.CatchUp) : Support ? 0.f : 1.f-ease(0.f,.44f,Swing);
            if(Hold>0.f && !Foot.Release.IsNearlyZero())
            {
                Goal+=Foot.Release*Hold;
                Goal.Y=Sign*FMath::Max(6.,Sign*Goal.Y);
                Toe=FQuat::Slerp(Toe,Base.GetRotation().Inverse()*Foot.Facing,Hold);
            }
            if(Support && Foot.CatchUp==0.f)
            {
                Foot.Anchor=Base.TransformPosition(Goal);
                Foot.Facing=Base.GetRotation()*Toe;
                Foot.Release=FVector::ZeroVector;
                Foot.bPlanted=true;
            }
        }


        double surface(const FTransform& Base) const
        {
            const auto P=Base.TransformPosition(Goal);
            const auto Floor=Watch::Market::support(float(.01*P.X),float(.01*P.Y));
            return Floor.ground*100.-Base.GetLocation().Z;
        }

        void riser(const FTransform& Base)
        {
            // Turn off the trailing heel as the body crosses a riser.
            // At full extension the toe releases rather than dragging
            // the rear boot up the face of a step.
            const double Height=surface(Base);
            const double Down=sole(Toe);
            Goal.Z=FMath::Max(Goal.Z,Height+Down);
            if(Height< -2.)
            {
                const auto Roll=ease(2.f,18.f,float(-Height));
                Toe=Toe*FRotator(-34.*Roll,0,0).Quaternion();
                Goal.Z+=sole(Toe)-Down+FMath::Max(0.,-Height-16.);
            }
        }

        double settle()
        {
            Upper=(Knee-Hip).Size();
            Lower=(Ankle-Knee).Size();
            const double Vertical=FMath::Sqrt(FMath::Max(0.,FMath::Square(Upper+Lower-.6)-(Goal-Hip).SizeSquared2D()));
            const double Load=1.-ease(0.f,.11f,Swing)*(1.-ease(.9f,1.f,Swing));
            return Load*FMath::Clamp(Hip.Z-Goal.Z-Vertical,0.,12.);
        }

        // Retain thigh and shank length. Only move the pelvis as much as
        // needed to reach a lower tread with the leg still slightly bent.
        FVector bend(const FVector& Offset,const FKeeperStride& Path,double Sign)
        {
            Hip+=Offset;
            Knee+=Offset;
            Ankle+=Offset;
            // Raise a moving toe instead of shortening a long step onto
            // the near face of a stair. Never shift a planted ankle.
            const double Span=FMath::Max(0.,FMath::Square(Upper+Lower-.35)-(Goal-Hip).SizeSquared2D());
            Goal.Z=FMath::Max(Goal.Z,Hip.Z-FMath::Sqrt(Span));
            const auto To=(Goal-Hip).GetClampedToMaxSize(Upper+Lower-.3);
            Goal=Hip+To;
            const double Reach=FMath::Max(.001,To.Size());
            const FVector Axis=To/Reach;
            const FVector Hint(1.,Sign*(.13+.18*Path.Duck)+.36*Path.Side*Path.Move,0.);
            const auto Pole=(Hint-Axis*FVector::DotProduct(Hint,Axis)).GetSafeNormal();
            const double Along=(Upper*Upper-Lower*Lower+Reach*Reach)/(2.*Reach);
            return Hip+Axis*Along+Pole*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
        }
    };

    template<typename T>
    void keeperFeet(UPoseableMeshComponent& Skin,T& Actor,const FKeeperStride& Path,
                    const FTransform& Base,FTransform* Props,bool Market,bool InFlight,float Dt)
    {
        const auto Now=Base.GetLocation();
        if(InFlight || Dt<=0.f || Dt>.14f || (Actor.Previous-Now).SizeSquared()>125.*125.)
        {
            for(auto& Foot:Actor.Steps) Foot={};
            Actor.HipSink=0.;
        }
        Actor.Previous=Now;
        if(InFlight || Dt<=0.f) return;
        static const FName Thigh[]={TEXT("ThighL"),TEXT("ThighR")};
        static const FName Shin[]={TEXT("ShinL"),TEXT("ShinR")};
        static const FName Heel[]={TEXT("FootL"),TEXT("FootR")};
        const auto& Ref=Skin.GetSkinnedAsset()->GetRefSkeleton();
        auto Position=[&](FName Name)
        {
            FTransform World;
            for(int32 I=Ref.FindBoneIndex(Name);I!=INDEX_NONE;I=Ref.GetParentIndex(I))
                World*=Skin.BoneSpaceTransforms[I];
            return World.GetLocation();
        };
        FKeeperLeg Leg[2];
        FVector Offset=FVector::ZeroVector;
        for(int32 I=0;I<2;++I)
        {
            auto& L=Leg[I];
            const double Sign=I ? 1.:-1.;
            L.Hip=Position(Thigh[I]);
            L.Knee=Position(Shin[I]);
            L.Ankle=Position(Heel[I]);
            L.Boot=socket(Skin,Heel[I]).GetRotation();
            L.step(Path,loop(Actor.Cycle+I*.5f),Sign);
            if(Market) L.Goal.Z+=L.surface(Base);
            L.plant(Actor.Steps[I],Base,Sign,Dt);
            if(Market) L.riser(Base);
            Offset.Z=FMath::Min(Offset.Z,-L.settle());
        }
        Offset.Z=FMath::Min(Offset.Z,Actor.HipSink*FMath::Exp(-7.f*Dt));
        Actor.HipSink=Offset.Z;
        if(Offset.Z<-.0001)
        {
            // The three prop frames have their own root. Carry them with
            // the hips so a low step cannot pull the magazine out of hand.
            for(FName Joint:{FName(TEXT("Pelvis")),FName(TEXT("Tool")),FName(TEXT("Carry")),FName(TEXT("Bolt"))})
                adjust(Skin,Joint,FTransform(Offset));
            for(int32 I=0;I<Watch::Villager::Count;++I) Props[I].AddToTranslation(Offset);
        }
        for(int32 I=0;I<2;++I)
        {
            auto& L=Leg[I];
            const auto Mid=L.bend(Offset,Path,I ? 1.:-1.);
            const FQuat A=FQuat::FindBetween(L.Knee-L.Hip,Mid-L.Hip);
            const FQuat B=FQuat::FindBetween(A.RotateVector(L.Ankle-L.Knee),L.Goal-Mid);
            const FQuat C=L.Toe*(B*A*L.Boot).Inverse();
            auto Rotate=[&](FName Name,const FVector& At,const FQuat& Q)
            {
                adjust(Skin,Name,FTransform(Q,At-Q.RotateVector(At)));
            };
            Rotate(Thigh[I],L.Hip,A);
            Rotate(Shin[I],Mid,B);
            Rotate(Heel[I],L.Goal,C);
        }
    }

    // Other weapons have their own contact points. Transfer the distance
    // from wrist to curled fingers, then turn the two arm segments without
    // stretching either one or changing the authoring pose of the digits.
    void grip(UPoseableMeshComponent& Body,int32 Side,FVector Target,FQuat Hold)
    {
        const FName Upper=Side ? TEXT("UpperArmR"):TEXT("UpperArmL");
        const FName Lower=Side ? TEXT("ForearmR"):TEXT("ForearmL");
        const FName Wrist=Side ? TEXT("WristR"):TEXT("WristL");
        const double S=Side ? 1.:-1.;
        const auto& Ref=Body.GetSkinnedAsset()->GetRefSkeleton();
        auto location=[&](FName Joint)
        {
            FTransform Pose;
            for(int32 I=Ref.FindBoneIndex(Joint);I!=INDEX_NONE;I=Ref.GetParentIndex(I))
                Pose*=Body.BoneSpaceTransforms[I];
            return Pose.GetTranslation();
        };
        const FVector Root=location(Upper);
        const FVector Elbow=location(Lower);
        const FVector Hand=location(Wrist);
        Target-=Hold.RotateVector(gripOffset(S));
        const double A=(Elbow-Root).Length(),B=(Hand-Elbow).Length();
        const auto Reach=(Target-Root).GetSafeNormal(UE_SMALL_NUMBER,FVector(1,0,0));
        const double Dist=FMath::Clamp((Target-Root).Length(),FMath::Abs(A-B)+.1,A+B-.45);
        const double Along=(A*A+Dist*Dist-B*B)/(2.*Dist);
        const auto Pole=FVector::VectorPlaneProject(FVector(-.38,.86*S,-1.3),Reach).GetSafeNormal();
        const FVector Mid=Root+Along*Reach+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        auto pivot=[](FVector At,FQuat Q){ return FTransform(Q,At-Q.RotateVector(At)); };
        adjust(Body,Upper,pivot(Root,FQuat::FindBetween(Elbow-Root,Mid-Root)));
        adjust(Body,Lower,pivot(Mid,FQuat::FindBetween(location(Wrist)-Mid,Root+Reach*Dist-Mid)));
        adjust(Body,Wrist,pivot(location(Wrist),Hold*socket(Body,Wrist).GetRotation().Inverse()));
    }
}

bool AWatchScene::AnimateDefender(int32 Index,int32 CastId,const Watch::Player& Player,
    const FTransform& Base,float Clock,float Distance,float Dt,float Loading,FTransform* Attachments)
{
    using namespace WatchStage;
    namespace R=Watch::Villager;
    auto* Body=Performer(Index,CastId,Base);
    if(!Body)return false;
    const auto& Gait=Defenders[Index].Gait;
    auto& Act=Performances[Index];
    if(CastId==0)
    {
        SampleTake(Index,3,loop(Clock/5.6f));
        SampleTake(Index,0,loop(Clock/4.8f),Gait.Attend);
        if(Gait.GreetAge<1.8f)
            SampleTake(Index,5,Gait.GreetAge/1.8f,ease(0,.18f,Gait.GreetAge)*(1-ease(1.44f,1.8f,Gait.GreetAge)));
        SampleTake(Index,4,loop(Clock/3.4f),Gait.Spoken);
        const FVector Face=socket(*Body,TEXT("Head")).TransformPosition(FVector(1,0,150));
        adjust(*Body,TEXT("Head"),turnAbout(Face,FRotator(Gait.LookElevation*.69,Gait.Gaze*.79,0)));
        FinishTake(Index);
        return true;
    }
    const bool bArmed=Player.armed() && Watch::Arsenal::valid(Player.weapon);
    const bool bSide=bArmed && Player.weapon==0;
    const float Move=Gait.Effort;
    Act.Running=ease(205.f,615.f,Gait.Speed);
    const FKeeperStride Path(Gait.TravelYaw,Move,Gait.Duck,Act.Running);
    Act.Cycle=loop(Act.Cycle+Distance/Path.Length);
    SampleTake(Index,bArmed?6:0,loop((Clock+.59f*Index)/(bArmed?2.f:4.8f)));
    SampleTake(Index,1,Act.Cycle,Move);
    SampleTake(Index,2,Act.Cycle,Move*Act.Running);
    // Assign a single crouch weight across the static and travelling
    // takes. Sequential full-weight blending would erase the walk.
    const float LowWalk=Move*Gait.Duck;
    if(LowWalk<.9999f) SampleTake(Index,11,1.f,(Gait.Duck-LowWalk)/(1.f-LowWalk));
    SampleTake(Index,12,Act.Cycle,LowWalk);
    if(!Gait.bInAir) Act.JumpClock=-1.f;
    if(Gait.Tuck>.001f || Gait.Land>.001f)
    {
        float Flight=FMath::Clamp(.475f-Player.vertical*.058f,.16f,.77f);
        if(!Gait.bInAir) Flight=1.f-.22f*Gait.Land;
        else if(GetNetMode()==NM_Client)
            Flight=jumpPhase(Act,Player.z,Player.floorZ,Clock,Dt,
                (Act.Previous-Base.GetLocation()).SizeSquared()>125.*125.);
        SampleTake(Index,10,Flight,FMath::Max(Gait.Tuck,Gait.Land));
    }

    // The upper body can service the gun while the legs keep the current
    // travel phase. Pelvis and first spine motion carry into each action.
    const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
    auto& Locals=Body->BoneSpaceTransforms;
    if(bArmed && (Loading>=0.f || Gait.Sight>.001f || Gait.ShotAge<.25f))
    {
        TArray<FTransform,TInlineAllocator<40>> Lower;
        Lower.Append(Locals);
        SampleTake(Index,7,1.f,Gait.Sight);
        if(Gait.ShotAge<.25f)
            SampleTake(Index,8,Gait.ShotAge*4.f,1.f-ease(.155f,.25f,Gait.ShotAge));
        if(Loading>=0.f)
            SampleTake(Index,9,Loading,ease(0,.065f,Loading)*(1.f-ease(.92f,1.f,Loading)));
        const int32 Pelvis=Ref.FindBoneIndex(TEXT("Pelvis"));
        const FTransform Transfer=Locals[Pelvis].Inverse()*Lower[Pelvis];
        for(int32 I=1;I<Locals.Num();++I)
        {
            int32 Ancestor=I;
            while(Ref.GetParentIndex(Ancestor)>Pelvis) Ancestor=Ref.GetParentIndex(Ancestor);
            if(I==Pelvis || Ref.GetBoneName(Ancestor)==TEXT("ThighL") || Ref.GetBoneName(Ancestor)==TEXT("ThighR"))
                Locals[I]=Lower[I];
            if(Ref.GetParentIndex(I)==0 && I!=Pelvis) Locals[I]*=Transfer;
        }
    }
    keeperFeet(*Body,Act,Path,Base,Attachments,Watch::Wild::westStreet(RegionSeed),
               Gait.bInAir || Gait.Tuck>.05f || Gait.Land>.1f,Dt);
    const auto Spine=socket(*Body,TEXT("Torso")).TransformPosition(FVector(0,0,123));
    const float LowerGun=Player.switching>0 ?
        1.f-ease(0.f,1.f,FMath::Abs(2.f*Player.switching/Watch::Match::ChangeSeconds-1.f)):0.f;
    const auto Aim=turnAbout(Spine,FRotator(FMath::Clamp(Player.pitch,-60.f,58.f)*.84-22.*LowerGun,0,0));
    adjust(*Body,TEXT("Torso"),Aim);
    for(FName Joint:{FName(TEXT("Tool")),FName(TEXT("Carry")),FName(TEXT("Bolt"))})adjust(*Body,Joint,Aim);
    if(bSide && Player.castLock<=0.f)
    {
        const FTransform Stock=socket(*Body,TEXT("Tool"));
        const FTransform Relative=Attachments[R::Gun].Inverse()*Stock;
        Attachments[R::Gun]=Stock;
        Attachments[R::Bolt]*=Relative;
        Attachments[R::MagazineWell]*=Relative;
        Attachments[R::Muzzle]*=Relative;
        if(Loading>=0.f)
        {
            // The Mercy cassette is drawn from the side, unlike the
            // conventional magazines in the other receivers.
            const auto Tray=socket(*Body,TEXT("Carry"));
            Attachments[R::MagazineWell]=FTransform(FVector(-34,0,5))*Tray;
            Attachments[R::Bolt]=FTransform(FVector(-29,5,-1))*socket(*Body,TEXT("Bolt"));
        }
    }
    else
    {
        for(int32 I=0;I<2;++I)
        {
            const auto& Hand=Attachments[R::HandL+I];
            const FQuat Roll=FRotator(0,0,(I?-1.:1.)*(bArmed && Player.melee()?37.:54.)).Quaternion();
            grip(*Body,I,Hand.GetTranslation(),Hand.GetRotation()*Roll);
        }
    }
    FinishTake(Index);
    return true;
}

bool AWatchScene::AnimateHunter(int32 Index,int32 Kind,const FTransform& Base,float Clock,float Travel,
    float Dt,float Depth,bool bEngaged,FTransform* EffectBones)
{
    using namespace WatchStage;
    const int32 Slot=Hunters+Index;
    auto* Body=Performer(Slot,Watch::Cast::Humans+Kind,Base);
    if(!Body)return false;
    auto& Step=Gaits[Index];
    auto& Motion=Performances[Slot];
    constexpr float Breath[]={3.7f,2.2f,1.7f};
    if(Living[Index].Kind!=Kind)
    {
        Motion.Cycle=float(Step.Phase);
        Motion.Running=ease(.27f,1.f,Step.Drive);
        Motion.Strike=0.f;
    }
    const float Run=ease(.27f,1.f,Step.Drive);
    Motion.Running+=(Run-Motion.Running)*(1.f-FMath::Exp(-14.f*Dt));
    const float Length=FMath::Lerp(.28f,1.f,Motion.Running);
    const float Curve=Watch::HunterFeet::curve(Kind,Step);
    const float Stride=FoeMotion::Gaits[Kind].Cycle*FMath::Lerp(Length,.36f,Step.Limp);
    const float Start=Watch::HunterFeet::start(Motion.Hunter,Step,Kind,Motion.Cycle);
    Motion.Cycle=loop(Start+Travel*(1.f+FMath::Abs(Curve))/Stride);
    const float Phase=Motion.Cycle;
    const float Move=Step.Effort;
    SampleTake(Slot,0,loop(Clock*Breath[Kind]/UE_TWO_PI+.319f*Index));
    SampleTake(Slot,1,Phase,Move);
    SampleTake(Slot,2,Phase,Move*Motion.Running);
    SampleTake(Slot,6,Phase,Move*Step.Limp);
    // Frame 48 of 120 is contact. The authoritative countdown jumps to
    // 1.05 at that instant. Keep the follow-through even if a gate breaks.
    const float Attack=Step.LastAttack;
    const bool Follow=Attack>.63f && (Step.bAimed || Step.bImpact || Motion.Strike>.1f);
    const bool Swing=(bEngaged && Attack>0.f) || Follow;
    Motion.Strike+=((Swing?1.f:0.f)-Motion.Strike)*(1.f-FMath::Exp(-22.f*Dt));
    if(Motion.Strike>.001f)
    {
        const float T=loop(.4f-Attack/1.05f);
        SampleTake(Slot,Index%3==1?4:3,T,Motion.Strike*(1.f-.6f*Move));
        if(Step.bAimed && Step.FocusWeight>.001f)
        {
            const FVector Target=Base.InverseTransformPosition(Step.Contact);
            const FVector Chest=socket(*Body,TEXT("Torso")).TransformPosition(FVector(0,0,Kind==2 ? 171:116));
            const auto Face=(Target-Chest).Rotation();
            const float Amount=Step.FocusWeight*Motion.Strike;
            adjust(*Body,TEXT("Torso"),turnAbout(Chest,FRotator(
                Amount*FMath::Clamp(Face.Pitch,-24.,25.),Amount*FMath::Clamp(Face.Yaw,-31.,31.),0)));
        }
    }
    if(Step.AfterHit<.4f)
        SampleTake(Slot,5,Step.AfterHit*2.5f,ease(0,.028f,Step.AfterHit)*(1.f-ease(.13f,.4f,Step.AfterHit)));
    if(Depth>0.f)
        SampleTake(Slot,7,1.f-Depth/2.65f,ease(0,.45f,Depth));
    // Bind the audible step to the final cast, after the run, limp and
    // hit blends. Keep the procedural event if this rig is incomplete.
    const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
    static const FName Leg[]={TEXT("ThighL"),TEXT("ThighR"),TEXT("ShinL"),
        TEXT("ShinR"),TEXT("FootL"),TEXT("FootR")};
    bool bRig=Ref.FindBoneIndex(TEXT("Pelvis"))!=INDEX_NONE;
    for(FName Name:Leg) bRig&=Ref.FindBoneIndex(Name)!=INDEX_NONE;
    if(Depth>0.f || Living[Index].Kind!=Kind || !bRig ||
       FVector::DistSquared2D(Base.GetLocation(),Motion.Previous)>75.*75.)
        Motion.Hunter={};
    Motion.Previous=Base.GetLocation();
    if(Depth<=0.f && bRig)
    {
        EffectBones[FoeMotion::Pelvis]=socket(*Body,TEXT("Pelvis"));
        EffectBones[FoeMotion::FootL]=socket(*Body,TEXT("FootL"));
        EffectBones[FoeMotion::FootR]=socket(*Body,TEXT("FootR"));
        Watch::HunterFeet::settle(Motion.Hunter,Step,Kind,Phase,Curve,Base,Dt,EffectBones);
        // Parents first. Each offset is relative to the already corrected
        // parent chain so the shin meets the same ankle as the foot.
        for(int32 I=0;I<UE_ARRAY_COUNT(Leg);++I)
            adjust(*Body,Leg[I],socket(*Body,Leg[I]).Inverse()*EffectBones[FoeMotion::ThighL+I]);
    }
    FinishTake(Slot);
    // Use the actual blended claw for the strike cord, including its
    // windup and recoil. Afflictions ride the same visible chest and legs.
    // Keep procedural offsets when a skin or one of its joints is absent.
    auto Anchor=[&](FoeMotion::EJoint Joint,FName Name)
    {
        if(Ref.FindBoneIndex(Name)!=INDEX_NONE) EffectBones[Joint]=socket(*Body,Name);
    };
    Anchor(FoeMotion::ClawL,TEXT("ClawL"));
    Anchor(FoeMotion::ClawR,TEXT("ClawR"));
    Anchor(FoeMotion::Torso,TEXT("Torso"));
    Anchor(FoeMotion::ShinL,TEXT("ShinL"));
    Anchor(FoeMotion::ShinR,TEXT("ShinR"));
#if WITH_DEV_AUTOMATION_TESTS
    if(auto* Probe=Watch::HunterStudy::Capture; Probe && Probe->Index==Index)
    {
        Probe->Kind=Kind;
        Probe->Cycle=Motion.Cycle;
        Probe->StepSide=Step.StepSide;
        Probe->StepPoint=Step.StepPoint;
        for(int32 I=0;I<2;++I)
        {
            const FName Name=I ? TEXT("FootR"):TEXT("FootL");
            const auto Foot=socket(*Body,Name)*Base;
            const auto Rig=FoeMotion::Landmarks(Kind,I);
            Probe->Boot[I]=Foot.TransformPosition(Rig.Boot);
            Probe->Sole[I]=Probe->Boot[I];
            Probe->Sole[I].Z-=FoeMotion::RestHeight(Kind,I ? 1.:-1.,Rig.SoleHeight,Foot.GetRotation());
            Probe->Height[I]=Probe->Sole[I].Z-Base.GetLocation().Z;
        }
    }
#endif
    return true;
}

bool AWatchScene::AnimateRemains(int32 Index,float Sink)
{
    using namespace WatchStage;
    const auto& Pose=Fallen[Index];
    if(Pose.LastPose.IsEmpty())return false;
    const int32 Slot=Remains+Index;
    FTransform Base=Pose.Frame;
    const float Time=FMath::Min(1.f,Pose.Age/FoeMotion::FallDuration);
    const auto Push=Pose.Impulse.GetSafeNormal2D();
    const double Slide=ease(.015f,.57f,Time);
    const double Mass=Pose.Kind==2 ? .45:Pose.Kind==1?.76:1.;
    Base.AddToTranslation(Base.TransformVector(Push)*(24.*Slide*Mass)+FVector(0,0,-Sink*177.));
    Base.ConcatenateRotation(FRotator(0,Slide*Push.Y*Mass*19.,0).Quaternion());
    auto* Body=Performer(Slot,Watch::Cast::Humans+Pose.Kind,Base);
    if(!Body || Body->BoneSpaceTransforms.Num()!=Pose.LastPose.Num())return false;
    Body->BoneSpaceTransforms=Pose.LastPose;
    SampleTake(Slot,8,Time,ease(0,.194f,Time));
    FinishTake(Slot);
    return true;
}

void AWatchScene::SaveLastPose(int32 Index)
{
    const int32 Slot=WatchStage::Hunters+Index;
    auto& Old=Living[Index];
    Old.LastPose.Reset();
    if(ActorsOnStage.IsValidIndex(Slot) && ActorsOnStage[Slot] && ActorsOnStage[Slot]->IsVisible()
       && Performances[Slot].CastId==Watch::Cast::Humans+Old.Kind)
        Old.LastPose=ActorsOnStage[Slot]->BoneSpaceTransforms;
}

bool AWatchScene::AnimateFox(const FTransform& Base,float Clock,float Travel,float YawStep,bool Bonded,bool Bell)
{
    using namespace WatchStage;
    constexpr int32 Id=Companion;
    auto* Model=Performer(Id,Watch::Cast::Pip,Base);
    if(!Model)return false;
    const auto& S=PipGait;
    auto& Act=Performances[Id];
    const float Trot=ease(80.f,195.f,S.Speed),Run=ease(240.f,470.f,S.Speed);
    const float Step=FMath::Lerp(FMath::Lerp(43.f,76.f,Trot),131.f,Run);
    Act.Cycle=loop(Act.Cycle+Travel/Step);
    Act.Running=loop(Act.Running+FMath::Abs(YawStep)/72.f);
    const float Turning=ease(.28f,.86f,FMath::Abs(S.Turning));
    SampleTake(Id,0,loop(Clock/5.2f));
    SampleTake(Id,9,loop(Clock/3.56f),S.Bond*.77f);
    SampleTake(Id,8,loop(Clock/3.8f),S.Attend);
    SampleTake(Id,10,loop(Clock/1.34f),S.Pant);
    SampleTake(Id,4,loop(Clock/4.3f),S.Guard);
    SampleTake(Id,S.Look>0.f?14:13,loop(Clock/3.2f),FMath::Abs(S.Look)/46.f);
    SampleTake(Id,6,loop(Clock/4.94f),S.Sit);
    SampleTake(Id,7,loop(Clock/6.f),S.Lie);
    SampleTake(Id,5,loop(Clock/2.42f),S.Sniff);
    SampleTake(Id,1,Act.Cycle,S.Effort);
    SampleTake(Id,2,Act.Cycle,S.Effort*Trot);
    SampleTake(Id,3,Act.Cycle,S.Effort*Run);
    SampleTake(Id,S.Turning>0.f?12:11,Act.Running,S.Effort*Turning);
    auto Hide=[&](FName Joint)
    {
        const int32 Bone=Model->GetSkinnedAsset()->GetRefSkeleton().FindBoneIndex(Joint);
        if(Bone!=INDEX_NONE) Model->BoneSpaceTransforms[Bone].SetScale3D(FVector(.0001));
    };
    if(!Bell)Hide(TEXT("Bell"));
    if(!Bonded)Hide(TEXT("Satchel"));
    FinishTake(Id);
    return true;
}
