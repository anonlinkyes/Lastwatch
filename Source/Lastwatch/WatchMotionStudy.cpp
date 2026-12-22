#include "WatchController.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchMode.h"
#include "WatchState.h"
#include "WatchScene.h"
#include "SalvageRifle.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Components/SceneComponent.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    // A short tap at four gait phases, one held burst and three cancelled
    // intentions. All reach the same controller and authority as a real shot.
    constexpr int32 CatchFrames=113, CatchCases=8;
    constexpr int32 TriggerFrame[]={43,48,52,57,49,44,46,48};
    bool Handling()
    {
        return FParse::Param(FCommandLine::Get(),TEXT("WatchHandling")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) && FApp::IsUnattended();
    }
    // Six real input tracks on the same stretch of road. Supply the six
    // already-crafted weapons, then use the normal controller throughout.
    constexpr int32 TakeFrames=390;
    constexpr int32 TakeGun[]={0,1,3,5,6,10};
    bool FeedStudy()
    {
        return FParse::Param(FCommandLine::Get(),TEXT("WatchFeed")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) && FApp::IsUnattended();
    }
    bool CatchStudy()
    {
        return FParse::Param(FCommandLine::Get(),TEXT("WatchCatch")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) && FApp::IsUnattended();
    }
    bool WorkshopStudy()
    {
        return FParse::Param(FCommandLine::Get(),TEXT("WatchWorkshop")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) && FApp::IsUnattended();
    }
}

