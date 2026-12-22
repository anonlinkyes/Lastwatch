#pragma once

#include "WatchGame.h"

namespace Watch::LastBoot
{
    // Before the fitting the two low bits are independent discoveries.
    // Each finished state implies both memories. Training belongs to Pip,
    // while the story and the willow each belong to an individual keeper.
    enum Stage : int { Blank, Patterns, Beam, Both, Sole, Splint };
    enum Note : int { RackWord=Answer::Received+1, BeamWord, SoleWord, SplintWord };
    inline constexpr int RackSite=5, BeamSite=3;
    inline constexpr float Reach=1.68f, Help=4.f;
    inline constexpr bool seen(int stage,int find)
    {
        return (find==Patterns || find==Beam) && (stage>=Both || (stage&find)!=0);
    }

    inline bool trained(const Match& world)
    {
        return world.seed && (world.fox.guard>0 || world.fox.scout>0);
    }
    inline bool valid(const Match& world,int stage)
    {
        return stage==Blank || (stage>=Patterns && stage<=Splint && trained(world));
    }
    inline bool validNote(int stage,int note)
    {
        return note<RackWord || (note==RackWord && seen(stage,Patterns)) ||
            (note==BeamWord && seen(stage,Beam)) || (note==SoleWord && stage==Sole) ||
            (note==SplintWord && stage==Splint);
    }

    inline bool local(const Match& world,const Player& p)
    {
        return world.seed && !world.wayline && world.phase==Phase::Day && !world.recall &&
            p.active && p.hp>0 && p.armed() && !p.outside();
    }

    inline int site(const Match& world,const Player& p)
    {
        if(!local(world,p)) return Blank;
        for(int i:{RackSite,BeamSite})
        {
            const auto at=world.map.decor[i];
            if(Wild::Detail::length2(at.x-p.x,at.y-p.y)<=Reach*Reach)
                return i==RackSite ? Patterns:Beam;
        }
        return Blank;
    }

    inline bool byBram(const Match& world,const Player& p)
    {
        return local(world,p) && Reclaim::distance2(world.map,Reclaim::Board,p.x,p.y)<
            Reclaim::Reach*Reclaim::Reach;
    }

    inline bool canFit(const Match& world,const Player& p)
    {
        return p.boot==Both && trained(world) && byBram(world,p);
    }

    inline float footsteps(const Player& p)
    {
        if(p.sprinting) return 17.f;
        if(p.crouch>.55f) return 1.6f;
        return p.boot==Sole ? 4.f:7.f;
    }

    // Resolve at impact. A fallen keeper can use their own brace. Others
    // must be standing, within reach, and on the same side of intact cover.
    inline float recovery(const Match& world,const Player& fallen)
    {
        if(!world.seed) return 5.f;
        if(fallen.boot==Splint) return 4.f;
        for(const Player& ally:world.players)
            if(ally.active && ally.hp>0 && ally.boot==Splint &&
                Wild::Detail::length2(ally.x-fallen.x,ally.y-fallen.y)<=Help*Help &&
                !Arsenal::blocked(ally.x,ally.y,fallen.x,fallen.y,world.gates))
                return 4.f;
        return 5.f;
    }

    inline const char* hint(int stage)
    {
        switch(stage)
        {
        case Blank: return "Pip found blue wool by the backwater. Look for a rack of soles.";
        case Patterns: return "Beyond gate A, follow the luggage to the blue strip on a fallen beam.";
        case Beam: return "Look for the same blue wool on a boot rack near the backwater.";
        case Both: return "Find Bram's board outside gate C. Open Pip's trail beside it.";
        case Sole: return "Quiet soles cut walking noise from 7 to 4 m. Running still carries.";
        case Splint: return "You and nearby allies get up in 4 seconds. Stay within 4 m, clear of barriers.";
        default: return "";
        }
    }

    inline const char* notice(int note,int stage)
    {
        if(stage>=Sole && note==RackWord) return "The smallest sole fits in your palm. You recognise Bram's handwriting on the last.";
        if(stage>=Sole && note==BeamWord) return "The willow has put out another leaf. The same warmth runs through your fitting.";
        if(note==RackWord)
            return stage>=Both ? "Twenty left soles. The same blue stitching. Ask Bram by the board outside gate C." :
                "Pip dug out a child's shoe pattern. Follow the blue wool beyond the luggage at gate A.";
        if(note==BeamWord)
            return stage>=Both ? "A boot pinned under the beam. That same blue stitch. Ask Bram by his board outside gate C." :
                "A little boot under the beam. Find its blue stitching at the boot rack near the backwater.";
        if(note==SoleWord) return "Bram fits the quiet soles. Enemies hear your walking steps within 4 m instead of 7.";
        if(note==SplintWord) return "Bram fits the rescue splint. You and nearby allies get up a second sooner.";
        return "";
    }
}
