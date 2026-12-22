#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchTeamKit.h"
#include "../../ArsenalRig.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTeamKitTest,"Lastwatch.Gameplay.TeamKit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchTeamKitTest::RunTest(const FString&)
{
    namespace Kit=Watch::TeamKit;
    namespace Rig=Watch::Villager;
    Watch::Player P;
    Watch::Brush Parts[Kit::Count];
    FTransform J[Rig::Count];
    Rig::State Gait;
    bool bLoadout=true, bAttached=true, bAction=true, bCompact=true, bTip=true;
    auto Pose=[&](float Progress,float Pitch=0)
    {
        P.pitch=Pitch;
        P.reload=P.melee() || Progress<=0 ? 0.f : (1.f-Progress)*P.reloadSeconds();
        Rig::Update(Gait,true,1.f/60.f,Progress,0,0,false,0,Pitch,P.shots,
                    P.reload>0 ? Progress : -1.f,false,0,J);
        Kit::pose(P,Gait,Progress,J);
        for (const auto& Bone : J) bAttached &= Bone.IsValid();
        for (int Side=0; Side<2; ++Side)
        {
            const auto& Arm=J[Rig::ArmL+Side];
            const auto& Fore=J[Rig::SleeveL+Side];
            bAttached &= Arm.TransformPosition(FVector(0,0,-33.5)).Equals(Fore.GetTranslation(),.01);
            bAttached &= Fore.TransformPosition(FVector(0,0,-31)).Equals(J[Rig::HandL+Side].GetTranslation(),.01);
        }
    };
    for (int Id=0; Id<Watch::Arsenal::Count; ++Id)
    {
        P.weapon=Id;
        Kit::make(Parts,Id);
        for (int B=0; B<(P.melee() ? 1 : 3); ++B)
            for (int Sight=0; Sight<(P.melee() ? 1 : 2); ++Sight)
            {
                P.barrel=B;
                P.optic=Sight;
                int Shapes=0, Barrels=0, Sights=0;
                for (int Group=0; Group<Kit::Count; ++Group)
                {
                    const auto Bone=Kit::joint(Group,P);
                    if (Bone==INDEX_NONE) continue;
                    bLoadout &= !Parts[Group].pieces.empty();
                    bLoadout &= Bone==Rig::Gun || Bone==Rig::MagazineWell || Bone==Rig::Bolt;
                    Shapes+=int(Parts[Group].pieces.size());
                    Barrels+=Group>=Kit::Standard && Group<=Kit::Short;
                    Sights+=Group==Kit::Rear || Group==Kit::Optic;
                }
                bCompact &= Shapes>8 && Shapes<56;
                bLoadout &= Barrels==int(!P.melee()) && Sights==Barrels;
                Pose(0);
                if (P.melee())
                {
                    const FVector Before=J[Rig::Gun].GetTranslation();
                    P.cooldown=P.shotDelay()-.13f;
                    Pose(.13f);
                    bAction &= J[Rig::Gun].GetTranslation().X>Before.X+6;
                    bAction &= FMath::Abs(J[Rig::Gun].Rotator().Yaw)<.01;
                    P.cooldown=0;
                }
                else
                {
                    const double Muzzle=Watch::ArsenalArt::sockets(Id,B).muzzle.X;
                    bTip &= J[Rig::Muzzle].GetTranslation().Equals(
                            J[Rig::Gun].TransformPosition(FVector(Muzzle,0,0)),.01);
                    const FVector Rest=J[Rig::Gun].InverseTransformPosition(J[Rig::MagazineWell].GetTranslation());
                    Pose(.36f);
                    bAction &= FVector::Dist(Rest,J[Rig::Gun].InverseTransformPosition(
                               J[Rig::MagazineWell].GetTranslation()))>8.;
                    Pose(1.f);
                    bAction &= J[Rig::MagazineWell].Equals(J[Rig::Gun],.01);
                }
                Pose(.1f,80);
                Pose(.9f,-80);
            }
    }
    P.quest=1;
    for (int Group=0; Group<Kit::Count; ++Group) bLoadout &= Kit::joint(Group,P)==INDEX_NONE;
    Pose(0);
    const double Ready=J[Rig::HandL].GetTranslation().X;
    P.castLock=.35f;
    Pose(.25f);
    bAction &= J[Rig::HandL].GetTranslation().X>Ready+24;
    TestTrue(TEXT("One held loadout with selected attachments, no gun on the road"),bLoadout);
    TestTrue(TEXT("Third-person geometry fits a small instance budget"),bCompact);
    TestTrue(TEXT("Hand, elbow and shoulder joints stay connected"),bAttached);
    TestTrue(TEXT("Feed, melee strike and empty-hand casting follow the player"),bAction);
    TestTrue(TEXT("Flash originates on actual barrel tip for every length"),bTip);
    return true;
}
#endif
