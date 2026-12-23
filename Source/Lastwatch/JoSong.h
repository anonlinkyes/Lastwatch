#pragma once

#include "LastBoot.h"
#include "FerryLink.h"
#include "Mercy.h"
#include <cmath>

// A keeper can learn this round entirely by sight. The four marks and
// the answer are legible even with all sound off and no Slate fitted.
namespace Watch::JoSong
{
    enum Stage : int { Stranger, Asked, Learned, Spent };
    enum Notice : int { Question=LastBoot::SplintWord+1, Reply, Chorus, Share, Receive, ReceiveLink, ReceiveCoil };
    inline constexpr bool received(int note) { return note>=Receive && note<=ReceiveCoil; }
    inline constexpr int Chair=1<<Mercy::Chair, Radio=1<<Mercy::Radio;
    inline constexpr float X=3.25f, Y=-11.45f, Reach=2.f, Help=4.f;
    inline constexpr float NoticeSeconds=9.f;
    inline constexpr int Light=12;

    inline bool both(int memories) { return (memories&(Chair|Radio))==(Chair|Radio); }

    inline bool valid(const Match& town,const Player& keeper)
    {
        const int story=keeper.song;
        return story==Stranger || (town.seed && story>=Asked && story<=Spent &&
            (story==Asked || both(keeper.memories)) &&
            (story!=Spent || town.phase==Phase::Night || town.phase==Phase::Lost));
    }

    inline bool validNote(const Player& keeper)
    {
        switch(keeper.notice)
        {
        case Question: return keeper.song==Asked;
        case Reply: case Chorus: return keeper.song>=Learned;
        case Share: return keeper.song==Spent;
        case ReceiveLink: return keeper.link==FerryLink::FrostUsed || keeper.link==FerryLink::MendUsed;
        case Receive: case ReceiveCoil: return true; // Another keeper can receive even after the donor leaves.
        default: return keeper.notice<Question;
        }
    }

    // Call only after giving established interactions first refusal. Reaching
    // the hatch means standing at the inside face of the kitchen fence.
    inline bool hatch(const Match& town,const Player& keeper)
    {
        if(!town.seed || town.wayline || town.recall || town.phase!=Phase::Day ||
           !keeper.active || !keeper.armed() || keeper.hp<=0 || keeper.creel.active()) return false;
        return Wild::Detail::length2(keeper.x-X,keeper.y-Y)<=Reach*Reach;
    }

    inline bool byStory(int index)
    {
        return index==Mercy::Chair || index==Mercy::Radio;
    }

    inline const char* next(int memories)
    {
        if(!(memories&Chair)) return "Find the chair behind the beacon.";
        if(!(memories&Radio)) return "Try the radio between gates B and C.";
        return "Sing the last line to Jo behind Mira.";
    }

    inline std::string prompt(const Player& keeper)
    {
        switch(keeper.song)
        {
        case Stranger: return "E   Ask Jo about the blue bowl";
        case Asked:
            if(both(keeper.memories)) return "E   Sing to Jo    /    'Jo, your bowl's getting cold.'";
            return std::string("E   Ask Jo   /   ")+next(keeper.memories);
        default: return "E   Supper   /   Up to 12 light within 4 m once a night";
        }
    }

    inline int visit(Player& keeper)
    {
        if(keeper.song==Stranger) { keeper.song=Asked; return Question; }
        if(keeper.song==Asked)
        {
            if(!both(keeper.memories)) return Question;
            keeper.song=Learned;
            return Reply;
        }
        return keeper.notice==Chorus && keeper.noticeTime>0 ? Reply : Chorus;
    }

    inline const char* supper(int choice)
    {
        switch(choice)
        {
        case 1: return "Jo ladles out a second pot. 'The camp children know the words now. Every one of them.'";
        case 2: return "Jo stacks the camp bowls upside down. 'I still cook too much. Every single day.'";
        case 3: return "Jo feeds a boy through the hatch. 'If they ask, you worked my shift. Go on. Eat.'";
        default: return "Jo sets out a second spoon. 'When you go back to that radio, tell Mum I can cook now.'";
        }
    }

