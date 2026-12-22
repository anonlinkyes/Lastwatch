#include "WatchKeys.h"
#include "Misc/ConfigCacheIni.h"

FWatchKeys::FWatchKeys() : Keys{
    EKeys::W, EKeys::S, EKeys::A, EKeys::D, EKeys::LeftShift, EKeys::SpaceBar, EKeys::LeftControl,
    EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::R, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
    EKeys::E, EKeys::N, EKeys::Z, EKeys::X, EKeys::C, EKeys::G, EKeys::H, EKeys::Enter,
    EKeys::M,EKeys::B,EKeys::Q,EKeys::F,EKeys::V,EKeys::Tab,EKeys::P,EKeys::I
} {}

// These names are also the keys in existing LastwatchControls.ini files.
static const TCHAR* SavedBindingName(int32 Index)
{
    static const TCHAR* Labels[] = {
        TEXT("Move forward"), TEXT("Move back"), TEXT("Strafe left"), TEXT("Strafe right"),
        TEXT("Sprint"), TEXT("Jump"), TEXT("Crouch"),
        TEXT("Fire rifle"), TEXT("Aim"), TEXT("Reload"), TEXT("FMJ"), TEXT("Fire rounds"),
        TEXT("Frost rounds"), TEXT("Thunder rounds"), TEXT("Interact"), TEXT("Vote for night"),
        TEXT("Power perk"), TEXT("Reload perk"), TEXT("Bond"), TEXT("Train Guard"),
        TEXT("Train Scout"), TEXT("Vote to restart"),
        TEXT("Field Slate"), TEXT("Weapon bench"), TEXT("Swap weapons"), TEXT("Cast"), TEXT("Cycle spell"), TEXT("Field guide"), TEXT("Spellbook"),
        TEXT("Inspect weapon")
    };
    static_assert(UE_ARRAY_COUNT(Labels) == FWatchKeys::Count);
    return Labels[Index];
}

const TCHAR* FWatchKeys::Label(int32 Index)
{
    if (Index == int32(EWatchKey::Speed)) return TEXT("Handling perk");
    if (Index == int32(EWatchKey::Shoot)) return TEXT("Fire or swing");
    return SavedBindingName(Index);
}

bool FWatchKeys::Allowed(const FKey& Key)
{
    return Key.IsValid() && Key.IsBindableToActions() && !Key.IsAnalog() && !Key.IsGamepadKey() &&
        Key != EKeys::MouseScrollUp && Key != EKeys::MouseScrollDown &&
        !Key.IsTouch() && Key != EKeys::AnyKey && Key != EKeys::Escape && Key != EKeys::Tilde && Key != EKeys::F11 &&
        Key != EKeys::LeftCommand && Key != EKeys::RightCommand && Key != EKeys::LeftAlt && Key != EKeys::RightAlt;
}

bool FWatchKeys::PageControl(EWatchKey Page,const FKey& Button)
{
    if(Button==EKeys::Escape || Button==EKeys::LeftMouseButton) return true;
    const bool Turn=Button==EKeys::Left || Button==EKeys::Right;
    const bool Browse=Turn || Button==EKeys::Up || Button==EKeys::Down;
    const bool Row=Button==EKeys::One || Button==EKeys::Two || Button==EKeys::Three || Button==EKeys::Four;
    switch(Page)
    {
    case EWatchKey::Arts: return Browse || Row || Button==EKeys::Five || Button==EKeys::Enter || Button==EKeys::Tab;
    case EWatchKey::Guide: return Turn || Button==EKeys::Enter;
    case EWatchKey::Bench: return Browse || Button==EKeys::Enter || Button==EKeys::L ||
                                   Button==EKeys::R || Button==EKeys::C;
    case EWatchKey::Slate: return Turn || Row || Button==EKeys::Tab || Button==EKeys::Q ||
                                   Button==EKeys::W || Button==EKeys::E || Button==EKeys::R;
    default: return false;
    }
}

// Do not let the journal take a binding that a keeper already uses to
// spend a lesson, or turn a second press of Bond into a permanent choice.
FKey FWatchKeys::PipTrailKey() const
{
    for(const FKey& K:{EKeys::Tab,EKeys::T,EKeys::Y,EKeys::Enter})
        if(K!=(*this)[EWatchKey::Bond] && K!=(*this)[EWatchKey::Guard] && K!=(*this)[EWatchKey::Scout]) return K;
    return EKeys::Tab;
}

FKey FWatchKeys::PipChoiceKey(bool Splint) const
{
    int32 Skip=Splint ? 1:0;
    for(const FKey& K:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five})
        if(K!=(*this)[EWatchKey::Bond] && K!=(*this)[EWatchKey::Guard] && K!=(*this)[EWatchKey::Scout])
        {
            if(!Skip) return K;
            --Skip;
        }
    return EKeys::Invalid;
}

FKey FWatchKeys::PennyKey() const
{
    // The spellbook keeps its own navigation, including when Cast was
    // rebound to a school, Tab or a mouse click. Never spend on close.
    const auto Bound=(*this)[EWatchKey::Cast];
    if(!PageControl(EWatchKey::Arts,Bound)) return Bound;
    return (*this)[EWatchKey::Arts]==EKeys::F ? EKeys::R : EKeys::F;
}

