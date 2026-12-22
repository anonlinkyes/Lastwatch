#include "WorldFoley.h"
#include "WatchGame.h"
#include "WatchCollision.h"
#include "Road.h"
#include "Valley.h"
#include "LandscapeRegions.h"
#include "LetterCache.h"
#include "MailRun.h"
#include "Creel.h"
#include "JoSong.h"
#include "JoRhythm.h"
#include "FerryMemories.h"

#include <algorithm>
#include <cmath>

namespace Watch::Foley
{
    namespace Soundstage
    {
        constexpr float Tau = 6.2831853071795864769f;
        static float unit(float value) { return std::clamp(value,0.f,1.f); }

        static float pan(Listener eye, float x, float y)
        {
            const float dx = x-eye.x, dy = y-eye.y;
            const float yaw = eye.yaw*Tau/360.f;
            return (dy*std::cos(yaw)-dx*std::sin(yaw))/std::sqrt(dx*dx+dy*dy+.24f);
        }
        static float range(Listener eye, float x, float y)
        {
            const float dx = x-eye.x, dy = y-eye.y;
            return std::sqrt(dx*dx+dy*dy);
        }

        // Bracken Ferry. Position in the local scene, keyed to the animated
        // props, camera cuts and the giant's contact poses in FallOfHome.
        struct Beat { float time; Sound what; float gain, x, y, pitch; };
        constexpr Beat Opening[] = {
            {.01f,Sound::Lamp,.59f,-1,-.8f,1.f},
            {.47f,Sound::Kindling,.52f,-1,-.8f,1.05f},
            {1.34f,Sound::Lamp,.31f,-1,-.8f,.81f},
            {2.39f,Sound::Alarm,.94f,9,-1,1.f},
            {2.56f,Sound::Clothing,.61f,0,.5f,1.f},
            {3.71f,Sound::Roof,.71f,6,-5,1.02f},
            {4.73f,Sound::Alarm,.66f,9,-1,.99f},
            {5.09f,Sound::Gate,.58f,5,-4,.74f},
            {5.23f,Sound::Distant,.71f,17,2,.8f},
            {6.49f,Sound::Breach,.99f,11,0,1.f},
            {7.18f,Sound::Roof,.71f,6,5,.89f},
            {7.27f,Sound::Bronze,.77f,8,-2,1.f},
            {7.51f,Sound::Gate,.53f,8,-1,.74f},
            {8.30f,Sound::Tumble,.95f,1,-.1f,.93f},
            {9.40f,Sound::GiantStep,.48f,15,-1,.98f},
            {10.2f,Sound::Breathe,.42f,1,0,1.09f},
            {11.1f,Sound::GiantStep,.63f,12,1,1.03f},
            {12.8f,Sound::GiantStep,.82f,9,-1,.95f},
            {13.45f,Sound::Blink,.34f,8,0,1.f},
            {13.9f,Sound::Kindling,.48f,6,-4,.85f},
            {14.5f,Sound::GiantStep,.98f,7,1,.99f},
            {15.1f,Sound::Kneel,.78f,7,-.7f,.95f},
            {16.3f,Sound::Kneel,.53f,6,1,.72f},
            {17.7f,Sound::Palm,.92f,3,1.5f,.9f},
            {18.4f,Sound::Watcher,.59f,5,0,.85f},
            {19.16f,Sound::Blink,.49f,4,0,1.f},
            {19.36f,Sound::Clothing,.34f,1,.35f,.82f},
            {20.31f,Sound::Breathe,.93f,1,0,.82f},
            {21.65f,Sound::Reach,.83f,5,-1.3f,.95f},
            {22.89f,Sound::Watcher,.74f,6,0,1.09f},
            {24.83f,Sound::Sweep,.97f,3,-1.6f,1.f},
            {25.38f,Sound::Flash,.94f,3,0,1.f}
        };
    }

    void Frame::add(Sound sound, float gain, float pan, float pitch, float delay, float secondary,
                        Collision::Material contact, float scrape)
    {
        if (count>=int(calls.size()) || gain<.005f) return;
        const bool carries=sound==Sound::Posthorn || sound==Sound::WhistleReply || sound==Sound::NightHorn;
        calls[count++] = {sound,std::min(gain,1.f),std::clamp(pan,-1.f,1.f),
                          std::clamp(pitch,.5f,1.5f),std::clamp(delay,0.f,carries ? .52f : .25f),
                          secondary>0.f ? std::min(secondary,.75f) : 0.f,contact,std::clamp(scrape,0.f,1.f)};
    }

    Sound surface(float x, float y, bool road)
    {
        if (road)
        {
            const float side = std::abs(y-Road::center(x));
            return side>Road::width(x)-.32f ? Sound::Grass : Sound::Dirt;
        }
        if (x*x+y*y<3.24f*3.24f) return Sound::Stone;
        const float nx=(x-1.34f)/7.02f, ny=y/9.1f;
        if (nx*nx+ny*ny<=1.f) return Sound::Dirt;
        if (x>4.6f)
        {
            const float side = std::min(std::abs(y),std::abs(std::abs(y)-6.f));
            if (side<1.74f) return Sound::Dirt;
            if (side<1.98f) return Sound::Stone;
        }
        return Sound::Grass;
    }

    float Director::roll()
    {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return float(random >> 8)/16777216.f;
    }

    void Director::caseLand(int id, Listener eye, float atX, float atY, float relativeZ, float gain, float secondary,
                        Collision::Material contact, float scrape)
    {
        // The shooter may have moved or turned during the fall. Recalculate
        // propagation from the case at contact, never from the muzzle.
        if (!playing || landingCount>=int(landings.size()) || !Arsenal::valid(id) ||
            Arsenal::melee(id) || !(gain>0.f) || !std::isfinite(eye.yaw)) return;
        const float dx=atX-eye.x, dy=atY-eye.y;
        const float distance=std::sqrt(dx*dx+dy*dy+relativeZ*relativeZ);
        if (!(distance<9.f)) return;
        const auto type=Arsenal::get(id).family;
        const bool shell=type==Arsenal::Family::Shotgun;
        const bool rapid=type==Arsenal::Family::SMG;
        const float pitch=shell ? .89f : rapid ? 1.33f : type==Arsenal::Family::Pistol ? 1.20f : .95f;
        // A burst of short cases is much lighter than the same number of
        // rifle cases. A simultaneous group of ejected shells shares gain.
        const float mass=shell ? .88f : rapid ? .52f : type==Arsenal::Family::Pistol ? .78f : 1.f;
        const float level=Soundstage::unit(gain)*mass*(1.f-distance/9.f)/(1.f+.065f*distance*distance);
        const float side=Soundstage::pan(eye,atX,atY)*std::sqrt((dx*dx+dy*dy+.24f)/(distance*distance+.24f));
        landings[landingCount++]={atX,atY,distance,side,level,pitch,secondary,shell,contact,scrape};
    }

    Frame Director::opening(float seconds, Listener eye)
    {
        using namespace Soundstage;
        Frame out;
        const float last = !intro || seconds<prior || seconds-prior>.40f ? seconds-.105f : prior;
        intro = true;
        landingCount=0;
        playing = false;
        prior = seconds;
        if (seconds<0 || seconds>=28.f) return out;
        for (const auto& beat:Opening)
            if (last<beat.time && seconds>=beat.time)
                out.add(beat.what,beat.gain,.84f*pan(eye,beat.x,beat.y),beat.pitch);
        for (int i=0; i<8; ++i)
        {
            const float step=2.91f+i*Tau/14.24f;
            if (last<step && seconds>=step)
                out.add(Sound::Dirt,.54f,(i%2) ? -.18f : .18f,.94f+.13f*roll());
        }
        const float fade = unit((26.51f-seconds)*1.31f);
        const bool close = seconds>=18.2f && seconds<21.65f;
        out.fire = fade*(seconds<3.85f ? .48f : close ? .1f : .88f);
        out.firePan = pan(eye,6,seconds<7.2f ? -3.f : 4.f);
        out.water = fade*(seconds<3.f ? .57f : .16f);
        out.wind = fade*(close ? .11f : .51f);
        out.dread = fade*(close ? .16f : unit((seconds-2.35f)*.31f));
        if (seconds>=8.3f) out.muffled = unit((10.72f-seconds)/2.2f);
        if (seconds>=25.61f) out.muffled = unit((seconds-25.61f)*2.25f);
        return out;
    }

    namespace Soundstage
    {
        // Local copies in metres keep the mixer portable. FoeAudioTests
        // compares contact times against FoeMotion on all three skeletons.
        struct Sole { float cycle, stance, toe, spread, reach, level; };
        constexpr Sole Paces[]{
            {1.52f,.505f,.066f,.16f,  11.f,.383f},
            {1.16f,.620f,.071f,.25f,  12.f,.443f},
            {1.72f,.590f,.11f, .397f,16.f,.562f}
        };
    }

    void Director::plant(int index,int side,float atX,float atY,bool stone,bool strike,
                         float orraCm,float toX,float toY)
    {
        if (index<0 || index>=EnemyCount || side< -1 || side>1 ||
            !std::isfinite(atX) || !std::isfinite(atY)) return;
        // A raised hand, a stale target or a predicted attack must never
        // call Orra. Both talons share one confirmed impact in the pose.
        const bool linkedStrike=strike && orraCm>=5.f && std::isfinite(orraCm) &&
                                std::isfinite(toX) && std::isfinite(toY);
        soles[index]={side,atX,atY,stone,strike,linkedStrike ? std::min(1.f,.01f*orraCm):0.f,toX,toY};
        posed|=1u<<index;
    }

    float Director::foes(float seconds, Listener eye, const Match& match, int slot, bool away, Frame& out)
    {
        using namespace Soundstage;
        static_assert(EnemyCount<=32);
        const bool dark=match.phase==Phase::Night;
        const auto& listener=match.players[slot];
        const bool awake=!away && listener.hp>0 && listener.down<=0;
        const float dt=seconds-prior;
        float nearest=100, side=0, best=0;
        int species=0;
        std::uint32_t current=0;
        const auto rendered=posed;
        posed=0;
        Event pace, action;
        pace.gain=action.gain=0;
        for (int i=0; dark && i<EnemyCount; ++i)
        {
            const auto& foe=match.enemies[i];
            const std::uint32_t bit=1u<<i;
            auto& last=lastFoes[i];
            if (!foe.alive)
            {
                if ((enemies&bit) && awake && seconds>=crushed)
                {
                    const float d=range(eye,last.x,last.y);
                    if (d<13.f)
                    {
                        out.add(Sound::Fall,.62f/(1.f+.09f*d),pan(eye,last.x,last.y),1.18f-.18f*last.kind);
                        crushed=seconds+.24f;
                    }
                }
                continue;
            }
            if (foe.kind<0 || foe.kind>2) continue;
            current|=bit;
            const float d=range(eye,foe.x,foe.y);
            if (d<nearest)
            {
                nearest=d;
                side=pan(eye,foe.x,foe.y);
                species=foe.kind;
            }

            const float dx=foe.x-last.x, dy=foe.y-last.y, travel2=dx*dx+dy*dy;
            const float seed=i*.618034f-std::floor(i*.618034f);
            if (!(enemies&bit) || last.kind!=foe.kind || travel2>.75f*.75f || dt>.30f)
            {
                // An initial snapshot or a slot replacement has no known
                // preceding foot or swing. Never catch up after a hitch.
                last={foe.x,foe.y,foe.attack,.14f+.22f*seed+(i%2 ? .5f:0.f),foe.kind,
                      foe.attack>0 && foe.attack<=.43f};
                continue;
            }
            const float depth=match.seed ? Wild::burial(foe.x,foe.kind):0.f;
            if(depth>0.f)
            {
                if(awake && seconds>=nextFissure && d<34.f && depth<=1.86f &&
                    Wild::burial(last.x,foe.kind)>1.86f)
                {
                    out.add(Sound::GroundBreak,.85f*unit(1.f-d/35.f),pan(eye,foe.x,foe.y),
                        1.12f-.14f*foe.kind,d/343.f);
                    nextFissure=seconds+.21f;
                }
                last.x=foe.x;
                last.y=foe.y;
                last.attack=foe.attack;
                continue; // Do not play fallback steps underneath the road.
            }
            const bool visible=(rendered&bit)!=0;
            const auto& boot=soles[i];
            // The drawn pose can reach the floor between packets, while
            // the match clock still shows the last received sample.
            if (dt<=0 && !(visible && (boot.side>=0 || boot.strike))) continue;
            const auto& sole=Paces[foe.kind];
            bool touched=visible && boot.side>=0;
            bool right=boot.side==1;
            float fx=boot.x, fy=boot.y;
            if (!visible)
            {
                // Distance fallback for non-rendered simulations. In play
                // trust the single heel contact from the solved skeleton.
                const float cycle=sole.cycle*(1.f+.037f*(2.f*seed-1.f));
                const float angle=foe.yaw*Tau/360.f;
                const float c=std::cos(angle), s=std::sin(angle);
                const float forward=dx*c+dy*s;
                const bool thrown=foe.flash>0 && forward>3.33f*dt+.004f;
                if (forward>.00001f && !thrown)
                {
                    right=last.phase<.5f;
                    const float phase=last.phase+forward/cycle;
                    last.phase=phase-std::floor(phase);
                    touched=phase>=(right ? .5f:1.f);
                    const float sign=right ? 1.f:-1.f;
                    const float stance=sole.stance+(foe.kind==1 ? .035f*sign:0.f);
                    const float lead=sole.toe+.5f*stance*cycle;
                    fx=foe.x+c*lead-s*sign*sole.spread;
                    fy=foe.y+s*lead+c*sign*sole.spread;
                }
            }
            if (awake && touched && seconds>=nextPace && d<sole.reach)
            {
                const float dist=range(eye,fx,fy);
                const Sound floor=visible && boot.stone ? Sound::Stone : surface(fx,fy,false);
                const bool drag=right && foe.crippled;
                const float softness=floor==Sound::Stone ? 0.f:floor==Sound::Grass ? 1.f:.53f;
                const float force=sole.level*(drag ? .75f:1.f)*(1.f-.21f*softness);
                const float gain=force*unit(1.f-dist/sole.reach)/(1.f+.117f*dist);
                if (gain>pace.gain)
                {
                    constexpr Sound steps[]{Sound::HuskStep,Sound::BrineStep,Sound::WardenStep};
                    const float pitch=.985f+(right ? .037f : -.037f)+.112f*(seed-.5f);
                    pace={drag ? Sound::ToeDrag:steps[foe.kind],gain,.92f*pan(eye,fx,fy),pitch,
                          dist/343.f,.019f+.028f*softness};
                }
            }

            // No contact is scheduled from a draw. Only the authoritative
            // reset to 1.05 s closes the stroke. Frost can hold the pose
            // longer, and dodging or killing the attacker can cancel it.
            const float left=foe.attack;
            const bool fighting=!match.seed || foe.engaged;
            // A solved strike is authoritative for presentation. Only
            // fall back to the timer if this foe has no rendered skeleton.
            const bool struck=visible ? boot.strike : fighting && left>.70f && left>last.attack+.46f;
            if (struck || !fighting || left<=0 || left>.43f) last.braced=false;
            const bool draw=!struck && fighting && !last.braced && left>.12f && left<=(foe.chill>0 ? .225f:.43f) &&
                            (match.seed || travel2<.003f*.003f) && left!=last.attack;
            if (draw) last.braced=true;
            if (awake && (draw || struck) && seconds>=nextEnemyAction)
            {
                // Locate a projected blow between the hand and the endpoint.
                // Keep some source bearing for a keeper struck at the eye.
                const bool projected=visible && boot.strike && boot.arc>0.f;
                const float sx=projected ? .36f*foe.x+.64f*boot.toX:foe.x;
                const float sy=projected ? .36f*foe.y+.64f*boot.toY:foe.y;
                const float distance=projected ? range(eye,sx,sy):d;
                const float level=unit(1.f-distance/10.f)/(1.f+.12f*distance);
                const float weight=level*(draw ? 1.36f : projected ? 1.22f:1.f);
                if (weight>best)
                {
                    best=weight;
                    constexpr Sound pulls[]{Sound::HuskDraw,Sound::BrineDraw,Sound::WardenDraw};
                    constexpr Sound arcs[]{Sound::OrraBinding,Sound::OrraBrine,Sound::OrraShard};
                    const float pitch=draw ? (foe.chill>0 ? .84f:1.f) :
                        projected ? 1.06f-.11f*boot.arc : 1.18f-.186f*foe.kind;
                    const float gain=draw ? .67f : projected ? .49f+.105f*boot.arc:.49f;
                    // Replace the claw swish. Hurt, wood, and beacon responses
                    // remain the only cues that describe the receiving surface.
                    action={draw ? pulls[foe.kind] : projected ? arcs[foe.kind]:Sound::Claw,
                        level*gain,.91f*pan(eye,sx,sy),pitch,distance/343.f,
                        projected ? .012f+.037f*boot.arc:0.f};
                }
            }
            last.attack=left;
            last.x=foe.x;
            last.y=foe.y;
        }
        enemies=current;
        // One foreground event per frame. Keep load and impact ahead of
        // distant boots. Simultaneous contacts share one foreground slot.
        if (action.gain>.009f)
        {
            out.add(action.sound,action.gain,action.pan,action.pitch*(.96f+.08f*roll()),action.delay,action.secondary);
            nextEnemyAction=seconds+.093f;
            nextPace=seconds+.105f;
            threat=std::max(threat,seconds+1.42f);
        }
        else if (pace.gain>.012f && out.count<12)
        {
            const float duck=listener.shots!=shots || seconds<crushed-.11f ? .56f:1.f;
            out.add(pace.sound,pace.gain*duck,pace.pan,pace.pitch*(.967f+.066f*roll()),pace.delay,pace.secondary);
            nextPace=seconds+.134f;
        }
        if (dark)
        {
            out.dread=.24f+.69f*unit((19.f-nearest)/14.f);
            if (awake && nearest<16.f && (seconds>=threat ||
                (previousRange>=4.1f && nearest<4.1f && seconds>=threat-1.f)))
            {
                const Sound call=species==0 ? Sound::Bones : species==1 ? Sound::Ghoul : Sound::Demon;
                out.add(call,.84f/(1.f+.072f*nearest),.92f*side,.87f+.25f*roll());
                threat=seconds+1.98f+roll()*1.81f;
            }
        }
        previousRange=nearest;
        return nearest;
    }

