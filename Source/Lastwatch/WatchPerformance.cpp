#include "WatchPerformance.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderCounters.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogWatchBench,Log,All);

namespace WatchBench
{
    constexpr double MiB = 1048576.;
    static int64 EpochMs()
    {
        const FDateTime Stamp = FDateTime::UtcNow();
        return Stamp.ToUnixTimestamp()*1000 + Stamp.GetMillisecond();
    }

    static FString Quoted(FString Field)
    {
        Field.ReplaceInline(TEXT("\""),TEXT("\"\""));
        Field.ReplaceInline(TEXT("\r"),TEXT(" "));
        Field.ReplaceInline(TEXT("\n"),TEXT(" "));
        return FString(TEXT("\""))+Field+TEXT("\"");
    }

    static float CVar(const TCHAR* Key)
    {
        const auto* Variable = IConsoleManager::Get().FindConsoleVariable(Key);
        return Variable ? Variable->GetFloat() : -1.f;
    }

    struct FFrame
    {
        double Seconds=0, WallMs=0;
        float TickMs=0, GameMs=0, RenderMs=0, RhiThreadMs=0, GpuMs=0;
        int32 Draws=0, Primitives=0;
        FIntPoint Viewport=FIntPoint::ZeroValue, Render=FIntPoint::ZeroValue;
        float Fraction=0, Dpi=0;
        double LocalMiB=0, BudgetMiB=0;
    };

    // Linearly interpolate between neighbouring ranks, including the even-N
    // median. FPS percentiles are calculated on independent 1000/ms values.
    struct FSummary
    {
        double P05=0, Median=0, P95=0;
        int32 Count=0;
    };
    template <typename FGetter>
    static FSummary Measure(const TArray<FFrame>& Frames, FGetter Read)
    {
        TArray<double> Values;
        Values.Reserve(Frames.Num());
        for (const FFrame& Sample:Frames)
        {
            const double Value=Read(Sample);
            if (Value>0 && FMath::IsFinite(Value)) Values.Add(Value);
        }
        if (Values.IsEmpty()) return {};
        Values.Sort();
        auto Percentile=[&](double Fraction)
        {
            const double Index=Fraction*(Values.Num()-1);
            const int32 Base=int32(Index);
            const int32 Next=FMath::Min(Base+1,Values.Num()-1);
            return Values[Base]+(Index-Base)*(Values[Next]-Values[Base]);
        };
        return {Percentile(.05),Percentile(.5),Percentile(.95),Values.Num()};
    }

    struct FPhase
    {
        FString Name;
        TArray<FFrame> Frames;
        int64 StartMs=0, EndMs=0;
        float Screen=0, MaxFPS=0, VSync=0;
        int32 OffTarget=0;
        bool bCapped=false;

