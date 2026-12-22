#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../Creel.h"
#include "../../CreelArt.h"
#include "../../LandscapeRegions.h"
#include "../../SurvivorArt.h"

namespace Watch::FisheryTests
{
    FVector centre(const Piece& P) { return FVector(P.x,P.y,P.z); }
    FVector half(const Piece& P) { return FVector(P.sx,P.sy,P.sz)*.5; }
    FRotator angle(const Piece& P) { return FRotator(P.pitch,P.yaw,P.roll); }
    FVector tip(const Piece& P,double Side)
    {
        return centre(P)+angle(P).RotateVector(FVector(0,0,Side*P.sz*.5));
    }

    bool valid(const Piece& P)
    {
        return P.kind>=0 && P.kind<4 && P.sx>.00065f && P.sy>.00065f && P.sz>.00065f &&
            P.rgb && P.rgb<=0xffffffu && FMath::IsFinite(P.sx+P.sy+P.sz+P.x+P.y+P.z+P.pitch+P.yaw+P.roll);
    }

    FBox extent(const Brush& B)
    {
        FBox Bounds(ForceInit);
        for (const auto& P:B.pieces)
        {
            const auto D=half(P);
            const auto R=angle(P);
            for (int32 K=0;K<8;++K)
                Bounds+=centre(P)+R.RotateVector(FVector(K&1 ? D.X:-D.X,K&2 ? D.Y:-D.Y,K&4 ? D.Z:-D.Z));
        }
        return Bounds;
    }

    // A conservative ray against each oriented box, including the boxes
    // containing the cylinders and ellipsoids. Stop at the exposed stripe.
    bool clear(const Brush& B,const FVector& From,const FVector& To)
    {
        for (const auto& P:B.pieces)
        {
            const auto R=angle(P);
            const auto A=R.UnrotateVector(From-centre(P));
            const auto D=R.UnrotateVector(To-From);
            const auto H=half(P);
            double Lo=0.,Hi=1.;
            for (int32 I=0;I<3;++I)
            {
                if (FMath::Abs(D[I])<1.e-8)
                {
                    if (FMath::Abs(A[I])>H[I]) { Lo=2.; break; }
                    continue;
                }
                const double Entry=(-H[I]-A[I])/D[I];
                const double Exit=(H[I]-A[I])/D[I];
                Lo=FMath::Max(Lo,FMath::Min(Entry,Exit));
                Hi=FMath::Min(Hi,FMath::Max(Entry,Exit));
                if (Lo>Hi) break;
            }
            if (Lo<=Hi) return false;
        }
        return true;
    }

