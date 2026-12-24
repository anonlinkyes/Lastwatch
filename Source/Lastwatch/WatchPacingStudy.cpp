#include "WatchController.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchMode.h"
#include "WatchScene.h"
#include "WatchState.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PipelineStateCache.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Exercise the actual controller and camera at a repeatable 144 Hz cadence.
// Simulation time is fixed. ShowWorld and frame intervals use real wall time.
struct FWatchPacingStudy
{
    int32 Frame=0, Samples=0, Repeats=0, ReloadHolds=0, ReloadSteps=0;
    double LastX=0, LastTime=0, Distance=0, Largest=0, MaxShow=0, MaxFrame=0;
    double WorstError=0, PeakSpeed=0;
    float LastLoad=0;
    bool bRan=true, bAimed=false, bStowed=false, bDrawn=false;
    bool bGuarded=true, bVisible=false, bFired=false;
    double StartTravel=0, VisibleMs=0;
    uint32 StartupGraphics=0, StartupCompute=0;
};

void AWatchController::DrivePacing()
{
    if(!Pacing)
    {
        Pacing=MakeShared<FWatchPacingStudy>();
        FApp::SetFixedDeltaTime(1./144.);
        FApp::SetUseFixedTimeStep(true);
    }
    // Leave the measured transition in the trace, then start the sprint
    // only once the player can actually see the world.
    if(Pacing->Frame==110 && TerrainFade()>0.f) return;
    const int32 F=++Pacing->Frame;
    auto Push=[&](FKey Key,bool Down)
    {
        InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    const bool Stress=FParse::Param(FCommandLine::Get(),TEXT("WatchSeedStress"));
    if(Stress && F>=610 && F<616)
    {
        if(auto* State=GetWorld()->GetGameState<AWatchState>())
            State->StartValley(1050+F%2,false);
    }
    if(F==60 || F==485 || F==635)
        if(auto* State=GetWorld()->GetGameState<AWatchState>())
            State->StartValley(F==485 ? 1049 : 1048,false);
    // Press on the travel frame, while the old seed still looks ready.
    // Hold through the first uncovered frame, then release before sprint.
    if(F==60)
    {
        Pacing->StartTravel=FPlatformTime::Seconds();
        const auto PSO=PipelineStateCache::GetPSORuntimeCreationStats();
        Pacing->StartupGraphics=PSO.GraphicsPSOHitches;
        Pacing->StartupCompute=PSO.ComputePSOHitches;
        Push(EKeys::LeftMouseButton,true);
    }
    if(F==111) Push(EKeys::LeftMouseButton,false);
    if(F==112 || F==242)
    {
        Push(EKeys::W,F==112);
        Push(EKeys::LeftShift,F==112);
    }
    if(F==242 || F==305) Push(EKeys::RightMouseButton,F==242);
    if(F==286 || F==288) Push(EKeys::LeftMouseButton,F==286);
    if(F==318 || F==319) Push(EKeys::R,F==318);
    if(F==403 || F==404) Push(EKeys::Q,F==403);
}

void AWatchController::MeasurePacing(AWatchPawn& Body,const Watch::Player& Local,double ShowMs)
{
    auto& Run=*Pacing;
    const int32 F=Run.Frame;
    const double X=Body.Eye->GetComponentLocation().X;
    const double Now=FPlatformTime::Seconds();
    if(F>=60 && F<286)
    {
        Run.bGuarded &= !Local.shots && !bFiring;
        if(!Run.VisibleMs && Scene->CanPlay(1048,false))
            Run.VisibleMs=(Now-Run.StartTravel)*1000.;
    }
    if(F==112) Run.bVisible=Run.VisibleMs>0 && Scene->CanPlay(1048,false);
    if(F==318) Run.bFired=Local.shots==1;
    if(F>=181 && F<=231)
    {
        const double Travel=X-Run.LastX;
        ++Run.Samples;
        Run.Repeats+=FMath::Abs(Travel)<.005;
        Run.Distance+=Travel;
        Run.Largest=FMath::Max(Run.Largest,Travel);
        Run.WorstError=FMath::Max(Run.WorstError,FMath::Abs(Travel-850.*AWatchState::PacingDelta()));
        Run.PeakSpeed=FMath::Max(Run.PeakSpeed,Travel/AWatchState::PacingDelta());
        Run.bRan &= Local.sprinting && Rifle.Run>.9f;
    }
    if(F>=270 && F<286 && Rifle.Aim>.98f) Run.bAimed=true;
    if(F>=335 && F<=400 && Rifle.Reload>0)
    {
        ++Run.ReloadSteps;
        Run.ReloadHolds+=Rifle.Reload<=Run.LastLoad;
    }
    if(Local.switching>0 && Rifle.Reload>.2f) Run.bStowed=true;
    if(F>403 && F<485 && Local.weapon!=0 && !Local.switching && !Rifle.Reload) Run.bDrawn=true;
    if(F==60 || F==485 || F==635)
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH TRANSITION frame=%d showMs=%.3f"),F,ShowMs);
    if(F>=60)
    {
        Run.MaxShow=FMath::Max(Run.MaxShow,ShowMs);
        Run.MaxFrame=FMath::Max(Run.MaxFrame,(Now-Run.LastTime)*1000.);
    }
    Run.LastTime=Now;
    Run.LastLoad=Rifle.Reload;
    Run.LastX=X;
    if(F>=398 && F<=454 && (F-398)%4==0 && FParse::Param(FCommandLine::Get(),TEXT("WatchPacingShots")))
    {
        const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Interrupt"));
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Swap%03d.png"),F),false,false);
    }
    if(F<795 || (!Scene->TerrainReady() && F<1440)) return;
    TInlineComponentArray<UProceduralMeshComponent*> Surfaces(Scene);
    int32 Triangles=0;
    for(auto* Surface:Surfaces)
        // Market lettering is also procedural but isn't a terrain page.
        if(Surface->IsRegistered() && Scene->ValleyLayers.ContainsByPredicate(
            [Surface](const auto& Layer){ return Layer.Get()==Surface->GetMaterial(0); }))
            for(int32 Part=0;Part<Surface->GetNumSections();++Part)
                Triangles+=Surface->GetProcMeshSection(Part)->ProcIndexBuffer.Num()/3;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH PACING TERRAIN ready=%d seed=%u triangles=%d"),
        int32(Scene->TerrainReady()),ViewMatch()->seed,Triangles);
    const auto PSO=PipelineStateCache::GetPSORuntimeCreationStats();
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH TRAVEL guarded=%d visible=%d firstVisibleMs=%.2f deliberateShot=%d startupHitches=%u/%u activeHitches=%u/%u"),
        int32(Run.bGuarded),int32(Run.bVisible),Run.VisibleMs,int32(Run.bFired),Run.StartupGraphics,Run.StartupCompute,
        PSO.GraphicsPSOHitches-Run.StartupGraphics,PSO.ComputePSOHitches-Run.StartupCompute);
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH STRIDE maxErrorCm=%.4f peakSpeedCmS=%.2f"),
        Run.WorstError,Run.PeakSpeed);
    const bool Good=Run.bGuarded && Run.bVisible && Run.bFired &&
        Run.bRan && Run.bAimed && Run.bStowed && Run.bDrawn && Run.Distance>275. &&
        Scene->TerrainReady() && ViewMatch()->seed==1048 && Triangles==549408 &&
        !Run.Repeats && Run.WorstError<.05 && Run.ReloadSteps==66 && !Run.ReloadHolds;
    UE_LOG(LogTemp,Display,TEXT("LASTWATCH PACING %s repeated=%d/%d cm=%.2f largestStepCm=%.3f reloadHolds=%d/%d sprint=%d aim=%d stow=%d draw=%d peakShowMs=%.2f peakWallMs=%.2f runtimePSOs=%u graphicsHitches=%u computeHitches=%u"),
        Good ? TEXT("PASS") : TEXT("FAIL"),Run.Repeats,Run.Samples,Run.Distance,Run.Largest,
        Run.ReloadHolds,Run.ReloadSteps,int32(Run.bRan),int32(Run.bAimed),int32(Run.bStowed),int32(Run.bDrawn),
        Run.MaxShow,Run.MaxFrame,PSO.TotalPSOCreations,PSO.GraphicsPSOHitches,PSO.ComputePSOHitches);
    FPlatformMisc::RequestExit(false);
}
#endif