void AWatchController::MotionStudy()
{
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("NoSteam")) || Slot != 0) return;
    // Frame one selects the seed. Do not start the input track behind the
    // crossing, even on a machine where preparing the forest takes longer.
    if(StudyFrame==1 && TerrainFade()>0.f) return;
    if (++StudyFrame == 1)
    {
        FApp::SetFixedDeltaTime(1./60.);
        FApp::SetUseFixedTimeStep(true);
        if(FParse::Param(FCommandLine::Get(),TEXT("MotionVillage")) && GetNetMode()==NM_Standalone)
            if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->StartValley(1048,false);
    }
    auto Push = [&](FKey Key, bool Down)
    {
        InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    if(WorkshopStudy() && GetNetMode()==NM_Standalone)
    {
        const int32 F=StudyFrame;
        const auto Tap=[&](FKey Key,int32 At)
        {
            if(F==At || F==At+1) Push(Key,F==At);
        };
        Tap(EKeys::I,8);
        Tap(EKeys::MouseScrollUp,64);
        Tap(EKeys::I,110);
        Tap(EKeys::LeftMouseButton,188);
        Tap(EKeys::MouseScrollDown,250);
        if(F==5) Scene->ScatterChips(FVector(370,0,72),FVector(0,1,0),4);
        if(F==296 || F==329) Push(EKeys::D,F==296);
        if(F==334) LookYaw=180;
        if(F==402) LookPitch=13;
        if(F==455) LookPitch=0;
        if(F==338 || F==523 || F==551 || F==895)
        {
            const bool Down=F==338 || F==551;
            Push(EKeys::W,Down);
            Push(EKeys::LeftShift,Down);
        }
        if(F==538) LookYaw=0;
        // Arc around the back of the beacon, then take the centre lane
        // past the station instead of running into the radio at y=2.8.
        if(F>=551 && F<895)
        {
            const auto& Hero=ViewMatch()->players[0];
            LookYaw=Hero.x<1.8f ? FMath::Clamp((3.1f-Hero.y)*40.f,-50.f,50.f) :
                FMath::Clamp(-Hero.y*48.f,-57.f,57.f);
        }
        Tap(EKeys::N,913);
        if(F>913 && ViewMatch()->enemies[0].alive)
        {
            const auto& Enemy=ViewMatch()->enemies[0];
            const auto& Hero=ViewMatch()->players[0];
            LookYaw=float(FVector(Enemy.x-Hero.x,Enemy.y-Hero.y,0).Rotation().Yaw);
            LookPitch=-10.f;
        }
        return;
    }
    if(Handling() && GetNetMode()==NM_Standalone)
    {
        const int32 Index=(StudyFrame-1)/TakeFrames;
        if(Index>=UE_ARRAY_COUNT(TakeGun)) return;
        const int32 At=(StudyFrame-1)%TakeFrames;
        const int32 Weapon=TakeGun[Index];
        if(!At)
        {
            auto* State=GetWorld()->GetGameState<AWatchState>();
            if(!State || !State->PrepareHandling(Weapon))
            {
                UE_LOG(LogTemp,Error,TEXT("LASTWATCH HANDLING failed provisioning %d"),Weapon);
                FPlatformMisc::RequestExit(false);
                return;
            }
            HandlingShot=HandlingChecks=0;
            HandlingMin=1000.f;
            HandlingMax=-1000.f;
        }
        if(At==8 || At==60)
        {
            Push(EKeys::W,At==8);
            Push(EKeys::LeftShift,At==8);
        }
        if(At==66 || At==(Weapon==1 ? 249:149)) Push(EKeys::RightMouseButton,At==66);
        if(At==100 || At==(Weapon==1 ? 236 : Weapon==10 ? 133 : 102))
            Push(EKeys::LeftMouseButton,At==100);
        if(Weapon!=1 && (At==163 || At==164)) Push(EKeys::R,At==163);
        return;
    }
    if(CatchStudy() && GetNetMode()==NM_Standalone)
    {
        const int32 Index=(StudyFrame-1)/CatchFrames;
        if(Index>=CatchCases) return;
        const int32 Clock=(StudyFrame-1)%CatchFrames;
        const int32 T=Clock-TriggerFrame[Index];
        if(!Clock)
        {
            if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->StartValley(1048,false);
            CatchShot=0;
            bCatchRan=false;
        }
        if(Clock==7) { Push(EKeys::W,true); Push(EKeys::LeftShift,true); }
        if(Index==2 && T==-4) Push(EKeys::LeftShift,false);
        if(!T)
        {
            if(Index==1 || Index==3) Push(EKeys::RightMouseButton,true);
            Push(EKeys::LeftMouseButton,true);
        }
        if(T==(Index==4?25:1)) Push(EKeys::LeftMouseButton,false);
        if(Index==5 && (T==2 || T==3 || T==15 || T==16))
            Push(EKeys::Escape,T==2 || T==15);
        if(Index==6 && T==2) FlushPressedKeys();
        if(Index==7 && (T==2 || T==3)) Push(EKeys::Q,T==2);
        if(T==31)
        {
            Push(EKeys::W,false);
            if(Index!=2) Push(EKeys::LeftShift,false);
            if(Index==1 || Index==3) Push(EKeys::RightMouseButton,false);
        }
        return;
    }
    if(FeedStudy() && GetNetMode()==NM_Standalone)
    {
        if(StudyFrame==60 || StudyFrame==175) Push(EKeys::LeftMouseButton,StudyFrame==60);
        return;
    }
    switch (StudyFrame)
    {
    case 65: Push(EKeys::RightMouseButton,true); break;
    case 90: Push(EKeys::LeftMouseButton,true); break;
    case 93: Push(EKeys::LeftMouseButton,false); break;
    case 100: Push(EKeys::RightMouseButton,false); break;
    case 115: Push(EKeys::R,true); break;
    case 116: Push(EKeys::R,false); break;
    case 240: Push(EKeys::W,true); break;
    case 273: Push(EKeys::LeftShift,true); break;
    case 369: Push(EKeys::SpaceBar,true); break;
    case 370: Push(EKeys::SpaceBar,false); break;
    case 425: Push(EKeys::LeftShift,false); break;
    case 435: Push(EKeys::W,false); break;
    case 464: Push(EKeys::LeftControl,true); break;
    case 492: Push(EKeys::LeftControl,false); break;
    default: break;
    }
}

