// Camera and mechanism references for Blender's secondary loadouts. Keep
// this export separate from the playable game and the regular test run.
#include "CoreMinimal.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "../../RifleMotion.h"
#include "../../ArsenalArt.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOtherReference,"Lastwatch.Foundry.OtherReference",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOtherReference::RunTest(const FString&)
{
    if(!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("WatchFoundry"))) return true;
    namespace Art=Watch::ArsenalArt;
    namespace Kit=Watch::Arsenal;
    FString Data(TEXT("{"));
    Data.Reserve(4000000);
    auto Write=[&](const TCHAR* Key,const FTransform& Pose)
    {
        const auto Q=Pose.GetRotation().GetNormalized();
        const auto P=Pose.GetTranslation();
        Data+=FString::Printf(TEXT("\"%s\":[%.6f,%.6f,%.6f,%.8f,%.8f,%.8f,%.8f]"),
            Key,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W);
    };
    auto Drawing=[&](const TCHAR* Key,const Watch::Brush& Source)
    {
        Data+=FString::Printf(TEXT(",\"%s\":["),Key);
        bool First=true;
        for(const auto& P:Source.pieces)
        {
            // The same centimetre coordinates as the poses. Keep UE's
            // rotation convention when reconstructing a brush for review.
            Data+=FString::Printf(TEXT("%s[%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%u,%.4f,%.4f,%.4f,%d]"),
                First?TEXT(""):TEXT(","),P.kind,100.*P.x,100.*P.y,100.*P.z,
                100.*P.sx,100.*P.sy,100.*P.sz,P.rgb,P.yaw,P.pitch,P.roll,int(P.glow));
            First=false;
        }
        Data+=TEXT("]");
    };
    for(int Id=1;Id<Kit::Count;++Id)
    {
        const bool Tool=Kit::melee(Id);
        const auto& W=Kit::get(Id);
        const auto S=Art::sockets(Id);
        const FTransform Rear(S.primaryFrame,S.grip),Front(S.supportFrame,S.support);
        Data+=FString::Printf(TEXT("%s\"%d\":{\"delay\":%.5f,\"load\":%.5f,"),
            Id==1?TEXT(""):TEXT(","),Id,W.delay,W.reload);
        Write(TEXT("Rear"),Rear);
        Data+=TEXT(","); Write(TEXT("Front"),Front);
        Data+=TEXT(","); Write(TEXT("Feed"),FTransform(S.packFrame,S.packGrip));
        Watch::Brush Parts[Art::Count];
        Art::make(Parts,Id,0,0,0,nullptr,false);
        if(Tool)
        {
            // A flat tool is drawn at a shared origin for the armory.
            Art::Workshop::place(Parts[Art::Fixed],0,Front);
            Art::Workshop::place(Parts[Art::Bolt],0,Front);
        }
        Drawing(TEXT("fixed"),Parts[Art::Fixed]);
        Drawing(TEXT("bolt"),Parts[Art::Bolt]);
        Drawing(TEXT("loop"),Parts[Art::Loop]);
        Drawing(TEXT("pack"),Parts[Art::Pack]);
        const TCHAR* Names[]={TEXT("Rest"),TEXT("Reload"),TEXT("Fire"),TEXT("Sprint"),TEXT("Aim"),TEXT("Inspect")};
        const int FireFrames=Tool ? FMath::RoundToInt(120.f*W.delay) : Id==1 ? 54:30;
        const int Lengths[]={1,240,FireFrames,60,36,180};
        for(int Clip=0; Clip<UE_ARRAY_COUNT(Names); ++Clip)
        {
            if(Tool && Clip==1) continue;
            Data+=FString::Printf(TEXT(",\"%s\":["),Names[Clip]);
            for(int I=0; I<=Lengths[Clip]; ++I)
            {
                FRifleMotion Pose;
                const float P=float(I)/Lengths[Clip],Dt=1.f/120.f;
                const float Age=Clip==2 ? I*Dt:1.f;
                const float Reload=Clip==1 ? P:0.f;
                const float Swing=Tool && Clip==2 ? P:0.f;
                Pose.Weapon=Pose.Reports.Model=Id;
                Pose.Seen=1;
                Pose.RecoilScale=W.kick;
                Pose.AimSeconds=Tool ? .216f : W.raise;
                Pose.ShotAge=FMath::Max(0.f,Age-Dt);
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
                const float Clock=Clip==1 ? P*W.reload:Clip==2 ? P*W.delay:P;
                Pose.Update(Dt,Clock,Travel,FRotator::ZeroRotator,Clip==4 && I>0,1,
                    Clip==1?(1.f-P)*W.reload:0.f,Tool?1.f:W.reload,Clip==3);
                if(Clip==5) Pose.Grip*=FRifleMotion::Inspect(Id,P*FRifleMotion::InspectDuration);
                const auto R=Art::pose(Id,0,Reload,Pose.Action,Swing,Clock,Pose.Grip,W.delay,0.f,
                    Watch::GunCycle::action(Id,Age),0.f,Age,Pose.Run,false,0);
                const auto Held=R.Swing*Pose.Grip;
                if(!Held.IsValid() || !R.Palm.IsValid() || !R.Pack.IsValid()) return false;
                Data+=I ? TEXT(",{"):TEXT("{");
                Write(TEXT("Grip"),Held);
                Data+=TEXT(",");Write(TEXT("Palm"),R.Palm);
                Data+=TEXT(",");Write(TEXT("Pack"),R.Pack);
                Data+=TEXT(",");Write(TEXT("Bolt"),R.Bolt);
                Data+=TEXT(",");Write(TEXT("Loop"),R.Loop);
                Data+=TEXT("}");
            }
            Data+=TEXT("]");
        }
        Data+=TEXT("}");
    }
    Data+=TEXT("}");
    const auto Folder=FPaths::ProjectSavedDir()/TEXT("Foundry");
    IFileManager::Get().MakeDirectory(*Folder,true);
    return TestTrue(TEXT("Wrote secondary weapons and mechanism poses for Blender"),
        FFileHelper::SaveStringToFile(Data,*(Folder/TEXT("OtherReferences.json")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
}
#endif
