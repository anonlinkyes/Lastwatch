#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../SixArt.h"
#include "../../SixTicketStory.h"
#include "../../Dawn.h"
#include "../../WatchPacket.h"
#include <algorithm>
#include <cstring>

namespace SixStoryChecks
{
    namespace Story=Watch::Mercy;
    namespace Ticket=Watch::SixTicket;
    using Watch::Match;
    using Watch::Six::visible;

    static void inspect(Match& town,int slot,int site)
    {
        auto& p=town.players[slot];
        const auto at=Watch::Wild::Stories[site];
        p.x=at.x;
        p.y=at.y+(at.y>0 ? -1.2f:1.2f);
        town.use(slot);
    }

    static bool replicated(const Match& town)
    {
        const auto bytes=Watch::encode(town);
        Match guest;
        if(bytes.empty() || !Watch::decode(bytes.data(),int(bytes.size()),guest)) return false;
        for(int i=0;i<Watch::PlayerCount;++i)
            if(town.players[i].memories!=guest.players[i].memories ||
               visible(town,i)!=visible(guest,i) || Ticket::earned(town,i)!=Ticket::earned(guest,i) ||
               Ticket::equipped(town,i)!=Ticket::equipped(guest,i)) return false;
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSixFinds,"Lastwatch.Gameplay.Six.Finds",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSixFinds::RunTest(const FString&)
{
    using namespace SixStoryChecks;
    int order[]={Story::Chair,Story::Dispatch,Story::Case,Story::Radio};
    int finished=0;
    do
    {
        for(unsigned seed=1048;seed<1052;++seed)
        {
            Match town;
            town.setValley(seed);
            town.join(0);
            const auto& me=town.players[0];
            for(int i=0;i<Story::SiteCount;++i)
            {
                inspect(town,0,order[i]);
                const auto message=town.hud(0).notice;
                const bool last=i+1==Story::SiteCount;
                if(visible(town,0)!=last || Ticket::equipped(town,0)!=last ||
                   (Ticket::inscription(town,0)!=nullptr)!=last || (message.find("above gate C")!=std::string::npos)!=last ||
                   (last && message!=Story::reveal(Story::All).notice) ||
                   me.slate.upgrades || me.song || me.letters || town.relics || !replicated(town))
                {
                    AddError(TEXT("Only the last personal memory should direct this keeper to Car Six"));
                    return false;
                }
            }
            // Reading the radio after another last site always repeats the
            // reply. The card remains available when that notice fades.
            inspect(town,0,Story::Radio);
            if(town.hud(0).notice!=Story::reveal(Story::All).notice || !visible(town,0) ||
               !std::strstr(Story::site(Story::Radio,me.memories).text,"three, then two"))
            {
                AddError(TEXT("Radio replay lost Annie's signal"));
                return false;
            }
            ++finished;
        }
    } while(std::next_permutation(order,order+Story::SiteCount));
    TestEqual(TEXT("Every order in all four landscapes"),finished,96);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSixCompany,"Lastwatch.Gameplay.Six.Company",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSixCompany::RunTest(const FString&)
{
    using namespace SixStoryChecks;
    Match town;
    town.join(0);
    town.players[0].memories=Story::All;
    TestFalse(TEXT("No carriage or ticket in classic waves"),visible(town,0) || Ticket::earned(town,0));
    town=Match{};
    town.setValley(1048);
    town.join(0);
    town.join(1);
    inspect(town,0,Story::Dispatch);
    inspect(town,0,Story::Case);
    inspect(town,1,Story::Chair);
    inspect(town,1,Story::Radio);
    town.players[1].song=Watch::JoSong::Learned;
    TestTrue(TEXT("Splitting four clues or learning Jo's song cannot unlock the signal"),
        !visible(town,0) && !visible(town,1) && replicated(town));
    inspect(town,1,Story::Dispatch);
    inspect(town,1,Story::Case);
    town.join(2);
    TestTrue(TEXT("The guest sees Car Six independently of the host and a late arrival"),
        !visible(town,0) && visible(town,1) && !visible(town,2) && replicated(town));
    town.ready(0);
    town.ready(1);
    TestTrue(TEXT("The signal stays with its keeper through dusk"),
        town.phase==Watch::Phase::Night && !visible(town,0) && visible(town,1) && replicated(town));
    town.leave(1);
    TestTrue(TEXT("Vacant and invalid slots see nothing"),
        !visible(town,1) && !visible(town,-1) && !visible(town,Watch::PlayerCount) &&
        !Ticket::earned(town,1) && !Ticket::equipped(town,-1) && !Ticket::equipped(town,Watch::PlayerCount));
    TestTrue(TEXT("A new guest cannot inherit another keeper's discoveries"),
        town.join(1) && !visible(town,1) && !Ticket::earned(town,1) && replicated(town));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSixCrossing,"Lastwatch.Gameplay.Six.Crossing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSixCrossing::RunTest(const FString&)
{
    using namespace SixStoryChecks;
    namespace Save=Watch::Dawn;
    for(int mask=0;mask<=Story::All;++mask)
    {
        Match town;
        town.setValley(1048);
        town.join(0);
        for(int site=0;site<Story::SiteCount;++site)
            if(mask&(1<<site)) inspect(town,0,site);
        town.ready(0);
        town.nightLeft=.001f;
        town.tick(.02f);
        const auto bytes=Save::encode(town,1);
        Match dawn;
        if(bytes.empty() || Save::decode(bytes.data(),bytes.size(),dawn).state!=Save::Status::Ready ||
           dawn.day!=2 || dawn.players[0].memories!=mask || visible(dawn,0)!=(mask==Story::All) ||
           Ticket::equipped(dawn,0)!=(mask==Story::All))
        {
            AddError(TEXT("A dawn in memory must preserve exactly the original discoveries"));
            return false;
        }
        dawn.day=3;
        dawn.phase=Watch::Phase::Won;
        dawn.relics=7;
        dawn.choice=1;
        dawn.epilogue=true;
        dawn.ready(0);
        if(!dawn.wayline || visible(dawn,0) || dawn.players[0].memories!=mask || !replicated(dawn))
        {
            AddError(TEXT("The radio card travels to the outpost. The carriage stays in Orra above Mercy."));
            return false;
        }
        const auto away=Save::encode(dawn,2);
        Match restored;
        if(away.empty() || Save::decode(away.data(),away.size(),restored).state!=Save::Status::Ready ||
           !restored.wayline || visible(restored,0) || Ticket::equipped(restored,0)!=(mask==Story::All) ||
           (Ticket::inscription(restored,0)!=nullptr)!=(mask==Story::All))
        {
            AddError(TEXT("The keepsake and Hal's note must still match the individual record at an outpost dawn"));
            return false;
        }
        dawn.phase=Watch::Phase::Won;
        dawn.restart(0);
        if(dawn.wayline || dawn.players[0].memories || visible(dawn,0) || Ticket::earned(dawn,0))
        {
            AddError(TEXT("A fresh watch inherited a personal memory"));
            return false;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSixTicketStory,"Lastwatch.Gameplay.Six.TicketStory",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchSixTicketStory::RunTest(const FString&)
{
    using namespace SixStoryChecks;
    Match town;
    town.setValley(1051);
    constexpr int guest=Watch::PlayerCount-1;
    town.join(0);
    town.join(guest);
    const auto& p=town.players[guest];
    const auto original=p;
    for(int site:{Story::Radio,Story::Case,Story::Chair}) inspect(town,guest,site);
    TestTrue(TEXT("No brass after seeing the paper ticket and the radio"),
        !Ticket::earned(town,guest) && !Ticket::inscription(town,guest) && replicated(town));
    inspect(town,guest,Story::Dispatch);
    const char* note=Ticket::inscription(town,guest);
    TestTrue(TEXT("The guest's mark echoes Hal's knock"),note && std::strstr(note,"Three, then two") &&
        Ticket::equipped(town,guest) && !Ticket::earned(town,0) && !Ticket::inscription(town,0) && replicated(town));
    TestTrue(TEXT("The keepsake grants no gear, ammunition, charges or combat advantage"),
        p.owned==original.owned && p.ammo==original.ammo && p.charges==original.charges &&
        p.shotDamage()==original.shotDamage() && p.shotDelay()==original.shotDelay() &&
        p.reloadSeconds()==original.reloadSeconds() && p.magic.energy==original.magic.energy && p.xp==original.xp);
    for(int next:{12,0})
    {
        TestTrue(TEXT("Swap normally"),town.swap(guest));
        for(int tick=0;tick<24;++tick)
        {
            town.tick(1.f/60);
            if(!Ticket::earned(town,guest) || Ticket::equipped(town,guest)!=(p.weapon==0) ||
               Ticket::earned(town,0) || !replicated(town))
            {
                AddError(TEXT("The remote ticket must follow the actual weapon throughout a swap"));
                return false;
            }
        }
        TestTrue(TEXT("Changing weapon does not erase the note"),
            p.weapon==next && !p.switching && Ticket::inscription(town,guest));
    }
    town.phase=Watch::Phase::Won;
    town.day=3;
    town.choice=1;
    town.relics=7;
    town.epilogue=true;
    town.ready(0);
    town.ready(guest);
    TestTrue(TEXT("Only the guest's rifle carries the ticket beyond Mercy"),
        town.wayline && Ticket::equipped(town,guest) && !Ticket::earned(town,0) && !visible(town,guest) && replicated(town));
    return true;
}
#endif
