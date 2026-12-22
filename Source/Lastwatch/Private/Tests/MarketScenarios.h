#pragma once
#include "../../MarketLedger.h"
#include "../../WatchCollision.h"
#include "../../WatchPacket.h"

namespace LastwatchTests
{
    inline const char* MarketInteriors()
    {
        using namespace Watch;
        namespace M=Watch::Market;
        for(int i=0;i<M::Count;++i)
        {
            Match game,copy;
            game.setValley(1048);
            game.join(0);
            auto& p=game.players[0];
            const auto& f=M::frame(i);
            const auto entry=f.world(3.14f,M::DoorY);
            const auto seat=f.world(-.64f,0.f);
            p.x=entry.x;
            p.y=entry.y;
            float last=0;
            for(int j=0;j<48;++j)
            {
                const auto aim=f.world(3.14f-3.78f*(j+1)/48.f,M::DoorY);
                game.move(0,aim.x-p.x,aim.y-p.y);
                if(std::abs(p.floorZ-last)>.077f) return "Camera snapped on a stair";
                last=p.floorZ;
            }
            game.move(0,seat.x-p.x,seat.y-p.y);
            if(std::abs(p.x-seat.x)>.003f || std::abs(p.y-seat.y)>.003f ||
                std::abs(p.floorZ-f.scale*M::Floor)>.001f || M::stall(game,p)!=i)
                return M::place(i).Name;
            if(!M::underRoof(p.x,p.y,p.eyeZ()) || M::underRoof(entry.x,entry.y,1.55f))
                return "Indoor precipitation mask did not follow the shell";
            const auto shot=Collision::sweep(game,p.x,p.y,p.eyeZ(),-4*f.c,-4*f.s,0);
            if(!shot.hit() || shot.material!=Collision::Material::Wood || shot.fraction<=.16f ||
               shot.fraction>=.5f || shot.nx*f.c+shot.ny*f.s<.998f)
                return "Rotated room wall has wrong face or material";
            const auto a=f.world(1.f,M::DoorY), b=f.world(2.89f,M::DoorY);
            if(Collision::sweep(game,a.x,a.y,p.eyeZ(),b.x-a.x,b.y-a.y,0,.03f).hit())
                return "An open doorway blocked a shot";
            game.act(0,Action::Jump);
            float peak=0;
            for(int j=0;j<60;++j)
            {
                game.tick(1.f/60.f);
                peak=std::max(peak,p.z);
                if(p.eyeZ()+.16f>M::Ceiling*f.scale) return "Jump passed through ceiling";
            }
            if(peak<.12f || p.z || p.vertical || p.floorZ<=0) return "Indoor landing was not on the floor";
            auto data=encode(game);
            if(data.empty() || !decode(data.data(),int(data.size()),copy) ||
                std::abs(copy.players[0].eyeZ()-p.eyeZ())>.005f) return "Room elevation failed on a peer";
            game.move(0,-6*f.c,-6*f.s);
            if(f.local(p.x,p.y).x<M::RearLimit) return "Tunneled through counter";
            const auto turn=f.world(.4f,M::DoorY);
            game.move(0,turn.x-p.x,turn.y-p.y);
            game.move(0,entry.x-p.x,entry.y-p.y);
            if(p.floorZ>.002f || std::abs(entry.x-p.x)>.01f || std::abs(entry.y-p.y)>.01f) return "Cannot leave room";
        }
        return nullptr;
    }
    inline const char* MarketBook()
    {
        using namespace Watch;
        namespace M=Watch::Market;
        Match town,guest;
        town.setValley(1048);
        town.join(0); town.join(1);
        auto& p=town.players[0];
        p.slate.upgrades=15;
        for(int i=0;i<M::Places;++i)
        {
            const auto& f=M::frame(i);
            const auto site=f.world(i<M::Count?-.64f:2.92f,0.f);
            p.x=site.x; p.y=site.y;
            p.hp=36; p.magic.energy=30; p.ammo=1;
            town.wood=9; town.stores.iron=5; town.core=40; town.gates[1]=45;
            town.move(0,0,0);
            const auto& lot=M::place(i);
            if(M::stall(town,p)!=i || town.hud(0).prompt.find(lot.Name)==std::string::npos) return lot.Name;
            town.use(0);
            if(!(town.marketBook&M::Mark(i)) || !M::receipt(p.notice) || town.hud(0).notice.empty()) return lot.Name;
            const auto data=encode(town);
            if(data.empty() || !decode(data.data(),int(data.size()),guest) ||
                guest.marketBook!=town.marketBook || guest.hud(0).notice!=town.hud(0).notice || encode(guest)!=data) return lot.Name;
            const auto pin=M::servicePoint(i);
            FieldSlate chart;
            chart.upgrades=FieldSlate::Device|FieldSlate::Chart;
            chart.visit(pin.x,pin.y,town.map);
            if(M::counter(pin.x,pin.y)!=i || !chart.visited || !(chart.visited&p.slate.visited))
                return "Service stamp appears outside its surveyed trading cell";
            auto& q=town.players[1];
            q.x=p.x; q.y=p.y;
            const int prior=town.wood+town.stores.iron+q.charges;
            if(i==M::Wireless)
            {
                town.use(1);
                if(q.slate.rumors) return "Radio was logged without a rumor module";
                q.slate.upgrades=FieldSlate::Device|FieldSlate::Log;
            }
            town.use(1);
            if(town.wood+town.stores.iron+q.charges!=prior) return "Signed receipt paid twice";
            if(i==M::Wireless && !(q.slate.rumors&(1<<FieldSlate::CampStory)))
                return "Repeat visit with a fitted log lost the broadcast";
        }
        if(town.marketBook!=0x7fffffffu || town.players[0].slate.visited==0) return "Missing a service or Slate visit";
        const auto archive=M::frame(M::Relics).world(-.64f,0);
        p.x=archive.x; p.y=archive.y;
        town.use(0);
        if(p.notice!=M::Finished) return "Flood mystery does not resolve";
        town.leave(1);
        town.ready(0);
        town.nightLeft=.001f;
        town.tick(.017f);
        if(town.day!=2 || town.marketBook) return "No restock on dawn";
        return nullptr;
    }
    inline const char* MarketPeers()
    {
        using namespace Watch;
        Match m,remote;
        m.setValley(1048);
        for(int i=0;i<PlayerCount;++i) m.join(i);
        m.marketBook=0x7fffffffu;
        for(auto& foe:m.enemies) foe.alive=true;
        auto data=encode(m);
        if(data.size()!=1095 || !decode(data.data(),int(data.size()),remote) || encode(remote)!=data)
            return "Market snapshot exceeded 1100 bytes or failed to round trip";
        data[data.size()-3]|=0x80;
        if(decode(data.data(),int(data.size()),remote)) return "Nonexistent counter was accepted";
        m.setValley(1049);
        m.marketBook=1;
        if(!encode(m).empty()) return "Non-market valley accepted a shop flag";
        m.marketBook=0;
        m.players[0].y=11.2f;
        if(!encode(m).empty()) return "Non-market valley grew without art";
        return nullptr;
    }
}