    void Director::backwater(Listener eye, const Match& match, int slot, bool continuous, Frame& out)
    {
        using namespace Soundstage;
        const auto& line=match.players[slot].creel;
        if (continuous && slot==angler && day==match.day)
        {
            const bool sunlight=match.phase==Phase::Day && !night;
            if (sunlight && !turnedSoil && match.grubs)
            {
                const float d=range(eye,3,4);
                out.add(Sound::TurnSoil,.67f*unit(1.f-d/9.f),pan(eye,3,4),.94f+.13f*roll(),d/343.f);
            }
            // The float and ratchet are private timing cues. A second
            // fisher's cast cannot tell this player to strike. Both sides
            // use the HUD's quantized gauge, never the server-only elapsed.
            if (sunlight && line.code!=previousLine)
            {
                // The rack faces +Y. Cork and reel sit on opposite sides
                // of its centre line in the local coordinates of CreelArt.
                const float side=pan(eye,Creel::Station.x+.093f,Creel::Station.y+3.286f);
                const float rack=pan(eye,Creel::Station.x-.878f,Creel::Station.y+.446f);
                const bool waiting=previousLine>0 && previousLine<Creel::ReelStart;
                const bool hauling=previousLine>=Creel::ReelStart && previousLine<Creel::Held;
                if (line.held() && hauling)
                    out.add(Sound::FishLift,.62f,.46f*side,.94f+.14f*roll());
                else if (line.active())
                {
                    const auto plan=match.fishing(slot);
                    const auto now=Creel::gauge(line,plan);
                    if (!now.reel && previousLine==0 && line.code<=7)
                        out.add(Sound::LineCast,.56f,.62f*rack,.94f+.12f*roll());
                    else if (now.reel && waiting && line.code<Creel::ReelStart+8)
                        out.add(Sound::HookPull,.59f,.56f*rack,.98f+.06f*roll());
                    else if (line.code>previousLine && (now.reel ? hauling:waiting))
                    {
                        auto priorLine=line;
                        priorLine.code=previousLine;
                        const auto before=Creel::gauge(priorLine,plan);
                        // Entry finishes at one eighth of the gauge's
                        // journey. Cancelling early makes no phantom splash.
                        if (!now.reel && before.progress<.125f && now.progress>=.125f)
                            out.add(Sound::FloatSet,.53f,.76f*side,.94f+.12f*roll());
                        else if (now.bite && !before.bite)
                        {
                            if (now.reel)
                                out.add(Sound::ReelCatch,.56f,now.reverse ? -.13f:.13f);
                            else out.add(Sound::FloatDive,.69f,.76f*side,.95f+.10f*roll());
                        }
                        else if (!now.reel && !now.bite && now.dip>.11f && before.dip<=.11f)
                            out.add(Sound::Nibble,.37f,.76f*side,.92f+.17f*roll());
                    }
                }
            }

            // Bait belongs to a gate, not the angler. Sound its actual
            // loss during a night, never the reset at dawn or a supper.
            const int tied=sunlight ? match.bait & ~previousBait:0;
            const int taken=(night && match.phase==Phase::Night) ? previousBait & ~match.bait:0;
            constexpr float bundleY[]{-7.395f,.695f,7.395f}; // CreelArt::bait
            constexpr float railX=10.f-.573f;
            int nearest=-1;
            float distance=taken ? 22.f:9.f;
            for (int i=0;i<3;++i) if ((tied|taken)&(1<<i))
            {
                const float d=range(eye,railX,bundleY[i]);
                if (d<distance) { distance=d; nearest=i; }
            }
            if (nearest>=0)
            {
                const float gain=taken ? .81f*unit(1.f-distance/22.f) : .62f*unit(1.f-distance/9.f);
                out.add(taken ? Sound::Snare:Sound::TieBait,gain,pan(eye,railX,bundleY[nearest]),
                        .94f+.13f*roll(),distance/343.f);
            }
        }
        angler=slot;
        previousLine=line.code;
        previousBait=match.bait;
        turnedSoil=match.grubs;
    }

    // Incoming and outgoing magic each get one place in a busy frame.
    // Keep a local confirmation audible through a volley. Never queue
    // losing contacts for playback after their visual effects have gone.
    namespace Soundstage
    {
        struct Accent
        {
            float priority=0;
            Event cue;
            void offer(int local,Sound sound,float level,float side,float pitch,float delay,float arrival=0)
            {
                const float value=local+level;
                if(level<.022f || value<=priority) return;
                priority=value;
                cue={sound,level,side,pitch,delay,arrival};
            }
            void play(Frame& out,float seconds,float& next) const
            {
                if(priority==0 || (priority<1.f && seconds<next)) return;
                out.add(cue.sound,cue.gain,cue.pan,cue.pitch,cue.delay,cue.secondary);
                next=seconds+.094f;
            }
        };
    }

    bool Director::outcomes(float seconds,Listener eye,const Match& match,int slot,bool continuous,Frame& out)
    {
        using namespace Soundstage;
        static_assert(std::tuple_size<decltype(traces)>::value==PlayerCount);
        const auto& self=match.players[slot];
        const auto before=traces[slot];
        const bool listen=continuous && slot==observer && before.health>0 && self.hp>0;
        const bool fighting=listen && match.phase==Phase::Night;
        if(!listen) nextArc=nextShield=0;
        Accent response,shield;
        bool paid=false;
        const auto catchBlow=[&](float wx,float wy,bool local,bool beacon)
        {
            const float d=range(eye,wx,wy);
            const float level=local ? .71f : .62f*unit((24.f-d)/7.f)/(1.f+.083f*d);
            shield.offer(local,Sound::WardCatch,level,local ? 0.f:pan(eye,wx,wy),
                         beacon ? .80f:1.f,.018f+d/343.f);
        };
        if(fighting && match.core>0 && match.coreParries!=coreShield) catchBlow(0,0,false,true);
        for(int i=0;i<PlayerCount;++i)
        {
            const auto& p=match.players[i];
            const auto last=traces[i];
            traces[i]={p.shots,p.casts,p.impact,p.parries,p.practice.ready,p.active ? p.hp:0.f,p.hurt};
            if(!listen || !p.active || p.hp<=0 || last.health<=0) continue;
            const bool local=i==slot;
            const bool cast=p.casts!=last.cast && p.castLock>0;
            const float cost=cast ? float(Resonance::bloodPrice(p.lastSpell)):0.f;
            // The initial heartbeat already conveys the price. A real
            // injury in the very same update still owns the hurt sound.
            if(local && cost>0 && p.hurt<=last.injury && p.parries==last.shield && p.hp>=last.health-cost-.005f)
                paid=true;
            if(!fighting) continue;
            // A reoccupied post may reset the counter between snapshots.
            // Every real catch leaves a .48 s hurt timer, longer than our gap limit.
            if(p.parries!=last.shield && p.hurt>0) catchBlow(p.x,p.y,local,false);

            // Cast and trigger counters are independent. The axe can land
            // 130 ms after the trigger, with no change to its shot count.
            const bool blade=!cast && p.melee();
            const bool fresh=cast ? p.castHit : p.impact==2 && p.shots>0 &&
                (p.shots!=last.shot || (blade && last.contact==0));
            if(!fresh) continue;
            const float age=cast ? std::max(0.f,.63f-p.castLock):0.f;
            const bool gift=!cast && last.gift==4 && p.practice.ready<0;
            const float recovered=p.hp-last.health+cost;
            const bool drawn=local && (gift || cost>0) && recovered>.002f;

            // Only the actual recipient hears the travelling oath. Mere
            // proximity to a caster, full health or a miss is silent.
            if(!local && cast && p.lastSpell==9 && self.hp>before.health)
            {
                const float dx=self.x-p.x,dy=self.y-p.y;
                if(dx*dx+dy*dy<=5.015f*5.015f)
                {
                    const float d=range(eye,p.x,p.y);
                    const float send=std::clamp(.244f-age+d/343.f,0.f,.25f);
                    response.offer(2,Sound::BloodMend,.64f,pan(eye,p.x,p.y),1.f,send,
                                   std::max(.10f,.615f-age-send));
                }
            }
            if(!drawn && !p.combo) continue;
            const float yaw=p.yaw*(Tau/360.f);
            const float span=cast ? p.castDistance:p.aimDistance;
            const float reach=blade ? span:span*std::cos(p.pitch*(Tau/360.f));
            float wx=p.x+reach*std::cos(yaw),wy=p.y+reach*std::sin(yaw);
            if(blade && p.bladeTarget>=0 && p.bladeTarget<EnemyCount &&
                match.enemies[p.bladeTarget].alive)
            {
                wx=match.enemies[p.bladeTarget].x;
                wy=match.enemies[p.bladeTarget].y;
            }
            const float d=range(eye,wx,wy),side=pan(eye,wx,wy);
            if(drawn)
            {
                // Follow the pull of the strand, not the outward attack.
                const float send=std::clamp((gift ? .023f:.116f)-age+d/343.f,0.f,.25f);
                const float arrival=std::max(.045f,(gift ? .302f:.353f)-age-send);
                response.offer(3,Sound::BloodDraw,.50f+.19f*unit(recovered/14.f),
                               side,gift ? 1.08f:1.f,send,arrival);
            }
            if(p.combo<Resonance::Steam || p.combo>Resonance::Conduction) continue;
            // The primary contact has its own confirmation. A lingering
            // reaction notice, a secondary pellet or the yard cannot ring.
            constexpr Sound cues[]{Sound::Scald,Sound::ColdSplit,Sound::FlashFlame,Sound::IceWire};
            const float level=local ? .72f/(1.f+.042f*d) : .56f*unit((24.f-d)/7.f)/(1.f+.086f*d);
            const float offset=cast ? (p.combo>=Resonance::Flashover ? .126f:.186f):.017f;
            const float pitch=.964f+.024f*((cast ? p.casts:p.shots)&3);
            response.offer(local, cues[p.combo-1],level,side,pitch,std::max(0.f,offset-age+d/343.f));
        }
        observer=slot;
        coreShield=match.coreParries;
        shield.play(out,seconds,nextShield);
        response.play(out,seconds,nextArc);
        return paid;
    }

    void Director::training(const Match& match, int slot, bool restart, bool inPlay, Frame& out)
    {
        // A page belongs to the listener. Reading it, changing spells or
        // recharging a gift never retriggers its first moment of recognition.
        const auto& practice=match.players[slot].practice;
        constexpr Sound cue[]={Sound::FerryPenny,Sound::FerryList,Sound::FerryHeel,Sound::FerryWire,Sound::FerryThread};
        static_assert(sizeof(cue)/sizeof(cue[0])==Resonance::Schools);
        if (restart || slot!=pupil)
        {
            pupil=slot;
            almostTrained=heardPages=0;
        }
        int waiting=0;
        for(int i=0;i<Resonance::Schools;++i)
        {
            const int bit=1<<i;
            if(practice.marks[i]==SpellPractice::Needed-1) waiting|=bit;
            if(!FerryMemories::earned(practice,i) || (heardPages&bit)) continue;
            // Require the actual two-to-three transition. A loaded page
            // on a new body, join or chapter simply establishes history.
            if(inPlay && (almostTrained&bit))
                out.add(cue[i],.81f,0.f,1.f,.215f);
            heardPages|=bit;
        }
        almostTrained=waiting;
    }

    // Jo addresses one keeper. A party of ten can share a kitchen without
    // playing ten copies of a personal conversation over the same bowl.
    void Director::kitchenSong(float seconds, Listener eye, const Match& match, int slot, bool continuous, Frame& out)
    {
        using namespace Soundstage;
        const auto& p=match.players[slot];
        const int word=p.noticeTime>0.f && p.notice>=JoSong::Question && p.notice<=JoSong::ReceiveCoil ? p.notice:0;
        if (!continuous || slot!=supper.slot || day!=match.day)
            supper={};
        else
        {
            // The replicated timer ticks down in ~39 ms steps. A new visit can
            // repeat a word, but a frozen snapshot must never play it twice.
            const bool fresh=word && (word!=supper.word || p.noticeTime>supper.remaining+.065f);
            if (match.phase==Phase::Day && !match.wayline)
            {
                // On a quick second press (the player already read both clues)
                // preserve the answer until the long third tap has rung out.
                if (fresh && (word==JoSong::Reply || word==JoSong::Chorus) && supper.verse<JoSong::Learned)
                    supper.answer=true;
                if ((supper.answer || (fresh && word<=JoSong::Chorus)) && seconds>=supper.nextBowl)
                {
                    const float d=range(eye,JoSong::X,JoSong::Y);
                    const Sound cue=supper.answer || word==JoSong::Reply ? Sound::EnamelAnswer :
                                    word==JoSong::Question ? Sound::EnamelCall:Sound::EnamelRound;
                    supper.answer=false;
                    if (d<6.f)
                    {
                        out.add(cue,.84f/(1.f+.12f*d),pan(eye,JoSong::X,JoSong::Y),1.f,d/343.f);
                        supper.nextBowl=seconds+JoRhythm::Repeat;
                        kitchen=std::max(kitchen,seconds+2.3f); // Keep the kettle out of the rests.
                    }
                }
            }
            else if (match.phase==Phase::Night)
            {
                supper.answer=false;
                const bool spent=supper.verse==JoSong::Learned && p.song==JoSong::Spent;
                if ((spent || (fresh && (word==JoSong::Share || JoSong::received(word)))) && seconds>=supper.nextLight)
                {
                    // A gift may coincide with another gameplay notice. Only
                    // the transition to Spent can substitute for a missing cue.
                    const bool lending=word==JoSong::Share || (!JoSong::received(word) && p.casts==supper.casts);
                    // Spatialize a matched pair. A self-cast, several helpers
                    // at once, or an ambiguous snapshot stays at the listener.
                    float direction=0;
                    if (lending || !spent)
                    {
                        // Combined link and coil notices stay up a second longer.
                        const auto elapsed=[](const Player& keeper)
                        {
                            return (keeper.notice>JoSong::Receive ? 5.f:4.f)-keeper.noticeTime;
                        };
                        int count=0;
                        for (const auto& other:match.players)
                        {
                            const bool pair=lending ? JoSong::received(other.notice):other.notice==JoSong::Share;
                            if (!other.active || &other==&p || !pair || other.noticeTime<=0.f ||
                                std::abs(elapsed(other)-elapsed(p))>.065f ||
                                range(eye,other.x,other.y)>JoSong::Help+.5f) continue;
                            direction=.72f*pan(eye,other.x,other.y);
                            if (++count>1) { direction=0; break; }
                        }
                    }
                    // Leave space for the initial cast transient.
                    out.add(lending ? Sound::LightGiven:Sound::LightTaken,.58f,direction,1.f,.125f);
                    supper.nextLight=seconds+.72f;
                }
            }
        }
        supper.slot=slot;
        supper.verse=p.song;
        supper.word=word;
        supper.casts=p.casts;
        supper.remaining=p.noticeTime;
    }