        bool Summarize(int32 Index,FIntPoint Target,bool bNoSound,FString& Rows,FString& Summary) const
        {
            const FFrame& First=Frames[0];
            const double Duration=Frames.Last().Seconds;
            double PeakLocal=0, Budget=0;
            const FString Escaped=Quoted(Name);
            int32 Number=0;
            for (const auto& Sample:Frames)
            {
                PeakLocal=FMath::Max(PeakLocal,Sample.LocalMiB);
                Budget=FMath::Max(Budget,Sample.BudgetMiB);
                Rows+=FString::Printf(TEXT("%d,%s,%d,%.6f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%.2f,%d,%d,%d,%d,%.3f,%.4f\n"),
                    Index,*Escaped,++Number,Sample.Seconds,Sample.WallMs,Sample.TickMs,
                    Sample.GameMs,Sample.RenderMs,Sample.RhiThreadMs,Sample.GpuMs,Sample.Draws,Sample.Primitives,
                    Sample.LocalMiB,Sample.Viewport.X,Sample.Viewport.Y,Sample.Render.X,Sample.Render.Y,
                    Sample.Fraction*100.f,Sample.Dpi);
            }
            const auto Frame=Measure(Frames,[](const FFrame& F) { return F.WallMs; });
            const auto FPS=Measure(Frames,[](const FFrame& F) { return 1000./F.WallMs; });
            const auto GPU=Measure(Frames,[](const FFrame& F) { return F.GpuMs; });
            const auto Game=Measure(Frames,[](const FFrame& F) { return F.GameMs; });
            const auto Render=Measure(Frames,[](const FFrame& F) { return F.RenderMs; });
            const auto Thread=Measure(Frames,[](const FFrame& F) { return F.RhiThreadMs; });
            const auto Draws=Measure(Frames,[](const FFrame& F) { return F.Draws; });
            const auto Primitives=Measure(Frames,[](const FFrame& F) { return F.Primitives; });
            const double Throughput=Frames.Num()/Duration;
            const bool bValid=Frames.Num()>=8 && OffTarget==0 && !bCapped;
            Summary+=FString::Printf(TEXT("%d,%s,%u,%lld,%lld,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.4f,%.2f,%.0f,%d,%d,%d,%d,"),
                Index,*Escaped,FPlatformProcess::GetCurrentProcessId(),(long long)StartMs,(long long)EndMs,
                Target.X,Target.Y,First.Viewport.X,First.Viewport.Y,First.Render.X,First.Render.Y,
                Screen,First.Fraction*100.f,First.Dpi,MaxFPS,VSync,int32(bNoSound),int32(bCapped),OffTarget,int32(bValid));
            Summary+=FString::Printf(TEXT("%d,%.5f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,"),
                Frames.Num(),Duration,Throughput,FPS.P05,FPS.Median,FPS.P95,Frame.Median,Frame.P95,
                GPU.Count,GPU.Median,GPU.P95,Game.Median,Game.P95,Render.Median,Render.P95,Thread.Median,Thread.P95);
            Summary+=FString::Printf(TEXT("%.1f,%.1f,%.2f,%.2f,%.2f,%s,%s,%s\n"),
                Draws.Median,Primitives.Median,PeakLocal,Budget,double(GRHIGlobals.GpuInfo.DedicatedVideoMemory)/MiB,
                *Quoted(GDynamicRHI->GetName()),*Quoted(GRHIAdapterName),*Quoted(FEngineVersion::Current().ToString()));
            UE_LOG(LogWatchBench,Display,
                TEXT("LASTWATCH BENCHMARK phase %d %s | viewport %dx%d render %dx%d %.2f%% DPI %.3f | %d frames %.2fs | median %.2f fps %.3f ms p95 %.3f ms | GPU %.3f/%.3f ms (%d samples) | local peak %.1f MiB | valid=%d"),
                Index,*Name,First.Viewport.X,First.Viewport.Y,First.Render.X,First.Render.Y,
                First.Fraction*100.f,First.Dpi,Frames.Num(),Duration,FPS.Median,Frame.Median,Frame.P95,
                GPU.Median,GPU.P95,GPU.Count,PeakLocal,int32(bValid));
            return bValid;
        }
    };
}

struct FWatchBenchRun
{
    using FPhase = WatchBench::FPhase;
    FIntPoint Target=FIntPoint::ZeroValue;
    float Warmup=3.f, Seconds=10.f;
    int32 Scenes=3;
    bool bNoSound=false, bWarming=false, bSampling=false;
    double Start=0, Last=0, NextCheck=0;
    FString Path;
    FPhase Phases[4];

