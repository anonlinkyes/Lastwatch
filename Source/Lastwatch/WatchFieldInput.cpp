#include "WatchController.h"
#include "WatchState.h"
#include "WatchParty.h"
#include "WatchHUD.h"
#include "WatchGuide.h"
#include "FieldAdvice.h"
#include "FerryMemories.h"
#include "WatchArtPrimer.h"
#include "LastBoot.h"
#include "WillPenny.h"
#include "Engine/World.h"

void AWatchController::ServerFit_Implementation(uint8 Id,uint8 Parts)
{
    if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->Fit(Slot,Id,Parts);
}

void AWatchController::ServerChooseArt_Implementation(uint8 Id)
{
    if(auto* State=GetWorld()->GetGameState<AWatchState>()) State->ChooseArt(Slot,Id);
}

bool AWatchController::FieldInput(UWatchParty& Party)
{
    using Page=EWatchPage;
    using Key=EWatchKey;
    using Act=Watch::Action;
    if(Party.InStory() || Party.Capturing()) return false;
    const auto* Game=ViewMatch();
    if(!Game || Slot<0 || Slot>=Watch::PlayerCount) return false;
    const auto& P=Game->players[Slot];
    auto Press=[this](const FKey& Button){return WasInputKeyJustPressed(Button);};
    auto Bound=[&](Key Id){return Press(Party.Keys[Id]);};
    auto Finish=[&](){Party.Page=Page::Play; Party.Message.Reset();};
    auto Book=[&]()
    {
        Party.ChosenArt=P.spell;
        Party.bReadingArt=false;
        Party.PrimerPreview=Watch::ArtPrimer::Closed;
        Party.Page=Page::Arts;
        Party.Message.Reset();
    };
    if(Party.Page==Page::Play)
    {
        if(P.hp<=0 || (Game->phase!=Watch::Phase::Day && Game->phase!=Watch::Phase::Night)) return false;
        if(Bound(Key::Guide)) Party.Page=Page::Guide;
        else if(Bound(Key::Arts)) Book();
        else if(Bound(Key::Bond) && (Game->fox.owner>=0 || Watch::LastBoot::trained(*Game)))
        {
            // The original bond key still goes straight to Pip when he's
            // available, including a trained fox whose keeper disconnected.
            if(Game->fox.owner<0 && FMath::Square(P.x-4.3f)+FMath::Square(P.y+3.f)<=2.45f*2.45f)
                return false;
            Party.bPipStory=Watch::LastBoot::byBram(*Game,P) && Watch::LastBoot::trained(*Game);
            Party.Page=Page::Pip;
        }
        else if(Bound(Key::Slate) && Game->seed) Party.Page=Page::Slate;
        else if(Bound(Key::Bench) && P.armed())
        {
            Party.BenchIndex=P.weapon;
            Party.Fittings=P.parts();
            Party.Page=Page::Bench;
        }
        else if(Bound(Key::Use) && Game->relics==7 && !Game->choice && Game->atWell(Slot))
            Party.Page=Page::Well;
        else if(Bound(Key::Use) && Game->canChooseLink(Slot))
            Party.Page=Page::Link;
        else return false;
        Party.Message.Reset();
        return true;
    }
    if(Party.Page!=Page::Slate && Party.Page!=Page::Well && Party.Page!=Page::Guide &&
       Party.Page!=Page::Bench && Party.Page!=Page::Pip && Party.Page!=Page::Arts && Party.Page!=Page::Link) return false;
    const auto* HUD=Cast<AWatchHUD>(GetHUD());
    auto Shortcut=[&](Key Panel,Key Id)
    {
        return Bound(Id) && !FWatchKeys::PageControl(Panel,Party.Keys[Id]);
    };
    const bool Slate=Party.Page==Page::Slate;
    const int32 Click=HUD && Press(EKeys::LeftMouseButton) ?
        (Slate ? HUD->SlateHover(*this) : Party.Page==Page::Pip ? HUD->FoxHover(*this) :
            Party.Page==Page::Arts ? HUD->ArtsHover(*this) :
            Party.Page==Page::Link ? HUD->LinkHover(*this) : HUD->FieldHover(*this,Party)) : INDEX_NONE;
    if((Slate && Click==10) || Click==100 || P.hp<=0 ||
       Game->phase==Watch::Phase::Lost || Game->phase==Watch::Phase::Won)
    { Finish(); return true; }
    static const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    if(Slate)
    {
        auto Go=[&](int32 To){Party.SlatePage=To; Party.SlateEntry=0;};
        if(Press(EKeys::Tab)){Go((Party.SlatePage+1)%4);return true;}
        for(int32 I=0;I<4;++I)
            if(Click==I || Press(Numbers[I])) {Go(I);return true;}
        if(!Party.SlatePage)
        {
            const FKey Letters[]={EKeys::Q,EKeys::W,EKeys::E,EKeys::R};
            for(int32 I=0;I<4;++I)
                if(Click==4+I || Press(Letters[I]))
                { ServerAction(uint8(Act::MakeSlate)+I);return true; }
        }
        if(Party.SlatePage>=2)
        {
            const int32 Count=Watch::FieldNotes::entries(Party.SlatePage,Game->wayline);
            if(!Count) return true;
            // A restart can close the outpost journal while its last
            // dispatch was selected. Turn from the row currently drawn.
            Party.SlateEntry=FMath::Clamp(Party.SlateEntry,0,Count-1);
            if(Click==8 || Press(EKeys::Left)) Party.SlateEntry=(Party.SlateEntry+Count-1)%Count;
            if(Click==9 || Press(EKeys::Right)) Party.SlateEntry=(Party.SlateEntry+1)%Count;
            if(Click>=11 && Click<11+Count) Party.SlateEntry=Click-11;
        }
        if(Shortcut(Key::Slate,Key::Slate)) Finish();
    }
    else if(Party.Page==Page::Arts)
    {
        namespace R=Watch::Resonance;
        int32& Id=Party.ChosenArt;
        const int32 Family=R::spell(Id).element;
        const bool CanRead=Watch::FerryMemories::earned(P.practice,Family);
        if(Party.bReadingArt)
        {
            if(!CanRead || Press(EKeys::Tab) || Press(EKeys::Enter) || Click==8)
                Party.bReadingArt=false;
            return true;
        }
        if(Watch::ArtPrimer::open(Party.PrimerPreview))
        {
            if(Shortcut(Key::Arts,Key::Arts))
            {
                Party.PrimerPreview=Watch::ArtPrimer::Closed;
                Finish();
            }
            else Party.PrimerPreview=WatchPrimerUI::Browse(Party.PrimerPreview,Click,Party.Keys,Press);
            return true;
        }
        if(Click==WatchPrimerUI::TabId || Press(WatchPrimerUI::Toggle(Party.Keys)))
        {
            Party.PrimerPreview=Watch::ArtPrimer::preview(Id,P.round);
            return true;
        }
        if(Press(EKeys::Tab) || Click==8)
        {
            Party.bReadingArt=CanRead;
            return true;
        }
        if(Shortcut(Key::Arts,Key::Arts)) { Finish();return true; }
        const int32 Tier=Id==R::atPage(Family,1);
        int32 School=Family;
        static const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int32 I=0;I<R::Schools;++I) if(Click==I || Press(Digits[I])) School=I;
        if(Press(EKeys::Right)) School=(Family+1)%R::Schools;
        if(Press(EKeys::Left)) School=(Family+R::Schools-1)%R::Schools;
        if(School!=Family)
            Id=R::atPage(School,R::unlocked(R::atPage(School,Tier),P.rank,Game->recovered())?Tier:0);
        else if(Press(EKeys::Up) || Press(EKeys::Down)) Id=R::atPage(Family,1-Tier);
        else if(Click==5 || Click==6) Id=R::atPage(Family,Click-5);
        else if(Click==10 || Press(Party.Keys.PennyKey()))
        {
            const int32 Lane=Game->pennyGate(Slot);
            if(Watch::Penny::placement(*Game,Slot,Lane,Family)==Watch::Penny::Status::Available)
                ServerAction(uint8(Watch::Penny::request(Lane,Family)));
        }
        else if(Press(EKeys::Enter) || Click==7)
        {
            if((!P.onRoad() || (P.lessons&2)) && R::unlocked(Id,P.rank,Game->recovered()))
            {
                ServerChooseArt(uint8(Id));
                Finish();
            }
        }
    }
    else if(Party.Page==Page::Pip)
    {
        if(Game->seed && (Click==3 || Press(Party.Keys.PipTrailKey()))) Party.bPipStory=!Party.bPipStory;
        else if(Party.bPipStory)
        {
            if(Shortcut(Key::Bond,Key::Bond)) Finish();
            else if(Watch::LastBoot::canFit(*Game,P))
            {
                if(Click==4 || Press(Party.Keys.PipChoiceKey(false))) ServerAction(uint8(Act::FitSole));
                else if(Click==5 || Press(Party.Keys.PipChoiceKey(true))) ServerAction(uint8(Act::FitSplint));
            }
        }
        else if(Click==0) ServerAction(uint8(Act::Bond));
        else if(Click==1 || Shortcut(Key::Bond,Key::Guard)) ServerAction(uint8(Act::Guard));
        else if(Click==2 || Shortcut(Key::Bond,Key::Scout)) ServerAction(uint8(Act::Scout));
        else if(Shortcut(Key::Bond,Key::Bond)) Finish();
    }
    else if(Party.Page==Page::Link)
    {
        if(!Game->canChooseLink(Slot)) { Finish();return true; }
        if(Click==0 || Press(Numbers[0])) { ServerAction(uint8(Act::LendLink)); Finish(); }
        else if(Click==1 || Press(Numbers[1])) { ServerAction(uint8(Act::KeepLink)); Finish(); }
    }
    else if(Party.Page==Page::Well)
    {
        if(Game->choice || !Game->atWell(Slot)) { Finish();return true; }
        for(int32 I=0;I<3;++I)
            if(Press(Numbers[I]) || Click==I)
            {
                ServerAction(uint8(Act::Share)+I);
                Finish();
                break;
            }
    }
    else if(Party.Page==Page::Guide)
    {
        namespace Pages=Watch::FieldGuide;
        if(Pages::valid(Click)) Party.Codex=Click;
        else if(Press(EKeys::Right)) Party.Codex=Pages::turn(Party.Codex,1);
        else if(Press(EKeys::Left)) Party.Codex=Pages::turn(Party.Codex,-1);
        else if(Shortcut(Key::Guide,Key::Arts) || (Party.Codex==Pages::Spells && Press(EKeys::Enter))) Book();
        else if(Shortcut(Key::Guide,Key::Guide)) Finish();
    }
    else
    {
        int32& Id=Party.BenchIndex;
        int32& Code=Party.Fittings;
        int32 Next=Id;
        if(Press(EKeys::Up)) Next=(Next+15)%16;
        if(Press(EKeys::Down)) Next=(Next+1)%16;
        if(Press(EKeys::Left) || Press(EKeys::Right)) Next=(Next+8)%16;
        if(Click>=0 && Click<16) Next=Click;
        if(Next!=Id)
        {
            Id=Next;
            Code=Id==P.weapon ? P.parts() : Id==P.other ? P.otherParts : 0;
            Party.Message.Reset();
        }
        const bool Gun=!Watch::Arsenal::melee(Id);
        if (Gun && (Click==16 || Press(EKeys::L))) Code=(Code+4)%12;
        if (Gun && (Click==17 || Press(EKeys::R))) Code^=2;
        if (Watch::Arsenal::get(Id).family==Watch::Arsenal::Family::Rifle && (Click==18 || Press(EKeys::C))) Code^=1;
        if (Click==19 || Press(EKeys::Enter))
        {
            if (Game->phase!=Watch::Phase::Day) Party.Message=TEXT("The bench opens at dawn.");
            else if (Watch::FieldAdvice::betweenActions(P))
                Party.Message=GetNetMode()==NM_Standalone ?
                    TEXT("Esc    Resume until your last action finishes, then reopen the bench.") :
                    TEXT("Finish your last action before changing weapons.");
            else if (Id==P.other)
                Party.Message=TEXT("Already carried. Close the bench and switch weapons to work on this one.");
            else if (!Watch::Arsenal::has(P.owned,Id) &&
                     !Watch::Arsenal::canCraft(Id,P.owned,P.charges,P.rank,Game->recovered()))
                Party.Message=TEXT("This schematic still needs training, relics or charges.");
            else {ServerFit(uint8(Id),uint8(Code));Finish();}
        }
        else if(Shortcut(Key::Bench,Key::Bench)) Finish();
    }
    return true;
}
