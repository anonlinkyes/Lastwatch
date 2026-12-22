#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../TownGuard.h"
#include "../../WatchCollision.h"
#include "../../SculptProfiles.h"

namespace TownGuardCheck
{
using V=FVector;
// Conservative bounds, including the corners of each rotated piece.
// Useful for catching a lowered cable or a long splinter in a walking lane.
FBox bounds(const Watch::Piece& P)
{
    const auto Q=FRotator(P.pitch,P.yaw,P.roll);
    const V Centre(P.x,P.y,P.z);
    const V R=.5*(Q.RotateVector(V(P.sx,0,0)).GetAbs()+Q.RotateVector(V(0,P.sy,0)).GetAbs()+
                  Q.RotateVector(V(0,0,P.sz)).GetAbs());
    return FBox(Centre-R,Centre+R);
}

bool sound(const Watch::Brush& B,int32 Limit,int32 MaxColors)
{
    TSet<unsigned> Colors;
    for (const auto& P:B.pieces)
    {
        if (P.glow || P.kind<0 || P.kind>=Watch::Sculpt::LibraryEnd ||
            P.rgb==0 || P.rgb>0xffffffu || P.sx<=0 || P.sy<=0 || P.sz<=0 ||
            !FMath::IsFinite(P.x+P.y+P.z+P.sx+P.sy+P.sz+P.yaw+P.pitch+P.roll)) return false;
        Colors.Add(P.rgb | (unsigned(P.kind)<<24));
    }
    return !B.pieces.empty() && int32(B.pieces.size())<=Limit && Colors.Num()<=MaxColors;
}

// Contact must land on timber, not just fall inside the overall bounds.
bool boardAt(const Watch::Brush& B,V Point)
{
    for (const auto& P:B.pieces)
    {
        if (P.kind!=0) continue;
        const V Relative=FRotator(P.pitch,P.yaw,P.roll).UnrotateVector(Point-V(P.x,P.y,P.z));
        if ((Relative.GetAbs()-V(P.sx,P.sy,P.sz)*.5).GetMax()<.001) return true;
    }
    return false;
}

constexpr auto Context=EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext |
                       EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchGateJoinery,"Lastwatch.Gameplay.Town.GateJoinery",TownGuardCheck::Context)
bool FWatchGateJoinery::RunTest(const FString&)
{
    namespace Check=TownGuardCheck;
    using Mat=Watch::Collision::Material;
    Watch::Match World;
    bool Clear=true,Contact=true,Mount=true,Variety=true;
    double Peak=0.;
    int32 Most=0;
    for (int Lane=0;Lane<3;++Lane)
    {
        for (int Stage=0;Stage<=2;++Stage)
        {
            Watch::Brush B;
            Watch::TownGuard::gate(B,Stage,Lane);
            Most=FMath::Max(Most,int32(B.pieces.size()));
            Variety &= Check::sound(B,265,22);
            int32 Teeth=0;
            const float Y=(Lane-1)*6.f;
            World.gates[Lane]=Stage*60;
            for (const auto& P:B.pieces)
            {
                const auto Extent=Check::bounds(P);
                const auto& Lo=Extent.Min;
                const auto& Hi=Extent.Max;
                Peak=FMath::Max(Peak,Hi.Z);
                Clear &= Lo.X>-.425 && Hi.X<.61 && Lo.Y>-2.3 && Hi.Y<2.3 && Lo.Z>-.015;
                Clear &= Hi.Z<(Stage==0 ? .139:Stage==1 ? .816:1.08);
                if (Hi.Z>.815)
                {
                    // A clear centre notch and no projecting iron on the
                    // village side of the rail, even in a crouch.
                    Clear &= Lo.X>0 && (Lo.Y>.365 || Hi.Y<-.365);
                    if (P.kind==1) ++Teeth;
                }
                if (Hi.Z>.588 && Hi.Y>1.918 && Lo.Y<2.17)
                    Mount &= Lo.X>-.239;
            }
            Variety &= Teeth==(Stage==2 ? 6:0);
            Contact &= Check::boardAt(B,FVector(0,0,.066));
            for (float Offset:{-2.242f,-1.73f,-.4f,0.f,1.03f,2.241f})
            {
                for (float H:{.173f,.377f,.637f,.757f,.82f,1.08f})
                {
                    const auto Hit=Watch::Collision::sweep(World,8,Y+Offset,H,4,0,0);
                    const bool Expected=Stage!=0 && H<.8f;
                    Contact &= Hit.hit()==Expected;
                    if (!Expected) continue;
                    Contact &= Hit.material==(H>.731f && Stage==2 ? Mat::Metal:Mat::Wood);
                    const double X=8.+4.*Hit.fraction-10.;
                    Contact &= Check::boardAt(B,FVector(X,Offset,H));
                }
            }
            if (Stage)
            {
                Mount &= Check::boardAt(B,FVector(-.13,2.048,.652));
                const double Clip=Lane==0 ? -1.395:Lane==1 ? .695:1.395;
                Mount &= Check::boardAt(B,FVector(-.068,Clip,.791));
            }
        }
    }
    AddInfo(FString::Printf(TEXT("Nine stages, tallest point %.3f m, largest kit %d pieces"),Peak,Most));
    TestTrue(TEXT("All nine kits stay inside movement margins and leave the centre sightline open"),Clear);
    TestTrue(TEXT("Board faces coincide with the actual shot contacts"),Contact);
    TestTrue(TEXT("Gate lamps and fish brackets meet timber and have room to hang"),Mount);
    TestTrue(TEXT("Only the reinforced gates have projecting tips and all kits stay in budget"),Variety);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTelegraphClearance,"Lastwatch.Gameplay.Town.Telegraph",TownGuardCheck::Context)