    FWatchBenchRun()
    {
        const TCHAR* Cmd=FCommandLine::Get();
        FParse::Value(Cmd,TEXT("ResX="),Target.X);
        FParse::Value(Cmd,TEXT("ResY="),Target.Y);
        FParse::Value(Cmd,TEXT("WatchScenes="),Scenes);
        FParse::Value(Cmd,TEXT("WatchWarmup="),Warmup);
        FParse::Value(Cmd,TEXT("WatchSeconds="),Seconds);
        Scenes=FMath::Clamp(Scenes,2,4);
        Warmup=FMath::Clamp(Warmup,1.f,60.f);
        Seconds=FMath::Clamp(Seconds,2.f,120.f);
        bNoSound=FParse::Param(Cmd,TEXT("NoSound"));
        FString Stamp;
        FParse::Value(Cmd,TEXT("WatchStamp="),Stamp);
        bool bSafeStamp=!Stamp.IsEmpty() && Stamp.Len()<=64;
        for (TCHAR C:Stamp) bSafeStamp &= FChar::IsDigit(C) || C==TEXT('-');
        if (!bSafeStamp)
            Stamp=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S"))+
                  FString::Printf(TEXT("-%u"),FPlatformProcess::GetCurrentProcessId());
        Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks/Performance")/
            Stamp/FString::Printf(TEXT("%dp"),Target.Y));
        UE_LOG(LogWatchBench,Display,TEXT("LASTWATCH BENCHMARK start PID %u | %d scenes | %.2fs warmup %.2fs capture | NoSound=%d | %s %s"),
            FPlatformProcess::GetCurrentProcessId(),Scenes,Warmup,Seconds,int32(bNoSound),
            GDynamicRHI->GetName(),*GRHIAdapterName);
    }

    void Check(FPhase& Phase)
    {
        Phase.Screen=WatchBench::CVar(TEXT("r.ScreenPercentage"));
        Phase.MaxFPS=WatchBench::CVar(TEXT("t.MaxFPS"));
        Phase.VSync=WatchBench::CVar(TEXT("r.VSync"));
        Phase.bCapped |= Phase.MaxFPS!=0 || Phase.VSync!=0 || FApp::UseFixedTimeStep();
    }

    bool Advance(int32 Index,UGameViewportClient& Client,float DeltaSeconds,const TCHAR* Name,bool bReady)
    {
        const double Now=FPlatformTime::Seconds();
        FPhase& Scene=Phases[Index];
        if (!bReady || !Client.Viewport)
        {
            bWarming=bSampling=false;
            return false;
        }
        if (!bWarming && !bSampling)
        {
            Scene.Name=Name && Name[0] ? Name : TEXT("Gameplay");
            Scene.Frames.Reset();
            Scene.Frames.Reserve(int32(Seconds*640)+128);
            Scene.OffTarget=0;
            Scene.bCapped=false;
            Start=Now;
            bWarming=true;
            UE_LOG(LogWatchBench,Display,TEXT("LASTWATCH BENCHMARK warming phase %d %s"),Index,*Scene.Name);
            return false;
        }
        if (bWarming)
        {
            if (Now-Start<Warmup) return false;
            bWarming=false;
            bSampling=true;
            Check(Scene);
            Last=Start=Now;
            NextCheck=Now+.5;
            Scene.StartMs=WatchBench::EpochMs();
            return false;
        }
        if (Now<=Last) return false;

        // Measure the interval between ticks on the monotonic wall clock,
        // before any game delta clamping. Like UE's stat unit, GPU timings
        // describe the most recent completed frame and can trail the CPU.
        auto& F=Scene.Frames.AddDefaulted_GetRef();
        F.Seconds=Now-Start;
        F.WallMs=(Now-Last)*1000.;
        Last=Now;
        F.TickMs=DeltaSeconds*1000.f;
        F.GameMs=FPlatformTime::ToMilliseconds(GGameThreadTime);
        F.RenderMs=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        F.RhiThreadMs=FPlatformTime::ToMilliseconds(GRHIThreadTime);
        F.GpuMs=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        F.Draws=GNumDrawCallsRHI[0];
        F.Primitives=GNumPrimitivesDrawnRHI[0];
        F.Viewport=Client.Viewport->GetSizeXY();
        F.Dpi=Client.GetDPIScale();
        // UE populates these from the actual view rectangle, including
        // secondary/DPI scaling, in FSceneRenderer::PrepareViewRectsForRendering.
        F.Render=GPixelRenderCounters.GetRenderResolution();
        F.Fraction=GPixelRenderCounters.GetResolutionFraction();
        FRHIMemoryStats Memory;
        RHIGetMemoryStats(Memory);
        F.LocalMiB=double(Memory.UsedLocal)/WatchBench::MiB;
        F.BudgetMiB=double(Memory.BudgetLocal)/WatchBench::MiB;
        if (F.Viewport!=Target || F.Render!=Target || !FMath::IsNearlyEqual(F.Fraction,1.f,.0001f))
            ++Scene.OffTarget;
        if (Now>=NextCheck)
        {
            Check(Scene);
            NextCheck=Now+.5;
        }
        if (F.Seconds<Seconds) return false;
        Scene.EndMs=WatchBench::EpochMs();
        bSampling=false;
        return true;
    }

    bool Save() const
    {
        using namespace WatchBench;
        if (!IFileManager::Get().MakeDirectory(*Path,true)) return false;
        FString Rows=TEXT("Phase,Scenario,Frame,ElapsedS,WallMs,DeltaMs,GameMs,RenderMs,RHIThreadMs,GpuMs,DrawCalls,Primitives,RHILocalMiB,ViewportX,ViewportY,RenderX,RenderY,EffectivePct,DPI\n");
        FString Summary=TEXT("Phase,Scenario,ProcessId,StartUtcMs,EndUtcMs,TargetX,TargetY,ViewportX,ViewportY,RenderX,RenderY,RequestedPct,EffectivePct,DPI,MaxFPS,VSync,NoSound,Capped,OffTargetFrames,Valid,Frames,ElapsedS,AverageFPS,P05FPS,MedianFPS,P95FPS,MedianFrameMs,P95FrameMs,GpuSamples,MedianGpuMs,P95GpuMs,MedianGameMs,P95GameMs,MedianRenderMs,P95RenderMs,MedianRHIThreadMs,P95RHIThreadMs,MedianDrawCalls,MedianPrimitives,RHILocalPeakMiB,RHIBudgetMiB,DedicatedCapacityMiB,RHI,Adapter,Engine\n");
        bool bValid=true;
        // All formatting, sorting and disk writes happen after the last scene.
        for (int32 I=0;I<Scenes;++I)
            bValid &= Phases[I].Summarize(I,Target,bNoSound,Rows,Summary);
        constexpr auto Utf8=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
        const bool bSaved=FFileHelper::SaveStringToFile(Rows,*(Path/TEXT("frames.csv")),Utf8)
                       && FFileHelper::SaveStringToFile(Summary,*(Path/TEXT("summary.csv")),Utf8);
        UE_LOG(LogWatchBench,Display,TEXT("LASTWATCH BENCHMARK REPORT=%s"),*Path);
        return bSaved && bValid;
    }
};

bool FWatchPerformance::Active() const
{
    static const bool bRequested=FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("WatchBenchmark")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen")) &&
        FParse::Param(FCommandLine::Get(),TEXT("NoSteam"));
    return bRequested && !bFinished;
}

bool FWatchPerformance::Update(APlayerController* PC,float DeltaSeconds,const TCHAR* Scenario,bool bReady)
{
    if (!Active() || !PC || !PC->IsLocalController() || !PC->GetWorld() || !GDynamicRHI) return false;
    auto* Client=PC->GetWorld()->GetGameViewport();
    if (!Client) return false;
    if (!Run) Run=MakeShared<FWatchBenchRun>();
    if (!Run->Advance(Current,*Client,DeltaSeconds,Scenario,bReady)) return false;
    if (++Current>=Run->Scenes)
    {
        bFinished=true;
        const bool bPassed=Run->Save();
        UE_LOG(LogWatchBench,Display,TEXT("LASTWATCH BENCHMARK %s"),bPassed ? TEXT("PASS") : TEXT("INVALID"));
        FPlatformMisc::RequestExit(false);
    }
    return true;
}
