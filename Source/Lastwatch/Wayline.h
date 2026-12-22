#pragma once

#include "LandscapeRegions.h"

// The Next Light. Day is the local watch day (1..3) throughout. An
// expedition keeps a three-bit record of connected lines. Each bit also
// names the gate that will carry that relay's first broadcast.
namespace Watch::Wayline
{
    inline constexpr int Count=3, All=(1<<Count)-1;

    // Preserve the nine-digit seed entry range and deliberately choose
    // one of the other three climates. Zero remains reserved for waves.
    inline constexpr unsigned nextSeed(unsigned seed)
    {
        if(!seed) return 0;
        const unsigned roll=seed*1664525u+1013904223u;
        const unsigned mixed=(roll^(roll>>16u))*22695477u+1u;
        const unsigned climate=(seed+1u+(mixed>>16u)%3u)&3u;
        return Regions::select(mixed%1000000000u,Regions::Biome(climate));
    }

    inline constexpr const char* outpost(unsigned seed)
    {
        switch(Regions::biome(seed))
        {
        case Regions::Autumn: return "Alder Mill";
        case Regions::Boreal: return "Pinecross";
        case Regions::Desert: return "Glass Wash";
        case Regions::Island: return "Gull Rock";
        default: return "";
        }
    }

    inline constexpr const char* relay(int index)
    {
        return index==0 ? "Mirror":index==1 ? "Chimes":index==2 ? "Windmill":"";
    }

    inline constexpr int lit(int mask)
    {
        return mask>=0 && mask<=All ? (mask&1)+((mask>>1)&1)+((mask>>2)&1):0;
    }

    inline constexpr int required(int day)
    {
        return day>=1 && day<=Count ? day:0;
    }

    inline constexpr bool canLight(int mask,int day,int index)
    {
        return mask>=0 && mask<=All && index>=0 && index<Count && !(mask&(1<<index)) &&
               lit(mask)+1==required(day);
    }

    inline constexpr bool ready(int mask,int day)
    {
        return required(day)>0 && lit(mask)==required(day);
    }

    // A relief crew travels immediately after the first three nights.
    // Keep the timer in the existing snapshot's sixty-second range and
    // the opening just above night three, even with ten players present.
    inline constexpr int worldDay(int day) { return 3+required(day); }
    inline constexpr float duration(int day) { return day<=1 ? 52.f:day==2 ? 55.f:58.f; }
    inline constexpr float spacing(int day) { return day<=1 ? 2.76f:day==2 ? 2.63f:2.50f; }
    inline constexpr float health(int day,int players)
    {
        // Complete multiplier on the species' base health, not an extra
        // factor on top of player-count scaling.
        const int allies=players<=1 ? 0:players>=10 ? 9:players-1;
        return (day<=1 ? 1.22f:day==2 ? 1.28f:1.34f)+.10f*allies;
    }
    inline constexpr int kind(int day,int spawned)
    {
        // One quiet opening before the first warden. Increasing the
        // variety here does not enlarge the encounter pool.
        const int gap=day<=1 ? 13:day==2 ? 12:11;
        if(spawned>=5 && (spawned-5)%gap==0) return 2;
        return spawned>0 && (spawned%3==1 || (day>=3 && spawned%9==6)) ? 1:0;
    }

    inline constexpr const char* departure(int wellChoice)
    {
        switch(wellChoice)
        {
        case 1: return "The woman from the second pump brings a bucket and a rifle. 'My turn to stand the watch.'";
        case 2: return "Mercy's barrels travel full. The traders left a chalk arrow at the fork. They went the other way.";
        case 3: return "The boy who worked for water waves from the gate. The healer's seat in the wagon is empty.";
        default: return "";
        }
    }

