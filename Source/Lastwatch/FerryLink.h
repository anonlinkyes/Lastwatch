#pragma once

#include "LetterCache.h"
#include <algorithm>

// Personal, optional follow-up to the four ferry letters. The caller owns
// the site and phase checks. All state lives in three bits of the watcher.
namespace Watch::FerryLink
{
    enum Stage : int { Unfound, Asked, Heard, Lent, Kept, FrostUsed, MendUsed };
    constexpr float Radius=5.f, ColdSeconds=3.5f, Restore=28.f;
    constexpr int RadioBit=1<<Mercy::Radio;

    inline constexpr bool valid(int stage,int letters,int memories)
    {
        return stage>=Unfound && stage<=MendUsed && letters>=0 && letters<=Letters::All &&
            memories>=0 && memories<=Mercy::All && (stage==Unfound || letters==Letters::All) &&
            (stage<Heard || (memories&RadioBit)!=0);
    }

    inline bool ask(int& stage,int letters)
    {
        if (stage!=Unfound || letters!=Letters::All) return false;
        stage=Asked;
        return true;
    }

    inline bool listen(int& stage,int memories)
    {
        if (stage!=Asked || memories<0 || memories>Mercy::All || !(memories&RadioBit)) return false;
        stage=Heard;
        return true;
    }

    inline bool choose(int& stage,bool lend)
    {
        if (stage!=Heard) return false;
        stage=lend ? Lent : Kept;
        return true;
    }

    // The ordinary attack resolves first. A dead target still gives the
    // centre of the ring. Do not extinguish a burn or spend the link on
    // enemies already chilled by the spell, another player or Pip.
    template<class Group>
    inline bool frost(int& stage,Group& enemies,float x,float y)
    {
        if (stage!=Lent) return false;
        bool helped=false;
        for (auto& foe:enemies)
        {
            if (!foe.alive || foe.hp<=0 || foe.burn>0 || foe.chill>0) continue;
            const float dx=foe.x-x, dy=foe.y-y;
            if (dx*dx+dy*dy<=Radius*Radius)
            {
                foe.chill=ColdSeconds;
                helped=true;
            }
        }
        if (helped) stage=FrostUsed;
        return helped;
    }

    // Use the current ward radius, including changes caused by the well.
    // A cast on a healthy group leaves the link intact for a later night.
    template<class Group>
    inline bool mend(int& stage,Group& players,float x,float y,float radius)
    {
        if (stage!=Kept || !(radius>0)) return false;
        bool helped=false;
        for (auto& watcher:players)
        {
            if (!watcher.active || watcher.down>0 || !(watcher.hp>0 && watcher.hp<100)) continue;
            const float dx=watcher.x-x, dy=watcher.y-y;
            if (dx*dx+dy*dy<=radius*radius)
            {
                watcher.hp=std::min(100.f,watcher.hp+Restore);
                helped=true;
            }
        }
        if (helped) stage=MendUsed;
        return helped;
    }

    // At Mira the first use of the day still gives her ordinary advice. At
    // the radio let the player hear Annie's broadcast before offering Kit's tape.
    inline const char* prompt(int stage,int letters,bool radio)
    {
        if (letters!=Letters::All) return nullptr;
        if (radio) return stage==Asked ? "E   Play the ferry tape" : nullptr;
        if (stage==Unfound) return "E   Ask Mira about the red coat";
        if (stage==Heard) return "E   Decide where Kit's link goes";
        return nullptr;
    }

    // Each notice must make sense on its own for players with no Slate.
    // The journal also keeps the hand-written reply and the later coda.
    inline Mercy::Entry entry(int stage,int choice)
    {
        switch (stage)
        {
        case Asked:
            return {"The red coat","A word in Mira's ledger",
                "Mira points to a name. 'Kit. Ada's boy in the red coat. Ran when Ivo rang the bell. "
                "I wrote that in the book myself. Hal saved the night tape on the radio. Will you listen?'",
                "Mira says Kit ran at the bell. Play the ferry tape at Hal's radio near the gates."};
        case Heard:
            return {"The red coat","The sound up the cut",
                "'Mum, keep the little ones quiet. They follow sound.' A chain rattles away up the dry cut. "
                "Ada wrote on the tape box, 'Kit came home at noon. Took his boots off outside so he wouldn't wake them.'",
                "Kit dragged a chain to draw them away from the children. He made it home. Tell Mira."};
        case Lent:
            return {"The red coat","Under Ivo's heel",
                "Mira strikes out 'ran' and writes 'drew them off'. Ivo fits Kit's link to his bell switch. "
                "'Send me a spark when they're close together. I'll give you the cold I used to save my sister.'",
                "Ivo takes the link. A night spell hit can chill foes within 5 m once."};
        case Kept:
            return {"The red coat","An extra stitch",
                "Mira strikes out 'ran' and writes 'drew them off'. She threads the link onto your wrist. "
                "'I tied this knot on Ivo the day he lost his fingers. When the light comes, hold your hand open.'",
                "Wear Kit's link. One night ward restores up to 28 HP to each wounded watcher inside."};
        case FrostUsed:
        case MendUsed:
        {
            const bool cold=stage==FrostUsed;
            const char* after=choice==1 ?
                "A woman from camp takes Ivo's shift at the new pump. He and Mira sit down to supper together. "
                "'Careful,' she says. 'It's still hot.' He can't remember the last time it was." :
                choice==2 ?
                "Ada left a line in chalk before the camp moved on. 'Kit says if you hear a chain up on the ridge, "
                "keep your heads down. He's still looking out for you.'" :
                choice==3 ?
                "The boy at the well has brought his mother's work gloves. The healer is gone. "
                "Mira hides the gloves under her ledger and slips him her own water ration." :
                cold ?
                "A single heel mark sits in the frost on Ivo's treadle. Mira has copied Kit's corrected entry twice. "
                "'One for Ada,' she says. 'One to go where everybody can see it.'" :
                "The brass has split at the seam. Mira mends the thread instead. 'Keep that bit. "
                "When you see Ada, show her where it broke. She'll want to know who it held together.'";
            return {"The red coat",cold ? "One last ring" : "The broken link",after,
                cold ? "Ivo rang the frost through Kit's link. The link has split." :
                       "Kit's link mended the wounded inside your ward. The brass has split."};
        }
        default: return {};
        }
    }

    inline const char* next(int stage)
    {
        switch (stage)
        {
        case Asked:     return "Use Hal's radio again to play Kit's tape.";
        case Heard:     return "Speak to Mira again in daylight to decide.";
        case Lent:      return "One night spell hit can chill foes within 5 m.";
        case Kept:      return "One night ward can heal up to 28 HP per watcher.";
        case FrostUsed: return "Ivo rang the frost. The link broke.";
        case MendUsed:  return "The link broke mending the wounded.";
        default:        return "Ivo rang the bell. Ask Mira about the red coat.";
        }
    }

    // Keep each earlier account when the next one arrives. The treadle led
    // to Mira, the rescue story to Kit, the thread to a choice, and the
    // night report records the effect after its use.
    inline constexpr int margin(int letter,int stage)
    {
        if (stage<Asked || stage>MendUsed) return Unfound;
        if (letter==1) return Asked;
        if (letter==2 && stage>=Heard) return Heard;
        if (letter==0 && stage>=Lent) return stage==Lent || stage==FrostUsed ? Lent : Kept;
        if (letter==3 && stage>=FrostUsed) return stage;
        return Unfound;
    }
}
