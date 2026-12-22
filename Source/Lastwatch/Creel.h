#pragma once

#include "Valley.h"

// One personal line. Seed, world day and slot determine the fish's
// behaviour on both sides of the network. Only the server accepts a strike.
namespace Watch::Creel
{
inline constexpr Wild::Point Station{-5.03f,11.42f};
inline constexpr float Reach=2.25f, Slack=2.5f;
inline constexpr float Chill=2.f, Recovery=25.f;
inline constexpr int Held=201, Spent=202, MaxRank=2;
inline constexpr int ReelStart=121;

inline bool inReach(float x,float y,float radius=Reach)
{
    return Wild::Detail::length2(Station.x-x,Station.y-y)<=radius*radius;
}

inline bool facing(float x,float y,float yaw)
{
    if(!inReach(x,y) || !std::isfinite(yaw)) return false;
    const float dx=Station.x-x,dy=Station.y-y;
    const float angle=yaw*.01745329252f;
    return dx*std::cos(angle)+dy*std::sin(angle)>=.6428f*std::sqrt(dx*dx+dy*dy);
}

struct Cast
{
    unsigned seed;
    int day,slot;
    bool grubs;
};

enum Event : int
{
    None, CastOff, Nibble, Hooked, Landed, EarlyHook, LateHook, EarlyReel, LateReel, Already
};

struct Window
{
    float start,end,span;
    bool reverse;
};

inline Window window(Cast plan,int rank,bool reel)
{
    // Keep the timing stable on a retry so the player can learn the tells.
    Wild::Detail::Draws rng{plan.seed^(unsigned(plan.day)*0x9e3779b9u)^(unsigned(plan.slot)*0x85ebca6bu)};
    const unsigned cue=rng.next(), pull=rng.next();
    if(reel)
    {
        const float start=.74f+.12f*float(pull%10u);
        return {start,start+(rank>=2 ? .81f:.65f),2.91f,(pull&16u)!=0};
    }
    const float start=1.76f+.14f*float(cue%10u);
    const float end=start+.82f+(rank>=1 ? .18f:0.f)+(plan.grubs ? .32f:0.f);
    // A keeper can turn the soil while a teammate already has a line
    // out. Extend the target without sending the pointer backwards.
    return {start,end,start+1.54f,false};
}

// Pack time and stage into one byte. An active byte is the start of a
// 40 ms interval. The unquantized clock stays authoritative on the server.
struct Line
{
    int code=0,rank=0;
    float elapsed=0;

    bool valid() const
    {
        return rank>=0 && rank<=MaxRank && code>=0 && code<=Spent && (code<Held || rank>0);
    }
    bool active() const { return code>0 && code<Held; }
    bool held() const { return code==Held; }
    bool reeling() const { return active() && code>=ReelStart; }
    void cancel() { if(active()) { code=0; elapsed=0; } }
    void dawn() { code=0; elapsed=0; }

    // Leave a small margin for a remote player's last displayed sample
    // to reach the server. No input supplies a timestamp or a success bit.
    static constexpr float Grace=.10f;

    Event use(Cast plan)
    {
        if(!valid() || code>=Held) return Already;
        if(!active())
        {
            code=1;
            elapsed=0;
            return CastOff;
        }
        const bool reel=reeling();
        const Window w=window(plan,rank,reel);
        const float t=elapsed;
        cancel();
        if(t<w.start) return reel ? EarlyReel:EarlyHook;
        if(t>w.end+Grace) return reel ? LateReel:LateHook;
        if(!reel)
        {
            code=ReelStart;
            return Hooked;
        }
        rank=std::min(MaxRank,rank+1);
        code=Held;
        return Landed;
    }

    Event tick(Cast plan,float dt)
    {
        if(!active() || !std::isfinite(dt) || dt<=0.f) return None;
        const bool reel=reeling();
        const Window w=window(plan,rank,reel);
        const float from=elapsed;
        elapsed+=dt;
        if(elapsed>w.end+Grace)
        {
            cancel();
            return reel ? LateReel:LateHook;
        }
        code=(reel ? ReelStart:1)+int(elapsed*25.f);
        if(!reel && ((from<.86f && elapsed>=.86f) ||
            (w.start>2.4f && from<w.start-.58f && elapsed>=w.start-.58f))) return Nibble;
        return None;
    }

    // Gate health, daylight and ownership are checked by the caller.
    bool dress(int& bait,int lane)
    {
        if(!held() || lane<0 || lane>2 || (bait&(1<<lane))) return false;
        bait|=1<<lane;
        code=Spent;
        return true;
    }

    bool supper(float& hp)
    {
        if(!held() || !(hp>0 && hp<50)) return false;
        hp+=Recovery;
        code=Spent;
        return true;
    }
};

inline bool snare(int& bait,int lane,float& chill)
{
    if(lane<0 || lane>2 || !(bait&(1<<lane))) return false;
    bait&=~(1<<lane);
    chill=std::max(chill,Chill);
    return true;
}

// The float dips a little for a nibble, then goes right under for a bite.
// Draw the reel target between low and high in screen coordinates. The
// pointer already changes direction for a fish running right to left.
struct Gauge
{
    float progress=0,low=0,high=0;
    bool reel=false,reverse=false,bite=false;
    float dip=0;
    const char* label="";
    const char* action="";
};

inline Gauge gauge(const Line& line,Cast plan)
{
    Gauge g;
    if(!line.active()) return g;
    g.reel=line.reeling();
    const Window w=window(plan,line.rank,g.reel);
    const float time=(line.code-(g.reel ? ReelStart:1))*.04f;
    const float u=std::clamp(time/w.span,0.f,1.f);
    g.reverse=w.reverse;
    g.progress=w.reverse ? 1.f-u:u;
    g.low=w.reverse ? 1.f-w.end/w.span:w.start/w.span;
    g.high=w.reverse ? 1.f-w.start/w.span:w.end/w.span;
    g.bite=time>=w.start && time<=w.end;
    if(g.reel)
    {
        g.dip=.66f+.21f*std::sin(18.f*time);
        g.label=g.bite ? "Pull now!" : "Reel inside the brass band";
        g.action="Reel";
    }
    else
    {
        const auto twitch=[time](float at){return std::max(0.f,1.f-std::abs(time-at)/.22f);};
        const float nibble=std::max(twitch(.86f),w.start>2.4f ? twitch(w.start-.58f):0.f);
        g.dip=g.bite ? 1.f:.28f*nibble;
        g.label=g.bite ? "Float under! Hook now" : nibble>.3f ? "A nibble. Wait..." : "Wait for the float to go under";
        g.action="Hook";
    }
    if(time>w.end) g.label="Slipping away!";
    return g;
}

inline const char* notice(Event event)
{
    switch(event)
    {
        case CastOff: return "Watch the striped float. Wait until it disappears.";
        case Nibble: return "Just a nibble. Wait for the deep dip.";
        case Hooked: return "Fish on! Reel inside the brass band.";
        case Landed: return "One fish. Bait a full gate or keep it for supper.";
        case EarlyHook: return "Too soon. Wait until the float goes under.";
        case LateHook: return "It slipped the hook. Try again on the deep dip.";
        case EarlyReel: return "The line snapped. Wait for the brass band.";
        case LateReel: return "The fish shook free. Reel inside the brass band.";
        case Already: return "One fish each. Leave the rest for tomorrow.";
        default: return "";
    }
}
}
