#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../YardArt.h"
#include "../../Oilskin.h"
#include "../../SculptSurface.h"
#include "../../SurvivorArt.h"
#include "../../WatchGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchYardArtTest,"Lastwatch.Gameplay.Town.PracticeCoat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchYardArtTest::RunTest(const FString&)
{
    namespace Art=Watch::YardArt;
    namespace Site=Watch::Oilskin;
    using V=FVector;
    Watch::Brush B[Art::Count];
    Art::make(B);
    TArray<V> Corners[Art::Count];
    bool Valid=true;
    int32 Pieces=0;
    int32 Marks=0;
    for (int J=0;J<Art::Count;++J)
    {
        Valid &= !B[J].pieces.empty();
        for (const auto& P:B[J].pieces)
        {
            ++Pieces;
            Valid &= !P.glow && P.kind>=0 && P.kind<Watch::Sculpt::End &&
                P.sx>0 && P.sy>0 && P.sz>0 && P.rgb>0 && P.rgb<=0xffffffu;
            if (J==Art::Rack && P.sy>1.4f && P.z<.05f &&
                (FMath::Abs(Site::Y+P.x-Site::LineY)<.001f ||
                 FMath::Abs(Site::Y+P.x-Site::BladeY)<.001f)) ++Marks;
            const auto Q=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
            const auto Mid=V(P.x,P.y,P.z)*100.;
            for (int K=0;K<8;++K)
            {
                const V D(P.sx*(K&1 ? 50:-50),P.sy*(K&2 ? 50:-50),P.sz*(K&4 ? 50:-50));
                const V At=Mid+Q.RotateVector(D);
                Valid &= !At.ContainsNaN();
                Corners[J].Add(At);
            }
        }
    }
    TestTrue(TEXT("Cloth, kettle, rack and two slats use a bounded, unlit kit"),
        Valid && Pieces>140 && Pieces<390 && Marks==2);
    for (const auto& P:Corners[Art::Rack])
        Valid &= FMath::Abs(P.Y)<86. && P.Z<245. && (P.X<43. || P.Z<9.1);
    TestTrue(TEXT("Only the low stance boards enter the playable yard"),Valid);

    // Check the actual board on the south fence, rather than assuming
    // that the art's bay length and diagonal stayed the same.
    Watch::Brush Rail;
    Watch::SurvivorArt::boundary(Rail);
    double BraceSlope=0.,BraceCentre=0.,BraceEdge=0.;
    for (const auto& P:Rail.pieces)
    {
        if (P.kind!=0 || P.sx<2.f || P.pitch<9.f || FMath::Abs(P.y-Site::Y)>.22f ||
            FMath::Abs(P.x-Site::X)>1.3f || P.z>1.f) continue;
        BraceSlope=FMath::Tan(FMath::DegreesToRadians(double(P.pitch)));
        BraceCentre=100.*(P.z+(Site::X-P.x)*BraceSlope);
        BraceEdge=100.*(P.y+P.sy*.5-Site::Y);
    }
    int32 Posts=0;
    for (const auto& P:B[Art::Rack].pieces)
    {
        if (P.x>=0 || P.sz<2.f) continue;
        if (P.z-.5f*P.sz<0 && P.z+.5f*P.sz>2.24f && P.x+.5f*P.sx<-.05f) ++Posts;
    }
    TestTrue(TEXT("Two posts stand on the ground behind the existing diagonal bay"),
        Posts==2 && BraceSlope>.22 && BraceSlope<.32 && BraceEdge>19. && BraceEdge<21.);
    bool Lane=true;
    for (unsigned Seed=1;Seed<=256;++Seed)
    {
        const auto Layout=Watch::Wild::layout(Seed);
        Watch::Wild::Detail::obstacles(Layout,[&](Watch::Wild::Point P,float Radius)
        {
            const float D=FMath::Clamp(P.y,Site::Y,Site::LineY);
            const auto NearX=FMath::Clamp(P.x,Site::X-.705f,Site::X+.705f);
            Lane &= FMath::Square(P.x-NearX)+FMath::Square(P.y-D)>FMath::Square(Radius);
        });
    }
    TestTrue(TEXT("Neither stance board nor the intervening lane enters a seeded station"),Lane);

    // Look straight down the range through the planted Drowned volumes.
    // The hanging profile is shallow so it can sit on the village rail.
    // Its actual cloth must still cover the projected head, shoulder and
    // chest centres and the adjacent points inside those target volumes.
    const auto Dressed=[&](int Group,int Shape,const Watch::Target& Zone)
    {
        for (const auto& P:B[Group].pieces)
        {
            if (P.kind!=Shape || P.pitch!=0 || P.roll!=0 || P.yaw!=0) continue;
            bool Covered=true;
            for (int I=0;I<5;++I)
            {
                const double Y=Zone.y+Zone.radius*(I==1 ? -.48:I==2 ? .48:0.);
                const double Z=Zone.z+Zone.radius*(I==3 ? -.43:I==4 ? .43:0.);
                const double D=Watch::Sculpt::Front(Shape,(Y-P.y)/P.sy,(Z-P.z)/P.sz);
                Covered &= D>=-.5 && FMath::Abs(P.x+D*P.sx-Zone.x)<Zone.radius+.012;
            }
            if (Covered) return true;
        }
        return false;
    };
    TestTrue(TEXT("Cookpot hood covers the Drowned head volume"),
        Dressed(Art::Headgear,Watch::Sculpt::Belly,Watch::Head[Site::Kind]));
    TestTrue(TEXT("A plain rope-bound sack covers the corresponding shoulder"),
        Dressed(Art::Coat,Watch::Sculpt::Belly,Watch::Weak[Site::Kind]));
    TestTrue(TEXT("The coat spans the centre of the Drowned chest"),
        Dressed(Art::Coat,Watch::Sculpt::OilCoat,Watch::Target{0,0,1.04f,.44f}));
    for (int J=Art::LeftSlat;J<=Art::RightSlat;++J)
    {
        const float Offset=J==Art::LeftSlat ? -.25f:.25f;
        bool Covered=false;
        for (const auto& P:B[J].pieces)
            Covered |= P.kind==0 && P.sz>.59f && FMath::Abs(P.y-Offset)<.001f &&
                FMath::Abs(P.z-.365f)<.04f && P.sy>.19f;
        TestTrue(TEXT("Hinged board covers a planted lower leg"),Covered);
    }

    bool Stable=true,Free=true,Reacts=true;
    double Closest=1.e3,Most=0.;
    for (const auto Zone:{Site::Zone::Body, Site::Zone::Head, Site::Zone::Shoulder,
                         Site::Zone::Leg, Site::Zone::Blade, Site::Zone::Spell})
    {
        FTransform Prior[Art::Count];
        Art::pose(Prior,1.f,-1.f,0);
        double Motion=0.;
        for (int I=0;I<=83;++I)
        {
            const float T=I/60.f;
            FTransform Now[Art::Count],Idle[Art::Count];
            Art::pose(Now,1.f+T,T,int(Zone));
            Art::pose(Idle,1.f+T,-1.f,0);
            Stable &= Now[Art::Rack].Equals(FTransform::Identity);
            const V Neck(19.6,-8.7,158.4);
            Stable &= Now[Art::Headgear].TransformPosition(Neck).Equals(
                Now[Art::Coat].TransformPosition(Neck),.0001);
            for (int J=Art::Coat;J<Art::Count;++J)
            {
                const auto& Q=Now[J].GetRotation();
                Stable &= Now[J].IsValid() && Q.AngularDistance(Prior[J].GetRotation())<.108;
                Motion=FMath::Max(Motion,Q.AngularDistance(Idle[J].GetRotation()));
                if (I==0 || T>=1.25f) Stable &= Now[J].Equals(Idle[J],.0001);
                if (J==Art::LeftSlat || J==Art::RightSlat)
                {
                    const V Pin(27.2,J==Art::LeftSlat ? -25.:25.,69.9);
                    Stable &= Now[J].TransformPosition(Pin).Equals(Pin,.0001);
                }
                for (const auto& C:Corners[J])
                {
                    const V P=Now[J].TransformPosition(C);
                    Free &= P.Z>1. && P.Z<219.9 && P.X<45. && FMath::Abs(P.Y)<61.;
                    Most=FMath::Max(Most,P.X);
                    if (J<Art::LeftSlat) continue;
                    const double Brace=BraceCentre-P.Y*BraceSlope;
                    if (FMath::Abs(P.Z-Brace)<6.3)
                    {
                        Closest=FMath::Min(Closest,P.X-BraceEdge);
                        Free &= P.X>BraceEdge;
                    }
                }
                Prior[J]=Now[J];
            }
        }
        Reacts &= Motion>.024;
    }
    AddInfo(FString::Printf(TEXT("%d pieces, maximum reach %.2f cm, brace clearance %.2f cm"),Pieces,Most,Closest));
    TestTrue(TEXT("All reactions decay smoothly on their own hinges"),Stable && Reacts);
    TestTrue(TEXT("Slats clear the brace and remain behind the perimeter"),Free);
    return true;
}
#endif
