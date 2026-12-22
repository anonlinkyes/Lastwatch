#include "WatchController.h"
#if WITH_DEV_AUTOMATION_TESTS

#include "WatchMode.h"
#include "WatchScene.h"
#include "WatchParty.h"
#include "WatchWeather.h"
#include "Road.h"
#include "Components/SceneComponent.h"

namespace
{
    float FrontAt(uint32 Seed,int32 Phase)
    {
        for(int32 I=0;I<335;++I)
        {
            const auto W=Watch::Weather::sample(Seed,float(I),Seed&3u,Phase==2?1.f:0.f);
            if((Phase==0 && W.Clear>.99f) || (Phase==1 && W.Snow>.99f) ||
               (Phase==2 && W.Rain>.99f)) return float(I);
        }
        return 0.f;
    }
}

void AWatchController::StageBenchmark(AWatchPawn* Body,float DeltaSeconds)
{
    // A private presentation fixture only. Never inject a combatant, a timer
    // or a shortcut into the real match, even when running this unattended.
    static const TCHAR* Names[]={TEXT("Mercy town"),TEXT("Boreal squall"),TEXT("Storm defence"),TEXT("Bracken fire")};
    const int32 Stage=Performance.Phase();
    if(Stage<0 || Stage>=UE_ARRAY_COUNT(Names)) return;
    if(Stage!=LastStage)
    {
        LastStage=Stage;
        auto* Party=GetGameInstance<UWatchParty>();
        if(Party) Party->Page=EWatchPage::Play;
        Bench=Watch::Match{};
        Bench.join(Slot);
        Bench.begin(Stage==1?1049u:1048u,Stage==1);
        Bench.clock=FrontAt(Bench.seed,Stage);
        auto& Hero=Bench.players[Slot];
        if(Stage==2)
        {
            Bench.twilight=1.f;
            Bench.phase=Watch::Phase::Night;
            Bench.nightLeft=39.f;
            Bench.day=3;
            Hero.charges=11;
            Hero.x=7.f;
            for(int32 I=1;I<4;++I)
            {
                Bench.join(I);
                auto& Ally=Bench.players[I];
                Ally.y=I==1?-4.f:I==2?3.f:6.f;
                Ally.x=8.8f;
            }
        }
        if(Stage==1)
        {
            Hero.x=82.f;
            Hero.y=Watch::Road::center(Hero.x);
            Hero.lessons=3;
        }
        LookYaw=Stage==1 ? 175.f : Stage==0 ? -26.f : 0.f;
        LookPitch=Stage==1 ? -7.f : -4.f;
        Rifle=FRifleMotion{};
        Body->Gun->SetVisibility(Hero.armed(),true);
        UE_LOG(LogTemp,Display,TEXT("Lastwatch stage %s at %.1fs"),Names[Stage],Bench.clock);
    }
    Bench.clock+=DeltaSeconds;
    const float T=Bench.clock;
    if(Stage==3)
    {
        // Include the collapse, near-hand contact and transparent fire in
        // performance captures. Keep the original three fixtures unchanged.
        const float At=1.f+FMath::Fmod(T,20.f);
        if(auto* Menu=GetGameInstance<UWatchParty>()) Menu->Intro=At;
        if(Body->Gun->IsVisible()) Body->Gun->SetVisibility(false,true);
        Scene->Opening(Body->Eye,At);
        if(Performance.Update(this,DeltaSeconds,Names[Stage])) Scene->ReportMaterials();
        return;
    }
    auto& Hero=Bench.players[Slot];
    if(Stage==2)
    {
        for(int32 I=0;I<24;++I)
        {
            auto& E=Bench.enemies[I];
            E.alive=true;
            E.kind=I%3;
            E.x=16.f+(I/6)*5.2f+FMath::Sin(1.5f*T+I*3.21f)*2.2f;
            E.y=(I%6-2.5f)*3.f+.7f*FMath::Cos(1.31f*T+I*4.3f);
            E.chill=I%7==0 ? 1.f : 0.f;
            E.burn=I%4==1 ? 1.f : 0.f;
            E.attack=I%3==0 ? FMath::Frac(T+I*.19f) : 0.f;
        }
        for(int32 I=0;I<4;++I)
        {
            auto& Defender=Bench.players[I];
            Defender.shots=FMath::FloorToInt(T*3.4f+.26f*I);
            Defender.lastRound=I;
            Defender.impact=2;
            Defender.aimDistance=10.5f;
            if(!I) continue;
            Defender.casts=FMath::FloorToInt(T*.36f+.22f*I)%256;
            Defender.castLock=FMath::Max(0.f,.63f-FMath::Frac(T*.36f+.22f*I)/.36f);
            Defender.castHit=true;
            Defender.lastSpell=I;
            Defender.castDistance=9.1f;
        }
    }
    Hero.yaw=LookYaw;
    Hero.pitch=LookPitch;
    SetControlRotation(FRotator(LookPitch,LookYaw,0));
    ShowWorld(Body,Bench,DeltaSeconds);
    if(Performance.Update(this,DeltaSeconds,Names[Stage],Scene->TerrainReady())) Scene->ReportMaterials();
}
#endif
