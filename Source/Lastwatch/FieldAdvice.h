#pragma once

#include "WatchGame.h"
#include "JoSong.h"
#include <cmath>
#include <string>

// Read-only cues for the field, journal and menus. A guest can see the
// vote turn into a night watch without dismissing a page or sending input.
namespace Watch::FieldAdvice
{
    inline bool compact(bool minimal,bool focusing,int quest,bool fishing,bool recall)
    {
        return (minimal || focusing) && quest!=1 && quest!=2 && !fishing && !recall;
    }

    // A first visit can already be mid-fight. Keep the timer local and
    // only start it once, so that later nightfalls never repeat the lesson.
    inline bool firstFight(const Match& town,int slot,bool online,bool busy,float& started)
    {
        if(!online || !town.seed || slot<0 || slot>=PlayerCount) return false;
        const auto& p=town.players[slot];
        if(!p.active) return false;
        if(started==-1.f) started=town.phase==Phase::Night ? town.clock : -2.f;
        if(started<0 || town.phase!=Phase::Night || town.clock<started || town.clock-started>=7.f ||
           p.quest || p.rank!=1 || p.xp || p.talked || p.shots || p.casts || p.kills || p.letters ||
           p.memories || p.hp<=0 || p.down>0 || p.melee())
        {
            started=-2.f;
            return false;
        }
        return !busy && p.noticeTime<=0 && p.hurt<=0;
    }

    struct Status
    {
        std::string text;
        bool alert=false;
    };

    inline Status menu(const Match& town,int slot,bool solo,bool hidden)
    {
        if(hidden || slot<0 || slot>=PlayerCount || !town.players[slot].active ||
           (town.phase!=Phase::Day && town.phase!=Phase::Night)) return {};
        const auto& keeper=town.players[slot];
        const auto day=std::to_string(town.worldDay());
        const bool night=town.phase==Phase::Night;
        std::string line=solo ? "Solo  /  Time paused" : "Co-op  /  Live";
        if(town.epilogue) return {line+"  /  Mercy at dawn"};
        if(town.recall) return {line+"  /  Called home for dusk",!solo};
        if(!night)
        {
            line+="  /  Day "+day;
            if(town.mustLight()) line+="  /  Light a relay before dusk";
            else if(!solo)
            {
                int votes=0;
                for(const auto& p:town.players) votes+=p.active && p.ready;
                line+="  /  Dusk votes   "+std::to_string(votes)+" of "+std::to_string(town.count()/2+1)+" needed";
            }
            return {line};
        }
        const auto seconds=[](float n){return std::to_string(int(std::ceil(n)));};
        line+="  /  Night "+day+"  /  ";
        line+=town.seed ? seconds(town.nightLeft)+" s to dawn" : std::to_string(town.remaining())+" foes left";
        line+="  /  Beacon "+seconds(town.core)+"%  /  ";
        line+=keeper.down>0 ? "Down   "+seconds(keeper.down)+" s" : seconds(keeper.hp)+" HP";
        return {line,!solo};
    }

    inline bool betweenActions(const Player& p)
    {
        return p.switching>0 || p.castLock>0 || p.cooldown>0 || p.reload>0;
    }

    enum class Work { Other, Harvest, Barricade, Dusk };
    struct Plan
    {
        Work work=Work::Other;
        int lane=-1, open=0;
    };

    // Called after urgent repairs, tutorial actions, Mira and the well.
    // A marker follows unguarded lanes, never another paid reinforcement.
    inline Plan defenses(const Match& town,const Player& keeper)
    {
        if(!town.seed || town.wayline || town.phase!=Phase::Day || town.epilogue || town.recall ||
           !keeper.active || !keeper.armed() || keeper.ready || keeper.outside()) return {};
        if(town.ripe) return {Work::Harvest};
        int open=0, lane=-1;
        float best=0;
        for(int i=0;i<3;++i)
        {
            if(town.gates[i]>0) continue;
            ++open;
            const float distance=std::abs(keeper.y-6.f*(i-1));
            if(lane<0 || distance<best) { lane=i; best=distance; }
        }
        if(open && town.wood>=2) return {Work::Barricade,lane,open};
        if(std::abs(keeper.x-10.f)<=3.f && std::abs(keeper.y)<=8.5f) return {Work::Dusk,-1,open};
        return {};
    }

    inline bool leadMail(const Match& town,const Player& keeper,bool atPost)
    {
        if(!town.seed || town.wayline || town.phase!=Phase::Day || town.recall ||
           town.mail<MailRun::Offered || !keeper.armed()) return false;
        return atPost || keeper.outside() ||
            (town.mail>=MailRun::First && town.mail<=MailRun::Return && keeper.x>15.f && !keeper.ready);
    }

    inline bool canTeachPenny(const Player& keeper)
    {
        for(int mark:keeper.practice.marks) if(mark>=SpellPractice::Needed) return true;
        return false;
    }

    // The current gate comes from the game's interaction query. An iron
    // plate takes precedence on a standing gate even with no timber left.
    inline bool shortForReinforcement(const Match& town,int lane)
    {
        return lane>=0 && lane<3 && town.gates[lane]>0 && town.gates[lane]<120 &&
            town.stores.iron==0 && town.wood<2;
    }

    // One clue at a time, including for keepers who start at the radio.
    // No map pins, unrecovered names, or reliance on the host's progress.
    inline std::string railway(int memories)
    {
        const char* clues[]={"Chair behind the beacon","Log between gates A and B",
                             "Suitcase beyond gate A","Radio between gates B and C"};
        static_assert(sizeof(clues)/sizeof(*clues)==Mercy::SiteCount);
        if(memories<0 || memories>Mercy::All) return {};
        int count=0;
        const char* next=nullptr;
        for(int i=0;i<Mercy::SiteCount;++i)
        {
            if(memories&(1<<i)) ++count;
            else if(!next) next=clues[i];
        }
        return "Railway   "+std::to_string(count)+"/4   /   "+(next ? next : "Look above gate C");
    }

    inline int revisit(const Match& town,const Player& keeper)
    {
        if(!town.seed || town.wayline || town.recall || !keeper.active || !keeper.armed() ||
           keeper.down>0 || keeper.creel.active()) return -1;
        const int index=Mercy::nearby(keeper.x,keeper.y);
        return index>=0 && (keeper.memories&(1<<index)) ? index : -1;
    }

    // Keep the short verb under the reticle. Jo's directions have a
    // separate line, and an available tape keeps its original action.
    inline const char* replay(const Player& keeper,int site)
    {
        if(site==Mercy::Radio && FerryLink::prompt(keeper.link,keeper.letters,true)) return nullptr;
        switch(site)
        {
        case Mercy::Chair: return "Inspect the chair";
        case Mercy::Dispatch: return "Reread the dispatch log";
        case Mercy::Case: return "Inspect the suitcase";
        case Mercy::Radio: return "Listen to the radio";
        default: return nullptr;
        }
    }
}
