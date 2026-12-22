#pragma once

#include "../../WatchPacket.h"
#include "../../ReliefCart.h"

namespace LastwatchTests
{
namespace Relief
{
    inline Watch::Match Victory(unsigned seed,int players,int choice)
    {
        Watch::Match m;
        m.setValley(seed);
        for(int i=0;i<players;++i) m.join(i);
        m.day=3; m.relics=7; m.choice=choice;
        m.phase=Watch::Phase::Won; m.epilogue=true;
        return m;
    }

    inline bool Copy(const Watch::Match& m)
    {
        const auto bytes=Watch::encode(m);
        Watch::Match n;
        return !bytes.empty() && Watch::decode(bytes.data(),int(bytes.size()),n) &&
            Watch::encode(n)==bytes && n.homeSeed==m.homeSeed && n.wayline==m.wayline &&
            n.relays==m.relays && n.relayLane==m.relayLane && n.wagon==m.wagon &&
            n.departures()==m.departures() && m.worldDay()==n.worldDay();
    }

    inline void Stand(Watch::Match& m,int i,Watch::Wild::Point where)
    {
        auto& p=m.players[i];
        p.x=where.x; p.y=where.y+(where.y>0 ? -1.56f : 1.56f);
        Watch::Wild::pushOut(m.map,p.x,p.y);
    }
}

inline const char* ReliefVote()
{
    using namespace Watch;
    Match m=Relief::Victory(1048,2,1);
    auto& p=m.players[0];
    p.charges=20; p.xp=4; p.kills=18; p.rank=5; p.power=2; p.speed=2;
    p.slate.upgrades=15; p.slate.visited=87; p.slate.sites=7; p.slate.rumors=15;
    p.letters=15; p.memories=15; p.link=FerryLink::Lent;
    p.reload=1.2f; p.ammo=2; p.setParts(7); p.spell=3; p.hp=9;
    p.practice.confirm(2); p.practice.confirm(2); p.practice.confirm(2);
    m.fox.owner=0; m.fox.guard=2; m.fox.scout=1; m.fox.bell=true;
    m.mail=MailRun::Delivered;
    m.ready(1);
    m.restart(0);
    if (m.departures()!=1 || !p.ready || !Relief::Copy(m) || m.wayline) return "A split vote must wait";
    m.ready(1);
    if (m.departures()!=0 || !p.ready || m.phase!=Phase::Won) return "Departure withdrawal changed restart total";
    m.ready(1); m.ready(0);
    if (m.worldDay()!=4 || !m.wayline || m.seed!=Wayline::nextSeed(1048) ||
        m.homeSeed!=1048 || m.count()!=2 || !m.mustLight() || m.relayLane!=-1 ||
        m.core!=100 || m.wood!=2 || m.departures() || p.ready || m.epilogue || !Relief::Copy(m))
        return "Changed vote did not carry both players";
    if (p.charges!=16 || p.rank!=5 || p.xp!=4 || p.kills!=18 || p.power!=2 || p.speed!=2 ||
        p.spell!=3 || p.practice.ready!=2 || p.parts()!=7 || p.ammo!=p.capacity() || p.hp!=100 ||
        p.reload>0 || p.slate.upgrades!=15 || p.slate.sites || p.slate.visited || p.slate.rumors ||
        p.memories!=15 || p.link!=FerryLink::Lent || p.letters!=15 || m.fox.owner!=0 ||
        m.fox.guard!=2 || m.fox.scout!=1 || !m.fox.bell || m.mail!=MailRun::Delivered)
        return "Permanent kit and memories carry while wounds, fog and cooldowns reset";
    m.join(2);
    if (m.players[2].owned!=Arsenal::Starter || m.players[2].rank!=1 || !Relief::Copy(m))
        return "Fresh watcher on fourth day";
    m=Relief::Victory(144,2,2); m.ready(1); m.leave(0);
    if (!m.wayline || m.count()!=1 || m.homeSeed!=144) return "Recount on disconnect";
    m.phase=Phase::Lost; m.restart(1);
    if (m.wayline || m.seed!=144 || m.choice || m.day!=1) return "Restart returns to home seed";
    return nullptr;
}

inline const char* ReliefSupply()
{
    using namespace Watch;
    for (int choice=1;choice<=3;++choice)
    {
        Match m=Relief::Victory(62,2,choice);
        m.ready(0); m.ready(1);
        m.unpack(0);
        if(m.wagon) return "Remote user emptied the cart";
        for(int i:{0,1}) Relief::Stand(m,i,Wild::Well);
        if(!m.atWell(0) || m.hud(0).prompt.find("Unpack")==std::string::npos) return "Missing supplies prompt";
        m.use(0); m.use(1); m.use(0);
        if(!m.wagon || m.stores.iron!=(choice==1 ? 2:0) || m.wood!=(choice==3 ? 6:2) ||
           m.players[0].charges!=(choice==2 ? 8:0) || m.players[1].charges!=m.players[0].charges ||
           m.hud(0).notice!=Wayline::departure(choice) || !Relief::Copy(m)) return "One shipment per watch";
        Brush cart,goods;
        ReliefCart::wagon(cart); ReliefCart::load(goods,choice);
        if(cart.pieces.size()<80 || goods.pieces.empty()) return "Missing delivery artwork";
        for(const auto& part:cart.pieces)
            if(!(part.sx>0 && part.sy>0 && part.sz>0 && part.x*part.x+part.y*part.y<1.21f))
                return "Cart exceeds central footprint";
    }
    return nullptr;
}

inline const char* ReliefRoutes()
{
    using namespace Watch;
    int climates=0;
    for (unsigned seed=1;seed<=4096;++seed)
    {
        Match m=Relief::Victory(seed,1,1+seed%3u);
        m.ready(0);
        climates|=1<<((seed&3u)*4+(m.seed&3u));
        if(!m.wayline || !m.mustLight() || m.players[0].ready) return "Expected dark relays";
        for(int d=1;d<=3;++d)
        {
            m.ready(0);
            if(m.phase!=Phase::Day || !m.mustLight() || m.players[0].ready || m.relayLane!=-1)
                return "Night can only start after a new call";
            const int site=(seed+d)%3;
            Relief::Stand(m,0,m.map.relics[site]);
            if(m.hud(0).prompt.find("Connect ")==std::string::npos) return "Outpost relay approach conflicts";
            m.use(0);
            if(!Wayline::ready(m.relays,d) || m.relayLane!=site || m.hud(0).notice!=Wayline::broadcast(m.seed,d))
                return "Unexpected signal text or lane";
            Relief::Stand(m,0,m.map.relics[(site+1)%3]);
            m.use(0);
            if(m.relayLane!=site || Wayline::lit(m.relays)!=d) return "Two relays connected before dawn";
            m.players[0].x=2; m.players[0].y=0;
            m.ready(0);
            if(m.phase!=Phase::Night || m.nightLeft!=Wayline::duration(d) || m.worldDay()!=d+3)
                return "Unexpected duration or world day";
            if(seed<40 && !Relief::Copy(m)) return "Outpost packet at night";
            m.spawnTimer=0; m.tick(.016f);
            const auto& foe=m.enemies[0];
            if(!foe.alive || foe.lane!=site || foe.mind.memory<=0 || foe.mind.lead.y!=(site-1)*6.f)
                return "Signal failed to attract first invader";
            m.nightLeft=.001f; m.tick(.016f);
        }
        if(m.phase!=Phase::Won || m.canDepart() || m.worldDay()!=6 || m.relays!=7 ||
            m.hud(0).notice!=Wayline::reply(m.seed) || !Relief::Copy(m)) return "Unreachable sixth dawn";
        m.ready(0);
        if(m.phase!=Phase::Won || m.departures()) return "Only one relief mission";
        m.restart(0);
        if(m.seed!=seed || m.wayline || m.mail || m.relics || m.phase!=Phase::Day || m.homeSeed!=seed)
            return "Replaying changed Mercy";
    }
    return climates!=0x7bde ? "Not all twelve changes of climate were visited" : nullptr;
}

inline const char* ReliefWire()
{
    using namespace Watch;
    Match m=Relief::Victory(1048,PlayerCount,3);
    for(int i=0;i<=PlayerCount/2;++i) m.ready(i);
    if(!m.wayline || !m.mustLight()) return "No crew";
    for(auto& e:m.enemies) e.alive=true;
    if(encode(m).size()!=1096 || !Relief::Copy(m)) return "Outpost peak must fit in 1100 bytes";
    m.homeSeed++;
    if(!encode(m).empty()) return "Mismatched new seed";
    m.homeSeed=1048;
    m.players[0].ready=true;
    if(!encode(m).empty()) return "Premature dusk vote";
    m.players[0].ready=false;
    m.relays=1; m.relayLane=1;
    if(!encode(m).empty()) return "Invalid gate and relay pair";
    m.relayLane=0; m.players[0].depart=true;
    if(!encode(m).empty()) return "Departure after leaving";
    m.players[0].depart=false; m.phase=Phase::Night;
    if(!Relief::Copy(m)) return "Unusable live lane";
    return nullptr;
}
}
