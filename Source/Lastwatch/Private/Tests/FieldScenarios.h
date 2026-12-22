#pragma once
#include "WatchScenarios.h"
#include "../../Road.h"

namespace LastwatchTests
{
inline const char* Carry()
{
    Watch::Match m; m.join(0);
    auto& p=m.players[0];
    if (p.weapon!=0 || p.other!=12 || p.otherAmmo || p.alternate) return "Starter slots incorrect";
    if (!m.configure(0,1,2,1) || !m.fire(0,0,-8) || m.swap(0)) return "Handling lock failed";
    Advance(m,18); m.reload(0); Advance(m,12);
    if (!m.swap(0) || m.fire(0,0,0) || m.swap(0)) return "Overlapping actions during switch";
    Advance(m,6);
    if (p.weapon!=0 || p.reload>0) return "Unholstered too early or reload not cancelled";
    Advance(m,6);
    if (!p.melee() || p.ammo || !p.alternate || p.otherAmmo!=11 || p.otherParts!=11)
        return "Stowed gun condition lost";
    Advance(m,12); m.reload(0);
    if (p.reload>0 || m.equip(0,0,0)) return "Melee tried to reload, or duplicate weapon";
    if (!m.swap(0)) return "Cannot return from melee";
    Advance(m,24);
    if (p.weapon!=0 || p.ammo!=11 || p.alternate || p.parts()!=11 || p.other!=12)
        return "Magazine or attachments changed during round trip";
    p.charges=4;
    if (!m.equip(0,3,0) || p.charges!=2 || !m.equip(0,0,11) || p.ammo!=11 || p.charges!=2)
        return "Replacing a slot refreshed ammunition or paid twice";
    m.ready(0);
    if(m.equip(0,3,0) || m.configure(0,0,0,0)) return "Changed kit during an attack";
    return nullptr;
}

inline const char* ArsenalCombat()
{
    for(int w=0;w<Watch::Arsenal::Count;++w)
    {
        Watch::Match m; m.join(0); m.setValley(43);
        auto& p=m.players[0];
        p.rank=4; p.charges=32; m.relics=7;
        if(w==12) { if(!m.swap(0)) return "Could not draw axe"; Advance(m,25); }
        else if (!m.equip(0,w,0)) return "A valid schematic could not be built";
        auto& e=PlaceEnemy(m,0,0,3.08f,0);
        e.hp=500;
        const auto stats=p.gear();
        // Centre the cone below the rib cord so all seven hits have a 1x multiplier.
        if(!m.fire(0,0,-32) || m.fire(0,0,0)) return "Wrong attack cadence";
        if(p.melee() && (e.hp!=500 || p.ammo)) return "Blade hit before contact";
        if (p.melee()) Advance(m,9);
        if(e.hp>=500 || p.shots!=1 || p.magic.energy!=100-stats.energy ||
           p.ammo!=std::max(0,stats.magazine-1)) return "Wrong trigger debit, pellet count or contact";
        if(stats.pellets>1 && std::abs(500-e.hp-stats.damage)>.05f) return "Buckshot damage budget changed";
        if(stats.element==1 && e.burn<=0) return "Enchantment failed to burn";
        if(stats.element==2 && e.chill<=0) return "Enchantment failed to chill";
        if (!p.melee())
        {
            m.reload(0);
            if (p.reload<=0) return "Missing reload";
            Advance(m,185);
            if(p.ammo!=stats.magazine || p.reload>0) return "Reload used another weapon's magazine";
        }
    }
    Watch::Match m; m.join(0);
    auto& p=m.players[0]; p.x=9.3f;
    m.swap(0); Advance(m,24);
    m.gates[1]=60;
    auto& a=PlaceEnemy(m,0,0,10.8f,0);
    auto& b=PlaceEnemy(m,1,0,8.3f,0);
    const float hp=a.hp;
    m.fire(0,0,0); Advance(m,15);
    if(a.hp!=hp || b.hp!=hp) return "Hit behind the user or through a wall";
    m.gates[1]=0; Advance(m,45); m.fire(0,0,0); Advance(m,15);
    if(a.hp>=hp || b.hp!=hp) return "Blade failed in reach";
    return nullptr;
}

inline const char* SpellCombat()
{
    using namespace Watch;
    for (int id=0;id<Resonance::SpellCount;++id)
    {
        Match m; m.join(0);
        m.setValley(199); auto& p=m.players[0];
        if(!Resonance::unlocked(id,1,0) && m.learn(0,id)) return "Unlocked a mastery before training";
        p.rank=4; m.relics=7;
        auto& a=PlaceEnemy(m,0,0,9.f,0); a.hp=500;
        auto& b=PlaceEnemy(m,1,0,9.f,2.f); b.hp=500;
        if(!m.learn(0,id) || !m.cast(0,0,-4) || m.cast(0,0,-4)) return "Spell selection/cooldown error";
        if(p.casts!=1 || p.lastSpell!=id || p.magic.energy!=100-Resonance::spell(id).cost ||
           m.fire(0,0,0) || p.ammo!=Magazine) return "Casting costs or hand lock incorrect";
        if(id==0 || id==4) { if(p.magic.ward<=0 || a.hp<500) return "Ward failed"; }
        else if(!p.castHit || a.hp>=500 || p.castDistance<=0) return "Spell failed to hit";
        if((id==3 || id==5 || id==6 || id==7) && b.hp>=500) return "Area spell missed adjacent foe";
        Advance(m,365);
        if(p.magic.cooldown>0 || p.magic.ward>0 || p.magic.energy<=100-Resonance::spell(id).cost)
            return "Magic timers or regeneration stalled";
    }
    Match blood;blood.join(0);blood.join(1);
    auto& caster=blood.players[0];auto& friendBody=blood.players[1];
    caster.rank=3;caster.hp=10;friendBody.hp=40;blood.relics=7;
    if(!blood.learn(0,9) || blood.cast(0,0,0) || caster.hp!=10 || caster.magic.energy!=100)
        return "Blood oath can kill its caster or spends energy on a failed cast";
    caster.hp=60;
    if(!blood.cast(0,0,0) || caster.hp!=50 || friendBody.hp!=40)
        return "A missed oath refunded life";
    Advance(blood,225);PlaceEnemy(blood,0,0,6,0).hp=80;
    if(!blood.cast(0,0,-8) || caster.hp!=70 || friendBody.hp!=55)
        return "Blood transfer bypassed its cost or party healing failed";
    Match m; m.join(0);m.join(1);
    auto& p=m.players[0]; auto& ally=m.players[1];
    m.ready(0);m.ready(1);
    ally.x=4;ally.y=0;
    auto& foe=PlaceEnemy(m,0,0,4.5f,0);
    if(!m.cast(0,0,0)) return "Ward could not be cast";
    Advance(m,1);
    if(ally.hp!=95 || p.hp!=100) return "Ward did not protect teammate";
    m.phase=Phase::Day; Advance(m,320);
    foe.hp=600;foe.x=8;foe.y=0;
    if(!m.learn(0,1) || !m.cast(0,0,-6)) return "No first element";
    Advance(m,83);
    if(!m.learn(0,2) || !m.cast(0,0,-6) || p.reaction!=Resonance::Fracture || foe.burn || !foe.chill)
        return "Heat plus ice did not fracture";
    return nullptr;
}

inline const char* FieldPacket()
{
    using namespace Watch;
    Match m,peer;m.setValley(33);m.relics=7;
    for(int i=0;i<PlayerCount;++i)
    {
        m.join(i); auto& p=m.players[i];
        p.rank=4;p.charges=70;
        if(!m.equip(i,i,11)) return "Could not equip roster";
        p.casts=255;p.castHit=true;p.spell=9;p.lastSpell=8;p.lastRound=3;p.reaction=4;p.impact=2;
        p.castDistance=39.42f;p.aimDistance=64.62f;p.aiming=true;p.magic.energy=i;
        p.magic.ward=4.45f;p.magic.cooldown=5.33f;
        p.reload=p.reloadSeconds();
    }
    for(int i=0;i<EnemyCount;++i) PlaceEnemy(m,i,i%3,1.f+i,0);
    auto pkt=encode(m);
    if(pkt.empty() || pkt.size()>1100 || !decode(pkt.data(),int(pkt.size()),peer))
        return "Full new roster exceeds the wire budget";
    for(int i=0;i<PlayerCount;++i)
    {
        const auto& p=peer.players[i];
        if(p.weapon!=i || p.other!=12 || !Arsenal::has(p.owned,i) || !p.aiming || p.parts()!=11 ||
           p.casts!=255 || !p.castHit || p.spell!=9 || p.lastSpell!=8 || p.lastRound!=3 || p.reaction!=4 ||
           p.impact!=2 || std::abs(p.castDistance-39.42f)>.005f || std::abs(p.aimDistance-64.62f)>.005f ||
           p.magic.energy!=i || p.magic.ward<4.4f || p.magic.cooldown<5.3f || p.ammo!=p.capacity())
            return "Equipment or resonance changed on a client";
    }
    m.players[4].other=m.players[4].weapon;
    if(!encode(m).empty()) return "Accepted duplicate loadout";
    return nullptr;
}

inline const char* FirstRoad()
{
    using namespace Watch;
    Match m; m.join(0);m.begin(89,true); auto& p=m.players[0];
    if(!p.onRoad() || p.armed() || p.x!=Road::Start || m.fire(0,0,0) || m.cast(0,0,0) || m.equip(0,0,0))
        return "Story did not begin unarmed";
    m.ready(0);
    if(m.phase!=Phase::Day) return "Night before reaching town";
    bool satchel=false,jump=false,crouch=false;
    for(int f=0;f<2100 && p.onRoad();++f)
    {
        if(!satchel && std::abs(p.x-Road::SatchelX)<1)
        {
            m.use(0); m.use(0); satchel=p.charges==4;
        }
        if(!jump && p.x<116.f){m.act(0,Action::Jump);jump=true;}
        const bool low=p.x<92.f && p.x>88.f;
        crouch|=p.crouch>.91f;
        const float pace=m.pace(0,false,low,false,false);
        const float step=Step*pace;
        const float side=std::clamp(Road::center(p.x-step)-p.y,-step,step);
        m.move(0,-step,side);m.tick(Step);
    }
    if(!satchel || !jump || !crouch || p.quest!=2 || !(p.lessons&2) || !m.cast(0,0,0))
        return "Gorge lesson sequence failed";
    Advance(m,50);
    for(int j=0;j<160;++j) m.move(0,-.09f,0);
    m.use(0);m.use(0);
    if(p.quest!=3 || !p.armed() || p.charges!=8 || !m.fire(0,180,-3)) return "Town weapon pickup failed";
    m.ready(0);
    if(m.phase!=Phase::Night) return "Town could not defend after pickup";
    m.join(1);m.begin(79,true);
    if(m.players[0].onRoad() || !m.players[1].armed() || m.count()!=2)
        return "A new group accidentally entered the solo opening";
    return nullptr;
}
}
