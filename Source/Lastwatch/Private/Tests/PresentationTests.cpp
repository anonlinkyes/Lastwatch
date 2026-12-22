#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../RifleMotion.h"
#include "../../WatchDisplay.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDisplayTest, "Lastwatch.Gameplay.Display",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDisplayTest::RunTest(const FString&)
{
    const FIntPoint UHD(3840,2160), HD(1920,1080), QHD(2560,1440);
    auto Native = Watch::Display::fit(UHD,UHD,{3840,2088},1.5f);
    TestTrue(TEXT("Native 4K without window furniture"),Native.borderless && Native.size==UHD);
    auto Safe = Watch::Display::fit(UHD,QHD,{2560,1392},1.f);
    TestTrue(TEXT("Legacy virtual desktop fits"),Safe.borderless && Safe.size==QHD);
    auto Small = Watch::Display::fit(HD,UHD,{3840,2088},1.5f);
    TestTrue(TEXT("Small windows preserved"),!Small.borderless && Small.size==HD);
    auto Second = Watch::Display::fit(QHD,HD,{1920,1032},1.f);
    TestTrue(TEXT("Second monitor never cropped"),Second.borderless && Second.size==HD);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMotionTest, "Lastwatch.Gameplay.RifleMotion",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMotionTest::RunTest(const FString&)
{
    for (int32 Fps : {30,60,144})
    {
        FRifleMotion Motion;
        const float Dt = 1.f/Fps;
        float Clock = 0;
        auto Advance = [&](bool bAim,int32 Shots,float Left,float Duration = 1.65f)
        {
            Clock += Dt;
            Motion.Update(Dt,Clock,FVector::ZeroVector,FRotator::ZeroRotator,bAim,Shots,Left,Duration);
        };
        for (int32 I=0; I<Fps/3; ++I)
        {
            const float Before = Motion.Aim;
            Advance(true,0,0);
            TestTrue(TEXT("Raise continuously"), Motion.Aim >= Before && Motion.Aim <= 1);
        }
        const FVector Sight = Motion.Grip.TransformPosition(FVector(76.8,16,-7.2));
        TestTrue(TEXT("Settled camera aligned above bead"), FMath::Abs(Sight.Y)<.01 && FMath::Abs(Sight.Z)<.01 &&
                 FMath::IsNearlyEqual(Motion.Fov,52.f));
        float Highest = 0, Cycling = 0;
        for (int32 I=0; I<Fps/3; ++I)
        {
            Advance(true,1,0);
            Highest = FMath::Max(Highest,Motion.Spring);
            Cycling = FMath::Max(Cycling,Motion.Action);
        }
        TestTrue(TEXT("Kick and settle"),Highest>.8f && Cycling>.7f && FMath::Abs(Motion.Spring)<.005f);
        for (float Duration : {1.65f,.79f})
        {
            bool bReached = false, bFed = false, bOpened = false;
            for (float Left=Duration; Left>0; Left-=Dt)
            {
                Advance(false,1,Left,Duration);
                bReached |= Motion.CarryAnchor.Z < -42;
                const FVector Dock(35.2,10.7,-14.3);
                const FVector Slide = Motion.CarryAnchor - Dock;
                TestTrue(TEXT("Cassette never enters receiver"),
                    Motion.CarryAnchor.Y <= 10.7001);
                if (Slide.Y>-7.99)
                {
                    TestTrue(TEXT("Cassette held square inside rails"),
                        FMath::Abs(Slide.X)<.0001 && FMath::Abs(Slide.Z)<.0001 &&
                        Motion.Pack.GetRotation().Equals(FQuat::Identity,.0001));
                }
                if (Motion.GripClose>.9999f)
                    TestTrue(TEXT("No sliding between thumb and pack while carried"),
                        Motion.Pack.InverseTransformPosition(Motion.Palm.TransformPosition(FVector(49,12,-19))).
                            Equals(FVector(35.2,6.45,-17.9),.01));
                bFed |= Motion.bCartridge && Motion.Reload > .48f;
                bOpened |= Motion.Lever>.8f && Motion.Action>.9f;
            }
            Advance(false,1,0,Duration);
            TestTrue(TEXT("Animated reload completes at both perk speeds"),bReached && bFed && bOpened &&
                Motion.Palm.Equals(FTransform::Identity) && Motion.bCartridge && Motion.Pack.Equals(FTransform::Identity) && Motion.Action == 0 && Motion.Lever == 0);
        }
        FVector Runner(0);
        float Low = FLT_MAX, High = -FLT_MAX;
        for (int32 I=0; I<2*Fps; ++I)
        {
            Runner.X += 850*Dt;
            Motion.Update(Dt,Clock+=Dt,Runner,FRotator::ZeroRotator,false,1,0,1.65f,true);
            if (I <= Fps/2) continue;
            const FVector Left = Motion.Grip.TransformPosition(FVector(46,11,-20));
            const FVector Right = Motion.Grip.TransformPosition(FVector(22,19,-22));
            Low = FMath::Min(Low,float(Left.Z));
            High = FMath::Max(High,float(Left.Z));
            TestTrue(TEXT("Both grips are in the running view"),
                Left.X>0 && Right.X>0 && Left.Z>-.56*Left.X && Right.Z>-.56*Right.X);
        }
        TestTrue(TEXT("Running moves support hand vertically"),High-Low>5.5f);
    }
    return true;
}
#endif
