#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FerryLink.h"
#include "../../WatchPacket.h"
#include "SurvivalScenarios.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRedCoatStory,"Lastwatch.Gameplay.Ferry.Link",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRedCoatStory::RunTest(const FString&)
{
    namespace Thread=Watch::FerryLink;
    namespace Notes=Watch::Letters;
    bool Sequence=true,Integrity=true;
    for (int Stage=-1;Stage<=7;++Stage)
        for (int Marks=0;Marks<=Notes::All;++Marks)
            for (int Memories=0;Memories<=Watch::Mercy::All;++Memories)
            {
                const bool Possible=Stage>=0 && Stage<=6 && (!Stage || Marks==15) &&
                    (Stage<2 || (Memories&8));
                Integrity &= Thread::valid(Stage,Marks,Memories)==Possible;
            }
    TestTrue(TEXT("Three-bit state rejects impossible letters and radio stages"),Integrity &&
        !Thread::valid(0,16,0) && !Thread::valid(0,0,16) && !Thread::valid(0,-1,0));

    int Order[]={0,1,2,3};
    do
    {
        for (int RadioFirst=0;RadioFirst<2;++RadioFirst)
        {
            int Stage=Thread::Unfound;
            int Marks=0,Memories=RadioFirst ? Thread::RadioBit : 0;
            for (int I:Order)
            {
                Sequence &= !Thread::ask(Stage,Marks) && !Thread::listen(Stage,Memories) &&
                            !Thread::choose(Stage,true) && !Thread::prompt(Stage,Marks,false);
                Sequence &= Notes::inspect(Marks,I);
            }
            Sequence &= Thread::prompt(Stage,Marks,false) && Thread::ask(Stage,Marks) &&
                        !Thread::ask(Stage,Marks) && Thread::prompt(Stage,Marks,true);
            if (!RadioFirst)
            {
                Sequence &= !Thread::listen(Stage,Memories) && Stage==Thread::Asked;
                Watch::Mercy::inspect(Memories,Watch::Mercy::Radio);
            }
            Sequence &= Thread::listen(Stage,Memories) && Stage==Thread::Heard &&
                        !Thread::listen(Stage,Memories) && !Thread::prompt(Stage,Marks,true);
            for (bool Lend : {false,true})
            {
                int Copy=Stage;
                Sequence &= Thread::choose(Copy,Lend) && !Thread::choose(Copy,!Lend) &&
                    !Thread::prompt(Copy,Marks,false) && Copy==(Lend ? Thread::Lent : Thread::Kept);
            }
        }
    } while(std::next_permutation(Order,Order+4));
    TestTrue(TEXT("Every letter order and either radio order lead to one explicit personal decision"),Sequence);
    bool Readable=true;
    for (int Stage=Thread::Asked;Stage<=Thread::MendUsed;++Stage)
        for (int Choice=0;Choice<=3;++Choice)
        {
            const auto Card=Thread::entry(Stage,Choice);
            Readable &= Card.title[0] && Card.text[0] && Card.notice[0] && Thread::next(Stage)[0] &&
                        std::string(Card.text).size()<240 && std::string(Card.notice).size()<100;
        }
    TestTrue(TEXT("Each branch has a compact notice and journal entry"),Readable);
    TestTrue(TEXT("The four margins preserve earlier evidence without revealing the next chapter"),
        Thread::margin(1,Thread::Asked)==Thread::Asked && !Thread::margin(2,Thread::Asked) &&
        Thread::margin(2,Thread::Lent)==Thread::Heard && Thread::margin(0,Thread::FrostUsed)==Thread::Lent &&
        Thread::margin(0,Thread::MendUsed)==Thread::Kept && !Thread::margin(3,Thread::Kept) &&
        Thread::margin(3,Thread::MendUsed)==Thread::MendUsed && !Thread::margin(4,Thread::MendUsed));
    TSet<FString> Epilogues;
    for (int Choice=0;Choice<=3;++Choice)
    {
        const auto Note=Thread::entry(Thread::FrostUsed,Choice);
        Epilogues.Add(FString(UTF8_TO_TCHAR(Note.text)));
    }
    TestEqual(TEXT("The final diary page responds to how the water was allocated"),Epilogues.Num(),4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRedCoatAid,"Lastwatch.Gameplay.Ferry.LinkAid",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRedCoatAid::RunTest(const FString&)
{
    namespace Thread=Watch::FerryLink;
    Watch::Enemy Foes[6];
    for (auto& E:Foes)
    {
        E.alive=true;
        E.x=7;
        E.y=-2;
    }
    int Link=Thread::Heard;
    TestFalse(TEXT("Hearing the tape alone grants no effect"),Thread::frost(Link,Foes,7,-2));
    Thread::choose(Link,true);
    Foes[0].alive=false;
    Foes[1].burn=2;
    Foes[2].chill=.7f;
    Foes[3].x=12.01f;
    Foes[4].hp=0;
    Foes[5].x=18;
    TestTrue(TEXT("No new target, no spend"),!Thread::frost(Link,Foes,7,-2) && Link==Thread::Lent);
    Foes[5].x=10;
    Foes[5].y=2;
    TestTrue(TEXT("A new target at five metres gets the full chill, preserving other statuses"),
        Thread::frost(Link,Foes,7,-2) && Link==Thread::FrostUsed && Foes[5].chill==3.5f &&
        !Foes[0].chill && !Foes[1].chill && Foes[1].burn==2 && Foes[2].chill==.7f &&
        !Foes[3].chill && !Foes[4].chill);
    Foes[3].x=7;
    TestFalse(TEXT("Broken link cannot ring again"),Thread::frost(Link,Foes,7,-2));

    for (int Choice=0;Choice<=3;++Choice)
    {
        const float Radius=Watch::Resonance::passive(3,Choice).radius;
        Watch::Player Watchers[6];
        for (auto& P:Watchers)
        {
            P.active=true;
            P.x=P.y=0;
        }
        Watchers[2].hp=0;
        Watchers[3].hp=63;
        Watchers[3].active=false;
        Watchers[4].hp=2;
        Watchers[4].down=3;
        Watchers[5].hp=32;
        Watchers[5].x=Radius+.0125f;
        Link=Thread::Kept;
        TestTrue(TEXT("An empty ward keeps the brass intact"),
            !Thread::mend(Link,Watchers,0,0,Radius) && Link==Thread::Kept);
        Watchers[0].hp=18;
        Watchers[1].hp=89;
        Watchers[1].x=-Radius;
        TestTrue(TEXT("The whole ward heals once using the current well radius, with no resurrection"),
            Thread::mend(Link,Watchers,0,0,Radius) && Link==Thread::MendUsed &&
            Watchers[0].hp==46 && Watchers[1].hp==100 && !Watchers[2].hp && Watchers[3].hp==63 &&
            Watchers[4].hp==2 && Watchers[5].hp==32 && !Thread::mend(Link,Watchers,0,0,Radius));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRedCoatRoute,"Lastwatch.Gameplay.Ferry.LinkRoute",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRedCoatRoute::RunTest(const FString&)
{
    namespace Thread=Watch::FerryLink;
    using Watch::Action;
    for (unsigned Seed : {1048u,1049u,1050u,1051u})
    {
        Watch::Match Village;
        Village.setValley(Seed);
        Village.join(0);
        auto& Local=Village.players[0];
        const auto Walk=[&](float X,float Y){return LastwatchTests::SurvivalDetail::walk(Village,0,X,Y);};
        const auto Use=[&](){Village.act(0,Action::Use);};
        const auto Find=[&](int Item,float X,float Y)
        {
            if (!Walk(X,Y)) return false;
            Use();
            return (Local.letters&(1<<Item))!=0;
        };
        const auto* Marks=Village.map.decor;
        // Travel on foot to each prop, returning along the open middle lane
        // so the well, beacon, chair and outer relics never block a turn.
        const bool Found=Walk(1.7f,1.76f) && Walk(-3.56f,1.76f) &&
            Find(0,Marks[4].x+1.05f,Marks[4].y) && Walk(-3.56f,1.76f) && Walk(1.7f,1.76f) &&
            Walk(1.7f,-8.7f) && Find(1,Marks[1].x,Marks[1].y+1.f) &&
            Walk(1.7f,-8.7f) && Walk(1.7f,0) && Walk(Marks[2].x,0) &&
            Find(2,Marks[2].x,Marks[2].y+1.f) && Walk(Marks[2].x,0) &&
            Walk(30.5f,0) && Walk(30.5f,8.78f) && Find(3,Marks[7].x,Marks[7].y-1.f) &&
            Walk(30.5f,8.78f) && Walk(30.5f,0) && Walk(2.1f,0) && Walk(2.1f,-3.2f);
        if (!TestTrue(TEXT("Reach all four letters and Mira on foot in each landscape"),Found)) return false;
        Village.act(0,Action::KeepLink);
        Use();
        TestTrue(TEXT("The first visit preserves the charge gift and no choice is available"),
            Local.letters==15 && Local.link==0 && Local.charges==8 && !Village.canChooseLink(0));
        Use();
        TestTrue(TEXT("Mira asks about Kit once and gives no second gift"),Local.link==Thread::Asked &&
            Local.charges==8 && !Local.slate.upgrades && Village.hud(0).notice.find("Kit")!=std::string::npos);
        if (!TestTrue(TEXT("Approach the radio"),Walk(2.1f,0) && Walk(6.85f,0) && Walk(6.85f,1.7f))) return false;
        Use();
        TestTrue(TEXT("Annie's original transmission plays first"),Local.memories==Thread::RadioBit &&
            Local.link==Thread::Asked && Village.hud(0).prompt.find("tape")!=std::string::npos);
        Use();
        Village.act(0,Action::LendLink);
        TestTrue(TEXT("Choosing from the radio is rejected"),Local.link==Thread::Heard &&
            Village.hud(0).notice.find("Kit")!=std::string::npos);
        Village.join(1);
        TestTrue(TEXT("Late joins have their own blank journal"),!Village.players[1].link &&
            !Village.players[1].letters && !Village.players[1].memories);
        Village.leave(1);
        if (!TestTrue(TEXT("Return to decide"),Walk(6.85f,0) && Walk(2.1f,0) &&
            Walk(2.1f,-3.2f) && Village.canChooseLink(0))) return false;
        Watch::Match Late=Village;
        Late.ready(0);
        Late.act(0,Action::LendLink);
        TestTrue(TEXT("A menu command arriving after nightfall is rejected"),Late.players[0].link==Thread::Heard);
        for (bool Lend : {false,true})
        {
            Watch::Match Game=Village;
            auto& P=Game.players[0];
            Game.act(0,Lend ? Action::LendLink : Action::KeepLink);
            Game.act(0,Lend ? Action::KeepLink : Action::LendLink);
            const int Ready=Lend ? Thread::Lent : Thread::Kept;
            TestTrue(TEXT("Only one link can be bound"),P.link==Ready && !Game.canChooseLink(0));
            if (!Lend)
            {
                Watch::Match Practice=Game;
                Practice.players[0].hp=29;
                TestTrue(TEXT("A daylight ward never spends the link"),Practice.cast(0,0,0) &&
                    Practice.players[0].hp==29 && Practice.players[0].link==Thread::Kept);
            }
            Game.ready(0);
            Game.learn(0,Lend ? 1 : 0);
            Watch::Match Empty=Game;
            TestTrue(TEXT("A miss or an unwounded group preserves the aid"),Empty.cast(0,90,0) &&
                Empty.players[0].link==Ready);
            if (Lend)
            {
                auto& First=Game.enemies[0];
                First.alive=true;
                First.x=P.x+7;
                First.y=P.y;
                auto& Second=Game.enemies[1];
                Second=First;
                Second.y+=3.8f;
                TestTrue(TEXT("A direct Coal Spark hit burns its target and chills the unburnt neighbour"),
                    Game.cast(0,0,0) && P.castHit && First.burn>0 && !First.chill &&
                    Second.chill==Thread::ColdSeconds && P.link==Thread::FrostUsed);
            }
            else
            {
                P.hp=30;
                TestTrue(TEXT("The keeper's own ward binds their wounds as well as shielding them"),
                    Game.cast(0,0,0) && P.hp==58 && P.magic.ward>0 && P.link==Thread::MendUsed);
            }
            const auto Packet=Watch::encode(Game);
            Watch::Match Guest;
            TestTrue(TEXT("A peer sees the spent link and the same notice"),
                Watch::decode(Packet.data(),int(Packet.size()),Guest) && Guest.players[0].link==P.link &&
                Guest.hud(0).notice==Game.hud(0).notice && !Guest.hud(0).notice.empty());
            Game.phase=Watch::Phase::Lost;
            Game.restart(0);
            TestTrue(TEXT("A new watch resets the story"),!P.link && !P.letters && !P.memories);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRedCoatPacket,"Lastwatch.Gameplay.Ferry.LinkPacket",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchRedCoatPacket::RunTest(const FString&)
{
    namespace Thread=Watch::FerryLink;
    Watch::Match Game,View;
    Game.setValley(1048);
    Game.join(0);
    auto& P=Game.players[0];
    P.talked=1;
    P.letters=15;
    P.memories=8;
    const auto Initial=Watch::encode(Game);
    P.link=Thread::Heard;
    const auto Heard=Watch::encode(Game);
    if (!TestTrue(TEXT("The personal choice adds no snapshot bytes"),!Heard.empty() &&
        Heard.size()==Initial.size())) return false;
    // Find the changed field without coupling the test to roster offsets.
    auto Field=Heard.size();
    for (auto I=Heard.size();I>0;--I) if (Heard[I-1]!=Initial[I-1]) Field=I-1;
    if (!TestTrue(TEXT("The vote and story share a compact byte"),Field<Heard.size() && Field>0 &&
        Heard[Field]==8 && Heard[Field-1]==248)) return false;
    bool RoundTrip=true;
    for (int Stage=0;Stage<=Thread::MendUsed;++Stage)
        for (int Vote=0;Vote<=3;++Vote)
        {
            P.link=Stage;
            P.wellVote=Vote;
            const auto Bytes=Watch::encode(Game);
            RoundTrip &= Watch::decode(Bytes.data(),int(Bytes.size()),View) &&
                View.players[0].link==Stage && View.players[0].wellVote==Vote;
        }
    TestTrue(TEXT("All vote and story combinations survive independently"),RoundTrip);
    bool Rejected=true;
    for (int Bad : {28,32,64,128,255})
    {
        auto Bytes=Heard;
        Bytes[Field]=static_cast<unsigned char>(Bad);
        Rejected &= !Watch::decode(Bytes.data(),int(Bytes.size()),View);
    }
    for (int Journal : {240,232,8})
    {
        auto Bytes=Heard;
        Bytes[Field-1]=static_cast<unsigned char>(Journal);
        Rejected &= !Watch::decode(Bytes.data(),int(Bytes.size()),View);
    }
    P.memories=0;
    Rejected &= Watch::encode(Game).empty();
    P.memories=8;
    P.letters=7;
    Rejected &= Watch::encode(Game).empty();
    P.letters=15;
    P.link=7;
    TestTrue(TEXT("Malformed stages and impossible histories fail with no partial update"),
        Rejected && Watch::encode(Game).empty() && View.players[0].link==Thread::MendUsed &&
        View.players[0].wellVote==3);
    return true;
}
#endif