    // Keep the first four-site reunion and the Red Coat tape on their
    // normal notices. These shorter lines accompany ordinary inspections
    // only while Jo is waiting. Hal and his daughter keep their five cuts.
    inline const char* clue(int site)
    {
        if(site==Mercy::Chair)
            return "ANNIE, 9. Five cuts for Dad's knock. Lower down, four spoon dents and a second child's name. JO.";
        return "The teacher knows Hal's knock. Behind her, a woman sings four notes. 'Jo, your bowl's getting cold.'";
    }

    inline const char* notice(const Player& keeper,int choice)
    {
        switch(keeper.notice)
        {
        case Question:
            if(!(keeper.memories&Chair))
                return "The bowl rings overhead. 'Two short, one long, one short. I wore a groove in my little chair playing that.'";
            if(!(keeper.memories&Radio))
                return "Jo traces the spoon marks. 'That's my supper song. Try the radio between gates B and C.'";
            return "A woman on the radio finishes Jo's song. 'Jo, your bowl's getting cold.' Sing it back.";
        case Reply: return "Jo goes quiet. 'Mum. She made it to Orra. Hal pulled me out of the flood here on Earth.'";
        case Chorus: return supper(choice);
        case Share: return "Jo's second helping carried a nearby keeper's spell. The bowl refills at dawn.";
        case Receive: return "Four taps on enamel. Jo's second helping made up the light for your spell.";
        case ReceiveLink: return keeper.link==FerryLink::MendUsed ?
            "Jo lent the last light. Kit's link split as the ward mended the wounded." :
            "Jo lent the last light. Kit's link split as Ivo rang the frost.";
        case ReceiveCoil: return "Jo carried the last note. Ruth's Answer is fitted to your Rail Lance.";
        default: return "";
        }
    }

    inline const char* margin(const Player& keeper)
    {
        if(keeper.song==Stranger) return "A blue bowl hangs above Jo's kitchen window behind Mira.";
        if(keeper.song==Asked) return next(keeper.memories);
        if(keeper.song==Spent) return "Second helping spent. Jo fills the bowl at the next dawn.";
        return "Once a night, cover up to 12 missing light for you or a keeper within 4 m.";
    }

    inline const char* journal(const Player& keeper)
    {
        if(keeper.song==Stranger) return "";
        if(keeper.song==Asked)
            return both(keeper.memories) ?
                "The four spoon dents match Jo's song. An old woman finishes it on the radio. 'Jo, your bowl's getting cold.'" :
                "A spoon left four dents on the chair rung, below Hal's five cuts. Two short, a long one, a short one.";
        return "Jo fit in Annie's chair when Hal pulled her from the water. Twenty years later, a voice from Orra sings, 'Jo, your bowl's getting cold.' Jo slips me a note for the radio. 'Mum, I can cook now.'";
    }

    inline void dawn(Player& keeper)
    {
        if(keeper.song==Spent) keeper.song=Learned;
        if(keeper.notice>=Question && keeper.notice<=ReceiveCoil)
        {
            keeper.notice=0;
            keeper.noticeTime=0;
        }
    }

    // Apply at most one helping, only on a genuine shortfall. The caller
    // still performs the normal cast transaction, including blood price.
    inline int donor(const Match& town,int slot,int missing)
    {
        if(!town.seed || town.phase!=Phase::Night || missing<1 || missing>Light ||
           slot<0 || slot>=PlayerCount) return -1;
        const Player& p=town.players[slot];
        if(!p.active || p.hp<=0 || p.down>0) return -1;
        if(p.song==Learned) return slot;
        int found=-1;
        float best=Help*Help;
        for(int i=0;i<PlayerCount;++i)
        {
            const Player& ally=town.players[i];
            if(i==slot || !ally.active || ally.hp<=0 || ally.down>0 || ally.song!=Learned) continue;
            const float d=Wild::Detail::length2(ally.x-p.x,ally.y-p.y);
            if(d>best || (d==best && found>=0) || Arsenal::blocked(ally.x,ally.y,p.x,p.y,town.gates)) continue;
            found=i;
            best=d;
        }
        return found;
    }
}
