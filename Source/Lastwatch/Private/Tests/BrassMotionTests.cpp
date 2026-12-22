#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../BrassMotion.h"
#include "../../WatchCollision.h"
#include "FoleyScenarios.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBrassTiming,"Lastwatch.Gameplay.Physics.CaseTiming",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchBrassTiming::RunTest(const FString&)
{
    namespace B=Watch::CaseMotion;
    B::Rack Rack;
    for(int Id=0;Id<16;++Id)
    {
        TestEqual(TEXT("Nothing falls out before firing"),Rack.opened(Id,.3f),0);
        const bool Retained=Id>=5 && Id<=8;
        const int Count=Rack.fired(Id,2);
        TestEqual(TEXT("Only a conventional firearm ejects on firing"),Count,(Id>=12 || Retained)?0:2);
        Rack.opened(Id,0.f);
        TestEqual(TEXT("Partial reload"),Rack.opened(Id,.185f),0);
        Rack.opened(0,0.f);
        TestEqual(TEXT("Equipment change preserves the chamber"),Rack.opened(Id,.23f),Retained?2:0);
        TestEqual(TEXT("Frame crossing is one-shot"),Rack.opened(Id,.31f),0);
        Rack.opened(Id,-1.f);
        TestEqual(TEXT("Canceled reload does not spend the same case twice"),Rack.opened(Id,.28f),0);
    }
    Rack.fired(5,2000);
    TestEqual(TEXT("Never eject more than visible capacity"),Rack.opened(5,.5f),6);
    TestTrue(TEXT("Out-of-range IDs produce no effects"),Rack.fired(42,1)==0 && Rack.opened(-1,.4f)==0);

    B::Rack Pair;
    Pair.fired(5,3);
    Pair.fired(8,2);
    Pair.reconcile(5,6);
    Pair.reconcile(8,3);
    TestEqual(TEXT("Free refill clears spent cases from the carried gun"),Pair.opened(5,.3f),0);
    TestEqual(TEXT("The stowed gun was also topped up"),Pair.opened(8,.3f),0);
    Pair.opened(5,0);
    Pair.fired(5,3);
    Pair.reconcile(5,5);
    TestEqual(TEXT("A partial refill leaves exactly one used chamber"),Pair.opened(5,.3f),1);
    Pair.opened(5,0);
    Pair.reconcile(5,5);
    TestEqual(TEXT("Interrupting the exchange cannot recreate the old shell"),Pair.opened(5,.3f),0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchBrassPhysics,"Lastwatch.Gameplay.Physics.CaseFlight",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchBrassPhysics::RunTest(const FString&)
{
    namespace B=Watch::CaseMotion;
    int32 Paths=0;
    for(int Id=0;Id<12;++Id)
    for(int Tilt:{-80,-25,0,23,80})
    for(double V:{-500.,0.,420.})
    {
        const FTransform Launch(FRotator(double(Tilt),-76.,10.),FVector(35,29,V==0.?124.:208.));
        const auto Part=B::Case::launch(Id,0,19,0,Launch,FVector(200,120,V));
        const double T=Part.touchdown();
        const auto A=Part.pose(0.);
        const auto Hit=Part.pose(T);
        const auto Before=Part.pose(T-.00001);
        const auto Done=Part.pose(3.6);
        if(!TestTrue(TEXT("Source, drop and continuity"),A.location.Equals(Launch.GetLocation(),1.e-5) &&
            T>0 && T<2.2 && Hit.bounces==1 && Before.bounces==0 &&
            FVector::Dist(Before.location,Hit.location)<.05)) return false;
        if(!TestTrue(TEXT("Sleeps on its side"),Done.settled && Done.bounces==3 &&
            FMath::Abs(Done.rotation.GetAxisX().Z)<.0001 && Done.location.Equals(Part.pose(4.).location,1.e-6))) return false;
        for(int Rate:{30,60,144})
        {
            int Previous=0,Landings=0;
            double Pulse=0;
            for(int Frame=0;Frame<=Rate*3;++Frame)
            {
                const auto Step=Part.pose(double(Frame)/Rate);
                if(Step.bounces>0 && !Previous) { ++Landings; Pulse=double(Frame)/Rate; }
                const double Vertical=FMath::Abs(Step.rotation.GetAxisX().Z);
                const double Lowest=Step.location.Z-Part.length*.5*Vertical-
                    Part.radius*FMath::Sqrt(FMath::Max(0.,1.-Vertical*Vertical));
                if(Step.location.ContainsNaN() || !Step.rotation.IsNormalized() ||
                    Lowest<B::Floor-.001 || Step.bounces<Previous)
                {
                    AddError(FString::Printf(TEXT("Invalid trajectory for %d at %d Hz frame %d"),Id,Rate,Frame));
                    return false;
                }
                Previous=Step.bounces;
            }
            if(!TestTrue(TEXT("First contact sound fits a single frame"),Landings==1 && Pulse>=T && Pulse-T<=1./Rate+.0001)) return false;
            ++Paths;
        }
    }
    AddInfo(FString::Printf(TEXT("%d independent trajectories at 30, 60 and 144 Hz."),Paths));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCaseContacts,"Lastwatch.Gameplay.Physics.CaseContacts",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCaseContacts::RunTest(const FString&)
{
    namespace B=Watch::CaseMotion;
    using Surface=Watch::Collision::Material;
    Watch::Match World;
    World.setValley(1048);
    World.gates[1]=60;
    B::Impact Strike;
    auto Start=[](FVector Port,FVector Speed=FVector::ZeroVector)
    {
        B::Case C;
        C.port=Port;
        C.speed=Speed;
        return C;
    };

    auto Socket=Start(FVector(1002,0,53));
    Socket.clearRelease(World,FVector(940,0,53));
    TestTrue(TEXT("A port inside a plank releases on the shooter's side"),
        Socket.port.X>979. && Socket.port.X<982.1);

    auto Board=Start(FVector(940,0,53),FVector(720,180,0));
    Board.advance(World,.08,Strike);
    TestTrue(TEXT("Front rim sweeps into a board and keeps some sideways velocity"),
        Strike.material==Surface::Wood && FMath::Abs(Strike.location.X-984.6)<.04 &&
        Strike.time>.057 && Strike.time<.06 && Strike.scrape>.5f &&
        Board.motion.velocity.X<0 && Board.motion.velocity.Y>75 && Board.motion.velocity.Y<180);
    const double FirstTime=Strike.time;
    Board.advance(World,.08,Strike);
    TestTrue(TEXT("No repeat event on the same simulation tick"),Strike.gain==0);

    World.gates[1]=120;
    auto Cap=Start(FVector(940,0,78),FVector(720,180,0));
    Cap.advance(World,.08,Strike);
    TestTrue(TEXT("The proud metal lip hits earlier and rebounds more than timber"),
        Strike.material==Surface::Metal && Strike.time<FirstTime && FMath::Abs(Strike.location.X-977.8)<.04 &&
        Cap.motion.velocity.X<Board.motion.velocity.X);

    auto Perched=Start(FVector(988,0,140));
    const auto OnGate=Perched.advance(World,1.6,Strike);
    TestTrue(TEXT("A casing lies on its side atop the raised gate"),
        OnGate.settled && FMath::Abs(OnGate.location.Z-80.59)<.1 && Strike.gain==0.f);
    World.gates[1]=0;
    const auto Fallen=Perched.advance(World,3.6,Strike);
    TestTrue(TEXT("A destroyed gate drops its resting cases to the stone sill"),
        Fallen.settled && FMath::Abs(Fallen.location.Z-9.19)<.1);

    auto Well=Start(FVector(100.*Watch::Wild::Well.x,100.*Watch::Wild::Well.y,150));
    const auto Top=Well.advance(World,2.,Strike);
    TestTrue(TEXT("The round stone well holds a dropped case clear of the paving"),
        Top.settled && FMath::Abs(Top.location.Z-84.3)<.1);
    auto Edge=Start(FVector(100.*Watch::Wild::Well.x+55.,100.*Watch::Wild::Well.y,88.),FVector(155,0,0));
    const auto Over=Edge.advance(World,2.,Strike);
    TestTrue(TEXT("A case with momentum can clear the lip of the well and fall again"),
        Over.settled && Over.location.Z<B::Floor+1. && Over.location.X>Edge.port.X+23.);

    const auto Ore=World.map.works[Watch::Reclaim::Vein];
    auto Mine=Start(FVector(100.*Ore.x,100.*Ore.y,165));
    const auto Before=Mine.advance(World,1.8,Strike);
    World.stores.stage[Watch::Reclaim::Vein]=2;
    const auto After=Mine.advance(World,3.6,Strike);
    TestTrue(TEXT("Harvesting ore wakes the case and exposes the lower plinth"),
        Before.settled && Before.location.Z>108. && After.settled && FMath::Abs(After.location.Z-33.4)<.1);

    double Travel[3]={};
    for (int32 Climate=0;Climate<3;++Climate)
    {
        World.setValley(1048+Climate);
        for (int32 Hz:{30,60,144})
        {
            auto C=Start(FVector(600,0,100),FVector(0,76,0));
            int32 Notes=0;
            double Last=-1.;
            const auto Material=Climate==0 ? Surface::Ground : Climate==1 ? Surface::Ice : Surface::Sand;
            for(int32 I=0;I<=3*Hz;++I)
            {
                const auto& P=C.advance(World,double(I)/Hz,Strike);
                if (P.location.ContainsNaN() || !P.rotation.IsNormalized() || P.location.Z<B::Floor+C.radius-.001 ||
                    (Strike.gain>0 && (Strike.material!=Material || Strike.time<Last+.041 || Strike.time>double(I)/Hz+.00001)))
                {
                    AddError(FString::Printf(TEXT("Climate %d frame %d at %d Hz. Invalid contact or trajectory."),Climate,I,Hz));
                    return false;
                }
                if(Strike.gain>0) { ++Notes; Last=Strike.time; }
            }
            TestTrue(TEXT("Each ejection rests without a chatter loop"),C.motion.pose.settled && Notes>0 && Notes<=4);
            if(Hz==30) Travel[Climate]=C.motion.pose.location.Y;
            else TestTrue(TEXT("Render cadence does not alter roll distance"),FMath::Abs(Travel[Climate]-C.motion.pose.location.Y)<.001);
        }
    }
    TestTrue(TEXT("Ice carries a case farther than soil, sand absorbs the most"),
        Travel[1]>Travel[0] && Travel[0]>Travel[2]);

    // Actual weapon-specific rim sizes and spins. Use an open stretch of
    // road so the only source of the first impact can be the floor.
    World.setValley(1048);
    for(int32 Id=0;Id<12;++Id)
    for(int32 Tilt:{-72,0,64})
    {
        const FTransform Port(FRotator(double(Tilt),17.,-9.),FVector(4700,0,139));
        auto Case=B::Case::launch(Id,0,713,1,Port,FVector(240,-73,0));
        double First=-1.;
        for(int32 I=0;I<=3*B::Motion::Hz;++I)
        {
            const auto& P=Case.advance(World,double(I)/B::Motion::Hz,Strike);
            if(Strike.gain>0 && First<0) First=Strike.time;
            const double Base=P.location.Z-.5*Case.length*FMath::Abs(P.rotation.GetAxisX().Z);
            if(P.location.ContainsNaN() || !P.rotation.IsNormalized() || Base<B::Floor+Case.radius-.001)
            {
                AddError(FString::Printf(TEXT("Spinning case %d at tilt %d intersects the road"),Id,Tilt));
                return false;
            }
        }
        TestTrue(TEXT("First impact tracks free fall within one rim length, then comes to rest"),
            First>0 && FMath::Abs(First-Case.touchdown())<.013 && Case.motion.pose.settled);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCaseFoley,"Lastwatch.Gameplay.Physics.CaseFoley",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCaseFoley::RunTest(const FString&)
{
    namespace F=Watch::Foley;
    using Surface=Watch::Collision::Material;
    using F::Tests::Levels;
    using F::Tests::Samples;
    Watch::Match World;
    World.join(0);
    const F::Listener Eye{0,0,0};
    auto Render=[&](Surface On,float Scrape)
    {
        F::Director Stage;
        Stage.live(0,Eye,World,0,false);
        Stage.caseLand(0,Eye,0,1,-.4f,1,0,On,Scrape);
        const auto All=Stage.live(.02f,Eye,World,0,false);
        F::Frame Only;
        for(int32 I=0;I<All.count;++I)
        {
            const auto& E=All.calls[I];
            if(E.contact==On && E.pan>.5f && E.scrape==Scrape) Only.calls[Only.count++]=E;
        }
        TestEqual(TEXT("The mixer receives one positioned contact with the measured slide speed"),Only.count,1);
        F::Engine Mixer;
        Mixer.feed(Only);
        Samples PCM(F::Rate);
        Mixer.render(PCM.data(),F::Rate/2);
        const Levels Early(PCM,0,F::Rate/8), Late(PCM,F::Rate/4);
        TestTrue(TEXT("Single bounded physical contact, no synthetic later bounce"),
            Early.peak>20 && Early.peak<32767 && Late.rms<Early.rms*.09);
        return PCM;
    };
    const auto Steel=Render(Surface::Metal,0);
    const auto Scraped=Render(Surface::Metal,.84f);
    const auto Timber=Render(Surface::Wood,0);
    const auto Rock=Render(Surface::Stone,0);
    const auto Soft=Render(Surface::Cloth,0);
    TestTrue(TEXT("Glancing scrape, raised lip, timber, and stone render distinct signals"),
        Steel!=Scraped && Steel!=Timber && Timber!=Rock && Steel!=Rock);
    TestTrue(TEXT("Canvas damps the ring"),Levels(Soft).rms<Levels(Steel).rms);
    return true;
}
#endif
