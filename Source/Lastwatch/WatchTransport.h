#pragma once
#include "CoreMinimal.h"

namespace Watch::Transport
{
    // A failed auxiliary driver must not tear down the active watch.
    // Initialization and pending travel can fail before a world exists.
    inline bool relevant(FName Driver,bool bHasDriver)
    {
        return !bHasDriver || Driver==NAME_GameNetDriver || Driver==NAME_PendingNetDriver;
    }

    inline bool remote(const FString& Address,const FString& Account,const FString& Local,
                       FName Source,bool bV1)
    {
        return bV1 && Source==FName(TEXT("STEAM")) && !Account.IsEmpty() &&
            Account!=Local && Address.Equals(Account,ESearchCase::CaseSensitive);
    }
}
