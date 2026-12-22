#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WaylineArt.h"
#include <string_view>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylineSeeds,"Lastwatch.Gameplay.Wayline.Climates",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWaylineSeeds::RunTest(const FString&)
{
    namespace W=Watch::Wayline;
    namespace Regions=Watch::Regions;
    unsigned Links=0;
    bool Valid=true;
    for(unsigned Source=1;Source<=4096;++Source)
    {
        const unsigned Next=W::nextSeed(Source);
        const auto A=Regions::biome(Source),B=Regions::biome(Next);
        Valid&=Next>0 && Next<=999999999u && Next==W::nextSeed(Source) && A!=B;
        Valid&=std::string_view(W::outpost(Source))!=W::outpost(Next);
        Links|=1u<<(unsigned(A)*4u+unsigned(B));
    }
    TestTrue(TEXT("All twelve cross-climate pairings occur"),Valid && Links==0x7bdeu);
    TestTrue(TEXT("Classic waves stay classic and large seeds fit the clipboard"),
        W::nextSeed(0)==0 && W::nextSeed(999999999u)<=999999999u && W::nextSeed(0xffffffffu)<=999999999u);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylineOrder,"Lastwatch.Gameplay.Wayline.Relays",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWaylineOrder::RunTest(const FString&)
{
    namespace W=Watch::Wayline;
    int Routes=0;
    for(int First=0;First<3;++First)
        for(int Second=0;Second<3;++Second)
        {
            if(First==Second) continue;
            const int Order[]={First,Second,3-First-Second};
            int Mask=0;
            for(int Day=1;Day<=3;++Day)
            {
                const int Current=Order[Day-1];
                TestTrue(TEXT("One open choice before dusk"),W::required(Day)==Day &&
                    !W::ready(Mask,Day) && W::canLight(Mask,Day,Current));
                Mask|=1<<Current;
                TestTrue(TEXT("A connection commits that night for the entire watch"),
                    W::ready(Mask,Day) && W::lit(Mask)==Day && W::worldDay(Day)==Day+3);
                for(int I=0;I<3;++I)
                {
                    TestFalse(TEXT("No duplicate or competing connection"),W::canLight(Mask,Day,I));
                    if(Day<3)
                        TestTrue(TEXT("A new dawn only opens remaining lines"),
                            W::canLight(Mask,Day+1,I)==((Mask&(1<<I))==0));
                }
            }
            if(Mask==W::All) ++Routes;
        }
    TestEqual(TEXT("Every order gets through"),Routes,6);
    TestTrue(TEXT("Invalid day, site and bit masks cannot advance the story"),
        !W::canLight(0,0,0) && !W::canLight(0,1,-1) && !W::canLight(0,1,3) &&
        !W::canLight(0,3,2) && !W::canLight(8,1,0) && !W::canLight(-1,1,0) &&
        !W::ready(0,0) && !W::ready(7,4) && !W::ready(8,1) && !W::ready(3,1));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylinePacing,"Lastwatch.Gameplay.Wayline.Pacing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWaylinePacing::RunTest(const FString&)
{
    namespace W=Watch::Wayline;
    float PreviousHealth=1.2f, PreviousSpacing=2.77f, PreviousTime=50.f;
    for(int Day=1;Day<=3;++Day)
    {
        int Mix=0, Prior=-99;
        bool Staggered=true;
        for(int Spawn=0;Spawn<96;++Spawn)
        {
            const int Enemy=W::kind(Day,Spawn);
            if(Enemy<0 || Enemy>2) return false;
            Mix|=1<<Enemy;
            if(Enemy==2)
            {
                Staggered&=Spawn>=5 && Spawn-Prior>=11;
                Prior=Spawn;
            }
        }
        TestTrue(TEXT("Prowlers precede wardens and all three threats appear"),Staggered && Mix==7);
        TestTrue(TEXT("A gradual increase stays within the clock and health snapshot ranges"),
            W::health(Day,1)>PreviousHealth && W::health(Day,10)*525.f<2048.f &&
            W::spacing(Day)<PreviousSpacing && W::spacing(Day)>=2.5f &&
            W::duration(Day)>PreviousTime && W::duration(Day)<60.f);
        TestTrue(TEXT("Co-op applies only one additive health adjustment"),
            FMath::IsNearlyEqual(W::health(Day,10)-W::health(Day,1),.9f,.0001f));
        PreviousHealth=W::health(Day,1);
        PreviousTime=W::duration(Day);
        PreviousSpacing=W::spacing(Day);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylineStories,"Lastwatch.Gameplay.Wayline.Voices",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWaylineStories::RunTest(const FString&)
{
    namespace W=Watch::Wayline;
    using Text=std::string_view;
    const auto Fits=[](Text S){return !S.empty() && S.size()<=115;};
    TestTrue(TEXT("Mercy's decision follows the party"),Fits(W::departure(1)) && Fits(W::departure(2)) &&
        Fits(W::departure(3)) && Text(W::departure(1))!=W::departure(2) && Text(W::departure(2))!=W::departure(3));
    for(unsigned Seed=1048;Seed<1052;++Seed)
    {
        const auto Next=W::nextSeed(Seed);
        bool Complete=Fits(W::arrival(Seed)) && Fits(W::reply(Seed)) &&
            Text(W::arrival(Seed)).find(W::outpost(Seed))!=Text::npos;
        bool HeardOrra=false;
        for(int Count=1;Count<=3;++Count)
        {
            const Text Dispatch=W::broadcast(Seed,Count);
            Complete&=Fits(Dispatch) && Dispatch!=W::broadcast(Next,Count);
            HeardOrra|=Dispatch.find("Orra")!=Text::npos;
        }
        for(int Source=0;Source<4;++Source) Complete&=Fits(W::rumor(Seed,Source));
        TestTrue(TEXT("A local rescue connects to Orra with a distinct arrival, three calls and an answer"),
            Complete && HeardOrra && Text(W::reply(Seed))!=W::reply(Next) &&
            Text(W::rumor(Seed,3))!=W::rumor(Next,3));
    }
    TestTrue(TEXT("No unseen entries for invalid progress"),
        Text(W::departure(0)).empty() && Text(W::broadcast(3,0)).empty() &&
        Text(W::broadcast(3,4)).empty() && Text(W::rumor(1,4)).empty() && Text(W::relay(3)).empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWaylineModels,"Lastwatch.Gameplay.Wayline.Art",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWaylineModels::RunTest(const FString&)
{
    Watch::Brush B;
    Watch::WaylineArt::site(B,-1,false);
    Watch::WaylineArt::site(B,3,true);
    TestTrue(TEXT("Ignore invalid relay locations"),B.pieces.empty());
    TSet<uint32> Colors;
    double Height[3]={};
    for(int I=0;I<3;++I)
    {
        int PriorLit=0;
        for(bool Active:{false,true})
        {
            const auto Begin=B.pieces.size();
            Watch::WaylineArt::site(B,I,Active);
            bool Clear=true;
            int Lit=0;
            double Top=0,Bottom=1;
            for(auto J=Begin;J<B.pieces.size();++J)
            {
                const auto& Part=B.pieces[J];
                Colors.Add(Part.rgb);
                if(Part.glow) ++Lit;
                Clear&=Part.sx>0 && Part.sy>0 && Part.sz>0;
                const FRotator Facing(Part.pitch,Part.yaw,Part.roll);
                for(int N=0;N<8;++N)
                {
                    const FVector Corner=FVector(Part.x,Part.y,Part.z)+Facing.RotateVector(
                        FVector(Part.sx*(N&1 ? .5:-.5),Part.sy*(N&2 ? .5:-.5),Part.sz*(N&4 ? .5:-.5)));
                    Clear&=!Corner.ContainsNaN() && Corner.SizeSquared2D()<.35*.35;
                    Top=FMath::Max(Top,Corner.Z);
                    Bottom=FMath::Min(Bottom,Corner.Z);
                }
            }
            TestTrue(FString::Printf(TEXT("Relay %d power %d remains inside the relic footprint"),I,int(Active)),
                Clear && Top>1.55 && Top<2.15 && Bottom<=0 && Bottom>-.03);
            TestTrue(TEXT("Turning the key visibly changes this mechanical signal"),
                Lit>PriorLit && B.pieces.size()-Begin>=70 && B.pieces.size()-Begin<=110);
            PriorLit=Lit;
            if(!Active) Height[I]=Top;
        }
    }
    TestTrue(TEXT("Three distinct silhouettes share a compact material palette"),
        Height[1]>Height[0]+.18 && Height[1]>Height[2]+.16 &&
        FMath::Abs(Height[0]-Height[2])>.025 && Colors.Num()<=12 && B.pieces.size()<=600);
    return true;
}
#endif
