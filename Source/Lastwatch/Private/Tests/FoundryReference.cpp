// Export the exact gameplay coordinate frames to the offline Blender scene.
// Kept behind a flag so ordinary tests and builds do not author files.
#include "CoreMinimal.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "../../RifleMotion.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFoundryReference,"Lastwatch.Foundry.Reference",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFoundryReference::RunTest(const FString&)
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("WatchFoundry"))) return true;
    FString Data(TEXT("{"));
    auto Write=[&](const TCHAR* Key,const FTransform& Transform)
    {
        const auto Q=Transform.GetRotation().GetNormalized();
        const auto T=Transform.GetTranslation();
        Data+=FString::Printf(TEXT("\"%s\":[%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f]"),
            Key,T.X,T.Y,T.Z,Q.X,Q.Y,Q.Z,Q.W);
    };
    const float Load=Watch::Arsenal::get(0).reload;
    const TCHAR* Names[]={TEXT("Rest"),TEXT("Reload"),TEXT("Fire"),TEXT("Sprint"),TEXT("Aim"),TEXT("Inspect"),TEXT("Cast")};
    const int32 Lengths[]={1,240,30,60,36,180,30};
    for(int32 Clip=0;Clip<UE_ARRAY_COUNT(Names);++Clip)
    {
        Data+=FString::Printf(TEXT("%s\"%s\":["),Clip?TEXT(","):TEXT(""),Names[Clip]);
        for(int32 Frame=0;Frame<=Lengths[Clip];++Frame)
        {
            FRifleMotion Pose;
            const float P=float(Frame)/Lengths[Clip],Dt=1.f/120.f;
            // Use the exact normalized phase even for upgraded reload clocks.
            Pose.Seen=1;
            Pose.Reports.Model=0;
            if(Clip==2) Pose.ShotAge=FMath::Max(0.f,P*.25f-Dt);
            if(Clip==4) Pose.Raise=FMath::Max(0.f,P-Dt/Pose.AimSeconds);
            FVector Travel=FVector::ZeroVector;
            if(Clip==3)
            {
                Pose.bHadPose=Pose.bRenderPace=true;
                Pose.Run=1.f; Pose.Stride=850.f/540.f;
                Pose.Feet.phase=2.*P-8.5*Dt/2.17;
                Pose.BodyVelocity=Pose.ShoulderVelocity=FVector::ForwardVector;
                Travel.X=850.*Dt;
            }
            Pose.Update(Dt,P*Load,Travel,FRotator::ZeroRotator,Clip==4&&Frame>0,
                1,Clip==1?(1.f-P)*Load:0.f,Load,Clip==3);
            if(Clip==5) Pose.Grip*=FRifleMotion::Inspect(0,P*FRifleMotion::InspectDuration);
            Data+=Frame ? TEXT(",{") : TEXT("{");
            Write(TEXT("Grip"),Pose.Grip);
            Data+=TEXT(","); Write(TEXT("Pack"),Pose.Pack);
            Data+=TEXT(","); Write(TEXT("Loop"),Pose.Loop);
            Data+=TEXT(","); Write(TEXT("Bolt"),Pose.Bolt);
            Data+=TEXT(","); Write(TEXT("Palm"),Pose.Palm);
            Data+=TEXT(","); Write(TEXT("Thumb"),Pose.Thumb);
            Data+=TEXT(","); Write(TEXT("Digits"),Pose.Digits);
            Data+=TEXT(","); Write(TEXT("Knuckles"),Pose.Knuckles);
            Data+=TEXT(","); Write(TEXT("Trigger"),Pose.Trigger);
            Data+=TEXT("}");
        }
        Data+=TEXT("]");
    }
    Data+=TEXT("}");
    const auto Folder=FPaths::ProjectSavedDir()/TEXT("Foundry");
    IFileManager::Get().MakeDirectory(*Folder,true);
    return TestTrue(TEXT("Wrote Blender camera, hand and receiver reference"),
        FFileHelper::SaveStringToFile(Data,*(Folder/TEXT("References.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
}
#endif
