#pragma once

#include "WatchGame.h"
#include "FerryLink.h"
#include "LastBoot.h"
#include "JoSong.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>
#include <vector>

// Solo dawn checkpoints have their own durable format. Never persist a
// network frame, raw Match memory, names, Steam IDs or controller input.
namespace Watch::Dawn
{
    using Bytes = std::vector<std::uint8_t>;
    constexpr std::uint32_t Magic=0x4e44574c; // LWDN, little endian
    constexpr int Version=2;
    constexpr std::size_t MaxBytes=512;
    enum class Status { Missing, Ready, Damaged, Unsupported, Unreadable };

    struct Slot
    {
        Status state=Status::Missing;
        std::uint64_t generation=0;
        bool protectedFile() const { return state==Status::Unsupported || state==Status::Unreadable; }
    };

    // Write only the other generation, so an interrupted write can never
    // destroy the most recent readable dawn. Never replace an unknown file.
    struct Selection
    {
        int load=-1, save=-1;
        std::uint64_t next=0;
        bool backup=false;
    };
    inline Selection select(const Slot& a,const Slot& b)
    {
        const Slot list[]={a,b};
        Selection result;
        if(a.state==Status::Ready) result.load=0;
        if(b.state==Status::Ready && (result.load<0 || b.generation>a.generation)) result.load=1;
        if(result.load>=0)
            result.backup=list[1-result.load].state==Status::Damaged || list[1-result.load].protectedFile();
        if(a.protectedFile() || b.protectedFile()) return result;
        const auto last=result.load<0 ? 0 : list[result.load].generation;
        if(last==std::numeric_limits<std::uint64_t>::max()) return result;
        result.save=result.load<0 ? (a.state==Status::Missing ? 0 : 1) : 1-result.load;
        result.next=last+1;
        return result;
    }

    // CRC-32 catches truncation and accidental disk damage. Range and
    // dependency checks still apply to the entire decoded payload.
    inline std::uint32_t checksum(const std::uint8_t* data,std::size_t size)
    {
        std::uint32_t crc=0xffffffffu;
        for(std::size_t i=0;i<size;++i)
        {
            crc^=data[i];
            for(int bit=0;bit<8;++bit) crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
        }
        return ~crc;
    }

    namespace Detail
    {
        struct Archive
        {
            const std::uint8_t* data=nullptr;
            std::size_t length=0, pos=0;
            bool good=true;
            Bytes out;

            std::uint64_t bits(std::uint64_t value,int width)
            {
                if(!good) return 0;
                if(data)
                {
                    if(length-pos<std::size_t(width)) { good=false; return 0; }
                    value=0;
                    for(int i=0;i<width;++i) value|=std::uint64_t(data[pos++])<<(8*i);
                }
                else
                {
                    for(int i=0;i<width;++i) out.push_back(std::uint8_t(value>>(8*i)));
                }
                return value;
            }
            void number(int& value,int high=255,int low=0)
            {
                if(!data && (value<low || value>high)) { good=false; return; }
                const auto limit=std::uint64_t(high-low);
                const auto raw=bits(std::uint64_t(value-low),limit<256 ? 1 : limit<65536 ? 2 : 4);
                if(raw>limit) { good=false; return; }
                value=int(raw)+low;
            }
            void flag(bool& value)
            {
                const auto raw=bits(value,1);
                if(raw>1) good=false;
                value=raw!=0;
            }
            template<typename T>
            void real(T& value,double high)
            {
                using Word=std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>;
                static_assert(sizeof(T)==sizeof(Word),"unsupported real width");
                Word raw{};
                std::memcpy(&raw,&value,sizeof(raw));
                raw=Word(bits(raw,sizeof(raw)));
                std::memcpy(&value,&raw,sizeof(raw));
                if(!std::isfinite(value) || value<0 || value>high) good=false;
            }
        };

        inline bool boundary(const Match& m)
        {
            const auto& p=m.players[0];
            if(!m.seed || !m.homeSeed || !p.active || m.count()!=1 || m.core<=0 || p.hp<=0 ||
               m.pending || m.remaining() || m.nightLeft!=0 || m.recall || m.hornUsed ||
               m.bait || m.crop || m.grubs || p.creel.code || p.outside() ||
               p.depart || p.ready || p.wellVote || m.relayLane!=-1 || (p.quest && p.quest!=4)) return false;
            for(int mark:m.pennies) if(mark) return false;
            if(m.choice && m.relics!=7) return false;
            if(m.wayline)
                return m.choice && m.seed==Wayline::nextSeed(m.homeSeed) && !m.epilogue &&
                    m.phase==Phase::Day && Wayline::lit(m.relays)==m.day-1;
            if(m.homeSeed!=m.seed || m.wagon || m.relays || m.day<2) return false;
            if(m.epilogue) return m.day==3 && m.phase==(m.choice ? Phase::Won : Phase::Day);
            return m.phase==Phase::Day;
        }

