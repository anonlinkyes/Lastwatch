#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "SurvivalScenarios.h"

namespace MercyStoryChecks
{
    constexpr Watch::Wild::Point Pump{Watch::Wild::Well.x,Watch::Wild::Well.y-1.8f};

    bool ReadsTheSame(const Watch::Match& Village,int User)
    {
        Watch::Match Visitor;
        const auto Bytes=Watch::encode(Village);
        if(Bytes.empty() || !Watch::decode(Bytes.data(),int(Bytes.size()),Visitor)) return false;
        const auto FromVillage=Village.hud(User);
        const auto FromVisitor=Visitor.hud(User);
        return FromVillage.notice==FromVisitor.notice && FromVillage.title==FromVisitor.title &&
            FromVillage.objective==FromVisitor.objective && FromVillage.prompt==FromVisitor.prompt;
    }

    void ChangeWatch(Watch::Match& Village)
    {
        Village.ready(0);
        Village.nightLeft=.01f;
        Village.tick(1.f/30.f);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRelicStoryTest,"Lastwatch.Gameplay.Town.RelicStory",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRelicStoryTest::RunTest(const FString&)
{
    using LastwatchTests::SurvivalDetail::useAt;
    namespace Story=Watch::Mercy;
    int Order[]={0,1,2};
    do
    {
        Watch::Match Village;
        Village.setValley(1048);
        Village.join(0);
        Village.join(1);
        for(int Step=0;Step<3;++Step)
        {
            useAt(Village,0,MercyStoryChecks::Pump);
            const auto Salt=Village.hud(0);
            const std::string Needs=std::to_string(3-Step)+(Step==2 ? " more relic." : " more relics.");
            TestTrue(TEXT("Every visit to the pump gives the current number of missing relics"),
                Salt.notice.find(Needs)!=std::string::npos);
            const char* Hint=!(Village.relics&1) ? "fences" : !(Village.relics&2) ? "lanes" : "hinge";
            TestTrue(TEXT("The search hint follows an unclaimed relic"),Salt.objective.find(Hint)!=std::string::npos);
            const auto Point=Village.map.relics[Order[Step]];
            useAt(Village,Step%2,{Point.x+1,Point.y});
            const auto StoryCard=Story::relic(Order[Step],Village.relics);
            const auto Notice=Village.hud(0).notice;
            const bool Last=Step==2;
            TestTrue(TEXT("Both players learn which relic was found and how many they have together"),
                Village.recovered()==Step+1 && Notice==Village.hud(1).notice &&
                Notice.find(StoryCard.label)!=std::string::npos &&
                Notice.find(std::to_string(Step+1)+" of 3")!=std::string::npos &&
                Notice.size()<=120 && MercyStoryChecks::ReadsTheSame(Village,1));
            TestTrue(TEXT("The shared message and a reread of the hinge reveal the connection only once all three are held"),
                (Notice.find("conduit")!=std::string::npos)==Last &&
                (std::string(Story::relic(2,Village.relics).text).find("conduit")!=std::string::npos)==Last);
        }
        useAt(Village,0,Watch::Wild::Stories[Story::Chair]);
        TestTrue(TEXT("Chair memories remain private after completing the village collection"),
            Village.players[0].memories==1 && !Village.players[1].memories &&
            Village.hud(0).notice!=Village.hud(1).notice && Village.relics==7);
    }
    while(std::next_permutation(Order,Order+3));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchDawnStoryTest,"Lastwatch.Gameplay.Town.DawnStory",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchDawnStoryTest::RunTest(const FString&)
{
    using LastwatchTests::SurvivalDetail::useAt;
    using Watch::Action;
    using Watch::Phase;
    constexpr Action Decisions[]={Action::Share,Action::Reserve,Action::Demand};
    for(int Path=0;Path<3;++Path)
    {
        for(bool Wait:{false,true})
        {
            Watch::Match Village;
            Village.setValley(1048u+Path);
            Village.join(0);
            const auto DrawWater=[&]()
            {
                for(const auto Point:Village.map.relics) useAt(Village,0,{Point.x+1,Point.y});
                useAt(Village,0,MercyStoryChecks::Pump);
                Village.act(0,Decisions[Path]);
            };
            if(!Wait) DrawWater();
            for(int Night=1;Night<=2;++Night)
            {
                const int Timber=Village.wood;
                MercyStoryChecks::ChangeWatch(Village);
                const auto Dawn=Village.hud(0);
                TestTrue(TEXT("Morning news matches the remaining nights and actual repairs supplied"),
                    Village.phase==Phase::Day && Village.day==Night+1 && Village.wood==Timber+2 &&
                    Dawn.notice.find(Night==1 ? "Two nights" : "One more night")!=std::string::npos &&
                    Dawn.notice.size()<=110 && MercyStoryChecks::ReadsTheSame(Village,0));
                if(!Wait)
                    TestTrue(TEXT("An early decision leaves the current defense goal"),
                        Dawn.objective.find(Night==1 ? "Two nights" : "one last night")!=std::string::npos);
            }
            MercyStoryChecks::ChangeWatch(Village);
            if(Wait)
            {
                TestTrue(TEXT("A quiet third dawn leaves time and a clue for the missing relics"),
                    Village.epilogue && Village.phase==Phase::Day &&
                    Village.hud(0).notice.find("Mercy held")!=std::string::npos &&
                    Village.hud(0).objective.find("fences")!=std::string::npos);
                DrawWater();
            }
            const auto Ending=Village.hud(0);
            const auto Outcome=Watch::Mercy::outcome(Path+1);
            TestTrue(TEXT("Early and late votes carry the full ending to the player"),
                Village.phase==Phase::Won && Ending.title==Outcome.title &&
                Ending.objective==Outcome.notice && Ending.notice==Outcome.text &&
                !Ending.notice.empty() && Ending.notice.size()<=170 && MercyStoryChecks::ReadsTheSame(Village,0));
            Village.restart(0);
            TestTrue(TEXT("Restart clears the old story without losing the valley"),
                Village.seed==1048u+Path && Village.day==1 && !Village.choice && !Village.relics &&
                Village.hud(0).notice.empty());
        }
    }
    return true;
}
#endif
