#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "WatchGuide.h"
#include "FieldAdvice.h"
#include "SixTicketStory.h"
#include "Wayline.h"
#include "Mercy.h"
#include "Engine/World.h"

namespace FieldDesk
{
    namespace Pages=Watch::FieldGuide;
    const FLinearColor Ink(.006f,.012f,.013f,.984f),Tint(.014f,.034f,.035f,.989f),Copper(.74f,.409f,.132f);
    const FLinearColor Paper(.977f,.862f,.66f),Gold(1.f,.659f,.211f),Quiet(.543f,.666f,.634f);
    const FLinearColor Pool(.124f,.784f,.696f),Coal(.05f,.088f,.086f),Ember(.91f,.257f,.119f);
    const FLinearColor Element[]={Copper,FLinearColor(1,.295f,.05f),FLinearColor(.32f,.807f,.99f),
                                  FLinearColor(.735f,.484f,1),FLinearColor(.98f,.14f,.241f)};
    const TCHAR* Sigil[]={TEXT("Steel"),TEXT("Fire"),TEXT("Frost"),TEXT("Lightning"),TEXT("Blood")};
    struct FBox2
    {
        float X,Y,A,B;
        bool Has(float U,float V)const{return U>=X && V>=Y && U<X+A && V<Y+B;}
    };
    FBox2 Region(EWatchPage Page,int32 Id)
    {
        if(Id==100) return {1090,51,118,44};
        if(Page==EWatchPage::Bench)
        {
            if(Id>=0 && Id<16) return {78.f+(Id/8)*246,163.f+55*(Id%8),238,49};
            if(Id>=16 && Id<=18) return {611.f+(Id-16)*189,465,180,55};
            if(Id==19) return {610,547,560,58};
        }
        if(Page==EWatchPage::Well && Id>=0 && Id<3) return {110.f+Id*358,225,340,296};
        if(Page==EWatchPage::Guide && Pages::valid(Id)) return {95,Pages::top(Id),246,Pages::RowHeight};
        return {};
    }
    FString Words(const char* S){return FString(UTF8_TO_TCHAR(S));}
}

