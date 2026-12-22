#include "WatchDawnStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchDawnFile.h"
#include "Dawn.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchDawnStudy::Enabled()
{
    return FWatchDawnFile::IsProbe();
}

void FWatchDawnStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if(bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Game=Controller.ViewMatch();
    if(!Party || !Game) return;
    const auto& P=Game->players[0];
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Step=EStep;
    using Phase=Watch::Phase;
    const bool bRead=FParse::Param(FCommandLine::Get(),TEXT("WatchDawnRead"));
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH DAWN failed %s stage %d frame %d leg %d: %s | page %d day %d phase %d charges %d casts %d ice %d"),
            bRead?TEXT("READ"):TEXT("WRITE"),int32(Stage),Frames,Waypoint,Why,int32(Party->Page),
            Game->day,int32(Game->phase),P.charges,P.casts,P.practice.marks[2]);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Step Next)
    {
        Stage=Next;
        Frames=0;
        Elapsed=0;
    };
    const auto Photo=[&](const TCHAR* Name)
    {
        Require(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Pending screenshot"));
        if(bDone) return;
        Captures.Add(Directory / (FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    TArray<FKey,TInlineAllocator<5>> Buttons;
    const auto Raw=[&](const FKey& Button){Buttons.AddUnique(Button);};
    const auto Hold=[&](Key K){Raw(Party->Keys[K]);};
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Look=[&](const FRotator& Desired)
    {
        const FRotator Now=Controller.GetControlRotation();
        const float DX=float(FRotator::NormalizeAxis(Desired.Yaw-Now.Yaw));
        const float DY=float(FRotator::NormalizeAxis(Desired.Pitch-Now.Pitch));
        const auto Mouse=[&](const FKey& Axis,float Offset)
        {
            if(FMath::Abs(Offset)<.022f) return;
            const float Scale=(Controller.Aiming() ? .064f : .115f)*Party->LookScale();
            const float Amount=FMath::Clamp(.8f*Offset/Scale,-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Mouse(EKeys::MouseX,DX);
        Mouse(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.09f && FMath::Abs(DY)<.09f;
    };

    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed<(Stage==Step::Defend ? 60.f:25.f),TEXT("Input stage deadline"));
    Require(Game->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("One offline keeper"));
    if(Stage>Step::Town && Stage!=Step::Continue && !(Stage==Step::Walk && Frames<=10))
        Require(Game->seed==Seed && Seed && P.armed() && !P.quest && Game->core>0 && P.hp>0,
            TEXT("Keep the seeded watch alive"));
    if(bDone) return;
    const bool Trained=P.practice.marks[2]==Watch::SpellPractice::Needed;
    const bool Free=P.castLock<=0 && P.reload<=0 && P.cooldown<=0;
    const FVector2f Path[]={{2.8f,0},{2.8f,-3.03f},{2.8f,0},{8.69f,0}};
    const auto Nearest=[&](float Range)
    {
        const Watch::Enemy* Found=nullptr;
        float Best=Range*Range;
        for(const auto& Foe:Game->enemies)
        {
            if(!Foe.alive) continue;
            const float D=FMath::Square(Foe.x-P.x)+FMath::Square(Foe.y-P.y);
            if(D<Best) { Found=&Foe; Best=D; }
        }
        return Found;
    };
    const auto Track=[&](const Watch::Enemy& Foe)
    {
        const auto& Mark=Watch::Weak[Foe.kind];
        const float R=FMath::DegreesToRadians(Foe.yaw);
        const float S=FMath::Sin(R),C=FMath::Cos(R);
        return Look(FVector(Foe.x-P.x+C*Mark.x-S*Mark.y,Foe.y-P.y+S*Mark.x+C*Mark.y,Mark.z-P.eyeZ()).Rotation());
    };
    const auto Confirm=[&]()
    {
        const auto& Info=Party->Dawn;
        Require(Info.bAvailable && !Info.bBlocked && !Info.bBackup && Info.WorldDay==2 &&
            !Info.bFinishedMercy && !Info.bEpilogue && Info.Seed==Seed && Info.HomeSeed==Seed,
            TEXT("Menu knows the correct dawn"));
        Watch::Match Snapshot;
        FString Message;
        Require(FWatchDawnFile::Load(Snapshot,Message) && Snapshot.day==2 &&
            Snapshot.phase==Phase::Day && Snapshot.seed==Seed,TEXT("Read back the watch"));
        // Weather and energy legitimately tick between the saved instant
        // and this frame. Compare every other durable field byte for byte.
        auto Live=*Game;
        Live.clock=Snapshot.clock;
        Live.players[0].magic.energy=Snapshot.players[0].magic.energy;
        Live.players[0].magic.recharge=Snapshot.players[0].magic.recharge;
        const auto Saved=Watch::Dawn::encode(Snapshot,1);
        Require(!Saved.empty() && Saved==Watch::Dawn::encode(Live,1),TEXT("Exact durable progress"));
        Require(P.kills>0 && P.talked==1 && P.charges==8 && P.casts>=3 && Trained && P.spell==2 &&
            Game->fox.owner==0 && Game->fox.guard==1 && Game->fox.points==1 &&
            Game->wood==2 && Game->day==2 && P.hp==100 && P.ammo==P.capacity(),
            TEXT("One overnight harvest, trained ice, new fox point and no duplicated rewards"));
    };
    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Dawn"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Create capture directory"));
        }
        if(Frames==42)
        {
            Require(Party->Page==Page::Welcome,TEXT("Title screen"));
            Require(Party->Dawn.bAvailable==bRead && !Party->Dawn.bBlocked,TEXT("Use a fresh run ID for writing, then reuse it to read"));
            if(bRead)
            {
                Seed=Party->Dawn.Seed;
                Photo(TEXT("02-Welcome"));
                Go(Step::Continue);
            }
            else
            {
                Raw(EKeys::N);
                Go(Step::Town);
            }
        }
        break;
    case Step::Town:
        if(Frames<6) break;
        Require(Party->Page==Page::NewGame,TEXT("New watch"));
        Seed=Party->WorldSeed;
        Raw(EKeys::D);
        Go(Step::Walk);
        break;
    case Step::Walk:
    {
        if(Frames<11) break;
        Require(Party->Page==Page::Play && Game->phase==Phase::Day,TEXT("Fresh morning"));
        if(Waypoint>=int32(UE_ARRAY_COUNT(Path))) { Go(Step::Build); break; }
        if(!Look(FRotator(-4,0,0))) break;
        const auto& Leg=Path[Waypoint];
        const float D=FMath::Clamp(DeltaTime*6.f,.155f,.213f);
        if(FMath::Abs(P.x-Leg.X)>D) Hold(P.x<Leg.X?Key::Forward:Key::Backward);
        if(FMath::Abs(P.y-Leg.Y)>D) Hold(P.y<Leg.Y?Key::Right:Key::Left);
        if(!Buttons.IsEmpty()) break;
        if(Waypoint==1) Go(Step::Supply);
        ++Waypoint;
        break;
    }
    case Step::Supply:
        if(Frames==2) Hold(Key::Use);
        if(Frames==8) Hold(Key::Bond);
        if(Frames==14) Hold(Key::Guard);
        if(Frames>=21)
        {
            Require(P.charges==8 && P.talked==1 && Game->fox.owner==0 && Game->fox.guard==1,
                TEXT("Mira supplies eight charges and Pip learns Guard"));
            Go(Step::Walk);
        }
        break;
    case Step::Build:
        if(Frames==2) Hold(Key::Use);
        if(Frames>=10)
        {
            Require(Game->gates[1]==60 && Game->wood==0,TEXT("Raise gate B"));
            Go(Step::Book);
        }
        break;
    case Step::Book:
        if(Frames==2) Hold(Key::Arts);
        if(Frames==9) Raw(EKeys::Three);
        if(Frames==16)
        {
            Require(Party->Page==Page::Arts && Party->ChosenArt==2,TEXT("Inspect ice"));
            Raw(EKeys::Enter);
        }
        if(Frames==26)
        {
            Require(Party->Page==Page::Play && P.spell==2,TEXT("Equip ice"));
            Hold(Key::Ready);
        }
        if(Game->phase==Phase::Night) Go(Step::Defend);
        break;
    case Step::Defend:
    {
        if(Game->phase==Phase::Day) { Go(Step::Inspect); break; }
        const auto* Foe=Nearest(34.f);
        if(!Foe || !Track(*Foe) || !Free) break;
        if(!Trained && P.magic.cooldown<=0 && P.magic.energy>=17 && Frames%2==0)
            Hold(Key::Cast);
        else if(Trained || Foe->hp<40.f || Foe->x-P.x<7.f) Hold(Key::Shoot);
        break;
    }
    case Step::Inspect:
        if(Frames==14)
        {
            Confirm();
            Photo(TEXT("01-Saved"));
            Go(Step::Finish);
        }
        break;
    case Step::Continue:
        if(Frames==9) Raw(EKeys::C);
        if(Frames==28)
        {
            Require(Party->Page==Page::Play && Game->phase==Phase::Day && !P.ready &&
                FMath::Abs(P.x-1.7f)<.01f && FMath::Abs(P.y)<.01f && !P.reload && !P.windup,
                TEXT("C resumes beside the beacon without movement or stale input"));
            Confirm();
            Photo(TEXT("03-Restored"));
            Go(Step::Resume);
        }
        break;
    case Step::Resume:
        if(Frames==8) Hold(Key::Scout);
        if(Frames==18)
        {
            Require(Game->fox.scout==1 && !Game->fox.points,TEXT("Spend a restored point"));
            Hold(Key::Ready);
        }
        if(Frames>24 && Game->phase==Phase::Night)
        {
            Require(Game->day==2 && P.charges==12,TEXT("New dusk grants scout rounds once"));
            const auto Last=FWatchDawnFile::Inspect();
            Require(Last.bAvailable && Last.WorldDay==2 && Last.Seed==Seed,TEXT("Starting a night leaves the last dawn intact"));
            Go(Step::Finish);
        }
        break;
    case Step::Finish:
        if(Frames<10 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Captures.Num()==(bRead?2:1),TEXT("Expected dawn pictures"));
        for(const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if(Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if(Elapsed<5.f) return;
            Require(false,TEXT("Capture missing"));
            break;
        }
        if(bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH DAWN %s passed, day two, Pip, magic and supplies, seed %u"),
            bRead?TEXT("READ"):TEXT("WRITE"),Seed);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(bDone) return;
    const auto Send=[&](const FKey& Button,bool Down)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down ? IE_Pressed:IE_Released,
            Down ? 1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    for(const FKey& Button:Held) if(!Buttons.Contains(Button)) Send(Button,false);
    for(const FKey& Button:Buttons) if(!Held.Contains(Button)) Send(Button,true);
    Held.Reset();
    Held.Append(Buttons);
}
#endif
