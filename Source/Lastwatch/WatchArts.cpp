#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "FerryMemories.h"
#include "WillPenny.h"
#include "WatchArtPrimer.h"
#include "Engine/World.h"

namespace LastwatchFolio
{
constexpr int32 BindId=7, ReadId=8, BackId=9, PennyId=10;
struct FHitBox
{
    float X,Y,SX,SY;
    bool Contains(float A,float B) const { return A>=X && A<X+SX && B>=Y && B<Y+SY; }
};
inline FHitBox Bounds(int32 I)
{
    if(I==100) return {1094.f,48.f,114.f,47.f};
    if(I>=0 && I<5) return {83.f+224.f*I,118.f,214.f,71.f};
    if(I==5 || I==6) return {83.f,245.f+137.f*(I-5),511.f,124.f};
    if(I==BindId) return {665.f,565.f,530.f,52.f};
    if(I==ReadId) return {81.f,510.f,513.f,63.f};
    if(I==BackId) return {815.f,586.f,370.f,45.f};
    if(I==PennyId) return {888.f,565.f,307.f,52.f};
    return {};
}

const TCHAR* Names[]={TEXT("Ward"),TEXT("Fire"),TEXT("Ice"),TEXT("Lightning"),TEXT("Blood")};
const TCHAR* RoundNames[]={TEXT("FMJ"),TEXT("Fire"),TEXT("Ice"),TEXT("Arc")};
const TCHAR* Tutor[]={TEXT("MIRA"),TEXT("BRAM"),TEXT("ADA"),TEXT("MIRA"),TEXT("JO")};
const TCHAR* Lesson[]={
    TEXT("Mira draws a ring in the ash. “The light follows you. Run after me and you leave the beacon bare.”"),
    TEXT("Bram holds a hot rivet over a bucket of ice. “See how far back Ada’s standing?”"),
    TEXT("Ada shuts the icehouse door. “I only need them slow enough to get this bolt across.”"),
    TEXT("Mira chalks a row of crosses. “Hit the frozen one. Watch the last one in the row.”"),
    TEXT("Jo tilts a near-empty pot over two bowls. “You can’t share what isn’t there.”")};
const TCHAR* FieldNotes[]={
    TEXT("Mira saw the first ward on a night the sea came up the stairs. Three names washed off her list. Those three survived."),
    TEXT("The kiln at Mercy went cold for nine winters. The first time it burned again, the coal was still in the shed."),
    TEXT("The icehouse kept the ferry tickets dry. A child had drawn two moons on the back of every one."),
    TEXT("A charge can cross air without a wire. The signalman knew it before the fall. His last message came through a cut line."),
    TEXT("Mira drew a red thread over two pulses on the infirmary chart. When the weaker one steadied, her own grew faint.")};
const TCHAR* Advice[]={
    TEXT("Shelter the beacon or a friend. Casting skips gates. Only the strongest ward applies."),
    TEXT("Fire on ice makes steam. A hot target hit by ice fractures instead."),
    TEXT("Frost slows movement and attacks. Signal arc and Arc rounds jump farther through frost."),
    TEXT("Strike a burning foe for flashover or a chilled foe for ice conduction."),
    TEXT("You pay even on a miss. A spell will fail before it takes your last point of health.")};
// Explain which contacts can spend the one effect currently held. The
// same conditions apply to melee and gunfire, including a finishing blow.
const TCHAR* Gifts[]={
    TEXT("A weapon hit restores up to 14 light. At full light you keep the gift."),
    TEXT("A weapon hit ignites a foe within 5 m who is neither chilled nor on fire."),
    TEXT("A weapon hit chills a foe within 5 m for 3.5 s. Avoid burning foes."),
    TEXT("A weapon hit arcs for 18 damage to a second foe within 5 m."),
    TEXT("A weapon hit restores up to 8 health. At full health you keep the gift.")};
static_assert(UE_ARRAY_COUNT(Gifts)==Watch::Resonance::Schools);
const FLinearColor Hues[]={
    {1.f,.684f,.266f},{1.f,.306f,.077f},{.237f,.816f,.995f},{.728f,.493f,1.f},{1.f,.201f,.29f}};
const FLinearColor Ink(.006f,.012f,.018f,.986f), Brass(.78f,.513f,.222f), Rules(.125f,.145f,.138f),
    Paper(.978f,.889f,.73f), Quiet(.545f,.653f,.613f), Mint(.19f,.87f,.695f);
}

