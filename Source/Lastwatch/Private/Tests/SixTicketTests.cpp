#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../ArsenalArt.h"
#include "../../RifleMotion.h"
#include "../../SixTicket.h"
#include "../../WatchTeamKit.h"

namespace SixTicketFit
{
    using V=FVector;
    namespace Tag=Watch::SixTicket;

    static FTransform shape(const Watch::Piece& P)
    {
        return FTransform(FRotator(P.pitch,P.yaw,P.roll),V(P.x,P.y,P.z)*100.,V(P.sx,P.sy,P.sz)*100.);
    }

    static FBox box(const FTransform& Frame)
    {
        const V R=.5*(Frame.TransformVector(V::ForwardVector).GetAbs()+
                      Frame.TransformVector(V::RightVector).GetAbs()+Frame.TransformVector(V::UpVector).GetAbs());
        return FBox(Frame.GetTranslation()-R,Frame.GetTranslation()+R);
    }

    // Sample the corners and intermediate tilts of the allowed spring
    // motion. Keep the sweep by height, since the bottom travels much
    // further than the eyelet. All probes remain in the weapon frame.
    struct FEnvelope
    {
        V Pin;
        FBox Latch{ForceInit},Hull{ForceInit};
        FBox Bands[13];
        TArray<V> Surface[Watch::Sculpt::LibraryEnd-Watch::Sculpt::GlovePalm];

        int32 band(double Z) const {return FMath::Clamp(FMath::FloorToInt((Z-Pin.Z+5.)*2.),0,12);}

        FEnvelope(bool Team,const Watch::Brush& Fixed,const Watch::Brush& Drop)
        {
            Pin=Tag::hinge(Team);
            for(auto& Strip:Bands) Strip.Init();
            for(const auto& P:Fixed.pieces)
                Latch+=box(shape(P)*FTransform(Pin));
            for(double Pitch:{-23.,-12.,0.,12.,23.})
            for(double Roll:{-8.,0.,11.,22.})
            for(double Yaw:{-15.,0.,15.})
            {
                const FTransform Swing(FRotator(Pitch,Yaw,Roll),Pin);
                for(const auto& P:Drop.pieces)
                {
                    const auto Extent=box(shape(P)*Swing);
                    Hull+=Extent;
                    for(int32 I=band(Extent.Min.Z);I<=band(Extent.Max.Z);++I) Bands[I]+=Extent;
                }
            }
        }

        bool contains(const V& Point,bool WithPin) const
        {
            if(WithPin && Latch.IsInside(Point)) return true;
            const auto& Slice=Bands[band(Point.Z)];
            return Slice.IsValid && Slice.IsInside(Point);
        }