    Frame Director::live(float seconds, Listener eye, const Match& match, int slot, bool onRoad, WeatherMix weather)
    {
        using namespace Soundstage;
        Frame out;
        if (slot<0 || slot>=PlayerCount || !match.players[slot].active) { posed=0; playing=false; return out; }
        const auto& p = match.players[slot];
        out.relocate=playing && !intro && (lastSeed!=match.seed || otherTown!=match.wayline ||
            seconds<prior || day>match.day);
        const bool restart = !playing || intro || out.relocate || seconds-prior>.65f;
        const float dt = restart ? 0.f : seconds-prior;
        const bool dark = match.phase==Phase::Night;
        const bool onGround = FootCycle::ground(p.z,p.vertical);
        const bool crouch = p.crouch>.48f;
        const float dx = p.x-x, dy = p.y-y;
        const float travelled = std::sqrt(dx*dx+dy*dy);
        const bool moved = !restart && travelled<3.8f && p.hp>0;
        if (restart)
        {
            gait = FootCycle{};
            gait.grounded=onGround;
            dawn = sprint = 0;
            wildlife = seconds+1.14f;
            embers = breathe = threat = crushed = seconds;
            nextPace = nextEnemyAction = seconds;
            nextFissure=seconds;
            nextBearing=seconds+.62f;
            previousRange = 100;
            nextDrip = nextThunder = seconds;
            workshop=seconds+2.17f;
            kitchen=seconds+3.48f;
            rig=seconds+1.78f;
            nextSlap=seconds;
            landingCount=0;
            priorThunder = 0;
            enemies = 0;
        }
        else if (!dark && (match.day>day || (night && match.phase==Phase::Day)))
        {
            dawn = 15.f;
            wildlife = seconds+.77f;
            out.add(Sound::TownBell,.34f,pan(eye,19.25f,-21.18f));
        }
        else if (dark && !night)
        {
            out.add(Sound::Distant,.54f,pan(eye,39.f,3.f));
            wildlife = seconds+2.f;
            dawn = 0;
        }
        // Shared quest transitions only. A late join, travel or a reset
        // establishes a baseline without replaying the previous watch.
        if (restart)
        {
            hornDay=match.hornUsed ? match.day : 0;
        }
        else if (match.seed)
        {
            if ((lastMail==MailRun::First || lastMail==MailRun::Second) && match.mail==lastMail+1)
            {
                const auto letter=MailRun::spot(match.seed,lastMail);
                const float d=range(eye,letter.x,letter.y);
                out.add(Sound::Paper,.84f*unit(1.f-d/8.f),pan(eye,letter.x,letter.y),
                    lastMail==MailRun::First ? 1.06f : .88f,d/343.f);
            }
            if (lastMail==MailRun::Pouch && match.mail==MailRun::Return)
            {
                const auto bag=MailRun::spot(match.seed,MailRun::Pouch);
                const float d=range(eye,bag.x,bag.y);
                out.add(Sound::PouchClasp,.65f*unit(1.f-d/13.f),pan(eye,bag.x,bag.y),1.f,d/343.f);
            }
            if (lastMail==MailRun::Return && match.mail==MailRun::Delivered)
            {
                // June's horn now hangs on the beacon. The answer comes
                // from the gorge, with its own direction and travel time.
                const float d=range(eye,0,0);
                const float back=range(eye,48.f,3.2f);
                out.add(Sound::Posthorn,.78f/(1.f+.0042f*d),.68f*pan(eye,0,0),1.f,d/343.f);
                out.add(Sound::WhistleReply,.82f/(1.f+.003f*back),.78f*pan(eye,48.f,3.2f),1.f,back/343.f);
                wildlife=seconds+5.1f;
            }
            if (dark && match.hornUsed && hornDay!=match.day && match.mail==MailRun::Delivered)
            {
                hornDay=match.day;
                const float d=range(eye,0,0);
                out.add(Sound::NightHorn,.95f/(1.f+.006f*d),.62f*pan(eye,0,0),1.f,d/343.f);
            }
        }
        lastMail=match.mail;
        lastSeed=match.seed;

        // The switch belongs to the relief party, the signal comes out of
        // its assigned gate. Neither the local use key nor an enemy's current
        // direction can reliably identify those two different locations.
        if (!restart && match.wayline)
        {
            if (match.wagon && !unloaded)
            {
                const float d=range(eye,Wild::Well.x,Wild::Well.y);
                const auto load=match.choice==1 ? Sound::LoadIron :
                    match.choice==2 ? Sound::LoadGlass : Sound::LoadTimber;
                out.add(load,.72f*unit(1.f-d/17.f),pan(eye,Wild::Well.x,Wild::Well.y),1.f,d/343.f);
            }
            const int lane=match.relayLane;
            if (lane>=0 && lane<3)
            {
                const float gateY=6.f*(lane-1);
                if ((match.relays & ~connected) & (1<<lane))
                {
                    constexpr Sound devices[]{Sound::Mirror,Sound::Chimes,Sound::Windmill};
                    const auto source=match.map.relics[lane];
                    const float d=range(eye,source.x,source.y);
                    out.add(devices[lane],.76f/(1.f+.063f*d),.77f*pan(eye,source.x,source.y),1.f,d/343.f);
                    wildlife=seconds+2.7f;
                }
                // One short contact per arrival while this gate is leading
                // the opening three. A coalesced snapshot never fires a burst.
                if (dark && match.spawned>0 && match.spawned<=3 &&
                    (!night || day!=match.day || match.spawned>contacts))
                {
                    constexpr float tuning[]{146.832f/220.f,1.f,246.942f/220.f};
                    const float d=range(eye,11.75f,gateY);
                    const float gain=match.hornUsed && hornDay==match.day ? .23f : .52f;
                    out.add(Sound::GateSignal,gain/(1.f+.027f*d),.89f*pan(eye,11.75f,gateY),
                        tuning[match.spawned-1],d/343.f);
                }
                if (match.phase==Phase::Won && !heardAnswer && match.relays==7)
                {
                    // The answer carries back from beyond the last line,
                    // past the lamp piers, while the victory score comes up.
                    const float d=range(eye,38.f,gateY);
                    out.add(Sound::OtherSide,.68f/(1.f+.005f*d),.61f*pan(eye,38.f,gateY),1.f,d/343.f);
                    wildlife=seconds+4.4f;
                }
            }
        }
        connected=match.relays;
        otherTown=match.wayline;
        unloaded=match.wagon;
        heardAnswer=match.phase==Phase::Won;
        contacts=match.spawned;
        dawn = std::max(0.f,dawn-dt);
        const bool road = onRoad || p.onRoad() || p.outside();
        // A final spell can land in the same update that returns daylight.
        // Practice also exists in legacy watches without a valley seed.
        training(match,slot,restart,!restart && !road && (dark || night) && hp>0 && p.hp>0,out);
        const auto biome = Regions::biome(match.seed);
        const bool cold = biome==Regions::Boreal;
        const bool desert = biome==Regions::Desert;
        const bool shore = biome==Regions::Island;
        auto underfoot=[&](float wx,float wy)
        {
            if(!road && Wild::westStreet(match.seed) && wx<-4.8f &&
                (std::abs(wy)<1.67f || std::abs(wx+13.f)<1.28f)) return Sound::Boardwalk;
            const auto material=surface(wx,wy,road);
            if (material==Sound::Stone) return material;
            if (cold) return Sound::Snow;
            if (desert || (shore && !road && std::abs(wy)>6.f)) return Sound::Sand;
            return material;
        };
        const Sound ground=underfoot(p.x,p.y);
        out.wind = road ? .93f : dark ? .87f : .56f;
        out.leaves = road ? .83f : surface(p.x,p.y,false)==Sound::Grass ? .68f : .37f;
        out.water = road ? .94f*unit((18.f-std::abs(p.x-73.f))/8.f) : 0.f;
        if (match.seed && !road)
        {
            const float bank=unit(1.f-range(eye,Creel::Station.x,Creel::Station.y)/7.f);
            out.water=std::max(out.water,.23f*bank);
        }
        const bool continuous=match.seed && !road && !restart && dt<=.4f && hp>0 && p.hp>0;
        if(continuous && Wild::westStreet(match.seed) && seconds>=nextBearing && p.x<1.f)
        {
            const float fanX=p.x<-11.8f ? -16.1f:-7.55f;
            const float fanY=p.y<0 ? -11.59f:11.59f;
            const float d=range(eye,fanX,fanY);
            const float weight=unit(1.f-d/15.f);
            if(weight>0.f)
                out.add(Sound::Bearing,weight*(dark?.36f:.58f),pan(eye,fanX,fanY),
                    (fanX<-12.f?.86f:1.07f)+.12f*unit(weather.wind),d/343.f);
            nextBearing=seconds+2.15f+.74f*std::sin(seconds*.67f);
        }
        kitchenSong(seconds,eye,match,slot,continuous,out);
        backwater(eye,match,slot,continuous,out);
        const bool paidBlood=outcomes(seconds,eye,match,slot,!restart && !road && dt<=.4f && day==match.day,out);
        if (desert) out.leaves*=.19f;
        if (shore) out.water=std::max(out.water,.21f+.49f*unit(weather.spray)+.24f*unit(std::abs(p.y)*.1f));
        auto fire = [&](float fx, float fy)
        {
            const float level = unit(1.f-range(eye,fx,fy)/8.75f);
            if (level>out.fire) { out.fire=level; out.firePan=pan(eye,fx,fy); }
        };
        if (road)
        {
            fire(139.36f,Road::center(139.36f)-3.56f);
            fire(Road::JumpX-.63f,Road::center(Road::JumpX)+4.07f);
            fire(Road::DuckX-1.42f,Road::center(Road::DuckX)-3.99f);
        }
        else
        {
            fire(0,0);
            if (match.seed)
            {
                const auto& camp = match.map.camp;
                const float side = camp.y>0 ? -1.f : 1.f;
                fire(camp.x+.271f*side,camp.y+.694f*side);
            }
        }
        out.rain = unit(weather.rain);
        out.dust = unit(weather.dust);
        out.wind = std::min(1.5f,out.wind+.57f*unit(weather.wind));
        out.leaves *= (1.f-.65f*unit(weather.snow));
        if (weather.thunder>.25f && priorThunder<=.25f && seconds>=nextThunder)
        {
            out.add(Sound::Thunder,.74f,roll()*1.38f-.69f,.88f+.21f*roll(),.04f+.13f*roll());
            nextThunder=seconds+1.36f;
        }
        priorThunder=weather.thunder;
        if (out.rain>.12f && seconds>=nextDrip)
        {
            out.add(Sound::Drip,out.rain*(.28f+.31f*roll()),roll()*1.72f-.86f,.72f+.53f*roll());
            nextDrip=seconds+.08f+roll()*.57f;
        }
        if (out.fire>.06f && seconds>=embers)
        {
            out.add(Sound::Kindling,out.fire*(.23f+.29f*roll()),out.firePan,.87f+.28f*roll());
            embers = seconds+.23f+roll()*1.29f;
        }

        if (moved)
        {
            // Client snapshots carry jump height but omit vertical velocity.
            // Trigger once on takeoff, even when several snapshots coalesce.
            if (!onGround && grounded && (p.vertical>.2f || p.z>height+.01f))
            {
                out.add(Sound::Jump,.63f,0,.95f+.11f*roll());
                out.add(Sound::Strap,.37f,-.21f,.89f+.18f*roll(),.08f);
            }
            if (onGround && !grounded && (height>.02f || p.landing>0))
            {
                out.add(Sound::Landing,.65f,0,.92f+.16f*roll());
                out.add(ground,.58f,.17f,.89f);
                out.add(Sound::Strap,.51f,-.16f,.84f+.17f*roll(),.045f);
            }
            if (gait.travel(travelled,onGround,p.sprinting,crouch))
            {
                const bool foot=gait.left();
                const float gain = (crouch ? .19f : p.sprinting ? .60f : .415f)*(.90f+.18f*roll());
                const float side=foot ? -.23f : .21f;
                out.add(ground,gain*(1.f-.22f*unit(weather.snow)),side,(foot ? .82f : .92f)+.18f*roll());
                if (out.rain>.35f && !cold && !desert)
                    out.add(Sound::WetStep,gain*out.rain*.83f,side,.89f+.19f*roll(),.024f);
                if (foot || p.sprinting)
                    out.add(Sound::Strap,gain*(p.sprinting ? .59f : .40f),-.72f*side,.87f+.26f*roll(),.041f+.053f*roll());
            }
            if (crouch!=low || p.aiming!=aiming)
                out.add(Sound::Clothing,crouch!=low ? .51f : .28f,.14f,crouch ? .83f : 1.06f);
            if (!swapping && p.switching>0) out.add(Sound::Sling,.64f,.18f,.84f+.22f*roll());
            if (p.weapon!=weapon || p.parts()!=fittings || (p.round!=round && shots==p.shots))
                out.add(Sound::Latch,.58f,.11f,p.melee() ? .73f : 1.f);
            else if (p.aiming && !aiming)
                out.add(Sound::Latch,.19f,.14f,.91f,.071f);
            sprint = std::clamp(sprint+dt*(p.sprinting && travelled>.002f ? 1.f : -1.24f),0.f,3.8f);
            if ((sprint>1.52f || p.hp<28.f) && seconds>=breathe)
            {
                out.add(Sound::Breathe,p.hp<28.f ? .49f : .32f,.06f,.94f+.13f*roll());
                breathe = seconds+1.24f+.42f*roll();
            }
        }
        else if (!restart) gait=FootCycle{};
        if (!restart)
        {
            if (p.hp<hp && !paidBlood) out.add(Sound::Hurt,.8f,0,.88f+.2f*roll());
            const bool swing = p.melee();
            if (!swing && p.shots>shots)
            {
                const auto& gun=Arsenal::get(p.weapon);
                const bool compact=gun.family==Arsenal::Family::SMG;
                const bool pistol=gun.family==Arsenal::Family::Pistol;
                const bool shell=gun.family==Arsenal::Family::Shotgun;
                // The weapon sample carries the open valley. One additional
                // return follows the nearest actual timber facade and range.
                if (!road && seconds>=nextSlap)
                {
                    const float wallX=eye.x<.5f ? -8.1f : std::clamp(eye.x,2.7f,22.6f);
                    const float wallY=eye.x<.5f ? (eye.y>0 ? 4.7f : -5.f) : (eye.y>0 ? 13.8f : -13.8f);
                    const float d=range(eye,wallX,wallY);
                    const float level=(shell ? .55f : pistol ? .21f : compact ? .22f : .44f)/(1.f+.07f*d);
                    out.add(Sound::Slap,level*(1.f-.25f*out.rain),.82f*pan(eye,wallX,wallY),
                            shell ? .813f : pistol || compact ? 1.24f : 1.f,2.f*d/343.f);
                    nextSlap=seconds+.087f;
                }
            }
            if ((swing ? p.hit>hit && p.impact==2 : shots!=p.shots && p.impact!=0))
            {
                const float dist = std::max(0.f,p.aimDistance);
                const float power = (swing ? .81f : .58f)/(1.f+.072f*dist);
                out.add(swing ? Sound::Chop : p.impact==1 ? Sound::Chip : Sound::Hit,
                        power,.08f,.9f+.2f*roll(),swing ? 0.f : dist/343.f);
            }
            for (int i=0; i<3; ++i)
            {
                if (match.gates[i]<oldGates[i] && dark)
                {
                    const float lane = (i-1)*6.f;
                    const float d=range(eye,10,lane), side=pan(eye,10,lane);
                    const float level=1.f/(1.f+.071f*d), tuning=.9f+.2f*roll();
                    const bool broken=match.gates[i]==0;
                    out.add(Sound::Gate,(broken ? .98f : .62f)*level,side,tuning);
                    // One strike even if a snapshot spans both transitions.
                    // Like GateMotion, require a previous observation in battle.
                    if(night && day==match.day)
                    {
                        if(oldGates[i]>60 && match.gates[i]<=60)
                            out.add(Sound::CapShear,.71f*level,side,tuning,d/343.f);
                        if(broken)
                            out.add(Sound::PlankFall,.79f*level,side,tuning,d/343.f);
                    }
                }
                if (match.gates[i]>oldGates[i])
                {
                    const float lane=(i-1)*6.f,d=range(eye,10,lane);
                    out.add(Sound::FrameWork,.83f/(1.f+.14f*d),pan(eye,10,lane),.81f,d/343.f);
                }
            }
            if (ripe && !match.ripe)
                out.add(Sound::Harvest,.59f*unit(1.f-range(eye,3,4)*.11f),pan(eye,3,4));
            if(match.seed && !road)
            {
                // Key off the shared material change. A miss or an empty
                // stump can never sound like a successful chop.
                for(int id=0;id<Reclaim::Count;++id)
                {
                    const int stage=match.stores.stage[id];
                    if(stage<=salvage[id]) continue;
                    const auto at=Reclaim::spot(match.map,id);
                    const float d=range(eye,at.x,at.y);
                    if(d>20.f) continue;
                    const auto cue=id==Reclaim::Coffer ? Sound::IronLid :
                        id==Reclaim::Vein ? Sound::IronPick : stage==1 ? Sound::Chop:Sound::FellTree;
                    out.add(cue,.95f/(1.f+.12f*d),pan(eye,at.x,at.y),stage==1 ? 1.07f:.91f,
                            d/343.f,stage==2 ? .6f:0.f);
                }
                if(board!=match.stores.order && day==match.day)
                {
                    const auto at=Reclaim::spot(match.map,Reclaim::Board);
                    out.add(Sound::Latch,.54f*unit(1.f-range(eye,at.x,at.y)*.16f),
                            pan(eye,at.x,at.y),1.24f);
                }
            }
            if ((p.letters&~letters) || (p.memories&~memories))
            {
                const int found=p.memories&~memories;
                if (found&1) out.add(Sound::Canvas,.58f,-.23f,.72f);
                else if (found&4) out.add(Sound::Latch,.68f,.14f,.74f);
                else if (found&8) out.add(Sound::Receiver,.49f,.16f,.95f);
                else out.add(Sound::Paper,.77f,-.11f,.88f+.21f*roll());
                // One private recollection, at the object the local player
                // examined. Preserve the paper attack before the scene opens.
                constexpr int Rescue=2;
                if (match.seed && ((p.letters&~letters)&(1<<Rescue)))
                {
                    Sound echo=Sound::Mill;
                    switch (Letters::object(match.seed,Rescue))
                    {
                        case Letters::Skates: echo=Sound::LakeIce; break;
                        case Letters::Pitcher: echo=Sound::Cistern; break;
                        case Letters::Helmet: echo=Sound::AirHose; break;
                        default: break;
                    }
                    const auto& item=match.map.decor[Letters::Decor[Rescue]];
                    out.add(echo,dark ? .34f : .57f,.66f*pan(eye,item.x,item.y),1.f,.165f);
                }
            }
            // Never announce a remote player's find across unexplored ground.
            for (int i=0; i<3; ++i)
                if ((match.relics&~relics)&(1<<i))
                {
                    const auto& item=match.map.relics[i];
                    if (range(eye,item.x,item.y)<2.87f)
                        out.add(Sound::Recollection,.58f,pan(eye,item.x,item.y));
                }
            if (match.core<core) out.add(Sound::Beacon,.62f,pan(eye,0,0),.9f+.21f*roll());
        }

        const float nearest=foes(seconds,eye,match,slot,road,out);
        // Daily work lives at the two shelter pads. Daylight ironwork and
        // enamel stop at night. Wind can still move the shelter lines.
        if (!road && match.phase==Phase::Day && out.rain<.76f)
        {
            if (seconds>=workshop)
            {
                const float d=range(eye,12.47f,13.88f);
                out.add(Sound::FrameWork,.56f*unit(1.f-d/24.f),pan(eye,12.47f,13.88f),.88f+.2f*roll(),d/343.f);
                workshop=seconds+6.3f+8.7f*roll();
            }
            if (seconds>=kitchen)
            {
                const float d=range(eye,3.82f,-13.48f);
                out.add(Sound::Kettle,.66f*unit(1.f-d/22.f),pan(eye,3.82f,-13.48f),.91f+.15f*roll(),d/343.f);
                kitchen=seconds+4.6f+9.4f*roll();
            }
        }
        if (!road && seconds>=rig && weather.wind>.41f)
        {
            const float line=eye.y>0 ? 14.f : -14.f;
            const float d=range(eye,eye.y>0 ? 12.f : 3.f,line);
            out.add(Sound::Canvas,.58f*unit(weather.wind)*unit(1.f-d/19.f),pan(eye,eye.y>0 ? 12.f : 3.f,line),.85f+.26f*roll());
            rig=seconds+3.1f+5.4f*roll();
        }
        if (seconds>=wildlife)
        {
            const Sound call = dark ? (cold || roll()<.23f ? Sound::Owl : Sound::Cricket) :
                               shore ? Sound::Gull : desert && roll()<.55f ? Sound::Cricket : Sound::Birds;
            if ((!dark || nearest>7.f) && out.rain<.66f) out.add(call,dawn>0 ? .67f : .43f,roll()*1.7f-.85f,.76f+.39f*roll());
            wildlife = seconds+(dawn>0 ? 1.2f+roll()*2.4f : dark ? 2.1f+roll()*3.8f : 3.1f+roll()*5.7f);
        }

        // Contacts are expendable in a crowded frame. Preserve weapon hits,
        // footsteps and other cues first. Grouped ejections share headroom.
        for (int i=0; i<landingCount; ++i)
        {
            const auto& c=landings[i];
            const Sound material=underfoot(c.x,c.y);
            bool hard=material==Sound::Stone;
            float loud=hard ? .54f : material==Sound::Dirt ? .32f : material==Sound::Snow ? .092f : .17f;
            using Surface=Collision::Material;
            switch(c.contact)
            {
                case Surface::Stone: hard=true; loud=.54f; break;
                case Surface::Metal: hard=true; loud=.58f; break;
                case Surface::Wood: hard=true; loud=.42f; break;
                case Surface::Ice: hard=true; loud=.46f; break;
                case Surface::Cloth: hard=false; loud=.17f; break;
                case Surface::Sand: hard=false; loud=.21f; break;
                case Surface::Ground: hard=false; loud=material==Sound::Dirt ? .29f : .18f; break;
                default: break;
            }
            const Sound sound=hard ? (c.shell ? Sound::Shell : Sound::Brass) : Sound::SoftDrop;
            const float level=c.level*loud*(1.f-.29f*out.rain)/std::sqrt(float(landingCount));
            out.add(sound,level,c.pan,c.pitch*(.962f+.076f*roll()),c.distance/343.f,c.secondary,c.contact,c.scrape);
        }
        landingCount=0;
        prior=seconds; intro=false; playing=true; night=dark; day=match.day;
        grounded=onGround; low=crouch; x=p.x; y=p.y; hp=p.hp; core=match.core; height=p.z;
        hit=p.hit; shots=p.shots; aiming=p.aiming; swapping=p.switching>0;
        weapon=p.weapon; fittings=p.parts(); round=p.round; ripe=match.ripe;
        letters=p.letters; memories=p.memories; relics=match.relics;
        board=match.stores.order;
        for(int id=0;id<Reclaim::Count;++id) salvage[id]=match.stores.stage[id];
        for (int i=0; i<3; ++i) oldGates[i]=match.gates[i];
        return out;
    }

