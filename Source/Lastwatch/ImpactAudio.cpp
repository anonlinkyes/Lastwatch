#include "ImpactAudio.h"

#include "WatchCollision.h"
#include <cmath>

namespace Watch::ImpactAudio
{
    namespace
    {
        using Surface=Collision::Material;

        Face identify(Surface surface,const FVector& end,const Match& world)
        {
            switch(surface)
            {
                case Surface::Wood: return Face::Timber;
                case Surface::Metal: return Face::Iron;
                case Surface::Cloth: return Face::Canvas;
                case Surface::Sand: return Face::Sand;
                case Surface::Ice: return Face::Ice;
                case Surface::Ground: return Face::Soil;
                case Surface::Stone:
                {
                    // The iron outcrop is friable rock. Its fracture sounds
                    // different from the well and the stone footings.
                    const auto& vein=world.map.works[Reclaim::Vein];
                    const double x=.01*end.X-vein.x, y=.01*end.Y-vein.y;
                    if(world.seed && x*x+y*y<.57*.57 && end.Z<112.) return Face::Shale;
                    return Face::Masonry;
                }
                default: return Face::None;
            }
        }

        uint32 draw(uint32& state)
        {
            state^=state<<13;
            state^=state>>17;
            state^=state<<5;
            return state;
        }

        int32 frames(float seconds) { return FMath::RoundToInt(seconds*Rate); }
    }

    Strike locate(int32 weapon,Surface surface,const FVector& start,const FVector& end,
                  const FVector& normal,const FVector& ear,float yaw,bool local,const Match& world)
    {
        if(!Arsenal::valid(weapon) || !FMath::IsFinite(yaw) || ear.ContainsNaN() ||
           start.ContainsNaN() || end.ContainsNaN() || normal.ContainsNaN()) return {};
        const Face face=identify(surface,end,world);
        if(face==Face::None) return {};
        const FVector beam=end-start;
        const FVector offset=end-ear;
        const float travel=float(.01*beam.Size());
        const float range=float(.01*offset.Size());
        if(!(range<32.f && travel>.001f && travel<90.f)) return {};
        const float radians=FMath::DegreesToRadians(yaw);
        const double c=FMath::Cos(radians),s=FMath::Sin(radians);
        const FVector bearing=offset.GetSafeNormal();
        const float pan=float(-s*bearing.X+c*bearing.Y);
        const float behind=FMath::Max(0.f,-float(c*bearing.X+s*bearing.Y));
        const float graze=1.f-FMath::Clamp(float(FMath::Abs(beam.GetSafeNormal()|normal.GetSafeNormal())),0.f,1.f);
        const auto family=Arsenal::get(weapon).family;
        float speed=810.f, power=1.f;
        switch(family)
        {
            case Arsenal::Family::Pistol: speed=355.f; power=.75f; break;
            case Arsenal::Family::SMG: speed=392.f; power=.52f; break;
            case Arsenal::Family::Shotgun: speed=404.f; power=1.06f; break;
            case Arsenal::Family::Melee: speed=0; power=weapon==15 ? 1.04f:.91f; break;
            default: break;
        }
        // Both legs matter for a teammate firing *past* the observer.
        // The game already waits for the blade's actual contact frame.
        const float delay=range/343.f+(speed>0 ? travel/speed:0.f);
        const float nearGun=local && speed>0 ? .72f+.28f*FMath::SmoothStep(0.f,.036f,delay):1.f;
        const float falloff=(1.f-FMath::SmoothStep(21.f,32.f,range))/FMath::Sqrt(1.f+.032f*range*range);
        const float level=power*nearGun*falloff*(1.f-.28f*graze);
        if(level<.023f) return {};
        const float air=(1.f-.47f*behind)/(1.f+.033f*range);
        return {face,weapon,frames(delay),level,pan,air,graze,local};
    }

    void Batch::add(const Strike& strike)
    {
        if(strike.material==Face::None || !Arsenal::valid(strike.weapon) || !(strike.gain>0)) return;
        if(count<Limit) { hits[count++]=strike; return; }
        int32 weakest=0;
        for(int32 i=1;i<count;++i)
            if(hits[i].priority()<hits[weakest].priority()) weakest=i;
        if(strike.priority()>hits[weakest].priority()) hits[weakest]=strike;
    }

    float Mixer::Voice::between(float low,float high)
    {
        return low+(high-low)*(float(draw(random)>>8)*(1.f/16777216.f));
    }

    float Mixer::Layer::tick(int32 frame,uint32& dice)
    {
        const float mode=a*z1+b*z2;
        z2=z1;
        z1=mode;
        if(noise)
        {
            // Width-normalized resonator excited by independent air pulses.
            const float white=(float(draw(dice)>>8)*(1.f/16777216.f)-.5f)*3.464102f;
            z1+=white-x2;
            x2=x1;
            x1=white;
            gain*=decay;
            return gain*z1*FMath::Min(1.f,float(frame-start+1)*ramp);
        }
        return z2;
    }

