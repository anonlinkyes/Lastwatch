#pragma once

#include "CoreMinimal.h"
#include "WatchGame.h"
#include <atomic>

// Game thread derives a compact acoustic scene from the shooter's actual
// position. One trigger normally means one take. A delayed snapshot may
// also contain the preceding few rounds, paced at this receiver's cadence.
namespace Watch::Reports
{
    enum class Colour : uint8 { Hard, Wood, Dull };
    enum class Country : uint8 { Town, Trees, Snow, Sand, Shore, Gorge };

    struct Tap
    {
        Colour tone=Colour::Hard;
        int32 left=0,right=0;
        float gainL=0,gainR=0;
    };

    struct Plan
    {
        static constexpr int32 MaxTaps=9;
        Tap taps[MaxTaps];
        Country country=Country::Town;
        float meters=0,pan=0,bed=0;
        int32 returns=0,rounds=0,first=0,spacing=0;
    };

    class Mixer
    {
    public:
        // Both inputs and outputs are in the same time domain as the
        // snapshots. The output is stereo 48 kHz, before master gain.
        Plan render(const Match& world,int32 source,int32 listener,float yaw,
                    int32 recent,uint32 take,TArray<int16>& out);
        void reset();
    private:
        struct Previous
        {
            unsigned seed=0;
            float at=0,lead=0;
            int32 id=-1,serial=0;
        };
        Previous last[PlayerCount];
        TArray<int16> layered,local;
    };

    // One game-thread producer, one audio-thread reader. Overlap-add each
    // accepted waveform into the future timeline. A far report can be in
    // flight while a close burst plays without either voice being stolen.
    class Bus
    {
    public:
        Bus();
        bool send(TArray<int16>& data,double when);
        void travel(); // game thread
        void receive(double now);
        void mix(int16* field,int32 frames);
    private:
        static constexpr uint32 Slots=32;
        struct Message
        {
            TArray<int16> pcm;
            double stamp=0;
            uint32 generation=0;
        };
        Message messages[Slots];
        std::atomic<uint32> head{0},tail{0},generation{0};
        TArray<int32> future;
        int32 cursor=0,remaining=0;
        uint32 playing=0;
    };
}
