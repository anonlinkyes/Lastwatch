#include "WatchGaitFilm.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchGame.h"
#include "StrikeMotion.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace GaitFilm
{
constexpr int32 Seconds = 7;
constexpr int32 BraceSeconds = 3;
constexpr float Height[] = {1.925f, 2.051f, 3.15f};
constexpr float Speed[] = {2.45f, 1.82f, 1.64f}; // Day one in Match

// Store the contact sheet at the same instants for 30 and 60 Hz.
// Two rows of profile, injured gait, approach, strike, fall.
constexpr int32 Samples[] = {
      9,  12,  15,  18,  21,  24,
     27,  30,  33,  36,  39,  42,
     44,  46,  50,  60,  76,  92,
    104, 110, 116, 122, 128, 138,
    141, 146, 150, 153, 155, 161,
    165, 168, 172, 178, 186, 200
};
constexpr int32 BraceSamples[] = {
      8, 11, 13, 19, 27, 30,
     31, 32, 34, 36, 39, 44,
     52, 58, 64, 68, 72, 86
};

static float Ease(float T)
{
    const float X = FMath::Clamp(T, 0.f, 1.f);
    return X*X*(3.f-2.f*X);
}

// A fixed camera makes support-foot drift visible against individual
// cobbles. Apply the game's own damped displacement to the staging copy,
// first in profile, then across the body as it turns toward the viewer.
static void BraceTake(Watch::Match& Bench,int32 Slot,int32 Subject,float T,int32 Rate)
{
    Bench.phase=Watch::Phase::Day;
    for (int32 I=0;I<3;++I) Bench.enemies[I].alive=(I==Subject);
    auto& E=Bench.enemies[Subject];
    auto& P=Bench.players[Slot];
    E.kind=Subject;
    E.crippled=false;
    E.engaged=false;
    E.attack=0.f;
    E.flash=0.f;
    E.yaw=90.f+90.f*Ease((T-1.58f)/.45f);
    E.x=23.f;
    E.y=.36f;
    auto Impulse=[&](int32 Weapon,float Start,float X,float Y)
    {
        if (T<Start) return;
        Watch::StrikeMotion::Reaction Knock;
        Knock.add(X,Y,Watch::StrikeMotion::push(Weapon,1,1,false,0,false),Subject);
        const float Fraction=1.f-FMath::Exp(-Watch::StrikeMotion::Drag*(T-Start+1.f/Rate));
        E.x+=Knock.x*Fraction;
        E.y+=Knock.y*Fraction;
        E.flash=FMath::Max(E.flash,Start+.095f-T);
    };
    Impulse(3,10.f/30.f,0,-1);
    Impulse(15,1.f,0,-1);
    Impulse(6,67.f/30.f,.1f,1);
    P.crouch=Subject==2 ? 0.f : 1.f;
    P.y=0;
    const float Range=Height[Subject]*1.28f;
    P.x=23.f-Range;
    P.yaw=0;
    P.pitch=FMath::RadiansToDegrees(FMath::Atan2(.47f*Height[Subject]-(1.65f-.57f*P.crouch),Range));
}
}

