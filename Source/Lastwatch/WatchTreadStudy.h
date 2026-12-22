#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "HunterStudy.h"
#include "WorldFoley.h"
#include "Audio.h"
#include "Misc/FileHelper.h"

// Follow a single target with the live pose, terrain, view and audio director.
// Only the scripted path is synthetic. Keep speaker latency out of this test.
struct FWatchTreadStudy
{
    static constexpr int32 First=860, Count=18;
    static bool Includes(int32 Id) { return Id>=First && Id<First+Count; }
    int32 Rate=60;
    bool Stop=false,Injury=false;
    int32 Unplanted=0;
    // Three different phases of the run cycle at the time of the hit.
    static constexpr float Onset[]={2.f,1.9f,2.2f};
    int32 Trial=0,Events=0,Drags=0,Contacts=0;
    double PeakGap=0,PeakSlide=0;
    FString Rows;
    TUniquePtr<Watch::Foley::Engine> Mix;
    TArray<int16> PCM;
    static constexpr float Speed[]={1.12f,.42f,2.94f,1.64f,0.f,0.f};

    void Start(Watch::Match& M,int32 Id,float& Yaw,float& Pitch)
    {
        Trial=Id-First;
        Unplanted=Events=Drags=Contacts=0;
        PeakGap=PeakSlide=0;
        Rows=TEXT("frame,cycle,leftX,leftY,leftHeight,rightX,rightY,rightHeight,side,cueX,cueY,step,drag,delayMs,peakPCM\n");
        Mix=MakeUnique<Watch::Foley::Engine>();
        PCM.Reset();
        auto& P=M.players[0];
        P.x=3.6f; P.y=1.4f; Yaw=0; Pitch=-11;
        M.phase=Watch::Phase::Night;
        M.twilight=.19f;
        M.nightLeft=30;
        auto& Foe=M.enemies[0];
        Foe.alive=true;
        Foe.kind=Trial%3;
        Foe.crippled=Trial/3==1;
        Foe.attack=0;
        M.clock=32;
        Move(M,0);
    }

    void Move(Watch::Match& M,int32 Frame)
    {
        const float Elapsed=FMath::Max(0.f,(float(Frame)-.4f*Rate)/Rate);
        const float T=Stop ? FMath::Min(1.7f,Elapsed) : Elapsed;
        const int32 Gait=Trial/3;
        auto& Foe=M.enemies[0];
        M.clock=32+float(Frame)/Rate;
        if(Gait==3)
        {
            const float Angle=T*Speed[Gait]/1.48f;
            Foe.x=7.34f+1.48f*FMath::Cos(Angle);
            Foe.y=1.4f+1.48f*FMath::Sin(Angle);
            Foe.yaw=90.f+FMath::RadiansToDegrees(Angle);
        }
        else
        {
            Foe.x=7.45f;
            const float Hit=Onset[Trial%3];
            if(Injury) Foe.crippled=T>=Hit;
            Foe.y=1.4f+Speed[Gait]*((Injury?FMath::Min(T,Hit):T)-1.8f);
            if(Injury && T>Hit) Foe.y+=Speed[1]*(T-Hit);
            Foe.yaw=90.f+(Gait==4?T*100.f:0.f);
        }
        // Keep the listener alongside the straight sprint, inside the
        // audible distance of all three creatures, without rotating the rig.
        if(Gait<3) M.players[0].y=Foe.y;
    }

    bool Record(int32 Frame,const Watch::HunterStudy::FSample& Pose,const FString& Out)
    {
        using namespace Watch::Foley;
        if(Pose.Kind!=Trial%3 || !Pose.Audio) return false;
        Watch::Foley::Frame Steps;
        bool Drag=false;
        float Delay=0;
        for(int32 I=0;I<Pose.Audio->count;++I)
        {
            const auto& Call=Pose.Audio->calls[I];
            if(Call.sound<Sound::HuskStep || Call.sound>Sound::ToeDrag)continue;
            Steps.calls[Steps.count++]=Call;
            Drag=Call.sound==Sound::ToeDrag;
            Delay=1000.f*Call.delay;
        }
        const int32 Side=Pose.StepSide;
        // A run has a flight phase. Walking, dragging a leg, turning
        // and settling into idle should always have a supporting foot.
        const bool Hurt=Injury && Frame>=Rate*(.4f+Onset[Trial%3]+.16f);
        if((Trial/3!=2 || Hurt) && FMath::Min(Pose.Height[0],Pose.Height[1])>.05)++Unplanted;
        if(Frame>=Rate)
        {
            if(Side>=0)++Contacts;
            if(Steps.count>0)
            {
                ++Events;
                if(Drag) ++Drags;
                if(Side<0 || Side>1 || Steps.count!=1) return false;
                PeakGap=FMath::Max(PeakGap,FMath::Abs(Pose.Height[Side]));
                PeakSlide=FMath::Max(PeakSlide,FVector::Dist2D(Pose.Sole[Side],Pose.StepPoint));
            }
        }
        Mix->feed(Steps);
        constexpr int32 Channels=2;
        const int32 LargeBlock=Watch::Foley::Rate/Rate;
        const int32 StartIndex=PCM.AddUninitialized(Channels*LargeBlock);
        Mix->render(PCM.GetData()+StartIndex,LargeBlock);
        int32 Peak=0;
        for(int32 I=StartIndex;I<PCM.Num();++I)Peak=FMath::Max(Peak,FMath::Abs(int32(PCM[I])));
        Rows+=FString::Printf(TEXT("%d,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%d,%d,%.3f,%d\n"),
            Frame,Pose.Cycle,Pose.Sole[0].X,Pose.Sole[0].Y,Pose.Height[0],
            Pose.Sole[1].X,Pose.Sole[1].Y,Pose.Height[1],Side,Pose.StepPoint.X,Pose.StepPoint.Y,Steps.count,int32(Drag),Delay,Peak);
        if(Frame+1<4*Rate) return true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH TREAD trial=%d rate=%d kind=%d gait=%d steps=%d audible=%d drags=%d gapCm=%.3f offsetCm=%.3f air=%d"),
            Trial,Rate,Trial%3,Trial/3,Contacts,Events,Drags,PeakGap,PeakSlide,Unplanted);
        const FString Stem=Out/FString::Printf(TEXT("Tread%02d-%d"),Trial,Rate);
        TArray<uint8> Wave;
        SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16),Channels,Watch::Foley::Rate);
        const bool Saved=FFileHelper::SaveStringToFile(Rows,*(Stem+TEXT(".csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
            FFileHelper::SaveArrayToFile(Wave,*(Stem+TEXT(".wav")));
        Mix.Reset();
        // This isolated mix has no competing creatures. Every contact
        // should have an audible cue grounded under the right foot.
        return Saved && !Unplanted && Contacts==Events && PeakGap<.05 && PeakSlide<.05 &&
            (Trial/3==5 ? !Events : Events>0) && (Trial/3==1 || Injury ? Drags>0 : !Drags);
    }
};
#endif
