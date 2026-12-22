#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "WillPenny.h"
#include "JoSong.h"
#include "FieldAdvice.h"
#include "WatchWeather.h"
#include "WatchInk.h"
#include "Road.h"

// Unity builds may compile this palette alongside other HUD pages.
namespace FieldWatchInk
{
    // Oxidised copper, the cream of old route maps, and luminous enamel.
    const FLinearColor Wash(.005f,.013f,.015f,.85f), Gilt(.82f,.50f,.207f,.91f);
    const FLinearColor WhiteInk(1.f,.949f,.807f), Water(.17f,.97f,.784f);
    const FLinearColor Ochre(.994f,.702f,.266f), DarkGold(.35f,.212f,.096f,.87f);
    const FLinearColor Ash(.685f,.788f,.79f), Rust(1.f,.198f,.105f);
    const FLinearColor Pigment[]={Ochre,FLinearColor(1.f,.262f,.056f),FLinearColor(.26f,.843f,1.f),
        FLinearColor(.766f,.565f,1.f),FLinearColor(1.f,.134f,.245f)};
    const TCHAR* Places[]={TEXT("Alder Vale"),TEXT("The White Cut"),TEXT("Kiln Reach"),TEXT("The Outer Shoal")};
    const TCHAR* Loads[]={TEXT("FMJ"),TEXT("Fire"),TEXT("Ice"),TEXT("Arc")};
    const TCHAR* School[]={TEXT("Ward"),TEXT("Fire"),TEXT("Ice"),TEXT("Lightning"),TEXT("Blood")};

    FString Inscription(const char* Word) { return FString(UTF8_TO_TCHAR(Word)); }
}

void AWatchHUD::Ribbon(float X,float Y,float Width,float Height,FLinearColor Color,bool bReverse)
{
    using namespace FieldWatchInk;
    namespace Art=Watch::Inkwork;
    // Enamel from the station's old departures board. Build the beveled end
    // out of joined trapezoids, keeping the silhouettes sharp at any scale.
    Art::Sheet Paper(Unit,52);
    using Pt=Art::P;
    const double From=bReverse ? X+Width : X, S=bReverse ? -1. : 1.;
    const double Cut=Height>44.f ? 11. : 6.;
    const double Edge=From+S*(Width-Cut), End=From+S*Width, Bottom=Y+Height;
    const FLinearColor Depth(.0015f,.005f,.008f,.40f);
    const auto Face=FLinearColor(Color.R+.008f,Color.G+.018f,Color.B+.020f,Color.A*.99f);
    const auto Shade=Art::alpha(Color,.98f);
    const auto Side=FLinearColor(Color.R+.004f,Color.G+.012f,Color.B+.015f,Color.A*.99f);
    Paper.wash(From,Bottom,Edge-From,4,Depth,Art::alpha(Depth,0.f),false);
    Paper.wash(From,Y,Edge-From,Height,Face,Shade,false);
    Paper.quad({Edge,Y},{End,Y+Cut},{End,Bottom-Cut},{Edge,Bottom},Face,Side,Shade,Shade);
    const FLinearColor Key=Art::alpha(Gilt,.86f);
    Paper.wash(From,Y,Edge-From,1,Key,DarkGold);
    Paper.wash(From,Bottom-1,Edge-From,1,Art::alpha(DarkGold,.56f),DarkGold);
    Paper.line({Edge,Y+.5},{End,Y+Cut+.5},1.3,Key);
    Paper.line({End,Y+Cut},{End,Bottom-Cut},1.1,DarkGold);
    Paper.line({End,Bottom-Cut-.5},{Edge,Bottom-.5},1.3,Key);
    if(Height>44.f)
    {
        Paper.wash(From,Y+2,Edge-From,1,Art::alpha(WhiteInk,.065f),Art::alpha(WhiteInk,.01f));
        Paper.wash(From,Bottom-6,S*125,1,Art::alpha(Gilt,.28f),Art::alpha(Gilt,0));
        const double V=End-S*6, M=Y+Height*.5;
        Paper.line({V,Y+Cut+1},{V,M-8},.8,Art::alpha(Gilt,.53f));
        Paper.line({V,M+8},{V,Bottom-Cut-1},.8,Art::alpha(Gilt,.53f));
        Paper.spark(Pt(V,M),3,Key,1.38);
        Paper.spark(Pt(V,M),1.2,Color);
        Paper.wash(From,Y,S*19,2,Gilt,Key);
    }
    Paper.flush(Canvas);
}

void AWatchHUD::Slip(float X,float Y,float Width,float Height,FLinearColor Tint,FLinearColor Key)
{
    namespace Art=Watch::Inkwork;
    Art::Sheet Draw(Unit,20);
    const double L=X+9,R=X+Width-9,B=Y+Height,Mid=Y+.5*Height;
    const auto Edge=Art::alpha(Tint,.73f);
    const auto Blot=Art::alpha(Tint,.94f);
    Draw.wash(L,Y,Width-18,Height,Blot,Tint,false);
    for(double Sign:{-1.,1.})
    {
        const double Z=Sign<0?L:R;
        Draw.tri({Z,Y},{Z+9.*Sign,Mid},{Z,B},Blot,Edge,Tint);
        Draw.line({Z,Y},{Z+9.*Sign,Mid},1.2,Key,.5);
        Draw.line({Z,B},{Z+9.*Sign,Mid},1.2,Key,.5);
        Draw.wash(Z,Y,-Sign*Width*.37,1,Art::alpha(Key,.89f),Art::alpha(Key,0));
        Draw.wash(Z,B-1,-Sign*Width*.37,1,Art::alpha(Key,.75f),Art::alpha(Key,0));
    }
    Draw.flush(Canvas);
}


void AWatchHUD::Arc(float X,float Y,float Radius,float From,float Span,FLinearColor Tint,float Width)
{
    if(FMath::Abs(Span)<.05f) return;
    const int32 N=FMath::Max(2,FMath::CeilToInt(FMath::Abs(Span)/8.f));
    float PX=X+Radius*FMath::Cos(FMath::DegreesToRadians(From));
    float PY=Y+Radius*FMath::Sin(FMath::DegreesToRadians(From));
    for(int32 I=1;I<=N;++I)
    {
        const float A=FMath::DegreesToRadians(From+Span*I/N);
        const float NX=X+Radius*FMath::Cos(A), NY=Y+Radius*FMath::Sin(A);
        Stroke(PX,PY,NX,NY,Tint,Width);
        PX=NX; PY=NY;
    }
}

