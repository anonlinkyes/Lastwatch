#pragma once

#include "CoreMinimal.h"
#include "WatchGame.h"

namespace Watch::Roster
{
    inline constexpr bool menuVisible(int32 Active,bool Hosting)
    {
        return Active>1 || (Active==1 && Hosting);
    }

    // Each watch post keeps its own call sign through departures and refills.
    // They can be spoken over voice chat without sharing a platform identity.
    inline const TCHAR* call(int32 Slot)
    {
        static const TCHAR* Names[]={TEXT("Alder"),TEXT("Lark"),TEXT("Reed"),TEXT("Pike"),
            TEXT("Finch"),TEXT("Hazel"),TEXT("Flint"),TEXT("Moth"),TEXT("Rowan"),TEXT("Kestrel")};
        static_assert(UE_ARRAY_COUNT(Names)==PlayerCount);
        return Slot>=0 && Slot<PlayerCount ? Names[Slot] : TEXT("");
    }

    enum class Care : uint8 { Returning, Critical, Hurt, Wounded, Nearby };
    struct Ally
    {
        int32 slot=INDEX_NONE;
        Care care=Care::Nearby;
        float metres=0, bearing=0;
        bool urgent() const { return care<=Care::Hurt; }
    };

    struct Team
    {
        Ally members[PlayerCount]{};
        int32 field[3]={};
        int32 shown=0, total=0, votes=0;
        int32 majority() const { return total/2+1; }
    };

    inline Team read(const Match& Game,int32 Self,float Yaw,bool Aiming)
    {
        Team T;
        if (Self<0 || Self>=PlayerCount || !Game.players[Self].active) return T;
        const auto& Local=Game.players[Self];
        for (int32 I=0; I<PlayerCount; ++I)
        {
            const auto& P=Game.players[I];
            if (!P.active) continue;
            ++T.total;
            if (P.ready) ++T.votes;
            auto& A=T.members[I];
            A.slot=I;
            A.care=P.down>0 || P.hp<=0 ? Care::Returning : P.hp<=30 ? Care::Critical :
                P.hurt>0 ? Care::Hurt : P.hp<100 ? Care::Wounded : Care::Nearby;
            if (I==Self) continue;
            const float X=P.x-Local.x, Y=P.y-Local.y;
            A.metres=FMath::Sqrt(X*X+Y*Y);
            A.bearing=FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(Y,X))-Yaw);
            if (!A.urgent() && (Aiming || A.metres>12.f)) continue;
            // Small fixed shortlist, ordered by need then distance. Ties
            // keep their slot order so stationary allies never swap rows.
            int32 At=0;
            for (; At<T.shown; ++At)
            {
                const auto& B=T.members[T.field[At]];
                if (A.care<B.care || (A.care==B.care && A.metres<B.metres)) break;
            }
            const int32 Limit=Aiming ? 1 : 3;
            if (At>=Limit) continue;
            T.shown=FMath::Min(Limit,T.shown+1);
            for (int32 J=T.shown-1; J>At; --J) T.field[J]=T.field[J-1];
            T.field[At]=I;
        }
        if (T.shown==3 && T.members[T.field[0]].care==Care::Nearby) --T.shown;
        return T;
    }
}
