#pragma once

#include "../../WatchScore.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace Watch::Score::Tests
{
    struct Meter
    {
        std::int64_t samples = 0;
        double sum = 0, power = 0, side = 0;
        int peak = 0, step = 0;
        int prior[2]{};

        void read(const std::int16_t* data, int frames)
        {
            for (int f=0; f<frames; ++f)
            {
                for (int ch=0; ch<2; ++ch)
                {
                    const int value = data[f*2+ch];
                    peak = std::max(peak,std::abs(value));
                    step = std::max(step,std::abs(prior[ch]-value));
                    prior[ch] = value;
                    sum += value;
                    power += double(value)*value;
                    ++samples;
                }
                const double difference = double(data[f*2])-data[f*2+1];
                side += difference*difference;
            }
        }
        double rms() const { return std::sqrt(power/std::max(1.,double(samples)))/32768.; }
        double width() const { return std::sqrt(.5*side/std::max(1.,power)); }
        bool clean() const
        {
            return rms() > .019 && rms() < .21 && width() > .045 && peak < 28000
                && step < 16000 && std::abs(sum) < 42*samples;
        }
    };

    inline bool scenes()
    {
        Director director;
        Situation s;
        auto cue = [&](float seconds=.016f) { return director.update(s,seconds); };
        s.title = true;
        if (cue()!=Cue::Menu) return false;
        s.prologueSeconds = 1.f;
        if (cue()!=Cue::Journey) return false;
        s.prologueSeconds = 6.f;
        if (cue()!=Cue::Combat) return false;
        s.prologueSeconds = 24.f;
        if (cue()!=Cue::Relic) return false;
        s.prologueSeconds = 27.5f;
        if (cue()!=Cue::Journey) return false;
        s = Situation{};
        if (cue()!=Cue::Village) return false;
        s.x = 14;
        if (cue()!=Cue::Journey) return false;
        s.x = 11;
        if (cue()!=Cue::Journey) return false;
        s.x = 8;
        if (cue()!=Cue::Village) return false;
        s.closeRelic = true;
        if (cue()!=Cue::Relic) return false;
        s.closeRelic = false;
        if (cue(2)!=Cue::Relic || cue(4)!=Cue::Village) return false;
        s.discoveries = 1;
        if (cue()!=Cue::Relic || cue(9)!=Cue::Village) return false;
        s.night = true;
        if (cue()!=Cue::Night) return false;
        ++s.shots;
        if (cue()!=Cue::Combat || cue(5)!=Cue::Combat || cue(1)!=Cue::Night) return false;
        s.danger = true;
        if (cue()!=Cue::Combat) return false;
        s.night = false;
        s.danger = false;
        s.day = 2;
        if (cue()!=Cue::Dawn || cue(10)!=Cue::Dawn || cue(2)!=Cue::Village) return false;
        s.epilogue = true;
        if (cue()!=Cue::Relic) return false;
        s.won = true;
        if (cue()!=Cue::Victory) return false;
        s.won = false;
        s.lost = true;
        return cue()==Cue::Defeat;
    }

    inline bool teamwork()
    {
        Director d;
        Situation s;
        s.night=true;
        s.seed=1048;
        const auto tick=[&](float dt=.02f){ return d.update(s,dt); };
        if(tick()!=Cue::Night) return false;
        s.shotsHeard[1]=37;
        s.nearby=2; // coming into range with an old tally is quiet
        if(tick()!=Cue::Night) return false;
        ++s.shotsHeard[1];
        if(tick()!=Cue::Combat || tick(5.5f)!=Cue::Combat || tick(.3f)!=Cue::Night) return false;
        s.nearby=0;
        ++s.shotsHeard[1];
        if(tick()!=Cue::Night) return false;
        s.night=false; s.day=2;
        if(tick()!=Cue::Dawn) return false;
        s.discoveries=1;
        if(tick(.5f)!=Cue::Dawn) return false;
        s.discoveries=3;
        if(tick(2.f)!=Cue::Dawn || tick(.6f)!=Cue::Relic) return false;
        if(tick(7.7f)!=Cue::Relic || tick(.3f)!=Cue::Village) return false;

        s.day=3;
        if(tick()!=Cue::Dawn) return false;
        s.closeRelic=true;
        if(tick(4)!=Cue::Dawn) return false;
        s.discoveries=7;
        s.closeRelic=false;
        if(tick()!=Cue::Relic || tick(7.9f)!=Cue::Relic) return false;
        s.seed=1049; s.day=4;
        if(tick()!=Cue::Village) return false;
        s.night=true; s.danger=true;
        if(tick()!=Cue::Combat) return false;
        s.seed=1050; s.danger=false;
        return tick()==Cue::Night;
    }

    inline bool synthesis()
    {
        std::vector<std::int16_t> data(2*Rate*Channels);
        std::uint32_t codes[Count]{};
        for (int i=0; i<Count; ++i)
        {
            Renderer renderer;
            renderer.select(Cue(i));
            renderer.render(data.data(),2*Rate);
            Meter levels;
            levels.read(data.data(),2*Rate);
            if (!levels.clean()) return false;
            for (auto sample:data) codes[i] = codes[i]*16777619u + std::uint16_t(sample);
            for (int j=0; j<i; ++j)
                if (codes[i]==codes[j]) return false;
        }
        return true;
    }

    inline bool regions()
    {
        std::vector<std::int16_t> block(2*Rate*Channels);
        for (Cue scene:{Cue::Night,Cue::Dawn})
        {
            std::uint32_t codes[4]{};
            for (int i=0; i<4; ++i)
            {
                Renderer player;
                player.region(i);
                player.select(scene);
                player.render(block.data(),2*Rate);
                const auto info=player.playback();
                if (info.cue!=scene || info.blend!=1 || info.recorded) return false;
                for (auto sample:block) codes[i]=codes[i]*16777619u+std::uint16_t(sample);
                for (int j=0; j<i; ++j) if (codes[i]==codes[j]) return false;
            }
        }
        return true;
    }

    inline bool transitions()
    {
        Renderer bulk, pieces;
        std::array<std::int16_t,2048> a{}, b{};
        Meter meter;
        for (int i=0; i<216; ++i)
        {
            const Cue choice = i<38 ? Cue::Night : i<63 ? Cue::Combat : i<74 ? Cue::Dawn :
                i<78 ? Cue::Menu : i<103 ? Cue::Combat : i<118 ? Cue::Relic : Cue::Journey;
            bulk.select(choice);
            pieces.select(choice);
            if (i==186) { bulk.volume(0); pieces.volume(0); }
            bulk.render(a.data(),1024);
            pieces.render(b.data(),381);
            pieces.render(b.data()+762,643);
            if (a!=b) return false;
            meter.read(a.data(),1024);
        }
        return meter.clean() && std::all_of(a.begin(),a.end(),[](auto x){ return x==0; });
    }

    // Long enough to hold both a quiet intro and a loud second phrase.
    // Compare the production renderer to the same decoded audio without
    // entry compensation. Both must converge before the first loop seam.
    inline bool handoff()
    {
        constexpr int frames=Rate*12, head=44, length=frames*2;
        std::vector<std::uint8_t> riff(length+head,0);
        const auto word=[&](int at,std::uint32_t v)
        {
            for(int i=0;i<4;++i) riff[at+i]=std::uint8_t(v>>(8*i));
        };
        std::memcpy(riff.data(),"RIFF",4); word(4,length+head-8);
        std::memcpy(riff.data()+8,"WAVEfmt ",8); word(16,16);
        word(20,1u+(1u<<16)); word(24,Rate); word(28,2*Rate); word(32,2u+(16u<<16));
        std::memcpy(riff.data()+36,"data",4); word(40,length);
        for(int i=0;i<frames;++i)
        {
            const double tone=std::sin(6.283185307179586*196*i/Rate);
            const auto v=std::uint16_t(int(tone*(i<4*Rate ? 3850:18100)));
            riff[head+2*i]=std::uint8_t(v);
            riff[head+2*i+1]=std::uint8_t(v>>8);
        }
        Wave tuned;
        if(!tuned.decode(riff.data(),riff.size()) || tuned.entryAt(0)<1.28f ||
            tuned.entryAt(6*Rate)>1.f || tuned.entryAt(-1)!=1.f) return false;
        Wave original=tuned;
        original.entry.clear();
        Renderer a,b;
        std::array<std::int16_t,2*960> x{},y{};
        Meter first,reference;
        for(int i=0;i<375;++i)
        {
            a.select(Cue::Village,&tuned); b.select(Cue::Village,&original);
            a.volume(i<335 ? .4f:0.f); b.volume(i<335 ? .4f:0.f);
            a.render(x.data(),960);
            b.render(y.data(),217); b.render(y.data()+434,743);
            if(i<100) { first.read(x.data(),960); reference.read(y.data(),960); }
            if(i>312 && x!=y) return false;
        }
        const auto p=a.playback();
        return first.rms()>reference.rms()*1.26 && first.rms()<reference.rms()*1.32 &&
               p.recorded && p.cursor==375*960 && p.gain<.0001f &&
               std::all_of(x.begin(),x.end(),[](auto v){return v==0;});
    }

    // Mono PCM24, odd-sized metadata and 44.1 kHz. A non-integral number
    // of periods would click if the loop were joined without the splice.
    inline bool replacement()
    {
        constexpr int Length = 44100*3;
        constexpr int RiffHeader = 56;
        std::vector<std::uint8_t> riff(Length+RiffHeader,0);
        auto put = [&](int at, std::uint32_t value)
        {
            for (int i=0; i<4; ++i) riff[at+i] = std::uint8_t(value>>(8*i));
        };
        std::memcpy(riff.data(),"RIFF",4);
        put(4,Length+RiffHeader-8);
        std::memcpy(riff.data()+8,"WAVEfmt ",8);
        put(16,16);
        put(20,1u+(1u<<16));
        put(24,44100);
        put(28,Length);
        put(32,3u+(24u<<16));
        std::memcpy(riff.data()+36,"LIST",4);
        put(40,3);
        std::memcpy(riff.data()+48,"data",4);
        put(52,Length);
        Wave wave;
        if (wave.decode(riff.data(),riff.size())) return false;
        for (int i=0; i<44100; ++i)
        {
            const int value = int(6100000.*std::cos(6.283185307179586*219.5*i/44100));
            const auto word = std::uint32_t(value);
            for (int byte=0; byte<3; ++byte) riff[RiffHeader+3*i+byte] = std::uint8_t(word>>(8*byte));
        }
        if (!wave.decode(riff.data(),riff.size()) || wave.stereo.size()!=Rate*2) return false;
        Renderer music;
        music.select(Cue::Night,&wave);
        std::vector<std::int16_t> data(3*Rate*Channels);
        music.render(data.data(),3*Rate);
        Meter levels;
        levels.read(data.data(),3*Rate);
        if (levels.rms()<.055 || levels.rms()>.16 || levels.width()>.001 || levels.step>420) return false;
        Wave bad;
        if (bad.decode(riff.data(),riff.size()-1)) return false;
        put(40,0xffffffffu);
        return !bad.decode(riff.data(),riff.size()) && bad.stereo.empty();
    }
}