    // Advice given in person and repeated verbatim by a fitted rumor log.
    // Keep the camp's memory useful before any of the relays are lit.
    inline constexpr const char* rumor(unsigned seed,int index)
    {
        switch(index)
        {
        case 0: return "Mira says, 'Read the brass letter before you connect. The first three will hear it at that gate.'";
        case 1: return "Mira says, 'Keep an eye on the quiet gates too. A shot from there can turn the whole pack.'";
        case 2: return "Mira says, 'Leave yourself a clear shot at the warden. Aim for the root of a horn. I'll keep count.'";
        case 3:
            switch(Regions::biome(seed))
            {
            case Regions::Autumn: return "Ada says, 'Edie's gran used to put warm bread under our blankets in winter. I remember that smell.'";
            case Regions::Boreal: return "Ada says, 'The snow plays tricks with sound. Watch the loose powder when the next knock comes.'";
            case Regions::Desert: return "Ada says, 'Sami cleaned the well every day for years. If he broke it, the man had a reason.'";
            case Regions::Island: return "Ada says, 'Nora can find the way across those flats in the dark. Her husband always follows her tracks.'";
            default: return "";
            }
        default: return "";
        }
    }

    inline constexpr const char* arrival(unsigned seed)
    {
        switch(Regions::biome(seed))
        {
        case Regions::Autumn: return "Alder Mill. A girl is sewing empty flour sacks shut. 'If you're here for the missing bread, I took it.'";
        case Regions::Boreal: return "Pinecross. The snow has swallowed a row of houses. Oren comes back alone with two right mittens.";
        case Regions::Desert: return "Glass Wash. The guards have chained Sami to the wheel of the only well. Someone broke it last night.";
        case Regions::Island: return "Gull Rock. Six families are missing on the tidal flats. A keeper called Nora has put out the shore light.";
        default: return "";
        }
    }

    // The relay order is the party's decision. Reception improves with
    // every connection. Use the number already lit (1..3) as the ordinal,
    // never the gate letter, so a windmill-first route has the same arc.
    inline constexpr const char* broadcast(unsigned seed,int ordinal)
    {
        if(ordinal<1 || ordinal>Count) return "";
        switch(Regions::biome(seed))
        {
        case Regions::Autumn:
            if(ordinal==1) return "Edie whispers, 'I lied. Gran takes the loaves out to the field after dark. I didn't want them to send her away.'";
            if(ordinal==2) return "'Last night I followed her. She laid the hot bread in little rows. I asked who she'd buried there.'";
            return "A nurse answers from Orra. 'Forty babies in my ward. Every night at feeding time the cots get warm.'";
        case Regions::Boreal:
            if(ordinal==1) return "Oren speaks at last. 'My sister gave me her dry mitten. She stayed to carry the little ones out.'";
            if(ordinal==2) return "'I've heard her whistle under six feet of snow. Every time we dig, it comes from somewhere else.'";
            return "A quarryman in Orra cuts in. 'They're on the other side of my wall. Watch the snow when I strike the rock.'";
        case Regions::Desert:
            if(ordinal==1) return "Sami rattles his chain. 'I broke it. Every bucket I drew here took a bucket from a farmer in Orra.'";
            if(ordinal==2) return "The farmer breaks in. 'I've got heat enough to melt sand. Tell him to set his kettle on the salt pan.'";
            return "Sami holds a cup under the cold lid. 'Taste it. Her heat boils the water. The salt stays in the pan.'";
        case Regions::Island:
            if(ordinal==1) return "Nora takes the receiver. 'The dead lit a second lamp offshore. My neighbors followed it out on the sand.'";
            if(ordinal==2) return "'I put ours out. By the time I got down to the flats the tide was in. My husband's boots were on the bank.'";
            return "A tide reader in Orra calls. 'I see them on the ridge. Our seas turn together now. Light the way at dawn.'";
        default: return "";
        }
    }

    inline constexpr const char* reply(unsigned seed)
    {
        switch(Regions::biome(seed))
        {
        case Regions::Autumn: return "The mill runs again. Edie gathers the cold loaves for breakfast. 'We can feed us and keep them warm.'";
        case Regions::Boreal: return "Snow jumps at the third blow. Oren pulls his sister and three children free. She asks for her mitten back.";
        case Regions::Desert: return "Glass Wash frees Sami. He offers the first drink to his guard. On Orra the farmer's ditch fills again.";
        case Regions::Island: return "All six families cross at low tide. Nora spots a man limping at the back and runs to him with his boots.";
        default: return "";
        }
    }
}
