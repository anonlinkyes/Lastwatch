#pragma once

#include "CoreMinimal.h"

namespace Watch { struct Match; namespace Collision { enum class Material : int; } }

// One event per confirmed world contact, independent of particle count.
// Game thread work ends at Batch. Synthesis owns no UObject references.
namespace Watch::ImpactAudio
{
    constexpr int32 Rate=48000;
    enum class Face : uint8 { None, Timber, Iron, Masonry, Shale, Ice, Soil, Sand, Canvas };

    struct Strike
    {
        Face material=Face::None;
        int32 weapon=-1, delay=0;
        float gain=0, pan=0, brightness=0, graze=0;
        bool local=false;
        float priority() const { return gain+(local ? 1.f:0.f); }
    };

    Strike locate(int32 weapon,Collision::Material surface,const FVector& start,const FVector& end,
                  const FVector& normal,const FVector& ear,float yaw,bool local,const Match& world);

    struct Batch
    {
        static constexpr int32 Limit=4;
        Strike hits[Limit];
        int32 count=0;
        void add(const Strike& strike);
    };

    // Fixed storage for overlapping shots and chips. No per-hit allocation
    // or extra playback components, even in a ten-player volley.
    class Mixer
    {
    public:
        void feed(const Batch& batch,bool relocate=false);
        void mix(int16* stereo,int32 frames);
        int32 active() const;
    private:
        struct Layer
        {
            int32 start=0, stop=0;
            float a=0, b=0, z1=0, z2=0, x1=0, x2=0, gain=0, decay=0, ramp=0;
            bool noise=false;
            float tick(int32 frame,uint32& dice);
        };
        struct Voice
        {
            static constexpr int32 MaxLayers=26;
            Layer layers[MaxLayers];
            int32 count=0, age=0, stop=0;
            uint32 random=1;
            float level=0, pitch=0;
            float lGain=0,rGain=0,lFilter=0,rFilter=0,lEar=0,rEar=0;
            int32 lDelay=0,rDelay=0;
            float history[32]{};
            void begin(const Strike& hit,uint32 seed,float scale);
            void add(float time,float hz,float life,float amount,float width=0,float attack=.0002f);
            void scatter(float start,float span,float hz,float levelIn,int32 n);
            void next(float& l,float& r);
            float between(float low,float high);
        };
        Voice voices[10];
        uint32 serial=0;
    };
}