    void Mixer::Voice::add(float time,float hz,float life,float amount,float width,float attack)
    {
        if(count>=MaxLayers) return;
        Layer& mode=layers[count++];
        mode.noise=width>0;
        mode.start=frames(time);
        mode.stop=mode.start+frames(6.f*life);
        stop=FMath::Max(stop,mode.stop);
        mode.decay=std::exp(-1.f/(life*Rate));
        const float w=6.2831853f*hz*pitch*between(.981f,1.019f)/Rate;
        const float weight=amount*between(.91f,1.07f);
        if(mode.noise)
        {
            const float alpha=std::sin(w)*.5f/width;
            mode.a=2.f*std::cos(w)/(1.f+alpha);
            mode.b=(alpha-1.f)/(1.f+alpha);
            mode.gain=weight*std::sqrt(alpha/(1.f+alpha));
            mode.ramp=1.f/FMath::Max(1.f,attack*Rate);
        }
        else
        {
            mode.a=2.f*mode.decay*std::cos(w);
            mode.b=-mode.decay*mode.decay;
            mode.z1=weight*std::sin(w);
        }
    }

    void Mixer::Voice::scatter(float start,float span,float hz,float levelIn,int32 n)
    {
        // A handful of fragments are audible. Later ones are lighter and
        // softer, with irregular contact spacing rather than a pitched roll.
        for(int32 i=0;i<n;++i)
        {
            const float t=(float(i)+between(.1f,.9f))/float(n);
            const float at=start+span*t*t;
            const float f=hz*between(.67f,1.49f);
            const float amount=levelIn*(1.f-.72f*t);
            add(at,f,between(.001f,.0046f),amount,between(.8f,3.6f));
            if(i<2) add(at+.0003f,f*.58f,between(.004f,.011f),amount*.86f);
        }
    }

    void Mixer::Voice::begin(const Strike& hit,uint32 seed,float scale)
    {
        *this=Voice{};
        random=seed ? seed:7;
        age=-hit.delay;
        level=hit.gain*scale*between(.93f,1.03f);
        const float side=FMath::Clamp(hit.pan,-1.f,1.f);
        lGain=std::sqrt(1.f-.82f*side);
        rGain=std::sqrt(1.f+.82f*side);
        // Ear spacing and head shadow. Leave both channels intact when
        // directly ahead, and roll treble off the far ear continuously.
        lDelay=FMath::RoundToInt(27.f*FMath::Max(0.f,side));
        rDelay=FMath::RoundToInt(27.f*FMath::Max(0.f,-side));
        lFilter=.11f+.78f*hit.brightness*(1.f-.54f*FMath::Max(0.f,side));
        rFilter=.11f+.78f*hit.brightness*(1.f-.54f*FMath::Max(0.f,-side));
        const auto family=Arsenal::get(hit.weapon).family;
        const bool blade=family==Arsenal::Family::Melee;
        const bool hammer=hit.weapon==15;
        const bool small=family==Arsenal::Family::Pistol || family==Arsenal::Family::SMG;
        pitch=between(.955f,1.047f)*(small ? 1.125f : hammer ? .76f : blade ? .89f:1.f);
        const float glance=hit.graze;

        if(blade)
        {
            // Handle flex, edge bite and drag. A hammer presents a broad
            // face instead of leaving a blade's narrow rasp.
            add(0,hammer ? 102.f:158.f,.032f,.271f);
            add(.0007f,293,.023f,.149f,.92f);
            if(!hammer)
            {
                add(.001f,hit.weapon==13 ? 3651.f:2388.f,.034f,.087f);
                add(.007f,1640,.022f,.068f+glance*.036f,1.47f,.003f);
            }
        }
        else
        {
            add(0,small ? 4358.f:3512.f,.0026f,.146f,1.06f);
            add(.0006f,612,.0043f,.109f,.86f);
            if(family==Arsenal::Family::Shotgun)
                scatter(.0004f,.014f,2530,.135f,5);
        }

        switch(hit.material)
        {
            case Face::Timber:
                // Broad plank flex under a short dry snap, then splinters.
                add(.0002f,265,.041f,.224f);
                add(.001f,534,.026f,.119f);
                add(.001f,1355,.008f,.161f,1.16f);
                add(.0073f,2416,.006f,.127f,3.71f);
                add(.011f,893,.017f,.086f);
                scatter(.013f,.195f,2410,.104f,6);
                break;
            case Face::Iron:
                // Rather than a single bell pitch, use inharmonic modes of
                // a short heavy fitting held between two wooden supports.
                add(0,440,.043f,.128f);
                add(.0003f,927,.095f,.168f);
                add(.0003f,951,.062f,.079f);
                add(.0008f,2163,.045f,.124f);
                add(.0012f,3592,.024f,.092f);
                add(.002f,5760,.008f,.093f,1.44f);
                add(.006f,4556,.019f,.018f+glance*.091f,5.32f);
                scatter(.019f,.077f,3100,.037f,3);
                break;
            case Face::Shale:
                add(.0004f,321,.021f,.122f);
                add(.0011f,1810,.009f,.154f,1.3f);
                add(.006f,2453,.014f,.082f);
                add(.012f,3148,.011f,.096f);
                add(.026f,721,.008f,.059f,.88f);
                scatter(.011f,.176f,2910,.116f,8);
                break;
            case Face::Masonry:
                add(.0006f,205,.023f,.197f);
                add(.0004f,483,.017f,.099f);
                add(.0014f,1135,.009f,.157f,1.4f);
                add(.009f,2167,.005f,.117f,1.28f);
                scatter(.015f,.106f,1790,.081f,4);
                break;
            case Face::Ice:
                add(.0003f,675,.017f,.113f);
                add(.0007f,2755,.010f,.112f,1.72f);
                add(.001f,3340,.022f,.11f);
                add(.012f,4015,.034f,.083f);
                add(.024f,5308,.019f,.055f);
                add(.037f,6910,.011f,.052f,3.6f);
                scatter(.014f,.142f,4260,.086f,7);
                break;
            case Face::Soil:
                add(0,148,.024f,.176f);
                add(.0004f,335,.014f,.165f,.72f);
                add(.003f,867,.021f,.091f,1.29f);
                scatter(.014f,.116f,1392,.042f,4);
                break;
            case Face::Sand:
                add(0,126,.021f,.133f);
                add(.0004f,250,.014f,.131f,.81f);
                add(.0008f,1280,.018f,.077f,1.42f);
                add(.009f,3506,.028f,.064f,1.19f,.006f);
                scatter(.019f,.132f,3859,.026f,7);
                break;
            case Face::Canvas:
                // Tensioned canvas, soft packed straw and a short delayed
                // knock through the pole supporting Bram's practice coat.
                add(.0003f,194,.035f,.215f);
                add(.001f,593,.011f,.162f,.82f);
                add(.002f,1570,.007f,.129f,1.58f);
                add(.009f,636,.017f,.073f,.78f);
                add(.018f,2875,.028f,.063f,1.16f,.004f);
                add(.042f,367,.026f,.074f);
                add(.043f,830,.012f,.039f,1.54f);
                scatter(.018f,.105f,3947,.046f,5);
                break;
            default: break;
        }
        stop+=40;
    }