bool FWatchTelegraphClearance::RunTest(const FString&)
{
    bool Clear=true,Attached=true,Sound=true;
    for (unsigned Seed=1048;Seed<=1051;++Seed)
    {
        Watch::Brush B;
        Watch::TownGuard::entrance(B,Seed);
        Sound &= TownGuardCheck::sound(B,235,29);
        int32 Wires=0;
        for (const auto& P:B.pieces)
        {
            const auto Extent=TownGuardCheck::bounds(P);
            const auto& Lo=Extent.Min;
            const auto& Hi=Extent.Max;
            // Keep the central opening clear to the sky. Neither the mail
            // slot nor the hanging trade standards can be overtaken by wire.
            bool Fits=Lo.X>31.f && Hi.X<32.8 && Lo.Z>-.02 && Hi.Z<6.1;
            Fits &= Hi.Y< -2.77 || Lo.Y>2.77;
            if (Lo.Z<3.5) Fits &= Lo.Y>9.24 || Hi.Y< -8.62;
            if (Hi.Z>1.16 && Lo.Z<3.68) Fits &= Lo.Y> -9.14 && Hi.Y<9.14;
            if (P.kind==0 && FMath::Abs(P.sy-.034f)<.001f && P.sx>.6f)
            {
                ++Wires;
                Fits &= Lo.Z>4.;
            }
            if (!Fits)
                AddError(FString::Printf(TEXT("Entrance %u crosses clearance, %s to %s"),
                    Seed,*Lo.ToString(),*Hi.ToString()));
            Clear &= Fits;
        }
        Attached &= Wires==36;
        for (double Y:{-9.,-3.,3.,9.})
            Attached &= TownGuardCheck::boardAt(B,FVector(31.844,Y,FMath::Abs(Y)>4. ? 3.79:4.03));
    }
    TestTrue(TEXT("Telegraph line, bell and semaphore leave shooting lanes and trade standards clear"),Clear);
    TestTrue(TEXT("Four spans terminate on the existing lamp posts"),Attached);
    TestTrue(TEXT("Each climate reuses a small palette without new lights"),Sound);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchReedBed,"Lastwatch.Gameplay.Town.ReedBed",TownGuardCheck::Context)
bool FWatchReedBed::RunTest(const FString&)
{
    bool Clear=true,Rich=true;
    for (bool Ripe:{false,true})
    {
        Watch::Brush B;
        Watch::TownGuard::plot(B,Ripe);
        Rich &= TownGuardCheck::sound(B,365,30);
        int32 Blades=0;
        double Peak=0.;
        for (const auto& P:B.pieces)
        {
            const auto Bounds=TownGuardCheck::bounds(P);
            const auto& Lo=Bounds.Min;
            const auto& Hi=Bounds.Max;
            Clear &= Lo.X>-1.04 && Hi.X<1.04 && Lo.Y>-1.04 && Hi.Y<1.04 && Lo.Z>-.01;
            Peak=FMath::Max(Peak,Hi.Z);
            if (P.kind==Watch::Sculpt::Scale) ++Blades;
            if (Ripe || Hi.Z<.14) continue;
            for (double S:{-1.,1.})
            {
                const double X=Watch::KitchenGarden::Row*S;
                Clear &= Hi.X<X-.225 || Lo.X>X+.225 || Hi.Y<-.77 || Lo.Y>.586;
            }
            // Tin of grubs, including its rolled rim on the far side.
            const double DX=FMath::Clamp(.66,Lo.X,Hi.X)-.66;
            const double DY=FMath::Clamp(.74,Lo.Y,Hi.Y)-.74;
            Clear &= DX*DX+DY*DY>.165*.165;
        }
        Rich &= Ripe ? Blades>145 && Peak>.93 && Peak<1.16 : Blades==0 && Peak<.56;
        Clear &= TownGuardCheck::boardAt(B,FVector(0,0,.128));
    }
    TestTrue(TEXT("Garden fits the old bed, uncovers the bait and leaves both planted rows clear"),Clear);
    TestTrue(TEXT("Only the ripe bed carries the full heads of grain"),Rich);
    return true;
}
#endif
