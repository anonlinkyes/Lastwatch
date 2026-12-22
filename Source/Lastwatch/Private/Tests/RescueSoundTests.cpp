#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../LetterCache.h"
#include "../../WatchMusic.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchRescueMemoryTest,"Lastwatch.Gameplay.RescueAudio",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchRescueMemoryTest::RunTest(const FString&)
{
    namespace Foley=Watch::Foley;
    using Foley::Sound;
    using Foley::Tests::instances;
    using Foley::Tests::Levels;
    using Foley::Tests::Samples;
    using Watch::Score::Cue;
    constexpr Sound Expected[]={Sound::Mill,Sound::LakeIce,Sound::Cistern,Sound::AirHose};
    constexpr int32 Frames=Foley::Rate*5/2;
    Samples Reel(4*Frames*2);
    std::vector<Samples> Takes;
    for (int32 Biome=0; Biome<4; ++Biome)
    {
        const unsigned Seed=1048u+Biome;
        const FString Label=UTF8_TO_TCHAR(Watch::Regions::name(Watch::Regions::biome(Seed)));
        Watch::Match World;
        World.setValley(Seed);
        const auto& Item=World.map.decor[Watch::Letters::Decor[2]];
        for (int32 Slot:{0,1})
        {
            World.join(Slot);
            World.players[Slot].x=Item.x;
            World.players[Slot].y=Item.y+1.f;
        }
        const Foley::Listener Ear{Item.x,Item.y+1.f,0};
        Foley::Director Director;
        FWatchMusic Music;
        const auto Tick=[&](float Time)
        {
            Music.Update(nullptr,&World,0,.04f,false,1.f);
            return Director.live(Time,Ear,World,0,false);
        };
        const auto Kind=Expected[Biome];
        const auto Prior=Tick(0.f);
        const Cue Background=Music.Current();
        TestTrue(Label+TEXT(" approach gives no clue"),!instances(Prior,Kind) &&
            (Background==Cue::Village || Background==Cue::Journey));
        World.use(1);
        const auto Peer=Tick(.04f);
        TestTrue(Label+TEXT(" remote inspection is private"),World.players[1].letters==4 &&
            !World.players[0].letters && !instances(Peer,Kind) && Music.Current()==Background);
        World.use(0);
        const auto Read=Tick(.08f);
        TestTrue(Label+TEXT(" one page, one object, one discovery"),World.players[0].letters==4 &&
            instances(Read,Sound::Paper)==1 && instances(Read,Kind)==1 && Music.Current()==Cue::Relic);
        World.use(0);
        const auto Again=Tick(.12f);
        TestTrue(Label+TEXT(" no repeated page or memory"),!instances(Again,Kind) && !instances(Again,Sound::Paper));
        Music.Update(nullptr,&World,0,8.1f,false,1.f);
        TestTrue(Label+TEXT(" discovery fades back to previous location"),Music.Current()==Background);
        Foley::Director Fresh;
        TestEqual(Label+TEXT(" late observer hears no history"),instances(Fresh.live(0,Ear,World,0,false),Kind),0);

        // Isolate the actual event from the ambient mix for the level and
        // uniqueness checks. Put back the paper for the listening preview.
        Foley::Frame Isolated,WithPaper;
        for (int32 I=0; I<Read.count; ++I)
        {
            const auto& E=Read.calls[I];
            if (E.sound==Kind)
            {
                TestTrue(Label+TEXT(" comes from the object after the page"),E.pan<-.4f && E.delay>.14f);
                Isolated.calls[Isolated.count++]=E;
            }
            if (E.sound==Kind || E.sound==Sound::Paper) WithPaper.calls[WithPaper.count++]=E;
        }
        Foley::Engine Dry,Preview;
        Samples PCM(Frames*2);
        Dry.feed(Isolated);
        Dry.render(PCM.data(),Frames);
        Preview.feed(WithPaper);
        Preview.render(Reel.data()+Biome*Frames*2,Frames);
        const Levels Mix(PCM), Body(PCM,Foley::Rate/6,Foley::Rate*3/4);
        const Levels Frost(PCM,Foley::Rate,Foley::Rate/4), End(PCM,Foley::Rate*23/10);
        TestTrue(Label+TEXT(" finite, directional, restrained with a common freezing finish"),
            !Levels(PCM,0,Foley::Rate/8).peak && Body.rms>.002 && Frost.rms>.0009 && End.peak<100 &&
            Mix.peak>700 && Mix.peak<15000 && Mix.width>.06);
        for (const auto& Other:Takes) TestTrue(Label+TEXT(" distinct incident"),PCM!=Other);
        Takes.emplace_back(MoveTemp(PCM));
        AddInfo(FString::Printf(TEXT("%s body %.4f frost %.4f peak %.4f"),*Label,Body.rms,Frost.rms,Mix.peak/32768.));
    }
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Foley::Rate);
    TestTrue(TEXT("Four personal memories in Autumn, Boreal, Desert, Island order"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("IvoAtTheCrossing.wav"))));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchSpellScoreTest,"Lastwatch.Gameplay.SpellScore",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchSpellScoreTest::RunTest(const FString&)
{
    using Watch::Score::Cue;
    for (int32 Id=0; Id<Watch::Resonance::SpellCount; ++Id)
    {
        Watch::Match World;
        World.setValley(1048u);
        for (int32 Slot:{0,1}) { World.join(Slot); World.players[Slot].rank=3; }
        // Slot 1 spawns only 1.1 m from the listener. Put the distant
        // caster across the valley before measuring the quiet binding.
        World.players[1].x=26.f;
        World.relics=7;
        World.ready(0);
        World.ready(1);
        FWatchMusic Music;
        const auto Active=[&](float Dt=.02f)
        {
            Music.Update(nullptr,&World,0,Dt,false,1.f);
            return Music.Current();
        };
        const auto& Art=Watch::Resonance::spell(Id);
        const FString Label=UTF8_TO_TCHAR(Art.name);
        const Cue Expected=Art.element==0 ? Cue::Night : Cue::Combat;
        TestTrue(Label+TEXT(" distant defence starts quiet"),World.phase==Watch::Phase::Night && Active()==Cue::Night);
        TestTrue(Label+TEXT(" distant teammate cast cannot select the local score"),
            World.learn(1,Id) && World.cast(1,0,0) && Active()==Cue::Night);
        Watch::Match Nearby=World;
        Nearby.players[1].x=Nearby.players[0].x;
        FWatchMusic NearMusic;
        NearMusic.Update(nullptr,&Nearby,0,.02f,false,1.f);
        TestTrue(Label+TEXT(" a nearby attack raises combat while a nearby ward stays quiet"),
            NearMusic.Current()==Expected);
        TestTrue(Label+TEXT(" changing the binding alone stays quiet"),World.learn(0,Id) && Active()==Cue::Night);
        TestTrue(Label+TEXT(" select by the performed spell, even if immediately rebound"),
            World.cast(0,0,0) && World.learn(0,Art.element==0 ? 1 : 0) && Active()==Expected);
        for (int32 I=0; I<42; ++I) World.tick(1.f/60.f);
        TestTrue(Label+TEXT(" hold across recovery then resolve without new danger"),
            !World.players[0].castLock && !World.cast(0,0,0) && Active(5.6f)==Expected && Active(.25f)==Cue::Night);
    }
    return !HasAnyErrors();
}
#endif
