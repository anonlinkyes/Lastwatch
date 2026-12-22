#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../SculptProfiles.h"
#include "../../VillagerMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchVillagerMotionTest, "Lastwatch.Gameplay.Villagers",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchVillagerMotionTest::RunTest(const FString&)
{
    namespace Rig = Watch::Villager;
    Watch::Brush Parts[Rig::Count];
    FTransform Bones[Rig::Count];
    Rig::State Mira;
    constexpr float Step = 1.f / 60.f;
    Rig::Build(Parts,false);
    TestTrue(TEXT("Mira keeps her ledger and face"), Parts[Rig::Book].pieces.size() >= 3 &&
             Parts[Rig::Eyes].pieces.size() >= 2 && !Parts[Rig::Mouth].pieces.empty() &&
             !Parts[Rig::FingersR].pieces.empty() && !Parts[Rig::Scarf].pieces.empty() &&
             Parts[Rig::Gun].pieces.empty());
    Rig::Update(Mira,false,Step,0,0,0,false,0,0,0,-1,false,0,Bones);
    const double HandRest = Bones[Rig::HandR].GetTranslation().Z;
    for (int32 I=1; I<=40; ++I)
        Rig::Update(Mira,false,Step,I*Step,0,0,false,0,0,0,-1,true,35,Bones);
    TestTrue(TEXT("Mira opens her hand and faces the visitor"),
             Bones[Rig::HandR].GetTranslation().Z > HandRest + 25 &&
             Bones[Rig::FingersR].GetRotation().GetUpVector().Z > .6 &&
             Bones[Rig::Head].GetRotation().GetForwardVector().Y > .32);
    for (int32 I=41; I<=150; ++I)
        Rig::Update(Mira,false,Step,I*Step,0,0,false,0,0,0,-1,true,35,Bones);
    TestTrue(TEXT("Greeting does not repeat while standing nearby"),
             Bones[Rig::HandR].GetTranslation().Z < HandRest + 10);

    Rig::State Guard;
    Rig::Build(Parts,true);
    TestTrue(TEXT("Rebuilt for defender with separate weapon and slide"),
             Parts[Rig::Book].pieces.empty() && !Parts[Rig::Gun].pieces.empty() &&
             !Parts[Rig::Bolt].pieces.empty() && !Parts[Rig::Muzzle].pieces.empty());
    Rig::Update(Guard,true,Step,0,0,0,false,0,50,4,-1,false,0,Bones,true);
    TestTrue(TEXT("Joining mid-watch skips stale shots and respects aim"),
             Guard.ShotAge > .065f && Bones[Rig::Gun].GetRotation().GetForwardVector().Z > .72);
    Rig::Update(Guard,true,Step,Step,0,0,false,0,0,5,-1,false,0,Bones);
    const FVector Muzzle = Bones[Rig::Gun].TransformPosition(FVector(89,0,0));
    TestTrue(TEXT("Flash follows the recoiling muzzle"), Guard.ShotAge == 0 &&
             Bones[Rig::Muzzle].GetTranslation().Equals(Muzzle,.01) &&
             Bones[Rig::Gun].GetRotation().GetForwardVector().Z > .055);
    Rig::Update(Guard,true,.08f,.1f,0,0,false,0,0,5,-1,false,0,Bones);
    TestTrue(TEXT("Flash ends without another shot"), Guard.ShotAge > .065f);
    const double Loaded = Bones[Rig::MagazineWell].GetTranslation().Z;
    Rig::Update(Guard,true,Step,.12f,0,0,false,0,0,5,.33f,false,0,Bones);
    TestTrue(TEXT("Support hand follows extracted magazine"),
             Bones[Rig::MagazineWell].GetTranslation().Z < Loaded-22 &&
             FVector::Dist(Bones[Rig::HandL].GetTranslation(),Bones[Rig::MagazineWell].GetTranslation()) < 13);

    Guard = {};
    Guard.Speed = 120;
    Guard.Effort = 1;
    Guard.Cycle = .08f;
    Rig::Update(Guard,true,Step,.2f,2,0,false,0,0,5,-1,false,0,Bones);
    const FVector Foot = Bones[Rig::BootL].GetTranslation();
    Rig::Update(Guard,true,Step,.2f+Step,2,0,false,0,0,5,-1,false,0,Bones);
    TestTrue(TEXT("A planted foot cancels root travel"),
             Foot.Equals(Bones[Rig::BootL].GetTranslation()+FVector(2,0,0),.01));
    Guard.TravelYaw = 90;
    Guard.Cycle = .08f;
    Rig::Update(Guard,true,Step,.25f,2,0,false,90,0,5,-1,false,0,Bones);
    const FVector StrafePlant = Bones[Rig::BootL].GetTranslation();
    Rig::Update(Guard,true,Step,.25f+Step,2,0,false,90,0,5,-1,false,0,Bones);
    TestTrue(TEXT("A sideways step keeps its supporting foot planted"),
             StrafePlant.Equals(Bones[Rig::BootL].GetTranslation()+FVector(0,2,0),.01));
    for (int32 I=0; I<45; ++I)
        Rig::Update(Guard,true,Step,I*Step,14,0,false,0,0,5,-1,false,0,Bones,false,true);
    const FVector Carry = Bones[Rig::Gun].GetRotation().GetForwardVector();
    for (int32 I=0; I<30; ++I)
        Rig::Update(Guard,true,Step,I*Step,0,0,false,0,0,5,-1,false,0,Bones,true);
    TestTrue(TEXT("Sprint carry lowers across the chest and ADS returns to target"),
             Carry.Y < -.35 && Carry.Z < -.15 && Bones[Rig::Gun].GetRotation().GetForwardVector().X > .99);
    const FQuat Steady = Bones[Rig::Chest].GetRotation();
    Rig::Update(Guard,true,Step,.5f,0,0,false,0,0,5,-1,false,0,Bones,true,false,.48f);
    TestTrue(TEXT("Damage moves the shoulder and causes a brief blink"),
             Steady.AngularDistance(Bones[Rig::Chest].GetRotation()) > .08 &&
             Bones[Rig::Eyes].GetScale3D().Z < .2);
    bool bConnected = true;
    for (int32 I=0; I<220; ++I)
    {
        Rig::Update(Guard,true,Step,I*Step,I<140 ? 10.f : 0.f,I>145 ? 1.f : 0.f,
                    I>=57 && I<90,I*3.f,85.f*FMath::Sin(I*.08f),5,I<100 ? I*.01f : -1.f,false,0,Bones);
        for (const FTransform& Pose : Bones) bConnected &= Pose.IsValid();
        for (int32 J=0; J<2; ++J)
        {
            bConnected &= Bones[Rig::ArmL+J].TransformPosition(FVector(0,0,-33.5))
                          .Equals(Bones[Rig::SleeveL+J].GetTranslation(),.05);
            bConnected &= Bones[Rig::ShinL+J].TransformPosition(FVector(0,0,-41))
                          .Equals(Bones[Rig::BootL+J].GetTranslation(),.05);
        }
        if (I==80) TestTrue(TEXT("Jump tucks boots"), Bones[Rig::BootL].GetTranslation().Z > 20);
    }
    TestTrue(TEXT("Elbows and ankles stay connected throughout the motion"), bConnected);
    TestTrue(TEXT("Crouch lowers the torso while keeping feet on the ground"),
             Bones[Rig::Chest].TransformPosition(FVector(0,0,135)).Z < 110 &&
             FMath::Abs(Bones[Rig::BootR].GetTranslation().Z-8.) < .1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWardrobeTest, "Lastwatch.Gameplay.Watchkeepers.Wardrobe",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWardrobeTest::RunTest(const FString&)
{
    namespace Rig=Watch::Villager;
    namespace Dress=Watch::SurvivorArt::Wardrobe;
    Watch::Brush Parts[Rig::Count];
    TSet<uint32> Coats,Palettes,HeadShapes;
    for (int32 Variant=-1;Variant<Rig::AppearanceCount;++Variant)
    {
        const bool Armed=Variant>=0;
        Rig::Build(Parts,Armed,Variant);
        const auto& L=Dress::outfit(Armed,Variant);
        Coats.Add(L.Wool);
        uint32 Profile=0;
        int32 Total=0;
        bool Valid=true,Thread=false;
        for (int32 Slot=0;Slot<Rig::Count;++Slot)
        {
            for (const auto& Piece : Parts[Slot].pieces)
            {
                ++Total;
                Palettes.Add(Piece.rgb);
                Valid &= Piece.kind>=0 && Piece.kind<Watch::Sculpt::LibraryEnd && Piece.sx>0 && Piece.sy>0 && Piece.sz>0 &&
                    FMath::IsFinite(Piece.x+Piece.y+Piece.z+Piece.sx+Piece.sy+Piece.sz+Piece.yaw+Piece.pitch+Piece.roll);
                if (Slot==Rig::Head)
                {
                    // Profile measures the shape of the hair/hat without
                    // relying on its tint to distinguish the four designs.
                    Profile=Profile*31u+uint32(FMath::RoundToInt((Piece.sx+Piece.sy+Piece.sz)*1000));
                    Valid &= Piece.sx<.45f && Piece.sy<.45f && Piece.z>1.47f && Piece.z<1.87f && !Piece.glow;
                }
                if (Slot==Rig::SleeveR && Piece.rgb==Dress::Red) Thread=true;
            }
        }
        HeadShapes.Add(Profile);
        AddInfo(FString::Printf(TEXT("Portrait %d with kit uses %d pieces"),Variant,Total));
        TestTrue(TEXT("Art stays inside the character and per-person instance budgets"),Valid && Total>120 && Total<290);
        TestTrue(TEXT("Only Mira has the journal and red wrist thread"),Thread==!Armed &&
            Parts[Rig::Book].pieces.empty()==Armed && Parts[Rig::Gun].pieces.empty()!=Armed);
        TestTrue(TEXT("Eyes, irises and brows follow independent joints"),Parts[Rig::Eyes].pieces.size()>=4 &&
            Parts[Rig::Focus].pieces.size()>=6 && Parts[Rig::Brows].pieces.size()>=4 &&
            Parts[Rig::InnerBrows].pieces.size()==2 && Parts[Rig::LowerLip].pieces.size()>=2 &&
            Parts[Rig::LipCorners].pieces.size()==2);
    }
    TestTrue(TEXT("Mira and four recognisable defenders share one compact palette"),
        Rig::AppearanceCount==4 && Coats.Num()==5 && HeadShapes.Num()==5 && Palettes.Num()<=36);
    TestTrue(TEXT("The ten-player roster can safely repeat appearances"),
        &Dress::outfit(true,0)==&Dress::outfit(true,Rig::AppearanceCount) &&
        &Dress::outfit(false,0)==&Dress::outfit(false,8));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLedgerTest, "Lastwatch.Gameplay.Watchkeepers.Ledger",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchLedgerTest::RunTest(const FString&)
{
    namespace Rig=Watch::Villager;
    for (int32 Rate : {30,60,144})
    {
        Rig::State Mira;
        FTransform Pose[Rig::Count];
        bool Attached=true,Blinked=false,Read=false;
        double MinY=1000.,MaxY=-1000.;
        const float Step=1.f/Rate;
        for (int32 Frame=0;Frame<=Rate*9;++Frame)
        {
            const float Clock=Frame*Step;
            Rig::Update(Mira,false,Step,Clock,0,0,false,0,0,0,-1,false,0,Pose);
            const auto& Page=Pose[Rig::Book];
            const auto& Face=Pose[Rig::Head];
            const FVector Tie(-11,-6,158);
            const FVector EyePoint(11.8,4.1,163.2);
            Attached &= Pose[Rig::HandL].GetTranslation().Equals(Page.TransformPosition(FVector(30,-17.6,116.6)),.01) &&
                Pose[Rig::Braid].TransformPosition(Tie).Equals(Face.TransformPosition(Tie),.01) &&
                FVector::Dist(Pose[Rig::Focus].TransformPosition(EyePoint),Face.TransformPosition(EyePoint))<.38;
            Blinked |= Pose[Rig::Eyes].GetScale3D().Z<.19 && Pose[Rig::Focus].GetScale3D().Z<.19;
            if (Clock>=2.2f && Clock<=6.4f)
            {
                const FVector Tip=Page.InverseTransformPosition(Pose[Rig::FingersR].TransformPosition(FVector(0,0,6.25)));
                MinY=FMath::Min(MinY,Tip.Y);
                MaxY=FMath::Max(MaxY,Tip.Y);
                Read |= Tip.Z>118.9 && Tip.Z<120.4 && Tip.X>23 && Tip.X<44 &&
                    Face.GetRotation().GetForwardVector().Z<-.37;
            }
        }
        TestTrue(TEXT("Left palm carries the book, braid and eye focus stay attached"),Attached);
        TestTrue(TEXT("Blink closes both iris and sclera"),Blinked);
        TestTrue(TEXT("Mira follows lines across the page before looking up"),Read && MaxY-MinY>7.);
        for (int32 Frame=1;Frame<=Rate;++Frame)
            Rig::Update(Mira,false,Step,9+Frame*Step,0,0,false,0,0,0,-1,true,-48,Pose);
        TestTrue(TEXT("A visitor interrupts the ledger with a single raised-hand greeting"),
            Pose[Rig::HandR].GetTranslation().Z>145 && Pose[Rig::Head].GetRotation().GetForwardVector().Y<-.57);
    }
    return true;
}
#endif
