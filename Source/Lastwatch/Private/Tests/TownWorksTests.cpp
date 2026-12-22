#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownClimate.h"
#include "../../TownMotion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMercyTrades,"Lastwatch.Gameplay.Town.Trades",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMercyTrades::RunTest(const FString&)
{
    namespace Lots=Watch::TownWorks;
    namespace Paint=Watch::SurvivorArt::Salvage;
    for (unsigned Province=0;Province<4;++Province)
    {
        Watch::Brush Village;
        Watch::SurvivorArt::landscape(Village);
        Watch::TownClimate::adapt(Village,1048u+Province);
        TSet<uint32> Palette;
        for (const auto& P:Village.pieces) if (!P.glow) Palette.Add(P.rgb);
        const auto First=Village.pieces.size();
        Lots::dress(Village,1048u+Province);
        bool Clear=true, Valid=true;
        int32 Stripes[4]={};
        for (auto I=First;I<Village.pieces.size();++I)
        {
            const auto& P=Village.pieces[I];
            const float R=.5f*FMath::Sqrt(P.sx*P.sx+P.sy*P.sy+P.sz*P.sz);
            Valid &= P.sx>0 && P.sy>0 && P.sz>0 && FMath::IsFinite(R+P.x+P.y+P.z+P.yaw+P.pitch+P.roll)
                && P.kind>=0 && P.kind<4 && !P.glow && Palette.Contains(P.rgb);
            if (P.x>31.f && P.x<33.f)
            {
                // Every marker stays within the original square plinth.
                const int32 Pole=FMath::Clamp(FMath::RoundToInt((P.y+9.f)/6.f),0,3);
                const float U=FMath::Abs(P.y-(Pole*6.f-9.f));
                Clear &= FMath::Abs(P.x-31.842f)+.5f*P.sx<.277f && U+.5f*P.sy<.26f;
                if (P.x>32.f && P.rgb==Paint::Canvas && P.sy>.34f) ++Stripes[Pole];
            }
            else Clear &= FMath::Abs(P.y)-R>11.f || P.x+R<-6.f;
        }
        for (int32 Pair : Stripes)
            TestEqual(TEXT("A complete twin blaze faces the incoming road on each pole"),Pair,2);
        TestTrue(TEXT("Fences, walk areas and all three lanes remain clear"),Clear);
        TestTrue(TEXT("All eight shops and the pump reuse existing village colours"),Valid);
        const auto Extra=Village.pieces.size()-First;
        // Separate the rooftop budget from the original ground-level
        // stock, route markings, trade signs, lean-tos and wind pump.
        Watch::Brush Roofs;
        for(const auto& Site:Lots::Detail::Lots)
            Lots::Detail::extensions(Roofs,Site.Sign,Watch::Regions::biome(1048u+Province));
        TestTrue(TEXT("Ground-level dressing keeps its original budget"),
            Extra>180+Roofs.pieces.size() && Extra<450+Roofs.pieces.size());
        TestTrue(TEXT("Roof additions use under 500 pieces across eight lots"),Roofs.pieces.size()<500);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMercyWindPump,"Lastwatch.Gameplay.Town.Pump",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMercyWindPump::RunTest(const FString&)
{
    namespace Rig=Watch::TownMotion;
    namespace Site=Watch::TownWorks;
    Watch::Brush Parts;
    for (int32 Group=0;Group<Rig::Count;++Group) Rig::art(Parts,Group);
    TestTrue(TEXT("Two lightweight groups on the tower"),Rig::Count==2 && Parts.pieces.size()<=40);
    for (int32 Rate : {30,60,144})
    {
        bool Connected=true;
        double Low=100.,High=-100.;
        for (int32 I=0;I<Rate*18;++I)
        {
            const float Clock=float(I)/Rate;
            const FTransform Blades=Rig::pose(Rig::Rotor,Clock);
            const FTransform Yoke=Rig::pose(Rig::Pump,Clock);
            const FVector Pin=Blades.TransformPosition(FVector(-31,0,Site::Crank*100.));
            const FVector Inside=Yoke.InverseTransformPosition(Pin);
            Connected &= FMath::Abs(Inside.X)<.001 && FMath::Abs(Inside.Y)<18.01 &&
                FMath::Abs(Inside.Z)<.001 && !Blades.ContainsNaN() && !Yoke.ContainsNaN();
            const double Rise=Yoke.GetTranslation().Z-Site::HeadHeight*100.;
            High=FMath::Max(High,Rise);
            Low=FMath::Min(Low,Rise);
        }
        TestTrue(TEXT("The pin stays captive as the piston completes its stroke"),Connected && Low<-17.96 && High>17.96);
    }
    return true;
}
#endif
