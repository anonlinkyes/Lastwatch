#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../BrassMotion.h"
#include "../../WatchCollision.h"
#include "Misc/AutomationTest.h"

namespace CaseShopChecks
{
    namespace M=Watch::Market;
    namespace B=Watch::CaseMotion;
    using Surface=Watch::Collision::Material;

    // Input coordinates are centimetres in the builder's local frame.
    static B::Case launch(int lot,FVector point,FVector velocity=FVector::ZeroVector,
                          double pitch=0.,double yaw=0.,float spin=0.f)
    {
        const auto& f=M::frame(lot);
        const auto p=f.world(float(.01*point.X),float(.01*point.Y));
        B::Case shell;
        shell.port=FVector(100.*p.x,100.*p.y,point.Z*f.scale);
        shell.speed=FVector(f.c*velocity.X-f.s*velocity.Y,
                            f.s*velocity.X+f.c*velocity.Y,velocity.Z)*f.scale;
        shell.start=FRotator(pitch,M::place(lot).Yaw+yaw,0.).Quaternion();
        shell.spin=spin;
        return shell;
    }

    static bool rests(const Watch::Match& world,int lot,FVector point,double level,Surface material)
    {
        auto shell=launch(lot,point);
        Surface first{};
        B::Impact hit;
        for(int i=0;i<180 && !shell.motion.pose.settled;++i)
        {
            shell.advance(world,i/60.,hit);
            if(hit.gain>0 && first==Surface::None) first=hit.material;
        }
        const auto& p=shell.motion.pose;
        const double height=level*M::frame(lot).scale+shell.radius*1.075;
        return first==material && p.settled && FMath::Abs(p.location.Z-height)<.09 &&
               FMath::Abs(p.rotation.GetAxisX().Z)<.001;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCaseShops,"Lastwatch.Gameplay.Physics.CaseShops",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCaseShops::RunTest(const FString&)
{
    using namespace CaseShopChecks;
    Watch::Match world;
    world.setValley(1048);
    if(!TestTrue(TEXT("Seed includes the west market"),world.map.market())) return false;
    for(int i=0;i<M::Count;++i)
    {
        if(!rests(world,i,FVector(0,90,146),33.3,Surface::Wood) ||
           !rests(world,i,FVector(0,0,146),35.05,Surface::Cloth) ||
           !rests(world,i,FVector(231,-97,68),23.3,Surface::Stone) ||
           !rests(world,i,FVector(293,-97,68),11.8,Surface::Wood))
        {
            AddError(FString::Printf(TEXT("Lot %d failed its deck, rug or one of two separate treads"),i));
            return false;
        }
    }
    constexpr int lot=M::Chapel;
    const auto& f=M::frame(lot);
    const auto desk=f.world(-1.58f,.7f);
    const auto broad=Watch::Collision::sweep(world,desk.x,desk.y,2.f*f.scale,0,0,-1.8f*f.scale);
    const auto bypass=Watch::Collision::sweep(world,desk.x,desk.y,2.f*f.scale,0,0,-1.8f*f.scale,0,0,false);
    TestTrue(TEXT("Default gameplay trace retains the 1.31 m shared cover height"),
             broad.material==Surface::Wood && FMath::Abs(2.-1.8*broad.fraction-1.31)<.001 && !bypass.hit());
    TestTrue(TEXT("Brass instead rests on the drawn service counter"),
             rests(world,lot,FVector(-158,70,156),114.2,Surface::Wood));
    TestTrue(TEXT("A case lands on the side bench below the general cover proxy"),
             rests(world,lot,FVector(0,200,151),82.7,Surface::Wood));

    B::Impact hit;
    auto top=launch(lot,FVector(0,0,240),FVector(0,0,340));
    top.advance(world,.06,hit);
    TestTrue(TEXT("The overhead boards deflect an upward ejection"),
             hit.material==Surface::Wood && FMath::Abs(hit.location.Z-252.*f.scale)<.1 &&
             top.motion.velocity.Z<0.);
    auto wall=launch(lot,FVector(169,-24,207),FVector(673,83,58),14.,30.,19.f);
    const auto initialSpin=wall.start.RotateVector(FVector(0.,19.,.43*19.));
    wall.advance(world,.041,hit);
    TestTrue(TEXT("A glancing wall strike changes spin and stays inside the room"),
             hit.material==Surface::Wood && FVector::Dist(wall.motion.omega,initialSpin)>1. &&
             f.local(float(.01*wall.motion.pose.location.X),float(.01*wall.motion.pose.location.Y)).x<M::InnerX);

    auto falling=launch(lot,FVector(0,0,155),FVector(110,0,0));
    falling.advance(world,5./240.,hit);
    const auto midway=falling.motion.display(5./240.);
    TestTrue(TEXT("At 240 Hz a free shell renders between fixed steps"),
             FVector::Dist(midway.location,falling.motion.pose.location)>.1 &&
             midway.location.Equals(.5*(falling.motion.previous.location+falling.motion.pose.location),.0001));
    auto stairs=launch(lot,FVector(171,-97.4,40),FVector(270,0,0));
    B::Sample reference,inFlight;
    double referenceTime=0.;
    for(int rate:{30,60,144,240})
    {
        auto shell=stairs;
        double first=-1.;
        for(int frame=0;frame<=rate*3;++frame)
        {
            const double time=double(frame)/rate;
            shell.advance(world,time,hit);
            if(hit.gain>0 && first<0) first=hit.time;
            if(frame==rate/2)
            {
                if(rate==30) inFlight=shell.motion.pose;
                else TestTrue(TEXT("Stair contacts agree at a common time before settling"),
                              inFlight.location.Equals(shell.motion.pose.location,.001) &&
                              inFlight.rotation.Equals(shell.motion.pose.rotation,1.e-5));
            }
            const auto shown=shell.motion.display(time);
            if(shown.location.ContainsNaN() || !shown.rotation.IsNormalized())
            {
                AddError(TEXT("Invalid interpolated casing pose"));
                return false;
            }
        }
        const auto& finalPose=shell.motion.pose;
        TestTrue(TEXT("A rolling shell crosses the stone and timber steps and reaches the approach"),
                 finalPose.settled && finalPose.bounces>=3 && finalPose.location.Z<8. && first>0.);
        if(rate==30) { reference=finalPose; referenceTime=first; }
        else TestTrue(TEXT("High refresh presentation cannot change the contact sequence"),
                      FMath::Abs(referenceTime-first)<.00001 && reference.bounces==finalPose.bounces &&
                      reference.location.Equals(finalPose.location,.001) &&
                      reference.rotation.Equals(finalPose.rotation,1.e-5));
    }
    return true;
}
#endif