    namespace Soundstage
    {
        struct Random
        {
            std::uint32_t state = 55183;
            float bipolar()
            {
                state ^= state << 13;
                state ^= state >> 17;
                state ^= state << 5;
                return float(state>>8)*(1.f/8388608.f)-1.f;
            }
            float between(float a, float b) { return a+(b-a)*(.5f+.5f*bipolar()); }
        };

        // Lossy two-pole acoustic resonance with unit white-noise power.
        struct Band
        {
            float a = 0, b = 0, gain = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
            Band() = default;
            Band(float hz, float q)
            {
                const double w = Tau*hz/Rate;
                const double k = std::sin(w)/(2*q);
                gain = float(std::sqrt(k/(1.+k)));
                a = float(2.*std::cos(w)/(1.+k));
                b = float((k-1.)/(1.+k));
            }
            float filter(float x)
            {
                const float value = gain*(x-x2)+a*y1+b*y2;
                x2=x1; x1=x; y2=y1; y1=value;
                return value;
            }
        };

        // A continuously integrated oscillator, with a bend and vibrato.
        static float sine(float p)
        {
            const float x = p*(4.f-4.f*std::abs(p));
            return x+.225f*(x*std::abs(x)-x);
        }
        static float advance(float& phase, float rate)
        {
            phase += rate;
            if (phase>1.f) phase -= 2.f;
            return sine(phase);
        }

        struct Layer
        {
            enum Shape { Noise, Note, Throat } kind = Noise;
            int age = 0, rise = 1, stop = 0;
            float gain = 0, left = 0, right = 0;
            float loss = 1, speed = 0, target = 0, bend = 1;
            float phase = 0, tremor = 0, depth = 0, vibrato = 0, wobble = 0;
            Band band, vowel;
            float value(Random& dice)
            {
                ++age;
                if (age<=0) return 0;
                const float envelope = gain*std::min(1.f,float(age)/rise);
                if (age>rise) gain *= loss;
                if (kind==Noise) return envelope*band.filter(dice.bipolar());
                speed += (target-speed)*bend;
                const float flutter = advance(tremor,vibrato);
                const float hz = speed*(1.f+depth*flutter);
                const float fundamental = advance(phase,hz);
                if (kind==Note) return envelope*fundamental;
                // Unstable vocal folds excite two independently damped throat
                // cavities, with a little turbulent air around the constriction.
                const float rough = advance(wobble,hz*.51f);
                const float pulse = std::max(0.f,fundamental+.22f*rough);
                const float air = dice.bipolar()*.068f;
                const float drive = pulse*pulse*pulse + air;
                return envelope*(.51f*fundamental + .24f*rough + .22f*band.filter(drive) +
                                 .13f*vowel.filter(drive));
            }
        };

        // Keep the call and the answer independent of the transient voice
        // pool. A crowd of footfalls cannot steal the child's last breath.
        struct PostCall
        {
            Random breath;
            Band lips{694.f,1.33f}, air{2093.f,1.02f}, hiss{4388.f,.94f};
            std::array<float,16384> valley{};
            float phase=0, vibrato=0, pressure=0, carry=0, level=0, left=0, right=0;
            int age=0, stop=0;
            bool reply=false, warning=false;

            static float ease(float x)
            {
                const float t=unit(x);
                return t*t*(3.f-2.f*t);
            }

            void start(const Event& event)
            {
                reply=event.sound==Sound::WhistleReply;
                warning=event.sound==Sound::NightHorn;
                phase=vibrato=pressure=carry=0;
                age=-int(event.delay*Rate);
                stop=int((reply ? 4.72f : 2.26f)*Rate);
                level=event.gain;
                left=std::sqrt(1.f-.83f*event.pan);
                right=std::sqrt(1.f+.83f*event.pan);
            }

            // The first two notes of Two Lamps, D and its open fifth.
            // A player's air pressure brings the harmonics in after the
            // fundamental. A faster tongue makes the alarm more urgent.
            float brass(float t,float length,float hz)
            {
                if (t<0 || t>=length) return 0;
                const float attack=ease(t/(warning ? .029f : .054f));
                const float release=ease((length-t)/.090f);
                const float swell=.83f+.17f*ease(t/.19f);
                const float lip=advance(vibrato,2.f*5.23f/Rate);
                const float tongue=1.f-ease(t/.093f);
                const float bend=1.f-.038f*tongue-.012f*(1.f-release)+
                    .0031f*lip*ease(t/.22f)+.007f*pressure;
                const float fundamental=advance(phase,2.f*hz*bend/Rate);
                // Each upper partial follows even tiny lip movements in
                // lockstep. Drop the high brass as the embouchure relaxes.
                const float c=2.f*sine(phase>.5f ? phase-1.5f : phase+.5f);
                const float h2=c*fundamental, h3=c*h2-fundamental, h4=c*h3-h2;
                const float h5=c*h4-h3, h6=c*h5-h4;
                const float shimmer=(warning ? 1.19f : .92f)*ease(t/.078f)*release;
                const float body=.148f*fundamental+.097f*h2+
                    shimmer*(.065f*h3+.038f*h4+.019f*h5+.011f*h6);
                const float puff=lips.filter(breath.bipolar())*(.004f+.015f*tongue)
                    +air.filter(breath.bipolar())*(.0023f+.009f*tongue);
                return attack*release*(body*swell*(1.f+.026f*lip+pressure*.14f)+puff);
            }

            float whistle(float t,float length,float hz,bool child)
            {
                if (t<0 || t>=length) return 0;
                const float close=ease((length-t)/.078f);
                const float airPressure=ease(t/.045f)*close;
                const float turbulence=air.filter(breath.bipolar())+.55f*hiss.filter(breath.bipolar());
                if (hz<=0.f)
                {
                    // No upper note. Air escapes through the missing tooth
                    // in two small pushes, just long enough to hear the try.
                    const float retry=unit((t-.169f)*7.8f);
                    const float puff=.77f*(1.f-ease((t-.074f)/.097f))+.56f*retry+.17f;
                    return airPressure*puff*.033f*turbulence;
                }
                const float scoop=1.f-ease(t/(child ? .124f : .079f));
                const float tremor=advance(vibrato,2.f*(child ? 6.65f : 5.1f)/Rate);
                const float curve=1.f-(child ? .091f : .044f)*scoop-.017f*(1.f-close)
                    +(child ? .008f : .0042f)*tremor+.015f*pressure;
                const float voice=advance(phase,2.f*hz*curve/Rate);
                const float voiced=ease((t-.014f)/.044f)*(.087f+.007f*tremor);
                return airPressure*(voiced*voice+(.0065f+.014f*scoop)*turbulence);
            }

            void mix(float& l,float& r)
            {
                if (!stop || ++age<=0) return;
                if (age>=stop) { stop=0; return; }
                const float t=float(age)/Rate;
                pressure+=.0059f*(breath.bipolar()-pressure);
                float sample;
                if (reply)
                {
                    // Orra answers in the higher register, then her daughter
                    // rushes the beginning of the same phrase.
                    sample=whistle(t-1.64f,.32f,1174.66f,false)
                        +whistle(t-2.036f,.51f,1760.f,false)
                        +whistle(t-2.993f,.343f,1201.f,true)
                        +whistle(t-3.429f,.427f,0.f,true);
                }
                else
                {
                    sample=brass(t-.05f,warning ? .295f : .384f,293.665f)
                        +brass(t-(warning ? .414f : .527f),warning ? .665f : .728f,440.f);
                }
                // Distant slopes return less treble than the short, near
                // reflections already shared with the other village sounds.
                const auto tap=[&](int offset) { return age>offset ? valley[(age-offset)&16383] : 0.f; };
                const float a=tap(6143), b=tap(8933), c=tap(13513);
                carry+=.183f*(sample+.20f*c+.087f*a-carry);
                valley[age&16383]=carry;
                const float scale=level*ease(float(stop-age)/4800.f);
                l+=scale*(sample*left+.125f*a+.073f*c);
                r+=scale*(sample*right+.113f*b+.061f*c);
            }
        };

        struct Orchestra
        {
            Random random;
            PostCall horn,answer;
            static constexpr int Capacity = 128;
            std::array<Layer,Capacity> layers{};
            int count = 0;
            Event current;
            Layer& voice(float at, float attack, float life, float level, float pan)
            {
                int index = count;
                if (index<Capacity) ++count;
                else
                {
                    // In a very dense crowd keep fresh cues and retire the
                    // quietest tail. The storage is fixed even in ten-player play.
                    index=0;
                    for (int i=1;i<count;++i) if (layers[i].gain<layers[index].gain) index=i;
                }
                auto& v = layers[index];
                v = Layer{};
                v.age = -int((at+current.delay)*Rate);
                v.rise = std::max(1,int(attack*Rate));
                v.stop = v.rise+int(life*5.8f*Rate);
                v.loss = std::exp(-1.f/(life*Rate));
                v.gain = level*current.gain*random.between(.93f,1.06f);
                const float side = std::clamp(current.pan+pan,-1.f,1.f);
                v.left = std::sqrt(1.f-.83f*side);
                v.right = std::sqrt(1.f+.83f*side);
                return v;
            }

            void noise(float at,float attack,float life,float hz,float q,float gain,float pan=0)
            {
                auto& v=voice(at,attack,life,gain,pan);
                v.band=Band(hz*current.pitch*random.between(.965f,1.035f),q);
            }

            Layer& note(float at,float attack,float life,float hz,float gain,float pan=0,
                      float to=0,float depth=0,float rate=6.f)
            {
                auto& v=voice(at,attack,life,gain,pan);
                v.kind=Layer::Note;
                v.speed=2.f*hz*current.pitch/Rate;
                v.target=to>0 ? 2.f*to*current.pitch/Rate : v.speed;
                v.bend=1.f/(Rate*(attack+.63f*life));
                v.depth=depth;
                v.vibrato=2.f*rate/Rate;
                return v;
            }

            void throat(float at,float attack,float life,float hz,float to,float gain,float pan=0)
            {
                auto& v=note(at,attack,life,hz,gain,pan,to,.101f,random.between(5.3f,8.7f));
                v.kind=Layer::Throat;
                v.band=Band(hz*4.35f,2.3f);
                v.vowel=Band(hz*9.21f,2.9f);
            }

            void gravel(float at,int n,float span,float gain,float hz)
            {
                for (int i=0;i<n;++i)
                {
                    const float t=random.between(.001f,span);
                    noise(at+t,.0006f,random.between(.002f,.009f),hz*random.between(.54f,1.68f),1.83f,
                          gain*(1.f-.72f*t/span),random.between(-.27f,.27f));
                }
            }

            // Air trapped under an impact forms a tiny resonator. Smaller
            // pockets ring higher, damp faster and rise a little as they burst.
            void bubble(float at,float hz,float gain,float pan)
            {
                const float f=hz*random.between(.92f,1.09f);
                const float tail=.007f+3.6f/f;
                noise(at,.0008f,tail*.56f,1.8f*f,1.71f,.68f*gain,pan);
                note(at+.0008f,.0012f,tail,f,gain,pan,1.54f*f,.022f,42);
            }

            void wood(float at,float low,float strength)
            {
                noise(at,.001f,.018f,527,1.26f,.18f*strength);
                note(at,.001f,.037f,low,.133f*strength);
                note(at+.003f,.001f,.028f,low*2.64f,.089f*strength,-.17f);
                note(at+.009f,.001f,.014f,low*4.86f,.045f*strength,.23f);
            }

            // Short, unequal modes of a struck fitting. The second contact
            // is an imperfect return from its seat, not a second hard hit.
            void metal(float at,float strength,float pitch,float pan)
            {
                const float ring=pitch*random.between(.96f,1.04f);
                noise(at,.0005f,.0046f,2187,1.24f,.123f*strength,pan);
                note(at,.0008f,.024f,ring,.066f*strength,pan);
                note(at+.0008f,.0006f,.017f,ring*1.812f,.044f*strength,pan);
                note(at+.0014f,.0004f,.012f,ring*2.523f,.023f*strength,pan);
                noise(at+random.between(.004f,.011f),.0005f,.0021f,1307,1.45f,.068f*strength,pan);
            }

            // Jo taps a rolled steel rim with the back of a spoon. The body
            // and chipped lip ring at the same frequencies each time, while
            // the point of contact selects the singing mode. She releases
            // her thumb for the third tap and damps the other three.
            void enamel(Sound cue)
            {
                constexpr float D5=587.33f, Fs5=739.99f, A5=880.f, B5=987.77f;
                constexpr float Modes[][4]={
                    {D5, A5, D5, B5},   // Her question hangs on the sixth.
                    {B5, A5, Fs5, D5},  // The radio's answer comes home.
                    {D5, Fs5, A5, D5},  // Singing together at the hatch.
                    {D5, A5, Fs5, B5},  // Lending light.
                    {B5, Fs5, A5, D5}   // Receiving it.
                };
                constexpr float Weight[]={.89f,.74f,1.f,.85f};
                const auto& tune=Modes[int(cue)-int(Sound::EnamelCall)];
                const bool echo=cue==Sound::LightGiven || cue==Sound::LightTaken;
                const float pace=echo ? .635f : 1.f;
                const float touch=echo ? .62f : 1.f;
                for (int i=0;i<4;++i)
                {
                    const float at=JoRhythm::Tap[i]*pace;
                    const float level=Weight[i];
                    const float ring=tune[i]*random.between(.9984f,1.0016f);
                    const float side=(i-1.5f)*.035f;
                    const float life=(i==JoRhythm::Held ? .159f : .036f)*pace;
                    // Hard contact, flexing wall, and a quieter mode split
                    // by the dent. The split beats as the third note fades.
                    noise(at,.00029f,.0039f,3597,1.03f,.086f*level*touch,side);
                    note(at,.00043f,.008f,3188,.031f*level*touch,side,3023);
                    note(at+.0004f,.00082f,.016f,1629,.036f*level,-side);
                    note(at+.0011f,.0014f,.026f,291,.042f*level*touch,side,265);
                    note(at+.0006f,.00074f,life,ring,.085f*level,side);
                    note(at+.001f,.0011f,life*.79f,ring+5.35f,.027f*level,-side);
                    if (i==JoRhythm::Held)
                    {
                        noise(at-.019f,.011f,.026f,990,1.7f,.021f*touch,-.066f);
                        note(at+.003f,.0039f,.096f*pace,ring*2.73f,.012f,.12f);
                    }
                }
                if (echo)
                {
                    const bool giving=cue==Sound::LightGiven;
                    note(.091f,.085f,.136f,giving ? D5*.5f:A5*.5f,.026f,.11f,giving ? A5*.5f:D5*.5f);
                    noise(.109f,.068f,.117f,1512,1.63f,.009f,-.13f);
                }
                else if (cue==Sound::EnamelAnswer)
                {
                    // The last strike slips off the rim onto the cloth.
                    noise(.892f,.014f,.041f,417,1.39f,.034f,.09f);
                    noise(.923f,.019f,.099f,1721,1.45f,.010f,.15f);
                }
                else if (cue==Sound::EnamelRound)
                {
                    // A second bowl beside hers resonates in sympathy.
                    note(.396f,.022f,.16f,D5,.024f,-.25f);
                    note(.881f,.018f,.11f,A5,.021f,.28f);
                }
            }

