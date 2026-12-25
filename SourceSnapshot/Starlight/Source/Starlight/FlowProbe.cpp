/*
星穹 0.12.1  |  FieldRoute 低开销诊断  |  Win64 / UE 5.9
这是可另存为 Starlight/Source/Starlight/FlowProbe.cpp 的完整翻译单元，接入脚本为 Notes/Probe.py。
仅在新分支接入。下方注释给出四处接线和复核规则。当前只读查过本机源码和日志，未编译或实测。
既有 Build.cs 已依赖 Core、CoreUObject、Engine、RenderCore、RHI、AudioMixer。
没有编辑器专属 API。没有渲染栅栏、GPU 查询等待、每帧文件写入、音频重置或清缓存。

1. AstralMode.h 保持 AstralMode.generated.h 为最后一个 include。在类定义之前加

struct FAsterFlowProbe;

在 AAstralWalker 的 public 区域加以下普通 C++ 成员，不加 UPROPERTY/UFUNCTION

 TSharedPtr<FAsterFlowProbe, ESPMode::ThreadSafe> FlowProbe;
 void StartFlowProbe();
 void WarmFlowProbe(int32 Phase);
 void SampleFlowProbe(int32 N, double Now, double DtMs);
 void EndFlowProbe(bool bCompleted);

2. AstralMode.cpp 的 AAstralWalker::BeginPlay，保留原初始化。
在 IFileManager::Get().MakeDirectory(*ShotFolder,true) 之后、WarmRoomEffects() 之前加

 StartFlowProbe();

保留原有 if(!FlowLegacy)WarmRoomEffects();，在 CreateCampus() 前后分别加

 if (FlowProbe) WarmFlowProbe(-2);
 CreateCampus();
 if (FlowProbe) WarmFlowProbe(-3);

flow_boot.csv 包含注册后基线 -1、预热后 -2、建校后 -3、最初各次 FieldTest -4、跨过 3 秒 -5。
阶段 -1 到 -3 往往是同一帧内的书签，-3 到初次 -4 包含后续 BeginPlay 与调度。
第一段完整的 FieldTest 间隔从第一个 -4 到第二个 -4。-5 和 flow.csv 的 n=0 同时刻。
字段 n 在两张表分别从 0 计，每张表的第 0 行都只作基准。路线上报不含三秒预热。
记录起点是 BeginPlay，不含进程创建、资源挂载或更早的启动时间。

3. Field.cpp 的 FieldTest 保留 Elapsed、EndRecord、读目标表和 FieldRecord 的原顺序。
在原 if(Elapsed<3)return; 之前加

 if (FlowProbe && Elapsed < 3) WarmFlowProbe(-4);

在 double Now=FPlatformTime::Seconds(); 之后、原 if(LastFrame>0&&Now>LastFrame) 之前加

 if (FlowProbe && LastFrame == 0.) SampleFlowProbe(0, Now, 0.);

在原 Times.Add(...) 和 FrameAreas.Add(Area()) 之后、原 ASTER SLOW 阈值判断之前加

 if (FlowProbe) SampleFlowProbe(Times.Num(), Now, Times.Last());

不要移走原 LastFrame=Now、长帧日志或任何平台等待/门禁逻辑。不要等到 Point++ 之后才采样。
在 FieldFinish 写出 journey.csv 后、设置 EndRecord 之前加

 EndFlowProbe(AllDone);

4. 新分支 AstralMode.cpp 已有 AAstralWalker::EndPlay，在 Super::EndPlay(Reason) 之前加

 EndFlowProbe(false);

正常结算已释放探针，第二次调用直接返回。中途正常结束只留 flow_partial.csv。
每个运行必须用新的 -UserDir。重复使用会被拒绝。崩溃/强杀时没有最终 CSV，不判通过。
*/

#include "AstralMode.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/CoreDelegates.h"
#include "Containers/StringConv.h"
#include "Serialization/Archive.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "GPUProfiler.h"
#include "PipelineStateCache.h"
#include "UObject/UObjectGlobals.h"
#include "AudioDeviceNotificationSubsystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include <atomic>

#if CSV_PROFILER_STATS
CSV_DEFINE_CATEGORY(AsterFlowJoin, true);
#endif