int32 AWatchHUD::FieldHover(AWatchController& PC,const UWatchParty& Party)const
{
    float X=0,Y=0;
    if(Unit<=0 || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X=X/Unit-(W-1280)*.5f;
    Y=Y/Unit-(H-720)*.5f;
    if(FieldDesk::Region(Party.Page,100).Has(X,Y)) return 100;
    for(int32 I=0;I<20;++I)
        if(FieldDesk::Region(Party.Page,I).Has(X,Y)) return I;
    return INDEX_NONE;
}

void AWatchHUD::DrawField(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot)
{
    using namespace FieldDesk;
    namespace A=Watch::Arsenal;
    namespace R=Watch::Resonance;
    namespace Route=Watch::Wayline;
    const auto& P=Match.players[Slot];
    const auto Page=Party.Page;
    const float X0=(W-1280)*.5f,Y0=(H-720)*.5f;
    const int32 Hover=FieldHover(PC,Party);
    const auto Say=[&](const FString& Line,float X,float Y,float Ht,float Span,FLinearColor C,bool Middle=false,bool Wrap=false)
    { Caption(Line,X+X0,Y+Y0,Ht,Span,C,Middle,Wrap); };
    const auto Fill=[&](float X,float Y,float A1,float B,FLinearColor C){Block(X+X0,Y+Y0,A1,B,C);};
    const auto Button=[&](int32 I,bool Selected=false)
    {
        auto Box=Region(Page,I);
        const FLinearColor Edge=Hover==I ? Paper : Selected ? Gold : Copper;
        Fill(Box.X,Box.Y,Box.A,Box.B,Selected ? FLinearColor(.119f,.067f,.023f) : Hover==I ? Coal : Tint);
        Fill(Box.X,Box.Y,Selected || Hover==I ? 4:1,Box.B,Edge);
        Fill(Box.X+Box.A-22,Box.Y+Box.B-1,22,1,Edge);
        return Box;
    };
    auto Bind=[&](EWatchKey Id){return Party.Keys.Short(Id);};
    Block(0,0,W,H,FLinearColor(.004f,.007f,.006f,.73f));
    Fill(47,35,1186,650,Ink);
    Fill(50,38,1180,1,Copper);
    Fill(50,681,1180,1,Copper);
    Fill(52,104,1176,1,Coal);
    Fill(79,628,1120,1,Coal);
    RealmMark(X0+99,Y0+73,17);
    Say(Page==EWatchPage::Bench ? TEXT("THE WATCH ARMORY") : Page==EWatchPage::Guide ?
        TEXT("FIELD GUIDE") : TEXT("THE SALT WELL"),139,73,32,469,Paper);
    const FString Settlement=Match.wayline ? Words(Route::outpost(Match.seed)):FString(TEXT("Mercy"));
    Say(FString::Printf(TEXT("%s    /    %s %d    ·    SEED %u"),*Settlement.ToUpper(),
        Match.phase==Watch::Phase::Night ? TEXT("NIGHT") : TEXT("DAY"),Match.worldDay(),Match.seed),
        699,74,18,365,Quiet);
    Button(100);
    Say(TEXT("Esc   Close"),1149,73,17,103,Paper,true);

    if(Page==EWatchPage::Bench)
    {
        const int32 Id=Party.BenchIndex;
        const int32 Parts=Party.Fittings;
        const int32 Tube=Parts>>2;
        const int32 Sight=(Parts>>1)&1;
        const auto Gear=A::stats(Id,Parts&1,Tube,Sight,P.power,P.speed);
        const bool Owned=A::has(P.owned,Id);
        const bool Melee=A::melee(Id);
        const bool Rifle=Gear.family==A::Family::Rifle;
        const bool Allowed=Owned || A::canCraft(Id,P.owned,P.charges,P.rank,Match.recovered());
        Say(FString::Printf(TEXT("SCHEMATICS   /   Rank %d    ·    %d charges    ·    %d relics"),P.rank,P.charges,Match.recovered()),
            78,133,18,481,Quiet);
        for(int32 I=0;I<A::Count;++I)
        {
            auto Box=Button(I,I==Id);
            const auto& Item=A::get(I);
            const bool Known=A::has(P.owned,I);
            const FLinearColor Color=Element[Item.element];
            const float X=Box.X,Y=Box.Y;
            Diamond(X0+X+19,Y0+Y+24,6,Color);
            if(Known) Fill(X+17,Y+22,4,4,Color);
            Say(Words(Item.name),X+37,Y+15,19,188,Known || Id==I ? Paper : Quiet);
            const FString Holder=I==P.weapon ? TEXT("In hand") : I==P.other ? TEXT("Slung") : Known ?
                TEXT("Stored") : FString::Printf(TEXT("%d chg"),Item.cost);
            Say(Words(A::familyName(Item.family)),X+37,Y+34,15,106,Color);
            Say(Holder,X+140,Y+34,15,90,Known ? Pool : Quiet);
        }
        Fill(584,124,1,484,Coal);
        const bool Coil=Watch::Answer::fitted(Match,Slot,Id);
        Say(Coil ? TEXT("Rail Lance    /    Ruth's Answer") : Words(Gear.name),611,138,Coil?28:31,418,Coil?Gold:Paper);
        Say(Sigil[Gear.element],1040,138,21,118,Element[Gear.element]);
        const bool Ticket=Id==0 && Watch::SixTicket::earned(Match,Slot);
        Drawing(Id,Parts,Hover,Ticket,Coil,Coil && P.practice.ready==Watch::Answer::Lightning,X0+611,Y0+161);
        for(float Left : {611.f,1170.f}) for(float Top : {161.f,264.f})
        {
            Fill(Left,Top<200 ? Top : Top-7,1,8,Copper);
            Fill(Left<800 ? Left : Left-15,Top,16,1,Copper);
        }
        Say(FString::Printf(TEXT("%02d"),Id+1),625,176,14,28,Quiet);
        for(int32 I=0; I<4; ++I) Fill(622,238+I*5,I==0?12:6,1,Quiet);
        if(Coil)
            Say(Words(Watch::Answer::clue(Match,Slot)),611,287,17,558,Pool,false,true);
        else if(Id==Watch::Answer::Weapon && Match.seed)
            Say(TEXT("Arc hits jump between foes. Find the regulator and train Lightning and Blood for Ruth's coil."),
                611,287,17,558,Quiet,false,true);
        else if(Ticket)
        {
            Say(Words(Gear.perk),611,279,17,558,Quiet);
            Say(TEXT("Car Six    /    Hal's brass ticket, tied on with red wool."),611,299,17,558,Gold);
        }
        else Say(Words(Gear.perk),611,287,18,558,Quiet,false,true);
        const auto Stat=[&](int32 Index,const TCHAR* Label,const FString& Value,float Fraction)
        {
            const float X=611+(Index%3)*189.f,Y=321+(Index/3)*52.f;
            Say(Label,X,Y,16,173,Quiet);
            Say(Value,X,Y+18,21,172,Paper);
            Meter(X0+X,Y0+Y+33,163,Fraction,Element[Gear.element]);
        };
        Stat(0,TEXT("Damage per attack"),Gear.pellets>1 ?
              FString::Printf(TEXT("7 x %.1f"),Gear.damage/7.f) : FString::Printf(TEXT("%.1f"),Gear.damage),Gear.damage/130);
        Stat(1,TEXT("Reach"),FString::Printf(TEXT("%.1f m"),Gear.range),Gear.range/(Melee ? 4.f:87.f));
        Stat(2,TEXT("Attacks / second"),FString::Printf(TEXT("%.2f"),1.f/Gear.delay),1.f/(Gear.delay*(Melee ? 3:16)));
        Stat(3,Melee ? TEXT("Targets") : TEXT("Magazine"),FString::FromInt(Melee ? Gear.targets : Gear.magazine),
             Melee ? Gear.targets/3.f : Gear.magazine/30.f);
        Stat(4,Melee ? TEXT("Half angle") : TEXT("Reload"),Melee ? FString::Printf(TEXT("%.0f deg"),Gear.spread) :
             FString::Printf(TEXT("%.2f s"),Gear.reload),Melee ? Gear.spread/65.f : Gear.reload/3.f);
        Stat(5,TEXT("Light per enchantment"),FString::FromInt(Gear.energy),Gear.energy/20.f);
        Say(Owned ? FString::Printf(TEXT("Carried    %s     /     %s"),*Words(A::get(P.weapon).name),*Words(A::get(P.other).name)) :
            FString::Printf(TEXT("Build for %d charges     /     Rank %d     /     %d relics"),Gear.cost,Gear.rank,Gear.relics),
            611,438,20,550,Allowed ? Pool : Ember);
        if(!Melee)
        {
            const TCHAR* Barrel[]={TEXT("Standard"),TEXT("Long barrel"),TEXT("Short barrel")};
            const TCHAR* Caps[]={TEXT("L   Barrel"),TEXT("R   Sight"),TEXT("C   Chamber")};
            const TCHAR* Fit[]={Barrel[Tube],Sight ? TEXT("Red dot") : TEXT("Iron sights"),
                          (Parts&1) ? TEXT("7.62") : TEXT(".308")};
            for(int32 I=0;I<(Rifle?3:2);++I)
            {
                const auto Cell=Button(16+I);
                Say(Caps[I],Cell.X+16,Cell.Y+16,16,151,Quiet);
                Say(Fit[I],Cell.X+16,Cell.Y+38,20,151,Paper);
            }
            Say(FString::Printf(TEXT("Aim   %.0f ms      /      Kick   %.2fx      /      Heard within   %.0f m"),
                Gear.raise*1000.f,Gear.kick,Gear.noise),611,533,16,552,Pool);
            if(Gear.pellets>1)
            {
                Say(TEXT("Shot spread"),1005,481,16,148,Quiet);
                Say(FString::Printf(TEXT("%.1f deg"),Gear.spread*2.f),1005,503,20,149,Paper);
            }
        }
        else
        {
            Say(TEXT("Two hands on one tool. Switch to a gun for ranged fire."),611,484,18,530,Quiet);
            Say(FString::Printf(TEXT("Contact   %.0f ms      /      Heard within   %.0f m"),
                Watch::Match::BladeContact*1000.f,Gear.noise),611,512,16,552,Pool);
        }
        const bool PausedAction=PC.GetNetMode()==NM_Standalone && Watch::FieldAdvice::betweenActions(P);
        Button(19,Allowed && Id!=P.other && !PausedAction && Match.phase==Watch::Phase::Day);
        Say(Match.phase!=Watch::Phase::Day ? TEXT("Inspect only until dawn") :
            Id==P.other ? TEXT("Already in your second slot") :
            PausedAction ? TEXT("Esc    Resume to finish your last action") :
            Id==P.weapon ? TEXT("Enter    Fit parts") : Owned ? TEXT("Enter    Replace weapon in hand") :
            Allowed ? TEXT("Enter    Build and carry") : TEXT("Schematic locked"),890,576,22,536,Allowed ? Gold : Quiet,true);
        Say(!Party.Message.IsEmpty()? Party.Message :
            FString::Printf(TEXT("Arrows    Browse        /        %s    Switch after closing        /        Two slots. Replaced weapons stay in the locker."),*Bind(EWatchKey::Swap)),
            79,653,18,1119,Party.Message.IsEmpty()?Quiet:Ember);
        return;
    }

    if(Page==EWatchPage::Well)
    {
        Say(TEXT("All three parts fit. Who gets water?"),640,149,32,1040,Paper,true);
        Say(Match.epilogue ? TEXT("A majority vote ends Mercy's watch now. Finish local errands before you vote.") :
            TEXT("Choose by majority. This decision carries over to the next outpost."),640,188,19,1040,
            Match.epilogue ? Gold:Quiet,true);
        const TCHAR* Terms[]={TEXT("Spend two timber on a second pump. Volunteers take some of the strain off the gates and beacon."),
            TEXT("Mercy restores 35 beacon health. The camp and its market leave by morning."),
            TEXT("All barricades reach full strength. The healer leaves. Dawn only brings the injured back to 40 HP.")};
        for(int32 I=0;I<3;++I)
        {
            const auto Card=Button(I,P.wellVote==I+1);
            const float CX=Card.X+170;
            Diamond(CX+X0,Card.Y+38+Y0,20,Copper);
            Say(FString::FromInt(I+1),CX,Card.Y+38,22,30,Gold,true);
            Say(Words(Watch::Mercy::outcome(I+1).title),CX,Card.Y+83,27,309,Paper,true);
            Say(Terms[I],CX,Card.Y+138,19,293,Quiet,true,true);
            Say(Words(R::passive(Match.recovered(),I+1).perk),CX,Card.Y+205,18,291,Pool,true,true);
            Say(FString::Printf(TEXT("%d votes"),Match.votesFor(I+1)),CX,Card.Y+263,20,284,Gold,true);
        }
        Say(FString::Printf(TEXT("%d timber    /    %d votes needed"),Match.wood,Match.count()/2+1),640,577,20,840,Quiet,true);
        Say(FString(TEXT("1   Share       2   Reserve       3   Demand       Esc   Close"))+
            (P.wellVote ? (Match.epilogue ? TEXT("     /     Choose again to change your vote.") :
            TEXT("     /     Unsettled votes expire at dusk.")) : TEXT("")),640,654,19,970,Paper,true);
        return;
    }

    const bool Away=Match.wayline;
    const TCHAR* Headings[]={Away?TEXT("The Next Light"):TEXT("The road"),
                              Away?TEXT("Hold the outpost"):TEXT("Holding Mercy"),TEXT("The armory"),TEXT("Resonance"),
                              TEXT("Known spells"),TEXT("Field Slate"),TEXT("Salvage"),TEXT("Garden & fishing"),
                              Away?TEXT("Letters from home"):TEXT("The Last Pickup")};
    static_assert(int32(UE_ARRAY_COUNT(Headings))==int32(Pages::Count));
    const int32 PageNum=Pages::valid(Party.Codex) ? Party.Codex:int32(Pages::Approach);
    for(int32 I=0;I<Pages::Count;++I)
    {
        const auto Card=Button(I,PageNum==I);
        Say(Headings[I],Card.X+24,Card.Y+Card.B*.5f,22,205,I==PageNum?Gold:Quiet);
    }
    Say(Headings[PageNum],390,147,33,700,Paper);
    if(!Match.seed && (PageNum==Pages::Approach || PageNum==Pages::Slate || PageNum==Pages::Salvage))
        Say(TEXT("Survival only"),945,148,18,220,Pool);
    Fill(392,177,780,1,Copper);
    int32 Line=0;
    auto Note=[&](const FString& What,const FString& Why)
    {
        const float Y=204+Line*81.f;
        Say(What,393,Y,21,768,Gold);
        Say(Why,393,Y+36,19,770,Quiet,false,true);
        ++Line;
    };
    if(PageNum==Pages::Approach && Away)
    {
        const int32 Connected=Route::lit(Match.relays);
        const FString Status=Match.mustLight() || Match.relayLane<0 || Match.relayLane>=Route::Count ?
            FString::Printf(TEXT("%d of 3 lines connected"),Connected) :
            FString::Printf(TEXT("Gate %c    /    %d of 3"),TCHAR('A'+Match.relayLane),Connected);
        Say(Status,945,148,18,220,Pool);
        Note(Bind(EWatchKey::Use)+TEXT("   Light one relay each day"),
            TEXT("Find the three signal boxes in and beyond the village. Anyone can connect a dark one. That choice stands for the whole watch until dawn."));
        Note(TEXT("Mirror calls gate A     /     Chimes call B     /     Windmill calls C"),
            TEXT("The brass letter on the box tells you which gate will carry the call. The first three prowlers hear it at dusk. Shore up that gate before you vote."));
        Note(Bind(EWatchKey::Use)+TEXT("   Wagon stop"),
            Match.wagon ? TEXT("Your watch has unpacked the supplies from Mercy. Read the note again at the wagon stop.") :
            TEXT("Look behind the beacon on the sunreed side. Unpack the supplies sent from Mercy. Your decision at the well shaped the delivery."));
        Note(Bind(EWatchKey::Slate)+TEXT("   Field Slate    /    4   Journal    /    The Next Light"),
            TEXT("Every line brings another voice through. Read the dispatches in your journal. A fitted detector finds dark relays within eight metres."));
        Note(Bind(EWatchKey::Ready)+TEXT("   Call the watch"),
            TEXT("With today's relay lit, a majority can call dusk. Hold through night six to reclaim another settlement on Earth and keep its link to Orra."));
    }
    else if(PageNum==Pages::Approach)
    {
        Note(TEXT("The last bell"),TEXT("A flash tore you out of Bracken Ferry. That light still moves under your skin. Follow the striped posts to Mercy."));
        Note(Bind(EWatchKey::Forward)+TEXT("   Move     /     ")+Bind(EWatchKey::Sprint)+TEXT("   Sprint"),TEXT("Look around with the mouse. Check the satchel by the sign for a note and charges. Hold sprint while moving to run."));
        Note(Bind(EWatchKey::Jump)+TEXT("   Jump     /     ")+Bind(EWatchKey::Crouch)+TEXT("   Crouch"),TEXT("Jump the low cart and hold crouch under the hanging logs. There is also room to walk around either obstacle."));
        Note(Bind(EWatchKey::Cast)+TEXT("   Cast"),TEXT("Walk into the blue light between the stones to awaken your first ward. Elsewhere you begin with that gift already awake."));
        Note(Bind(EWatchKey::Use)+TEXT("   Interact"),TEXT("After the walk, take your weapons from the red crate in Mercy. If you started in town, you're already armed."));
    }
    if(PageNum==Pages::Defense)
    {
        Note(Bind(EWatchKey::Use)+TEXT("   Talk and gather"),
            Away ? TEXT("Mira brings eight charges and a clue each day. Harvest the sunreed for four timber. Check the wagon stop for a delivery from Mercy.") :
            TEXT("Mira gives eight charges and a clue daily. Harvest sunreed for four timber. Ask Jo about the blue bowl at the kitchen behind Mira."));
        Note(Bind(EWatchKey::Bond)+TEXT("   Bond with Pip"),TEXT("Speak to Mira, then approach Pip. Earn his bell by shooting a weak spot for a kill while bonded and keeping the beacon safe from damage all night."));
        Note(Bind(EWatchKey::Guard)+TEXT("   Guard     /     ")+Bind(EWatchKey::Scout)+TEXT("   Scout"),Away ?
            TEXT("Pip keeps his lessons. His keeper can spend points. Everyone can reread the boot trail on Pip's page.") :
            TEXT("Train at bonding and dawn, up to three points. After one lesson, anyone can follow Pip's blue wool trail near the backwater."));
        Note(Bind(EWatchKey::Use)+TEXT("   Build and repair"),TEXT("Spend two timber to build a gate or repair the beacon. Strengthen an existing barricade with one iron, or two timber if the watch has no iron."));
        Note(Bind(EWatchKey::Ready)+TEXT("   Vote for night"),
            Away ? TEXT("Light today's relay before calling dusk. Enemies hear shots and footsteps. Watch the flanks even after the call sounds at your chosen gate.") :
            TEXT("A majority calls dusk. Enemies hear shooting and footsteps. Crouch to move quietly. In survival, hold three nights and make a choice at the well."));
    }
    if(PageNum==Pages::Armory)
    {
        Note(Bind(EWatchKey::Bench)+TEXT("   Open weapon bench"),TEXT("Build a schematic by day. Watch rank and shared relics unlock new designs. Fit long or short barrels and sights before leaving the bench."));
        Note(Bind(EWatchKey::Swap)+TEXT(" / Wheel   Switch weapons"),Bind(EWatchKey::Inspect)+TEXT(" inspects what you hold. Aim or attack to return. Switching cancels a reload. The bench replaces the weapon in hand and keeps its ammunition."));
        Note(Bind(EWatchKey::Aim)+TEXT("   Aim     /     ")+Bind(EWatchKey::Shoot)+TEXT("   Attack     /     ")+Bind(EWatchKey::Reload)+TEXT("   Reload"),TEXT("Head hits deal 1.5x damage, weaknesses 2x. A leg wound slows pursuit. Try the practice coat at gate A by day. Hits spend ammo and teach no skills."));
        Note(Bind(EWatchKey::Power)+TEXT("   Power     /     ")+Bind(EWatchKey::Speed)+TEXT("   Handling"),TEXT("Kills earn experience. Each rank gives one point. Handling speeds up reloading and melee recovery. Later points give smaller gains."));
        if(PC.GetNetMode()!=NM_Standalone)
            Note(TEXT("Standing together"),TEXT("Assist a kill or ward an ally or the beacon. At dawn, assists pay up to 2 XP toward your first 5 each night. Kills still pay in full."));
        else
            Note(TEXT("A blade for close quarters"),TEXT("Look toward an enemy, then attack in reach. Your blade lands a moment into its swing. Planks and the beacon block melee blows."));
    }
    if(PageNum==Pages::Current)
    {
        Note(Bind(EWatchKey::Arts)+TEXT("   Spellbook     /     ")+Bind(EWatchKey::NextSpell)+TEXT("   Cycle     /     ")+Bind(EWatchKey::Cast)+TEXT("   Cast"),
            TEXT("Spells share a cooldown. Let your weapon finish firing or reloading before you cast. Spells and enchanted weapons draw on the same light."));
        Note(TEXT("Train a school at night"),
            Match.seed ? TEXT("Hit with three spells or block on three wards. Earn a weapon gift. By day, open the spellbook at a built gate to hang a penny for 2 charges.") :
            TEXT("Hit with three spells from one school or block on three wards. Each trained cast that helps readies a weapon gift and replaces the old one."));
        Note(Bind(EWatchKey::Normal)+TEXT("   Standard     /     ")+Bind(EWatchKey::Fire)+TEXT("   Fire     /     ")+Bind(EWatchKey::Ice)+TEXT("   Ice     /     ")+Bind(EWatchKey::Thunder)+TEXT("   Lightning"),
             TEXT("Special rounds spend a charge per shot and override the weapon's enchantment. Fire on ice makes steam. Ice on fire fractures a target."));
        Note(TEXT("Blood has a price"),TEXT("Blood spells draw health before the hit. Miss and the cost remains. Hit to recover what you can. The greater oath also restores living friends within five metres."));
        const FString Tip=Words(R::passive(Match.recovered(),Match.choice).perk);
        Note(Away?TEXT("Mercy's well"):TEXT("The well"),!Match.seed ? Tip :
            Tip+TEXT(" Read the Lightning and Blood memories for a Rail Lance secret."));
    }
    if(PageNum==Pages::Spells)
    {
        const bool Awake=!P.onRoad() || (P.lessons&2);
        Say(Awake ? TEXT("Enter    Open spellbook") : TEXT("Walk into the blue light beyond the fallen timber."),
            Awake ? 937.f : 696.f,148,18,Awake ? 230.f : 471.f,Pool);
        for(int32 I=0;I<R::SpellCount;++I)
        {
            const auto& Spell=R::spell(I);
            const float Y=202+I*40.f;
            const bool Known=Awake && R::unlocked(I,P.rank,Match.recovered());
            if(Known && I==P.spell) Fill(379,Y-18,813,36,Coal);
            Say(Words(Spell.name),393,Y,19,169,Known ? Element[Spell.element]:Quiet);
            Say(FString::Printf(TEXT("%d light"),Spell.cost),568,Y,16,90,Paper);
            FString Detail;
            if(Known) Detail=Words(Spell.perk);
            else if(!Awake && R::unlocked(I,P.rank,Match.recovered())) Detail=TEXT("Dormant     /     Awaken on the road");
            else if(!Match.seed && Spell.relics) Detail=TEXT("Requires relics in survival");
            else if(!Spell.relics) Detail=FString::Printf(TEXT("Rank %d"),Spell.rank);
            else Detail=FString::Printf(TEXT("Rank %d    /    %d %s"),Spell.rank,Spell.relics,Spell.relics==1?TEXT("relic"):TEXT("relics"));
            Say(Detail,670,Y,16,504,Known?Paper:Quiet,false,true);
        }
    }
    if(PageNum==Pages::Slate)
    {
        Note(Bind(EWatchKey::Slate)+TEXT("   Field Slate"),TEXT("Use the paper journal to revisit evidence. To power the Slate, stand near the beacon in daylight. Each part costs two personal charges."));
        Note(TEXT("Q   Body     /     W   Log"),
            Match.choice==2 ? TEXT("The case tells time at night. Fit the log and speak to Mira in daylight to record her tips. The market has moved on.") :
            TEXT("The case tells time at night. Fit the log and talk to Mira or Ada to preserve their stories. The log only records conversations it hears."));
        if(Away)
        {
            Note(TEXT("E   Chart     /     R   Relay detector"),
                TEXT("The outpost has a fresh chart. Visit the signal boxes to mark them. The needle responds only to nearby relays still waiting for a connection."));
            Note(TEXT("Journal    /    The Next Light"),
                TEXT("Open the last page for the note from Mercy and the voices on the line. Each relay adds a broadcast, in whichever order you light them."));
            Note(TEXT("The Mercy archive"),
                TEXT("Your old journal keeps the evidence you found. The rumor log now records local conversations. The shared dispatches are always readable."));
        }
        else
        {
            Note(TEXT("E   Chart     /     R   Relic detector"),TEXT("The chart fills as you walk. The coil responds near a relic but cannot reveal the entire valley. Use the map and what you have heard together."));
            Note(TEXT("Personal notes and shared mail"),TEXT("Try the chair behind the beacon for four railway clues. Find four red seals and ask Mira about the red coat. The Last Pickup shares the mail."));
            Note(TEXT("Three relics and three nights"),TEXT("Gather the shared relics, then vote at the well. Defend the beacon until each dawn. If you finish the nights first, you can still search in daylight."));
        }
    }
    if(PageNum==Pages::Salvage)
    {
        Note(TEXT("Beyond the gates"),Match.choice==2 ?
            TEXT("Search the banks beyond the gates for a tapped pine and a seam of iron. The market is gone, but the supplies still belong to the watch.") :
            TEXT("By day, follow the bank opposite Ada's tent. Look for the tapped pine and a seam of iron. These supplies belong to the whole watch."));
        Note(Bind(EWatchKey::Swap)+TEXT("   Wood Axe     /     ")+Bind(EWatchKey::Use)+TEXT("   Work"),TEXT("Bring the axe close and face the mark. It turns to the pick at the seam. Strike twice for three timber or two iron."));
        Note(Bind(EWatchKey::Use)+TEXT("   The iron coffer"),TEXT("Find the iron box near the far bank. Pry it open, collect the supplies, then read the tally. The invaders are building something."));
        Note(Bind(EWatchKey::Use)+TEXT("   Bram's board"),Away ?
            TEXT("On day four or five, order two timber for dawn from the sawmill board. Ask again for one iron instead. A third press cancels the order.") :
            TEXT("On day one or two, order two timber for dawn from the sawmill board. Ask again for one iron instead. A third press cancels the order."));
        Note(TEXT("Reinforce a gate"),TEXT("Build with two timber. To reinforce or repair, the workers use one iron first, or two timber if there is none. Reinforced boards conceal a crouching watcher."));
    }
    if(PageNum==Pages::Fishing)
    {
        const FString Status=!Match.seed ? FString(TEXT("Survival only")) :
            FString::Printf(TEXT("Fishing   %d / 2"),P.creel.rank);
        Say(Status,945,148,18,220,Pool);
        const auto Use=Bind(EWatchKey::Use);
        Note(Use+TEXT("   Harvest, turn the soil, then face a stake and plant"),
            TEXT("Grubs extend today's bite. Switch crops until dusk. Gold protects gates for 1 damage per hit. Blue gives everyone +1 light/s tonight."));
        Note(Use+TEXT("   Cast at Ada's backwater"),Away ?
            TEXT("Look along the back fence past the wagon stop, on the sunreed side. Face the striped float. You can land one fish each day.") :
            TEXT("Look along the back fence past the well, on the sunreed side. Face the striped float. You can land one fish each day."));
        Note(Use+TEXT("   Hook on the deep dip     /     ")+Use+TEXT("   Reel in the brass band"),
            TEXT("Ignore little nibbles. Hook when the float goes under. Reel when the pointer enters the band. Walk away to cancel. Retries are free."));
        Note(TEXT("Practice by day"),
            TEXT("Your first catch gives you longer to set the hook. Your second widens the reel band. You keep both skills on the road to the outpost."));
        Note(Use+TEXT("   Bait a full gate or save your supper"),
            TEXT("Bait stops the first strike and chills the attacker. Keep the fish instead to recover 25 HP once if you fall below 50 HP tonight."));
    }
    if(PageNum==Pages::Pickup && Away)
    {
        Note(Bind(EWatchKey::Slate)+TEXT("   Read the Mercy journal"),
            TEXT("The first twelve pages hold your notes from Mercy, including shared finds. A page still empty at departure stays blank on this expedition."));
        Note(TEXT("The Last Pickup"),
            Match.mail==Watch::MailRun::Delivered ?
            TEXT("June's posthorn traveled with you. It can sound once each night when three prowlers are beyond the gates and one comes close.") :
            TEXT("The post round stayed in Mercy. Any letters already collected are safe in the journal. The outpost's relay work has its own dispatches."));
        Note(TEXT("The decision at the well"),Words(Route::departure(Match.choice)));
        Note(Bind(EWatchKey::Use)+(Match.wagon ? TEXT("   Wagon stop    /    Unpacked"):TEXT("   Wagon stop    /    One delivery")),
            Match.choice==1 ? TEXT("The volunteers from the second pump sent two iron to reinforce the gates. Both pieces belong to the watch.") :
            Match.choice==2 ? TEXT("The wagon carries eight charges for each keeper present when the watch opens the delivery.") :
            TEXT("The crew who worked for water sent four timber. These boards can raise two fresh barricades or repair the beacon."));
        Note(TEXT("The Next Light"),
            TEXT("The last page keeps the broadcasts you receive together. A new voice reaches the watch with each connection, even if another keeper lights it."));
    }
    else if(PageNum==Pages::Pickup)
    {
        namespace Post=Watch::MailRun;
        const int32 Opened=FMath::Clamp(Match.mail-int32(Post::First),0,3);
        const FString Status=!Match.seed ? FString(TEXT("Survival only")) :
            Match.mail==Post::Delivered ? FString(TEXT("Delivered")) :
            Match.recall ? FString(TEXT("Returning to Mercy")) :
            Match.mail<Post::First ? FString(TEXT("Optional   /   Daylight")) :
            FString::Printf(TEXT("Shared   /   %d of 3 stops"),Opened);
        Say(Status,956,148,18,211,Pool);
        Note(Bind(EWatchKey::Use)+TEXT("   Ask Mira in daylight"),
            TEXT("In survival, take your gear and speak to Mira. Walk out through the gates. The red postbox hangs on the left striped pole at the gorge road."));
        Note(Bind(EWatchKey::Use)+TEXT("   Open the red postbox"),
            TEXT("Start June's round to open the road. Follow the lamps uphill. Check the three red flags in order. Anyone on the watch can make the next pickup."));
        Note(Bind(EWatchKey::Slate)+TEXT("   Field Slate    /    4   Journal    /    The Last Pickup"),
            TEXT("Read the letters here even without a device. A fitted chart also shows the distance home and the stops your watch has found."));
        Note(Bind(EWatchKey::Ready)+TEXT("   Vote for dusk"),
            TEXT("Deliver at the box. If a majority votes while anyone is out, recall brings the travelers and any pouch home. Earlier pickups carry over to dawn."));
        Note(TEXT("June's posthorn"),
            TEXT("Once per night, three prowlers beyond the gates trigger the horn. Its echo lures them toward the sorting shed until they see you or hear louder shots."));
    }
    Say(TEXT("Left / Right    Turn page      ·      Esc    Return to play"),100,653,18,760,Quiet);
    Say(FString::Printf(TEXT("%d / %d"),PageNum+1,int32(Pages::Count)),1106,653,18,84,Gold,true);
}