            void toll(float hz,float gain,float length)
            {
                constexpr float Ratio[] = {.5f,1.f,1.0039f,1.197f,1.506f,2.005f,2.64f,3.04f,4.22f,5.417f};
                constexpr float Volume[] = {.104f,.107f,.083f,.071f,.058f,.1f,.064f,.056f,.042f,.031f};
                for (int i=0;i<10;++i)
                    note(.001f,.002f,length/(1.f+Ratio[i]*Ratio[i]*.135f),hz*Ratio[i],gain*Volume[i],i%2?.22f:-.22f);
                noise(0,.0007f,.027f,1356,1.3f,.113f*gain);
            }

            // A couple of nearly coincident low modes and the shorter,
            // inharmonic upper modes of a hanging copper pipe. Hard strikes
            // excite the upper modes much more strongly than the return.
            void pipe(float at,float hz,float strength,float side)
            {
                noise(at,.0004f,.007f,2012,1.2f,.081f*strength,side);
                note(at,.0016f,.41f,hz,.110f*strength,side);
                note(at+.0009f,.0025f,.29f,hz+2.8f,.042f*strength,side+.06f);
                note(at,.001f,.158f,2.757f*hz,.039f*strength*strength,side);
                note(at,.0006f,.074f,5.395f*hz,.023f*strength*strength,side);
                note(at+.122f,.023f,.28f,hz-.42f,.019f*strength,-side);
            }

            void switchbox(Sound device)
            {
                // The same brass switch sits on all three boxes. After the
                // contacts close each machine picks up its own resonances.
                metal(.002f,.64f,945,-.07f);
                noise(.027f,.006f,.048f,498,1.3f,.049f);
                metal(.076f,.39f,587,.07f);
                if (device==Sound::Mirror)
                {
                    // The mirror tips up. A catch stops it against the outer
                    // ring and the stitched crack splits the glass modes.
                    noise(.087f,.037f,.081f,1682,4.6f,.025f);
                    note(.11f,.016f,.051f,461,.043f,.13f,724,.021f,19.f);
                    metal(.241f,.7f,1444,.03f);
                    note(.243f,.001f,.139f,2519,.028f,-.12f);
                    note(.245f,.003f,.33f,1174.66f,.065f,.12f);
                    note(.246f,.002f,.266f,1179.35f,.038f,-.07f);
                    note(.261f,.084f,.39f,587.33f,.091f,-.06f,0,.001f);
                    note(.423f,.121f,.303f,880,.062f,.04f,0,.002f);
                    note(.598f,.121f,.36f,987.77f,.052f,.16f,0,.0007f);
                    noise(.397f,.102f,.139f,3142,1.34f,.009f);
                }
                else if (device==Sound::Chimes)
                {
                    // A cut binding and a spring striker, slowing with each
                    // crossing of the gap between the two station chimes.
                    noise(.093f,.004f,.026f,2142,1.4f,.067f);
                    note(.099f,.002f,.062f,295,.058f,0,128,.035f,13.f);
                    pipe(.148f,587.33f,.97f,-.21f);
                    pipe(.356f,880,.84f,.21f);
                    pipe(.591f,587.33f,.57f,-.21f);
                    pipe(.861f,880,.32f,.21f);
                    pipe(1.198f,587.33f,.15f,-.21f);
                }
                else
                {
                    // A folded sail opens into the wind. A single zinc
                    // repair passes the bearing once per six sails.
                    wood(.122f,153,.41f);
                    noise(.15f,.026f,.128f,559,.96f,.071f);
                    note(.163f,.026f,.128f,169,.041f,0,325,.047f,17.f);
                    float at=.254f, gap=.178f;
                    for (int n=0;n<14;++n)
                    {
                        const float velocity=1.f-gap*3.f;
                        const float strength=velocity*unit((15.f-n)/6.f);
                        const float side=(n%2 ? .19f : -.19f)*velocity;
                        noise(at,.016f,.036f,310+327*velocity,1.4f,.077f*strength,side);
                        noise(at+.009f,.009f,.025f,1384,1.13f,.043f*strength,-side);
                        if (n%6==2) metal(at+.019f,.36f*strength,1087,side);
                        gap*=.912f;
                        at+=gap;
                    }
                    note(.237f,.474f,.339f,83,.094f,0,158,.012f,6.4f);
                    note(.524f,.41f,.38f,166,.059f,.13f,230,.008f,7.1f);
                    note(.918f,.27f,.372f,239,.055f,-.12f,249,.002f);
                }
            }

            void unload(Sound load)
            {
                // Pull a strap tight, release the buckle, slide a canvas
                // sheet over the tailgate and lower the actual cargo.
                noise(.0f,.021f,.037f,1803,1.1f,.056f);
                metal(.072f,.67f,978,-.16f);
                noise(.078f,.018f,.097f,481,.81f,.093f,-.1f);
                noise(.132f,.047f,.073f,2229,1.2f,.039f,.12f);
                note(.207f,.011f,.059f,411,.041f,-.01f,264,.031f,16.f);
                wood(.329f,109,.64f);
                if (load==Sound::LoadIron)
                {
                    metal(.35f,.81f,552,.14f);
                    metal(.435f,.69f,419,-.11f);
                    note(.441f,.001f,.131f,1727,.042f,-.14f);
                }
                else if (load==Sound::LoadGlass)
                {
                    for (int i=0; i<6; ++i)
                    {
                        const float at=.34f+.047f*i+random.between(0,.026f);
                        const float freq=random.between(1180,2030);
                        note(at,.001f,.068f,freq,.041f,random.between(-.27f,.27f));
                        note(at,.001f,.041f,2.51f*freq,.019f);
                    }
                }
                else
                {
                    wood(.38f,225,.48f);
                    wood(.476f,186,.44f);
                    wood(.504f,276,.37f);
                    wood(.643f,147,.51f);
                    noise(.664f,.003f,.064f,947,.93f,.051f);
                }
            }

            void leaveValley()
            {
                // Discard delayed contacts. Damp active resonances from the
                // present sample instead of cutting the audio at a zero crossing.
                for (int i=0;i<count;)
                {
                    auto& v=layers[i];
                    if (v.age<=0) { v=layers[--count]; continue; }
                    if (v.age<v.rise)
                    {
                        v.gain*=float(v.age)/v.rise;
                        v.rise=v.age;
                    }
                    v.loss=std::min(v.loss,.99835f);
                    v.stop=std::min(v.stop,v.age+Rate/10);
                    ++i;
                }
                for (auto* call : {&horn,&answer})
                    call->stop=call->age<=0 ? 0 : std::min(call->stop,call->age+Rate/10);
            }

            // Four accounts of the same rescue end with a pressure crack
            // running outwards and the same two faint, ringing ice modes.
            // The different objects leading into it are deliberately dry.
            void freeze(float at)
            {
                noise(at,.0009f,.016f,1380,.82f,.102f);
                note(at,.002f,.072f,236,.061f,0,87);
                note(at+.013f,.004f,.22f,1174,.023f,-.13f,1177);
                note(at+.073f,.008f,.162f,1760,.015f,.13f,1756);
                for (int i=0;i<5;++i)
                {
                    const float t=.019f+i*.019f+i*i*.006f;
                    const float side=i%2 ? -.075f*i : .075f*i;
                    const float pitch=random.between(2250,4510);
                    const float level=.043f/(1.f+.32f*i);
                    noise(at+t,.00036f,.0031f,pitch,1.31f,level,side);
                    note(at+t,.0008f,.017f,pitch,level*.34f,side,pitch*.82f);
                }
            }

            // Only one contact. Subsequent skips come from the swept body,
            // each with its own strike speed, material and listener bearing.
            void caseImpact(const Event& event)
            {
                using Surface=Collision::Material;
                const bool shell=event.sound==Sound::Shell;
                const bool damp=event.sound==Sound::SoftDrop;
                const float edge=shell ? random.between(1380,1580) : random.between(2160,2450);
                const float ring=damp ? .115f : shell ? .55f : 1.f;
                const float life=damp ? .004f : shell ? .009f : .021f;
                noise(0,.00019f,.0029f,damp ? 2150.f : 4970.f,1.1f,damp ? .058f : .092f);
                note(.0002f,.0003f,life,edge,.084f*ring);
                note(.0004f,.00024f,life*.63f,edge*2.19f,.047f*ring);
                if(shell) note(.001f,.00041f,.009f,482,.072f,0,372);
                else if(!damp) note(.0008f,.00025f,.006f,edge*3.51f,.026f);
                float rasp=1550;
                switch(event.contact)
                {
                    case Surface::Metal:
                        note(0,.00034f,.033f,1172,.061f);
                        note(.0002f,.00028f,.016f,3182,.034f); rasp=3280; break;
                    case Surface::Wood: wood(0,315,.29f); rasp=1120; break;
                    case Surface::Ice:
                        note(0,.00024f,.014f,3642,.041f);
                        noise(.001f,.0004f,.005f,5627,1.4f,.052f); rasp=3360; break;
                    case Surface::Cloth: noise(0,.002f,.022f,657,.86f,.12f); rasp=609; break;
                    case Surface::Sand: gravel(0,4,.044f,.061f,3242); rasp=2540; break;
                    case Surface::Ground: noise(0,.0007f,.015f,715,.83f,.125f); break;
                    default: noise(0,.00042f,.004f,1520,1.16f,.076f); break;
                }
                if(event.scrape>.10f)
                    noise(.002f,.0016f,.006f+.018f*event.scrape,rasp,.92f,.071f*event.scrape);
            }

            // A sound from the recovered scene. In each one a pair of
            // resonances settles from A to D, as in the ferry's answer.
            void ferryMemory(Sound scene)
            {
                switch(scene)
                {
                    case Sound::FerryPenny:
                    {
                        // Will spins a penny on the wooden ticket counter.
                        // The rolling rim chatters faster as the disc settles.
                        wood(.002f,221.f,.49f);
                        note(.003f,.0007f,.081f,2648,.062f,-.14f);
                        note(.004f,.0005f,.056f,4391,.037f,.09f);
                        float at=.049f, gap=.085f;
                        for(int i=0;i<7;++i)
                        {
                            const float side=-.21f+.062f*i;
                            noise(at,.0004f,.0037f,2290,1.13f,.134f-.012f*i,side);
                            note(at,.0007f,.015f,1763,.066f-.006f*i,side);
                            at+=gap;
                            gap*=.73f;
                        }
                        noise(at,.001f,.006f,1885,1.4f,.091f,.12f);
                        note(at,.001f,.113f,587.33f,.065f,.16f);
                        note(at,.001f,.055f,2654,.044f,-.08f);
                        note(at+.002f,.001f,.041f,1519,.038f,.15f);
                        note(at+.004f,.003f,.079f,293.665f,.053f,-.12f);
                        break;
                    }
                    case Sound::FerryList:
                        // Hal holds the list over his lamp. A crease opens,
                        // the wick catches and air hums in the lamp chimney.
                        noise(.002f,.017f,.031f,1448,1.31f,.123f,-.16f);
                        noise(.036f,.003f,.043f,3150,.86f,.074f,.08f);
                        noise(.082f,.008f,.021f,895,1.04f,.104f,.21f);
                        noise(.125f,.043f,.125f,268,.76f,.124f,-.08f);
                        note(.126f,.014f,.116f,415,.094f,-.07f,440);
                        gravel(.131f,6,.19f,.095f,3234);
                        note(.289f,.057f,.127f,293.665f,.089f,.12f,293.f,.007f);
                        note(.314f,.049f,.093f,586,.044f,-.22f);
                        break;
                    case Sound::FerryHeel:
                        // Ivo's heel loads the return spring. It twangs
                        // once, then ice runs outwards along the switch.
                        wood(.001f,144.f,.77f);
                        note(.025f,.001f,.064f,533,.073f,-.13f,441,.022f,37.f);
                        note(.027f,.001f,.026f,1684,.034f,.08f);
                        noise(.033f,.001f,.013f,1812,1.26f,.084f,-.21f);
                        noise(.068f,.003f,.019f,1082,1.9f,.122f,-.17f);
                        for(int i=0;i<4;++i)
                        {
                            const float at=.107f+.017f*i+.005f*i*i;
                            const float side=-.25f+.166f*i;
                            noise(at,.0004f,.005f,3240,1.32f,.118f,side);
                            note(at,.0014f,.039f,1760+351.f*i,.059f,side);
                        }
                        note(.223f,.002f,.159f,1174.66f,.057f,.19f);
                        note(.224f,.001f,.101f,1182,.034f,-.12f);
                        noise(.244f,.008f,.091f,3046,1.2f,.027f,.15f);
                        note(.229f,.003f,.143f,587.33f,.076f,-.09f);
                        break;
                    case Sound::FerryWire:
                        // Ruth's bell close to the left ear. The answer
                        // travels back through a narrow, vibrating wire.
                        noise(.001f,.0006f,.006f,2610,.88f,.115f,-.24f);
                        note(.002f,.001f,.182f,880,.097f,-.23f);
                        note(.003f,.001f,.117f,1903,.05f,-.15f);
                        note(.006f,.004f,.126f,440,.05f,-.27f);
                        noise(.076f,.081f,.068f,1434,3.5f,.062f,.09f);
                        note(.131f,.016f,.079f,1031,.038f,.069f,586,.015f,32.f);
                        note(.302f,.003f,.182f,587.33f,.081f,.26f);
                        note(.305f,.004f,.134f,583,.038f,.04f);
                        note(.305f,.002f,.119f,1288,.043f,.19f);
                        note(.323f,.018f,.14f,293.665f,.056f,.21f);
                        break;
                    case Sound::FerryThread:
                        // A thread pulled tight over the cut, one paired
                        // heartbeat, then the strand slips from Ruth's hand.
                        noise(.001f,.061f,.049f,946,1.7f,.101f,.14f);
                        note(.018f,.034f,.046f,384,.048f,.19f,474,.017f,27.f);
                        noise(.027f,.021f,.048f,3175,1.31f,.051f,-.13f);
                        note(.135f,.005f,.091f,129,.193f,0,67);
                        noise(.131f,.004f,.032f,226,1.09f,.13f,-.06f);
                        note(.236f,.003f,.063f,146.833f,.149f,-.086f,103);
                        note(.241f,.012f,.149f,293.665f,.083f,.09f);
                        noise(.346f,.002f,.013f,2077,.81f,.065f,-.17f);
                        note(.351f,.001f,.049f,587.33f,.041f,-.13f,541.f);
                        noise(.356f,.006f,.042f,1074,1.06f,.053f,.16f);
                        break;
                    default: break;
                }
            }

            // A reaction is the sound of a material changing at the target.
            // The hand, muzzle and direct impact already own the attack.
            void reaction(const Event& event)
            {
                switch(event.sound)
                {
                    case Sound::Scald:
                        // Trapped water vents through a fissure. The jet
                        // broadens as pressure falls, leaving a wet sputter.
                        noise(.002f,.002f,.025f,1635,1.48f,.157f);
                        note(.003f,.004f,.045f,379,.091f,0,165);
                        noise(.006f,.014f,.068f,3640,.85f,.137f);
                        noise(.024f,.038f,.078f,1984,.91f,.129f,-.09f);
                        noise(.079f,.051f,.091f,792,.76f,.101f,.11f);
                        bubble(.097f,1240,.065f,-.07f);
                        bubble(.148f,918,.058f,.07f);
                        bubble(.213f,693,.049f,.12f);
                        break;
                    case Sound::ColdSplit:
                        // A stressed shell opens along a second fault. A
                        // few unequal slivers land after the split itself.
                        noise(.0f,.00042f,.009f,2356,1.2f,.197f);
                        note(.002f,.0008f,.023f,874,.082f,-.04f,570);
                        noise(.032f,.00053f,.017f,537,.78f,.205f,.08f);
                        note(.033f,.0011f,.032f,327,.103f,.06f,196);
                        note(.036f,.0012f,.048f,1447,.069f,.01f);
                        for(int i=0;i<3;++i)
                        {
                            const float t=.087f+i*.031f+i*i*.019f+random.between(0,.011f);
                            const float hz=random.between(1640,2880);
                            const float side=i%2 ? -.16f:.12f;
                            noise(t,.0006f,.0037f,2708,1.58f,.098f,side);
                            note(t,.00075f,.033f,hz,.056f-.009f*i,side,hz*.951f);
                        }
                        break;
                    case Sound::FlashFlame:
                        // A short electrical break, a pocket of gas catches,
                        // then embers flutter out of the retreating flame.
                        noise(.001f,.00046f,.005f,2560,1.63f,.187f);
                        noise(.008f,.0004f,.004f,1365,1.19f,.156f);
                        noise(.023f,.003f,.043f,295,.91f,.193f);
                        note(.024f,.0024f,.059f,211,.166f,0,73);
                        noise(.039f,.026f,.089f,537,.85f,.147f,-.081f);
                        noise(.082f,.019f,.046f,985,.89f,.086f,.091f);
                        gravel(.066f,5,.15f,.097f,1380.f);
                        break;
                    case Sound::IceWire:
                        // Three very short forks crossing the frozen film.
                        // A taut wire rings above the last discharge.
                        for(int i=0;i<3;++i)
                        {
                            const float t=i*.014f+i*i*.008f,side=.129f*(i-1);
                            noise(t,.00034f,.005f,2640-i*352.f,1.12f,.177f-.014f*i,side);
                            note(t+.001f,.001f,.035f,619.f+i*341.f,.091f,side,731.f+i*414.f);
                        }
                        note(.055f,.002f,.101f,1175,.086f,0,1171,.011f,46);
                        note(.058f,.002f,.065f,2372,.036f,-.05f,2349);
                        noise(.064f,.014f,.052f,1721,2.17f,.075f,.095f);
                        break;
                    case Sound::BloodDraw:
                    case Sound::BloodMend:
                    {
                        // The hand sound already has a heartbeat. The low
                        // returning strand starts on the other side, draws
                        // taut and releases into a breath at the listener.
                        const bool ally=event.sound==Sound::BloodMend;
                        const float end=event.secondary>0 ? event.secondary:(ally ? .37f:.22f);
                        const float start=ally ? .14f*end:0.f,home=-event.pan;
                        const float hz=ally ? 369.994f:293.665f;
                        noise(start,.004f,.025f,529,1.64f,.138f);
                        note(start,.006f,.046f,192,.087f,0,288);
                        noise(end*.37f,.023f,.049f,1019,2.45f,.101f,home*.35f);
                        note(end*.46f,.014f,.054f,hz*.87f,.074f,home*.53f,hz*1.44f);
                        noise(end*.72f,.013f,.032f,1852,1.1f,.09f,home*.79f);
                        noise(end,.006f,.028f,643,1.43f,.111f,home);
                        note(end,.008f,.092f,hz,.107f,home,hz*1.003f);
                        note(end+.013f,.009f,.073f,hz*2.01f,.047f,home-.061f);
                        if(ally) note(end+.024f,.009f,.079f,554.365f,.061f,home+.036f);
                        noise(end+.033f,.028f,.075f,832,.74f,.076f,home);
                        break;
                    }
                    case Sound::WardCatch:
                        // A bowed lamp guard takes the blow on its rim.
                        // The glass inside answers in the ward's fifth.
                        noise(.002f,.001f,.012f,1330,1.34f,.162f);
                        note(.003f,.0014f,.039f,524,.105f,0,363);
                        noise(.014f,.009f,.026f,2131,1.97f,.084f,.084f);
                        note(.019f,.002f,.072f,881,.088f,-.059f,880);
                        note(.027f,.006f,.097f,587.33f,.093f,.044f);
                        note(.033f,.0016f,.037f,2153,.029f,.081f);
                        noise(.049f,.019f,.052f,703,.92f,.089f);
                        break;
                    default: break;
                }
            }

