#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FieldAdvice.h"
#include "../../WatchKeys.h"

namespace FieldAdviceChecks
{
    namespace Advice=Watch::FieldAdvice;
    using Watch::Match;
    using Watch::Phase;

    static bool contains(const std::string& text,const char* word)
    {
        return text.find(word)!=std::string::npos;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAdviceMenu,"Lastwatch.Gameplay.Advice.Menu",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAdviceMenu::RunTest(const FString&)
{
    using namespace FieldAdviceChecks;
    Match town;
    town.seed=1048;
    auto& me=town.players[0];
    me.active=true;
    const auto solo=[&](){ return Advice::menu(town,0,true,false); };
    const auto lobby=[&](){ return Advice::menu(town,0,false,false); };
    TestTrue(TEXT("Standalone time is paused"),contains(solo().text,"paused") && !solo().alert);
    TestTrue(TEXT("A host alone is still live"),contains(lobby().text,"Live") && !contains(lobby().text,"paused"));
    TestTrue(TEXT("No strip without a keeper"),Advice::menu(town,-1,false,false).text.empty() &&
        Advice::menu(town,Watch::PlayerCount,false,false).text.empty() && Advice::menu(town,1,false,false).text.empty());
    town.players[1].active=true;
    town.players[1].ready=true;
    TestTrue(TEXT("Dusk takes a strict majority"),contains(lobby().text,"1 of 2 needed"));
    town.recall=true;
    TestTrue(TEXT("Recall warns an open page"),lobby().alert && contains(lobby().text,"Called home"));
    town.recall=false;
    town.phase=Phase::Night;
    town.nightLeft=39.31f;
    town.core=81;
    me.hp=41;
    const auto live=lobby();
    TestTrue(TEXT("Night clock and local danger replace votes"),live.alert && contains(live.text,"Night 1") &&
        contains(live.text,"40 s to dawn") && contains(live.text,"Beacon 81%") &&
        contains(live.text,"41 HP") && !contains(live.text,"votes"));
    TestTrue(TEXT("Night strip fits the 720p menu margin"),live.text.size()<=84 && solo().text.size()<=84);
    TestTrue(TEXT("Solo night is paused"),!solo().alert && contains(solo().text,"paused") && contains(solo().text,"40 s"));
    TestTrue(TEXT("Hidden stays hidden at the change of watch"),Advice::menu(town,0,false,true).text.empty() &&
        Advice::menu(town,0,true,true).text.empty());
    me.down=1.7f;
    town.core=100;
    TestTrue(TEXT("Recovery and not the host health"),contains(lobby().text,"Down   2 s") && !contains(lobby().text,"HP"));
    TestTrue(TEXT("Three-digit beacon and recovery timer fit the same strip"),lobby().text.size()<=84 && solo().text.size()<=84);
    town.seed=0;
    town.pending=3;
    TestTrue(TEXT("Waves have no countdown"),!contains(lobby().text,"to dawn") && contains(lobby().text,"3 foes"));
    town.seed=1048;
    town.phase=Phase::Day;
    town.wayline=true;
    TestTrue(TEXT("Outpost before first signal"),contains(lobby().text,"Day 4") &&
        contains(lobby().text,"relay") && !contains(lobby().text,"votes"));
    town.phase=Phase::Lost;
    TestTrue(TEXT("No running clock after defeat"),lobby().text.empty());
    town.phase=Phase::Won;
    TestTrue(TEXT("No running clock after victory"),solo().text.empty());

    TestFalse(TEXT("Bench is free at rest"),Advice::betweenActions(me));
    for(float* timer:{&me.switching,&me.castLock,&me.cooldown,&me.reload})
    {
        *timer=.01f;
        TestTrue(TEXT("Every blocking bench timer freezes in solo"),Advice::betweenActions(me));
        *timer=0;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAdviceDefense,"Lastwatch.Gameplay.Advice.Defense",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAdviceDefense::RunTest(const FString&)
{
    using namespace FieldAdviceChecks;
    using Advice::Work;
    Match town;
    town.seed=1048;
    auto& p=town.players[0];
    p.active=true;
    p.talked=1;
    p.charges=8;
    p.x=1.7f;
    const auto next=[&](){return Advice::defenses(town,p);};
    TestTrue(TEXT("Free charges at the beacon never displace the harvest"),!p.slate.upgrades && next().work==Work::Harvest);

    town.ripe=false;
    town.wood=6;
    p.x=9.f;
    p.y=4.f;
    for(int lane:{2,1,0})
    {
        const auto step=next();
        TestTrue(TEXT("Guide through each opening, nearest first"),step.work==Work::Barricade &&
            step.lane==lane && step.open==lane+1);
        town.gates[lane]=60;
        town.wood-=2;
        p.y=(lane-1)*6.f;
    }
    TestTrue(TEXT("Dusk when all three barricades stand"),next().work==Work::Dusk && !next().open);
    FWatchKeys bindings;
    TestTrue(TEXT("The adjacent gate still uses the remapped action"),bindings.Rebind(int32(EWatchKey::Use),EKeys::F));
    TestTrue(TEXT("Gate A needs a resource"),town.pennyGate(0)==0 && Advice::shortForReinforcement(town,0));
    town.stores.iron=1;
    const auto plate=bindings.Format(town.hud(0).prompt);
    TestTrue(TEXT("A spare plate preserves the active use key and price"),!Advice::shortForReinforcement(town,0) &&
        plate.StartsWith(bindings.Short(EWatchKey::Use)+TEXT(" ")) && plate.Contains(TEXT("1 iron")));
    town.stores.iron=0;
    town.wood=2;
    const auto reinforce=bindings.Format(town.hud(0).prompt);
    TestTrue(TEXT("Reinforcing with wood also keeps the binding"),!Advice::shortForReinforcement(town,0) &&
        reinforce.StartsWith(bindings.Short(EWatchKey::Use)+TEXT(" ")) && reinforce.Contains(TEXT("2 timber")));
    for(int hp:{0,1,60,119,120}) for(int iron:{0,1,2}) for(int timber:{0,1,2,6})
    {
        town.gates[0]=hp;
        town.stores.iron=iron;
        town.wood=timber;
        const bool shortfall=Advice::shortForReinforcement(town,0);
        if(shortfall!=(hp>0 && hp<120 && iron==0 && timber<2))
        {
            AddError(TEXT("Keep an affordable, full or unbuilt gate's local action intact"));
            return false;
        }
    }
    town.stores.iron=0;
    TestFalse(TEXT("No reinforcement warning off site"),Advice::shortForReinforcement(town,-1) ||
        Advice::shortForReinforcement(town,3));
    for(int mask=0;mask<8;++mask) for(int timber=0;timber<=3;++timber)
    {
        town.wood=timber;
        for(int lane=0;lane<3;++lane) town.gates[lane]=(mask&(1<<lane)) ? 3:0;
        const auto hint=next();
        const bool build=timber>=2 && mask!=7;
        if(build ? hint.work!=Work::Barricade || hint.lane<0 || hint.lane>=3 || town.gates[hint.lane] :
            hint.work!=Work::Dusk || hint.lane!=-1 || (hint.open==0)!=(mask==7))
        {
            AddError(TEXT("A standing gate and unaffordable building must never receive construction bearings"));
            return false;
        }
    }
    p.x=22;
    town.mail=Watch::MailRun::Offered;
    TestTrue(TEXT("Past the gates, leave room for relics"),next().work==Work::Other && !Advice::leadMail(town,p,false));
    TestTrue(TEXT("The box is still a prompt"),Advice::leadMail(town,p,true));
    town.mail=Watch::MailRun::First;
    TestTrue(TEXT("An accepted round has a route"),Advice::leadMail(town,p,false));
    town.mail=Watch::MailRun::Delivered;
    TestFalse(TEXT("A completed round leaves relics visible"),Advice::leadMail(town,p,false));
    town.mail=Watch::MailRun::Return;
    town.gates[0]=0;
    p.ready=true;
    TestTrue(TEXT("Ready keepers see vote instead"),next().work==Work::Other && !Advice::leadMail(town,p,false));
    p.ready=false;
    town.wayline=true;
    TestTrue(TEXT("A new outpost has its own priorities"),next().work==Work::Other && !Advice::leadMail(town,p,true));
    town.wayline=false;
    town.phase=Phase::Night;
    TestTrue(TEXT("No optional directions during an attack"),next().work==Work::Other && !Advice::leadMail(town,p,true));

    TestFalse(TEXT("Do not hide dusk keys for an untrained school"),Advice::canTeachPenny(p));
    for(int& mark:p.practice.marks)
    {
        mark=Watch::SpellPractice::Needed;
        TestTrue(TEXT("All schools can introduce a gate penny"),Advice::canTeachPenny(p));
        mark=0;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAdviceRailway,"Lastwatch.Gameplay.Advice.Railway",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAdviceRailway::RunTest(const FString&)
{
    using namespace FieldAdviceChecks;
    namespace Story=Watch::Mercy;
    Match town;
    town.seed=1048;
    auto& p=town.players[0];
    p.active=true;
    town.players[1].active=true;
    town.players[1].memories=Story::All;
    const char* locations[]={"Chair","Log","Suitcase","Radio"};
    for(int mask=0;mask<=Story::All;++mask)
    {
        p.memories=mask;
        const auto line=Advice::railway(mask);
        int known=0;
        int leads=0;
        for(int i=0;i<Story::SiteCount;++i)
        {
            const auto point=Watch::Wild::Stories[i];
            p.x=point.x;
            p.y=point.y;
            const bool read=(mask&(1<<i))!=0;
            known+=read;
            const bool hint=contains(line,locations[i]);
            leads+=hint;
            if((hint && read) || Advice::revisit(town,p)!=(read ? i:-1))
            {
                AddError(TEXT("Only discovered objects show a lead, always for a missing object"));
                return false;
            }
        }
        const bool all=mask==Story::All;
        TestTrue(TEXT("One personal lead in any order, no reunion spoiler"),leads==int(!all) &&
            contains(line,"above gate C")==all && !contains(line,"Annie") &&
            line.find(std::to_string(known)+"/4")!=std::string::npos && line.size()<=48);
    }
    p.song=Watch::JoSong::Stranger;
    for(int index:{Story::Chair,Story::Radio})
    {
        const char* verb=Advice::replay(p,index);
        TestTrue(TEXT("Jo cannot wrap the short prompt during the reunion"),verb &&
            std::string(verb).size()<25 && !contains(verb,"Jo"));
    }
    p.link=Watch::FerryLink::Asked;
    p.letters=Watch::Letters::All;
    TestTrue(TEXT("Preserve Kit's existing tape action"),!Advice::replay(p,Story::Radio));
    town.wayline=true;
    TestTrue(TEXT("Memory sites are in Mercy"),Advice::revisit(town,p)<0);
    return true;
}
#endif
