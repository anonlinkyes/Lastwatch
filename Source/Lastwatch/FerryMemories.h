#pragma once

#include "SpellPractice.h"

// The watcher's existing practice marks are the entire record. A different
// keeper's practice, the current gift and the tier in view never gate a page.
namespace Watch::FerryMemories
{
    struct Page
    {
        const char* title;
        const char* first;
        const char* last;
    };

    // Sensory impressions in any order. No journal, well choice or solo
    // prologue is required to recognize the people in these fragments.
    inline constexpr Page Pages[]={
        {"The lucky penny",
         "At Bracken Ferry, Ruth kept a blanket under the ticket counter for her son Will. "
         "When the night noises scared him, she'd slip him a penny. 'Tell me which side is up.'",
         "A beam crashes through the counter. The coins in the till melt into a single lump. "
         "Under a thin shell of gold a small fist opens. 'Heads, Mum.'"},

        {"The empty seat",
         "You hold the ferry list over Hal's lamp. The onion ink turns brown. "
         "WILLIAM, SIX. In the margin Ruth has written, 'Call him Will or he won't look up.'",
         "A boatman lifts the boy aboard. Ruth puts a hand on the gunwale. "
         "Then she sees someone still on the burning landing. 'Save my place,' she says, and lets go."},

        {"A boot in the thaw",
         "On cold mornings Ivo rubs the places his fingers used to be. When Hal builds the bell "
         "switch in Mercy, he makes it the exact shape of Ivo's heel.",
         "The night Bracken Ferry burns, the spring keeps kicking his foot off the switch. "
         "He freezes the two together. In the morning Mira finds him asleep in his chair, one sock steaming by the stove."},

        {"The sound under your glove",
         "Ruth tests the line to Mercy with a tap on the ferry bell. A faint note comes back through the wire. "
         "'Put your ear here,' she says. 'Wait for the answer.'",
         "On the landing, that enormous head dips close. You can hear the note again, inside your wrist. "
         "For a moment it seems to be listening too. Your heart beats once. The claw comes down."},

        {"One more crossing",
         "The bell lies in the wreckage at Bracken Ferry. Ruth winds red thread round the broken wire "
         "and pulls it tight across the cut in her palm. 'One more,' she whispers. 'As far as the gorge.'",
         "For a heartbeat you feel the cut in your own hand. Blue light runs up your wrist. "
         "You hit the stones beside the gorge road. Back on the landing, the thread slips through Ruth's fingers."}
    };
    static_assert(sizeof(Pages)/sizeof(Pages[0])==Resonance::Schools);

    inline bool earned(const SpellPractice::Record& practice,int school)
    {
        return school>=0 && school<Resonance::Schools && practice.marks[school]==SpellPractice::Needed;
    }

    inline int count(const SpellPractice::Record& practice)
    {
        int found=0;
        for(int i=0;i<Resonance::Schools;++i) if(earned(practice,i)) ++found;
        return found;
    }

    inline const Page* read(const SpellPractice::Record& practice,int school)
    {
        return earned(practice,school) ? &Pages[school] : nullptr;
    }

    inline const char* coda(const SpellPractice::Record& practice)
    {
        if(count(practice)!=Resonance::Schools) return nullptr;
        return "Will kept his mother's seat empty all the way to shore. When he sees the mark on your wrist, "
               "he takes your hand. 'She got you across. Do you know how to get her back?'";
    }
}