            void trigger(const Event& event)
            {
                current=event;
                if(event.contact!=Collision::Material::None) { caseImpact(event); return; }
                switch (event.sound)
                {
                    case Sound::Boardwalk:
                        wood(0,random.between(118,159),.73f);
                        noise(.002f,.003f,.028f,320,1.3f,.17f);
                        wood(.057f,243,.31f);
                        noise(.061f,.006f,.043f,1520,.74f,.046f);
                        note(.021f,.019f,.056f,634,.022f,-.13f,390,.048f,19);
                        break;
                    case Sound::Bearing:
                        noise(.002f,.06f,.23f,243,1.7f,.11f);
                        note(.018f,.033f,.117f,563,.039f,.08f,392,.067f,13);
                        metal(.054f,.31f,771,.08f);
                        wood(.304f,149,.46f);
                        metal(.463f,.19f,1674,.02f);
                        noise(.437f,.082f,.241f,677,1.21f,.051f);
                        break;
                    case Sound::GroundBreak:
                        noise(0,.027f,.136f,78,1.05f,.29f);
                        noise(.052f,.031f,.119f,489,.87f,.115f);
                        gravel(.088f,11,.308f,.144f,1203.f);
                        note(.021f,.102f,.216f,184,.063f,.14f,79,.231f,8);
                        gravel(.266f,6,.297f,.052f,3212.f);
                        break;
                    case Sound::Scald:
                    case Sound::ColdSplit:
                    case Sound::FlashFlame:
                    case Sound::IceWire:
                    case Sound::BloodDraw:
                    case Sound::BloodMend:
                    case Sound::WardCatch: reaction(event); break;
                    case Sound::FerryPenny:
                    case Sound::FerryList:
                    case Sound::FerryHeel:
                    case Sound::FerryWire:
                    case Sound::FerryThread: ferryMemory(event.sound); break;
                    case Sound::EnamelCall:
                    case Sound::EnamelAnswer:
                    case Sound::EnamelRound:
                    case Sound::LightGiven:
                    case Sound::LightTaken: enamel(event.sound); break;
                    case Sound::Dirt:
                    case Sound::Grass:
                    case Sound::Stone:
                    {
                        const bool stone=event.sound==Sound::Stone, grass=event.sound==Sound::Grass;
                        // Heel, rolling sole, then release. Rub and grit sit
                        // above the shared low pressure through the boot.
                        const float toe=random.between(.026f,.059f);
                        noise(0,.002f,.021f,stone ? 163.f : 119.f,1.07f,grass ? .113f : .149f);
                        note(.001f,.0029f,.017f,151.f,.062f,0,82.f);
                        noise(toe,.011f,.029f,277.f,1.19f,.103f);
                        noise(toe+.031f,.013f,.027f,1161.f,.84f,.024f);
                        noise(toe+.045f,.024f,.031f,grass ? 2717.f : 1640.f,.88f,.029f);
                        if (stone)
                        {
                            note(.001f,.0008f,.017f,924,.042f);
                            noise(0,.0006f,.009f,2504.f,1.21f,.105f);
                            noise(toe+.009f,.002f,.008f,1770.f,1.5f,.067f);
                            gravel(.04f,3,.05f,.025f,2470.f);
                        }
                        else
                        {
                            noise(.003f,.01f,.041f,grass ? 2886.f : 1490.f,.83f,.059f);
                            gravel(.008f,grass ? 6 : 9,.123f,grass ? .031f : .066f,grass ? 3432.f : 1724.f);
                            if (grass) noise(.043f,.046f,.04f,3965.f,1.6f,.047f);
                        }
                        break;
                    }
                    case Sound::Snow:
                    case Sound::Sand:
                    {
                        const bool snow=event.sound==Sound::Snow;
                        // Fine loose grains shear through the sole release.
                        // Snow adds a higher, compressed squeak under load.
                        noise(0,.006f,.031f,113.f,.92f,.149f);
                        noise(.009f,.017f,.069f,snow ? 1672.f : 832.f,.86f,.093f);
                        noise(.026f,.014f,.057f,snow ? 3316.f : 1651.f,1.8f,.041f);
                        gravel(.011f,11,.144f,snow ? .049f : .027f,snow ? 2421.f : 1891.f);
                        if (snow) noise(.027f,.031f,.022f,1273.f,7.3f,.042f);
                        break;
                    }
                    case Sound::Jump:
                        noise(.004f,.021f,.041f,244.f,.86f,.128f);
                        noise(.024f,.017f,.037f,1853.f,.96f,.059f);
                        gravel(0,5,.087f,.04f,1663.f);
                        break;
                    case Sound::Landing:
                        noise(0,.004f,.045f,103,1.1f,.21f);
                        note(.002f,.002f,.039f,132,.123f,0,61.f);
                        noise(.022f,.003f,.041f,262.f,.76f,.163f,-.23f);
                        noise(.059f,.016f,.043f,796.f,.82f,.079f,.19f);
                        break;
                    case Sound::Clothing:
                        noise(.001f,.017f,.063f,706.f,.83f,.054f,.11f);
                        noise(.033f,.034f,.047f,1790.f,.67f,.071f,-.25f);
                        noise(.097f,.012f,.033f,2341.f,.91f,.039f);
                        note(.08f,.002f,.015f,1346,.022f);
                        break;
                    case Sound::Hurt:
                        noise(0,.001f,.048f,149.f,.83f,.243f);
                        noise(.001f,.003f,.021f,984.f,.78f,.146f);
                        noise(.038f,.024f,.083f,705.f,.96f,.079f);
                        note(.005f,.002f,.057f,123,.109f,0,57.f);
                        break;
                    case Sound::Breathe:
                        noise(0,.074f,.109f,1150.f,1.6f,.067f);
                        noise(.044f,.084f,.147f,518,1.f,.075f);
                        noise(.37f,.076f,.143f,439,1.53f,.074f);
                        noise(.383f,.083f,.116f,948,1.3f,.056f);
                        break;
                    case Sound::Chip:
                        noise(0,.0004f,.013f,1395,1.21f,.237f);
                        wood(.003f,348,.68f);
                        gravel(.016f,8,.182f,.092f,2611.f);
                        break;
                    case Sound::Chop:
                    case Sound::Hit:
                        noise(0,.0007f,.023f,321,1.08f,.274f);
                        noise(.002f,.001f,.019f,1238,.72f,.125f);
                        note(.002f,.002f,.027f,197,.11f,0,83.f);
                        if (event.sound==Sound::Chop) wood(.002f,146,.61f);
                        gravel(.01f,5,.074f,.064f,1716.f);
                        break;
                    case Sound::Birds:
                    {
                        const float base=random.between(1760.f,2470.f);
                        const float gap=random.between(.095f,.185f);
                        if (random.bipolar()>.31f)
                        {
                            for (int i=0; i<5; ++i)
                            {
                                const float at=.075f*i+.008f*i*i;
                                note(at,.008f,.018f,base*(1.1f+.04f*i),.024f,.035f*i,base*.91f,.015f,19.f);
                                noise(at,.007f,.015f,base*1.28f,2.35f,.009f);
                            }
                            break;
                        }
                        note(0,.023f,.048f,base,.031f,0,base*1.53f,.018f,23.f);
                        note(gap,.017f,.038f,base*1.44f,.024f,.07f,base*.86f,.015f,19.f);
                        if (random.bipolar()>-.24f)
                        {
                            note(.28f,.011f,.032f,base,.024f,-.06f,base*1.28f,.042f,24.f);
                            note(.37f,.011f,.036f,base*1.24f,.022f,.03f,base,.042f,26.f);
                        }
                        noise(0,.027f,.084f,base*1.5f,3.f,.009f);
                        break;
                    }
                    case Sound::Owl:
                        note(0,.083f,.157f,397,.044f,0,339,.012f,8);
                        note(.41f,.064f,.255f,374,.041f,0,291,.015f,6);
                        note(.41f,.051f,.138f,748,.011f,0,582,.012f,7);
                        noise(.4f,.077f,.19f,632,3.f,.013f);
                        break;
                    case Sound::Gull:
                        note(.001f,.043f,.133f,937,.034f,0,554,.023f,11.f);
                        note(.001f,.054f,.144f,1874,.013f,.03f,1108,.022f,11.f);
                        noise(.003f,.056f,.146f,993.f,4.7f,.031f);
                        note(.41f,.062f,.149f,817,.033f,-.06f,489,.027f,8.f);
                        break;
                    case Sound::Cricket:
                        for (int i=0;i<12;++i)
                            note(float(i/4)*.285f+float(i%4)*.028f,.003f,.008f,4193,.016f,.12f,4378,.005f,37);
                        break;
                    case Sound::Kindling:
                        gravel(0,4,.147f,.052f,2753.f);
                        noise(.012f,.001f,.013f,616.f,1.8f,.059f);
                        break;
                    case Sound::TownBell: toll(293.665f,.68f,.91f); break;
                    case Sound::Distant:
                        noise(0,.16f,.51f,85,.94f,.069f);
                        throat(.01f,.114f,.39f,91,63,.061f);
                        noise(.15f,.081f,.28f,433,1.6f,.042f);
                        break;
                    // Each footfall carries its own equipment. The second
                    // contact follows the firmer stone sooner than grass.
                    case Sound::HuskStep:
                    {
                        const float toe=event.secondary+random.between(.003f,.013f);
                        const float loose=toe+random.between(.018f,.049f);
                        noise(0,.0018f,.018f,207,1.19f,.128f);
                        note(.001f,.002f,.022f,181,.069f,0,108);
                        noise(toe,.0011f,.012f,917,1.74f,.082f);
                        note(toe,.0009f,.016f,random.between(570,704),.064f);
                        // The little dry knock as the joints unload, then a
                        // loose ring catching its stop on the pack strap.
                        noise(loose,.0009f,.008f,1557,1.92f,.063f);
                        note(loose,.0006f,.014f,random.between(1080,1308),.051f);
                        note(loose+.014f,.001f,.023f,2357,.022f);
                        break;
                    }
                    case Sound::BrineStep:
                    {
                        const float toe=.015f+event.secondary;
                        const float peel=toe+random.between(.021f,.047f);
                        noise(0,.005f,.032f,138,1.47f,.139f);
                        noise(.003f,.011f,.024f,424,1.31f,.067f);
                        noise(toe,.006f,.018f,1372,1.07f,.054f);
                        noise(peel,.021f,.036f,752,1.47f,.055f);
                        note(peel,.009f,.018f,158,.058f,0,324,.027f,9.f);
                        // A broad wet pad releases in patches. Two smaller
                        // cavities open late, a little higher each time.
                        note(peel+.019f,.002f,.008f,508,.039f,0,826);
                        note(peel+.034f,.001f,.005f,811,.026f,0,1129);
                        noise(peel+.043f,.012f,.029f,2268,.94f,.024f);
                        break;
                    }
                    case Sound::WardenStep:
                    {
                        const float rollAt=event.secondary+.013f;
                        const float split=rollAt+random.between(.014f,.025f);
                        noise(0,.002f,.046f,82,1.32f,.151f);
                        note(.001f,.003f,.069f,102,.142f,0,48);
                        noise(.003f,.004f,.02f,283,1.31f,.081f);
                        // The two cloven pads take the weight in succession.
                        noise(rollAt,.003f,.023f,158,1.48f,.118f,-.043f);
                        noise(split,.002f,.018f,266,1.77f,.091f,.043f);
                        noise(split+.006f,.011f,.033f,1545,.92f,.049f);
                        const float buckle=split+random.between(.024f,.046f);
                        note(buckle,.002f,.048f,393,.049f,0,318);
                        note(buckle+.006f,.001f,.019f,1176,.021f);
                        break;
                    }
                    case Sound::ToeDrag:
                        noise(0,.007f,.029f,248,1.17f,.071f);
                        noise(.007f,.041f,.056f,1330,.88f,.069f);
                        noise(.065f,.038f,.027f,498,1.93f,.062f);
                        gravel(.036f,4,.116f,.058f,2012);
                        break;
                    // A draw ends in tension. A separate contact from the
                    // simulation releases it. A missed swing stays quiet.
                    case Sound::HuskDraw:
                        noise(0,.014f,.037f,1143,1.11f,.062f);
                        note(.011f,.001f,.025f,346,.062f,0,418);
                        noise(.053f,.002f,.011f,854,2.12f,.078f);
                        note(.054f,.001f,.012f,1093,.048f);
                        noise(.087f,.035f,.045f,467,1.57f,.072f);
                        note(.123f,.001f,.037f,691,.046f);
                        note(.126f,.001f,.019f,2028,.023f);
                        break;
                    case Sound::BrineDraw:
                        throat(0,.037f,.072f,96,174,.116f);
                        noise(.005f,.031f,.058f,374,1.54f,.068f);
                        noise(.048f,.058f,.037f,1089,1.72f,.052f);
                        note(.081f,.006f,.018f,264,.043f,0,603,.022f,12.f);
                        noise(.134f,.027f,.044f,1589,1.46f,.037f);
                        break;
                    case Sound::WardenDraw:
                        // The breastplate lifts on a short rough intake.
                        throat(0,.056f,.084f,62,104,.175f);
                        noise(.003f,.062f,.065f,184,1.29f,.073f);
                        noise(.017f,.081f,.046f,597,.87f,.068f);
                        note(.069f,.019f,.058f,114,.074f,0,188,.041f,6.f);
                        noise(.117f,.001f,.019f,722,1.07f,.099f);
                        note(.12f,.0007f,.044f,316,.072f);
                        note(.126f,.001f,.027f,1034,.031f);
                        break;
                    case Sound::Claw:
                        // Short follow-through behind the separate damage,
                        // gate or beacon response. No second bass impact.
                        noise(0,.001f,.016f,619,1.28f,.112f);
                        noise(.003f,.006f,.015f,2413,1.31f,.056f);
                        note(.004f,.0017f,.021f,331,.063f,0,153);
                        noise(.016f,.013f,.039f,291,1.02f,.069f);
                        noise(.019f,.023f,.026f,845,1.31f,.048f);
                        break;
                    case Sound::OrraBinding:
                    {
                        // A taut filament gives at the joint. The frayed
                        // strands stop one by one as the line reels back.
                        const float loose=event.secondary;
                        noise(0,.0007f,.008f,2042,1.78f,.109f);
                        noise(.0017f,.004f,.019f,865,1.38f,.068f);
                        note(.001f,.001f,.046f,774,.061f,0,435,.014f,29);
                        note(.002f,.0008f,.021f,1631,.032f,0,937);
                        note(.003f,.0006f,.013f,2554,.022f,0,1418);
                        noise(loose,.001f,.012f,2337,2.28f,.056f,-.052f);
                        noise(loose+.008f,.002f,.021f,1295,2.17f,.047f,.046f);
                        note(loose+.013f,.002f,.025f,416,.031f,0,250);
                        break;
                    }
                    case Sound::OrraBrine:
                    {
                        // A narrow wet lash separates into droplets. Small
                        // bubbles pinch off at a higher resonance as they rise.
                        const float drip=.041f+event.secondary;
                        const float last=drip+random.between(.041f,.074f);
                        noise(0,.0014f,.017f,631,.84f,.103f);
                        noise(.002f,.003f,.018f,2356,1.45f,.064f);
                        noise(.006f,.011f,.028f,1407,.77f,.056f);
                        note(.003f,.0017f,.014f,309,.061f,0,522);
                        note(.017f,.001f,.011f,568,.047f,-.037f,757);
                        noise(drip,.0006f,.006f,3256,1.61f,.057f,.085f);
                        note(drip+.001f,.001f,.012f,832,.045f,.071f,1216);
                        noise(last,.0005f,.007f,2287,1.83f,.041f,-.09f);
                        note(last+.002f,.0007f,.009f,1222,.034f,-.081f,2082);
                        break;
                    }
                    case Sound::OrraShard:
                    {
                        // A hard red shard shears across its length. Two
                        // shorter splinters ring above the stress fracture.
                        const float split=.004f+.48f*event.secondary;
                        const float chip=split+random.between(.014f,.029f);
                        noise(0,.0005f,.011f,1351,1.06f,.109f);
                        noise(.002f,.002f,.023f,429,1.23f,.077f);
                        note(.001f,.0014f,.033f,384,.055f,0,231);
                        note(.002f,.0006f,.025f,1192,.043f);
                        noise(split,.0005f,.009f,2773,1.56f,.083f);
                        note(split,.0007f,.052f,1867,.037f,.034f,1848);
                        note(split+.001f,.0004f,.014f,3614,.016f);
                        noise(chip,.0006f,.012f,1678,1.83f,.048f,-.066f);
                        note(chip+.002f,.0008f,.029f,2456,.024f,-.063f);
                        break;
                    }
                    case Sound::Bones:
                        for (int i=0;i<5;++i)
                        {
                            const float at=.072f*i+random.between(0,.019f);
                            wood(at,random.between(361,602),.47f);
                            note(at,.0006f,.021f,random.between(1247,1652),.038f);
                        }
                        gravel(0,7,.38f,.042f,1357.f);
                        break;
                    case Sound::Ghoul:
                        throat(0,.064f,.27f,137,83,.109f);
                        noise(.009f,.087f,.248f,623.f,1.16f,.071f);
                        noise(.082f,.053f,.19f,1764.f,2.34f,.041f);
                        break;
                    case Sound::Demon:
                        throat(0,.054f,.37f,76,56,.167f);
                        throat(.067f,.067f,.23f,107,64,.061f,.18f);
                        noise(.024f,.059f,.32f,306,1.8f,.087f);
                        noise(.086f,.032f,.149f,1675,1.41f,.041f,-.23f);
                        break;
                    case Sound::Fall:
                        noise(0,.002f,.048f,748,.8f,.156f);
                        noise(.135f,.027f,.092f,172.f,.82f,.144f);
                        wood(.169f,207,.38f);
                        gravel(.041f,9,.32f,.065f,1230.f);
                        break;
                    case Sound::Gate:
                        wood(0,176,1.f);
                        wood(.033f,224,.57f);
                        gravel(.014f,7,.198f,.087f,1625.f);
                        noise(.034f,.021f,.08f,309,1.25f,.097f);
                        break;
                    case Sound::CapShear:
                        // Zinc strap pulls free, then the two leaning racks
                        // strike the paving. Crown bounce lasts 114 ms.
                        noise(.018f,.001f,.028f,2471,1.91f,.131f);
                        note(.023f,.002f,.046f,1522,.067f,.04f,1039,.037f,53);
                        metal(.279f,1.06f,814,-.13f);
                        note(.280f,.0009f,.094f,1391,.054f,-.11f);
                        noise(.294f,.012f,.038f,1263,1.85f,.087f,.09f);
                        note(.286f,.001f,.063f,743,.062f,.11f);
                        metal(.393f,.47f,1119,.08f);
                        noise(.445f,.0006f,.011f,2075,1.5f,.066f);
                        break;
                    case Sound::PlankFall:
                        // Posts tip forward before the upper planks hit.
                        // Leave the low end to the original strike.
                        noise(.084f,.008f,.036f,1647,1.34f,.084f);
                        noise(.166f,.001f,.018f,816,1.14f,.141f,-.16f);
                        note(.168f,.001f,.026f,571,.081f,-.12f,487);
                        wood(.237f,328,.83f);
                        // 104 ms post rebound, then a loose brace skitters.
                        noise(.270f,.001f,.019f,707,1.25f,.131f,.15f);
                        note(.271f,.001f,.034f,386,.084f,.14f);
                        gravel(.279f,4,.109f,.092f,1713);
                        noise(.378f,.001f,.012f,992,1.21f,.11f,.14f);
                        note(.379f,.001f,.019f,482,.052f,.12f);
                        noise(.416f,.001f,.016f,1247,1.13f,.074f,-.14f);
                        note(.441f,.001f,.023f,641,.043f,-.09f);
                        noise(.489f,.0008f,.007f,1788,1.5f,.049f);
                        break;
                    case Sound::Beacon:
                        noise(0,.003f,.047f,271,1.18f,.209f);
                        note(.004f,.008f,.23f,294,.094f);
                        note(.009f,.02f,.28f,437,.064f);
                        note(.013f,.003f,.071f,1102,.056f);
                        break;

                    case Sound::Lamp:
                        note(.003f,.002f,.066f,1727,.043f);
                        note(.033f,.003f,.046f,2286,.031f,-.12f);
                        note(.071f,.005f,.062f,987,.021f);
                        noise(.026f,.01f,.14f,412,.73f,.031f);
                        break;
                    case Sound::Alarm:
                        toll(331.f,.86f,1.21f);
                        break;
                    case Sound::Roof:
                        // Roof ties break first. Tiles slide and strike in an
                        // accelerating cascade, ending in a broad timber hit.
                        wood(0,221,.62f);
                        noise(.019f,.052f,.24f,632,1.2f,.114f);
                        for (int i=0;i<4;++i)
                        {
                            const float t=.24f+.35f*i-.027f*i*i;
                            wood(t,random.between(113,296),.42f+.12f*i);
                            gravel(t,4,.23f,.081f,1822.f);
                        }
                        noise(.24f,.58f,.32f,117,.87f,.161f);
                        noise(.89f,.043f,.28f,271,.74f,.13f);
                        break;
                    case Sound::Breach:
                        noise(.001f,.001f,.063f,1274,1.3f,.256f);
                        noise(.002f,.009f,.104f,328,.88f,.247f);
                        note(0,.002f,.163f,97,.274f,0,41);
                        noise(.015f,.027f,.42f,83,1.3f,.229f);
                        wood(.141f,108,.87f);
                        wood(.234f,138,.59f);
                        gravel(.071f,10,.84f,.087f,2241.f);
                        noise(.219f,.106f,.212f,976,.84f,.065f);
                        break;
                    case Sound::Bronze:
                        toll(316.f,.71f,.44f);
                        wood(.016f,146,.83f);
                        note(.196f,.002f,.263f,374,.063f,.16f);
                        break;
                    case Sound::Tumble:
                        noise(0,.003f,.061f,151,1.3f,.217f);
                        noise(.003f,.004f,.042f,774,.83f,.187f);
                        note(.001f,.003f,.059f,113,.166f,0,54);
                        noise(.107f,.02f,.123f,536,.86f,.094f,-.37f);
                        note(.15f,.056f,.36f,1518,.028f);
                        break;
                    case Sound::GiantStep:
                    case Sound::Palm:
                    {
                        const bool hand=event.sound==Sound::Palm;
                        note(.003f,.004f,.156f,hand ? 119.f : 94.f,.203f,0,48.f);
                        noise(.001f,.003f,.186f,hand ? 146.f : 83.f,1.13f,.248f);
                        noise(.007f,.007f,.084f,398,1.27f,.113f);
                        wood(.024f,hand ? 182.f : 127.f,.76f);
                        gravel(.042f,7,.38f,.081f,1685.f);
                        if (hand)
                        {
                            wood(.085f,239,.53f);
                            wood(.122f,252,.39f);
                        }
                        break;
                    }
                    case Sound::Kneel:
                        noise(.002f,.234f,.31f,216,1.1f,.106f);
                        noise(.124f,.16f,.29f,762,.92f,.057f);
                        note(.084f,.168f,.171f,475,.041f,.16f,181,.027f,18.f);
                        gravel(.041f,6,.76f,.067f,1674.f);
                        break;
                    case Sound::Watcher:
                        throat(0,.191f,.41f,63,42,.109f);
                        noise(.084f,.185f,.31f,317,1.72f,.132f);
                        noise(.207f,.191f,.21f,761,1.52f,.064f);
                        break;
                    case Sound::Blink:
                        noise(.001f,.013f,.019f,818,1.31f,.103f);
                        noise(.071f,.013f,.008f,1066,1.21f,.069f);
                        note(.051f,.001f,.011f,961,.037f);
                        break;
                    case Sound::Reach:
                        noise(.003f,.37f,.43f,164,1.92f,.103f);
                        noise(.31f,.24f,.58f,956,1.3f,.068f);
                        note(.48f,.49f,.46f,79,.082f,.11f,141,.023f,4.f);
                        note(.67f,.62f,.42f,149,.049f,.12f,213,.013f,5.f);
                        noise(1.38f,.83f,.48f,116,2.1f,.131f);
                        gravel(1.77f,8,.51f,.062f,1277.f);
                        break;
                    case Sound::Sweep:
                        noise(0,.201f,.129f,103,1.2f,.192f,-.19f);
                        noise(.052f,.312f,.105f,344,.82f,.221f,.16f);
                        noise(.238f,.221f,.05f,1639,.98f,.147f,.71f);
                        note(.039f,.327f,.076f,538,.092f,.35f,83);
                        break;
                    case Sound::Flash:
                        noise(0,.002f,.048f,632,.88f,.302f);
                        noise(.003f,.018f,.103f,128,1.f,.249f);
                        note(.001f,.004f,.101f,141,.231f,0,44);
                        note(.041f,.081f,.143f,880,.047f,.23f,146);
                        note(.048f,.071f,.158f,1320,.037f,-.24f,219);
                        break;
                    case Sound::Thunder:
                    {
                        // Several segments of the channel reach the listener
                        // at different times. The cloud base answers across
                        // the stereo field long after the narrow initial rip.
                        const float split=random.between(.08f,.22f);
                        noise(.004f,.009f,.041f,1139,1.15f,.067f);
                        noise(.006f,.014f,.082f,434,.91f,.103f);
                        noise(.015f,.034f,.23f,133,1.2f,.114f);
                        noise(split,.007f,.106f,283,1.26f,.117f,-.24f);
                        noise(split+.027f,.047f,.32f,85,1.28f,.152f,.31f);
                        for (int i=0; i<5; ++i)
                        {
                            const float t=split+.19f+.24f*i+random.between(0,.13f);
                            const float side=random.between(-.79f,.79f);
                            noise(t,.058f+.029f*i,.21f+.038f*i,random.between(65,144),1.2f,.091f-.011f*i,side);
                            if (i<3) noise(t+.019f,.024f,.153f,288,1.31f,.054f-.009f*i,-side);
                        }
                        break;
                    }
                    case Sound::Drip:
                        noise(.001f,.001f,.009f,2721,.74f,.063f);
                        note(.003f,.002f,.007f,1703,.028f,0,3430.f);
                        noise(.019f,.002f,.017f,801,1.12f,.043f);
                        break;
                    case Sound::Strap:
                        noise(0,.011f,.031f,442,1.f,.072f);
                        noise(.017f,.023f,.027f,1421,1.2f,.049f,-.19f);
                        metal(.044f,.26f,1374,.13f);
                        noise(.057f,.004f,.02f,371,.97f,.058f);
                        break;
                    case Sound::Sling:
                        noise(0,.016f,.059f,918,.79f,.057f,.19f);
                        noise(.028f,.014f,.038f,2432,1.25f,.046f,-.19f);
                        note(.033f,.011f,.021f,719,.021f,-.18f,431,.038f,41);
                        metal(.061f,.62f,854,-.1f);
                        wood(.115f,284,.29f);
                        break;
                    case Sound::Latch:
                        metal(.001f,.86f,829,.18f);
                        noise(.007f,.006f,.034f,376,1.1f,.092f);
                        noise(.016f,.019f,.018f,1323,1.46f,.053f);
                        metal(.057f,.87f,568,-.12f);
                        note(.057f,.003f,.013f,217,.056f);
                        break;
                    case Sound::WetStep:
                        noise(.001f,.005f,.027f,511,1.2f,.104f);
                        noise(.017f,.013f,.047f,2106,1.11f,.075f,.11f);
                        gravel(.039f,7,.116f,.053f,2755);
                        note(.092f,.002f,.007f,801,.021f,.17f,1839);
                        break;
                    case Sound::Brass:
                    {
                        // The rim rings first. The mouth then grazes the
                        // paving, followed by two progressively shorter skips.
                        const float edge=random.between(2160,2450);
                        // Match CaseMotion::Case after the first touchdown.
                        // The third contact uses the same coefficient of restitution.
                        const float skip=event.secondary>0.f ? event.secondary : random.between(.27f,.36f);
                        const float settle=skip*1.31f;
                        const float drift=random.between(-.12f,.12f);
                        noise(0,.00021f,.0027f,4970,1.1f,.112f);
                        note(0,.00033f,.020f,edge,.084f);
                        note(.0004f,.00024f,.012f,edge*2.19f,.048f);
                        note(.0008f,.00024f,.006f,edge*3.51f,.024f);
                        noise(.004f,.00042f,.004f,1127,1.79f,.044f);
                        note(.006f,.0003f,.017f,edge*1.47f,.029f);
                        noise(skip,.00023f,.002f,3728,1.12f,.056f,drift);
                        note(skip,.0004f,.013f,edge*.995f,.042f,drift);
                        note(skip,.00036f,.009f,edge*2.17f,.015f,drift);
                        note(settle,.00031f,.009f,edge,.022f,drift*1.4f);
                        noise(settle+.014f,.008f,.018f,1372,1.34f,.014f,drift*1.6f);
                        break;
                    }
                    case Sound::Shell:
                    {
                        // A brass base, then the light plastic wall and open
                        // hull. The low, short cavity resonance dies rapidly.
                        const float edge=random.between(1442,1703);
                        const float skip=event.secondary>0.f ? event.secondary : random.between(.18f,.24f);
                        noise(0,.00029f,.0032f,2531,.97f,.116f);
                        note(0,.00049f,.012f,edge,.051f);
                        note(.0006f,.00038f,.006f,edge*2.28f,.026f);
                        noise(.005f,.0011f,.009f,703,1.51f,.088f);
                        note(.004f,.0008f,.010f,486,.073f);
                        noise(skip,.0007f,.005f,1234,1.34f,.056f,.068f);
                        note(skip,.0009f,.007f,649,.032f,.058f);
                        noise(skip*1.21f,.0032f,.021f,788,.86f,.022f,.1f);
                        break;
                    }
                    case Sound::SoftDrop:
                    {
                        // Dirt, grass and snow absorb the rim and stop the
                        // tumble. Keep a trace of metal inside the grit.
                        noise(0,.0005f,.005f,1320,.94f,.098f);
                        noise(.001f,.001f,.008f,537,1.27f,.053f);
                        note(0,.00072f,.005f,2013,.026f);
                        gravel(.002f,3,.021f,.034f,2218);
                        break;
                    }
                    case Sound::Slap:
                        noise(0,.002f,.022f,643,1.06f,.149f);
                        noise(.003f,.003f,.039f,212,.84f,.122f);
                        noise(.017f,.012f,.067f,921,.93f,.049f,-.34f);
                        noise(.033f,.036f,.095f,149,.87f,.076f,.26f);
                        noise(.104f,.068f,.151f,237,1.14f,.026f,-.58f);
                        break;
                    case Sound::FrameWork:
                    {
                        const float gap=random.between(.246f,.42f);
                        for (int i=0; i<3; ++i)
                        {
                            const float t=gap*i+(.021f*i*i);
                            const float k=i==1 ? .83f : 1.f;
                            wood(t,random.between(160,211),.59f*k);
                            metal(t+.0008f,.74f*k,1211,.08f);
                            note(t+.001f,.001f,.093f,760,.028f*k);
                        }
                        noise(gap+.032f,.019f,.089f,738,1.13f,.043f);
                        break;
                    }
                    case Sound::Kettle:
                        metal(0,.74f,674,0);
                        note(.001f,.001f,.097f,541,.063f);
                        noise(.024f,.11f,.16f,1233,.81f,.044f);
                        noise(.048f,.19f,.17f,313,.97f,.061f);
                        for (int i=0; i<6; ++i)
                            note(.094f+random.between(0,.58f),.003f,.011f,random.between(394,1154),.019f,.05f,1827);
                        metal(.424f,.32f,1672,.13f);
                        metal(.62f,.42f,730,-.21f);
                        break;
                    case Sound::Canvas:
                        noise(.001f,.045f,.071f,721,.96f,.079f);
                        noise(.033f,.074f,.082f,147,1.1f,.092f);
                        note(.095f,.073f,.064f,447,.032f,0,264,.094f,19);
                        wood(.25f,261,.36f);
                        noise(.271f,.012f,.081f,509,.73f,.062f);
                        break;
                    case Sound::Harvest:
                        noise(0,.043f,.081f,1883,.8f,.079f);
                        gravel(.016f,6,.165f,.054f,2941);
                        wood(.081f,363,.35f);
                        noise(.11f,.025f,.032f,246,1.21f,.071f);
                        noise(.184f,.047f,.083f,1254,.89f,.046f,-.3f);
                        break;
                    case Sound::TurnSoil:
                        // Blade into root mat, damp earth rolling off and
                        // dry grit falling back into the new furrow.
                        noise(0,.005f,.049f,128,1.16f,.118f);
                        noise(.006f,.004f,.046f,682,.91f,.074f);
                        note(.009f,.002f,.037f,743,.033f,0,608);
                        gravel(.016f,4,.079f,.056f,2613);
                        noise(.082f,.068f,.086f,327,.84f,.107f,-.13f);
                        noise(.121f,.047f,.057f,1745,1.06f,.048f,.06f);
                        noise(.252f,.012f,.031f,182,.96f,.094f,.23f);
                        gravel(.209f,5,.139f,.062f,1411);
                        break;
                    case Sound::LineCast:
                        // Cane crosses the ear, then the cork breaks the
                        // surface well before the first possible nibble.
                        noise(0,.055f,.032f,412,.86f,.105f,.34f);
                        noise(.014f,.047f,.063f,1633,.98f,.056f,.11f);
                        note(.027f,.024f,.044f,871,.023f,.21f,352);
                        noise(.085f,.017f,.052f,2982,2.28f,.034f,-.13f);
                        break;
                    case Sound::FloatSet:
                        noise(0,.004f,.044f,788,1.28f,.09f);
                        noise(.009f,.018f,.041f,2318,.94f,.041f);
                        bubble(.003f,456,.079f,-.04f);
                        bubble(.047f,974,.038f,.14f);
                        break;
                    case Sound::Nibble:
                        noise(0,.005f,.025f,1325,.88f,.05f);
                        bubble(.005f,969,.058f,.04f);
                        bubble(.073f,1457,.031f,-.12f);
                        break;
                    case Sound::FloatDive:
                        // A hollow gulp below the small bright surface ticks.
                        noise(0,.004f,.061f,386,1.13f,.117f);
                        noise(.004f,.028f,.059f,1167,1.33f,.061f,.08f);
                        bubble(.009f,239,.101f,0);
                        bubble(.042f,361,.066f,-.08f);
                        bubble(.079f,614,.051f,.14f);
                        bubble(.135f,1123,.028f,.02f);
                        break;
                    case Sound::HookPull:
                        // Hook sets against the handle. The wet cord whines
                        // through the eye and draws the reel against its pawl.
                        wood(0,348,.42f);
                        noise(.007f,.033f,.092f,916,2.4f,.073f,-.15f);
                        note(.014f,.021f,.098f,368,.036f,-.11f,691,.018f,27);
                        noise(.071f,.042f,.109f,2356,1.47f,.044f,.17f);
                        for (float t : {.084f,.119f,.16f,.214f,.298f})
                            noise(t,.0007f,.009f,random.between(1130,1850),2.78f,.081f,.18f);
                        break;
                    case Sound::ReelCatch:
                        // Tension falls away at the visible brass band.
                        noise(0,.003f,.035f,779,1.34f,.079f);
                        metal(.003f,.83f,1289,.09f);
                        note(.013f,.005f,.035f,635,.043f,-.09f,356);
                        noise(.048f,.002f,.017f,1670,1.93f,.093f,.12f);
                        break;
                    case Sound::FishLift:
                        noise(0,.023f,.105f,461,.94f,.113f);
                        noise(.015f,.046f,.084f,1926,1.16f,.062f,-.15f);
                        bubble(.045f,325,.065f,.07f);
                        bubble(.119f,707,.045f,-.16f);
                        noise(.226f,.006f,.052f,143,.98f,.134f,.17f);
                        noise(.232f,.003f,.023f,943,1.14f,.076f,.17f);
                        noise(.391f,.004f,.031f,228,1.16f,.082f,.24f);
                        bubble(.452f,1231,.032f,-.2f);
                        bubble(.587f,812,.024f,-.08f);
                        break;
                    case Sound::TieBait:
                        noise(0,.048f,.053f,1239,1.18f,.079f);
                        note(.032f,.027f,.045f,463,.026f,0,582,.046f,21);
                        noise(.121f,.009f,.035f,264,.96f,.095f);
                        wood(.159f,328,.51f);
                        metal(.178f,.33f,1398,.09f);
                        break;
                    case Sound::Snare:
                        // Cord tears free and the frozen bait fractures.
                        // No barricade hit should accompany this strike.
                        noise(0,.003f,.042f,197,1.2f,.154f);
                        noise(.003f,.005f,.033f,1568,1.47f,.126f);
                        note(.019f,.002f,.033f,634,.052f,0,217);
                        gravel(.023f,5,.115f,.113f,2489);
                        noise(.052f,.043f,.115f,3214,1.32f,.049f);
                        note(.043f,.001f,.087f,1937,.031f,.12f,1819);
                        note(.059f,.002f,.067f,3001,.022f,-.15f,2825);
                        break;
                    case Sound::Paper:
                        noise(.001f,.029f,.054f,1532,1.04f,.048f,-.24f);
                        noise(.034f,.043f,.061f,2847,.98f,.037f,.22f);
                        gravel(.021f,7,.134f,.037f,3287);
                        noise(.138f,.012f,.035f,648,1.19f,.079f,.17f);
                        noise(.207f,.051f,.061f,1731,1.15f,.038f,-.29f);
                        break;
                    case Sound::Receiver:
                        metal(.001f,.66f,923,0);
                        noise(.018f,.005f,.096f,1851,.8f,.089f);
                        noise(.107f,.029f,.17f,431,1.23f,.065f);
                        note(.056f,.042f,.092f,1183,.022f,0,304,.03f,27);
                        noise(.293f,.023f,.076f,1308,2.3f,.039f);
                        note(.31f,.013f,.12f,440,.029f);
                        metal(.555f,.36f,884,-.09f);
                        break;
                    case Sound::Mill:
                        // The cider wheel turns backwards. Ratchet, bearing
                        // squeal, two slowing teeth, then an axle frozen solid.
                        wood(.002f,217,.48f);
                        noise(.002f,.017f,.115f,367,1.12f,.084f,-.13f);
                        note(.026f,.058f,.154f,332,.042f,-.09f,201,.09f,18);
                        noise(.074f,.062f,.19f,903,3.9f,.043f,-.08f);
                        wood(.174f,196,.46f);
                        wood(.419f,153,.56f);
                        noise(.458f,.031f,.13f,184,1.32f,.089f,.19f);
                        note(.486f,.081f,.11f,171,.054f,.08f,92,.12f,12);
                        wood(.79f,113,.68f);
                        freeze(.814f);
                        break;
                    case Sound::LakeIce:
                        // Steel edges cut in opposing directions. A fracture
                        // arrives treble first, then travels under the lake.
                        noise(.001f,.033f,.081f,3810,1.27f,.062f,-.28f);
                        note(.027f,.039f,.067f,1283,.019f,-.27f,2050,.031f,35);
                        gravel(.031f,4,.16f,.036f,3250);
                        noise(.212f,.048f,.069f,2091,.95f,.073f,.29f);
                        note(.241f,.051f,.062f,958,.024f,.23f,1708,.054f,31);
                        noise(.42f,.0009f,.019f,1446,.85f,.144f,-.16f);
                        note(.422f,.001f,.072f,1497,.067f,-.13f,186);
                        note(.45f,.004f,.108f,527,.059f,.14f,101);
                        noise(.475f,.027f,.178f,119,1.5f,.123f);
                        noise(.593f,.002f,.053f,515,1.03f,.078f,.23f);
                        freeze(.887f);
                        break;
                    case Sound::Cistern:
                        // A potter's jar has a dull ceramic strike and three
                        // uneven modes. A leak spits and sputters to a stop.
                        noise(.001f,.001f,.013f,982,1.35f,.115f);
                        note(.002f,.001f,.119f,394,.066f);
                        note(.003f,.001f,.18f,728,.052f,-.072f);
                        note(.005f,.001f,.093f,1282,.024f,.042f);
                        noise(.12f,.029f,.178f,623,1.19f,.092f,.2f);
                        noise(.21f,.066f,.142f,2480,.89f,.049f,-.13f);
                        for (int i=0;i<6;++i)
                        {
                            const float at=.251f+.035f*i+.013f*i*i;
                            const float pitch=random.between(531,1654);
                            const float side=random.between(-.27f,.27f);
                            note(at,.002f,.02f,pitch,.031f,side,pitch*1.77f);
                            noise(at,.001f,.008f,pitch*1.6f,1.22f,.046f,side);
                        }
                        freeze(.873f);
                        break;
                    case Sound::AirHose:
                        // Inside the diving helmet, a metallic knock and a
                        // widening leak give way to a low pressure thud.
                        metal(.001f,.49f,614,.11f);
                        note(.004f,.003f,.159f,171,.087f);
                        note(.008f,.002f,.117f,388,.038f,.08f);
                        noise(.09f,.14f,.245f,135,.92f,.086f);
                        noise(.163f,.022f,.164f,4120,1.17f,.068f,-.29f);
                        noise(.18f,.069f,.223f,1034,1.61f,.061f,-.24f);
                        noise(.419f,.051f,.108f,2754,.77f,.043f,-.15f);
                        for (int i=0;i<5;++i)
                        {
                            const float pitch=random.between(221,436);
                            note(.307f+.11f*i,.008f,.027f,pitch,.042f,.19f-.071f*i,pitch*1.61f);
                        }
                        note(.794f,.012f,.12f,123,.082f,0,61);
                        freeze(.857f);
                        break;
                    case Sound::FellTree:
                        wood(0,165,1.22f);
                        gravel(.008f,7,.14f,.102f,2208);
                        noise(.117f,.036f,.105f,484,1.4f,.111f);
                        wood(.26f,127,.65f);
                        noise(.31f,.18f,.21f,2066,1.67f,.061f);
                        noise(.46f,.21f,.142f,652,.8f,.092f);
                        wood(.98f,79,1.21f);
                        note(.98f,.004f,.092f,107,.232f,0,43);
                        noise(.982f,.009f,.102f,291,.78f,.231f);
                        gravel(1.05f,9,.38f,.111f,1572);
                        break;
                    case Sound::IronPick:
                        noise(.0f,.0002f,.012f,2271,1.6f,.299f);
                        metal(.0006f,1.21f,1115,0);
                        note(.002f,.001f,.093f,1274,.103f);
                        note(.003f,.0016f,.069f,2962,.045f);
                        noise(.007f,.001f,.038f,306,.86f,.156f);
                        gravel(.063f,10,.309f,.124f,2421);
                        if(event.secondary>0) metal(.315f,.69f,630,-.13f);
                        break;
                    case Sound::IronLid:
                        metal(0,1.1f,617,0);
                        noise(.022f,.011f,.106f,787,2.1f,.085f);
                        note(.053f,.009f,.107f,309,.056f,0,397,.031f);
                        metal(.394f,.77f,342,.16f);
                        wood(.42f,111,.77f);
                        if(event.secondary>0) metal(.551f,.61f,1553,-.09f);
                        break;
                    case Sound::PouchClasp:
                        noise(.003f,.022f,.062f,919,1.4f,.075f);
                        metal(.064f,.72f,1380,-.16f);
                        noise(.104f,.014f,.073f,476,.96f,.095f);
                        note(.163f,.0011f,.102f,881,.061f);
                        note(.165f,.0011f,.049f,1478,.035f);
                        metal(.241f,.42f,733,.11f);
                        noise(.328f,.073f,.11f,294,3.4f,.039f);
                        break;
                    case Sound::Posthorn:
                    case Sound::NightHorn: horn.start(event); break;
                    case Sound::WhistleReply: answer.start(event); break;
                    case Sound::LoadTimber:
                    case Sound::LoadIron:
                    case Sound::LoadGlass: unload(event.sound); break;
                    case Sound::Mirror:
                    case Sound::Chimes:
                    case Sound::Windmill: switchbox(event.sound); break;
                    case Sound::GateSignal:
                        // Each arrival tugs the line at the gate. The pitch
                        // rises through D, A and B on successive contacts.
                        metal(.001f,.42f,883,0);
                        noise(.003f,.002f,.038f,276,1.4f,.102f);
                        note(.003f,.004f,.064f,122,.139f,0,71);
                        note(.014f,.013f,.142f,220,.132f,-.08f,0,.003f);
                        note(.017f,.009f,.103f,441,.067f,.07f);
                        note(.019f,.006f,.072f,662,.032f);
                        note(.124f,.025f,.129f,219.67f,.031f,.19f);
                        break;
                    case Sound::OtherSide:
                        // The distant keeper turns the call around, resolving
                        // the suspended B back to D after the last defense.
                        noise(.041f,.026f,.059f,1186,1.2f,.033f);
                        note(.116f,.011f,.149f,174,.058f,0,147);
                        pipe(.279f,493.883f,.89f,-.09f);
                        pipe(.753f,440.f,.78f,.05f);
                        pipe(1.421f,293.665f,1.03f,.11f);
                        note(1.504f,.186f,.523f,146.833f,.074f,-.06f);
                        note(1.663f,.216f,.405f,587.33f,.043f,-.17f);
                        note(1.826f,.187f,.432f,440.f,.041f,.16f);
                        break;
                    case Sound::Recollection:
                        // The first three notes of Two Lamps in a resonant
                        // object. Triggered only by an actual local recovery.
                        noise(.001f,.009f,.124f,409,.98f,.048f);
                        note(.003f,.007f,.34f,293.665f,.081f,-.12f);
                        note(.097f,.009f,.28f,440.f,.067f,.13f);
                        note(.27f,.011f,.39f,493.883f,.053f,-.05f);
                        note(.275f,.009f,.29f,989.5f,.017f,.31f);
                        break;
                }
            }