FString FWatchKeys::ShortName(const FKey& Key)
{
    if (Key == EKeys::LeftMouseButton) return TEXT("LMB");
    if (Key == EKeys::RightMouseButton) return TEXT("RMB");
    if (Key == EKeys::MiddleMouseButton) return TEXT("MMB");
    if (Key == EKeys::LeftShift) return TEXT("L Shift");
    if (Key == EKeys::LeftControl) return TEXT("L Ctrl");
    if (Key == EKeys::SpaceBar) return TEXT("Space");
    return Key.GetDisplayName(false).ToString();
}

FString FWatchKeys::Format(const std::string& Hint) const
{
    // Substitute prompt tokens once so swapping two actions cannot double-convert them.
    const FString Text = UTF8_TO_TCHAR(Hint.c_str());
    static const FWatchKeys Defaults;
    FString Result;
    bool AfterGate = false;
    int32 Start = 0;
    while (Start < Text.Len())
    {
        int32 End = Start;
        while (End < Text.Len() && Text[End] != ' ') ++End;
        FString Word = Text.Mid(Start,End-Start);
        // A relay's letter is a physical sign, even if B or C was rebound.
        const bool GateLabel = AfterGate && (Word==TEXT("A") || Word==TEXT("B") || Word==TEXT("C"));
        if (!Word.IsEmpty()) AfterGate = Word.Equals(TEXT("gate"),ESearchCase::IgnoreCase);
        if (!GateLabel && (Word.Len() == 1 || Word == TEXT("ENTER")))
        {
            for (int32 I=int32(EWatchKey::Use); I<Count; ++I)
            {
                if (Keys[I] == Defaults.Keys[I]) continue;
                if (Word == (I == int32(EWatchKey::Restart) ? FString(TEXT("ENTER")) : Defaults.Keys[I].GetFName().ToString()))
                {
                    Word = ShortName(Keys[I]);
                    break;
                }
            }
        }
        Result += Word;
        if (End < Text.Len()) Result += TEXT(" ");
        Start = End+1;
    }
    return Result;
}

bool FWatchKeys::Rebind(int32 Index, const FKey& To)
{
    if (Index < 0 || Index >= Count || !Allowed(To)) return false;
    for (int32 I=0; I<Count; ++I)
        if (Keys[I] == To) { if (I != Index) Swap(Keys[I],Keys[Index]); return true; }
    Keys[Index] = To;
    return true;
}

bool FWatchKeys::Load(const FString& Filename, int32& Sensitivity, int32& Volume, int32* Music, int32* Overlay)
{
    if (!FPaths::FileExists(Filename)) return false;
    FConfigFile File;
    File.Read(Filename);
    FWatchKeys Candidate;
    TSet<FKey> Used;
    for (int32 I=0; I<Count; ++I)
    {
        FString Value;
        if (File.GetString(TEXT("Lastwatch.Keys"), SavedBindingName(I), Value))
            Candidate.Keys[I] = FKey(FName(*Value));
        else if(I>=int32(EWatchKey::Arts) && Used.Contains(Candidate.Keys[I]))
        {
            // An older profile may already use P or I. Preserve everyone's
            // chosen keys and put the new action on the first free letter.
            for(const TCHAR Character:FString(TEXT("YUIOLKJTRFGHZXCVBNMQWEASDP")))
            {
                const FKey Free(FName(*FString::Chr(Character)));
                if(Allowed(Free) && !Used.Contains(Free)) { Candidate.Keys[I]=Free; break; }
            }
        }
        const FKey Key = Candidate.Keys[I];
        if (!Allowed(Key) || Used.Contains(Key)) return false;
        Used.Add(Key);
    }
    *this = Candidate;
    if(Overlay)
    {
        int32 Mode=0;
        File.GetInt(TEXT("Lastwatch"),TEXT("FieldDisplay"),Mode);
        *Overlay=Mode>=0 && Mode<=2 ? Mode : 0;
    }
    if(Music) File.GetInt(TEXT("Lastwatch"), TEXT("Music"), *Music);
    File.GetInt(TEXT("Lastwatch"), TEXT("Sensitivity"), Sensitivity);
    File.GetInt(TEXT("Lastwatch"), TEXT("Volume"), Volume);
    return true;
}

bool FWatchKeys::Save(const FString& Filename, int32 Sensitivity, int32 Volume, int32 Music, int32 Overlay) const
{
    FConfigFile File;
    File.bCanSaveAllSections = true;
    File.SetString(TEXT("Lastwatch"),TEXT("Sensitivity"),*FString::FromInt(Sensitivity));
    File.SetString(TEXT("Lastwatch"),TEXT("FieldDisplay"),*FString::FromInt(Overlay>=0 && Overlay<=2 ? Overlay : 0));
    File.SetString(TEXT("Lastwatch"),TEXT("Music"),*FString::FromInt(Music));
    File.SetString(TEXT("Lastwatch"),TEXT("Volume"),*FString::FromInt(Volume));
    for (int32 I=0; I<Count; ++I)
        File.SetString(TEXT("Lastwatch.Keys"),SavedBindingName(I),*Keys[I].GetFName().ToString());
    return File.Write(Filename,false);
}