struct FAsterFlowProbe
{
    // At 90 samples/s this permits >48 minutes. Covers a 2100 s tour.
    static constexpr int32 Limit = 262144;
    struct FSignals
    {
        std::atomic<uint32> Requests{0}, SyncLoads{0}, Flushes{0};
        std::atomic<uint32> Defaults{0}, Swaps{0};
    };
    struct FRow
    {
        double TickS = 0., IntervalMs = 0.;
        uint64 Frame = 0, LastGC = 0;
        int32 Target = 0, Async = 0, Precompile = 0;
        uint32 GT = 0, GTWait = 0, GTCritical = 0, RT = 0, RTWait = 0, RTCritical = 0;
        uint32 RHIWork = 0, Swap = 0, Gpu = 0;
        uint32 Created = 0, GfxHitches = 0, ComputeHitches = 0, PrecachedHitches = 0;
        uint32 PrecacheActive = 0, Requests = 0, SyncLoads = 0, Flushes = 0, Defaults = 0, Swaps = 0;
        uint64 HistoryMax = 0;
        int32 HistoryCount = 0, HistoryGap = 0;
        float X = 0, Y = 0, FootZ = 0;
        int32 Night = 0, Lift = 0;
    };

    TArray<FRow> Rows, Warm;
    TSharedRef<FSignals, ESPMode::ThreadSafe> Signals = MakeShared<FSignals, ESPMode::ThreadSafe>();
    TWeakObjectPtr<UAudioDeviceNotificationSubsystem> AudioSubsystem;
    FDelegateHandle AsyncHandle, SyncHandle, FlushHandle, DefaultHandle, SwapHandle;
    FRHIGPUFrameTimeHistory::FState GpuReader;
    bool bEvents = false, bHasAudioHooks = false, bHistory = false, bJoin = false;
    bool bDropped = false, bPrecache = false;
    int32 Mode = 0;

    void Arm()
    {
        check(IsInGameThread());
        Rows.Reserve(Limit);
        Warm.Reserve(4096);
        bEvents = FParse::Param(FCommandLine::Get(), TEXT("FlowEvents"));
        bHistory = FParse::Param(FCommandLine::Get(), TEXT("FlowGPUHistory"));
        bPrecache = PipelineStateCache::IsPSOPrecachingEnabled();
#if CSV_PROFILER_STATS
        bJoin = FParse::Param(FCommandLine::Get(), TEXT("FlowJoin"));
#endif
        if (bEvents)
        {
            // A delivery can occur on another thread. No raw this, actor or UObject
            // is captured. The counters can outlive detachment of a racing callback.
            const auto S = Signals;
            AsyncHandle = FCoreDelegates::GetOnAsyncLoadPackage().AddLambda(
                [S](FStringView){ S->Requests.fetch_add(1, std::memory_order_relaxed); });
            SyncHandle = FCoreDelegates::OnSyncLoadPackage.AddLambda(
                [S](const FString&){ S->SyncLoads.fetch_add(1, std::memory_order_relaxed); });
            FlushHandle = FCoreDelegates::OnAsyncLoadingFlush.AddLambda(
                [S](){ S->Flushes.fetch_add(1, std::memory_order_relaxed); });
            if (GEngine)
            {
                if (auto* Sub = UAudioDeviceNotificationSubsystem::Get())
                {
                    AudioSubsystem = Sub;
                    DefaultHandle = Sub->DefaultRenderDeviceChangedNative.AddLambda(
                        [S](EAudioDeviceChangedRole, const FString&){
                            S->Defaults.fetch_add(1, std::memory_order_relaxed);
                        });
                    SwapHandle = Sub->DeviceSwitchedNative.AddLambda(
                        [S](const FString&){ S->Swaps.fetch_add(1, std::memory_order_relaxed); });
                    bHasAudioHooks = DefaultHandle.IsValid() && SwapHandle.IsValid();
                }
            }
        }
        Mode = int32(bEvents) | (int32(bHasAudioHooks)<<1) | (int32(bHistory)<<2) |
               (int32(bJoin)<<3) | (int32(bPrecache)<<4);
    }

    void Detach()
    {
        check(IsInGameThread());
        if (!bEvents) return;
        if (AsyncHandle.IsValid()) FCoreDelegates::GetOnAsyncLoadPackage().Remove(AsyncHandle);
        if (SyncHandle.IsValid()) FCoreDelegates::OnSyncLoadPackage.Remove(SyncHandle);
        if (FlushHandle.IsValid()) FCoreDelegates::OnAsyncLoadingFlush.Remove(FlushHandle);
        if (auto* Sub = AudioSubsystem.Get())
        {
            if (DefaultHandle.IsValid()) Sub->DefaultRenderDeviceChangedNative.Remove(DefaultHandle);
            if (SwapHandle.IsValid()) Sub->DeviceSwitchedNative.Remove(SwapHandle);
        }
    }