            void mix(float& left,float& right)
            {
                horn.mix(left,right);
                answer.mix(left,right);
                for (int i=0; i<count; )
                {
                    auto& v = layers[i];
                    const float y = v.value(random);
                    left += v.left*y;
                    right += v.right*y;
                    if (v.age>=v.stop) v=layers[--count];
                    else ++i;
                }
            }
        };

        struct Air
        {
            Band breeze{271,.84f}, leaves{2094,.78f}, fire{178,1.1f}, foam{944,1.22f};
            Band spray{2386,.81f}, patter{2650,1.36f}, canopy{482,1.19f};
            int flutter=0, drops=0;
            float rustle=0, drift=0, drop=0, surf=0;
            float mix(Random& dice,const Frame& target,float gust,float direction)
            {
                // Independent bursts in the canopy and individual raindrops
                // break up the steady hiss. The surf has a much slower swell.
                if (--flutter<=0)
                {
                    flutter=int(dice.between(.045f,.42f)*Rate);
                    drift=dice.between(.11f,1.74f);
                }
                rustle+=.00076f*(drift-rustle);
                if (--drops<=0)
                {
                    drops=int(dice.between(.008f,.14f)*Rate/(.38f+target.rain));
                    drop=dice.between(.006f,.025f);
                }
                drop*=.9982f;
                const float wave=.77f+.23f*advance(surf,(.394f+.072f*direction)/Rate);
                const float wind=breeze.filter(dice.bipolar())*target.wind*.013f;
                const float leaf=leaves.filter(dice.bipolar())*rustle*(target.leaves*.008f+target.dust*.009f);
                const float burn=fire.filter(dice.bipolar())*target.fire*(1.f+.64f*direction*target.firePan);
                const float falls=foam.filter(dice.bipolar());
                const float sprayNoise=spray.filter(dice.bipolar());
                const float shore=target.water*wave*(falls*.02f+sprayNoise*.008f);
                const float rain=target.rain*(sprayNoise*.007f+canopy.filter(dice.bipolar())*.012f+
                                              patter.filter(dice.bipolar())*drop);
                return gust*(wind+leaf)+burn*.019f+shore+rain;
            }
        };

