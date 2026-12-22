#pragma once

#include "../../WorldFoley.h"
#include "../../WatchGame.h"
#include "../../Road.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace Watch::Foley::Tests
{
    inline int instances(const Frame& frame,Sound sound)
    {
        int count = 0;
        for (int i=0;i<frame.count;++i) if (frame.calls[i].sound==sound) ++count;
        return count;
    }

    inline bool performance()
    {
        Director director;
        int bells=0, giant=0, hand=0, flash=0, steps=0;
        for (int i=0; i<28*37; ++i)
        {
            const float time=i/37.f;
            const Frame frame=director.opening(time,{1.f,0,0});
            bells+=instances(frame,Sound::Alarm);
            giant+=instances(frame,Sound::GiantStep);
            hand+=instances(frame,Sound::Palm);
            steps+=instances(frame,Sound::Dirt);
            if (instances(frame,Sound::Flash))
            {
                ++flash;
                if (time<25.38f || time>25.42f) return false;
            }
            if (director.opening(time,{1.f,0,0}).count!=0) return false;
        }
        return bells==2 && giant==4 && hand==1 && flash==1 && steps==8;
    }

    inline bool play()
    {
        if (surface(1,0,false)!=Sound::Stone || surface(14,0,false)!=Sound::Dirt ||
            surface(14,3,false)!=Sound::Grass || surface(113,Road::center(113),true)!=Sound::Dirt) return false;
        Director director;
        Match match;
        auto& p=match.players[0];
        p.active=true;
        const auto tick=[&](float time,WeatherMix weather=WeatherMix{})
        {
            return director.live(time,{p.x,p.y,0},match,0,false,weather);
        };
        tick(0);
        int steps=0;
        for (int i=1;i<101;++i)
            steps+=instances(tick(i*.01f),Sound::Stone);
        if (steps) return false;
        p.x+=1.1f;
        if (instances(tick(1.2f),Sound::Stone)!=1) return false;
        p.z=.24f; p.vertical=0; // client receives height only
        if (instances(tick(1.24f),Sound::Jump)!=1) return false;
        p.z=.49f;
        if (instances(tick(1.28f),Sound::Jump)!=0) return false;
        p.z=0; p.vertical=0; p.landing=.7f;
        if (instances(tick(1.41f),Sound::Landing)!=1) return false;
        p.landing=0; p.vertical=3.4f; // authoritative player before first height change
        if (instances(tick(1.44f),Sound::Jump)!=1) return false;
        p.vertical=0;
        tick(1.48f);
        p.crouch=.77f;
        if (instances(tick(1.53f),Sound::Clothing)!=1 || instances(tick(1.55f),Sound::Clothing)) return false;
        p.hp=57.f;
        if (instances(tick(1.61f),Sound::Hurt)!=1) return false;
        match.phase=Phase::Night;
        auto& e=match.enemies[0];
        e.alive=true; e.x=p.x+5; e.y=p.y-4; e.kind=1;
        const auto warning=tick(1.7f);
        if (instances(warning,Sound::Ghoul)!=1) return false;
        for (int i=0;i<warning.count;++i)
            if (warning.calls[i].sound==Sound::Ghoul && warning.calls[i].pan>=0) return false;
        if (instances(tick(1.74f),Sound::Ghoul)) return false;
        e=Enemy{}; // omitted enemy slot on a client, default position is far away
        match.core-=11;
        const auto down=tick(1.77f);
        if (instances(down,Sound::Fall)!=1 || instances(down,Sound::Beacon)!=1) return false;
        for (int i=0; i<down.count; ++i)
            if (down.calls[i].sound==Sound::Fall && down.calls[i].pan>=0) return false;
        match.phase=Phase::Day;
        match.day=2;
        if (instances(tick(1.8f),Sound::TownBell)!=1 || instances(tick(1.85f),Sound::TownBell)) return false;
        const WeatherMix storm{.89f,.71f,0,0,.9f};
        return instances(tick(2.f,storm),Sound::Thunder)==1 && instances(tick(2.06f,storm),Sound::Thunder)==0;
    }

    using Samples = std::vector<std::int16_t>;

    struct Levels
    {
        int peak=0;
        double rms=0, width=0;
        explicit Levels(const Samples& data, int first=0, int length=-1)
        {
            const int end=length<0 ? int(data.size()/2) : std::min(first+length,int(data.size()/2));
            for (int i=first;i<end;++i)
            {
                const double l=data[2*i], r=data[2*i+1];
                peak=std::max(peak,int(std::max(std::abs(l),std::abs(r))));
                rms+=l*l+r*r;
                width+=(l-r)*(l-r);
            }
            width=std::sqrt(.5*width/std::max(1.,rms));
            rms=std::sqrt(rms/std::max(1,2*(end-first)))/32768.;
        }
    };

    inline bool textures()
    {
        Samples first(Rate),second(Rate);
        for (int i=0;i<=int(Sound::Recollection);++i)
        {
            Frame frame;
            frame.add(Sound(i),.79f,-.48f);
            Engine engine;
            engine.feed(frame);
            engine.render(second.data(),Rate/2);
            const Levels levels(second);
            if (levels.peak>=24000 || levels.peak<90 || levels.width<.025 || first==second) return false;
            first.swap(second);
        }
        return true;
    }

    // Device-free listening scenes. Scene 0 follows the 28-second opening.
    // Scene 1 moves from the gorge to a short siege and the following dawn.
    inline Samples render(bool opening, bool split=false)
    {
        Engine engine;
        Director director;
        Match match;
        auto& p=match.players[0];
        p.active=true;
        constexpr int Frames=Rate/60;
        Samples data(Rate*2*28);
        for (int i=0;i<28*60;++i)
        {
            const float t=i/60.f;
            Frame frame;
            if (opening)
            {
                const float x=t<2.8f ? -2.13f : t<6 ? -2.13f+(t-2.8f)*1.31f : t<8 ? 2.06f-(t-6)*.67f : .61f;
                frame=director.opening(t,{x,0,t<2.4f ? -38.f : 0.f});
            }
            else
            {
                const bool road=t<6.f;
                p.x=road ? 92.f-5.4f*t : std::min(13.f,1.f+(t-6.f)*3.1f);
                p.y=road ? Road::center(p.x) : std::min(2.85f,std::max(0.f,(t-10.f)*2.34f));
                p.z=t>=1 && t<=1.6f ? (t-1.f)*(1.6f-t)*7.f : 0;
                p.vertical=t>=1 && t<=1.6f ? 18.2f-14.f*t : 0;
                p.crouch=t>=7.2f && t<8.3f ? .8f : 0;
                match.phase=t<12 || t>=23 ? Phase::Day : Phase::Night;
                match.day=t<23 ? 1 : 2;
                auto& foe=match.enemies[0];
                foe.alive=t>=12 && t<22;
                foe.x=26.f-(t-12.f)*1.4f;
                foe.y=t<17 ? -2.f : 5.f;
                foe.kind=t<15 ? 0 : t<18 ? 1 : 2;
                match.gates[1]=t<16.3f ? 60 : 22;
                p.hp=t<20.8f ? 100.f : 78.f;
                WeatherMix storm;
                if (t>13 && t<18) storm={.73f,.78f,0,0,t>13.7f && t<15.f ? 1.f : 0.f};
                frame=director.live(t,{p.x,p.y,road ? 180.f : 0.f},match,0,road,storm);
            }
            engine.feed(frame);
            auto* samples=data.data()+i*Frames*2;
            if (split)
            {
                engine.render(samples,179);
                engine.render(samples+358,Frames-179);
            }
            else engine.render(samples,Frames);
        }
        return data;
    }

    inline bool balanced(const Samples& opening,const Samples& travel)
    {
        const Levels a(opening), b(travel), blast(opening,int(6.49*Rate),Rate/3);
        const Levels contact(opening,int(18.4*Rate),Rate*2), quiet(opening,27*Rate,Rate);
        return a.peak<24000 && b.peak<24000 && a.rms>.005 && b.rms>.003 && a.rms<.085 &&
               b.rms<.07 && a.width>.04 && b.width>.04 && blast.rms>contact.rms*1.7 && quiet.rms<.001;
    }
}