void AWatchHUD::Rune(int32 Id,float X,float Y,float S,FLinearColor Tint)
{
    auto Mark=[&](float U,float V,float U2,float V2)
    { Stroke(X+U*S,Y+V*S,X+U2*S,Y+V2*S,Tint,FMath::Max(1.25f,S*.14f)); };
    if(Id==0)
    {
        Mark(-.81f,-.54f,0,-.89f); Mark(.81f,-.54f,0,-.89f);
        Mark(-.81f,-.54f,-.57f,.36f); Mark(.81f,-.54f,.57f,.36f);
        Mark(-.57f,.36f,0,.91f); Mark(.57f,.36f,0,.91f);
        Diamond(X,Y-.12f*S,.24f*S,Tint);
    }
    else if(Id==1)
    {
        Mark(-.06f,-.99f,.67f,.11f); Mark(-.06f,-.99f,-.25f,-.13f);
        Mark(-.25f,-.13f,-.54f,-.41f); Mark(-.54f,-.41f,-.71f,.2f);
        Arc(X,Y+.18f*S,.7f*S,-7,187,Tint,.14f*S);
        Mark(-.22f,.78f,0,.19f); Mark(.31f,.8f,0,.19f);
    }
    else if(Id==2)
    {
        for(int32 I=0;I<6;++I)
        {
            const float Angle=(I*60-30)*UE_PI/180;
            const float C=FMath::Cos(Angle), D=FMath::Sin(Angle);
            Mark(0,0,C,D);
            for(float Side:{-.22f,.22f}) Mark(C*.59f,D*.59f,C*.82f-D*Side,D*.82f+C*Side);
        }
    }
    else if(Id==3)
    {
        Mark(.45f,-.96f,-.67f,.13f); Mark(-.67f,.13f,.12f,.13f); Mark(.12f,.13f,-.39f,1.f);
        Mark(-.39f,1.f,.68f,-.19f); Mark(.68f,-.19f,.03f,-.19f); Mark(.03f,-.19f,.45f,-.96f);
    }
    else
    {
        Arc(X,Y+.20f*S,.65f*S,-23,226,Tint,.15f*S);
        Mark(-.60f,-.05f,0,-1.f); Mark(.60f,-.05f,0,-1.f);
        Arc(X,Y+.21f*S,.32f*S,105,76,Tint,.11f*S);
    }
}

