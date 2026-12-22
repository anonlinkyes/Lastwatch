#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../VillagerMotion.h"
#include "../../TownLife.h"
#include "../../SculptSurface.h"

namespace Watch::KeeperArt::Tests
{
    static int count(const Brush& Art,int Shape)
    {
        int Found=0;
        for(const auto& P:Art.pieces) Found+=P.kind==Shape;
        return Found;
    }

    // Follow the fitted thirds of the seam through the widest vowels.
    // The local joint is in centimetres. Probe the rendered face in the
    // same coordinate space as the brush, including the worker offset.
    static bool lipsSeated(const Brush& Face,const Brush& Mouth)
    {
        const Piece* Model=nullptr;
        for(const auto& P:Face.pieces) if(P.kind==Sculpt::KeeperFace) Model=&P;
        if(!Model || Mouth.pieces.size()!=3) return false;
        const auto AtRest=Portrait::sample(.0,100.*Model->z,{},0.,0.,0.);
        const auto Vowel=Portrait::sample(.09,100.*Model->z,{0.,1.,0.,1.},0.,0.,0.);
        for(const auto* Gesture:{&AtRest,&Vowel})
        {
            for(const auto& P:Mouth.pieces)
            {
                const FVector At=Gesture->Mouth.TransformPosition(FVector(P.x,P.y,P.z)*100.)*.01;
                const double Surface=Sculpt::Front(Model->kind,(At.Y-Model->y)/Model->sy,
                                                    (At.Z-Model->z)/Model->sz);
                const double Lift=At.X-Model->x-Surface*Model->sx;
                if(Surface<0. || Lift<-.001 || Lift>P.sx*.495) return false;
            }
        }
        return true;
    }

