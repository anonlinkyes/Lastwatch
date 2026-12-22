#pragma once

#include "Online/CoreOnline.h"

namespace Watch::GuestGate
{
    inline constexpr TCHAR Closing[]=TEXT("Previous connection is closing. Try again shortly.");

    // Only an assigned remote Steam seat can occupy a returning player's
    // place. The host, pending controllers and local test identities never
    // compete for it. This check holds no identity between login calls.
    inline bool steamIdentity(const FUniqueNetIdWrapper& Id)
    {
        return Id.IsValid() && Id.IsV1() && Id.GetType()==FName(TEXT("STEAM"));
    }

    enum class Status { Untracked, Free, Occupied };

    class Check
    {
        const FUniqueNetIdWrapper& Incoming;
        Status Result;
    public:
        Check(const FUniqueNetIdWrapper& Id,bool bSteamListener)
            : Incoming(Id), Result(bSteamListener && steamIdentity(Id) ? Status::Free:Status::Untracked)
        {}

        void observe(int32 Slot,const FUniqueNetIdWrapper& Existing)
        {
            if (Result==Status::Free && Slot>0 && steamIdentity(Existing) && Existing==Incoming)
                Result=Status::Occupied;
        }

        Status status() const { return Result; }
    };
}
