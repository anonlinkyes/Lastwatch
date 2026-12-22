#pragma once

#include "WatchGame.h"
#include "FerryLink.h"
#include "LastBoot.h"
#include "JoSong.h"
#include "MarketLedger.h"
#include "WillPenny.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

namespace Watch
{
namespace Packet
{
    static_assert(PlayerCount == 10 && EnemyCount == 32, "Update the packet roster masks");
    static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559, "IEEE 754 binary32 required");
    constexpr int MaxBytes = 1100;

    // One little-endian schema for both directions. Only the server writes
    // snapshots. Decoded data is for client presentation, not simulation saves.
    struct Stream
    {
        const unsigned char* input = nullptr;
        int remaining = 0;
        std::vector<unsigned char> output;
        bool good = true;

        std::uint32_t bits(std::uint32_t value, int bytes = 1)
        {
            if (!good) return 0;
            if (input)
            {
                if (remaining < bytes) { good = false; return 0; }
                value = 0;
                for (int i = 0; i < bytes; ++i) value |= std::uint32_t(*input++) << (8 * i);
                remaining -= bytes;
            }
            else
            {
                for (int i = 0; i < bytes; ++i)
                    output.push_back(static_cast<unsigned char>(value >> (8 * i)));
            }
            return value;
        }

        void number(int& value, int maximum = 255, int minimum = 0)
        {
            const int bytes = maximum <= 255 ? 1 : (maximum <= 65535 ? 2 : 4);
            if (!input && (value < minimum || value > maximum)) { good = false; return; }
            const auto raw = bits(static_cast<std::uint32_t>(value), bytes);
            if (raw < std::uint32_t(minimum) || raw > std::uint32_t(maximum)) good = false;
            else value = static_cast<int>(raw);
        }

        void real(float& value, float low, float high)
        {
            std::uint32_t raw;
            std::memcpy(&raw, &value, sizeof(raw));
            raw = bits(raw, 4);
            std::memcpy(&value, &raw, sizeof(value));
            if (!std::isfinite(value) || value < low || value > high) good = false;
        }

        void fixed(float& value, float scale, float low, float high)
        {
            if (!std::isfinite(value) || value < low || value > high) { good = false; return; }
            const int encoded = 32768 + static_cast<int>(std::round(value * scale));
            value = (int(bits(static_cast<unsigned>(encoded), 2)) - 32768) / scale;
            if (value < low || value > high) good = false;
        }

        // Preserve strictly positive status indicators even in the final frame.
        void timer(float& value, float limit)
        {
            if (!std::isfinite(value) || value < 0 || value > limit) { good = false; return; }
            const auto q = static_cast<unsigned>(std::round(255.f * value / limit));
            const auto code=bits(q == 0 && value > 0 ? 1u : q);
            // Optimized Windows builds may multiply by a rounded reciprocal.
            // Decode the endpoint exactly so the same frame can be sent again.
            value = code==255u ? limit : code*limit/255.f;
        }

