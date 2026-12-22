#include "WatchArtsStudy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGuide.h"
#include "WatchArtPrimer.h"
#include "Resonance.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool FWatchArtsStudy::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Run=FApp::IsUnattended() && FParse::Param(Args,TEXT("WatchArtsStudy")) &&
        FParse::Param(Args,TEXT("WatchTitle")) && FParse::Param(Args,TEXT("NoSteam")) &&
        FParse::Param(Args,TEXT("RenderOffScreen")) && !FParse::Param(Args,TEXT("nullrhi")) &&
        !FParse::Param(Args,TEXT("WatchRoomProbe")) && !FParse::Param(Args,TEXT("WatchControls")) &&
        !FParse::Param(Args,TEXT("WatchSurvival")) && !FParse::Param(Args,TEXT("WatchJourneyStudy")) &&
        !FParse::Param(Args,TEXT("WatchBondStudy")) && !FParse::Param(Args,TEXT("WatchMotionStudy")) &&
        !FParse::Param(Args,TEXT("WatchBenchmark")) && !FParse::Param(Args,TEXT("WatchGallery")) &&
        !FParse::Param(Args,TEXT("WatchGaitFilm")) && !FParse::Param(Args,TEXT("WatchScoreStudy"));
    return Run;
}

void FWatchArtsStudy::Update(AWatchController& Controller,float DeltaTime)
{
    if (bDone || !Enabled() || !Controller.IsLocalController() || Controller.GetSlot()!=0 ||
        Controller.GetNetMode()!=NM_Standalone || !Controller.HasAuthority()) return;
    const UWatchParty* Party=Controller.GetGameInstance<UWatchParty>();
    const Watch::Match* Match=Controller.ViewMatch();
    if (!Party || !Match) return;
    const auto& P=Match->players[0];
    namespace R=Watch::Resonance;
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Stage=EStep;
    const auto Require=[&](bool Good,const TCHAR* Reason)
    {
        if (Good || bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Error,TEXT("LASTWATCH ARTS failed step %d frame %d: %s | page %d school %d selected %d bound %d last %d casts %d HP %.1f light %d recovery %.3f lock %.3f"),
            int32(Step),Frames,Reason,int32(Party->Page),School,Party->ChosenArt,P.spell,P.lastSpell,
            P.casts,P.hp,P.magic.energy,P.magic.cooldown,P.castLock);
        FPlatformMisc::RequestExit(false);
    };
    const auto Go=[&](Stage Next)
    {
        Step=Next;
        Frames=0;
        Elapsed=0;
    };
    const auto At=[&](Page Expected)
    {
        return Party->Page==Expected && bool(Controller.bShowMouseCursor)==(Expected!=Page::Play);
    };
    const auto Book=[&](int32 Selected)
    {
        return At(Page::Arts) && Party->ChosenArt==Selected;
    };
    const auto Photo=[&](const TCHAR* Name)
    {
        Require(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Previous screenshot pending"));
        if (bDone) return;
        Captures.Add(Directory/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Captures.Last(),false,false);
    };
    TArray<FKey,TInlineAllocator<4>> Pressed;
    const auto Raw=[&](const FKey& Button) { Pressed.AddUnique(Button); };
    const auto Press=[&](Key Binding) { Raw(Party->Keys[Binding]); };

    ++Frames;
    Elapsed+=FMath::Clamp(DeltaTime,0.f,.25f);
    Require(Elapsed<25.f,TEXT("Stage deadline exceeded"));
    Require(Match->count()==1 && P.active && !Party->Online() && !Party->InStory() &&
        Match->phase==Watch::Phase::Day && Match->day==1 && !Match->remaining() &&
        !Match->relics && P.rank==1 && !P.shots && !P.kills && !P.round && P.magic.valid(),
        TEXT("Expected a quiet offline town and starter equipment"));
    if (Step>=Stage::FirstSchool)
        Require(Match->seed && Match->seed==Party->WorldSeed && !P.quest,TEXT("Seeded town start"));
    if (Step<=Stage::CastBlood)
        Require(P.hp==100 && P.casts==0 && P.magic.energy==100 && !P.magic.cooldown,
            TEXT("Reading or binding spent a resource"));
    if (Step>Stage::CastBlood)
        Require(P.hp==94 && !P.castHit,TEXT("Blood miss must spend six health without a transfer"));
    if (bDone) return;

    // Independent expectations catch accidental rearrangement of the five
    // key positions or of the ten spell IDs used on the wire.
    static_assert(R::Schools==5 && R::SpellCount==10);
    static constexpr int32 First[]={0,1,2,3,8}, Second[]={4,5,6,7,9};
    static const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    static const TCHAR* Names[]={TEXT("01-Ward"),TEXT("02-Fire"),TEXT("03-Ice"),TEXT("04-Thunder"),TEXT("05-Blood")};
    const int32 Base=First[School], Locked=Second[School];

    switch (Step)
    {
    case Stage::Title:
        if (Frames==1)
        {
            Started=FDateTime::UtcNow();
            Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/Arts"));
            Require(IFileManager::Get().MakeDirectory(*Directory,true),TEXT("Screenshot folder"));
            Require(Party->Keys[Key::Arts]==EKeys::P && Party->Keys[Key::Cast]==EKeys::F &&
                Party->Keys[Key::NextSpell]==EKeys::V && Party->Keys[Key::Guide]==EKeys::Tab,
                TEXT("Isolated default controls"));
        }
        if (Frames==42)
        {
            Require(At(Page::Welcome),TEXT("Title screen"));
            Raw(EKeys::N);
            Go(Stage::NewGame);
        }
        break;
    case Stage::NewGame:
        if (Frames<5) break;
        Require(At(Page::NewGame),TEXT("New game menu"));
        Raw(EKeys::D);
        Go(Stage::Town);
        break;
    case Stage::Town:
        if (Frames<10) break;
        Require(At(Page::Play) && P.spell==0,TEXT("Town starts with Lamplight"));
        Press(Key::Arts);
        Go(Stage::FirstSchool);
        break;
    case Stage::FirstSchool:
        if (Frames<5) break;
        Require(Book(0),TEXT("P opens at the active spell"));
        Raw(Numbers[0]);
        Go(Stage::Bind);
        break;
    case Stage::Bind:
        if (Frames<5) break;
        Require(Book(Base) && R::spell(Base).element==School && R::unlocked(Base,P.rank,Match->recovered()) &&
            P.spell==First[FMath::Max(0,School-1)],TEXT("Browsing schools preserves the previous binding"));
        Raw(EKeys::Enter);
        Go(Stage::Reopen);
        break;
    case Stage::Reopen:
        if (Frames<5) break;
        Require(At(Page::Play) && P.spell==Base,TEXT("Enter must bind and return to play"));
        BoundMask|=1<<School;
        Press(Key::Arts);
        Go(Stage::Higher);
        break;
    case Stage::Higher:
        if (Frames<5) break;
        Require(Book(Base),TEXT("Reopened to the bound tier"));
        Raw(EKeys::Down);
        Go(Stage::Refuse);
        break;
    case Stage::Refuse:
        if (Frames<5) break;
        Require(Book(Locked) && R::spell(Locked).element==School && !R::unlocked(Locked,P.rank,Match->recovered()),
            TEXT("Tier II is visible and locked"));
        Raw(EKeys::Enter);
        Go(Stage::Photograph);
        break;
    case Stage::Photograph:
        if (Frames<5) break;
        Require(Book(Locked) && P.spell==Base,TEXT("Enter on a locked tier must leave the book open and binding unchanged"));
        RefusedMask|=1<<School;
        Photo(Names[School]);
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS SCHOOL school=%d bound=%d locked=%d refused=1"),School,Base,Locked);
        Go(Stage::Lower);
        break;
    case Stage::Lower:
        if (Frames<5 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(Party->PrimerPreview==INDEX_NONE,TEXT("A newly opened book starts outside round trials"));
        BeforeCast=P.charges;
        Raw(EKeys::I);
        Go(Stage::Again);
        break;
    case Stage::Again:
    {
        if(Frames%4) break;
        const int32 Load=School==1 ? 2:School==2 ? 3:1;
        const auto Trial=[&](int32 Art,int32 Round)
        {
            return Book(Locked) && P.spell==Base && !Party->bReadingArt &&
                Party->PrimerPreview==Watch::ArtPrimer::preview(Art,Round);
        };
        Require(P.charges==BeforeCast,TEXT("Trial never spends ammunition charges"));
        switch(Frames/4)
        {
        case 1: Require(Trial(Locked,0),TEXT("Trials start on the previewed tier with the loaded round"));
            Raw(Numbers[Load]); break;
        case 2: Require(Trial(Locked,Load),TEXT("Try an elemental round without loading it")); Raw(EKeys::Up); break;
        case 3: Require(Trial(Base,Load),TEXT("Compare tier I at the same setting")); Raw(EKeys::Right); break;
        case 4: Require(Trial(First[(School+1)%5],Load),TEXT("Next school keeps the trial round"));
            Press(Key::Cast); break;
        case 5: Require(Trial(First[(School+1)%5],Load),TEXT("Spend shortcut stays inactive during trials"));
            Raw(School%2 ? EKeys::I:EKeys::Enter); break;
        case 6: Require(Book(Locked) && Party->PrimerPreview==INDEX_NONE && P.spell==Base,
                TEXT("Returning restores the exact spellbook selection"));
            Raw(EKeys::Up); break;
        default:
            Require(Book(Base),TEXT("Up returns to tier I"));
            if(School==4) UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS TRIALS schools=5 locked=5 spent=0 restored=5"));
            Raw(EKeys::Down);
            Go(Stage::Next);
            break;
        }
        break;
    }
    case Stage::Next:
        if (Frames<4) break;
        Require(Book(Locked),TEXT("Down previews tier II"));
        if (School<4)
        {
            Raw(Numbers[++School]);
            Go(Stage::Bind);
        }
        else
        {
            Raw(EKeys::Right);
            Go(Stage::Wrap);
        }
        break;
    case Stage::Wrap:
        if (Frames<4) break;
        Require(Book(0) && P.spell==8,TEXT("Wrap to first school falls back to an available tier"));
        Raw(EKeys::Left);
        Go(Stage::Reverse);
        break;
    case Stage::Reverse:
        if (Frames<4) break;
        Require(Book(8),TEXT("Left wraps back to Blood"));
        Raw(EKeys::One);
        Go(Stage::MenuKeys);
        break;
    case Stage::MenuKeys:
        if (Frames<4) break;
        Require(Book(0) && P.spell==8,TEXT("School key one returns to Ward"));
        Press(Key::Cast);
        Press(Key::NextSpell);
        Go(Stage::Cancel);
        break;
    case Stage::Cancel:
        if (Frames<4) break;
        Require(Book(0) && P.spell==8,TEXT("Cast and cycle stay inactive in the book"));
        Raw(EKeys::Escape);
        Go(Stage::CastBlood);
        break;
    case Stage::CastBlood:
        if (Frames<5) break;
        Require(At(Page::Play) && P.spell==8,TEXT("Escape cancels the preview"));
        Press(Key::Cast);
        Go(Stage::Miss);
        break;
    case Stage::Miss:
        if (Frames==1)
        {
            Require(P.casts==1 && P.lastSpell==8 && P.magic.energy>=76 && P.magic.energy<=77 &&
                P.castDistance>0 && P.magic.cooldown>1.9f && P.castLock>0 && !P.magic.ward,
                TEXT("Red thread misses and pays its full light and health cost"));
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS MISS hp=%.0f light=%d hit=%d casts=%d"),
                P.hp,P.magic.energy,int32(P.castHit),P.casts);
            PreviousRecovery=P.magic.cooldown;
        }
        if (Frames==3) Photo(TEXT("06-BloodMiss"));
        // Wait out the short hand animation. The next denial must come from
        // shared spell recovery, independent of the pose or firing cooldown.
        if (Frames<4 || P.castLock>0) break;
        Require(P.magic.cooldown>.4f && !P.cooldown && !P.reload && !P.switching,TEXT("Shared recovery still active"));
        Press(Key::NextSpell);
        Go(Stage::Cycle);
        break;
    case Stage::Cycle:
        Require(At(Page::Play) && P.spell==0 && P.lastSpell==8 && P.casts==1 &&
            P.magic.cooldown>0 && P.magic.cooldown<PreviousRecovery && !P.castLock,
            TEXT("V skips locked Blood oath and retains shared recovery"));
        BeforeCast=P.magic.energy;
        Press(Key::Cast);
        Go(Stage::TooEarly);
        break;
    case Stage::TooEarly:
        Require(P.casts==1 && P.lastSpell==8 && P.magic.energy>=BeforeCast && !P.magic.ward && !P.castLock,
            TEXT("Early Lamplight cast must fail without charging light"));
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS REFUSED remaining=%.3f casts=%d"),P.magic.cooldown,P.casts);
        Go(Stage::Recover);
        break;
    case Stage::Recover:
        if (P.magic.cooldown>0 || Frames<3) break;
        Require(At(Page::Play) && P.magic.energy>BeforeCast,TEXT("Light returned while waiting"));
        BeforeCast=P.magic.energy;
        Press(Key::Cast);
        Go(Stage::Ward);
        break;
    case Stage::Ward:
        Require(P.casts==2 && P.lastSpell==0 && P.magic.ward>0 && P.magic.cooldown>0 &&
            P.magic.energy>=BeforeCast-30 && P.magic.energy<=BeforeCast-29,
            TEXT("Lamplight succeeds after the original cooldown"));
        Press(Key::Guide);
        Go(Stage::Guide);
        break;
    case Stage::Guide:
        if (Frames<4 || Frames%4) break;
        Require(At(Page::Guide),TEXT("Tab opens field guide"));
        if (Party->Codex!=Watch::FieldGuide::Spells) Raw(EKeys::Right);
        else { Raw(EKeys::Enter); Go(Stage::FromGuide); }
        break;
    case Stage::FromGuide:
        if (Frames<5) break;
        Require(Book(0) && P.magic.ward>0,TEXT("Magic guide opens the active spell"));
        Raw(EKeys::Two);
        Go(Stage::Flame);
        break;
    case Stage::Flame:
        if (Frames<4) break;
        Require(Book(1) && P.spell==0,TEXT("Fire preview through guide"));
        Raw(EKeys::Enter);
        Go(Stage::Equip);
        break;
    case Stage::Equip:
        if (Frames<3) break;
        Require(At(Page::Play) && P.spell==1 && P.magic.ward>0 && P.magic.cooldown>0 && P.casts==2,
            TEXT("Binding fire preserves active ward and recovery"));
        Go(Stage::Remap);
        break;
    case Stage::Remap:
    {
        // The unattended options path applies to this instance only.
        static const FKey Events[]={
            EKeys::Escape,EKeys::O,EKeys::K,EKeys::Tab,EKeys::Tab,EKeys::Tab,
            EKeys::Seven,EKeys::J,EKeys::Four,EKeys::K,EKeys::Five,EKeys::L,
            EKeys::Escape,EKeys::Enter,EKeys::Escape};
        if (Frames<5 || Frames%5) break;
        const int32 Event=Frames/5-1;
        if (Event<UE_ARRAY_COUNT(Events))
        {
            if (Event==7 || Event==9 || Event==11)
                Require(At(Page::Keys) && Party->Capturing(),TEXT("Capture after selecting spell controls"));
            Raw(Events[Event]);
            break;
        }
        Require(At(Page::Play) && Party->Keys[Key::Arts]==EKeys::J && Party->Keys[Key::Cast]==EKeys::K &&
            Party->Keys[Key::NextSpell]==EKeys::L,TEXT("Applied Spellbook, cast and cycle bindings"));
        Go(Stage::OldKeys);
        break;
    }
    case Stage::OldKeys:
        if (P.magic.cooldown>0 || Frames<4) break;
        Require(!P.magic.ward && !P.castLock && P.magic.energy>=22,TEXT("Original bindings would now be actionable"));
        Raw(EKeys::P);
        Raw(EKeys::F);
        Raw(EKeys::V);
        Go(Stage::OpenAgain);
        break;
    case Stage::OpenAgain:
        if (Frames<4) break;
        Require(At(Page::Play) && P.spell==1 && P.casts==2,TEXT("Old spell keys are inactive"));
        Press(Key::Arts);
        Go(Stage::RemappedBook);
        break;
    case Stage::RemappedBook:
        if (Frames<4) break;
        Require(Book(1),TEXT("J opens the current spell"));
        Press(Key::Arts);
        Go(Stage::Close);
        break;
    case Stage::Close:
        if (Frames<4) break;
        Require(At(Page::Play) && P.spell==1,TEXT("J closes the book"));
        Press(Key::NextSpell);
        Go(Stage::NewCycle);
        break;
    case Stage::NewCycle:
        if (Frames<4) break;
        Require(P.spell==2 && P.casts==2,TEXT("L cycles to Rime needle"));
        Press(Key::Cast);
        Go(Stage::Frost);
        break;
    case Stage::Frost:
        Require(P.casts==3 && P.lastSpell==2 && P.magic.cooldown>0,TEXT("K casts the chosen spell"));
        Go(Stage::Conflicts);
        break;
    case Stage::Conflicts:
    {
        // Choose real overlapping bindings through Options. Right opens the
        // Guide. Enter trades places with the vote-to-restart action.
        static const FKey Events[]={
            EKeys::Escape,EKeys::O,EKeys::K,EKeys::Tab,EKeys::Tab,EKeys::Tab,
            EKeys::Six,EKeys::Right,EKeys::Seven,EKeys::Enter,
            EKeys::Escape,EKeys::Enter,EKeys::Escape};
        if(Frames%5) break;
        const int32 Event=Frames/5-1;
        if(Event<UE_ARRAY_COUNT(Events))
        {
            if(Event==7 || Event==9)
                Require(At(Page::Keys) && Party->Capturing(),TEXT("Overlapping binding capture"));
            Raw(Events[Event]);
            break;
        }
        Require(At(Page::Play) && Party->Keys[Key::Guide]==EKeys::Right && Party->Keys[Key::Arts]==EKeys::Enter &&
            Party->Keys[Key::Restart]==EKeys::J,TEXT("Applied navigation and selection conflicts"));
        Press(Key::Arts);
        Go(Stage::ConflictingKeys);
        break;
    }
    case Stage::ConflictingKeys:
    {
        namespace Pages=Watch::FieldGuide;
        if(Frames%4) break;
        switch(Frames/4)
        {
        case 1: Require(Book(2),TEXT("Enter opens book")); Raw(EKeys::Four); break;
        case 2: Require(Book(3),TEXT("Lightning preview")); Raw(EKeys::Enter); break;
        case 3: Require(At(Page::Play) && P.spell==3,TEXT("Enter equips instead of cancelling")); Press(Key::Guide); break;
        case 4: Require(At(Page::Guide) && Party->Codex==Pages::Spells,TEXT("Right opens guide")); Raw(EKeys::Right); break;
        case 5: Require(At(Page::Guide) && Party->Codex==Pages::Slate,TEXT("Right turns the page without closing")); Raw(EKeys::Left); break;
        case 6: Require(At(Page::Guide) && Party->Codex==Pages::Spells,TEXT("Back to known spells")); Raw(EKeys::Enter); break;
        case 7: Require(Book(3),TEXT("Enter opens book from known spells")); Raw(EKeys::Three); break;
        case 8: Require(Book(2),TEXT("Ice preview")); Raw(EKeys::Enter); break;
        default: Require(At(Page::Play) && P.spell==2,TEXT("Re-equipped Ice")); Go(Stage::Finish); break;
        }
        break;
    }
    case Stage::Finish:
        if (Frames<12 || FScreenshotRequest::IsScreenshotRequested()) break;
        Require(At(Page::Play) && BoundMask==31 && RefusedMask==31 && Captures.Num()==6 &&
            P.spell==2 && P.casts==3,TEXT("All five schools, tier checks and final binding"));
        for (const auto& File:Captures)
        {
            auto& Files=IFileManager::Get();
            if (Files.FileSize(*File)>1024 && Files.GetTimeStamp(*File)>=Started-FTimespan::FromSeconds(1)) continue;
            if (Elapsed<6.f) return;
            Require(false,TEXT("Missing or stale spellbook screenshot"));
            break;
        }
        if (bDone) return;
        bDone=true;
        UE_LOG(LogTemp,Display,TEXT("LASTWATCH ARTS PASS seed=%u schools=5 locked=5 hp=%.0f casts=%d miss=1 recovery=1 guide=1 remap=1 screenshots=%d"),
            Match->seed,P.hp,P.casts,Captures.Num());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bDone) return;
    const auto Send=[&](const FKey& Button,bool bDown)
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
            bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    for (const auto& Button:Held) if (!Pressed.Contains(Button)) Send(Button,false);
    for (const auto& Button:Pressed) if (!Held.Contains(Button)) Send(Button,true);
    Held.Reset();
    Held.Append(Pressed);
}
#endif