        bool crosses(const Watch::Piece& P,const FTransform& Pose,bool WithPin)
        {
            const auto Frame=shape(P)*Pose;
            const auto Extent=box(Frame);
            bool Suspect=WithPin && Latch.Intersect(Extent);
            if(!Suspect && Hull.Intersect(Extent))
                for(int32 I=band(Extent.Min.Z);I<=band(Extent.Max.Z);++I)
                    Suspect |= Bands[I].IsValid && Bands[I].Intersect(Extent);
            if(!Suspect) return false;
            // The curved cuff, palm and thumb web can leave a large part
            // of their bounding boxes empty. Inspect the sculpt instead.
            if(P.kind<Watch::Sculpt::GlovePalm || P.kind>=Watch::Sculpt::LibraryEnd) return true;
            auto& Samples=Surface[P.kind-Watch::Sculpt::GlovePalm];
            if(Samples.IsEmpty()) Watch::Sculpt::Samples(P.kind,Samples);
            for(const auto& Node:Samples)
                if(contains(Frame.TransformPosition(Node),WithPin)) return true;
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSixTicketFit,"Lastwatch.Gameplay.SixTicket.Art",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSixTicketFit::RunTest(const FString&)
{
    using namespace SixTicketFit;
    namespace Art=Watch::ArsenalArt;
    namespace Rifle=Watch::SalvageRifle;
    namespace Kit=Watch::TeamKit;
    namespace Rig=Watch::Villager;
    for(bool Team:{false,true})
    {
        Watch::Brush Fixed,Drop;
        Tag::make(Fixed,Drop,Team);
        if(Fixed.pieces.empty() || Drop.pieces.empty()) return false;
        FEnvelope Sweep(Team,Fixed,Drop);
        int32 Punched=0;
        bool Sound=true;
        for(const auto* Group:{&Fixed,&Drop})
            for(const auto& P:Group->pieces)
            {
                Sound &= !P.glow && shape(P).IsValid() && shape(P).GetScale3D().GetMin()>0.;
                Punched+=Group==&Drop && P.kind==3 && P.rgb==Tag::Bench::Ink && P.z<-.037f;
            }
        const auto Label=Team ? TEXT("teammate"):TEXT("first person");
        AddInfo(FString::Printf(TEXT("%s ticket, %d pieces, swing envelope %s to %s cm"),
            Label,int32(Fixed.pieces.size()+Drop.pieces.size()),*Sweep.Hull.Min.ToString(),*Sweep.Hull.Max.ToString()));
        TestTrue(TEXT("Five knocks below the numeral, no light or oversized parts"),Sound && Punched==5 &&
                 Fixed.pieces.size()+Drop.pieces.size()<(Team ? 40u:72u));
        TestTrue(TEXT("Pin enters the receiver, ticket stays clear of both sights"),Team ?
            Sweep.Latch.Max.Y> -3.95 && Sweep.Hull.Max.Y< -4. :
            Sweep.Latch.Max.Y>12.8 && Sweep.Hull.Max.Y<12.6 && Sweep.Hull.Max.Z< -11.6);

        auto Clear=[&](const Watch::Brush& Group,const FTransform& Pose,const TCHAR* Name,int32 Index,bool Moving=true)
        {
            for(const auto& P:Group.pieces)
            {
                if(!Sweep.crosses(P,Pose,Moving)) continue;
                const auto Origin=(shape(P)*Pose).GetLocation();
                AddError(FString::Printf(TEXT("%s ticket overlaps %s at frame %d, shape %d at %s"),
                    Label,Name,Index,P.kind,*Origin.ToString()));
                return false;
            }
            return true;
        };
        if(!Team)
        {
            Watch::Brush Parts[Art::Count],Right,Fingers,Tips,Thumb,Trigger;
            for(int32 Barrel=0;Barrel<3;++Barrel)
            for(int32 Sight=0;Sight<2;++Sight)
            {
                Art::make(Parts,0,Barrel,Sight,0,&Right);
                if(!Clear(Parts[Art::Fixed],FTransform::Identity,TEXT("receiver"),0,false)) return false;
            }
            Rifle::fingers(Parts[Art::Palm],false);
            Rifle::knuckles(Fingers);
            Rifle::fingers(Tips,true);
            Rifle::thumb(Thumb);
            Rifle::trigger(Trigger);
            for(float Duration:{.79f,1.65f})
            {
                FRifleMotion M;
                constexpr float Dt=1.f/120.f;
                for(int32 I=0;I<=360;++I)
                {
                    const float Clock=I*Dt;
                    const float Load=Clock<1.f ? 0.f:FMath::Max(0.f,Duration+1.f-Clock);
                    M.Update(Dt,Clock,V::ZeroVector,FRotator::ZeroRotator,I>=12 && I<100,I>=63 ? 1:0,Load,Duration);
                    if(!Clear(Parts[Art::Bolt],M.Bolt,TEXT("bolt"),I) ||
                       !Clear(Parts[Art::Loop],M.Loop,TEXT("lever"),I) ||
                       !Clear(Parts[Art::Pack],M.Pack,TEXT("feed"),I) ||
                       !Clear(Parts[Art::Palm],M.Palm,TEXT("palm"),I) ||
                       !Clear(Parts[Art::Sleeve],M.Sleeve,TEXT("loading cuff"),I) ||
                       !Clear(Right,Art::shootingSleeve(0,M.Grip),TEXT("firing sleeve"),I) ||
                       !Clear(Fingers,M.Knuckles,TEXT("knuckles"),I) ||
                       !Clear(Tips,M.Digits,TEXT("fingertips"),I) ||
                       !Clear(Thumb,M.Thumb,TEXT("thumb"),I) ||
                       !Clear(Trigger,M.Trigger,TEXT("trigger finger"),I)) return false;
                }
            }
        }
        else
        {
            Watch::Brush Parts[Kit::Count],Person[Rig::Count];
            Kit::make(Parts,0);
            Rig::Build(Person,true);
            for(int32 B=0;B<Kit::Count;++B)
                if(B!=Kit::Moving && B!=Kit::Loader &&
                   !Clear(Parts[B],FTransform::Identity,TEXT("team receiver"),B,false)) return false;
            for(float Pitch:{-85.f,-45.f,0.f,45.f,85.f})
            {
                Rig::State Life;
                FTransform J[Rig::Count];
                Watch::Player P;
                P.weapon=0; P.pitch=Pitch;
                for(int32 I=0;I<=200;++I)
                {
                    const float Clock=I/60.f;
                    P.shots=I>=12 ? 1:0;
                    P.castLock=I>=153 ? FMath::Max(0.f,.63f-(I-153)/60.f):0.f;
                    P.reload=I<45 ? 0.f:FMath::Max(0.f,P.reloadSeconds()-(I-45)/60.f);
                    const float Phase=P.reload<=0 ? -1.f:1.f-P.reload/P.reloadSeconds();
                    Rig::Update(Life,true,1.f/60.f,Clock,0,0,false,0,Pitch,P.shots,Phase,false,0,J);
                    Kit::pose(P,Life,Clock,J);
                    auto Held=[&](int32 Bone) {return J[Bone].GetRelativeTransform(J[Rig::Gun]);};
                    if(!Clear(Parts[Kit::Moving],Held(Rig::Bolt),TEXT("bolt handle"),I) ||
                       !Clear(Parts[Kit::Loader],Held(Rig::MagazineWell),TEXT("cassette"),I)) return false;
                    for(int32 Bone:{Rig::HandL,Rig::HandR,Rig::FingersL,Rig::FingersR,Rig::SleeveL,Rig::SleeveR})
                        if(!Clear(Person[Bone],Held(Bone),TEXT("glove or cuff"),I)) return false;
                }
            }
        }
    }
    return true;
}
#endif
