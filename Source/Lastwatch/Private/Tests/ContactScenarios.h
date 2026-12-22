#pragma once

#include "WatchScenarios.h"

namespace LastwatchTests
{
inline const char* ElementalContacts()
{
    using namespace Watch;
    // Apply both elements through the public paths. Neither a delayed aim
    // frame nor the HUD's longer-lived reaction may repeat a visual hit.
    for(int mode=0;mode<2;++mode)
    for(int kind=1;kind<=4;++kind)
    {
        Match m;
        m.join(0);
        auto& p=m.players[0];
        p.charges=10;
        p.rank=4;
        auto& e=PlaceEnemy(m,0,0,8.f,0);
        e.hp=600;
        const int prep=(kind==1 || kind==4)?2:1;
        const int finisher=kind==1?1:kind==2?2:3;
        if(mode==0)
        {
            m.select(0,prep);
            if(!m.fire(0,0,-6) || p.combo || p.impact!=2) return "Priming shot missed";
            Advance(m,30);
            if(!m.learn(0,finisher) || !m.cast(0,0,-6) || !p.castHit) return "Follow-up spell missed";
        }
        else
        {
            if(!m.learn(0,prep) || !m.cast(0,0,-6) || p.combo || !p.castHit) return "Priming cast missed";
            Advance(m,48);
            m.select(0,finisher);
            if(!m.fire(0,0,-6) || p.impact!=2) return "Follow-up shot missed";
        }
        if(p.combo!=kind || p.reaction!=kind) return "Contact disagreed with the named reaction";
        if(m.fire(0,0,0) || p.combo!=kind) return "Rejected follow-up erased a pending contact";
        const auto bytes=encode(m);
        Match client;
        if(bytes.empty() || !decode(bytes.data(),int(bytes.size()),client) ||
            client.players[0].combo!=kind || client.players[0].reaction!=kind)
            return "A co-op guest lost an elemental contact";
        Advance(m,43);
        m.select(0,0);
        if(!m.fire(0,90,0) || p.combo || p.impact==2 || p.reaction!=kind)
            return "Missing after a combination replayed its contact or erased the prior notice";
    }
    for(int primed=0;primed<2;++primed)
    {
        Match m; m.join(0); m.setValley(109);
        auto& p=m.players[0];
        p.rank=4; p.charges=20;
        if(!m.equip(0,13,0)) return "No saber";
        Advance(m,42);
        for(int i=0;i<2;++i)
        {
            auto& e=PlaceEnemy(m,i,0,p.x+1.2f+.43f*i,p.y+.25f*i);
            e.hp=300;
            if(primed==i) e.chill=2;
        }
        if(!m.fire(0,0,0) || !p.windup || p.combo) return "Premature melee contact";
        Advance(m,11);
        if(p.bladeTarget || p.reaction!=Resonance::Steam ||
           p.combo!=(primed?Resonance::None:Resonance::Steam))
            return "A secondary reaction was painted over the leading edge";
    }
    return nullptr;
}

inline const char* WardContact()
{
    using namespace Watch;
    Match m; m.join(0); m.join(1);
    m.ready(0); m.ready(1);
    auto& p=m.players[0]; auto& ally=m.players[1];
    p.x=2.55f; p.y=0;
    ally.x=4; ally.y=0;
    auto& e=PlaceEnemy(m,0,0,4.5f,0);
    if(!m.cast(0,0,0)) return "Could not cast ward";
    for(int n=1;n<=5;++n)
    {
        e.attack=0;
        Advance(m,1);
        if(ally.parries!=n%4 || m.coreParries || p.parries || ally.hp!=100-5*n)
            return "Ward event followed the caster or the counter failed to wrap";
    }
    e.x=.3f; e.attack=0;
    Advance(m,1);
    if(m.coreParries!=1 || ally.parries!=1 || m.core!=95) return "Beacon protection failed";
    p.magic.ward=0; e.attack=0;
    Advance(m,1);
    if(m.coreParries!=1 || m.core!=85) return "An unprotected hit sounded a ward";
    return nullptr;
}

inline const char* ContactPacket()
{
    using namespace Watch;
    Match m;
    for(int i=0;i<PlayerCount;++i) m.join(i);
    for(auto& e:m.enemies) e.alive=true;
    m.setValley(31);
    m.fox.owner=2; m.fox.bell=true;
    for(int round=0;round<20;++round)
    {
        m.coreParries=round%4;
        for(int i=0;i<PlayerCount;++i)
        {
            auto& p=m.players[i];
            p.combo=(round+i)%5; p.parries=(round+2*i)%4;
            p.castDistance=round==0?48.f:float((round*997+i*43)%6145)/128.f;
            p.ammo=round%(p.capacity()+1);
        }
        const auto packet=encode(m);
        Match guest;
        if(packet.size()!=1091 || !decode(packet.data(),int(packet.size()),guest) ||
           guest.coreParries!=m.coreParries || !guest.fox.bell || encode(guest)!=packet)
            return "New contact cues changed packet size or desynchronized the roster";
        for(int i=0;i<PlayerCount;++i)
        {
            const auto& a=m.players[i]; const auto& b=guest.players[i];
            if(a.combo!=b.combo || a.castDistance!=b.castDistance || a.parries!=b.parries || a.ammo!=b.ammo)
                return "An impact changed a cast distance or magazine";
        }
    }
    auto& p=m.players[2]; p.combo=5;
    if(!encode(m).empty()) return "Invalid combo reached the network";
    p.combo=0; p.parries=-1;
    if(!encode(m).empty()) return "Invalid ward count reached the network";
    p.parries=0; m.coreParries=4;
    if(!encode(m).empty()) return "Invalid beacon count reached the network";
    return nullptr;
}
}
