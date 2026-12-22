#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../OutpostArt.h"
#include "../../Wayline.h"

namespace Watch::OutpostTest
{
    FVector corner(const Piece& Part,int32 K)
    {
        const FVector Offset(Part.sx*(K&1 ? .5:-.5),Part.sy*(K&2 ? .5:-.5),Part.sz*(K&4 ? .5:-.5));
        return FVector(Part.x,Part.y,Part.z)+FRotator(Part.pitch,Part.yaw,Part.roll).RotateVector(Offset);
    }

    bool safe(const FVector& P)
    {
        // A conservative test using all eight corners, including the
        // corners of cylinders. No new prop should enter the combat yard.
        if (P.ContainsNaN()) return false;
        if (P.X>29.) return P.X>31.55 && FMath::Abs(P.Y)>8.73 && P.Z>1.15;
        if (P.X>0.) return FMath::Abs(P.Y)>11.97 && P.Z>1.18;
        return P.X< -6.51 || FMath::Abs(P.Y)>11.57;
    }

    bool valid(const Piece& Part)
    {
        return Part.kind>=0 && Part.kind<=3 && Part.sx>.001f && Part.sy>.001f && Part.sz>.001f &&
            Part.rgb>0u && Part.rgb<=0xffffffu && FMath::IsFinite(Part.sx+Part.sy+Part.sz+
                Part.x+Part.y+Part.z+Part.pitch+Part.yaw+Part.roll);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReliefLots,"Lastwatch.Gameplay.Town.ReliefLots",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchReliefLots::RunTest(const FString&)
{
    namespace Art=Watch::OutpostArt;
    namespace Detail=Watch::OutpostTest;
    TSet<unsigned> Dyes;
    Watch::Brush Original;
    Original.box(1,2,3,.5f,.6f,.7f,0x21979a);
    Art::dress(Original,0);
    Art::moving(Original,0);
    TestTrue(TEXT("Classic has no relief dressing"),Original.pieces.size()==1 &&
        Art::pose(0,70.f,true).Equals(FTransform::Identity));
    for (const uint32 Seed:{1048u,1049u,1050u,1051u})
    {
        auto B=Original;
        Art::dress(B,Seed);
        const FString Name=UTF8_TO_TCHAR(Watch::Wayline::outpost(Seed));
        bool Clear=true,Valid=true;
        TSet<unsigned> Palette;
        int32 Banners=0;
        double Height=0.;
        for (std::size_t I=1;I<B.pieces.size();++I)
        {
            const auto& P=B.pieces[I];
            Valid &= Detail::valid(P);
            Palette.Add(P.rgb);
            if (P.x>31.f && FMath::Abs(P.y)>9.5f && P.sz>1.69f && P.sy>1.36f)
            {
                Dyes.Add(P.rgb);
                ++Banners;
            }
            for (int32 K=0;K<8;++K)
            {
                const auto Corner=Detail::corner(P,K);
                Height=FMath::Max(Height,Corner.Z);
                Clear &= Detail::safe(Corner);
            }
        }
        const auto& Lead=B.pieces.front();
        TestTrue(Name+TEXT(" appends without modifying the village"),
            Lead.x==1 && Lead.y==2 && Lead.z==3 && Lead.rgb==0x21979a);
        TestTrue(Name+TEXT(" leaves the yard, approaches and all relay sites open"),
            Clear && Banners==2 && Height>8.4 && Height<14.2);
        TestTrue(Name+TEXT(" reuses a limited set of village finishes"),
            Valid && Palette.Num()<=28 && B.pieces.size()>180 && B.pieces.size()<550);
        AddInfo(FString::Printf(TEXT("%s  %d static pieces, %d colours, %.2f m tall"),
            *Name,int32(B.pieces.size())-1,Palette.Num(),Height));
    }
    TestEqual(TEXT("Each settlement flies its own colours at both outer posts"),Dyes.Num(),4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReliefMachinery,"Lastwatch.Gameplay.Town.ReliefMachinery",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchReliefMachinery::RunTest(const FString&)
{
    namespace Art=Watch::OutpostArt;
    namespace Detail=Watch::OutpostTest;
    for (const uint32 Seed:{1048u,1049u,1050u,1051u})
    {
        const auto Climate=Watch::Regions::biome(Seed);
        const FString Name=UTF8_TO_TCHAR(Watch::Wayline::outpost(Seed));
        Watch::Brush B;
        Art::moving(B,Seed);
        TSet<unsigned> Palette;
        TArray<FVector> Corners;
        bool Valid=true;
        for (const auto& P:B.pieces)
        {
            Valid &= Detail::valid(P);
            Palette.Add(P.rgb);
            for (int32 K=0;K<8;++K) Corners.Add(Detail::corner(P,K));
        }
        TestTrue(Name+TEXT(" has one small moving assembly"),Valid &&
            Palette.Num()<=7 && B.pieces.size()>=8 && B.pieces.size()<105);
        for (bool Restored:{false,true})
        {
            bool Clear=true,Smooth=true;
            FTransform Last=Art::pose(Seed,0.f,Restored);
            double Travel=0.,Low=100.,High=-100.;
            // More than a full turn of the windmill, including the seam
            // where the wrapped rotation passes back through zero.
            for (int32 I=1;I<=420;++I)
            {
                const auto Rig=Art::pose(Seed,.05f*I,Restored);
                const double Change=Last.GetRotation().AngularDistance(Rig.GetRotation());
                Travel+=Change;
                Smooth &= !Rig.ContainsNaN() && Rig.GetRotation().IsNormalized() &&
                    Last.GetTranslation().Equals(Rig.GetTranslation(),.001) && Change<.026;
                const auto Origin=Rig.GetTranslation()*.01;
                for (const FVector& V:Corners)
                {
                    const FVector P=Origin+Rig.GetRotation().RotateVector(V);
                    Clear &= Detail::safe(P);
                    Low=FMath::Min(Low,P.Z);
                    High=FMath::Max(High,P.Z);
                }
                Last=Rig;
            }
            if (Climate==Watch::Regions::Autumn)
                TestTrue(TEXT("The mill comes off its brake for the last watch"),
                    Restored ? Travel>6.28:Travel<.25);
            if (Climate==Watch::Regions::Island)
                TestTrue(TEXT("The rotating lens starts hidden in the opaque service drum"),
                    Restored ? Low>9.6 && Travel>6.28:Low>7.57 && High<9.03 && Travel<.01);
            if (Climate==Watch::Regions::Boreal || Climate==Watch::Regions::Desert)
                TestTrue(Name+TEXT(" moves on its suspension"),Travel>.3);
            TestTrue(Name+TEXT(" stays outside the lane throughout the swing"),
                Smooth && Clear && Low>1.7 && High<13.4);
            AddInfo(FString::Printf(TEXT("%s  %d moving pieces, %s, %.2f to %.2f m, %.2f radians"),
                *Name,int32(B.pieces.size()),Restored ? TEXT("connected"):TEXT("waiting"),Low,High,Travel));
        }
    }
    return true;
}
#endif
