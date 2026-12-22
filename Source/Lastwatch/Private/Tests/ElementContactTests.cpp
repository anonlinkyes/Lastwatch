#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchMagicArt.h"
#include "Misc/AutomationTest.h"

namespace Watch::ContactStudy
{
    struct Stroke
    {
        int32 Hue;
        FTransform Pose;
    };
    struct Frame
    {
        TArray<Stroke> Marks;
        void operator()(int32 Tint,const FTransform& Pose)
        {
            Marks.Add(Stroke{Tint,Pose});
        }
        bool matches(const Frame& Other) const
        {
            if(Marks.Num()!=Other.Marks.Num()) return false;
            for(int I=0;I<Marks.Num();++I)
                if(Marks[I].Hue!=Other.Marks[I].Hue ||
                   !Marks[I].Pose.Equals(Other.Marks[I].Pose,.0001)) return false;
            return true;
        }
    };
    struct Pair
    {
        int In,Out,Reaction,Accent;
    };
    constexpr Pair Reactions[]={
        {2,1,Resonance::Steam,6}, {1,2,Resonance::Fracture,1},
        {1,3,Resonance::Flashover,1}, {2,3,Resonance::Conduction,2}
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReactionSigns,"Lastwatch.Gameplay.ElementContact.Reactions",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchReactionSigns::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    namespace R=Watch::Resonance;
    using namespace Watch::ContactStudy;
    const FVector Source(32.,-84.,138.),Point(690.,-84.,138.);
    for(const auto& P:Reactions)
    {
        float Heat=0.f,Frost=0.f;
        R::impact(P.In,45.f,Heat,Frost);
        const auto Contact=R::impact(P.Out,55.f,Heat,Frost);
        if(Contact.combo!=P.Reaction)
        {
            AddError(TEXT("Element setup no longer produces the expected reaction"));
            return false;
        }
        const int Stale=P.Reaction==R::Steam ? R::Fracture:R::Steam;
        Frame Normal,Old,Mixed,Repeat,NewShot;
        Art::roundHit(Normal,P.Out,.14f,Point,Source,0,19);
        Art::roundHit(Old,P.Out,.14f,Point,Source,Stale,19);
        Art::roundHit(Mixed,P.Out,.14f,Point,Source,Contact.combo,19);
        Art::roundHit(Repeat,P.Out,.14f,Point,Source,Contact.combo,19);
        Art::roundHit(NewShot,P.Out,.14f,Point,Source,Contact.combo,20);
        TestTrue(TEXT("Only a matching charge leaves a second trail"),Normal.matches(Old) &&
            !Normal.matches(Mixed) && Mixed.Marks.Num()>Normal.Marks.Num());
        TestTrue(TEXT("Deterministic arcs with variation between strikes"),
            Mixed.matches(Repeat) && !Mixed.matches(NewShot));

        // Compare the extra strokes to the plain shot. The impact is
        // level, so these extents are relative to world up and right.
        FBox Reach(ForceInit);
        bool HasAccent=false;
        for(int I=Normal.Marks.Num();I<Mixed.Marks.Num();++I)
        {
            Reach+=Mixed.Marks[I].Pose.GetLocation()-Point;
            HasAccent|=Mixed.Marks[I].Hue==P.Accent;
        }
        TestTrue(TEXT("The original element leaves a second color"),HasAccent);
        if(P.Reaction==R::Fracture)
            TestTrue(TEXT("The hot seam splits in two"),Reach.Min.Y< -26. && Reach.Max.Y>26.);
        else if(P.Reaction==R::Conduction)
            TestTrue(TEXT("The current runs down the frost"),Reach.Min.Z< -26.);
        else
            TestTrue(TEXT("Steam and flame lift apart"),Reach.Max.Z>24. && Reach.Max.Y>8. && Reach.Min.Y< -8.);

        Frame First,Plain,Early,EarlyCombo,Miss;
        const float ContactAt=Art::contactDelay(P.Out);
        Art::spell(Early,P.Out,ContactAt-.01f,Source,Point,true);
        Art::spell(EarlyCombo,P.Out,ContactAt-.01f,Source,Point,true,P.Reaction);
        Art::spell(First,P.Out,ContactAt+.086f,Source,Point,true,P.Reaction);
        Art::spell(Plain,P.Out,ContactAt+.086f,Source,Point,true);
        Art::spell(Miss,P.Out,.39f,Source,Point,false,P.Reaction);
        TestTrue(TEXT("Spell reaction begins on contact and never on a miss"),
            Early.matches(EarlyCombo) && First.Marks.Num()>Plain.Marks.Num() && Miss.Marks.IsEmpty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchElementEnvelope,"Lastwatch.Gameplay.ElementContact.Visibility",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchElementEnvelope::RunTest(const FString&)
{
    namespace Art=Watch::MagicArt;
    namespace Book=Watch::Resonance;
    int32 MaxShots=0,MaxSpells=0;
    double Largest=0.;
    bool Sound=true,Empty=true;
    for(const auto& P:Watch::ContactStudy::Reactions)
    {
        const int Id=Book::atPage(P.Out,1);
        for(double Range:{35.,155.,440.,2600.})
        for(int Step=0;Step<=120;++Step)
        {
            const float Age=Step/120.f;
            const FVector Source(17.,-245.,160.);
            const FVector Target=Source+(Range==155. ? FVector::UpVector:FVector::ForwardVector)*Range;
            int Count=0;
            bool Shot=true;
            auto Trace=[&](int32 Color,const FTransform& Pose)
            {
                ++Count;
                const auto Extent=Pose.GetScale3D()*100.;
                Sound &= Color>=0 && Color<Art::SwatchCount && Pose.IsValid() && Extent.GetMin()>0.;
                if(Shot)
                {
                    // Compare thickness to range so a long thin trail
                    // can never count as a large opaque particle.
                    Largest=FMath::Max(Largest,Extent.GetMin()/Range);
                    Sound &= FVector::Dist(Pose.GetLocation(),Target)<Range*.32;
                }
            };
            Art::roundHit(Trace,P.Out,Age,Target,Source,P.Reaction,23);
            MaxShots=FMath::Max(Count,MaxShots);
            if(Age>=Art::HitTime) Empty &= Count==0;
            Count=0;
            Shot=false;
            Art::spell(Trace,Id,Age,Source,Target,true,P.Reaction,23);
            MaxSpells=FMath::Max(Count,MaxSpells);
            if(Age>=Art::SpellTime) Empty &= Count==0;
        }
    }
    AddInfo(FString::Printf(TEXT("Peaks %d weapon / %d spell instances, widest solid contact %.2f%% of range"),
                            MaxShots,MaxSpells,100.*Largest));
    TestTrue(TEXT("All four reactions fit the shared meshes at near, vertical and long contacts"),Sound && Empty);
    TestTrue(TEXT("Limited solid coverage at melee distance"),Largest<.012);
    TestTrue(TEXT("No unbounded showers of sparks"),MaxShots>0 && MaxShots<=40 && MaxSpells>0 && MaxSpells<132);
    return true;
}
#endif
