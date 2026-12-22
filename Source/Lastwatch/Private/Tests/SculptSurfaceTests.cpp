#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../SculptSurface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCarvingCheck,"Lastwatch.Gameplay.Foes.Surface",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchCarvingCheck::RunTest(const FString&)
{
    using namespace Watch::Sculpt;
    for(uint32 Profile=0;Profile<=10;++Profile)
    {
        for(uint32 Basic=0;Basic<4;++Basic)
        {
            // Only cylinders with profile 10 and boxes with profiles
            // 1..9 are live stock shapes. Primitive 0 keeps all its bits.
            if(Profile && (Basic==1 || Basic==2 || (Basic==3 && Profile<10))) continue;
            const auto Legacy=(Profile<<28)|(Basic<<24)|0xcffffff;
            TestEqual(TEXT("Traditional primitive or bevel stays distinct"),fromCode(Legacy),-1);
        }
    }
    for(int32 Id=Skull;Id<LibraryEnd;++Id)
    {
        TestEqual(Path(Id)+TEXT(" Decode matte"),fromCode(shapeCode(Id)),Id);
        TestEqual(Path(Id)+TEXT(" Decode glowing"),fromCode(shapeCode(Id)|0xcffffff),Id);
        FModel Model;
        Model.Build(Id);
        FBox B(ForceInit);
        bool Finite=Model.Triangles.Num()>=120 && Model.Triangles.Num()<=6500;
        double Low=2,High=-1;
        int32 Bad=0;
        for(const auto& V:Model.Nodes)
        {
            B+=V.P;
            Finite&=!V.P.ContainsNaN() && !V.Normal.ContainsNaN() && V.Tangent.IsUnit() && V.Normal.IsUnit() &&
                FMath::Abs(V.Tangent.Dot(V.Normal))<.00001 && V.Value<=1.f && V.Value>=.15f;
            High=FMath::Max(High,double(V.Value));
            Low=FMath::Min(Low,double(V.Value));
        }
        for(const auto& T:Model.Triangles)
        {
            const auto& A=Model.Nodes[T.X]; const auto& C=Model.Nodes[T.Y]; const auto& D=Model.Nodes[T.Z];
            const FVector N=(D.P-A.P).Cross(C.P-A.P);
            if(N.SizeSquared()<1.e-16 || FMath::Abs(N.Dot(A.Normal+C.Normal+D.Normal))<2.e-8) ++Bad;
        }
        const double Middle=Front(Id,0.,0.);
        const FString Name=Path(Id);
        TestTrue(Name+TEXT(" Finite vertex basis and paint range"),Finite && High-Low>.10);
        TestTrue(Name+TEXT(" Exact unit box"),B.GetCenter().IsNearlyZero(1.e-6) && B.GetSize().Equals(FVector::OneVector,1.e-6));
        TestTrue(Name+TEXT(" Projected front"),Middle>=-.50001 && Middle<=.50001 && Front(Id,.6,0.)==-1.);
        TestEqual(Name+TEXT(" Near-degenerate triangles"),Bad,0);
    }
    return true;
}
#endif