        inline bool fields(Archive& file,Match& m,int version)
        {
            auto& p=m.players[0];
            if(file.data) p.active=true;
            const unsigned seed=unsigned(file.bits(m.seed,4));
            if(file.data) m.setValley(seed);
            m.homeSeed=unsigned(file.bits(m.homeSeed,4));
            file.number(m.day,3,1);
            bool won=m.phase==Phase::Won;
            file.flag(won);
            if(file.data) m.phase=won ? Phase::Won : Phase::Day;
            file.flag(m.epilogue); file.flag(m.wayline); file.flag(m.wagon);
            file.number(m.relays,7); file.number(m.relics,7); file.number(m.choice,3);
            file.number(m.mail,MailRun::Delivered);
            file.real(m.core,100); file.real(m.clock,31536000.);
            file.number(m.wood,65535); file.flag(m.ripe);
            for(int& gate:m.gates) file.number(gate,120);
            for(int& stage:m.stores.stage) file.number(stage,2);
            file.number(m.stores.iron,63); file.number(m.stores.order,2); file.number(m.stores.delivered,2);
            file.number(m.fox.owner,0,-1);
            file.number(m.fox.guard,2); file.number(m.fox.scout,2); file.number(m.fox.points,3);
            file.flag(m.fox.bell);
            if(!file.good || !m.stores.valid()) return false;
            const int trained=m.fox.guard+m.fox.scout+m.fox.points;
            if(trained>(m.wayline ? 3 : m.day) ||
               (m.fox.owner==-1 && (trained || m.fox.bell))) return false;

            file.real(p.hp,100);
            file.number(p.rank,255,1); file.number(p.xp,4); file.number(p.power); file.number(p.speed);
            file.number(p.kills,65535); file.number(p.shots,std::numeric_limits<int>::max());
            file.number(p.casts); file.number(p.talked,m.day); file.number(p.quest,4); file.number(p.lessons,63);
            file.number(p.charges,65535); file.number(p.round,3); file.number(p.owned,Arsenal::All);
            file.number(p.weapon,Arsenal::Count-1); file.number(p.other,Arsenal::Count-1);
            file.number(p.caliber,1); file.number(p.optic,1); file.number(p.barrel,2);
            file.number(p.otherParts,11); file.flag(p.alternate);
            if(!file.good || p.speed+p.power>=p.rank || p.weapon==p.other ||
               !Arsenal::has(p.owned,p.weapon) || !Arsenal::has(p.owned,p.other)) return false;
            file.number(p.ammo,p.capacity());
            file.number(p.otherAmmo,Arsenal::get(p.other).magazine);
            for(int id=0;id<Arsenal::Count;++id)
                file.number(p.stored[id],Arsenal::has(p.owned,id) ? Arsenal::get(id).magazine+1 : 0);
            file.number(p.spell,Resonance::SpellCount-1);
            file.number(p.magic.energy,Resonance::EnergyCap);
            file.real(p.magic.recharge,1.);
            for(int& mark:p.practice.marks) file.number(mark,SpellPractice::Needed);
            file.number(p.practice.ready,Resonance::Schools-1,-1);
            file.number(p.creel.rank,2);
            file.number(p.memories,15); file.number(p.letters,15);
            file.number(p.link,FerryLink::MendUsed); file.number(p.boot,LastBoot::Splint);
            file.number(p.slate.upgrades,15); file.number(p.slate.rumors,15);
            file.number(p.slate.sites,(1<<FieldSlate::SiteCount)-1);
            if(!file.data && (!p.slate.valid() || !JoSong::valid(m,p))) return false;
            const auto chart=file.bits(p.slate.visited | (std::uint64_t(p.song)<<60),8);
            p.slate.visited=chart&((std::uint64_t(1)<<60)-1);
            p.song=int(chart>>60);
            if((version==1 && p.song) || !JoSong::valid(m,p)) return false;

            return file.good && boundary(m) && p.slate.valid() && p.creel.valid() &&
                FerryLink::valid(p.link,p.letters,p.memories) && LastBoot::valid(m,p.boot) &&
                p.practice.valid() && p.magic.valid() && Resonance::unlocked(p.spell,p.rank,m.recovered());
        }
    }

    inline Bytes encode(const Match& source,std::uint64_t generation)
    {
        if(!generation) return {};
        Match copy=source;
        Detail::Archive file;
        file.out.reserve(192);
        // The slot pair is one family. Old readers protect a v2 sibling
        // from writes. Keep emitting v1 when the extra bits aren't needed.
        const int version=source.players[0].song ? Version : 1;
        file.bits(Magic,4); file.bits(version,2); file.bits(0,2); file.bits(generation,8);
        if(!Detail::fields(file,copy,version)) return {};
        const auto size=file.out.size()+4;
        if(size>MaxBytes) return {};
        file.out[6]=std::uint8_t(size); file.out[7]=std::uint8_t(size>>8);
        file.bits(checksum(file.out.data(),file.out.size()),4);
        return file.out;
    }

    inline Slot decode(const std::uint8_t* bytes,std::size_t size,Match& destination)
    {
        constexpr Slot bad{Status::Damaged,0}, unknown{Status::Unsupported,0};
        if(!bytes || size<4) return bad;
        Detail::Archive file;
        file.data=bytes; file.length=size;
        if(file.bits(0,4)!=Magic) return unknown;
        if(size<6) return bad;
        const int version=int(file.bits(0,2));
        if(version!=1 && version!=Version) return unknown;
        if(size<20 || size>MaxBytes || file.bits(0,2)!=size) return bad;
        const auto generation=file.bits(0,8);
        if(!generation) return bad;
        file.pos=size-4;
        if(file.bits(0,4)!=checksum(bytes,size-4)) return bad;
        file.pos=16; file.length=size-4;
        // A fresh keeper starts beside the beacon. No stale fire, reload,
        // queued vote, threat, travel input, or one-shot dawn grant survives.
        Match restored;
        if(!Detail::fields(file,restored,version) || file.pos!=file.length) return bad;
        destination=restored;
        return {Status::Ready,generation};
    }
}