void AWatchController::SampleMotion(const Watch::Player& Local)
{
    const int32 F = StudyFrame;
    auto* Body = Cast<AWatchPawn>(GetPawn());
    if (!Body || !Body->Gun) return;
    const FTransform Grip = Body->Gun->GetRelativeTransform();
    if(WorkshopStudy() && GetNetMode()==NM_Standalone)
    {
        if(Grip.ContainsNaN() || Rifle.Sleeve.ContainsNaN() || Rifle.Loop.ContainsNaN())
            WorkshopChecks|=1u<<20;
        if(F>6 && F<176 && Scene->Chips.Num() && Scene->Chips[0]->IsSimulatingPhysics())
        {
            const double Height=Scene->Chips[0]->GetComponentLocation().Z;
            ChipPeak=FMath::Max(ChipPeak,Height);
            if(Height<-.5) WorkshopChecks|=1u<<21;
            if(F==172 && ChipPeak>80 && Height>0 && Height<6) WorkshopChecks|=1;
        }
        if(F==45 && InspectWeapon==0) WorkshopChecks|=2;
        if(F==102 && Local.weapon==12 && InspectWeapon<0) WorkshopChecks|=4;
        if(F==164 && InspectWeapon==12) WorkshopChecks|=8;
        if(F==192 && InspectWeapon<0 && Local.shots>0) WorkshopChecks|=16;
        if(F==290 && Local.weapon==0 && !Local.switching) WorkshopChecks|=32;
        if(F==524 && Local.x<=-19.9f) WorkshopChecks|=64;
        if(F==903 && Local.x>23.f) WorkshopChecks|=128;
        bool Save=F==45 || F==102 || F==150 || F==176 || F==195 || F==210 ||
            F==359 || F==407 || F==437 || F==453 || F==528 || F==546 || F==903;
        if(F>=913 && Scene->Living.Num() && Scene->Living[0].Kind>=0)
        {
            const double Z=Scene->Living[0].Frame.GetLocation().Z;
            if(Z<-200.) WorkshopChecks|=256;
            if(Z>-160. && Z<-2.)
            {
                ++EntryFrames;
                Save|=EntryFrames==2 || EntryFrames==12 || EntryFrames==45 || EntryFrames==68;
            }
            if(Z>=-.01 && EntryFrames>4) WorkshopChecks|=512;
        }
        if(Save)
        {
            const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Workshop"));
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Visit%04d.png"),F),false,false);
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH VISIT frame=%d x=%.2f y=%.2f weapon=%d inspect=%d checks=%u"),
                F,Local.x,Local.y,Local.weapon,InspectWeapon,WorkshopChecks);
        }
        if((F>980 && (WorkshopChecks&512)) || F>=1600)
        {
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH WORKSHOP %s checks=%u rise=%d chipPeakCm=%.1f"),
                WorkshopChecks==1023 ? TEXT("PASS"):TEXT("FAIL"),WorkshopChecks,EntryFrames,ChipPeak);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Handling() && GetNetMode()==NM_Standalone)
    {
        const int32 Index=(F-1)/TakeFrames;
        if(Index>=UE_ARRAY_COUNT(TakeGun))
        {
            if(F>=TakeFrames*int32(UE_ARRAY_COUNT(TakeGun))+4 && !FScreenshotRequest::IsScreenshotRequested())
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH HANDLING PASS six weapons, sprint, aim, fire, reload"));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        const int32 At=(F-1)%TakeFrames, Weapon=TakeGun[Index];
        if(At>3 && (Local.weapon!=Weapon || Grip.ContainsNaN() || Rifle.Palm.ContainsNaN() ||
                    Rifle.Bolt.ContainsNaN() || Rifle.Digits.ContainsNaN()))
        {
            UE_LOG(LogTemp,Error,TEXT("LASTWATCH HANDLING failed pose %d at %d"),Weapon,At);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(At>=28 && At<=55 && Local.sprinting && Rifle.Run>.80f)
        {
            const float Height=float(Grip.TransformPosition(FVector(66,16,-14)).Z);
            HandlingMin=FMath::Min(HandlingMin,Height);
            HandlingMax=FMath::Max(HandlingMax,Height);
            HandlingChecks|=1;
        }
        if(At>=90 && At<100 && Rifle.Aim>.975f) HandlingChecks|=2;
        if(Local.shots>HandlingShot)
        {
            HandlingShot=Local.shots;
            HandlingChecks|=4;
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DRILL shot weapon=%d frame=%d count=%d remaining=%d"),
                Weapon,At,Local.shots,Local.ammo);
        }
        if(Rifle.Reload>.28f && Rifle.Reload<.68f) HandlingChecks|=8;
        if(At==TakeFrames-3 && Local.ammo==Local.capacity() && Local.reload<=0) HandlingChecks|=16;
        if(At==TakeFrames-1)
        {
            const bool CountOK=Weapon==1 ? HandlingShot==5 : Weapon==10 ? HandlingShot>=6 && HandlingShot<=10 :
                HandlingShot==1;
            if(HandlingChecks!=31 || !CountOK || HandlingMax-HandlingMin<.85f)
            {
                UE_LOG(LogTemp,Error,TEXT("LASTWATCH HANDLING failed %d checks=%x shots=%d travel=%.2f reload=%.2f ammo=%d"),
                    Weapon,HandlingChecks,HandlingShot,HandlingMax-HandlingMin,Local.reload,Local.ammo);
                FPlatformMisc::RequestExit(false);
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH DRILL weapon=%d shots=%d grip offset range=%.3f cm reload complete"),
                Weapon,HandlingShot,HandlingMax-HandlingMin);

        }
        const bool Full=FParse::Param(FCommandLine::Get(),TEXT("AllHandling"));
        const bool Take=At==7 || At==19 || (At>=24 && At<=60 && At%4==0) || At==74 || At==84 ||
            At==96 || (At>=99 && At<=111) || (At>=112 && At<=143 && At%3==2) ||
            At==154 || (At>=166 && At<379 && (At-166)%12==0);
        if((Full || Take) && FApp::CanEverRender())
        {
            const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Handling"));
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Pose%03d.png"),F),false,false);
        }
        return;
    }
    if(CatchStudy() && GetNetMode()==NM_Standalone)
    {
        const int32 Index=(F-1)/CatchFrames, Clock=(F-1)%CatchFrames;
        if(Index>=CatchCases) return;
        const int32 T=Clock-TriggerFrame[Index];
        if(T<=-4 && T>=-11 && Local.sprinting && Rifle.Run>.81f) bCatchRan=true;
        if(T>=-1 && T<=15)
        {
            const bool First=CatchShot==0 && Local.shots>0;
            if(First)
            {
                CatchShot=T+1;
                // One tick can separate the authority update and sampled view.
                const int32 Wait=Watch::Shoulder::ticks(0)-(Index==2?4:0);
                if(FMath::Abs(T-Wait)>1 || Rifle.Run>.081f || Local.sprinting) bCatchError=true;
            }
            UE_LOG(LogTemp,Display,TEXT("SHOULDER Case %d t %d run %.4f aim %.3f yaw %.3f shots %d first %d"),
                Index,T,Rifle.Run,Rifle.Aim,Grip.Rotator().Yaw,Local.shots,int32(First));
            if(Index<5 && (T==-1 || T==2 || T==5 || T==7 || First || T==11 || T==15))
            {
                const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Shoulder"));
                IFileManager::Get().MakeDirectory(*Dir,true);
                FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Case%d-%02d.png"),Index,T+1),false,false);
            }
        }
        if(Clock==CatchFrames-1)
        {
            const int32 Expected=Index<4 ? 1 : Index==4 ? 2 : 0;
            if(Local.shots!=Expected || !bCatchRan || (Expected && CatchShot==0)) bCatchError=true;
            UE_LOG(LogTemp,Display,TEXT("SHOULDER Case %d complete ran %d first tick %d shots %d expected %d"),
                Index,int32(bCatchRan),CatchShot-1,Local.shots,Expected);
            if(Index==CatchCases-1)
            {
                if(bCatchError)
                {
                    UE_LOG(LogTemp,Error,TEXT("LASTWATCH SHOULDER FAIL"));
                }
                else
                {
                    UE_LOG(LogTemp,Display,TEXT("LASTWATCH SHOULDER PASS four taps, ADS, partial release, hold, menu, focus, swap"));
                }
                FPlatformMisc::RequestExit(false);
            }
        }
        return;
    }
    if(FeedStudy() && GetNetMode()==NM_Standalone)
    {
        // Sample after the rifle has been bound, before the new scene is
        // presented. The plume therefore belongs to the previous display.
        if(!Scene || F<44) return;
        int32 Count=0;
        for(const auto& Case:Scene->Equipped.Cartridges)
        {
            if(!Case.IsValid()) continue;
            if(Case->GetAttachParent()!=Scene->Equipped.Magazine.Get()) bFeedError=true;
            Count+=Case->IsVisible();
        }
        if(Scene->Flash && Scene->Flash->IsVisible() && Scene->ShotAge==0.f) ++FeedFlash;
        const bool Filled=Rifle.Reload>=.4235f;
        const int32 Expected=Filled ? 4 : FMath::Min(4,int32(Local.ammo));
        if(Count!=Expected || Local.weapon!=0 || !Rifle.bCartridge) bFeedError=true;
        const auto* Pointer=Scene->Equipped.FeedPointer.Get();
        if(!Pointer || !Pointer->IsVisible() || Pointer->GetAttachParent()!=Scene->Equipped.Magazine.Get() ||
            !Pointer->GetRelativeLocation().Equals(Watch::SalvageRifle::FeedPlate::travel(
                Local.ammo,Rifle.Reload,Rifle.ShotAge),.001))
            bFeedError=true;
        FeedMask|=1<<Count;
        if(Local.shots>FeedShots || F==50)
        {
            FeedShots=Local.shots;
            UE_LOG(LogTemp,Display,TEXT("FEED frame %d shots %d ammo %d visible %d reload %.4f"),F,Local.shots,Local.ammo,Count,Rifle.Reload);
        }
        if(Local.shots==12 && Local.ammo==0)
        {
            if(!Count && Rifle.Reload>.16f && Rifle.Reload<.40f) FeedState|=1;
            if(Count==4 && Rifle.Reload>.48f && Rifle.Reload<.66f) FeedState|=2;
        }
        if(F==59 || F==61 || F==62 || F==64 || F==68 || F==75 || F==90 ||
            (F>=145 && F<=251 && F%3==1) || F==280)
        {
            const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Load"));
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Load%03d.png"),F),false,false);
        }
        if(F==296)
        {
            bFeedError|=Local.ammo!=12 || Local.shots!=12 || FeedFlash!=12 || FeedState!=3 || FeedMask!=31;
            if(bFeedError)
            {
                UE_LOG(LogTemp,Error,TEXT("LASTWATCH FEED failed shots %d, flashes %d, ammo %d, tray state %d, mask %d"),Local.shots,FeedFlash,Local.ammo,FeedState,FeedMask);
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("LASTWATCH FEED PASS 12 shots, 12 plumes, 4 to 0 cases, empty tray leaves, full tray returns and chambers"));
            }
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FVector Wrist = Grip.TransformPosition(Rifle.Palm.TransformPosition(FVector(45,11,-23)));
    const FVector Muzzle = Grip.TransformPosition(FVector(82,16,-14));
    const FVector Pack = Grip.TransformPosition(Rifle.CarryAnchor);
    if (F >= 302 && F < 363 && Local.sprinting)
    {
        LowestHand = FMath::Min(LowestHand,float(Wrist.Z));
        HighestHand = FMath::Max(HighestHand,float(Wrist.Z));
        LowestBarrel = FMath::Min(LowestBarrel,float(Muzzle.Z));
        HighestBarrel = FMath::Max(HighestBarrel,float(Muzzle.Z));
    }
    if (F>=55 && F<=515)
        UE_LOG(LogTemp,Display,TEXT("STUDY %d ADS %.3f RUN %.3f RELOAD %.4f wrist %.3f %.3f %.3f muzzle %.3f %.3f %.3f pack %.3f %.3f %.3f"),
          F,Rifle.Aim,Rifle.Run,Rifle.Reload,Wrist.X,Wrist.Y,Wrist.Z,Muzzle.X,Muzzle.Y,Muzzle.Z,Pack.X,Pack.Y,Pack.Z);
    const bool Sample = (F>=115 && F<=220 && (F-115)%5==0) ||
        (F>=271 && F<=368 && (F-271)%4==0) || (F>=369 && F<=440 && (F-369)%7==0) ||
        (F>=60 && F<=108 && (F%3==0 || F==91 || F==92)) || F==225 || F==255 || F==451 || F==480 || F==515;
    if (FApp::CanEverRender() && (Sample || (F>=55 && F<=515 && FParse::Param(FCommandLine::Get(),TEXT("AllPoses")))))
    {
        const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Motion"));
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("Pose%03d.png"),F),false,false);
    }
    if (F == 518)
    {
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH STUDY finished. Hand vertical range %.3f cm, muzzle %.3f cm. Shots %d ammo %d"),
            HighestHand-LowestHand,HighestBarrel-LowestBarrel,Local.shots,Local.ammo);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
