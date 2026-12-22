#include "WatchCreelStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "WatchGuide.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchCreelStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchCreel")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("WatchSurvival")) &&
        !FParse::Param(Args,TEXT("WatchControls")) && !FParse::Param(Args,TEXT("WatchRoomProbe")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        !FParse::Param(Args,TEXT("WatchFirstWatch")) && !FParse::Param(Args,TEXT("WatchMail"));
    return Run;
}

void FWatchCreelStudy::Plan(int32 Day)
{
    Path.Reset();
    At=0;
    Shift=Day;
    const auto Leg=[&](float X,float Y,EStep Stop=EStep::Walk){Path.Add(FLeg{X,Y,Stop});};
    if(Day==1) Leg(3.f,3.32f,EStep::Till);
    else Leg(1.8f,0);
    // Pass behind the beacon, then between the well and the fence.
    Leg(1.8f,1.96f);
    Leg(-2.6f,1.96f);
    Leg(-2.6f,3.17f);
    Leg(Watch::Creel::Station.x,3.17f);
    Leg(Watch::Creel::Station.x,9.58f,EStep::Bank);
    Leg(Watch::Creel::Station.x,3.17f);
    Leg(-2.6f,3.17f);
    Leg(-2.6f,1.96f);
    Leg(1.8f,1.96f);
    Leg(1.8f,0);
    Leg(8.56f,0,Day==1 ? EStep::Gate:EStep::Walk);
    if(Day==2) Leg(8.56f,6.f,EStep::Gate);
}

void FWatchCreelStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if(bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const auto* Party=Controller.GetGameInstance<UWatchParty>();
    const auto* Game=Controller.ViewMatch();
    if(!Party || !Game) return;
    const auto& P=Game->players[0];
    const auto& Line=P.creel;
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Step=EStep;
    using Phase=Watch::Phase;
    namespace C=Watch::Creel;
    const auto Require=[&](bool Ok,const TCHAR* Why)
    {
        if(Ok || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH CREEL failed stage %d leg %d frame %d: %s | page %d seed %u day %d phase %d hp %.0f core %.0f xy %.2f %.2f yaw %.2f line %d rank %d bait %d grubs %d gate %d captures %d"),
            int32(Stage),At,Frames,Why,int32(Party->Page),Game->seed,Game->day,int32(Game->phase),
            P.hp,Game->core,P.x,P.y,P.yaw,Line.code,Line.rank,Game->bait,int32(Game->grubs),Game->gates[1],Captures.Num());
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Step Next)
    {
        UE_LOG(LogTemp,Display,TEXT("Creel study %d -> %d at %.2f day %d line %d rank %d"),
            int32(Stage),int32(Next),Game->clock,Game->day,Line.code,Line.rank);
        Stage=Next;
        Frames=Composed=0;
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
            const float Amount=FMath::Clamp(.8f*Offset/(.115f*Party->LookScale()),-172.f,172.f);
            Controller.InputKey(FInputKeyEventArgs(nullptr,Device,Axis,Amount,DeltaTime,1,FPlatformTime::Cycles64()));
        };
        Mouse(EKeys::MouseX,DX);
        Mouse(EKeys::MouseY,DY);
        return FMath::Abs(DX)<.2f && FMath::Abs(DY)<.2f;
    };

    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed<(Stage==Step::Night ? 70.f:25.f),TEXT("Input step timed out"));
    Require(Game->count()==1 && P.active && !Party->Online() && !Party->InStory(),TEXT("Expected one offline keeper"));
    Require(Game->phase!=Phase::Lost && P.hp>0 && Line.valid(),TEXT("Keep both watcher and beacon alive"));
    if(Stage>Step::Guide)
        Require(Party->Page==Page::Play && Game->seed==Seed && P.armed() && !P.quest,TEXT("Playable town continuity"));
    if(bDone) return;

    switch(Stage)
    {
    case Step::Title:
        if(Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Creel"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Create capture directory"));
        }
        if(Frames==42)
        {
            Require(Party->Page==Page::Welcome,TEXT("Title screen"));
            Raw(EKeys::N);
            Go(Step::Town);
        }
        break;
    case Step::Town:
        if(Frames<6) break;
        Require(Party->Page==Page::NewGame,TEXT("New watch"));
        Seed=Party->WorldSeed;
        Raw(EKeys::D);
        Go(Step::Guide);
        break;
    case Step::Guide:
        if(Frames==12)
        {
            Require(Seed && Game->seed==Seed && Party->Page==Page::Play,TEXT("Town start in survival"));
            Hold(Key::Guide);
        }
        if(Frames==18 || Frames==24) Raw(EKeys::Left);
        if(Frames==31)
        {
            Require(Party->Page==Page::Guide && Party->Codex==Watch::FieldGuide::Fishing,TEXT("Fishing guide"));
            Photo(TEXT("01-Guide"));
        }
        if(Frames==38) Hold(Key::Guide);
        if(Frames==45) {Plan(1); Go(Step::Walk);}
        break;
    case Step::Walk:
    {
        Require(Game->phase==Phase::Day && Path.IsValidIndex(At),TEXT("Daytime waypoint"));
        if(bDone || !Look(FRotator(-3,0,0))) break;
        const auto& Leg=Path[At];
        const float DX=Leg.X-P.x,DY=Leg.Y-P.y;
        const float Tolerance=FMath::Clamp(DeltaTime*6.f,.165f,.232f);
        if(FMath::Abs(DX)>Tolerance) Hold(DX>0 ? Key::Forward:Key::Backward);
        if(FMath::Abs(DY)>Tolerance) Hold(DY>0 ? Key::Right:Key::Left);
        if(Buttons.IsEmpty()) {++At; Go(Leg.Stop);}
        break;
    }
    case Step::Till:
        if(!Composed && !Look(FRotator(-35,83,0))) break;
        ++Composed;
        if(Composed==6) Hold(Key::Use);
        if(Composed==14)
        {
            Require(!Game->ripe && !Game->grubs && Game->wood==6,TEXT("Harvest before turning soil"));
            Hold(Key::Use);
        }
        if(Composed==28)
        {
            Require(Game->grubs && Game->wood==6,TEXT("One bed, one harvest, shared grubs"));
            Photo(TEXT("02-Grubs"));
        }
        if(Composed==36) Go(Step::Walk);
        break;
    case Step::Bank:
        if(!Composed && !Look(FRotator(-10,90,0))) break;
        ++Composed;
        if(Composed==12)
        {
            Require(Game->canFish(0) && !Line.code && Line.rank==Shift-1,TEXT("Reach the water on foot"));
            Hold(Key::Use);
            if(Shift==2) Go(Step::Dip);
        }
        if(Shift==1 && Composed==19)
        {
            Require(Line.active() && !Line.reeling(),TEXT("Line is in the water"));
            Hold(Key::Use);
        }
        if(Shift==1 && Composed==28)
        {
            Require(!Line.code && !Line.rank,TEXT("Premature hook misses without rewarding practice"));
            bMiss=true;
            Hold(Key::Use);
            Go(Step::Dip);
        }
        break;
    case Step::Dip:
    case Step::Pull:
    {
        if(Frames<3) break;
        const auto Gauge=C::gauge(Line,Game->fishing(0));
        Require(Line.active() && Gauge.reel==(Stage==Step::Pull),TEXT("Live timing gauge matches the line"));
        if(Shift==1 && !Gauge.reel && !Gauge.bite && !bWait && Gauge.dip>.08f)
        {
            bWait=true;
            Photo(TEXT("03-Nibble"));
        }
        if(!Gauge.bite) break;
        if(Shift==1 && !bBite)
        {
            bBite=true;
            Photo(TEXT("04-Hook"));
        }
        if(Shift==1 && Gauge.reel && !bReel)
        {
            bReel=true;
            Photo(TEXT("05-Reel"));
        }
        // Follow the visible pointer, including a fish running back to
        // the left. No private simulation clock or altered time step.
        if(FMath::Abs(Gauge.progress-(Gauge.low+Gauge.high)*.5f)<.045f)
        {
            Hold(Key::Use);
            Go(Gauge.reel ? Step::Land:Step::Pull);
        }
        break;
    }
    case Step::Land:
        if(Frames==10)
        {
            Require(Line.held() && Line.rank==Shift,TEXT("Land the fish and earn practice"));
            Photo(Shift==1 ? TEXT("06-Catch"):TEXT("09-Second"));
        }
        if(Frames==17) Hold(Key::Use);
        if(Frames==24)
        {
            Require(Line.held() && Line.rank==Shift,TEXT("Cannot take a second fish today"));
            Go(Step::Walk);
        }
        break;
    case Step::Gate:
        if(!Composed && !Look(FRotator(-12,0,0))) break;
        ++Composed;
        if(Shift==2)
        {
            if(Composed==10)
            {
                Require(Line.held() && !Game->bait && !Game->gates[2],TEXT("Keep supper behind the open gate"));
                Hold(Key::Ready);
                Go(Step::Night);
            }
            break;
        }
        if(Composed==8) Hold(Key::Use);
        if(Composed==16)
        {
            Require(Game->gates[1]==60 && Line.held(),TEXT("Build with timber first"));
            Hold(Key::Use);
        }
        if(Composed==24)
        {
            Require(Game->gates[1]==120 && Line.held() && !Game->bait,TEXT("Reinforce before baiting"));
            Hold(Key::Use);
        }
        if(Composed==36)
        {
            Require(Game->bait==2 && Line.code==C::Spent && Game->wood==2,TEXT("One fish on the middle gate"));
            Photo(TEXT("07-Bait"));
        }
        if(Composed==45)
        {
            Hold(Key::Ready);
            Go(Step::Night);
        }
        break;
    case Step::Night:
    {
        if(Frames<4) break;
        if(Game->phase==Phase::Day)
        {
            Require(Shift==1 && bBait && Game->day==2 && Game->ripe && !Game->grubs && !Game->bait &&
                !Line.code && Line.rank==1 && P.kills>0,TEXT("Survive with the line and bed reset at dawn"));
            Plan(2);
            Go(Step::Walk);
            break;
        }
        Require(Game->phase==Phase::Night && !Game->canFish(0),TEXT("Daylight only"));
        if(Shift==2 && Line.code==C::Spent)
        {
            Require(P.hp>0 && P.hp<75.f && !Game->bait,TEXT("The second fish feeds its keeper during a real attack"));
            Photo(TEXT("10-Supper"));
            Go(Step::Finish);
            break;
        }
        if(Shift==1 && !bBait && !Game->bait)
        {
            bool bChilled=false;
            for(const auto& Attacker:Game->enemies)
                bChilled |= Attacker.alive && Attacker.lane==1 && Attacker.chill>1.5f;
            Require(Game->gates[1]==120 && bChilled,TEXT("First strike interrupted, gate untouched and attacker chilled"));
            bBait=true;
            Photo(TEXT("08-Strike"));
            break;
        }
        if(!bBait || Shift==2)
        {
            // Firing into the air draws prowlers to this actual position.
            // On the second watch let them reach the open gate for supper.
            if(Elapsed<8.f)
            {
                if(Look(FRotator(17,0,0)) && Elapsed>1.25f && Frames%65==0) Hold(Key::Shoot);
            }
            else Look(FRotator(-4,0,0));
            break;
        }
        const Watch::Enemy* Target=nullptr;
        float Best=36.f*36.f;
        for(const auto& Enemy:Game->enemies)
        {
            if(!Enemy.alive) continue;
            const float D=FMath::Square(Enemy.x-P.x)+FMath::Square(Enemy.y-P.y);
            if(D<Best) {Best=D; Target=&Enemy;}
        }
        if(Target)
        {
            const auto Mark=Watch::Weak[Target->kind];
            const float Angle=FMath::DegreesToRadians(Target->yaw);
            const float Cos=FMath::Cos(Angle),Sin=FMath::Sin(Angle);
            const FVector Ray(Target->x-P.x+Cos*Mark.x-Sin*Mark.y,
                Target->y-P.y+Sin*Mark.x+Cos*Mark.y,Mark.z-P.eyeZ());
            if(Look(Ray.Rotation()) && P.cooldown<=0 && P.reload<=0) Hold(Key::Shoot);
        }
        break;
    }
    case Step::Finish:
        if(Frames<12 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(bMiss && bWait && bBite && bReel && bBait && Shift==2 && Captures.Num()==10,TEXT("All milestones"));
        for(const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if(Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if(Elapsed<5.f) return;
            Require(false,*File);
            break;
        }
        if(bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH CREEL PASS seed %u, guide, grubs, miss, deep dip, reel, bait, interrupted strike, dawn, rank %d, supper and %d screenshots"),Seed,Line.rank,Captures.Num());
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
