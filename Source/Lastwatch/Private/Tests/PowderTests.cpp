#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../BoreSmoke.h"
#include "../../SalvageRifle.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPowderTest,"Lastwatch.Gameplay.Physics.BoreSmoke",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)

bool FWatchPowderTest::RunTest(const FString&)
{
    namespace Smoke=Watch::BoreSmoke;
    const FVector Source(472,-294,136);
    for(int Hz:{24,30,60,144,240})
    {
        const float Dt=1.f/Hz;
        bool Good=true;
        for(int Weapon=0;Weapon<12;++Weapon)
        {
            const float Short=Smoke::size(Weapon,0,2);
            const float Stock=Smoke::size(Weapon,0,0);
            const float Long=Smoke::size(Weapon,0,1);
            Good&=Short>Stock && Stock>Long && Long>0.f;
            for(const FVector& Axis:{FVector::ForwardVector,FVector::UpVector,-FVector::UpVector,
                    FRotator(-38,-122,0).Vector()})
            for(float Depth:{5.f,19.f,1600.f})
            {
                float Age=1.f;
                int Flash=0,Frames=0;
                float Previous=FLT_MAX;
                for(int I=0;I<Hz;++I)
                {
                    Age=Smoke::age(Age,Dt,I==0);
                    const auto S=Smoke::sample(Source,Axis,Depth,Short,1.f,Age);
                    if(!I) Good&=Age==0 && S.Luminance>0 && S.Visible;
                    if(S.Visible)
                    {
                        ++Frames;
                        if(Age<Smoke::Fire) ++Flash;
                        const double Centre=(S.Centre-Source)|Axis;
                        Good&=Centre>=S.HalfSpan.X-.001 && Centre+S.HalfSpan.X<=Depth+.001 &&
                            !S.Centre.ContainsNaN() && S.HalfSpan.GetMin()>0 && S.Luminance<=Previous;
                        Previous=S.Luminance;
                    }
                    else Good&=S.Luminance==0;
                }
                Good&=Flash>=1 && Frames>Flash && Age>=Smoke::Lifetime &&
                    Flash*Dt<=Smoke::Fire+Dt+.0001f;
            }
        }
        TestTrue(*FString::Printf(TEXT("%d Hz single luminous onset, no breach or lingering light"),Hz),Good);
    }
    TestTrue(TEXT("Melee is dry, 7.62 and .308 have distinct gas"),!Smoke::size(12,0,0) &&
        Smoke::size(0,0,0)>Smoke::size(0,1,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTrayTest,"Lastwatch.Gameplay.Physics.MercyFeed",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FWatchTrayTest::RunTest(const FString&)
{
    namespace Tray=Watch::SalvageRifle;
    Watch::Brush Full,Shell,Cases;
    Tray::pack(Full);
    Tray::pack(Shell,false);
    for(int I=0;I<4;++I) Tray::caseInPack(Cases,I);
    TestTrue(TEXT("Only the rounds have been split from the carrier"),
        Cases.pieces.size()==24 && Full.pieces.size()==Shell.pieces.size()+Cases.pieces.size());
    for(int Ammo=0;Ammo<=12;++Ammo)
    {
        int Before=0,After=0;
        for(int I=0;I<6;++I)
        {
            Before+=Tray::brassVisible(I,Ammo,.421f);
            After+=Tray::brassVisible(I,Ammo,.426f);
        }
        TestTrue(TEXT("Carry the last old rounds out, then bring in four new faces"),Before==FMath::Min(4,Ammo) && After==4);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMercyFollowerTest,"Lastwatch.Gameplay.Physics.MercyFollower",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)

bool FWatchMercyFollowerTest::RunTest(const FString&)
{
    namespace Tray=Watch::SalvageRifle;
    namespace Scale=Watch::SalvageRifle::FeedPlate;
    Watch::Brush StaticTray,Housing,Slide,Graduations;
    Tray::pack(StaticTray,false);
    Tray::pack(Housing,false,false);
    Scale::follower(Slide);
    Scale::scaleMarks(Graduations);
    if(!TestTrue(TEXT("Static tray carries one follower and the view model can split it off"),
        !Slide.pieces.empty() && StaticTray.pieces.size()==Housing.pieces.size()+Slide.pieces.size() &&
        Scale::Capacity==12)) return false;

    // Compare the ivory tongue with the actual stamped ticks. The moving
    // metal must stay in the slot even at the stops or during recoil.
    bool bIndexed=true, bEnclosed=true, bTransfer=true, bStep=true;
    double LastY=-1.;
    const float Lock=Watch::GunCycle::timing(0).lock;
    for(int Ammo=0;Ammo<=12;++Ammo)
    {
        const auto At=Scale::travel(Ammo,0,Lock);
        int Hits=0;
        for(const auto& P:Slide.pieces)
        {
            const FVector Centre=FVector(P.x,P.y,P.z)*1000.+At*10.;
            const FVector Half=FVector(P.sx,P.sy,P.sz)*500.;
            bEnclosed &= !P.glow && Centre.Y-Half.Y>=95. && Centre.Y+Half.Y<=121. &&
                Centre.X-Half.X>=323. && Centre.X+Half.X<=325. &&
                Centre.Z-Half.Z>=-151. && Centre.Z+Half.Z<=-144.;
            if(P.rgb!=Tray::Paint::whitewash) continue;
            bIndexed &= Centre.Y-LastY>1.6;
            LastY=Centre.Y;
            for(const auto& Tick:Graduations.pieces)
                if(Tick.sy<.0015f && FMath::Abs(Tick.y*1000.-Centre.Y)<.02 &&
                   (Tick.x-Tick.sx*.5)*1000.>Centre.X+Half.X)
                    ++Hits;
        }
        bIndexed &= Hits==1;
        bTransfer &= At.Equals(Scale::travel(Ammo,.421f,1.f),.001) &&
            Scale::travel(Ammo,.426f,1.f).IsNearlyZero() &&
            Scale::travel(Ammo,.99f,1.f).IsNearlyZero();
        if(Ammo==12) continue;
        FVector Prev=Scale::travel(Ammo+1,0,Lock);
        bStep &= Prev.Equals(Scale::travel(Ammo,0,0),.001);
        for(int I=1;I<=24;++I)
        {
            const auto Position=Scale::travel(Ammo,0,I/240.f);
            bStep &= Position.Y<=Prev.Y+.0001 && Position.Y>=At.Y-.0001 &&
                     Position.X==0. && Position.Z==0.;
            Prev=Position;
        }
        bStep &= Prev.Equals(At,.001);
    }
    TestTrue(TEXT("All thirteen loads including empty line up with distinct stamps"),bIndexed);
    TestTrue(TEXT("The slider stays inside the heel and clear of the lips and brass"),bEnclosed);
    TestTrue(TEXT("The old reading leaves with the old box and resets below the belt"),bTransfer);
    TestTrue(TEXT("Each firing stroke advances one notch by bolt lock without overshoot"),bStep);
    return true;
}
#endif
