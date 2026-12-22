#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../RoadArt.h"
#include "../../LandscapeMesh.h"
#include "../../MailRun.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGorgePathTest, "Lastwatch.Gameplay.Road.Traversal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGorgePathTest::RunTest(const FString&)
{
    namespace Path = Watch::Road;
    TestTrue(TEXT("Level joins at the center of the road"),
        Path::center(Path::Start) == 0 && Path::center(45.f) == 0 && Path::center(Path::Finish) == 0);
    for (float Side : {-1.f,1.f})
    {
        float X = Path::JumpX-Side, Y = Path::center(Path::JumpX);
        Path::clamp(X,Y,0.f,0.f,Path::JumpX+Side);
        TestTrue(TEXT("The dropped tailgate blocks either direction"),(X-Path::JumpX)*Side >= .55f);
        X = Path::DuckX-Side;
        Y = Path::center(Path::DuckX);
        Path::clamp(X,Y,0,0,Path::DuckX+Side);
        TestTrue(TEXT("An upright observer needs the open gap"),(X-Path::DuckX)*Side >= .58f);
    }
    float Stuck = Path::DuckX, YawOffset = Path::center(Path::DuckX);
    Path::clamp(Stuck,YawOffset,0,0,Stuck);
    TestTrue(TEXT("Standing under the load releases to the nearest edge"),FMath::Abs(Stuck-Path::DuckX) > .58f);

    for (int32 Rate : {30,60,144}) for (int32 Bypass : {-1,0,1})
    {
        float X = Path::Start, AirTime = -1.f;
        const float Dt = 1.f/Rate;
        int32 Stalls = 0;
        bool bInside = true;
        for (int32 Step = 0; Step < 38*Rate && X > Path::Finish; ++Step)
        {
            if (X < Path::JumpX+1.64f && AirTime < 0) AirTime = 0;
            const float Height = AirTime < 0 || Bypass ? 0.f : FMath::Max(0.f,AirTime*(5.5f-8.75f*AirTime));
            const bool bDucking = !Bypass && FMath::Abs(X-Path::DuckX) < 1.86f;
            const float Before = X;
            X -= Dt*(bDucking ? 2.25f : 5.4f);
            float Y = Path::center(X)+Bypass*2.23f*Path::ramp(X,81.f,87.f)*(1-Path::ramp(X,117.f,126.f));
            Path::clamp(X,Y,Height,bDucking ? 1.f : 0.f,Before);
            if (Before == X) ++Stalls;
            if (AirTime >= 0) AirTime += Dt;
            bInside &= FMath::Abs(Y-Path::center(X)) <= Path::width(X)+.001f;
        }
        TestTrue(TEXT("Center skill route and both walking alternatives reach Mercy without stalling"),
            X == Path::Finish && !Stalls && bInside);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGorgeArtTest, "Lastwatch.Gameplay.Road.Composition",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGorgeArtTest::RunTest(const FString&)
{
    namespace Path = Watch::Road;
    Valley::FCanvasMesh Ground, Trees;
    Path::ApplyTerrain(Ground,Trees);
    TestTrue(TEXT("Terrain and forest provide separate bounded triangle sets"),
        Ground.Indices.Num() > 10000 && Trees.Indices.Num() > 30000 &&
        (Ground.Indices.Num()+Trees.Indices.Num()) < 750000 &&
        Ground.Positions.Num() == Ground.Normals.Num() && Trees.Positions.Num() == Trees.Colors.Num());
    bool Surface[153]{};
    bool HighCable=false,ClearBelow=true;
    for (const FVector& Point : Ground.Positions)
    {
        const float X = float(Point.X*.01);
        if (X>102 && X<107 && FMath::Abs(Point.Y-100.*Path::center(X))<131.)
        {
            HighCable |= Point.Z>570.;
            ClearBelow &= Point.Z<12. || Point.Z>316.;
        }
        const int32 Index = FMath::RoundToInt((X-Path::Finish)/.75f);
        if (Index >= 0 && Index < 153 && FMath::Abs(X-Path::Finish-Index*.75f) < .001f &&
            FMath::Abs(Point.Y-100.*Path::center(X)) < .01 && FMath::Abs(Point.Z) < 5.)
            Surface[Index] = true;
    }
    bool bCovered = true;
    for (bool bPresent : Surface) bCovered &= bPresent;
    TestTrue(TEXT("A level walk surface backs the complete central route through the toll ruins"),bCovered);
    TestTrue(TEXT("The broken footbridge frames the trail above a standing or jumping player"),HighCable && ClearBelow);
    AddInfo(FString::Printf(TEXT("Road terrain %d triangles and trees %d triangles"),
        Ground.Swatches.Num(),Trees.Swatches.Num()));
    Watch::Brush Art[Path::Count];
    Path::Build(Art);
    FTransform Pose[Path::Count], Later[Path::Count];
    Path::Sample(0,Pose);
    Path::Sample(1.39f,Later);
    for (int32 Group = 0; Group < Path::Count; ++Group)
    {
        TestTrue(TEXT("Each discovery and fire has geometry and a valid pose"),
            !Art[Group].pieces.empty() && Pose[Group].IsValid() && Later[Group].IsValid());
        if (Group >= Path::Spark)
            TestTrue(TEXT("Light and fire groups animate without rebuilding the terrain"),
                !Pose[Group].Equals(Later[Group]));
    }
    const FVector Bag = Pose[Path::Satchel].GetTranslation()*.01;
    TestTrue(TEXT("The satchel is within reach from the guiding centerline"),
        FMath::Abs(Bag.X-Path::SatchelX) < .01 && FMath::Abs(Bag.Y-Path::center(Path::SatchelX)) < 2.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGorgeLandmarkTest, "Lastwatch.Gameplay.Road.Landmarks",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGorgeLandmarkTest::RunTest(const FString&)
{
    namespace Path=Watch::Road;
    Watch::Brush Groups[Path::Count];
    for (unsigned Seed=1048;Seed<=1051;++Seed)
    {
        Path::Build(Groups,Seed);
        int32 Instances=0;
        bool Clean=true, Jump=true, Threshold=true;
        int32 Signal=0;
        for (const auto& Group : Groups)
        {
            Instances+=int32(Group.pieces.size());
            for (const auto& P : Group.pieces)
                Clean &= P.kind>=0 && P.kind<=3 && P.sx>0 && P.sy>0 && P.sz>0 &&
                    FMath::IsFinite(P.x+P.y+P.z+P.yaw+P.pitch+P.roll+P.sx+P.sy+P.sz);
        }
        for (const auto& P : Groups[Path::Trail].pieces)
        {
            const FRotator R(P.pitch,P.yaw,P.roll);
            const double Top=P.z+.5*(P.sx*FMath::Abs(R.RotateVector(FVector::ForwardVector).Z)+
                P.sy*FMath::Abs(R.RotateVector(FVector::RightVector).Z)+P.sz*FMath::Abs(R.RotateVector(FVector::UpVector).Z));
            if (FMath::Abs(P.x-Path::JumpX)<.56f && FMath::Abs(P.y-Path::center(Path::JumpX))<Path::CartHalfWidth)
                Jump &= Top<=Path::CartHeight+.008;
            if (FMath::Abs(P.x-Path::SparkX)<1.2f && FMath::Abs(P.y-Path::center(Path::SparkX))<2.6f)
                Threshold &= Top<.09;
            if (P.glow && P.x>104.f && P.x<105.f && P.z>3.8f && P.z<4.4f &&
                FMath::Abs(P.y-Path::center(P.x))<3.7f) ++Signal;
        }
        TestTrue(TEXT("Finite authored shapes within the road instance budget"),Clean && Instances<1500);
        TestTrue(TEXT("Hinges and splinters fit the same jump clearance"),Jump);
        TestTrue(TEXT("The central path is clear when the light is collected"),Threshold);
        TestTrue(TEXT("A single high lantern marks the broken crossing"),Signal==1);
    }
    bool Suspended=true;
    for (int32 I=0;I<=180;++I)
    {
        FTransform Pose[Path::Count];
        Path::Sample(I/15.f,Pose);
        const auto& Bell=Pose[Path::Spark];
        const FVector Center=Bell.GetTranslation()*.01;
        Suspended &= Bell.IsValid() && FMath::Abs(Center.X-Path::SparkX)<.01 &&
            FMath::Abs(Center.Y-Path::center(Path::SparkX))<.01 && Center.Z>1.1 && Center.Z<1.4 &&
            Bell.GetRotation().RotateVector(FVector::ForwardVector).X>.93;
    }
    TestTrue(TEXT("The bell faces the approach throughout its swing"),Suspended);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGorgeShoulders, "Lastwatch.Gameplay.Road.ShoulderClearance",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchGorgeShoulders::RunTest(const FString&)
{
    namespace Path=Watch::Road;
    for (const unsigned Seed : {1048u,1049u,1050u,1051u})
    {
        Valley::FCanvasMesh Ground,Trees;
        Path::ApplyTerrain(Ground,Trees,Seed);
        bool Clear=true;
        int32 Sites=0;
        for (const auto& Pair : Watch::MailRun::Stops)
            for (const float X : Pair)
                for (const float S : {-1.f,1.f})
                {
                    const double Y=100.*(Path::center(X)+S*(Path::width(X)+.6f));
                    ++Sites;
                    // A low branch can cross the space between the post
                    // and a player even if its individual vertices miss.
                    for (int32 K=0;K<Trees.Positions.Num();K+=3)
                    {
                        const FVector& A=Trees.Positions[K];
                        const FVector& B=Trees.Positions[K+1];
                        const FVector& C=Trees.Positions[K+2];
                        if (FMath::Min3(A.X,B.X,C.X)>100.*X+105. || FMath::Max3(A.X,B.X,C.X)<100.*X-105. ||
                            FMath::Min3(A.Z,B.Z,C.Z)>210. || FMath::Max3(A.Z,B.Z,C.Z)<0.) continue;
                        Clear &= FMath::Min3(A.Y,B.Y,C.Y)>Y+94. || FMath::Max3(A.Y,B.Y,C.Y)<Y-94.;
                    }
                }
        TestTrue(FString::Printf(TEXT("Seed %u preserves both shoulders around all possible stops"),Seed),
            Clear && Sites==12);
        TestTrue(FString::Printf(TEXT("Seed %u stays within the road mesh budget"),Seed),
            Ground.Swatches.Num()+Trees.Swatches.Num()<250000);
        AddInfo(FString::Printf(TEXT("Seed %u road %d triangles"),Seed,
            Ground.Swatches.Num()+Trees.Swatches.Num()));
    }
    return true;
}
#endif