bool FWatchGaitFilm::Step(Watch::Match& Bench, int32 Slot, float Dt, float& OutYaw, float& OutPitch)
{
    if (Slot<0 || Slot>=Watch::PlayerCount || Dt<=0) return false;
    if (Frame==0)
    {
        Rate = Dt < .025f ? 60 : 30;
        Bench = Watch::Match{};
        Bench.join(Slot);
        // Film on the live seeded road. Retain the old grid as a comparison only.
        if(!FParse::Param(FCommandLine::Get(),TEXT("GaitGrid"))) Bench.begin(1048,false);
        // Phase::Night permits a real fall. Keep daylight for the sole study.
        Bench.phase = Watch::Phase::Night;
        Bench.nightLeft = 60.f;
        bVespers=FParse::Param(FCommandLine::Get(),TEXT("GaitVespers"));
        bDetail=FParse::Param(FCommandLine::Get(),TEXT("GaitDetail"));
        if(bVespers)
        {
            Bench.twilight=1.f;
            Bench.gates[0]=Bench.gates[2]=120;
        }
        bAll = FParse::Param(FCommandLine::Get(),TEXT("AllGaits"));
        bBrace = FParse::Param(FCommandLine::Get(),TEXT("GaitBrace"));
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GAIT filming at %d Hz"),Rate);
    }
    const int32 Length = GaitFilm::Seconds*Rate;
    const int32 Extra=GaitFilm::BraceSeconds*Rate;
    if (Frame>=3*Length+(bBrace ? 3*Extra : 0))
    {
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH GAIT finished %d frames at %d Hz"),Frame,Rate);
        return false;
    }
    if (Frame>=3*Length)
    {
        const int32 Relative=Frame-3*Length;
        Bench.clock=float(Frame)/Rate;
        GaitFilm::BraceTake(Bench,Slot,Relative/Extra,float(Relative%Extra)/Rate,Rate);
        if(bVespers)
        {
            Bench.players[Slot].x-=10.f;
            Bench.enemies[Relative/Extra].x-=10.f;
        }
        OutYaw=Bench.players[Slot].yaw;
        OutPitch=Bench.players[Slot].pitch;
        ++Frame;
        return true;
    }
    const int32 Kind = Frame/Length;
    const float Time = float(Frame%Length)/Rate;
    Bench.clock = float(Frame)/Rate;
    ++Frame;

    const float Height = GaitFilm::Height[Kind];
    const float Speed = GaitFilm::Speed[Kind];
    auto& P = Bench.players[Slot];
    auto& E = Bench.enemies[Kind];
    // Two takes from one uninterrupted playback. The front cut teleports
    // far enough to reset the gait, exactly as a fresh spawn would.
    constexpr float Wound = 44.f/30.f, Cut = 3.2f, Stop = 4.7f;
    constexpr float Strike = Stop+.42f, Hit = 5.47f, Death = 5.6f;
    const bool Profile = Time<Cut;
    E.kind = Kind;
    E.alive = Time<Death;
    E.crippled = Profile && Time>=Wound;
    E.engaged = Time>=Stop && E.alive;
    E.attack = !E.engaged ? 0.f : Time<Strike ? Strike-Time : 1.05f-(Time-Strike);
    E.flash = (Time>=Hit && E.alive) ? FMath::Max(0.f,Hit+.095f-Time) : 0.f;
    E.yaw = Profile ? 90.f : 180.f;
    const float Centre=bVespers ? 12.8f : 19.f;
    E.x = Profile ? (bVespers ? 13.f:23.f) : Centre + Speed*FMath::Max(0.f,Stop-Time);
    E.y = Profile ? -3.f + Speed*(FMath::Min(Time,Wound)+.18f*FMath::Max(0.f,Time-Wound)) : 0.f;

    // Track at constant distance. Move in briefly for the face and shoulder
    // counter-rotation, then return to a complete silhouette before contact.
    const float Close = GaitFilm::Ease((Time-3.85f)/.30f)*GaitFilm::Ease((4.65f-Time)/.30f);
    const float Fall = GaitFilm::Ease((Time-Death)/.78f);
    const float Range = Height*(1.24f-.68f*Close+.08f*Fall);
    const float Aim = FMath::Lerp(.48f*Height,Watch::Head[Kind].z-.08f*Height,Close)-.34f*Height*Fall;
    P.crouch = Kind==2 ? 0.f : 1.f;
    P.y = E.y;
    P.x = E.x-Range;
    OutYaw = P.yaw = 0;
    OutPitch = P.pitch = FMath::RadiansToDegrees(FMath::Atan2(Aim-(1.65f-.57f*P.crouch),Range));
    return true;
}

void FWatchGaitFilm::Capture()
{
    if (Frame<=0 || Rate<=0 || !FApp::CanEverRender()) return;
    const int32 Length = GaitFilm::Seconds*Rate;
    const bool Extra=Frame>3*Length;
    const int32 Relative=Frame-1-(Extra ? 3*Length : 0);
    const int32 Duration=Extra ? GaitFilm::BraceSeconds*Rate : Length;
    const int32 Local=Relative%Duration;
    const int32 Kind=Relative/Duration+(Extra ? 3 : 0);
    bool Take = bAll;
    if (Extra)
    {
        for (int32 Tick : GaitFilm::BraceSamples) Take |= Local == Tick*(Rate/30);
    }
    else
    {
        for (int32 Tick : GaitFilm::Samples) Take |= Local == Tick*(Rate/30);
    }
    if(bDetail)
    {
        Take=false;
        constexpr int32 DetailTicks[]={24,48,88,111,127,148,155,185};
        for(int32 Tick:DetailTicks) Take|=!Extra && Local==Tick*(Rate/30);
    }
    if (!Take) return;
    if (Directory.IsEmpty())
    {
        Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Gaits"));
        IFileManager::Get().MakeDirectory(*Directory,true);
    }
    // The suffix is always in 1/60-second units, even in a 30 Hz run.
    const FString Name = FString::Printf(TEXT("Gait%d-%03d.png"),Kind,Local*(60/Rate));
    FScreenshotRequest::RequestScreenshot(Directory / Name,false,false);
}
#endif
