#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchMusic.h"
#include "../../WatchPacket.h"
#include "MusicScenarios.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMusicTest, "Lastwatch.Gameplay.Music",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMusicTest::RunTest(const FString&)
{
    using namespace Watch::Score;
    TestTrue(TEXT("Location, danger, dawn, prologue and result priority"), Tests::scenes());
    TestTrue(TEXT("Cooperative activity, queued dawn discoveries and fresh valleys"),Tests::teamwork());
    TestTrue(TEXT("Nine different, balanced stereo arrangements"), Tests::synthesis());
    TestTrue(TEXT("Night and dawn have four distinct regional variations"), Tests::regions());
    TestTrue(TEXT("Stable render blocks, crossfades and mute"), Tests::transitions());
    TestTrue(TEXT("WAV validation, metadata, conversion and repeat"), Tests::replacement());
    TestTrue(TEXT("Recorded entry settles back into the original mix and respects mute"),Tests::handoff());
    for (int32 I=0; I<Count; ++I)
    {
        FString Report;
        const bool bPass = FWatchMusic::Probe(Cue(I),Report);
        AddInfo(Report);
        TestTrue(FWatchMusic::Filename(Cue(I)),bPass);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchTeamScore,"Lastwatch.Gameplay.Audio.TeamScore",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchTeamScore::RunTest(const FString&)
{
    using Cue=Watch::Score::Cue;
    Watch::Match World;
    World.setValley(1048u);
    World.join(0); World.join(1);
    FWatchMusic Music;
    const auto Hear=[&](const Watch::Match& State,Cue Wanted,float Dt=.02f)
    {
        Watch::Match Client;
        const auto Bytes=Watch::encode(State);
        if(Bytes.empty() || !Watch::decode(Bytes.data(),int(Bytes.size()),Client)) return false;
        // A silent client still needs the correct accessible track name.
        Music.Update(nullptr,&Client,0,Dt,false,0.f);
        return Music.Current()==Wanted;
    };
    TestTrue(TEXT("Daytime shots do not start battle music"),
        World.fire(1,0,12) && Hear(World,Cue::Village));
    World.ready(0); World.ready(1);
    TestTrue(TEXT("A prior daytime tally is not a fresh threat"),Hear(World,Cue::Night));
    const Watch::Match Fresh=World;
    TestTrue(TEXT("A nearby teammate's confirmed fire"),World.fire(1,0,12) && Hear(World,Cue::Combat));
    for(int i=0;i<15;++i) World.tick(1.f/60);
    TestTrue(TEXT("A quiet interval restores the watch"),Hear(World,Cue::Night,6.f));
    if(!World.fire(1,0,12)) return false;
    for(int i=0;i<15;++i) World.tick(1.f/60);
    TestTrue(TEXT("A shot entirely between snapshots is still heard"),
        World.players[1].cooldown<=0 && Hear(World,Cue::Combat));
    World=Fresh;
    Music=FWatchMusic{};
    World.players[1].x=26;
    TestTrue(TEXT("A shot across the valley leaves the listener's quiet cue alone"),
        World.fire(1,0,12) && Hear(World,Cue::Night));
    World=Fresh;
    TestTrue(TEXT("A nearby ward never sounds a false alarm"),World.cast(1,0,0) && Hear(World,Cue::Night));
    World=Fresh;
    World.act(1,Watch::Action::NextSpell);
    TestTrue(TEXT("A friend's attack spell brings up combat"),
        World.cast(1,0,0) && World.players[1].lastSpell!=0 && Hear(World,Cue::Combat));
    return !HasAnyErrors();
}
#endif