    void Note(int32 N, double Now, double DtMs, int32 Leg, const FVector& P, int32 IsNight, int32 LiftCode, bool bBoot=false)
    {
        auto& Destination = bBoot ? Warm : Rows;
        if (bDropped || Destination.Num() != N || N >= (bBoot ? 4095 : Limit))
        {
            bDropped = true;
            return;
        }
        FRow& R = Destination.AddDefaulted_GetRef();
        R.TickS = Now;
        R.IntervalMs = DtMs;
        R.Frame = GFrameCounter;
        R.LastGC = GLastGCFrame;
        R.Target = Leg;
        R.Night = IsNight;
        R.Lift = LiftCode;
        R.X = float(P.X * .01);
        R.Y = float(P.Y * .01);
        R.FootZ = float(P.Z * .01 - .90);

        // Same engine counters as the unsmoothed unit statistics.
        R.GT = GGameThreadTime;
        R.GTWait = GGameThreadWaitTime;
        R.GTCritical = GGameThreadTimeCriticalPath;
        R.RT = GRenderThreadTime;
        R.RTWait = GRenderThreadWaitTime;
        R.RTCritical = GRenderThreadTimeCriticalPath;
        R.RHIWork = GRHIThreadTime;
        R.Swap = GSwapBufferTime;
        R.Gpu = RHIGetGPUFrameCycles(0);

        const FPSORuntimeCreationStats Stats = PipelineStateCache::GetPSORuntimeCreationStats();
        R.Created = Stats.TotalPSOCreations;
        R.GfxHitches = Stats.GraphicsPSOHitches;
        R.ComputeHitches = Stats.ComputePSOHitches;
        R.PrecachedHitches = Stats.PreviouslyPrecachedPSOHitches;
        R.Precompile = PipelineStateCache::GetNumActivePipelinePrecompileTasks();
        if (bPrecache) R.PrecacheActive = PipelineStateCache::NumActivePrecacheRequests();
        R.Async = GetNumAsyncPackages();

        if (bEvents)
        {
            R.Requests = Signals->Requests.load(std::memory_order_relaxed);
            R.SyncLoads = Signals->SyncLoads.load(std::memory_order_relaxed);
            R.Flushes = Signals->Flushes.load(std::memory_order_relaxed);
            R.Defaults = Signals->Defaults.load(std::memory_order_relaxed);
            R.Swaps = Signals->Swaps.load(std::memory_order_relaxed);
        }
        if (bHistory)
        {
            // Drain only already published entries. No GPU wait. The history
            // has a short CPU critical section, so this is opt-in and bounded.
            for (int32 I=0; I<16; ++I)
            {
                uint64 Cycles = 0;
                const auto Result = GpuReader.PopFrameCycles(Cycles);
                if (Result == FRHIGPUFrameTimeHistory::EResult::Empty) break;
                if (Result == FRHIGPUFrameTimeHistory::EResult::Disjoint) R.HistoryGap = 1;
                ++R.HistoryCount;
                if (Cycles > R.HistoryMax) R.HistoryMax = Cycles;
            }
        }
#if CSV_PROFILER_STATS
        if (!bBoot && bJoin && FCsvProfiler::IsCapturing())
        {
            // 1-based key even for the baseline row. Zero means no emitted tag.
            CSV_CUSTOM_STAT(AsterFlowJoin, FlowKey, N+1, ECsvCustomStatOp::Set);
            CSV_CUSTOM_STAT(AsterFlowJoin, FlowLegKey, Leg+1, ECsvCustomStatOp::Set);
        }
#endif
        if (!bBoot && N == 0 && !Warm.IsEmpty())
        {
            const double Previous = Warm.Last().TickS;
            Warm.Add(R);
            Warm.Last().Target = -5;
            Warm.Last().IntervalMs = (Now-Previous) * 1000.;
        }
    }

