#pragma once

#include "WatchKeys.h"
#include "ArtPrimer.h"

// Fixed page controls only. Don't claim the key that closes the book or
// the key that spends resources at a gate, including user rebindings.
namespace WatchPrimerUI
{
    inline FKey Toggle(const FWatchKeys& Keys)
    {
        const FKey Book=Keys[EWatchKey::Arts], Copper=Keys.PennyKey();
        if(Book!=EKeys::I && Copper!=EKeys::I) return EKeys::I;
        return Book!=EKeys::J && Copper!=EKeys::J ? EKeys::J:EKeys::K;
    }

    inline constexpr int32 TabId=11, LoadId=12;
    struct FRect
    {
        float X,Y,SX,SY;
        bool Contains(float A,float B) const { return A>=X && A<X+SX && B>=Y && B<Y+SY; }
    };
    inline FRect Area(int32 Id)
    {
        if(Id==TabId) return {869.f,48.f,205.f,47.f};
        if(Id>=0 && Id<5) return {83.f+224.f*Id,118.f,214.f,71.f};
        if(Id==5 || Id==6) return {83.f+277.f*(Id-5),202.f,267.f,55.f};
        if(Id>=LoadId && Id<LoadId+4) return {651.f+138.f*(Id-LoadId),202.f,130.f,55.f};
        return {};
    }
    inline int32 Hit(float X,float Y)
    {
        if(Area(TabId).Contains(X,Y)) return TabId;
        for(int32 Id=0;Id<=6;++Id) if(Area(Id).Contains(X,Y)) return Id;
        for(int32 Id=LoadId;Id<LoadId+4;++Id) if(Area(Id).Contains(X,Y)) return Id;
        return INDEX_NONE;
    }

    // Returns only a trial selection. No ordinary spellbook actions can
    // fall through while reading, even from a click on the old Bind area.
    template<class Pressed>
    inline int32 Browse(int32 Value,int32 Click,const FWatchKeys& Keys,const Pressed& Press)
    {
        namespace A=Watch::ArtPrimer;
        namespace R=Watch::Resonance;
        if(Click==TabId || Press(EKeys::Enter) || Press(Toggle(Keys))) return A::Closed;
        int32 School=A::school(Value),Tier=A::tier(Value),Round=A::roundIndex(Value);
        if(Click>=0 && Click<R::Schools) School=Click;
        else if(Click==5 || Click==6) Tier=Click-5;
        else if(Press(EKeys::Left)) School=(School+R::Schools-1)%R::Schools;
        else if(Press(EKeys::Right)) School=(School+1)%R::Schools;
        else if(Press(EKeys::Up) || Press(EKeys::Down)) Tier=1-Tier;
        static const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for(int32 I=0;I<A::Loads;++I)
            if(Click==LoadId+I || Press(Digits[I])) Round=I;
        return A::preview(R::atPage(School,Tier),Round);
    }
}
