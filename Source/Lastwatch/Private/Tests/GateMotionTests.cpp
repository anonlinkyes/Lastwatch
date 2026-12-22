#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../GateMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGateResponse,"Lastwatch.Gameplay.GateMotion.Response",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGateResponse::RunTest(const FString&)
{
    namespace G=Watch::GateMotion;
    G::State Impact;
    FTransform Bones[G::Count];
    const FVector Foot(1000,0,0);
    auto Quiet=[&](){
        return !Impact.recoil() && !Impact.debris() && !G::pose(Bones,1,Impact) &&
               Impact.standing(1).Equals(FTransform(Foot));
    };
    Impact.advance(0,.01f,true);
    TestTrue(TEXT("Arriving at a breach is silent"),Quiet());
    Impact.advance(120,.01f,true);
    TestTrue(TEXT("Building a gate cannot shake it"),Quiet());
    Impact.advance(96,.01f,true);
    Impact.advance(96,.044f,true);
    const FVector Top=Impact.standing(1).TransformPosition(FVector(0,0,80));
    TestTrue(TEXT("Loss flexes the rail toward the village without dislodging the sleeper"),
        Impact.recoil() && !Impact.debris() && Top.X<999.5 && Top.X>997.5 &&
        FVector::Dist(Impact.standing(1).GetTranslation(),Foot)<.3);
    Impact.advance(96,G::RecoilTime,true);
    TestTrue(TEXT("Repeated snapshots settle without replay"),Quiet());
    Impact.advance(60,.02f,true);
    TestTrue(TEXT("First threshold sheds only the ironwork"),
        G::pose(Bones,1,Impact) && Impact.recoil() && Impact.visible(G::CrownL) &&
        Impact.visible(G::CrownR) && !Impact.visible(G::CopingL) && !Impact.visible(G::OuterR));
    Impact.advance(60,.14f,true);
    G::pose(Bones,1,Impact);
    const FTransform Before=Bones[G::CrownL];
    Impact.advance(0,0,true);
    TestTrue(TEXT("Second blow cannot restart falling spikes"),
        G::pose(Bones,1,Impact) && Bones[G::CrownL].Equals(Before,.0001) &&
        Impact.visible(G::CopingL) && !Impact.recoil() && Impact.standing(1).Equals(FTransform(Foot)));
    Impact.advance(0,G::Duration-.07f,true);
    TestTrue(TEXT("Two collapses can finish independently"),!Impact.visible(G::CrownR) && Impact.visible(G::InnerL));
    Impact.advance(0,.08f,true);
    TestTrue(TEXT("No residual pose after both settle"),Quiet());
    Impact.advance(54,.02f,true);
    Impact.advance(0,.02f,true);
    TestTrue(TEXT("Losing a timber gate never conjures armour"),
        Impact.visible(G::MiddleR) && !Impact.visible(G::CrownL));
    Impact.advance(25,.02f,false);
    Impact.advance(0,.02f,true);
    TestTrue(TEXT("Dawn and the first night snapshot cancel stale damage"),Quiet());
    Impact.advance(120,.02f,true);
    Impact.advance(0,.02f,true);
    Impact.advance(60,.02f,true);
    TestTrue(TEXT("Reconstruction clears the rubble immediately"),Quiet());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGateFall,"Lastwatch.Gameplay.GateMotion.Fall",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchGateFall::RunTest(const FString&)
{
    namespace G=Watch::GateMotion;
    bool Art=true,Ground=true,Passage=true,Swings=true,Settled=true;
    int Most=0;
    double Highest=0.,Narrowest=1.e5,StepSize=0.;
    for(int Lane=0;Lane<3;++Lane)
    {
        const FVector Root(1000,600*(Lane-1),0);
        Watch::Brush Parts[G::Count];
        G::make(Parts,Lane);
        TArray<FVector> Samples[G::Count];
        int Pieces=0,Spikes=0,Planks=0,Posts=0;
        for(int I=0;I<G::Count;++I)
        {
            for(const auto& P:Parts[I].pieces)
            {
                ++Pieces;
                // The open gate owns the static stone and empty sockets.
                Art &= !P.glow && P.z>.132f && P.sx>0 && P.sy>0 && P.sz>0 && P.sy<2.12f;
                if(I>=G::CrownL && P.kind==1) ++Spikes;
                if(I<G::OuterL && FMath::IsNearlyEqual(P.x,-.135f)) ++Planks;
                if(I>=G::OuterL && I<G::BraceL && FMath::IsNearlyEqual(P.sx,.262f)) ++Posts;
                const auto Q=FRotator(P.pitch,P.yaw,P.roll).Quaternion();
                const auto At=FVector(P.x,P.y,P.z)*100.;
                const auto Radius=FVector(P.sx,P.sy,P.sz)*50.;
                auto Point=[&](const FVector& U){ Samples[I].Add(At+Q.RotateVector(U*Radius)); };
                if(P.kind==0)
                    for(int K=0;K<8;++K) Point(FVector(K&1?1:-1,K&2?1:-1,K&4?1:-1));
                else
                {
                    for(int K=0;K<12;++K)
                    {
                        const double A=K*(UE_DOUBLE_PI/6.);
                        Point(FVector(FMath::Cos(A),FMath::Sin(A),-1));
                        if(P.kind==3) Point(FVector(FMath::Cos(A),FMath::Sin(A),1));
                    }
                    if(P.kind==1) Point(FVector(0,0,1));
                }
            }
            Art &= !Samples[I].IsEmpty();
        }
        Most=FMath::Max(Most,Pieces);
        Art &= Spikes==6 && Planks>=6 && Posts==4 && Pieces<=165;
        G::State Event;
        Event.advance(120,0,true);
        Event.advance(0,0,true);
        FTransform Frames[G::Count],Last[G::Count];
        for(int Tick=0;Tick<=246;++Tick)
        {
            if(Tick) Event.advance(0,1.f/120.f,true);
            if(!G::pose(Frames,Lane,Event)) break;
            for(int I=0;I<G::Count;++I)
            {
                const auto& Pose=Frames[I];
                if(!Event.visible(I) || !Pose.IsValid())
                {
                    AddError(TEXT("A direct breach should release both parts of the gate"));
                    return false;
                }
                double MinZ=1.e5;
                for(const auto& Source:Samples[I])
                {
                    const FVector V=Pose.TransformPosition(Source)-Root;
                    MinZ=FMath::Min(MinZ,V.Z);
                    Highest=FMath::Max(Highest,V.Z);
                    Narrowest=FMath::Min(Narrowest,FMath::Abs(V.Y));
                    Passage &= FMath::Abs(V.X)<195. && FMath::Abs(V.Y)<283. && FMath::Abs(V.Y)>9.;
                    if(Tick>=67) Passage &= V.Z<52.;
                    if(Tick==244) Settled &= V.Z<0.;
                    if(Tick)
                        StepSize=FMath::Max(StepSize,FVector::Dist(Pose.TransformPosition(Source),
                                                               Last[I].TransformPosition(Source)));
                }
                if(Tick<140) Ground &= MinZ>-.5;
                if(Tick==120)
                {
                    Ground &= MinZ<14.8;
                    Swings &= Pose.GetRotation().AngularDistance(FQuat::Identity)>.85;
                }
                Last[I]=Pose;
            }
        }
        Settled &= !Event.debris() && Event.age>=G::Duration;
    }
    AddInfo(FString::Printf(TEXT("Peak %d parts, crest %.1f cm, half-gap %.1f cm, largest step %.1f cm at 120 Hz"),
        Most,Highest,Narrowest,StepSize));
    TestTrue(TEXT("Each gate breaks along authentic planks, posts and six salvaged tips without moving its base"),Art);
    TestTrue(TEXT("Fragments keep an open cut and settle below the shooting lanes"),Passage && Highest<108.);
    TestTrue(TEXT("Each assembly rotates, keeps contact and comes to rest against road or paving"),Ground && Swings);
    TestTrue(TEXT("No discontinuous jumps and no cut on the last frame"),StepSize<15. && Settled);
    return true;
}
#endif
