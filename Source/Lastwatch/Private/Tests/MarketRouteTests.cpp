// Also compiles as a standalone C++17 test with LASTWATCH_ROUTE_STANDALONE.
#if defined(LASTWATCH_ROUTE_STANDALONE)
#include <cstdio>
#else
#include "CoreMinimal.h"
#endif

#if defined(LASTWATCH_ROUTE_STANDALONE) || WITH_DEV_AUTOMATION_TESTS
#include "../../Valley.h"

namespace MarketRouteChecks
{
    using namespace Watch;
    using Market::XY;
    struct Defender { bool active; int hp; float x,y,crouch; };

    static XY counterPoint(int lot)
    {
        XY p=Market::frame(lot).world(lot<Market::Count ? -.31f:3.11f,lot<Market::Count ? .1f:0.f);
        Market::separate(p.x,p.y);
        return p;
    }

    // A long initial memory isolates navigation from hearing range. It
    // is replaced by ordinary sight memory on the first clear glimpse.
    static bool journey(const Wild::Layout& map,XY from,int destination)
    {
        const bool home=destination<0;
        const XY target=home ? XY{}:counterPoint(destination);
        Defender people[]={{!home,100,target.x,target.y,0.f}};
        Wild::Mind mind;
        if(!home)
        {
            mind.lead={target.x,target.y};
            mind.memory=90.f;
        }
        auto east=[](XY p){return Market::Route::entrance(p).x>=10.f;};
        const bool breach=east(from)!=east(target);
        bool broke=false;
        int lane=1,gates[3]{60,60,60};
        for(int i=0;i<1800;++i)
        {
            XY old=from;
            const auto action=Wild::step(mind,from.x,from.y,lane,gates,people,1.f/30.f,2.45f,1.18f,&map);
            if(Market::obstructed(old,from) || Market::Route::squared(old,from)>.083f*.083f) return false;
            if(east(old)!=east(from) && (!broke || std::abs(from.y)>8.52f)) return false;
            if(action.gate>=0)
            {
                if(!breach || broke || action.gate!=lane || std::abs(from.x-10.f)>1.15f ||
                   std::abs(from.y-Wild::Detail::road(lane))>=2.52f) return false;
                broke=true;
                gates[lane]=0;
            }
            if(action.player>=0 || action.core)
            {
                if(home!=action.core || breach!=broke) return false;
                return home || destination>=Market::Count || Market::support(from.x,from.y).room==destination;
            }
        }
        return false;
    }

    static bool visit(int lot)
    {
        const auto map=Wild::layout(1048);
        return journey(map,{-14.f,0.f},lot) && journey(map,{23.5f,-2.f},lot) &&
               journey(map,counterPoint(lot),-1);
    }

    static bool blindCorner()
    {
        const auto map=Wild::layout(1048);
        const XY shop=counterPoint(Market::Grain);
        auto outside=Market::frame(Market::Grain).world(.2f,-3.1f);
        Wild::Mind mind;
        int lane=1,gates[3]{};
        Defender people[]={{true,100,shop.x,shop.y,0.f}};
        const auto contact=Wild::step(mind,outside.x,outside.y,lane,gates,people,.02f,2.45f,4.f,&map);
        if(contact.player!=-1 || mind.memory>0) return false;
        if(!Wild::hear(mind,outside.x,outside.y,shop.x,shop.y,35.f)) return false;
        for(int i=0;i<480;++i)
        {
            const auto d=Wild::step(mind,outside.x,outside.y,lane,gates,people,1.f/30.f,2.45f,1.18f,&map);
            if(d.player==0) return Market::support(outside.x,outside.y).room==Market::Grain;
        }
        return false;
    }

    static bool stalls()
    {
        const auto map=Wild::layout(1048);
        return journey(map,counterPoint(Market::Herbarium),Market::index(Market::Wheelwright)) &&
               journey(map,counterPoint(Market::Kiln),Market::Inn) &&
               journey(map,counterPoint(Market::Inn),Market::Kiln);
    }
}

#if defined(LASTWATCH_ROUTE_STANDALONE)
int main()
{
    int failed=0;
    for(int i=0;i<Watch::Market::Places;++i)
        if(!MarketRouteChecks::visit(i)) { ++failed; std::printf("FAIL %s\n",Watch::Market::place(i).Name); }
    const bool blind=MarketRouteChecks::blindCorner(),detours=MarketRouteChecks::stalls();
    std::printf("Market routes: %d/%d places, blind corner %d, detours %d\n",
                Watch::Market::Places-failed,Watch::Market::Places,int(blind),int(detours));
    return failed || !blind || !detours;
}
#else
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMarketRouteTest,"Lastwatch.Gameplay.Workshop.MarketRoutes",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMarketRouteTest::RunTest(const FString&)
{
    for(int i=0;i<Watch::Market::Places;++i)
        TestTrue(FString::Printf(TEXT("Both banks and return from shop %d"),i),MarketRouteChecks::visit(i));
    TestTrue(TEXT("A wall masks the defender until pursuit follows the sound through the door"),
             MarketRouteChecks::blindCorner());
    TestTrue(TEXT("Counter detour and two-sided gates at the kiln and inn"),MarketRouteChecks::stalls());
    return true;
}
#endif
#endif