    // The scene registers its slots from an idle cast in an autumn world.
    // Round stock gets a different profile for very small or long pieces.
    bool sameSlot(const Piece& A,const Piece& D)
    {
        return valid(D) && A.kind==D.kind && A.rgb==D.rgb && A.glow==D.glow &&
            (D.kind==2 || (D.kind==3 && D.sx>.0025f && FMath::Max(D.sx,D.sz)<5.4f));
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFisherySite,"Lastwatch.Gameplay.Town.Fishery",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchFisherySite::RunTest(const FString&)
{
    namespace Art=Watch::CreelArt;
    namespace Form=Watch::FisheryTests;
    namespace Creel=Watch::Creel;
    Watch::Brush Classic;
    Art::station(Classic,0);
    TestTrue(TEXT("Classic waves retain their original fence"),Classic.pieces.empty());
    TSet<unsigned> Water;
    for (const uint32 Seed:{1048u,1049u,1050u,1051u})
    {
        Watch::Brush B;
        const auto Type=Watch::Regions::biome(Seed);
        const FString Name=UTF8_TO_TCHAR(Watch::Regions::name(Type));
        Art::station(B,Seed);
        bool Valid=true;
        int32 Lamps=0,Trunnions=0;
        TSet<unsigned> Palette;
        for (const auto& P:B.pieces)
        {
            Valid &= Form::valid(P);
            Palette.Add(P.rgb);
            if (P.glow) ++Lamps;
            if (P.kind==0 && P.sx>4.f && P.sy>2.f && FMath::Abs(P.z+P.sz*.5f-.8f)<.001f)
                Water.Add(P.rgb);
            if (P.kind==3 && P.sx==.067f &&
                Form::centre(P).Equals(FVector(-6.006,11.866,1.244),.001)) ++Trunnions;
        }
        const auto Bounds=Form::extent(B);
        TestTrue(Name+TEXT(" fits the vacant lot behind the original fence"),
            Bounds.Min.X> -6.49 && Bounds.Max.X< -3.57 &&
            Bounds.Min.Y>11.48 && Bounds.Max.Y<17.4 && Bounds.Min.Z>-.15 && Bounds.Max.Z<3.72);
        TestTrue(Name+TEXT(" mounts the cane on a single hinge beside a lit sign"),
            Valid && Lamps==1 && Trunnions==1);
        TestTrue(Name+TEXT(" uses a bounded static kit"),
            B.pieces.size()>210 && B.pieces.size()<590 && Palette.Num()<=39);
        AddInfo(FString::Printf(TEXT("%s fishery  %d pieces, %d colours, x %.2f to %.2f, y %.2f to %.2f"),
            *Name,int32(B.pieces.size()),Palette.Num(),Bounds.Min.X,Bounds.Max.X,Bounds.Min.Y,Bounds.Max.Y));

        // Include the actual repaired fence. The white stripe still peeks
        // above the water during a nibble, even at the limit of reach.
        Watch::SurvivorArt::boundary(B);
        bool Open=true;
        for (const double Distance:{.47,1.65,double(Creel::Reach)})
            for (const double Along:{3.201,3.37})
                for (const double Sway:{.011,.177})
                    Open &= Form::clear(B,FVector(Creel::Station.x,Creel::Station.y-Distance,1.65),
                        FVector(Creel::Station.x+Sway,Creel::Station.y+Along,.855));
        TestTrue(Name+TEXT(" leaves the standing fisher a view of the stripe at maximum nibble"),Open);
    }
    TestEqual(TEXT("Each climate has its own water finish"),Water.Num(),4);

    for (int32 Lane=-1;Lane<=3;++Lane)
    {
        Watch::Brush B;
        Art::bait(B,Lane);
        if (Lane<0 || Lane>2)
        {
            TestTrue(TEXT("Invalid gate receives no bait"),B.pieces.empty());
            continue;
        }
        int32 Fish=0;
        bool Clear=true;
        for (const auto& P:B.pieces)
        {
            Clear &= Form::valid(P);
            if (P.kind==2 && P.rgb==0x658582 && P.sx>.4f) ++Fish;
        }
        const auto Bounds=Form::extent(B);
        TestTrue(TEXT("Two fish hang clear of the ground, lane centre and spikes"),
            Clear && Fish==2 && B.pieces.size()<100 &&
            Bounds.Min.X>-.84 && Bounds.Max.X<.04 && Bounds.Min.Z>.2 && Bounds.Max.Z<1.3 &&
            Bounds.Min.Y> -2.29 && Bounds.Max.Y<2.29 && (Bounds.Min.Y>.285 || Bounds.Max.Y<-.285));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchCreelRig,"Lastwatch.Gameplay.Town.CastingRig",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchCreelRig::RunTest(const FString&)
{
    namespace Art=Watch::CreelArt;
    namespace Form=Watch::FisheryTests;
    namespace Creel=Watch::Creel;
    Watch::Brush Reference;
    Art::rig(Reference,1048,0,false,0,0,false);
    TestTrue(TEXT("All moving parts share a compact kit"),
        Reference.pieces.size()>=70 && Reference.pieces.size()<128);

    bool Slots=true,Continuous=true,Stripe=true,Under=true,Pole=true;
    int32 Nibbles=0,Bites=0,Reels=0,Frames=0;
    double Low=100.,High=-100.;
    Watch::Brush Moving;
    Moving.pieces.reserve(Reference.pieces.size());
    for (uint32 I=0;I<12;++I)
    {
        const uint32 Seed=I<4 ? 1048+I:0xf0ff0041u+I;
        const Creel::Cast Plan{Seed,int32(I%3)+1,int32(I%10),(I%2)==1};
        Creel::Line Line;
        Line.rank=int32(I%3);
        const auto Start=Line.use(Plan);
        TestTrue(TEXT("The fixture starts a live cast"),Start==Creel::CastOff);
        for (int32 Frame=0;Frame<196 && Line.active();++Frame)
        {
            const auto G=Creel::gauge(Line,Plan);
            Moving.pieces.clear();
            const float Clock=Frame*.04f+31.17f*I;
            Art::rig(Moving,Seed,Clock,true,G.dip,G.progress,G.reel);
            if (Moving.pieces.size()!=Reference.pieces.size())
            {
                AddError(TEXT("Motion requires an unregistered slot"));
                return false;
            }

            FVector PoleEnd=FVector::ZeroVector,Guide=FVector::ZeroVector,LineEnd=FVector::ZeroVector;
            FVector Crown=FVector::ZeroVector,Band=FVector::ZeroVector;
            int32 Sections=0,Links=0;
            bool Seated=false;
            for (std::size_t J=0;J<Moving.pieces.size();++J)
            {
                const auto& P=Moving.pieces[J];
                Slots &= Form::sameSlot(Reference.pieces[J],P);
                if (P.kind==3 && P.sx==.056f && P.sz>.49f)
                {
                    const auto A=Form::tip(P,-1.);
                    const auto D=Form::tip(P,1.);
                    Seated=(A+(D-A).GetSafeNormal()*.332).Equals(FVector(-5.908,11.866,1.244),.0002);
                }
                if (P.kind==3 && FMath::Abs(P.sz-.226f)<.0001f &&
                    (P.rgb==0x946d4b || P.rgb==0xae6531))
                {
                    if (Sections>0) Continuous &= PoleEnd.Equals(Form::tip(P,-1.),.008);
                    PoleEnd=Form::tip(P,1.);
                    ++Sections;
                }
                if (P.kind==3 && P.sx==.023f && P.rgb==0x263245) Guide=Form::centre(P);
                if (P.kind==3 && P.sx==.0041f)
                {
                    Continuous &= Form::tip(P,-1.).Equals(Links==0 ? Guide:LineEnd,.0022);
                    LineEnd=Form::tip(P,1.);
                    ++Links;
                }
                if (P.kind==2 && P.sx==.052f && P.rgb==0xd3462f) Crown=Form::centre(P);
                if (P.kind==3 && P.sx==.038f && P.rgb==0xe6ddbb) Band=Form::centre(P);
            }
            Pole &= Seated && Sections==10 && PoleEnd.Z>.881 && PoleEnd.Z<2.52 &&
                (Guide-PoleEnd).Size()<.036;
            Continuous &= Links==4 && FMath::Abs((LineEnd-Crown).Size()-.019)<.0013;
            Low=FMath::Min(Low,PoleEnd.Z);
            High=FMath::Max(High,PoleEnd.Z);
            ++Frames;
            if (G.reel) ++Reels;
            else if (G.bite)
            {
                Under &= Crown.Z+.023<.798;
                ++Bites;
            }
            else if (G.dip>.145f)
            {
                Stripe &= Band.Z-.017>.807 && Crown.Z>.866;
                ++Nibbles;
            }

            // Take a legal input on both sides of the stage change so
            // the cast and reel samples come from the network gauge itself.
            const auto Window=Creel::window(Plan,Line.rank,Line.reeling());
            if (G.bite && Line.elapsed>=Window.start+.24f)
            {
                Line.use(Plan);
                continue;
            }
            Line.tick(Plan,.04f);
        }
        TestTrue(TEXT("Each trajectory hooks and lands a fish"),Line.held());
    }
    TestTrue(TEXT("All world seeds, bite and reel frames fit the idle scene slots"),Slots);
    TestTrue(TEXT("The ten cane sections pivot on the rack and stop over open water"),
        Pole && Low<1.09 && High>2.2);
    TestTrue(TEXT("Every cane section, last guide, line segment and float remains joined"),Continuous);
    TestTrue(TEXT("The upper stripe stays exposed through a nibble"),Stripe && Nibbles>36);
    TestTrue(TEXT("The whole red float submerges during the valid hook window"),Under && Bites>48 && Reels>180);
    AddInfo(FString::Printf(TEXT("%d poses, %d moving parts, pole tip %.3f to %.3f m"),
        Frames,int32(Reference.pieces.size()),Low,High));
    return true;
}
#endif
