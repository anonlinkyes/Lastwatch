#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include <string>

enum class EWatchKey : uint8
{
    Forward, Backward, Left, Right, Sprint, Jump, Crouch,
    Shoot, Aim, Reload, Normal, Fire, Ice, Thunder,
    Use, Ready, Power, Speed, Bond, Guard, Scout, Restart,
    Slate, Bench, Swap, Cast, NextSpell, Guide, Arts, Inspect,
    Count
};

struct FWatchKeys
{
    static constexpr int32 Count = int32(EWatchKey::Count);
    static const TCHAR* Label(int32 Index);
    static bool Allowed(const FKey& Key);
    // A binding still opens a page from play. Inside it, fixed controls
    // (such as Enter to equip) take precedence over remapped shortcuts.
    static bool PageControl(EWatchKey Page,const FKey& Button);
    FKey PipTrailKey() const;
    FKey PipChoiceKey(bool Splint) const;
    FKey PennyKey() const;
    static FString ShortName(const FKey& Key);

    FWatchKeys();
    FKey Keys[Count];
    FKey operator[](EWatchKey Action) const { return Keys[int32(Action)]; }
    FString Short(EWatchKey Action) const { return ShortName((*this)[Action]); }
    FString Format(const std::string& Hint) const;
    bool Rebind(int32 Index, const FKey& To);
    bool Load(const FString& Filename, int32& Sensitivity, int32& Volume, int32* Music=nullptr, int32* Overlay=nullptr);
    bool Save(const FString& Filename, int32 Sensitivity, int32 Volume, int32 Music=70, int32 Overlay=0) const;
};
