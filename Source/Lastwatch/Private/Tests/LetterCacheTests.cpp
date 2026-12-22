#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../ArtTypes.h"
#include "../../LetterCache.h"
#include "../../WatchPacket.h"
#include <algorithm>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLetterSitesTest, "Lastwatch.Gameplay.Letters.Sites",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchLetterSitesTest::RunTest(const FString&)
{
    namespace Mail = Watch::Letters;
    bool bReachable = true;
    for (unsigned Seed = 1; Seed <= 4096; ++Seed)
    {
        const auto Map = Watch::Wild::layout(Seed);
        for (int32 I = 0; I < Mail::Count; ++I)
        {
            const auto Site = Map.decor[Mail::Decor[I]];
            const FVector Approach = FRotator(0,Mail::yaw(I),0).Vector();
            float X = Site.x+float(Approach.X), Y = Site.y+float(Approach.Y);
            Watch::Wild::pushOut(Map,X,Y);
            bReachable &= Mail::slot(Mail::Decor[I]) == I && Mail::nearby(Map,X,Y) == I &&
                Watch::Mercy::nearby(X,Y) == -1;
        }
    }
    TestTrue(TEXT("All four folded letters are reachable away from memorial interactions"),bReachable);
    int32 Kinds = 0;
    for (unsigned Seed : {1048u,1049u,1050u,1051u})
    {
        int32 Active = 0;
        for (int32 I = 0; I < Mail::Count; ++I)
        {
            const int32 Bit = 1 << Mail::object(Seed,I);
            TestTrue(TEXT("No repeated prop in one world"),!(Active&Bit));
            Active |= Bit;
            Kinds |= Bit;
            Watch::Brush Model;
            Mail::art(Model,Seed,I);
            bool bInside = Model.pieces.size() > 30;
            for (const auto& Part : Model.pieces)
            {
                const FRotator Turn(Part.pitch,Part.yaw,Part.roll);
                for (int32 Corner = 0; Corner < 8; ++Corner)
                {
                    const FVector Half(Part.sx*(Corner&1 ? .5 : -.5),Part.sy*(Corner&2 ? .5 : -.5),
                        Part.sz*(Corner&4 ? .5 : -.5));
                    const FVector At = Turn.RotateVector(Half)+FVector(Part.x,Part.y,Part.z);
                    bInside &= !At.ContainsNaN() && At.X*At.X+At.Y*At.Y <= .25 && At.Z <= 1.41;
                }
            }
            TestTrue(TEXT("Handmade find stays within the original salvage footprint"),bInside);
        }
    }
    TestTrue(TEXT("The four landscapes expose all eight models"),Kinds == (1<<Mail::ObjectCount)-1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchLetterStoryTest, "Lastwatch.Gameplay.Letters.Report",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchLetterStoryTest::RunTest(const FString&)
{
    namespace Mail = Watch::Letters;
    int32 Invalid = 0;
    TestFalse(TEXT("Out-of-range journal slots cannot set other bits"),
        Mail::inspect(Invalid,-1) || Mail::inspect(Invalid,Mail::Count) || Invalid != 0);
    int32 Paths = 0;
    bool bIndependent = true, bStory = true;
    for (unsigned Seed : {1048u,1049u,1050u,1051u})
    {
        int32 Order[] = {0,1,2,3};
        do
        {
            ++Paths;
            Watch::Match Game;
            Game.setValley(Seed);
            Game.join(0);
            auto& P = Game.players[0];
            Watch::Mercy::inspect(P.memories,Watch::Mercy::Radio);
            int32 Seen = 0;
            for (const int32 I : Order)
            {
                auto Site = Game.map.decor[Mail::Decor[I]];
                const FVector Direction = FRotator(0,Mail::yaw(I),0).Vector();
                P.x = Site.x+float(Direction.X);
                P.y = Site.y+float(Direction.Y);
                Game.move(0,0,0);
                Game.use(0);
                Seen |= 1 << I;
                bStory &= P.letters == Seen && !Mail::inspect(P.letters,I);
                const bool bComplete = Seen == Mail::All;
                const auto Entry = Mail::entry(Seed,3,P.letters);
                bStory &= (std::string(Entry.text).find("Two boatloads") != std::string::npos) == bComplete;
                bStory &= (Game.hud(0).notice.find("Ivo rang") != std::string::npos) == bComplete;
                if (!Game.players[1].active) Game.join(1);
                Game.use(0);
                const auto Packet = Watch::encode(Game);
                Watch::Match Copy;
                bIndependent &= Watch::decode(Packet.data(),int(Packet.size()),Copy) &&
                    Copy.players[0].letters == Seen && Copy.players[0].memories == 8 &&
                    !Copy.players[1].letters && !Copy.players[1].memories &&
                    !Game.relics && !Game.choice && !P.quest && Game.wood == 2 && !P.charges;
            }
        } while (std::next_permutation(Order,Order+4));
    }
    TestTrue(TEXT("Every order resolves the report on the fourth letter"),bStory && Paths == 96);
    TestTrue(TEXT("Personal records survive the wire without affecting anyone's progress"),bIndependent);
    return true;
}
#endif
