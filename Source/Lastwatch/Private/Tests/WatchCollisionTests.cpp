#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchCollision.h"
#include "Misc/AutomationTest.h"
#include <limits>

namespace
{
constexpr auto ContactContext=EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
                              EAutomationTestFlags::ProductFilter;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSolidEdges,"Lastwatch.Gameplay.Physics.WorkingCover",ContactContext)
bool FWatchSolidEdges::RunTest(const FString&)
{
    using namespace Watch;
    using Mat=Collision::Material;
    Watch::Match M;
    M.begin(1048,false);
    const auto Cross=[&](float height,float radius=0.f)
    {
        return Collision::sweep(M,8,0,height,60,0,0,radius);
    };
    TestFalse(TEXT("No planks before building"),Cross(.54f).hit());
    M.gates[1]=60;
    const auto Beam=Cross(.54f);
    TestTrue(TEXT("High speed track catches near side of the plank"),Beam.material==Mat::Wood &&
        FMath::IsNearlyEqual(8+Beam.fraction*60,9.846f,.0001f) && Beam.nx==-1.f);
    TestTrue(TEXT("Reverse fire sees a different entry"),Collision::sweep(M,13,.17f,.54f,-12,0,0).nx==1);
    TestFalse(TEXT("No invisible wall above plain gate"),Cross(.82f).hit());
    TestTrue(TEXT("A large casing can graze the top"),Cross(.82f,.03f).hit());
    TestTrue(TEXT("Clear space between gates"),!Collision::sweep(M,9,2.65f,.67f,4,0,0).hit());
    TestTrue(TEXT("Wooden top rail"),Cross(.76f).material==Mat::Wood);
    M.gates[1]=120;
    TestTrue(TEXT("Reinforced rail has an iron cap"),Cross(.76f).material==Mat::Metal);
    const auto Out=Collision::sweep(M,9.778f,0,.76f,-3.f,0,0);
    TestFalse(TEXT("Rebound moving away can leave"),Out.hit());
    const auto AcrossTown=Collision::sweep(M,9.778f,0,.76f,-12.f,0,0);
    TestTrue(TEXT("A longer rebound passes the boards and hits the beacon"),
        AcrossTown.material==Mat::Metal && FMath::IsNearlyEqual(9.778f-12.f*AcrossTown.fraction,.625f,.0003f));
    const auto Miss=Collision::sweep(M,9.112f,.65f,.47f,.71f,0,0);
    TestFalse(TEXT("Obstruction beyond the endpoint cannot steal the shot"),Miss.hit());
    TestFalse(TEXT("No zero-length hit"),Collision::sweep(M,9.846f,0,.59f,0,0,0).hit());
    TestFalse(TEXT("Invalid motion rejected"),Collision::sweep(M,0,0,1,std::numeric_limits<float>::quiet_NaN(),0,-4).hit());
    const auto Water=Wild::Well;
    const auto Stone=Collision::sweep(M,Water.x-1.7f,Water.y+.32f,.46f,5,0,0);
    TestTrue(TEXT("Stone well produces an oblique unit normal"),Stone.material==Mat::Stone && Stone.ny>.2f &&
        Stone.nx<-.84f && FMath::IsNearlyEqual(Stone.nx*Stone.nx+Stone.ny*Stone.ny,1.f,.0001f));
    const auto Below=Collision::sweep(M,Water.x,Water.y,2,0,0,-4,.012f);
    TestTrue(TEXT("Well cap before earth"),Below.material==Mat::Stone && Below.nz==1 &&
        FMath::IsNearlyEqual(Below.fraction,(2.f-.849f)*.25f,.0001f));
    const auto A=M.map.camp;
    TestTrue(TEXT("Canvas catches the cast above the desk"),
        Collision::sweep(M,A.x,A.y,3.f,0,0,-3).material==Mat::Cloth);
    const auto T=M.map.works[Reclaim::Pine];
    auto Wood=[&](float z){return Collision::sweep(M,T.x-1,T.y,z,2,0,0).material==Mat::Wood;};
    TestTrue(TEXT("Tagged pine"),Wood(1.58f));
    M.stores.strike(Reclaim::Pine,M.wood);
    TestTrue(TEXT("First cut leaves trunk"),Wood(1.58f));
    M.stores.strike(Reclaim::Pine,M.wood);
    TestTrue(TEXT("Stump after felling"),!Wood(1.58f) && Wood(.28f));
    const Mat Ground[]={Mat::Ground,Mat::Ice,Mat::Sand,Mat::Sand};
    for(unsigned Index=0;Index<4;Index++)
    {
        M.begin(1048+Index,false);
        const auto Drop=Collision::sweep(M,7.f,0,2,0,0,-4,.01f,.024f);
        TestTrue(TEXT("Climate ground and caller's draw height"),Drop.material==Ground[Index] &&
            Drop.nz==1 && FMath::IsNearlyEqual(Drop.fraction,(2.f-.034f)/4,.0001f));
        TestFalse(TEXT("Slide along level road"),Collision::sweep(M,7,0,.01f,1.,0,0,.01f).hit());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHitsOcclusion,"Lastwatch.Gameplay.Physics.ContactRules",ContactContext)
bool FWatchHitsOcclusion::RunTest(const FString&)
{
    using namespace Watch;
    Watch::Match M;
    M.join(0);
    M.begin(1048,false);
    auto& P=M.players[0];
    auto& E=M.enemies[0];
    E.alive=true;
    E.kind=1;
    E.hp=400.f;
    const auto T=M.map.works[Reclaim::Pine];
    P.x=T.x-1.7f; P.y=T.y;
    E.x=T.x+1.7f; E.y=T.y;
    TestTrue(TEXT("Live tree stops a bullet at its surface"),M.fire(0,0,0) && P.impact==1 &&
        FMath::IsNearlyEqual(P.aimDistance,1.446f,.001f) && E.hp==400.f && !P.crit);
    P.cooldown=0;
    M.learn(0,1);
    TestTrue(TEXT("Caster cannot mark an enemy through a tree"),M.cast(0,0,0) && !P.castHit &&
        P.practice.marks[1]==0 && E.hp==400.f && FMath::IsNearlyEqual(P.castDistance,1.446f,.001f));
    P.castLock=P.cooldown=P.magic.cooldown=0.f;
    M.stores.stage[Reclaim::Pine]=2;
    TestTrue(TEXT("Felling the tree opens the line"),M.fire(0,0,0) && P.impact==2 && E.hp<400.f);
    const auto X=Wild::Well.x,Y=Wild::Well.y;
    P.x=X-.95f; P.y=Y;
    E.x=X+.95f; E.y=Y;
    P.weapon=12; P.other=0; P.cooldown=0;
    M.phase=Phase::Night; M.nightLeft=38.f;
    const float Before=E.hp;
    TestTrue(TEXT("A low swing cannot cut through stone"),M.fire(0,0,0));
    for(int Step=0;Step<10;++Step) M.tick(1.f/60.f);
    TestTrue(TEXT("Stone sheltered the enemy through the contact frame"),P.impact!=2 && E.hp==Before);
    return true;
}
#endif