        struct Return
        {
            float delay[4096]{};
            int position=0;
            float memory=0;
            float echo(float in,float adjacent,int frames)
            {
                // Split the timber return into a cluster of walls, rails
                // and awnings, without a second obvious copy of each step.
                const int nearTap=position<503 ? position+frames-503 : position-503;
                const int midTap=position<1123 ? position+frames-1123 : position-1123;
                const float sum=.67f*delay[position]+.34f*delay[nearTap]-.26f*delay[midTap];
                memory+=.29f*(sum-memory);
                delay[position]=in+.35f*memory+.18f*adjacent;
                if (++position==frames) position=0;
                return memory;
            }
        };
    }

    struct Engine::Field
    {
        Soundstage::Orchestra band;
        Soundstage::Air leftAir, rightAir;
        Soundstage::Return leftWall,rightWall;
        Soundstage::Band low{87,1.26f}, air{109,.83f};
        Soundstage::Random wind;
        Frame target, current;
        int noiseAge = 0, stale = 0;
        float motion=0, drift=0, turbulence=0;
        float ear[2]{}, dc[2]{};
        void update()
        {
            if (++stale==Rate) target = Frame{};
            if (--noiseAge<=0)
            {
                drift=wind.bipolar();
                noiseAge=int(wind.between(.19f,.83f)*Rate);
            }
            turbulence+=(drift-turbulence)*.000087f;
            motion+=(turbulence-motion)*.000042f;
            auto smooth=[](float& a,float b) { a+=(b-a)*.000229f; };
            smooth(current.wind,target.wind);
            smooth(current.leaves,target.leaves);
            smooth(current.fire,target.fire);
            smooth(current.firePan,target.firePan);
            smooth(current.rain,target.rain);
            smooth(current.dust,target.dust);
            smooth(current.water,target.water);
            smooth(current.dread,target.dread);
            smooth(current.muffled,target.muffled);
        }

        std::int16_t master(float value,int ch)
        {
            ear[ch] += .103f*(value-ear[ch]);
            value += current.muffled*.92f*(ear[ch]-value);
            dc[ch] += .00303f*(value-dc[ch]);
            const float y=value-dc[ch];
            return std::int16_t(31500.f*y/std::sqrt(1.f+2.f*y*y));
        }

        void tick(std::int16_t* pair)
        {
            update();
            const float gust=.78f+.54f*motion+.18f*turbulence;
            const float common=low.filter(wind.bipolar())*current.dread*.023f+
                               air.filter(wind.bipolar())*gust*current.wind*.014f;
            float left=0,right=0;
            band.mix(left,right);
            const float a=leftWall.echo(left,rightWall.memory,2179);
            const float b=rightWall.echo(right,a,3011);
            pair[0]=master(common+left+leftAir.mix(wind,current,gust,-1.f)+.153f*a+.079f*b,0);
            pair[1]=master(common+right+rightAir.mix(wind,current,gust,1.f)+.147f*b+.082f*a,1);
        }
    };

    Engine::Engine() : field(std::make_unique<Field>()) {}
    Engine::~Engine()=default;

    void Engine::feed(const Frame& commands)
    {
        if (commands.relocate) field->band.leaveValley();
        field->stale=0;
        field->target=commands;
        for (int i=0;i<commands.count && i<int(commands.calls.size());++i)
            field->band.trigger(commands.calls[i]);
    }

    void Engine::render(std::int16_t* data,int frames)
    {
        if (!data || frames<=0) return;
        for (int i=0;i<frames;++i) field->tick(data+i*2);
    }
}