int32 AWatchHUD::ArtsHover(AWatchController& PC) const
{
    using namespace LastwatchFolio;
    float X=0,Y=0;
    if(Unit<=0 || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X=X/Unit-(W-1280)*.5f; Y=Y/Unit-(H-720)*.5f;
    if(Bounds(100).Contains(X,Y)) return 100;
    if(const auto* Party=PC.GetGameInstance<UWatchParty>())
    {
        if(Party->bReadingArt) return Bounds(BackId).Contains(X,Y) ? ReadId : INDEX_NONE;
        if(Watch::ArtPrimer::open(Party->PrimerPreview)) return WatchPrimerUI::Hit(X,Y);
        if(WatchPrimerUI::Area(WatchPrimerUI::TabId).Contains(X,Y)) return WatchPrimerUI::TabId;
    }
    if(const auto* Game=PC.ViewMatch(); Game && Game->pennyGate(PC.GetSlot())>=0 && Bounds(BindId).Contains(X,Y))
        return Bounds(PennyId).Contains(X,Y) ? PennyId : X<880.f ? BindId : INDEX_NONE;
    for(int32 I=0;I<=ReadId;++I) if(Bounds(I).Contains(X,Y)) return I;
    return INDEX_NONE;
}

void AWatchHUD::DrawArts(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot)
{
    using namespace LastwatchFolio;
    namespace R=Watch::Resonance;
    namespace Memory=Watch::FerryMemories;
    namespace Primer=Watch::ArtPrimer;
    namespace TrialUI=WatchPrimerUI;
    const auto& P=Match.players[Slot];
    const bool TrialOpen=!Party.bReadingArt && Primer::open(Party.PrimerPreview);
    const int32 Id=TrialOpen ? Primer::binding(Party.PrimerPreview):FMath::Clamp(Party.ChosenArt,0,R::SpellCount-1);
    const auto& Spell=R::spell(Id);
    const auto Bonus=R::passive(Match.recovered(),Match.choice);
    const int32 School=Spell.element, Over=ArtsHover(PC);
    const auto Tint=Hues[School];
    const float Ox=(W-1280)*.5f,Oy=(H-720)*.5f;
    const bool Awake=!P.onRoad() || (P.lessons&2);
    const bool Known=Awake && R::unlocked(Id,P.rank,Match.recovered());
    const float Seconds=GetWorld() ? GetWorld()->GetRealTimeSeconds():0.f;
    const auto Fill=[&](float X,float Y,float SX,float SY,FLinearColor C)
        { Block(X+Ox,Y+Oy,SX,SY,C); };
    const auto Say=[&](const FString& S,float X,float Y,float Size,float Span,FLinearColor C,bool Middle=false,bool Wrap=false)
        { Caption(S,X+Ox,Y+Oy,Size,Span,C,Middle,Wrap); };
    const auto Blot=[&](const FLinearColor& Colour,float Amount)
        { return FMath::Lerp(FLinearColor(.008f,.021f,.024f),Colour,Amount); };
    const auto Word=[](const char* T){ return FString(UTF8_TO_TCHAR(T)); };
    const auto Key=[&](EWatchKey K){ return Party.Keys.Short(K); };
    const auto Badge=[&](float X,float Y,float S,int32 Which,FLinearColor Hue,bool bSelected)
    {
        const float Twist=bSelected ? FMath::Fmod(Seconds*15.f,360.f):0;
        Arc(Ox+X,Oy+Y,S,26+Twist,123,Hue,1.3f);
        Arc(Ox+X,Oy+Y,S,206+Twist,123,Hue,1.3f);
        if(bSelected)
        {
            for(int32 I=0;I<12;++I)
            {
                const float A=(I*30.f-Twist)*UE_PI/180.f;
                const float DX=FMath::Cos(A)*S,DY=FMath::Sin(A)*S;
                Stroke(Ox+X+DX*1.09f,Oy+Y+DY*1.09f,Ox+X+DX*1.22f,Oy+Y+DY*1.22f,Hue,1.5f);
            }
        }
        Rune(Which,Ox+X,Oy+Y,S*.65f,Hue);
    };
    Block(0,0,W,H,FLinearColor(.003f,.007f,.009f,.71f));
    Fill(47,34,1186,651,Ink);
    Fill(51,38,1178,1,Brass); Fill(51,681,1178,1,Brass);
    Fill(51,104,1178,1,Rules); Fill(83,636,1112,1,Rules);
    RealmMark(Ox+101,Oy+71,18);
    Say(TrialOpen?TEXT("ROUND TRIALS"):TEXT("THE BOOK OF CURRENTS"),137,72,30,372,Paper);
    Say(TrialOpen ? FString(TEXT("Preview only. No binding or supplies change.")) :
        FString::Printf(TEXT("RANK %d    /    %d OF 3 RELICS    /    %d LIGHT"),P.rank,Match.recovered(),P.magic.energy),
        TrialOpen?435:534,72,17,TrialOpen?413:316,Quiet);
    if(!Party.bReadingArt)
    {
        const auto Button=TrialUI::Area(TrialUI::TabId);
        const auto Hotkey=FWatchKeys::ShortName(TrialUI::Toggle(Party.Keys));
        Fill(Button.X,Button.Y,Button.SX,Button.SY,Blot(Brass,Over==TrialUI::TabId?.33f:.15f));
        Fill(Button.X,Button.Y,3,Button.SY,Brass);
        Say(Hotkey+(TrialOpen ? TEXT("   /   Enter    Back"):TEXT("     Round trials")),
            Button.X+Button.SX*.5f,72,18,184,Paper,true);
    }
    Fill(1094,48,114,47,Blot(Brass,Over==100?.24f:.06f));
    Say(TEXT("Esc   Close"),1151,72,17,107,Paper,true);
    const int32 Collected=Memory::count(P.practice);
    const auto* Page=Memory::read(P.practice,School);
    if(Party.bReadingArt && Page)
    {
        // A punched ticket beside the page carries the five school marks.
        // The body is a recalled impression, never a required objective.
        Fill(83,136,261,458,Blot(Brass,.09f));
        Fill(90,143,247,444,Blot(Tint,.061f));
        for(int32 Side=0;Side<2;++Side)
        {
            const float Edge=Side ? 344.f:83.f;
            for(int32 I=0;I<15;++I) Fill(Edge-5,150+30*I,10,10,Ink);
            const float S=Side ? -1.f:1.f;
            Stroke(Ox+Edge+S*13,Oy+152,Ox+Edge+S*13,Oy+576,Rules,1.f);
            for(float Y:{152.f,576.f}) Diamond(Ox+Edge+S*13,Oy+Y,4.f,Brass);
        }
        Say(TEXT("BRACKEN FERRY"),213,181,22,219,Brass,true);
        Say(TEXT("ONE CROSSING"),213,214,15,196,Quiet,true);
        Fill(113,242,201,1,Rules);
        Arc(Ox+213,Oy+329,77,191,158,Rules,1.5f);
        Arc(Ox+213,Oy+329,77,11,158,Rules,1.5f);
        Badge(213,329,56,School,Tint,true);
        Say(Names[School],213,421,24,204,Tint,true);
        for(int32 I=0;I<13;++I) Fill(103+17*I,460,10,1,Brass);
        for(int32 I=0;I<R::Schools;++I)
        {
            const float X=133.f+40.f*I;
            Diamond(Ox+X,Oy+505,10,Memory::earned(P.practice,I)?Hues[I]:Rules);
            Diamond(Ox+X,Oy+505,5,Ink);
        }
        Say(FString::Printf(TEXT("%d OF %d MEMORIES"),Collected,R::Schools),213,551,16,199,Paper,true);
        Say(TEXT("A MEMORY IN THE CURRENT"),397,142,16,664,Tint);
        Say(Word(Page->title),397,188,38,791,Paper);
        Fill(397,222,783,1,Rules);
        Say(Word(Page->first),397,277,22,785,Paper,false,true);
        Say(Word(Page->last),397,376,22,785,Paper,false,true);
        Fill(397,441,783,1,Rules);
        const bool Wire=Match.seed && (School==Watch::Answer::Lightning || School==Watch::Answer::Blood);
        const bool Mounted=Wire && Watch::Answer::earned(Match,Slot);
        const char* Coda=Memory::coda(P.practice);
        if(Coda)
        {
            Say(TEXT("ON THE FAR BANK"),397,470,17,705,Brass);
            Say(Word(Coda),397,523,21,777,Paper,false,true);
        }
        else if(Wire)
        {
            Say(Mounted ? TEXT("RUTH'S ANSWER   /   RAIL LANCE") : TEXT("A NOTE IN THE MARGIN"),
                397,470,17,749,Brass);
            const auto Detail=Mounted ?
                TEXT("You wind the last turn of red thread. The needle keeps time with your heart. When Mira takes your hand, it skips a beat to catch up with hers.") :
                School==Watch::Answer::Lightning ?
                TEXT("The bell at Bracken Ferry is gone. You tap the butt of a station rifle twice. A third knock comes from inside the coil.") :
                TEXT("On the back of a ticket Ruth drew the knot she used to join two broken wires. You try it with red thread. Your fingers know the way.");
            Say(Detail,397,520,21,777,Paper,false,true);
        }
        else
        {
            Say(TEXT("THE LAST PAGE"),397,470,17,705,Brass);
            Say(TEXT("Train all five schools to see what happened on the far bank."),
                397,523,19,777,Quiet,false,true);
        }
        if(Wire)
        {
            Say(Word(Watch::Answer::clue(Match,Slot)),83,608,16,708,Mounted ? Mint:Brass);
            if(!Coda) Say(TEXT("Train all five schools for the last page."),812,658,16,386,Quiet,true);
        }
        const auto Back=Bounds(BackId);
        Fill(Back.X,Back.Y,Back.SX,Back.SY,Blot(Tint,Over==ReadId?.32f:.13f));
        Say(TEXT("Tab   /   Enter      Return to spellbook"),1000,608,18,345,Paper,true);
        Say(TEXT("Esc    Return to play"),83,658,17,732,Quiet);
        return;
    }
    for(int32 I=0;I<5;++I)
    {
        const bool Pick=I==School;
        const auto Box=Bounds(I);
        const auto Hue=Hues[I];
        Fill(Box.X,Box.Y,Box.SX,Box.SY,Blot(Hue,Pick?.134f:Over==I?.083f:.022f));
        Fill(Box.X,Box.Y+Box.SY-2,Box.SX,2,Pick ? Hue : Over==I ? Quiet:Rules);
        Badge(Box.X+40,Box.Y+35,21,I,Hue,Pick);
        Say(Names[I],Box.X+78,Box.Y+31,22,119,Pick ? Paper : Quiet);
        const int32 Have=Awake ? 1+int32(R::unlocked(R::atPage(I,1),P.rank,Match.recovered())):0;
        const auto Subhead=TrialOpen ? Word(R::spell(R::atPage(I,Primer::tier(Party.PrimerPreview))).name):
            FString::Printf(TEXT("Key %d    ·    %d of 2"),I+1,Have);
        Say(Subhead,Box.X+78,Box.Y+52,14,124,Pick ? Hue:Quiet);
    }
    if(TrialOpen)
    {
        // This sheet deliberately leaves ChosenArt alone. Browse a locked
        // tier or the other schools, then come back to the same binding.
        const int32 Load=Primer::roundIndex(Party.PrimerPreview);
        const auto Trial=Primer::study(P,Party.PrimerPreview,Match.recovered(),Match.choice);
        const auto& Gun=Trial.arm.stats;
        const auto GunTint=Trial.element ? Hues[Trial.element]:Quiet;
        const auto SelectBox=[&](int32 Item,bool Selected,FLinearColor Hue)
        {
            const auto Rect=TrialUI::Area(Item);
            Fill(Rect.X,Rect.Y,Rect.SX,Rect.SY,Blot(Hue,Selected?.155f:Over==Item?.11f:.036f));
            Fill(Rect.X,Rect.Y+Rect.SY-2,Rect.SX,2,Selected?Hue:Over==Item?Quiet:Rules);
            return Rect;
        };
        for(int32 T=0;T<2;++T)
        {
            const int32 Option=R::atPage(School,T);
            const bool CanUse=Awake && R::unlocked(Option,P.rank,Match.recovered());
            const auto Rect=SelectBox(5+T,Option==Id,Tint);
            Say(T ? TEXT("II"):TEXT("I"),Rect.X+20,229,17,20,Tint,true);
            Say(Word(R::spell(Option).name),Rect.X+41,229,19,CanUse?211:148,Option==Id?Paper:Quiet);
            if(!CanUse) Say(TEXT("LOCKED"),Rect.X+198,229,14,61,Brass);
        }
        for(int32 I=0;I<4;++I)
        {
            const auto Hue=I?Hues[I]:Quiet;
            const auto Rect=SelectBox(TrialUI::LoadId+I,I==Load,Hue);
            Say(FString::FromInt(I+1),Rect.X+24,229,17,20,Hue,true);
            Say(RoundNames[I],Rect.X+48,229,19,76,I==Load?Paper:Quiet);
        }
        const auto Light=FString::Printf(TEXT("%d light"),Spell.cost);
        const auto Toll=R::bloodPrice(Id);
        const auto Pay=Toll ? FString::Printf(TEXT("   +   %d HP"),Toll):FString();
        const auto Reach=School ? FString::Printf(TEXT("%.0f m reach"),Spell.range):
            FString::Printf(TEXT("%.1f m radius"),Bonus.radius);
        Say(FString::Printf(TEXT("%s   /   %s%s   /   %s"),Known?TEXT("Spell"):TEXT("Locked spell"),
            *Light,*Pay,*Reach),83,278,17,544,Tint);
        const TCHAR* SourceTag=Trial.arm.source==Primer::Source::Sling ? TEXT("Stowed   /   "):
            Trial.arm.source==Primer::Source::Example ? TEXT("Example   /   "):TEXT("");
        const FString ShotCost=Trial.needsCharge ? FString(TEXT("Needs 1 charge   /   0 held")):
            Load ? FString::Printf(TEXT("1 charge   /   %d held"),P.charges):
            Trial.shotLight ? FString::Printf(TEXT("%s   /   %d light"),RoundNames[Trial.element],Trial.shotLight):
            FString(TEXT("Plain shot"));
        Say(FString(SourceTag)+Word(Gun.name)+TEXT("   /   ")+ShotCost,651,278,17,544,GunTint);

        const auto Card=[&](float X,FLinearColor Hue,const FString& First,const FString& Second)
        {
            Fill(X,305,544,148,Blot(Hue,.054f));
            Fill(X,305,3,148,Hue);
            Say(First,X+22,328,17,272,Hue);
            Say(Second,X+407,328,18,238,Paper,true);
            Fill(X+22,403,500,1,Rules);
        };
        const auto Splash=[](const R::Hit& Hit)
        {
            return FString::Printf(TEXT("%.1f within %.1f m"),Hit.splash,Hit.radius);
        };
        const auto Strike=[&](float X,FLinearColor Hue,const TCHAR* Label,const Primer::Sequence& Path)
        {
            const FString Result=Path.reaction()!=R::None ? Word(R::reaction(Path.reaction())):
                School==0 ? TEXT("Ward stays up"):TEXT("No reaction");
            Card(X,Hue,Label,Result);
            Say(FString::Printf(TEXT("%.1f direct"),Path.direct()),X+22,368,29,193,Paper);
            const bool Both=Path.first.splash>0 && Path.second.splash>0;
            const auto& Blast=Path.first.splash>0 ? Path.first:Path.second;
            if(Both)
            {
                Say(TEXT("Nearby   /   ")+Splash(Path.first),X+235,358,16,289,Paper);
                Say(TEXT("Then   /   ")+Splash(Path.second),X+235,382,16,289,Paper);
            }
            else Say(Blast.splash>0 ? TEXT("Nearby   /   ")+Splash(Blast):FString(TEXT("Single target")),
                X+235,368,17,289,Quiet);
            const TCHAR* End=Path.chill>0 ? TEXT("Chilled. Fire or lightning can consume the cold."):
                Path.burn>0 ? TEXT("Burning. Ice or lightning can consume the heat."):
                TEXT("No heat or frost remains on the target.");
            Say(End,X+22,428,17,500,Path.chill>0?Hues[2]:Path.burn>0?Hues[1]:Quiet);
        };

        FString Limits,Instruction;
        if(School==0)
        {
            R::State Demo;
            Demo.cast(Id,Spell.rank,Spell.relics,Match.choice);
            Card(83,Tint,TEXT("UNDER THE WARD"),FString::Printf(TEXT("%.1f seconds"),Demo.ward));
            Say(FString::Printf(TEXT("10 incoming     /     %.0f taken"),Demo.protect(10,Bonus.radius,Match.choice)),
                105,368,28,496,Paper);
            Say(TEXT("Covers you, nearby friends and the beacon."),105,428,17,500,Tint);
            Strike(651,GunTint,TEXT("SHOOT UNDER COVER"),Trial.castFirst);
            Limits=TEXT("Overlapping wards halve a hit only once. A cast cannot shield the gate itself.");
            Instruction=TEXT("Cast just before impact. You can shoot as soon as your casting hand is free, even during spell recovery.");
        }
        else if(School==4)
        {
            const auto Exchange=[&](float X,float Remaining,const TCHAR* Title)
            {
                const auto Life=Primer::blood(Trial.spell,Remaining);
                Card(X,Tint,Title,FString::Printf(TEXT("Pay %d   /   Draw %.0f"),Life.paid,Life.drawn));
                Say(FString::Printf(TEXT("%s%.0f HP to you"),Life.net()>0?TEXT("+"):TEXT(""),Life.net()),
                    X+22,368,28,487,Life.net()>0?Mint:Tint);
                Say(Id==9 ? FString::Printf(TEXT("Living allies within 5 m each gain up to %.0f HP."),Life.shared):
                    FString(TEXT("Red thread heals only the caster.")),X+22,428,17,500,Quiet);
            };
            Exchange(83,Trial.spell.damage,TEXT("CAST ON A HEALTHY FOE"));
            Exchange(651,8.f,TEXT("SHOT LEAVES JUST 8 HP"));
            Limits=Trial.lowHealth ? FString::Printf(TEXT("%.1f HP now, too low to cast. You need over %d HP. A miss still costs %d. Healing caps at 100 and cannot revive."),P.hp,Toll,Toll):
                FString::Printf(TEXT("You need more than %d HP. Even a miss costs %d HP. Healing stops at 100 and cannot revive anyone."),Toll,Toll);
            Instruction=FString::Printf(TEXT("Draw half the health the spell takes, up to %.0f HP. A shot worth %.1f may leave too little to draw."),
                Primer::blood(Trial.spell,Trial.spell.damage).drawn,Gun.damage);
        }
        else
        {
            Strike(83,Tint,TEXT("CAST THEN SHOOT"),Trial.castFirst);
            Strike(651,GunTint,TEXT("SHOOT THEN CAST"),Trial.shotFirst);
            Limits=TEXT("Assumes both hits land on the same sturdy foe. All pellets hit the body. Excludes burn ticks and weapon gifts.");
            if(School==3)
                Instruction=TEXT("Shoot fire or ice first. Lightning spends the condition on impact and leaves nothing for a later hit to consume.");
            else if(Trial.element==3)
                Instruction=School==1 ? TEXT("Cast fire first. Fire burns for 3 seconds. An arc round within that window triggers flashover."):
                    TEXT("Cast ice first. An arc round in the next 3.5 seconds can carry the hit to enemies 9 m away.");
            else if(Trial.element>0 && Trial.element!=School)
                Instruction=TEXT("Heat lasts 3 seconds, cold lasts 3.5. Land the second hit in time. A spell that triggers a reaction adds 15% of its own damage.");
            else Instruction=School==1 ? TEXT("Try ice rounds to compare steam and fracture. Two fire hits refresh the burn instead of doubling it."):
                TEXT("Try fire rounds to compare fracture and steam. Two ice hits refresh the slow instead of doubling it.");
        }
        Say(Limits,83,478,17,1112,Trial.lowHealth?Hues[4]:Quiet);
        Fill(83,503,1112,1,Rules);
        Say(FString(Tutor[School])+TEXT("   /   MERCY"),83,526,15,521,Brass);
        Say(Lesson[School],83,564,18,524,Paper,false,true);
        Say(TEXT("IN THE FIELD"),651,526,15,512,Mint);
        Say(Instruction,651,564,18,539,Paper,false,true);
        const TCHAR* Ammunition=Trial.needsCharge ? TEXT("No charges. Mira gives eight on your first visit each day. A special round replaces the gun’s enchantment."):
            Load ? TEXT("One charge per trigger, even on a miss. Special rounds replace any gun enchantment."):
            Trial.shotLight ? TEXT("With FMJ, this gun spends light to enchant each shot. Without enough light, it fires plain."):
            TEXT("On this gun, FMJ uses no light. Fire, ice and arc each spend one charge per trigger.");
        Say(Ammunition,83,609,16,1110,Trial.needsCharge?Brass:Quiet);
        Say(TEXT("Left / Right    School      Up / Down    Spell      1–4    Trial round      Enter    Back"),
            83,658,16,704,Quiet);
        const EWatchKey AmmoKeys[]={EWatchKey::Normal,EWatchKey::Fire,EWatchKey::Ice,EWatchKey::Thunder};
        Say(FString::Printf(TEXT("In play     %s   %s      /      %s   Cast"),*Key(AmmoKeys[Load]),RoundNames[Load],*Key(EWatchKey::Cast)),
            820,658,16,371,Paper);
        return;
    }
    Fill(622,214,1,400,Rules);
    for(float Y:{216.f,415.f,612.f}) Diamond(Ox+622,Oy+Y,4.f,Brass);
    Say(TEXT("CHOOSE A BINDING"),83,218,18,329,Brass);
    Say(TEXT("I   /   II"),518,218,16,71,Quiet);
    for(int32 Tier=0;Tier<2;++Tier)
    {
        const auto Box=Bounds(5+Tier);
        const int32 Art=R::atPage(School,Tier);
        const auto& Rite=R::spell(Art);
        const bool Access=Awake && R::unlocked(Art,P.rank,Match.recovered());
        const bool Pick=Id==Art;
        const auto Tone=Access?Tint:Quiet;
        Fill(Box.X,Box.Y,Box.SX,Box.SY,Blot(Tone,Pick?.092f:Over==5+Tier?.064f:.017f));
        Fill(Box.X,Box.Y,Pick?4:1,Box.SY,Pick?Tone:Rules);
        Diamond(Ox+Box.X+33,Oy+Box.Y+31,11,Blot(Tone,.25f));
        Say(Tier?TEXT("II"):TEXT("I"),Box.X+33,Box.Y+31,15,18,Paper,true);
        Say(Word(Rite.name),Box.X+60,Box.Y+31,23,300,Access ? Paper:Quiet);
        Say(!Access ? TEXT("LOCKED") : P.spell==Art ? TEXT("BOUND") : TEXT("LEARNED"),
            Box.X+392,Box.Y+31,15,99,P.spell==Art && Access ? Mint:Tone);
        Say(Word(Rite.perk),Box.X+21,Box.Y+65,17,470,Access ? Paper : Quiet,false,true);
        FString Need;
        if(!Awake) Need=TEXT("Find the blue light beyond the fallen timber.");
        else if(!Match.seed && Rite.relics) Need=TEXT("Requires relics in survival");
        else if(!Rite.relics) Need=FString::Printf(TEXT("Rank %d"),Rite.rank);
        else Need=FString::Printf(TEXT("Rank %d     /     %d %s"),Rite.rank,Rite.relics,Rite.relics==1?TEXT("relic"):TEXT("relics"));
        Say(Access ? FString::Printf(TEXT("%d light      /      %.2f s recovery"),Rite.cost,Rite.cooldown) : Need,
            Box.X+21,Box.Y+104,16,467,Tone);
    }
    const auto& Entry=Watch::SpellPractice::Ledger[School];
    const int32 Earned=P.practice.marks[School];
    const bool Primed=P.practice.ready==School;
    Say(TEXT("MIRA'S NOTE"),83,522,15,140,Brass);
    if(Page)
    {
        Fill(277,510,317,24,Blot(Tint,Over==ReadId?.31f:.14f));
        Say(FString::Printf(TEXT("Tab    Read memory     /     %d of %d"),Collected,R::Schools),435,522,15,302,Mint,true);
    }
    else Say(TEXT("Train this school to recover a memory"),265,522,15,329,Quiet);
    Say(FieldNotes[School],83,551,16,505,Paper,false,true);
    Fill(83,575,510,1,Rules);
    Say(TEXT("PRACTICE    /    ")+Word(Entry.name),83,590,16,288,Tint);
    const FString Progress=Primed ? TEXT("READY") : Earned==Watch::SpellPractice::Needed ?
        TEXT("TRAINED") : FString::Printf(TEXT("%d OF %d"),Earned,Watch::SpellPractice::Needed);
    Say(Progress,415,590,15,91,Primed ? Mint : Quiet);
    for(int32 I=0;I<Watch::SpellPractice::Needed;++I)
    {
        Diamond(Ox+526+27*I,Oy+590,6,I<Earned ? Tint:Rules);
        if(I>=Earned) Diamond(Ox+526+27*I,Oy+590,4,Ink);
    }
    const bool Coil=School==Watch::Answer::Lightning && Watch::Answer::earned(Match,Slot);
    Say(Coil ? TEXT("A second foe takes 18. A precise Rail Lance Arc can also heal a keeper.") :
        Gifts[School],83,610,16,506,Quiet,false,true);

    // A moving stamp uses the same hand seal and school colour as the HUD.
    Badge(710,267,36,School,Tint,true);
    Say(Word(Spell.name),775,243,29,380,Paper);
    const int32 Cost=R::bloodPrice(Id);
    const FString Price=Cost ? FString::Printf(TEXT("%d light and %d health per cast"),Spell.cost,Cost) :
        FString::Printf(TEXT("%d light per cast"),Spell.cost);
    Say(Price,775,277,19,400,Tint);
    Say(FString::Printf(TEXT("%.2f seconds of shared recovery"),Spell.cooldown),775,304,17,409,Quiet);
    Fill(665,332,530,1,Rules);
    const FString Benefit=School==0 ?
        FString::Printf(TEXT("50%% protection    /    %.1f m radius    /    %.1f s"),Bonus.radius,Spell.ward+(Match.choice==1?1.f:0.f)) :
        FString::Printf(TEXT("%.1f direct damage    /    %.0f m reach"),Spell.damage*R::strength(P.rank,Match.recovered(),Match.choice),Spell.range);
    Say(Benefit,665,357,22,529,Paper);
    Say(Advice[School],665,391,17,516,Quiet,false,true);
    Fill(665,445,530,1,Rules);
    const int32 Lane=Match.pennyGate(Slot);
    if(Lane>=0)
    {
        namespace Coin=Watch::Penny;
        using Status=Coin::Status;
        const auto State=Coin::placement(Match,Slot,Lane,School);
        const bool Ready=State==Status::Available;
        const bool Hung=State==Status::Placed;
        const int32 Face=Hung ? Coin::school(Match.pennies[Lane]):School;
        const auto Hue=Hues[Face];
        const auto& Penny=Coin::Marks[Face];
        Say(FString::Printf(TEXT("WILL'S PENNIES     /     GATE %c     /     %s     /     %d CHARGES"),
            TCHAR('A'+Lane),Names[Face],P.charges),665,462,16,528,Hue);
        Say(Word(Penny.effect),665,492,16,526,Paper,false,true);
        const FString Tip=Hung ? Word(Penny.clue) :
            State==Status::Train ? (School ? TEXT("Land three spells from this school at night.") :
                TEXT("Block a hit with each of three different ward casts.")) :
            State==Status::Supply ? TEXT("Mira gives you eight charges on your first visit each day.") :
            TEXT("One use tonight. Bait goes first. One gate per school.");
        Say(Tip,665,536,16,526,Quiet,false,true);
        Fill(665,565,215,52,Blot(Tint,Known?(Over==BindId?.32f:.17f):.036f));
        Say(Known?(P.spell==Id ? TEXT("Enter    Keep spell"):TEXT("Enter    Bind spell")):
            TEXT("Binding locked"),772,591,17,201,Known?Paper:Quiet,true);
        const auto CoinBox=Bounds(PennyId);
        Fill(CoinBox.X,CoinBox.Y,CoinBox.SX,CoinBox.SY,Blot(Hue,Ready?(Over==PennyId?.35f:.18f):.08f));
        Fill(CoinBox.X,CoinBox.Y,3,CoinBox.SY,Hue);
        FString Button;
        if(Ready) Button=FWatchKeys::ShortName(Party.Keys.PennyKey())+TEXT("    Hang penny   /   2 charges");
        else if(Hung) Button=FString::Printf(TEXT("Gate %c holds %s"),TCHAR('A'+Lane),Names[Face]);
        else if(State==Status::Taken) Button=FString::Printf(TEXT("Already on gate %c"),TCHAR('A'+Coin::laneOf(Match,School)));
        else if(State==Status::Supply) Button=TEXT("Need 2 charges");
        else Button=TEXT("Train this school");
        Say(Button,1042,591,17,285,Ready?Hue:Quiet,true);
        Say(TEXT("1–5    School       Up / Down    Binding       Enter    Equip       Esc    Close"),83,658,16,660,Quiet);
        Say(TEXT("Your spell and weapon gift stay with you."),782,658,16,411,Paper);
        return;
    }
    Say(FString::Printf(TEXT("THE WELL     /     +%.0f%% POWER     /     +%.2f LIGHT PER SECOND"),
        (Bonus.power-1.f)*100,Bonus.regen),665,470,16,527,Brass);
    Say(Word(Bonus.perk),665,501,17,516,Quiet,false,true);
    const bool Trained=Earned==Watch::SpellPractice::Needed;
    const TCHAR* Practice=Primed ? TEXT("Your next eligible weapon hit spends this gift. Misses keep it.") :
        Trained ? (School ? TEXT("Land this spell at night to replace any gift you hold.") :
                            TEXT("Block at night with a fresh ward to replace any gift you hold.")) :
        School ? TEXT("Land 3 spells in this school at night to prime the gift.") :
                 TEXT("Block a hit with each of 3 separate wards at night.");
    Say(Practice,665,542,16,529,Paper);
    Fill(665,565,530,52,Blot(Tint,Known?(Over==BindId?.32f:.17f):.036f));
    Fill(665,565,3,52,Known?Tint:Rules);
    Say(Known?(P.spell==Id?TEXT("Enter     /     Keep this binding"):TEXT("Enter     /     Bind this spell")):
        !Awake ? TEXT("The mark has yet to wake.") : !Match.seed && Spell.relics ? TEXT("Only learned in survival") :
        P.rank<Spell.rank ? TEXT("Gain rank by defeating invaders.") : TEXT("Recover more relics as a team."),
        930,591,19,517,Known?Paper:Quiet,true);
    const FString Close=FWatchKeys::PageControl(EWatchKey::Arts,Party.Keys[EWatchKey::Arts]) ?
        FString(TEXT("Esc")) : Key(EWatchKey::Arts);
    Say(FString(TEXT("1–5    School       Up / Down    Binding       Enter    Equip       "))+Close+TEXT("    Close"),
        83,658,16,690,Quiet);
    Say(FString(TEXT("In play     "))+Key(EWatchKey::Cast)+TEXT("    Cast       ")+Key(EWatchKey::NextSpell)+TEXT("    Cycle"),
        829,658,16,365,Paper);
}