    bool Save(const FString& Filename, const TArray<FRow>& Source) const
    {
        TUniquePtr<FArchive> Out(IFileManager::Get().CreateFileWriter(*Filename,FILEWRITE_NoReplaceExisting));
        if (!Out) return false;
        FString Batch;
        Batch.Reserve(256 * 1024);
        Batch += TEXT("n,frame,tick_s,dt_ms,leg,night,lift,x,y,foot_z,gt_ms,gt_wait_ms,gt_cp_ms,rt_ms,rt_wait_ms,rt_cp_ms,rhi_ms,swap_ms,gpu_latest_ms,async_active,last_gc_frame,pso_created_total,gfx_hitch_total,compute_hitch_total,precached_hitch_total,precompile_active,precache_active,async_requests_total,sync_loads_total,flush_total,default_render_total,device_switch_total,gpu_history_count,gpu_history_max_ms,gpu_disjoint,mode\n");
        auto Send = [&]()
        {
            FTCHARToUTF8 Encoded(*Batch);
            Out->Serialize(const_cast<void*>(static_cast<const void*>(Encoded.Get())),Encoded.Length());
            Batch.Reset();
        };
        auto Ms = [](uint32 Cycles){ return double(FPlatformTime::ToMilliseconds(Cycles)); };
        for (int32 I=0; I<Source.Num(); ++I)
        {
            const FRow& R = Source[I];
            Batch.Appendf(TEXT("%d,%llu,%.6f,%.4f,%d,%d,%d,%.3f,%.3f,%.3f,"),
                I,static_cast<unsigned long long>(R.Frame),R.TickS,R.IntervalMs,R.Target,
                R.Night,R.Lift,double(R.X),double(R.Y),double(R.FootZ));
            Batch.Appendf(TEXT("%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,"),
                Ms(R.GT),Ms(R.GTWait),Ms(R.GTCritical),Ms(R.RT),Ms(R.RTWait),
                Ms(R.RTCritical),Ms(R.RHIWork),Ms(R.Swap),Ms(R.Gpu));
            Batch.Appendf(TEXT("%d,%llu,%u,%u,%u,%u,%d,%u,"),
                R.Async,static_cast<unsigned long long>(R.LastGC),R.Created,R.GfxHitches,
                R.ComputeHitches,R.PrecachedHitches,R.Precompile,R.PrecacheActive);
            Batch.Appendf(TEXT("%u,%u,%u,%u,%u,%d,%.4f,%d,%d\n"),
                R.Requests,R.SyncLoads,R.Flushes,R.Defaults,R.Swaps,R.HistoryCount,
                FPlatformTime::ToMilliseconds64(R.HistoryMax),R.HistoryGap,Mode);
            if ((I & 511) == 511) Send();
            if (Out->IsError()) break;
        }
        if (!Batch.IsEmpty() && !Out->IsError()) Send();
        const bool bClosed = Out->Close();
        return bClosed && !Out->IsError();
    }
};

void AAstralWalker::StartFlowProbe()
{
    if (!FieldWalk || FieldReel || FieldViews || FlowProbe || !FParse::Param(FCommandLine::Get(),TEXT("FlowProbe"))) return;
    const FString Dest = FPaths::Combine(ShotFolder,TEXT("flow.csv"));
    if (IFileManager::Get().FileExists(*Dest) || IFileManager::Get().FileExists(*FPaths::Combine(ShotFolder,TEXT("flow_boot.csv"))))
    {
        UE_LOG(LogTemp,Error,TEXT("FLOW existing capture, use a fresh UserDir"));
        return;
    }
    FlowProbe = MakeShared<FAsterFlowProbe,ESPMode::ThreadSafe>();
    FlowProbe->Arm();
    UE_LOG(LogTemp,Display,TEXT("FLOW armed route=%d mode=%d frame=%llu row_bytes=%d"),
        FieldRoute,FlowProbe->Mode,static_cast<unsigned long long>(GFrameCounter),int32(sizeof(FAsterFlowProbe::FRow)));
    WarmFlowProbe(-1);
}

void AAstralWalker::WarmFlowProbe(int32 Phase)
{
    const double Now = FPlatformTime::Seconds();
    const auto& Warm = FlowProbe->Warm;
    const double Dt = Warm.IsEmpty() ? 0. : (Now - Warm.Last().TickS) * 1000.;
    FlowProbe->Note(Warm.Num(),Now,Dt,Phase,GetActorLocation(),int32(Night),0,true);
}

void AAstralWalker::SampleFlowProbe(int32 N, double Now, double DtMs)
{
    FlowProbe->Note(N,Now,DtMs,Point,GetActorLocation(),int32(Night),UnderTravel ? 2 : (Moving ? 1 : 0));
}

void AAstralWalker::EndFlowProbe(bool bCompleted)
{
    if (!FlowProbe) return;
    FlowProbe->Detach();
    const int32 Count = FlowProbe->Rows.Num();
    const bool bBootSaved = FlowProbe->Save(FPaths::Combine(ShotFolder,TEXT("flow_boot.csv")),FlowProbe->Warm);
    const bool bValid = bCompleted && bBootSaved && !FlowProbe->Warm.IsEmpty() &&
                        FlowProbe->Warm.Last().Target == -5 && !FlowProbe->bDropped && Times.Num()>0 &&
                        Count==Times.Num()+1 && Times.Num()==FrameAreas.Num();
    const FString Path = FPaths::Combine(ShotFolder,bValid ? TEXT("flow.csv") : TEXT("flow_partial.csv"));
    const bool bWritten = FlowProbe->Save(Path, FlowProbe->Rows);
    if (bValid && bWritten)
    {
        UE_LOG(LogTemp,Display,TEXT("FLOW complete route=%d baseline=1 samples=%d"),FieldRoute,Count-1);
    }
    else
    {
        UE_LOG(LogTemp,Warning,TEXT("FLOW incomplete route=%d rows=%d intervals=%d dropped=%d saved=%d"),
            FieldRoute,Count,Times.Num(),int32(FlowProbe->bDropped),int32(bWritten));
    }
    FlowProbe.Reset();
}