        void transfer(Match& m)
        {
            // The market extension occupies the four spare bytes on the
            // fullest outpost watch. Leave empty-ledger snapshots unchanged.
            const auto tag=bits(m.marketBook ? 0x0864:0x0863,2);
            if(tag!=0x0863 && tag!=0x0864) { good=false; return; }
            int phase = static_cast<int>(m.phase);
            number(phase, static_cast<int>(Phase::Lost));
            m.phase = static_cast<Phase>(phase);
            number(m.day, 3, 1);
            number(m.wood, 65535);
            number(m.pending);
            number(m.spawned,65535);
            const auto seed = bits(m.seed,4);
            if (input) m.setValley(seed);
            if (seed)
            {
                fixed(m.nightLeft,256,0,60);
                int village=input ? 0 : Penny::pack(m);
                number(village,Penny::MaxPacked);
                if(!good) return;
                if(input) Penny::unpack(m,village);
                if (!input && (m.mail<0 || m.mail>MailRun::Delivered)) { good=false; return; }
                int journey = int(m.epilogue) | (m.mail<<1) | (m.recall?16:0) | (m.hornUsed?32:0);
                journey|=m.wayline ? 64 : 0;
                number(journey,127);
                m.epilogue = (journey&1)!=0;
                m.mail = (journey>>1)&7;
                m.recall = (journey&16)!=0;
                m.hornUsed = (journey&32)!=0;
                m.wayline = (journey&64)!=0;
                if (m.wayline)
                {
                    // Keep the original seed for journal and replay. The day’s
                    // live gate also identifies which broadcast just sounded.
                    m.homeSeed=bits(m.homeSeed,4);
                    if (!input && (m.relays<0 || m.relays>7 || m.relayLane< -1 || m.relayLane>2))
                    { good=false; return; }
                    int route=m.relays | ((m.relayLane+1)<<3) | (m.wagon ? 32:0);
                    number(route,63);
                    m.relays=route & 7;
                    m.relayLane=((route>>3)&3)-1;
                    m.wagon=(route&32)!=0;
                    const bool litToday=Wayline::ready(m.relays,m.day);
                    if (!m.homeSeed || Wayline::nextSeed(m.homeSeed)!=seed || !m.choice || m.relics!=7 ||
                        m.recall || (m.relayLane>=0)!=litToday ||
                        (litToday && !(m.relays&(1<<m.relayLane))) ||
                        (!litToday && (m.phase!=Phase::Day || Wayline::lit(m.relays)!=m.day-1)) ||
                        (m.phase==Phase::Won && m.day!=3) || m.epilogue!=(m.phase==Phase::Won))
                    { good=false; return; }
                }
                if (m.mail>MailRun::Delivered ||
                    (m.recall && (m.mail<MailRun::First || m.phase!=Phase::Day || m.epilogue)) ||
                    (m.hornUsed && (m.mail!=MailRun::Delivered || m.phase==Phase::Day)))
                { good=false; return; }
                if ((m.choice && m.relics != 7) || (m.epilogue && m.day != 3) ||
                    (m.phase == Phase::Won && !m.choice)) { good = false; return; }
            }
            for (int& hp : m.gates) number(hp, 120);
            if(!Penny::valid(m)) { good=false; return; }
            real(m.core, 0, 100);
            real(m.clock, 0, std::numeric_limits<float>::max());
            // A full enemy pool can leave the next spawn overdue.
            real(m.spawnTimer, -3600, 60);
            timer(m.twilight, 1);

            std::uint32_t roster = 0, living = 0;
            for (int i = 0; i < PlayerCount; ++i) if (m.players[i].active) roster |= 1u << i;
            for (int i = 0; i < EnemyCount; ++i) if (m.enemies[i].alive) living |= 1u << i;
            if(!input && (m.bait<0 || m.bait>7)) { good=false; return; }
            // Reuse the remaining roster bit. Values 0..3 describe a bare,
            // tilled, rush or mint bed. Sowing preserves the grubs.
            if(!input && (m.crop<KitchenGarden::Empty || m.crop>KitchenGarden::Mint || (m.crop && !m.grubs)))
            { good=false; return; }
            const auto soil=m.grubs ? unsigned(1+m.crop) : 0u;
            const auto mask = bits(roster | (m.ripe ? 0x8000u : 0u) | (unsigned(m.bait)<<10) | (soil<<13),2);
            m.ripe=(mask&0x8000u)!=0;
            const int bed=int((mask>>13)&3u);
            m.grubs=bed!=0;
            m.crop=m.grubs ? bed-1:KitchenGarden::Empty;
            m.bait=(mask>>10)&7;
            if((!seed && (m.grubs || m.bait)) || (m.grubs && (m.ripe || m.epilogue))) { good=false; return; }
            for(int Lane=0;Lane<3;++Lane)
                if((m.bait&(1<<Lane)) && m.gates[Lane]!=120) {good=false;return;}
            living = bits(living, 4);
            // Only display state travels to clients. The server alone tracks
            // night-long challenges and awards the bell at dawn.
            int owner = m.fox.owner + 1;
            number(owner, PlayerCount);
            m.fox.owner = owner - 1;
            number(m.fox.guard, 2);
            number(m.fox.scout, 2);
            number(m.fox.points, 3);
            // Event counters let delayed guests hear a ward that has already
            // expired. Use spare high bits and preserve existing packet sizes.
            if(!input && (m.coreParries<0 || m.coreParries>3)) { good=false; return; }
            const auto bell=bits((m.fox.bell ? 1u:0u) | (unsigned(m.coreParries)<<6));
            if(bell&62u) {good=false;return;}
            m.fox.bell=(bell&1u)!=0;
            m.coreParries=int(bell>>6);
            if (!good || (owner && !(mask & (1u << (owner - 1)))) ||
                m.fox.guard + m.fox.scout + m.fox.points > (m.wayline ? 3:m.day))
            {
                good = false;
                return;
            }
            for (int i = 0; i < PlayerCount && good; ++i)
            {
                if (!(mask & (1u << i))) continue;
                Player& p = m.players[i];
                p.active = true;
                const auto flags = bits((p.ready ? 1u : 0u) | (p.crit ? 2u : 0u) | (p.sprinting ? 4u : 0u) |
                    (p.aiming ? 8u : 0u) | (p.alternate ? 16u : 0u) | (p.castHit ? 32u : 0u) |
                    (unsigned(p.lastRound)<<6));
                p.ready = (flags & 1u) != 0;
                p.crit = (flags & 2u) != 0;
                p.sprinting = (flags & 4u) != 0;
                p.aiming = (flags&8u)!=0;
                p.alternate = (flags&16u)!=0;
                p.castHit = (flags&32u)!=0;
                timer(p.z,1.f);
                timer(p.crouch,1.f);
                timer(p.landing,1.f);
                if (p.caliber < 0 || p.caliber > 1 || p.optic < 0 || p.optic > 1 ||
                    p.barrel < 0 || p.barrel > 2) { good = false; return; }
                if (!input && (!Arsenal::valid(p.weapon) || !Arsenal::valid(p.other) ||
                    p.otherParts<0 || p.otherParts>11 || !Resonance::validSpell(p.spell) ||
                    !Resonance::validSpell(p.lastSpell) || p.lastRound<0 || p.lastRound>3 ||
                    p.reaction<0 || p.reaction>4 || p.impact<0 || p.impact>2 || !p.magic.valid() || !p.practice.valid()))
                { good=false; return; }
                const unsigned loadout = bits(unsigned(p.parts() | (p.otherParts<<4)));
                if ((loadout&15u)>=12 || (loadout>>4)>=12) { good = false; return; }
                p.setParts(loadout&15u);
                p.otherParts=loadout>>4;
                const unsigned pair=bits(unsigned(p.weapon | (p.other<<4)));
                p.weapon=pair&15u;
                p.other=pair>>4;
                number(p.owned,Arsenal::All);
                if (!Arsenal::validOwned(p.owned) || p.weapon==p.other ||
                    !Arsenal::has(p.owned,p.weapon) || !Arsenal::has(p.owned,p.other))
                { good=false; return; }
                number(p.otherAmmo,Arsenal::get(p.other).magazine);
                timer(p.switching,Match::ChangeSeconds);
                timer(p.castLock,.63f);
                number(p.magic.energy,100);
                timer(p.magic.cooldown,Resonance::MaxCooldown);
                timer(p.magic.ward,Resonance::MaxWard);
                const auto magic=bits(unsigned(p.spell | (p.lastSpell<<4)));
                p.spell=int(magic&15u);
                p.lastSpell=int(magic>>4);
                p.lastRound=int(flags>>6);
                if (!Resonance::validSpell(p.spell) || !Resonance::validSpell(p.lastSpell)) {good=false; return;}
                number(p.casts);
                // The remaining three bits hold a single earned effect.
                // Zero represents the empty state. Marks share round and XP
                // bytes below, keeping the maximum ten-player frame unchanged.
                const auto effects=bits(unsigned(p.impact | (p.reaction<<2) | ((p.practice.ready+1)<<5)));
                p.impact=int(effects&3u);
                p.reaction=int((effects>>2)&7u);
                p.practice.ready=int(effects>>5)-1;
                if (p.impact>2 || p.reaction>4) { good=false; return; }
                // Distances normally use the upper half of a biased signed
                // fixed-point number. A landed melee blow has a short reach.
                // Use the spare low half for five bits of enemy ID and ten
                // bits of distance. A remote swing can now land off the crosshair.
                if(!input && (p.bladeTarget< -1 || p.bladeTarget>=EnemyCount ||
                    !std::isfinite(p.aimDistance) || p.aimDistance<0 || p.aimDistance>96 ||
                    (p.bladeTarget>=0 && (!p.melee() || p.impact!=2 || p.aimDistance>p.gear().range+.01f))))
                {good=false;return;}
                const unsigned reach=input ? 0u : unsigned(std::round(p.aimDistance*128.f));
                const auto contact=bits(input ? 0u : p.bladeTarget>=0 ?
                    (unsigned(p.bladeTarget)<<10)|reach : 32768u+reach,2);
                if(contact<32768u)
                {
                    p.bladeTarget=int(contact>>10);
                    p.aimDistance=float(contact&1023u)/128.f;
                    if(!p.melee() || p.impact!=2 || p.aimDistance>p.gear().range+.01f)
                    {good=false;return;}
                }
                else
                {
                    p.bladeTarget=-1;
                    p.aimDistance=float(contact-32768u)/128.f;
                    if(p.aimDistance>96) {good=false;return;}
                }
                // 48 m at 1/128 m precision fits in 13 bits. The high bit
                // stays set on an ordinary hit as in the old biased encoding.
                if(!input && (p.combo<0 || p.combo>Resonance::Conduction ||
                    !std::isfinite(p.castDistance) || p.castDistance<0 || p.castDistance>48))
                {good=false;return;}
                const auto castContact=bits(input ? 0u : unsigned(std::round(p.castDistance*128.f)) |
                    ((unsigned(p.combo)^4u)<<13),2);
                p.combo=int((castContact>>13)^4u);
                p.castDistance=float(castContact&8191u)/128.f;
                if(p.combo>Resonance::Conduction || p.castDistance>48) {good=false;return;}
                if (seed)
                {
                    auto& slate = p.slate;
                    if (!slate.valid()) { good = false; return; }
                    // Each journal holds four observations. Keep the two personal
                    // masks in one byte, even when all ten watchers are present.
                    if(!input && (p.memories<0 || p.memories>15 || p.letters<0 || p.letters>15))
                    { good=false; return; }
                    const auto journal=bits(unsigned(p.memories|(p.letters<<4)));
                    p.memories=int(journal&15u);
                    p.letters=int(journal>>4);
                    // Well vote, ferry choice, two low bits of the boot
                    // trail and the departure vote each travel separately.
                    if (!input && (p.wellVote<0 || p.wellVote>3 ||
                        !FerryLink::valid(p.link,p.letters,p.memories) || !LastBoot::valid(m,p.boot)))
                    { good=false; return; }
                    const auto reply=bits(unsigned(p.wellVote | (p.link<<2) | ((p.boot&3)<<5) | (p.depart?128:0)));
                    p.wellVote=int(reply&3u);
                    p.link=int((reply>>2)&7u);
                    p.depart=(reply&128u)!=0;
                    if ((p.depart && (!m.canDepart() || p.ready)) ||
                        (m.wayline && (p.wellVote!=0 || (m.mustLight() && p.ready))))
                    { good=false; return; }
                    if(!FerryLink::valid(p.link,p.letters,p.memories)) { good=false; return; }
                    // Two high bits hold the angler rank, another two the
                    // high part of the cast phase. The lower 11 site bits
                    // stay intact. The top bit completes the boot journal.
                    if(!p.creel.valid() || slate.sites<0 || slate.sites>2047) {good=false;return;}
                    const auto found=bits(unsigned(slate.sites | (p.creel.rank<<11) |
                        ((p.creel.code>>6)<<13) | ((p.boot&4)<<13)),2);
                    p.boot=int((reply>>5)&3u) | int((found>>13)&4u);
                    if(!LastBoot::valid(m,p.boot)) {good=false;return;}
                    slate.sites=found&2047u;
                    p.creel.rank=int((found>>11)&3u);
                    if(input) p.creel.code=int((found>>13)&3u)<<6;
                    const auto parts = bits(unsigned(slate.upgrades | (slate.rumors<<4)));
                    slate.upgrades = parts&15;
                    slate.rumors = parts>>4;
                    const std::uint64_t low = bits(std::uint32_t(slate.visited),4);
                    // The chart has 60 cells. Check visited BEFORE combining
                    // the song, and leave the two highest bits invalid.
                    if(!input && !JoSong::valid(m,p)) {good=false;return;}
                    const auto packed=bits(std::uint32_t(slate.visited >> 32)|(unsigned(p.song)<<28),4);
                    p.song=int(packed>>28);
                    const std::uint64_t high=packed&0x0fffffffu;
                    slate.visited = low | (high<<32);
                    if (!slate.valid() || !JoSong::valid(m,p)) { good = false; return; }
                }
                // Bias the signed fixed point origin to include the full 145 m gorge.
                // Keep the original 1/256 m resolution and two bytes per player.
                if (seed)
                {
                    float longitudinal=p.x-64.f;
                    fixed(longitudinal,256,Wild::westLimit(seed)-64.f,Road::End-64.f);
                    p.x=longitudinal+64.f;
                    if (p.outside() && (m.wayline || m.mail<MailRun::First ||
                        (m.phase!=Phase::Day && !(m.phase==Phase::Won && m.epilogue))))
                    { good=false; return; }
                }
                else fixed(p.x, 256, -6, 31);
                fixed(p.y,256,-Wild::sideLimit(seed),Wild::sideLimit(seed));
                if(input && m.map.market()) p.floorZ=Market::support(p.x,p.y).ground;
                fixed(p.yaw, 64, -180, 180);
                fixed(p.pitch, 64, -85, 85);
                fixed(p.hp, 256, 0, 100);
                timer(p.cooldown, Arsenal::MaxDelay);
                timer(p.reload, Arsenal::MaxReload);
                timer(p.hurt, .5f);
                timer(p.hit, .2f);
                timer(p.down, 5);
                timer(p.noticeTime, 10);
                if(!input && (p.ammo<0 || p.ammo>p.capacity() || p.ammo>=64 ||
                    p.parries<0 || p.parries>3)) {good=false;return;}
                const auto magazine=bits(unsigned(p.ammo)|(unsigned(p.parries)<<6));
                p.ammo=int(magazine&63u);
                p.parries=int(magazine>>6);
                if(p.ammo>p.capacity()) {good=false;return;}
                if(!input && (p.round<0 || p.round>3 || p.xp<0 || p.xp>4)) { good=false; return; }
                const unsigned marks=unsigned(p.practice.packed());
                const unsigned ammo=bits(unsigned(p.round) | ((marks&63u)<<2));
                p.round=int(ammo&3u);
                number(p.charges, 65535);
                number(p.kills, 65535);
                number(p.rank, 255, 1);
                const unsigned experience=bits(unsigned(p.xp) | ((marks>>6)<<3));
                p.xp=int(experience&7u);
                if(p.xp>4 || !p.practice.unpack(int((ammo>>2) | ((experience>>3)<<6))))
                {good=false; return;}
                number(p.power);
                number(p.speed);
                if(seed)
                {
                    if(!input && (p.talked<0 || p.talked>3)) {good=false;return;}
                    const auto work=bits(unsigned(p.talked|((p.creel.code&63)<<2)));
                    p.talked=int(work&3u);
                    p.creel.code=(p.creel.code&192)|int(work>>2);
                    if(!p.creel.valid() || (p.creel.active() && (m.phase!=Phase::Day || m.epilogue ||
                        p.hp<=0 || !Creel::inReach(p.x,p.y,Creel::Slack+.012f))))
                    {good=false;return;}
                }
                else
                {
                    if (p.creel.code || p.creel.rank) {good=false;return;}
                    number(p.talked,3);
                }
                number(p.notice,m.map.market() ? int(Market::Finished):seed ? int(JoSong::ReceiveCoil):80);
                if((!seed && (p.boot || p.song)) ||
                    (JoSong::received(p.notice) && m.phase!=Phase::Night && m.phase!=Phase::Lost) ||
                    (!Market::receipt(p.notice) &&
                        (p.notice<JoSong::Question ? !LastBoot::validNote(p.boot,p.notice) : !JoSong::validNote(p))))
                {good=false;return;}
                // A recipient need not know the two schools. A sender may
                // already have swapped, and notices can outlive a disconnect.
                if((p.notice==Answer::Mounted || p.notice==Answer::Sent || p.notice==JoSong::ReceiveCoil) && !Answer::earned(m,i))
                { good=false;return; }
                // Daylight results occupy two bytes per practicing keeper.
                // They cannot coexist with the enemy pool, so the maximum
                // frame remains the ten-player night on the second watch.
                if(Oilskin::tagged(p.notice)) number(p.coat,Oilskin::MaxTenths,1);
                else if(p.coat) { good=false;return; }
                number(p.shots, std::numeric_limits<int>::max());
                if(p.coat)
                {
                    const auto zone=Oilskin::zone(p.notice);
                    if(living || !m.yard(i) || p.noticeTime>Oilskin::Duration || p.hit || p.crit)
                    { good=false;return; }
                    if(zone==Oilskin::Zone::Spell)
                    {
                        const auto& spell=Resonance::spell(p.lastSpell);
                        if(!spell.element || p.castHit || p.coat>std::ceil(10.f*spell.damage*Resonance::strength(255,3,3)))
                        { good=false;return; }
                    }
                    else
                    {
                        const int grouped=Oilskin::pellets(p.notice);
                        const auto gear=p.gear();
                        const bool blade=zone==Oilskin::Zone::Blade;
                        if(p.impact!=1 || !p.shots || blade!=p.melee() || (grouped>0)!=(gear.pellets>1) ||
                           grouped>gear.pellets || p.coat>std::ceil((blade ? 10.f : 20.f)*gear.damage*std::max(1,grouped)/gear.pellets))
                        { good=false;return; }
                    }
                }
                if (p.power + p.speed >= p.rank) good = false;
            }
            for (int i = 0; i < EnemyCount && good; ++i)
            {
                if (!(living & (1u << i))) continue;
                Enemy& e = m.enemies[i];
                e.alive = true;
                // Source, approach and species have 99 legal combinations.
                // The remaining high bit distinguishes contact from a broken
                // windup while the attack timer is still counting down.
                static_assert((PlayerCount+1)*3*3<=128);
                if(!input && (e.kind<0 || e.kind>2 || e.lane<0 || e.lane>2 || e.source< -1 || e.source>=PlayerCount))
                { good=false; return; }
                const auto flags=bits(unsigned(e.kind+3*e.lane+9*(e.source+1)) | (e.engaged?128u:0u));
                const int identity=int(flags&127u);
                if(identity>=9*(PlayerCount+1)) {good=false; return;}
                e.kind=identity%3;
                e.lane=(identity/3)%3;
                e.source=identity/9-1;
                e.engaged=(flags&128u)!=0;
                if (!std::isfinite(e.yaw) || e.yaw < -180 || e.yaw > 180) { good = false; return; }
                const auto facing = bits(unsigned(std::round((e.yaw + 180.f)*127.f/360.f)) | (e.crippled ? 128u : 0u));
                e.crippled = (facing & 128u) != 0;
                e.yaw = float(facing & 127u)*360.f/127.f-180.f;
                fixed(e.x, 256, seed ? Wild::westLimit(seed) : 0.f, 40);
                const float margin=seed ? Wild::sideLimit(seed):6.f;
                fixed(e.y,256,-margin,margin);
                fixed(e.hp, 8, 0, 2048);
                timer(e.chill, 3.5f);
                timer(e.burn, 3);
                timer(e.flash, .15f);
                timer(e.attack, 1.05f);
            }
            if(tag==0x0864)
            {
                m.marketBook=bits(m.marketBook,4);
                if(!Wild::westStreet(seed) || !m.marketBook || (m.marketBook>>Market::Places)) {good=false;return;}
            }
            if(seed)
            {
                if(!m.stores.valid()) {good=false;return;}
                const auto sites=bits(unsigned(m.stores.pack()),2);
                if(!m.stores.read(int(sites))) {good=false;return;}
            }
        }
    };
}

inline std::vector<unsigned char> encode(const Match& state)
{
    Packet::Stream stream;
    stream.output.reserve(Packet::MaxBytes);
    Match copy = state;
    stream.transfer(copy);
    if (!stream.good || stream.output.size() > Packet::MaxBytes) return {};
    return std::move(stream.output);
}

inline bool decode(const unsigned char* data, int size, Match& out)
{
    if (!data || size <= 0 || size > Packet::MaxBytes) return false;
    Packet::Stream stream;
    stream.input = data;
    stream.remaining = size;
    Match candidate;
    stream.transfer(candidate);
    if (!stream.good || stream.remaining != 0) return false;
    out = candidate;
    return true;
}
}