    // Probe the actual triangle surface, including the recessed sockets.
    // The white of each eye must intersect its face. Eyelids can then
    // close over the same line with a very small change in depth.
    static bool eyesSeated(const Brush& Face,const Brush& Eyes)
    {
        namespace Ward=SurvivorArt::Wardrobe;
        if(count(Face,Sculpt::KeeperFace)!=1) return false;
        const Piece* Model=nullptr;
        for(const auto& P:Face.pieces) if(P.kind==Sculpt::KeeperFace) Model=&P;
        if(!Model) return false;
        int Visible=0;
        for(const auto& P:Eyes.pieces)
        {
            if(P.rgb!=Ward::Linen || P.sy<.025f) continue;
            const double X=Sculpt::Front(Model->kind,(P.y-Model->y)/Model->sy,(P.z-Model->z)/Model->sz);
            const double Lift=P.x-Model->x-Model->sx*X;
            if(X<0 || Lift<-.003 || Lift>.0065 || FMath::Abs(P.z-Model->z)>.0001) return false;
            Visible |= P.y>0 ? 1 : 2;
        }
        return Visible==3;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchKeeperScaffold,"Lastwatch.Gameplay.Watchkeepers.Sculpture",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchKeeperScaffold::RunTest(const FString&)
{
    namespace Rig=Watch::Villager;
    namespace Shop=Watch::TownLife;
    namespace Form=Watch::Sculpt;
    namespace Probe=Watch::KeeperArt::Tests;
    bool Faces=true,Cloth=true,Hands=true,Boots=true,Reading=true;
    bool Corners=true;
    TSet<int32> Proportions;
    auto Record=[&Proportions](const Watch::Brush& Face)
    {
        for(const auto& P:Face.pieces)
            if(P.kind==Form::KeeperFace)
                Proportions.Add(FMath::RoundToInt(P.sx*1000)*1000+FMath::RoundToInt(P.sy*1000));
    };
    TArray<FVector> Leather;
    Form::Samples(Form::FieldBoot,Leather);
    Boots &= !Leather.IsEmpty();
    Watch::Brush Shape[Rig::Count];
    for(int Index=-1;Index<Rig::AppearanceCount;++Index)
    {
        Rig::Build(Shape,Index>=0,Index);
        Record(Shape[Rig::Head]);
        Corners &= Probe::lipsSeated(Shape[Rig::Head],Shape[Rig::Mouth]);
        Faces &= Probe::eyesSeated(Shape[Rig::Head],Shape[Rig::Eyes]) &&
                 Probe::count(Shape[Rig::Head],Form::HairCap)>0;
        Cloth &= Probe::count(Shape[Rig::Chest],Form::KeeperCoat)==1 &&
                 Probe::count(Shape[Rig::Chest],Form::Pack)>0 &&
                 Probe::count(Shape[Rig::Scarf],Form::HoodTail)>0 &&
                 Probe::count(Shape[Rig::Chest],Form::Roll)==int(Index>=0);
        for(int I=0;I<2;++I)
        {
            Hands &= Probe::count(Shape[Rig::HandL+I],Form::GlovePalm)==1 &&
                     Probe::count(Shape[Rig::HandL+I],Form::ThumbWeb)==1 &&
                     Probe::count(Shape[Rig::FingersL+I],Form::Finger)==4 &&
                     Probe::count(Shape[Rig::FingersL+I],Form::FingerPad)==4;
            Cloth &= Probe::count(Shape[Rig::ThighL+I],Form::Trouser)==1 &&
                     Probe::count(Shape[Rig::ArmL+I],Form::Smock)==1;
            const auto& Foot=Shape[Rig::BootL+I];
            Boots &= Probe::count(Foot,Form::FieldBoot)==1;
            double Floor=1.,Lowest=1.;
            for(const auto& P:Foot.pieces)
            {
                if(P.kind==0) Floor=FMath::Min(Floor,P.z-.5*P.sz);
                if(P.kind!=Form::FieldBoot) continue;
                const FRotator Angles(P.pitch,P.yaw,P.roll);
                for(const auto& Dot:Leather)
                    Lowest=FMath::Min(Lowest,P.z+Angles.RotateVector(Dot*FVector(P.sx,P.sy,P.sz)).Z);
            }
            Boots &= FMath::Abs(Floor+.08)<.001 && Lowest>=Floor && Lowest<Floor+.016;
        }
        if(Index==-1)
        {
            // The book gesture uses a 6.25 cm fingertip landmark.
            const FVector Contact(0,0,.0625);
            double Nearest=1.;
            for(const auto& P:Shape[Rig::FingersR].pieces)
            {
                if(P.kind!=Form::FingerPad) continue;
                const FVector Tip=FVector(P.x,P.y,P.z)+FRotator(P.pitch,P.yaw,P.roll).RotateVector(FVector(0,0,P.sz*.5));
                Nearest=FMath::Min(Nearest,FVector::Dist(Contact,Tip));
            }
            Reading &= Nearest<.018;
        }
    }
    Watch::Brush Crew[Shop::Count];
    Shop::build(Crew);
    for(int Person=0;Person<Shop::Workers;++Person)
    {
        const auto* Set=Crew+Shop::first(Person);
        Record(Set[Shop::Head]);
        Corners &= Probe::lipsSeated(Set[Shop::Head],Set[Shop::Mouth]);
        Faces &= Probe::eyesSeated(Set[Shop::Head],Set[Shop::Eyes]);
        Cloth &= Probe::count(Set[Shop::Coat],Form::KeeperCoat)==1;
        Boots &= Probe::count(Set[Shop::Legs],Form::FieldBoot)==2;
        for(int I=0;I<2;++I)
        {
            Hands &= Probe::count(Set[Shop::PalmL+I],Form::GlovePalm)==1;
            Cloth &= Probe::count(Set[Shop::UpperL+I],Form::Smock)==1 &&
                     Probe::count(Set[Shop::LowerL+I],Form::Forearm)==1;
        }
    }
    TestTrue(TEXT("Both mouth corners and the center stay on the chin throughout a syllable"),Corners);
    TestTrue(TEXT("Each named worker and keeper has their own face proportions"),Proportions.Num()==8);
    TestTrue(TEXT("All eight portraits place both eyes in the sculpted sockets on the blink line"),Faces);
    TestTrue(TEXT("Seated, working and armed figures keep tailored silhouettes and fitted packs"),Cloth);
    TestTrue(TEXT("The boot upper meets the sole pads without extending below the ground"),Boots);
    TestTrue(TEXT("Hands retain their tool pivots and moving fingertips meet the ledger"),Hands && Reading);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPortraitMotion,"Lastwatch.Gameplay.Watchkeepers.Expressions",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPortraitMotion::RunTest(const FString&)
{
    namespace Rig=Watch::Villager;
    namespace Shop=Watch::TownLife;
    namespace Acting=Watch::Portrait;
    using Tone=Acting::Mood;
    bool Held=true,Reply=true,Still=true,Tracking=true;
    // Score the gestures in head space so motion of the body or camera
    // cannot accidentally count as the lift of a brow or a smile.
    for(int32 Rate:{30,60,144})
    {
        Rig::State Mira;
        FTransform Pose[Rig::Count];
        auto Local=[&](int Index){return Pose[Index].GetRelativeTransform(Pose[Rig::Head]);};
        double Largest=0.,Previous=0.;
        for(int32 I=0;I<Rate*6;++I)
        {
            const float T=float(I)/Rate;
            const Tone Emotion=T<2 ? Tone::Warm : T<4 ? Tone::Worried : Tone::Resolve;
            Rig::Update(Mira,false,1.f/Rate,T,0,0,false,0,0,0,-1,true,19,Pose,false,false,0,0,
                        {-1,Emotion,T<3.f ? 1.f:0.f,-17.f});
            const double Corners=Local(Rig::LipCorners).GetTranslation().Z;
            const double Arch=Local(Rig::InnerBrows).GetTranslation().Z-Local(Rig::Brows).GetTranslation().Z;
            const double Open=Local(Rig::Mouth).GetScale3D().Z;
            const double Lower=Local(Rig::LowerLip).GetTranslation().Z;
            Largest=FMath::Max(Largest,Open);
            Held &= FMath::Abs(Lower-Previous)*Rate<6.0 && FMath::Abs(Lower)<.63;
            Previous=Lower;
            if(T>1.5 && T<2) Reply &= Corners>.086 && Arch<-.03;
            if(T>3.45 && T<4) Reply &= Corners<-.08 && Arch>.14;
            if(T>5) Reply &= Arch<-.09 && FMath::Abs(Lower)<.05 && Open<1.08;
            if(T>3) Tracking &= Pose[Rig::Head].Rotator().Pitch<-12.;
        }
        Reply &= Largest>2.2;
    }
    // All three workers use the same delivery system but only the
    // identified speaker moves the lower lip. Compare with the exact
    // same work cycle and guest position at the same time of day.
    const Watch::Wild::Point Camp{17.f,9.25f};
    // Use the central work board approach for Bram, over seven metres
    // from the building pivot and a few paces outside the rail.
    const FVector Visitor[Shop::Workers]={{1700,706,165},{320,-1080,165},{1225,860,165}};
    for(int Who=0;Who<Shop::Workers;++Who)
    {
        double Lift=0.,Angle=0.;
        for(int I=0;I<120;++I)
        {
            const float T=I/30.f;
            Shop::Frame Neutral,Spoken,Far;
            Shop::sample(Neutral,Camp,true,1,0,T,Visitor[Who]);
            Shop::sample(Spoken,Camp,true,1,0,T,Visitor[Who],{Who,Tone::Worried,1.f,0});
            Shop::sample(Far,Camp,true,1,0,T,FVector::ZeroVector);
            for(int Index=0;Index<Shop::Workers;++Index)
            {
                const int Base=Shop::first(Index);
                const FTransform* P=Spoken.Poses+Base;
                if(Index==Who)
                {
                    const FTransform Lower=P[Shop::LowerLip].GetRelativeTransform(P[Shop::Head]);
                    Lift=FMath::Max(Lift,-Lower.GetTranslation().Z);
                    Angle=FMath::Max(Angle,P[Shop::Head].Rotator().Pitch-
                        Far.Poses[Base+Shop::Head].Rotator().Pitch);
                    Held &= FMath::Abs(P[Shop::Focus].GetScale3D().Z-P[Shop::Eyes].GetScale3D().Z)<.001;
                }
                else Still &= P[Shop::LowerLip].Equals(Neutral.Poses[Base+Shop::LowerLip],.0001);
                Still &= P[Shop::Tool].Equals(Neutral.Poses[Base+Shop::Tool],.0001);
            }
        }
        Reply &= Lift>.29;
        Tracking &= Angle>9.;
    }
    TestTrue(TEXT("Mira and all three workers address the visitor while holding a line"),Tracking);
    TestTrue(TEXT("Brow and mouth convey each tone with independent speech and rest"),Reply);
    TestTrue(TEXT("Lower lip travel is continuous and bounded through a change of tone"),Held);
    TestTrue(TEXT("Other workers and the implement pivots never inherit a speaking gesture"),Still);
    return true;
}
#endif