    void Mixer::Voice::next(float& l,float& r)
    {
        if(age<0) { ++age; return; }
        float mono=0;
        for(int32 i=0;i<count;)
        {
            auto& layer=layers[i];
            if(age>=layer.stop) { layer=layers[--count]; continue; }
            if(age>=layer.start) mono+=layer.tick(age,random);
            ++i;
        }
        history[age&31]=mono*level;
        lEar+=lFilter*(history[(age+32-lDelay)&31]-lEar);
        rEar+=rFilter*(history[(age+32-rDelay)&31]-rEar);
        l+=lGain*lEar;
        r+=rGain*rEar;
        if(++age>=stop) stop=0;
    }

    void Mixer::feed(const Batch& batch,bool relocate)
    {
        if(relocate)
            for(auto& voice:voices) voice.stop=0;
        if(!batch.count) return;
        const float gain=1.f/std::sqrt(1.f+.68f*(batch.count-1));
        for(int32 i=0;i<batch.count;++i)
        {
            const auto& hit=batch.hits[i];
            // Keep three slots available to the local player. Don't steal
            // a ringing voice or interrupt a shot already crossing the yard.
            const int32 first=hit.local ? 0:3;
            for(int32 j=first;j<int32(UE_ARRAY_COUNT(voices));++j)
            {
                if(voices[j].stop) continue;
                voices[j].begin(hit,0x1fe458d3u+(++serial)*0x54e83c5du,gain);
                break;
            }
        }
    }

    int32 Mixer::active() const
    {
        int32 count=0;
        for(const auto& voice:voices) count+=int32(voice.stop>0);
        return count;
    }

    void Mixer::mix(int16* stereo,int32 count)
    {
        if(!stereo || count<=0 || !active()) return;
        // Preserve existing Foley at unity. The contact layer uses only
        // spare headroom, with a soft shoulder during concentrated volleys.
        const auto blend=[](int16 original,float impact)
        {
            const float room=1.f-FMath::Abs(float(original))/32768.f;
            const float signal=9690.f*impact/std::sqrt(1.f+1.57f*impact*impact);
            return int16(float(original)+room*signal);
        };
        for(int32 i=0;i<count;++i)
        {
            float l=0,r=0;
            for(auto& voice:voices) if(voice.stop) voice.next(l,r);
            stereo[2*i]=blend(stereo[2*i],l);
            stereo[2*i+1]=blend(stereo[2*i+1],r);
        }
    }
}
