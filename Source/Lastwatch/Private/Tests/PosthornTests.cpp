#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FoleyScenarios.h"
#include "../../MailRun.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace WatchPosthornChecks
{
    using Watch::Foley::Frame;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::Samples;
    using Watch::Foley::Tests::Levels;

    static Frame Isolate(const Frame& Mixed,Sound Kind)
    {
        Frame Result;
        for (int32 I=0; I<Mixed.count; ++I)
            if (Mixed.calls[I].sound==Kind) Result.calls[Result.count++]=Mixed.calls[I];
        return Result;
    }

    static Samples Render(const Frame& Events,int32 Seconds,bool bSplit=false)
    {
        Watch::Foley::Engine Synth;
        Synth.feed(Events);
        const int32 Frames=Seconds*Rate;
        Samples Result(2*Frames);
        // Calls often cross many UE streaming blocks. Empty updates must
        // preserve oscillator phase, expression and the long echo.
        for (int32 I=0; I<Frames; )
        {
            const int32 Block=bSplit ? FMath::Min(Frames-I,1367) : Frames;
            Synth.render(Result.data()+2*I,Block);
            I+=Block;
            if (bSplit) Synth.feed({});
        }
        return Result;
    }

    // Fraction of window energy in a coherent tone near the written note.
    // Allow pitch drift from the whistle and the lip bend on the horn.
    static double Tonal(const Samples& PCM,int32 AtMs,double Hz)
    {
        constexpr int32 Count=Rate*75/1000;
        const int32 Begin=Rate*AtMs/1000;
        double Best=0;
        for (int32 Offset=-4; Offset<=4; ++Offset)
        {
            const double Coeff=2.*std::cos(6.283185307179586*(Hz+Offset*5.)/Rate);
            double A=0,B=0,Power=0;
            for (int32 I=Begin; I<Begin+Count; ++I)
            {
                const double X=PCM[2*I]+PCM[2*I+1];
                const double Next=X+Coeff*A-B;
                B=A; A=Next;
                Power+=X*X;
            }
            Best=FMath::Max(Best,2.*(A*A+B*B-Coeff*A*B)/(1.+Power*Count));
        }
        return Best;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPosthornTest,"Lastwatch.Gameplay.Posthorn",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchPosthornTest::RunTest(const FString&)
{
    using WatchPosthornChecks::Tonal;
    using WatchPosthornChecks::Isolate;
    using WatchPosthornChecks::Render;
    using Watch::Foley::Director;
    using Watch::Foley::Listener;
    using Watch::Foley::Sound;
    using Watch::Foley::Rate;
    using Watch::Foley::Tests::Levels;
    using Watch::Foley::Tests::instances;
    namespace Mail=Watch::MailRun;
    Watch::Match World;
    World.setValley(1048u);
    World.join(0); World.join(1);
    Director Here,Remote;
    const Listener AtPost{30.78f,-1.14f,90.f};
    const Listener InTown{2,0,90};
    const auto Bag=Mail::spot(World.seed,Mail::Pouch);
    const Listener AtBag{Bag.x-1.f,Bag.y,0};
    const auto Tin=Mail::spot(World.seed,Mail::First);
    const Listener AtTin{Tin.x+1.f,Tin.y,0};
    World.mail=Mail::First;
    Here.live(0,AtTin,World,0,true);
    Remote.live(0,InTown,World,1,false);
    World.mail=Mail::Second;
    TestTrue(TEXT("Paper is local to the stop"),
        instances(Here.live(.06f,AtTin,World,0,true),Sound::Paper)==1 &&
        !instances(Remote.live(.06f,InTown,World,1,false),Sound::Paper));
    World.mail=Mail::Pouch;
    Here.live(.18f,AtBag,World,0,true);
    Remote.live(.18f,InTown,World,1,false);
    World.mail=Mail::Return;
    const auto Clasp=Isolate(Here.live(.25f,AtBag,World,0,true),Sound::PouchClasp);
    TestTrue(TEXT("Brass and leather stay at the pouch"),
        Clasp.count==1 && !instances(Remote.live(.25f,InTown,World,1,false),Sound::PouchClasp) &&
        !instances(Here.live(.28f,AtBag,World,0,true),Sound::PouchClasp));
    World.mail=Mail::Delivered;
    const auto Delivery=Here.live(.4f,AtPost,World,0,false);
    const auto Other=Remote.live(.4f,InTown,World,1,false);
    auto Call=Isolate(Delivery,Sound::Posthorn);
    const auto Reply=Isolate(Delivery,Sound::WhistleReply);
    TestTrue(TEXT("Two locations with distinct directions and flight times; shared delivery"),
        Call.count==1 && Reply.count==1 && Call.calls[0].pan>.59f && Reply.calls[0].pan<-.64f &&
        Call.calls[0].delay>Reply.calls[0].delay && instances(Other,Sound::Posthorn)==1 &&
        instances(Other,Sound::WhistleReply)==1);
    const auto Repeated=Here.live(.46f,AtPost,World,0,false);
    Director Late;
    const auto Joined=Late.live(.46f,InTown,World,0,false);
    TestTrue(TEXT("A repeat snapshot or a new listener cannot replay the reveal"),
        !instances(Repeated,Sound::Posthorn) && !instances(Repeated,Sound::WhistleReply) &&
        !instances(Joined,Sound::Posthorn) && !instances(Joined,Sound::WhistleReply));
    if (HasAnyErrors()) return false;

    Call.calls[Call.count++]=Reply.calls[0];
    const auto Day=Render(Call,5);
    TestTrue(TEXT("Time and expression survive arbitrary block boundaries"),Day==Render(Call,5,true));
    const auto Energy=[&](int32 AtMs) { return Levels(Day,Rate*AtMs/1000,Rate*75/1000).rms; };
    const double First=Tonal(Day,242,293.665), Second=Tonal(Day,811,440.);
    const double MotherOne=Tonal(Day,1832,1174.66), MotherTwo=Tonal(Day,2206,1760.);
    const double Child=Tonal(Day,3201,1201.), Miss=Tonal(Day,3532,1760.);
    AddInfo(FString::Printf(TEXT("Posthorn tone fractions %.3f %.3f, Orra %.3f %.3f, child %.3f, missing note %.3f, breath RMS %.4f"),
        First,Second,MotherOne,MotherTwo,Child,Miss,Energy(3532)));
    TestTrue(TEXT("Brass states D and A, then Orra echoes both notes"),
        First>.18 && Second>.18 && MotherOne>.28 && MotherTwo>.28 &&
        Energy(242)>.016 && Energy(811)>.016 && Energy(1832)>.01 && Energy(2206)>.01);
    TestTrue(TEXT("Child finds the lower note but only air comes through on the higher one"),
        Child>.25 && Miss<.06 && Energy(3532)>.002 && Energy(3532)<Energy(3201));
    const Levels Mix(Day);
    TestTrue(TEXT("Directional and bounded, fading to silence"),
        Mix.peak>2700 && Mix.peak<18000 && Mix.width>.12 && Energy(4800)<.0007);

    World.phase=Watch::Phase::Night;
    const auto Quiet=Here.live(.6f,AtPost,World,0,false);
    TestEqual(TEXT("No horn at dusk alone"),instances(Quiet,Sound::NightHorn),0);
    World.hornUsed=true;
    const auto Alarm=Here.live(.7f,AtPost,World,0,false);
    Director LateNight;
    TestTrue(TEXT("A single warning, without replies or replay on late join"),
        instances(Alarm,Sound::NightHorn)==1 && !instances(Alarm,Sound::WhistleReply) &&
        !instances(Here.live(.77f,AtPost,World,0,false),Sound::NightHorn) &&
        !instances(LateNight.live(.77f,InTown,World,1,false),Sound::NightHorn));
    World.phase=Watch::Phase::Day;
    World.day=2;
    World.hornUsed=false;
    Here.live(.84f,AtPost,World,0,false);
    World.phase=Watch::Phase::Night;
    World.hornUsed=true;
    TestEqual(TEXT("Rearmed on the next night"),instances(Here.live(.97f,AtPost,World,0,false),Sound::NightHorn),1);
    const auto Night=Render(Isolate(Alarm,Sound::NightHorn),3);
    TestTrue(TEXT("The alarm projects over the attack and leaves the rest quiet"),
        Tonal(Night,242,293.665)>.16 && Tonal(Night,692,440.)>.16 &&
        Levels(Night,Rate/6,Rate/6).rms>Levels(Day,Rate/6,Rate/6).rms &&
        Levels(Night,Rate*2).rms<.0008);
    auto Reel=Render(Clasp,1);
    TestTrue(TEXT("Metal and leather are both audible"),Levels(Reel).peak>500);
    Reel.insert(Reel.end(),Day.begin(),Day.end());
    Reel.insert(Reel.end(),Night.begin(),Night.end());
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/Audio");
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Reel.data()),int32(Reel.size()*sizeof(int16)),2,Rate);
    TestTrue(TEXT("Clasp, delivery and night warning preview"),
        IFileManager::Get().MakeDirectory(*Folder,true) && FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Posthorn.wav"))));
    return !HasAnyErrors();
}
#endif