void AWatchHUD::DrawFieldWatch(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot)
{
    using namespace FieldWatchInk;
    using namespace Watch;
    using K=EWatchKey;
    const auto& P=Match.players[Slot];
    const auto& Keys=Party.Keys;
    auto Key=[&](K Id){ return Keys.Short(Id); };
    const auto Copy=Match.hud(Slot);
    const bool Day=Match.phase==Phase::Day;
    const bool Journey=P.quest==1 || P.quest==2;
    const bool Awake=!P.onRoad() || (P.lessons&2);
    const bool Fishing=Day && P.creel.active();
    const float CoatBearing=FMath::RadiansToDegrees(FMath::Atan2(Oilskin::Y-P.y,Oilskin::X-P.x));
    const float CoatAngle=FMath::Abs(float(FRotator::NormalizeAxis(CoatBearing-PC.GetControlRotation().Yaw)));
    const bool CoatHit=Match.yard(Slot) && CoatAngle<23.f;
    const bool Busy=P.sprinting || P.reload>0 || P.castLock>0 || P.switching>0 || PC.Aiming();
    const bool Focus=PC.Aiming() && P.armed() && !P.melee();
    const float Mid=W*.5f;
    const auto Air=Weather::sample(Match.seed,Match.clock,int(Match.seed&3u),Match.night());
    const auto& Spell=Resonance::spell(P.spell);
    const int32 BloodCost=Resonance::bloodPrice(P.spell);
    const auto Gear=P.gear();
    const auto Tint=Pigment[Spell.element];
    const int32 Shortfall=Spell.cost-P.magic.energy;
    const bool Song=Shortfall>0 && JoSong::donor(Match,Slot,Shortfall)>=0;
    const auto Lamp=Day?Ochre:Water;
    const auto Life=P.hp>30 ? Water : Rust;
    FString Task,Title,Hint,TownKeys;
    bool bTownKeys=false;
    FString Action=Keys.Format(Copy.prompt);
    FString Locale=FString::Printf(TEXT("%s    /    %s"),Places[Match.seed&3u],Air.Name);

    auto Distance=[&](float X,float Y){return FMath::Sqrt((X-P.x)*(X-P.x)+(Y-P.y)*(Y-P.y));};
    float ToX=0,ToY=0,RouteDistance=0;
    bool bGuide=false, bGateGuide=false;
    auto Guide=[&](float X,float Y){ToX=X; ToY=Y; bGuide=true;};
    if(P.onRoad())
    {
        Title=TEXT("The second bell");
        Locale=TEXT("Bracken Gorge    /    ")+Locale;
        if(P.x>Road::SatchelX-2.4f && !(P.lessons&1))
        {
            Guide(Road::SatchelX,Road::center(Road::SatchelX)+Road::SatchelOffset);
            Task=TEXT("Search the bag by the courier's post.");
            Hint=Key(K::Forward)+Key(K::Left)+Key(K::Backward)+Key(K::Right)+TEXT("   Walk       ")+
                Key(K::Sprint)+TEXT("   Sprint       Mouse   Look");
        }
        else if(P.x>=Road::JumpX-.8f)
        {
            Guide(Road::JumpX,Road::center(Road::JumpX));
            Task=TEXT("Head for Mercy. Clear the overturned cart.");
            Hint=Key(K::Jump)+TEXT("   Jump       ")+Key(K::Sprint)+TEXT("   Sprint       Or walk around it");
        }
        else if(P.x>=Road::DuckX-1.f)
        {
            Guide(Road::DuckX,Road::center(Road::DuckX));
            Task=TEXT("Duck under the hanging logs.");
            Hint=TEXT("Hold   ")+Key(K::Crouch)+TEXT("   to crouch       Or follow the bank");
        }
        else if(!Awake)
        {
            Guide(Road::SparkX,Road::center(Road::SparkX));
            Task=TEXT("Follow the light from Bracken Ferry.");
            Hint=Key(K::Sprint)+TEXT("   Sprint       ")+Key(K::Guide)+TEXT("   Field guide");
        }
        else
        {
            Guide(Road::Finish,0);
            if(P.lessons&4) Task=TEXT("Follow the twin stripes into Mercy.");
            else if(BloodCost)
                Task=FString::Printf(TEXT("%s costs %d HP even on a miss."),*Inscription(Spell.name),BloodCost);
            else if(Spell.element==0)
                Task=FString::Printf(TEXT("Try %s to halve incoming damage."),*Inscription(Spell.name));
            else Task=FString::Printf(TEXT("Try %s or keep walking."),*Inscription(Spell.name));
            Hint=Key(K::Cast)+TEXT("   Cast       ")+Key(K::NextSpell)+TEXT("   Cycle       ")+Key(K::Arts)+TEXT("   Spellbook       ")+
                Key(K::Guide)+TEXT("   Field guide");
        }
    }
    else if(P.quest==2)
    {
        Title=TEXT("A gun for the watch");
        Guide(Watch::Match::CacheX,Watch::Match::CacheY);
        Task=TEXT("Take a weapon from the red crate.");
        Hint=Key(K::Use)+TEXT("   Collect gear       ")+Key(K::Guide)+TEXT("   Field guide");
        if(Distance(ToX,ToY)>=2.5f) Action.Reset();
    }
    else
    {
        const auto Plan=FieldAdvice::defenses(Match,P);
        Title=Day ? FString::Printf(TEXT("Mercy    /    Day %d"),Match.day) :
            FString::Printf(TEXT("Night %d    /    %02d:%02d to dawn"),Match.worldDay(),
                FMath::CeilToInt(Match.nightLeft)/60,FMath::CeilToInt(Match.nightLeft)%60);
        if(!Match.seed || Match.epilogue || P.ready)
        {
            Title=Inscription(Copy.title.c_str());
            Task=Keys.Format(Copy.objective);
            if(Match.epilogue && Match.relics==7 && !Match.choice) Guide(Wild::Well.x,Wild::Well.y);
        }
        else if(!Day) Task=Match.nightLeft<9 ? TEXT("Hold fast. Light is coming.") : TEXT("Guard the beacon. Gunfire draws them in.");
        else if(P.quest==3 && !(P.lessons&8) && P.melee() && !Watch::Arsenal::melee(P.other))
            Task=Key(K::Swap)+TEXT("   Switch back to your gun for target practice.");
        else if(P.quest==3 && !(P.lessons&8) && !P.melee())
        {
            Task=Key(K::Aim)+TEXT("   Aim    ")+Key(K::Shoot)+TEXT("   Fire   /   Practice coat by gate A");
            if(Match.yardActive()) Guide(Oilskin::X,Oilskin::LineY);
        }
        else if(P.quest==3 && !(P.lessons&32) && P.ammo<P.capacity() && !P.melee())
            Task=Key(K::Reload)+TEXT("   Reload when the road is clear");
        else if(P.quest==3 && !(P.lessons&16))
            Task=Key(K::Swap)+TEXT("   Draw your other weapon. Press again to switch back.");
        else if(Match.core<100 && Match.wood>=2)
        {
            Task=Key(K::Use)+TEXT("   Repair the beacon with two timber.");
            Guide(0,0);
        }
        else if(P.talked!=Match.day)
        {
            Task=TEXT("Ask Mira for advice and charges.");
            Guide(3,-4);
        }
        else if(Match.ripe && (Match.wood<2 || Match.core<100))
        {
            Task=TEXT("Harvest Sunreed for repair timber.");
            Guide(3,4);
        }
        else if(!Match.choice && Match.relics==7)
        {
            Task=Keys.Format(Copy.objective);
            Guide(Wild::Well.x,Wild::Well.y);
        }
        else if(Plan.work==FieldAdvice::Work::Harvest)
        {
            Task=TEXT("Gather Sunreed for four timber.");
            Guide(3,4);
        }
        else if(Plan.work==FieldAdvice::Work::Barricade)
        {
            // The use key belongs to the nearby action, which may be
            // planting or reinforcing a different gate at the moment.
            Task=FString::Printf(TEXT("Barricade gate %c   /   2 timber"),TCHAR('A'+Plan.lane));
            Guide(10.f,6.f*(Plan.lane-1));
            bGateGuide=true;
        }
        else if(Plan.work==FieldAdvice::Work::Dusk)
        {
            const FString Report=Plan.open==0 ? TEXT("All gates covered") :
                Plan.open==1 ? TEXT("One gate open") : Plan.open==2 ? TEXT("Two gates open") : TEXT("All gates open");
            Task=Report+TEXT("   /   ")+Key(K::Ready)+(Match.count()>1 ? TEXT("   Vote for dusk") : TEXT("   Dusk when ready"));
        }
        else Task=Keys.Format(Copy.objective);
        if(Day && Match.epilogue)
            Hint=Key(K::Slate)+(P.slate.upgrades ? TEXT("   Field Slate") : TEXT("   Craft a slate at the beacon"))+
                TEXT("       ")+Key(K::Guide)+TEXT("   Guide");
        else if(Day)
            Hint=Key(K::Ready)+(P.ready ? TEXT("   Withdraw vote") : TEXT("   Ready for night"))+
                TEXT("       ")+Key(K::Bench)+TEXT("   Armory       ")+(Match.seed ? Key(K::Slate)+TEXT("   Slate       "):FString())+
                Key(K::Arts)+TEXT("   Spellbook       ")+Key(K::Guide)+TEXT("   Guide");
        bTownKeys=Day && Match.seed && !Match.epilogue;
        if(bTownKeys) TownKeys=Hint;
    }

    if (Match.wayline)
    {
        const FString Outpost=Inscription(Wayline::outpost(Match.seed));
        if (Day)
        {
            Title=FString::Printf(TEXT("%s   /   Day %d"),*Outpost,Match.worldDay());
            bGuide=false;
            if (P.ready) Task=Keys.Format(Copy.objective);
            else if(Match.mustLight())
            {
                float Shortest=1.e6f;
                int32 Recommended=0;
                for(int32 I=0;I<Wayline::Count;++I)
                {
                    if(Match.relays&(1<<I)) continue;
                    const auto& Node=Match.map.relics[I];
                    if(const float D=Distance(Node.x,Node.y);D<Shortest)
                    {
                        Guide(Node.x,Node.y);
                        Shortest=D;
                        Recommended=I;
                    }
                }
                Task=FString::Printf(TEXT("Connect one relay. Nearest   /   %s   %c"),
                    *Inscription(Wayline::relay(Recommended)),TCHAR('A'+Recommended));
                Hint=Action.IsEmpty() ? Key(K::Use)+TEXT("   Connect at a dark relay       ") : FString();
                Hint+=Key(K::Guide)+TEXT("   The Next Light");
                if(!Match.wagon) Hint+=TEXT("       Supplies at the wagon");
            }
            else
            {
                Task=Keys.Format(Copy.objective);
                if(Match.relayLane>=0 && Match.gates[Match.relayLane]<60)
                    Guide(10.f,(Match.relayLane-1)*6.f);
                else if(!Match.wagon)
                {
                    Task=TEXT("Collect the supplies left at the wagon.");
                    Guide(Wild::Well.x,Wild::Well.y);
                }
                else if(Match.core<100 && Match.wood>=2)
                {
                    Task=TEXT("Repair the beacon with two timber.");
                    Guide(0,0);
                }
            }
        }
        else if(Match.spawned<=3 && Match.relayLane>=0)
            Task=FString::Printf(TEXT("%s    /    Signal at gate %c"),*Outpost,TCHAR('A'+Match.relayLane));
    }
    if (Day && !Journey && Match.seed && !Match.wayline && Match.mail>=MailRun::Offered)
    {
        const bool OnRound=Match.mail>=MailRun::First && Match.mail<=MailRun::Return;
        const bool AtPost=Match.postNearby(Slot);
        if (Match.recall)
        {
            Title=TEXT("The watch has voted");
            Task=P.outside() ? TEXT("Returning along the gorge road.") : TEXT("Hold for the patrol. Dusk follows their return.");
            Hint=P.outside() ? TEXT("Running home    /    Look around freely") : TEXT("Night begins when everyone is back.");
            Action.Reset();
            bGuide=false;
        }
        else if (FieldAdvice::leadMail(Match,P,AtPost))
        {
            const int Step=OnRound || AtPost ? Match.mail : int(MailRun::Return);
            const auto Marker=MailRun::spot(Match.seed,Step);
            Title=Match.mail==MailRun::Delivered ? TEXT("The gorge road") : TEXT("The Last Pickup");
            Task=Match.mail==MailRun::Delivered ? TEXT("Follow the striped posts home.") : Inscription(MailRun::hint(Match.seed,Step));
            if (!Match.epilogue)
                Hint=Match.count()==1 ? Key(K::Ready)+TEXT("   Return for dusk     You'll run home before nightfall") :
                    Key(K::Ready)+(P.ready ? TEXT("   Withdraw vote") : TEXT("   Vote for dusk"))+
                    TEXT("       A majority brings the patrol home");
            if (P.ready) Title+=TEXT("   /   Voted");
            RouteDistance=Distance(Marker.x,Marker.y);
            const float Ahead=FMath::Clamp(Marker.x-P.x,-6.f,6.f);
            if (FMath::Abs(Marker.x-P.x)>6.5f)
            {
                const float WayX=P.x+Ahead;
                Guide(WayX,Road::center(WayX));
            }
            else Guide(Marker.x,Marker.y);
            if (AtPost) bGuide=false;
        }
        else if (Match.mail==MailRun::Offered && P.talked==Match.day && !P.ready && !Match.epilogue &&
                 Distance(3.f,-4.f)<3.6f)
        {
            Hint=TEXT("Optional    /    June's red postbox is at the gorge entrance.");
        }
    }

    if(Fishing)
    {
        bGuide=false;
        Title=TEXT("Ada's backwater");
        Locale=FString::Printf(TEXT("Angling   %d / 2      %s"),P.creel.rank,Match.grubs ? TEXT("Fresh grubs"):TEXT("Bare hook"));
        Task=TEXT("Stay at the rail. Walk away to let go.");
        Hint.Reset();
        Action.Reset();
    }
    else if(Day && Match.seed && P.creel.held())
    {
        Hint=TEXT("Fish packed       Bait a full gate or keep it for supper");
    }
    if(Day && Match.seed && !Match.wayline && Match.day==3 && Match.choice && !Match.epilogue &&
        !Match.recall && !P.ready && !P.outside() && !Fishing)
        Hint=Key(K::Ready)+(Match.count()>1 ? TEXT("   Vote for final night   /   Finish your letters before dusk.") :
            TEXT("   Final night     /     Finish Mercy errands before dusk."));
    if(Day && Match.epilogue && Match.relics==7 && !Match.choice && Match.count()>1 &&
        !P.outside() && !Fishing)
        Hint=Key(K::Slate)+TEXT("   Journal    /    Finish personal errands before the well vote.");
    if(!Journey && !P.ready && Match.atBed(Slot) && !Match.ripe)
    {
        // Keep the next gate in sight after harvest. Grubs and planting
        // still have their own action, hint and confirmation at the bed.
        Hint=Match.grubs ? TEXT("Gold   Protect gates       Blue   Restore light       Switch until dusk") :
            TEXT("Grubs give everyone longer to hook a fish today.");
        if(!bGateGuide)
        {
            bGuide=false;
            Task=Match.grubs ? TEXT("Choose one crop for tonight's watch.") : TEXT("Turn the soil for grubs and a planting choice.");
            if(Match.crop==KitchenGarden::Rush) Task=TEXT("Binding rush planted for tonight.");
            if(Match.crop==KitchenGarden::Mint) Task=TEXT("Lamp mint planted for tonight.");
        }
    }
    if(!Day && Match.crop!=KitchenGarden::Empty)
        Locale+=(Match.crop==KitchenGarden::Rush ? TEXT("   /   Rush   +1 gate armor") : TEXT("   /   Mint   +1 light/s"));
    const int32 Memory=FieldAdvice::revisit(Match,P);
    if(Memory>=0)
    {
        if(const char* Verb=FieldAdvice::replay(P,Memory))
            Action=Key(K::Use)+TEXT("   ")+Inscription(Verb);
        if(Day && !P.ready)
        {
            bGuide=false;
            Task=Inscription(FieldAdvice::railway(P.memories).c_str());
            if(JoSong::byStory(Memory) && P.song==JoSong::Asked)
                Hint=Inscription(JoSong::next(P.memories));
            else if(JoSong::byStory(Memory) && P.song==JoSong::Stranger && P.memories!=Mercy::All)
                Hint=TEXT("Ask Jo about the song at the kitchen behind Mira.");
        }
    }
    if(Match.yardActive() && P.armed() && !Fishing && !P.ready &&
       FMath::Abs(P.x-Oilskin::X)<1.2f && P.y<-.8f && P.y>Oilskin::Y)
    {
        // The rail log and the firing board share a strip of ground.
        // Give the log its prompt back as soon as the reader looks away.
        if(CoatHit || CoatAngle<13.f)
        {
            Action.Reset();
            Title=TEXT("Bram's shooting lane");
            Task=P.melee() ? TEXT("Step to the short board. Test your reach.") :
                TEXT("Try the hanging coat. Practice spends real ammunition.");
            Hint=BloodCost ?
                FString::Printf(TEXT("Direct damage only   /   Blood costs %d HP. No healing, XP or marks."),BloodCost) :
                FString(TEXT("Direct damage only    /    No XP or spell marks"));
            Hint+=TEXT("     ")+Key(K::Bench)+TEXT("   Armory");
            bGuide=false;
        }
    }
    const bool Minimal=Party.FieldDisplay()==1;
    const bool Compact=FieldAdvice::compact(Minimal,Focus,P.quest,Fishing,Match.recall);
    if(!Focus && !Compact)
    {
        Ribbon(0,21,421,91,Wash);
        // The brass stem that holds the orbits also marks elapsed night.
        namespace Paint=Watch::Inkwork;
        Paint::Sheet Dial(Unit,146);
        const Paint::P Pivot(48,51);
        Dial.halo(Pivot,28,Paint::alpha(Water,.14f));
        Dial.ring(Pivot,21,-90,360,1.3,DarkGold);
        const double Elapsed=Day || !Match.seed ? .50 : 1.-FMath::Clamp(Match.nightLeft/Match.duration(),0.f,1.f);
        Dial.ring(Pivot,21,Day?-180:-90,360*Elapsed,1.7,Lamp);
        for(int32 I=0;I<16;++I)
        {
            const double Rad=UE_TWO_PI*I/16;
            const Paint::P Axis(FMath::Cos(Rad),FMath::Sin(Rad));
            Dial.line(Pivot+Axis*22.5,Pivot+Axis*(I%4 ? 24.2:26.5),1.2,I%4 ? DarkGold:Gilt);
        }
        Dial.wash(25,80,371,1,DarkGold,Paint::alpha(Gilt,.09f));
        Dial.spark({31,96},4,Lamp);
        Dial.flush(Canvas);
        RealmMark(48,51,12);
        Caption(Title,84,41,24,310,WhiteInk);
        Caption(Locale,85,65,16,310,Lamp);
        Caption(Task,45,95,18,359,WhiteInk);
        if(bGuide && Day && !Busy && Distance(ToX,ToY)>2.12f)
        {
            const float DY=ToY-P.y, DX=ToX-P.x;
            const float Heading=FMath::RadiansToDegrees(FMath::Atan2(DY,DX));
            const float A=float(FRotator::NormalizeAxis(Heading-PC.GetControlRotation().Yaw));
            const float Offset=FMath::Clamp(A,-71.f,71.f)*1.63f;
            const float CX=Mid+Offset;
            const float Alpha=FMath::Min(1.f,FMath::Abs(A)*.035f);
            const float Sign=A>0 ? 1.f : -1.f;
            Slip(Mid-151,25,302,38,FLinearColor(.002f,.01f,.015f,.77f),DarkGold);
            for(int32 J=-9;J<=9;++J)
            {
                const float At=Mid+J*14.f;
                Stroke(At,30,At,J%3?33:37,J%3 ? DarkGold:Gilt,1.25f);
            }
            Stroke(Mid-135,27,Mid+135,27,Gilt,1);
            Diamond(CX,34,6,Ochre);
            Caption(FString::Printf(TEXT("%d m"),FMath::RoundToInt(RouteDistance>0 ? RouteDistance : Distance(ToX,ToY))),CX,51,16,83,WhiteInk,true);
            if(Alpha>.36f)
                for(float Side:{-1.f,1.f}) Stroke(CX+7*Sign,34+Side*5,CX+13*Sign,34,Ochre,1.6f);
        }
        if(!Journey)
        {
            const float X=W-307;
            const auto Guard=Match.core<=30 ? Rust : Ochre;
            const bool bPenny=Match.pennies[0] || Match.pennies[1] || Match.pennies[2];
            Ribbon(W-334,21,334,bPenny ? 99.f:90.f,Wash,true);
            Caption(FString::Printf(TEXT("Beacon   %d%%"),FMath::CeilToInt(Match.core)),X,44,19,113,WhiteInk);
            const FString Materials=Match.stores.iron ? FString::Printf(TEXT("%d wood  %d iron"),Match.wood,Match.stores.iron) :
                FString::Printf(TEXT("%d timber"),Match.wood);
            Caption(Materials,X+115,44,17,84,Ash);
            if(Match.wayline) Caption(FString::Printf(TEXT("%d / 3 relays"),Wayline::lit(Match.relays)),X+204,44,16,87,Lamp);
            else if(Match.seed) Caption(FString::Printf(TEXT("%d / 3 relics"),Match.recovered()),X+204,44,16,87,Lamp);
            Meter(X,60,278,Match.core*.01f,Guard);
            for(int32 I=0;I<3;++I)
            {
                const float SX=X+96*I;
                const int32 Health=Match.gates[I];
                const auto GateColor=Health>0 ? Water : Day ? Ash : Rust;
                if(Match.wayline && I==Match.relayLane) Diamond(SX+6,83,3.6f,Ochre);
                Caption(FString::Printf(TEXT("%c   %s"),TCHAR('A'+I),Health ? *FString::FromInt(Health) : TEXT("Open")),
                    SX+41,83,16,80,GateColor,true);
                const int32 Mark=Match.pennies[I], Family=Penny::school(Mark);
                Meter(SX,Mark?93:98,86,Health/120.f,GateColor);
                if(Family>=0)
                {
                    const bool Used=Penny::spent(Mark);
                    const auto Tone=Used?Ash:Pigment[Family];
                    Rune(Family,SX+8,106,6,Tone);
                    Caption(Used ? FString(School[Family])+TEXT(" spent") : FString(School[Family]),
                        SX+18,106,13,68,Tone);
                }
                if(Match.bait & (1<<I))
                {
                    // A tiny fish tag hangs from the far end of the gate gauge.
                    const auto At=SX+78;
                    Diamond(At,83,4.5f,Ochre);
                    Stroke(At+2,83,At+7,86,Ochre,1.6f);
                    Stroke(At+2,83,At+7,80,Ochre,1.6f);
                }
            }
            const bool NearPip=Distance(4.3f,-3.f)<(P.talked ? 5.0f:2.85f);
            const bool NeedLesson=Match.fox.owner==Slot && (Match.fox.points>0);
            if(!Copy.companion.empty() && !Busy && Day && (NearPip || NeedLesson))
            {
                const bool Training=Day && !Copy.training.empty();
                const float Place=W-194;
                Ribbon(W-395,125,395,Training ? 52 : 25,FLinearColor(.004f,.013f,.016f,.86f),true);
                Caption((Match.fox.owner>=0 ? Key(K::Bond)+TEXT("   ") : FString())+Keys.Format(Copy.companion),Place,138,17,343,Match.fox.bell ? Ochre : Water,true);
                if(Training) Caption(Inscription(Copy.training.c_str()),Place,162,16,329,WhiteInk,true);
            }
        }
    }
    else
    {
        if(!Journey)
        {
            // A small instrument for players who want room to see the world.
            // Retain the gates and dawn timer while aiming through a sight.
            const bool Clock=!Day && Match.seed;
            Ribbon(0,23,Clock ? 247.f : 177.f,35,Wash);
            Caption(FString::Printf(TEXT("Beacon   %d%%"),FMath::CeilToInt(Match.core)),21,40,17,107,Match.core<30 ? Rust:WhiteInk);
            for(int32 I=0;I<3;++I)
            {
                const float At=128.f+11.f*I;
                const int32 Strength=Match.gates[I];
                Block(At,34,6,14,DarkGold);
                Block(At,48-14.f*Strength/120.f,6,14.f*Strength/120.f,Water);
            }
            if(Clock)
            {
                const int32 Left=FMath::CeilToInt(Match.nightLeft);
                Caption(FString::Printf(TEXT("%02d:%02d"),Left/60,Left%60),173,40,19,56,Lamp);
            }
            if(Minimal && !Focus && Day && (P.quest || Match.epilogue || Match.mustLight() || P.ready))
            {
                Ribbon(0,62,410,33,Wash);
                Caption(Task,21,78,17,363,WhiteInk);
            }
        }
    }
    if(P.down>0) return;
    if(Match.count()>1) DrawRoster(PC,Match,Slot,false);

    const float X=65, Y=H-70;
    const bool Learned=P.rank>P.speed+P.power+1;
    if(Compact)
    {
        const float Shift=H-46;
        Ribbon(0,H-71,273,49,Wash);
        Caption(FString::Printf(TEXT("%d HP"),FMath::CeilToInt(P.hp)),24,Shift-7,19,66,Life);
        Meter(24,Shift+7,67,P.hp*.01f,Life);
        Rune(Spell.element,112,Shift,10,Tint);
        const bool Ready=(Song || P.magic.energy>=Spell.cost) && P.magic.cooldown<=0 && (!BloodCost || P.hp>BloodCost);
        Caption(P.magic.cooldown>0 ?
            FString::Printf(TEXT("%.1f s    /    %d"),P.magic.cooldown,P.magic.energy) :
            FString::Printf(TEXT("%s    %d"),*Inscription(Spell.name),P.magic.energy),
            131,Shift-7,17,120,Ready?WhiteInk:Rust);
        Meter(131,Shift+7,120,P.magic.energy*.01f,Tint);
        if(P.armed())
        {
            const auto Load=P.round && !P.melee() && P.charges>0 ? P.round : P.magic.energy>=Gear.energy ? Gear.element : 0;
            Ribbon(W-290,H-71,290,49,Wash,true);
            const FString Name=P.reload>0 ? FString::Printf(TEXT("Reload     %.1f s"),P.reload) :
                Answer::fitted(Match,Slot,P.weapon) ? TEXT("Ruth's Answer") : Inscription(Gear.name);
            const FString Count=P.melee() ? FString::Printf(TEXT("%.0f  dmg"),Gear.damage) :
                FString::Printf(TEXT("%02d / %02d"),P.ammo,P.capacity());
            const int32 Family=P.round && !P.melee() ? P.round : Load;
            const auto Shade=Pigment[Family];
            if(Load) Rune(Load,W-255,Shift,9,Shade);
            Caption(Name,W-237,Shift-7,17,122,WhiteInk);
            Caption(Count,W-66,Shift-3,22,88,!P.melee() && !P.ammo ? Rust:Shade,true);
            const float Progress=P.melee() ? 1.f-P.cooldown/P.shotDelay() :
                P.reload>0 ? 1.f-P.reload/P.reloadSeconds() : float(P.ammo)/P.capacity();
            Meter(W-237,Shift+8,211,Progress,Shade);
        }
    }
    else
    {
        Ribbon(0,H-124,322,103,Wash);
        {
            namespace Paint=Watch::Inkwork;
            Paint::Sheet Dial(Unit,146);
            const Paint::P At(X,Y);
            Dial.halo(At,46,Paint::alpha(Life,.17f));
            Dial.ring(At,31,-235,290,1.2,Paint::alpha(Life,.32f),36);
            Dial.ring(At,33,-235,290,1,Paint::alpha(DarkGold,.52f),36);
            Dial.flush(Canvas);
        }
        Arc(X,Y,41,-246,312,Gilt,1.6f);
        Arc(X,Y,37,-238,296,DarkGold,4);
        Arc(X,Y,37,-238,P.hp*2.96f,Life,4);
        for(int32 I=0;I<=10;++I)
        {
            const float Angle=(-238.f+I*29.6f)*UE_PI/180;
            const float U=FMath::Cos(Angle),V=FMath::Sin(Angle);
            Stroke(X+U*43,Y+V*43,X+U*(I%5?45.f:48.f),Y+V*(I%5?45.f:48.f),Gilt,1.5f);
        }
        Caption(FString::FromInt(FMath::CeilToInt(P.hp)),X,Y-4,24,51,WhiteInk,true);
        Caption(TEXT("HP"),X,Y+16,13,25,Ash,true);
        Diamond(X,Y+36,4,Learned ? Water:Gilt);
        if(Awake)
        {
            Rune(Spell.element,133,Y-28,12,Tint);
            Caption(Key(K::Cast)+TEXT("   ")+Inscription(Spell.name),155,Y-30,18,112,Tint);
            // Three stitches on a keeper's cuff match the book's practice marks.
            const int32 Marks=P.practice.marks[Spell.element];
            for(int32 Stitch=0;Stitch<SpellPractice::Needed;++Stitch)
            {
                const float X0=273+11.f*Stitch;
                Diamond(X0,Y-29,4.7f,Stitch<Marks ? Tint : Gilt);
                if(Stitch>=Marks) Diamond(X0,Y-29,3.0f,Wash);
            }
            Meter(122,Y-8,174,P.magic.energy*.01f,Tint);
            const auto Status=P.magic.ward>0 ?
                FString::Printf(TEXT("Ward   %.1f s"),P.magic.ward) : P.magic.cooldown>0 ?
                FString::Printf(TEXT("Recovering   %.1f s"),P.magic.cooldown) :
                Song ? FString::Printf(TEXT("%s   %d light   /   Song +%d"),School[Spell.element],P.magic.energy,Shortfall) :
                FString::Printf(TEXT("%s  %s    %d light    -%d"),*Key(K::NextSpell),School[Spell.element],P.magic.energy,Spell.cost);
            Caption(Status,122,Y+11,16,179,(Shortfall>0 && !Song) || (BloodCost && P.hp<=BloodCost) ? Rust : Song ? Water : WhiteInk);
            const int32 Primed=P.practice.ready;
            if(Primed>=0 && Primed<Resonance::Schools && !Focus)
            {
                const float Line=H-(BloodCost ? 168.f : 139.f);
                Ribbon(0,Line-13,306,27,Wash);
                Rune(Primed,42,Line,9,Pigment[Primed]);
                Caption(TEXT("Next hit    /    ")+Inscription(SpellPractice::Ledger[Primed].name),
                    63,Line,17,221,Pigment[Primed]);
            }
            if(BloodCost && !Focus)
            {
                Ribbon(0,H-152,235,27,Wash);
                Caption(FString::Printf(TEXT("Casting costs %d health"),BloodCost),30,H-139,16,185,Pigment[4]);
            }
        }
        else
        {
            Caption(TEXT("B R A C K E N"),122,Y-24,16,167,Gilt);
            Caption(TEXT("Ferry survivor"),122,Y+1,19,174,WhiteInk);
        }
        Caption(Keys.Format(Copy.skill),122,Y+33,15,181,Learned?Ochre:Ash);

        if(P.armed())
        {
            const float L=W-305;
            Ribbon(W-332,H-124,332,103,Wash,true);
            const bool Paid=!P.melee() && P.round && P.charges>0;
            const bool Coil=Answer::fitted(Match,Slot,P.weapon);
            const int32 Element=Paid ? P.round : P.magic.energy>=Gear.energy ? Gear.element:0;
            const auto C=Pigment[Element];
            Caption(Coil ? TEXT("Ruth's Answer") : Inscription(Gear.name),L,H-103,20,173,Coil?Ochre:WhiteInk);
            const FString Amount=P.melee() ? FString::Printf(TEXT("%.0f DMG"),Gear.damage) :
                FString::Printf(TEXT("%02d   /   %02d"),P.ammo,P.capacity());
            Caption(Amount,W-79,H-103,23,104,!P.melee() && !P.ammo ? Rust : C,true);
            if(P.melee()) Meter(L,H-85,273,1.f-P.cooldown/P.shotDelay(),C);
            else if(P.reload>0) Meter(L,H-85,273,1.f-P.reload/P.reloadSeconds(),C);
            else
            {
                const float Gap=273.f/P.capacity();
                for(int32 I=0;I<P.capacity();++I)
                    Block(L+I*Gap,H-85,Gap-2,5,I<P.ammo ? C : DarkGold);
            }
            if(P.reload>0)
                Caption(FString::Printf(TEXT("Reloading     %.1f s"),P.reload),L,H-63,16,235,C);
            else if(P.melee())
                Caption(FString::Printf(TEXT("%.1f m    /    up to %d %s    /    %s"),Gear.range,Gear.targets,
                    Gear.targets==1 ? TEXT("target") : TEXT("targets"),Element ? School[Element] : TEXT("Steel")),
                    L,H-63,16,277,C);
            else if(!Focus)
            {
                for(int32 I=0;I<4;++I)
                {
                    const auto Label=Key(K(int(K::Normal)+I))+TEXT("  ")+(I==0 && Gear.element ? TEXT("Base"):Loads[I]);
                    Caption(Label,L+I*50,H-63,15,47,P.round==I?Pigment[I]:Ash);
                }
                Caption(FString::Printf(TEXT("%d %s"),P.charges,P.charges==1 ? TEXT("charge") : TEXT("charges")),
                    W-105,H-63,15,78,Water);
            }
            else Caption(Element ? School[Element] : Loads[0],L,H-63,15,116,C);
            const bool HasCost=Paid || Gear.element;
            Caption(Key(K::Swap)+TEXT("   ")+Inscription(Arsenal::get(P.other).name),L,H-39,16,HasCost?145:233,P.switching>0?Ochre:Ash);
            if(HasCost)
            {
                const FString Cost=Paid ? FString::Printf(TEXT("%s   1 charge"),Loads[Element]) :
                    Element ? FString::Printf(TEXT("%s   %d light"),Loads[Element],Gear.energy) :
                    P.melee() ? TEXT("Plain steel") : TEXT("Plain FMJ");
                Caption(Cost,W-149,H-39,15,118,Element?C:Ash);
            }
        }
    }

    if(const int32 Lane=Match.pennyGate(Slot); Lane>=0 && !Journey && !Busy)
    {
        if(FieldAdvice::shortForReinforcement(Match,Lane))
            Action=TEXT("Need 2 timber or 1 iron to reinforce");
        const int32 Family=Penny::school(Match.pennies[Lane]);
        if(Family>=0) Hint=FString::Printf(TEXT("Gate %c   /   %s penny for tonight    ·    Bait goes first"),
            TCHAR('A'+Lane),School[Family]);
        else if(FieldAdvice::canTeachPenny(P))
            Hint=Key(K::Arts)+TEXT("   Spellbook    /    Hang a trained school's penny for 2 charges");
    }
    if(Day && !Hint.IsEmpty() && !Focus && !Compact)
    {
        Slip(Mid-278,H-55,556,34,FLinearColor(.006f,.015f,.019f,.92f),DarkGold);
        if(bTownKeys && Hint==TownKeys)
        {
            // Keep each keycap the same width even after rebinding. The
            // words can never cover the next control or touch the gun.
            const K Buttons[]={K::Ready,K::Bench,K::Slate,K::Arts,K::Guide};
            const TCHAR* Labels[]={P.ready ? TEXT("Unready") : TEXT("Ready up"),TEXT("Armory"),TEXT("Slate"),TEXT("Spellbook"),TEXT("Guide")};
            constexpr float Starts[]={-257,-151,-46,47,171,262};
            for(int32 I=0;I<5;++I)
            {
                const float A=Mid+Starts[I];
                const float Len=Starts[I+1]-Starts[I];
                const bool First=I==0;
                Block(A,H-49,27,22,First ? Ochre : FLinearColor(.041f,.082f,.087f));
                Block(A,H-28,27,1,First ? Gilt : DarkGold);
                Caption(Key(Buttons[I]),A+13.5f,H-38,16,24,First ? Wash : Water,true);
                Caption(Labels[I],A+34,H-38,16,Len-42,First ? Ochre:WhiteInk);
            }
        }
        else Caption(Hint,Mid,H-38,16,519,WhiteInk,true);
    }
    if(Day && Match.seed && !P.slate.upgrades &&
        FieldSlate::atBeacon(P.x,P.y) && !Copy.prompt.empty() && Copy.prompt.front()=='M')
        Action=Key(K::Slate)+(P.charges<2 ? TEXT("   Journal    /    Free to read") :
            TEXT("   Optional Slate    /    2 charges per part"));
    if(!CoatHit && !Action.IsEmpty() && !Busy)
    {
        const float Base=Day && !Compact ? H-86:H-55;
        Slip(Mid-226,Base-22,452,44,Wash,Gilt);
        Diamond(Mid-211,Base,5,Gilt);
        Diamond(Mid+211,Base,5,Gilt);
        Caption(Action,Mid,Base,19,399,Ochre,true,true);
    }
    // The daytime welcome belongs at the beacon. A late join during
    // combat can put a keeper behind cover away from the starting line.
    const float SpawnY=((Slot+1)/2)*(Slot%2 ? 1.1f:-1.1f);
    const bool Online=Party.IsGuest() || Party.IsHosting() || Match.count()>1;
    const bool Reinforcement=FieldAdvice::firstFight(Match,Slot,Online,Busy,FirstBattle);
    const bool Arrival=Day && Match.seed && Online &&
        !Match.epilogue && !P.quest && !P.ready && !P.talked && !P.shots && !P.casts && !P.kills &&
        !P.letters && !P.memories && !Busy && Copy.notice.empty() &&
        Distance(1.7f,SpawnY)<2.f;
    if(Fishing)
    {
        // Reel dial and float use the same server time as the actual
        // catch. Keep the middle of the view clear to follow the cork.
        const auto G=Creel::gauge(P.creel,Match.fishing(Slot));
        const auto Trim=G.bite ? Water:Ochre;
        const float Left=Mid-207, Base=H-144;
        Slip(Mid-272,Base-62,544,118,FLinearColor(.003f,.012f,.013f,.92f),Gilt);
        Stroke(Mid-224,Base-61,Mid-105,Base-61,DarkGold);
        Stroke(Mid+105,Base-61,Mid+224,Base-61,DarkGold);
        Caption(Inscription(G.label),Mid,Base-36,22,453,G.bite?Water:WhiteInk,true);
        const float Pointer=Left+414.f*G.progress;
        if(G.reel)
        {
            const float Lo=Left+G.low*414.f, Hi=Left+G.high*414.f;
            Block(Left,Base-5,414,10,FLinearColor(.041f,.105f,.107f,.94f));
            Block(Lo,Base-6,Hi-Lo,12,Trim);
            for(int32 I=1;I<24;++I)
                Stroke(Left+I*17.25f,Base-4,Left+I*17.25f,Base+(I%6 ? -1:4),Wash,1.35f);
            for(float At:{Lo,Hi}) Stroke(At,Base-10,At,Base+10,Trim,2);
            const float Sign=G.reverse ? -1.f:1.f;
            const float Start=Mid-228.f*Sign;
            Stroke(Start-Sign*8,Base-6,Start,Base,Gilt,2);
            Stroke(Start-Sign*8,Base+6,Start,Base,Gilt,2);
            Stroke(Pointer,Base-14,Pointer,Base+14,WhiteInk,2.4f);
            Diamond(Pointer,Base,6,WhiteInk);
            Diamond(Pointer,Base,3,Wash);
        }
        else
        {
            const float FloatY=Base-10+G.dip*21;
            for(int I=-1;I<2;++I)
            {
                const float R=22+I*5;
                Stroke(Mid-98+I*3,Base+I*3,Mid-R,Base+I*3,DarkGold,1.f);
                Stroke(Mid+R,Base+I*3,Mid+98-I*3,Base+I*3,DarkGold,1.f);
            }
            Block(Mid-1,FloatY-9,2,16,Ash);
            Diamond(Mid,FloatY-1,6,G.bite ? Water:Rust);
            Block(Mid-5,FloatY,10,3,WhiteInk);
            Stroke(Mid-167,Base+1,Mid+167,Base+1,Water,1.6f);
            if(G.bite) Stroke(Mid-17,Base+6,Mid+17,Base+6,Water,1.5f);
        }
        Caption(Key(K::Use)+TEXT("   ")+Inscription(G.action)+(G.bite ? TEXT("   now") : TEXT("   when ready")),
            Mid,Base+35,19,329,Trim,true);
    }
    else if(CoatHit && !Copy.notice.empty())
    {
        // A personal range receipt. No target outlines or aiming points.
        const float Base=H-94;
        Slip(Mid-288,Base-28,576,55,FLinearColor(.005f,.014f,.016f,.96f),Gilt);
        Diamond(Mid-271,Base,5,Water);
        Diamond(Mid+271,Base,5,Water);
        Caption(Inscription(Copy.notice.c_str()),Mid,Base,19,518,WhiteInk,true,true);
    }
    else if(Reinforcement && !Minimal && Copy.notice.empty())
    {
        const float Base=H-153;
        Slip(Mid-304,Base-36,608,72,FLinearColor(.004f,.012f,.014f,.93f),DarkGold);
        Diamond(Mid,Base-36,4,Ochre);
        Caption(Key(K::Aim)+TEXT("   Aim      ")+Key(K::Shoot)+TEXT("   Fire      ")+
            Key(K::Cast)+TEXT("   ")+Inscription(Spell.name),Mid,Base-13,19,563,WhiteInk,true);
        Caption(TEXT("Help finish a foe or ward a friend. Assists earn XP at dawn."),
            Mid,Base+13,17,557,Water,true);
    }
    else if(Arrival && !Minimal)
    {
        const float Base=H-154;
        Slip(Mid-304,Base-39,608,78,FLinearColor(.004f,.012f,.014f,.92f),DarkGold);
        Diamond(Mid,Base-39,4,Water);
        Caption(Match.wayline ? TEXT("Ask Mira for charges. Find a relay before dusk.") :
            TEXT("Find Mira for charges. Try the practice coat by gate A."),
            Mid,Base-14,18,563,WhiteInk,true);
        Caption(Match.wayline ? TEXT("A relay calls prowlers to its gate. Build there first.") :
            TEXT("Relics help everyone. Letters and spell training are yours."),
            Mid,Base+14,17,557,Water,true);
    }
    else if(!Focus && P.reload<=0 && !P.sprinting && !Copy.notice.empty())
    {
        const float Base=Day ? H-159 : H-139;
        Slip(Mid-308,Base-31,616,62,FLinearColor(.004f,.012f,.014f,.90f),DarkGold);
        Stroke(Mid-288,Base-31,Mid-91,Base-31,DarkGold,1.4f);
        Stroke(Mid+91,Base-31,Mid+288,Base-31,DarkGold,1.4f);
        Diamond(Mid,Base-31,4,Water);
        Caption(Inscription(Copy.notice.c_str()),Mid,Base,19,561,WhiteInk,true,true);
    }
    if(!Journey && !Fishing && Match.seed && P.slate.has(FieldSlate::Detector) && !Busy)
    {
        const float Strength=P.slate.signal(P.x,P.y,Match.map,Match.fieldMask());
        if(Strength>.01f)
        {
            Ribbon(0,120,210,36,Wash);
            Caption(Match.wayline ? TEXT("Relay") : TEXT("Relic"),39,138,16,52,Water);
            for(int32 I=0;I<10;++I)
            {
                const int32 Size=4+I*2;
                const bool Hot=I<Strength*10;
                const float A=Hot?.75f+.19f*FMath::Cos(Match.clock*(6.f+10.f*Strength)-I*.27f):.32f;
                Block(99+7*I,138-Size*.5f,3,Size,FLinearColor(.23f,.94f,.81f,A));
            }
        }
    }
}
