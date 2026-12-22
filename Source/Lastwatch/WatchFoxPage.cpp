#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "FoxTraining.h"
#include "LastBoot.h"
#include "Engine/Canvas.h"
#include "Engine/EngineTypes.h"

namespace FoxPage
{
    struct FRegion
    {
        float X,Y,A,B;
        bool Has(float U,float V) const { return U>=X && U<X+A && V>=Y && V<Y+B; }
    };

    constexpr FRegion Region(int32 Id)
    {
        switch (Id)
        {
        case 0: return {83,420,263,45};
        case 1: return {392,420,391,45};
        case 2: return {805,420,391,45};
        case 3: return {907,636,289,39};
        case 4: return {392,550,391,55};
        case 5: return {805,550,391,55};
        case 100: return {1090,51,118,44};
        default: return {};
        }
    }

    const FLinearColor Ink(.006f,.012f,.013f,.988f),Pine(.014f,.034f,.035f),Edge(.06f,.113f,.11f);
    const FLinearColor DarkGold(.35f,.18f,.056f),Gold(1.f,.641f,.214f),Ivory(.988f,.872f,.697f);
    const FLinearColor Pool(.145f,.773f,.653f),Quiet(.552f,.68f,.633f),Dim(.32f,.417f,.396f);

    // Cut-paper portrait. All facets go through one canvas submission.
    // A torn ear and a pale brow distinguish the two halves of the face.
    void Portrait(UCanvas& Sheet,float CX,float CY,float Scale,bool Bell)
    {
        TArray<FCanvasUVTri> Cuts;
        Cuts.Reserve(72);
        const FLinearColor Soot(.015f,.01f,.021f),Rust(.385f,.054f,.012f),Ginger(.91f,.175f,.024f);
        const FLinearColor Flame(.99f,.342f,.051f),Clay(.58f,.125f,.023f),Biscuit(.766f,.515f,.308f);
        const FLinearColor Shadow(.185f,.029f,.016f),Ribbon(.012f,.242f,.192f);
        const auto Point=[&](float X,float Y){return FVector2D((CX+X)*Scale,(CY+Y)*Scale);};
        for (float Side : {-1.f,1.f})
        {
            const auto Cut=[&](float U,float V,float A,float B,float D,float E,FLinearColor Pigment)
            {
                auto& Piece=Cuts.AddDefaulted_GetRef();
                Piece.V0_Pos=Point(Side*U,V);
                Piece.V1_Pos=Point(Side*A,B);
                Piece.V2_Pos=Point(Side*D,E);
                Piece.V0_Color=Piece.V1_Color=Piece.V2_Color=Pigment;
                Piece.V0_UV=Piece.V1_UV=Piece.V2_UV=FVector2D::ZeroVector;
            };
            const bool Lit=Side<0;
            const FLinearColor Orange=Lit ? Flame : Ginger;
            const FLinearColor Cream=Lit ? Ivory : Biscuit;
            // Ruff, collar and the base of each ear.
            Cut(0,6,43,17,51,61,Lit ? Ginger : Rust);
            Cut(0,5,51,61,0,86,Lit ? Biscuit : Clay);
            Cut(0,8,35,26,0,82,Cream);
            Cut(0,47,39,29,39,42,Ribbon);
            Cut(0,47,39,42,0,61,Lit ? Pool : Ribbon);
            Cut(14,-34,61,-88,54,-9,Soot);
            Cut(16,-34,58,-77,54,-9,Lit ? Ginger : Rust);
            Cut(25,-32,54,-68,49,-18,Shadow);
            Cut(34,-26,49,-52,46,-12,Lit ? Biscuit : Clay);
            if (!Lit) Cut(59,-68,51,-63,59,-60,Pine);
            // Head, cheek tufts, muzzle.
            Cut(0,-51,45,-34,0,38,Orange);
            Cut(0,-51,28,-28,0,-12,Lit ? Gold : Flame);
            Cut(45,-34,71,5,0,38,Lit ? Ginger : Rust);
            Cut(45,-34,65,-10,38,-11,Orange);
            Cut(22,3,77,6,0,48,Cream);
            Cut(33,3,69,-4,51,11,Cream);
            Cut(28,12,59,25,0,48,Lit ? Ivory : Cream);
            Cut(0,-21,25,8,0,33,Orange);
            Cut(0,8,21,33,0,47,Ivory);
            Cut(0,38,12,39,0,44,Soot);
            Cut(0,26,13,27,0,39,Soot);
            // Eye with an angular dark lid and a catchlight.
            Cut(12,-6,43,-17,25,5,Soot);
            Cut(17,-5,36,-11,25,1,Gold);
            Cut(23,-7,29,-9,26,1,Soot);
            Cut(20,-7,24,-8,22,-4,Ivory);
            Cut(16,-15,41,-25,22,-19,Lit ? Ivory : Flame);
            if (Bell)
            {
                Cut(0,53,12,63,0,80,DarkGold);
                Cut(0,53,11,62,0,72,Lit ? Ivory : Gold);
                Cut(0,63,16,73,0,74,Lit ? Gold : DarkGold);
                Cut(0,67,3,69,0,76,Soot);
            }
        }
        Sheet.K2_DrawTriangle(nullptr,MoveTemp(Cuts));
    }
}

int32 AWatchHUD::FoxHover(AWatchController& PC) const
{
    float X=0,Y=0;
    if (Unit<=0 || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X=X/Unit-(W-1280)*.5f;
    Y=Y/Unit-(H-720)*.5f;
    const auto* Party=PC.GetGameInstance<UWatchParty>();
    const bool Story=Party && Party->bPipStory;
    for (int32 Id : {3,100}) if(FoxPage::Region(Id).Has(X,Y)) return Id;
    for(int32 Id=Story ? 4:0;Id<(Story ? 6:3);++Id)
        if (FoxPage::Region(Id).Has(X,Y)) return Id;
    return INDEX_NONE;
}

void AWatchHUD::DrawFox(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot)
{
    using namespace FoxPage;
    namespace Training=Watch::FoxTraining;
    namespace Boot=Watch::LastBoot;
    if (!Canvas || Slot<0 || Slot>=Watch::PlayerCount) return;
    const auto& Keeper=Match.players[Slot];
    const auto& Fox=Match.fox;
    const auto Effects=Training::skills(Fox);
    const bool Story=Party.bPipStory && Match.seed;
    const bool Mine=Fox.owner==Slot,Free=Fox.owner<0;
    const bool Day=Match.phase==Watch::Phase::Day;
    const bool Present=Day && Keeper.active && Keeper.hp>0 && !Keeper.onRoad();
    const bool Near=FMath::Square(Keeper.x-4.3f)+FMath::Square(Keeper.y+3.f)<=2.45f*2.45f;
    const bool Eligible=Present && Free && Near && Keeper.talked;
    // The crossing carries every learned and banked point. Only nights
    // one and two of each settlement can add a point, up to three total.
    const int32 Saved=Effects.rank+Fox.points;
    const bool OutpostAhead=Match.seed && !Match.wayline;
    const int32 DawnsHere=FMath::Max(0,3-Match.day-(Free && !Day ? 1 : 0));
    const int32 Reachable=FMath::Min(Training::RankCap,FMath::Max(Saved,1)+DawnsHere+(OutpostAhead ? 2 : 0));
    const int32 Hover=FoxHover(PC);
    const float OX=(W-1280)*.5f,OY=(H-720)*.5f;
    const auto Say=[&](const FString& Text,float X,float Y,float Height,float Span,FLinearColor Color,bool Middle=false,bool Wrap=false)
    { Caption(Text,OX+X,OY+Y,Height,Span,Color,Middle,Wrap); };
    const auto Fill=[&](float X,float Y,float A,float B,FLinearColor Color){ Block(OX+X,OY+Y,A,B,Color); };
    const auto Button=[&](int32 Id,const FString& Text,bool Enabled,FLinearColor Accent)
    {
        const FoxPage::FRegion Box=FoxPage::Region(Id);
        const bool Hot=Hover==Id && Enabled;
        const FLinearColor Tint=Hot ? Ivory : Enabled ? Accent : Dim;
        Fill(Box.X,Box.Y,Box.A,Box.B,Hot ? Edge : Pine);
        Fill(Box.X,Box.Y,Enabled ? 4 : 1,Box.B,Tint);
        Fill(Box.X+Box.A-24,Box.Y+Box.B-1,24,1,Tint);
        Say(Text,Box.X+Box.A*.5f,Box.Y+Box.B*.5f,19,Box.A-20,Enabled ? Tint : Quiet,true);
    };
    const auto Key=[&](EWatchKey Id){return Party.Keys.Short(Id);};
    Block(0,0,W,H,FLinearColor(.004f,.007f,.006f,.73f));
    Fill(47,35,1186,650,Ink);
    Fill(50,38,1180,1,DarkGold);
    Fill(50,681,1180,1,DarkGold);
    Fill(52,104,1176,1,Edge);
    Fill(79,628,1120,1,Edge);
    Fill(367,125,1,483,Edge);
    RealmMark(OX+99,OY+73,17);
    Say(Story ? TEXT("PIP    /    THE BLUE WOOL") : TEXT("PIP    /    COMPANION TRAINING"),139,73,31,560,Ivory);
    Say(FString::Printf(TEXT("%s %d      ·      %d %s UNSPENT"),Day ? TEXT("DAY") : TEXT("NIGHT"),Match.worldDay(),Fox.points,Fox.points==1 ? TEXT("POINT") : TEXT("POINTS")),
        735,74,20,329,Fox.points ? Gold : Quiet);
    Button(100,TEXT("Esc   Close"),true,Ivory);

    // The three diamonds distinguish learned, banked and future ranks.
    Arc(OX+215,OY+234,106,0,360,Edge,1);
    Arc(OX+215,OY+234,101,200,140,DarkGold);
    Arc(OX+215,OY+234,101,20,140,DarkGold);
    Portrait(*Canvas,OX+215,OY+234,Unit,Fox.bell);
    for (int32 Side : {-1,1}) Diamond(OX+215+Side*104,OY+234,6,Gold);
    if(Match.seed)
        Button(3,FWatchKeys::ShortName(Party.Keys.PipTrailKey())+(Story ? TEXT("    Training") :
            Keeper.boot>=Boot::Sole ? TEXT("    Bram's story") : TEXT("    Pip's trail")),true,Pool);
    if(Story)
    {
        const int32 Stage=Keeper.boot;
        const bool First=Boot::seen(Stage,Boot::Patterns),Second=Boot::seen(Stage,Boot::Beam);
        const bool Fit=Boot::canFit(Match,Keeper),Finished=Stage>=Boot::Sole;
        const bool Ready=Boot::trained(Match);
        const FLinearColor Blue(.11f,.48f,.95f),Paper(.80f,.646f,.397f),Walnut(.09f,.038f,.012f);
        Say(FString::Printf(TEXT("%d  /  2   finds"),int32(First)+int32(Second)),215,370,25,240,Ivory,true);
        for(int32 Row=0;Row<2;++Row)
        {
            const float Y=417.f+Row*48;
            const bool Found=Row ? Second:First;
            Fill(83,Y-19,264,38,Found?Edge:Pine);
            Diamond(OX+106,OY+Y,6,Found?Pool:Dim);
            Say(Row ? TEXT("The broken beam") : TEXT("The boot rack"),126,Y,19,218,Found?Ivory:Quiet);
        }
        Say(Finished ? TEXT("YOUR FITTING"):TEXT("PIP'S TRAIL"),215,521,17,243,Gold,true);
        const FString Hint=Finished ? (Stage==Boot::Sole ? TEXT("Quiet soles"):TEXT("Rescue splint")) :
            Match.wayline ? TEXT("This trail ended when the watch left Mercy.") :
            !Ready ? (Mine ? TEXT("Teach Pip Guard or Scout to start.") : TEXT("Pip needs his first lesson.")) :
            !Day ? TEXT("Return to the trail by daylight.") :
            Fit ? TEXT("Bram saved a strip of willow for you.") :
            FString(UTF8_TO_TCHAR(Boot::hint(Stage)));
        Say(Hint,215,568,18,257,Finished ? Pool:Ivory,true,true);
        Say(TEXT("A left boot every spring"),394,143,32,695,Ivory);
        for(int32 Row=0;Row<2;++Row)
        {
            const float X=392.f+Row*413;
            const bool Found=Row ? Second:First;
            Fill(X,186,391,154,Found?Paper:Pine);
            Fill(X,186,4,154,Found?Blue:Edge);
            for(int32 Stitch=0;Stitch<22;++Stitch)
                Fill(X+13+Stitch*17,194,10,2,Found ? Blue:Edge);
            Say(Row ? TEXT("02     Beyond gate A"):TEXT("01     Near the backwater"),X+17,218,20,357,Found?Walnut:Quiet);
            if(Found)
            {
                Say(Row ? TEXT("A child's boot, pinned under a beam of willow. Blue wool in the lining.") :
                    TEXT("Pip dug out twenty patterns for left soles. The first fits in your palm."),
                    X+17,259,18,355,Walnut,false,true);
                Say(Row ? TEXT("The wood is warm. A green bud opens under your thumb.") :
                    TEXT("On the last, a pencilled note in a different hand. 'Still growing.'"),
                    X+17,303,18,355,Walnut,false,true);
            }
            else
                Say(Match.wayline ? TEXT("You left this page blank in Mercy.") : Row ?
                    TEXT("Look for blue wool past the luggage at the far end of the valley.") :
                    TEXT("Walk along the fence near the fishing float. Look for a boot rack."),
                    X+17,280,18,355,Ivory,false,true);
        }
        if(Fit || Finished)
        {
            Say(TEXT("BRAM     /     TWENTY SPRINGS SINCE THE CONJUNCTION"),395,368,18,770,Gold);
            Say(TEXT("'That was my boot. A beam from Orra came through the roof. I lost my leg. Mum carved my first foot from the same wood.'"),
                395,409,21,783,Ivory,false,true);
            Say(TEXT("I asked her, 'Will it grow back?'  She said, 'No, love. But you will.'"),395,460,21,790,Ivory);
            if(Fit)
            {
                Say(TEXT("Enemies hear walking at 4 m, down from 7. Sprinting stays loud."),394,514,17,378,Quiet,false,true);
                Say(TEXT("You and allies within 4 m get up a second sooner. Solid gates block help."),807,514,17,378,Quiet,false,true);
                Button(4,FWatchKeys::ShortName(Party.Keys.PipChoiceKey(false))+TEXT("    Fit quiet soles"),true,Pool);
                Button(5,FWatchKeys::ShortName(Party.Keys.PipChoiceKey(true))+TEXT("    Fit rescue splint"),true,Gold);
            }
            else
            {
                Fill(392,492,804,110,Edge);
                Say(Stage==Boot::Sole ? TEXT("Bram stands back. 'Go on. See if you can sneak up on Pip.'") :
                    TEXT("Bram knots the blue wool. 'Mum taught me that. One hand can undo it.'"),411,524,20,762,Ivory);
                Say(FString(UTF8_TO_TCHAR(Boot::hint(Stage))),411,567,18,762,Pool,false,true);
            }
        }
        else
        {
            Say(Stage==Boot::Both ? TEXT("A familiar stitch") : TEXT("A thread caught on a collar"),395,393,25,750,Gold);
            Say(Match.wayline ? TEXT("The watch left Mercy before you could ask Bram. Pip still has a scrap of blue wool caught under his collar.") :
                Stage==Boot::Both ?
                TEXT("Both scraps match the cuff on Bram's work shirt. The sawmill is just outside gate C. Look for his order board.") :
                TEXT("Pip has been coming back with scraps of blue wool. The smell of willow clings to them, even after a night in the rain."),
                395,452,22,779,Ivory,false,true);
            if(!Match.wayline)
                Say(Key(EWatchKey::Use)+TEXT("    Inspect both places by day. Every keeper can find the trail."),
                    395,550,20,779,Pool,false,true);
        }
        Say(Fit ? TEXT("Choose one fitting for this run. Esc leaves the choice open.") :
            Finished ? TEXT("Bram made this for you. You keep it until the run ends.") :
            Match.wayline ? TEXT("Your own discoveries travel with you.") :
            TEXT("Find both scraps, then open Pip's trail by Bram's board."),80,655,18,795,Ivory);
        return;
    }
    Say(FString::Printf(TEXT("Rank %d of 3"),Effects.rank),215,362,25,230,Ivory,true);
    for (int32 I=0;I<3;++I)
    {
        const float X=185.f+30*I;
        const bool Earned=I<Effects.rank;
        Diamond(OX+X,OY+394,8,Earned ? Pool : I<Effects.rank+Fox.points ? Gold : Edge);
        if (Earned) Fill(X-2,392,4,4,Pool);
    }
    FString Bond;
    if (Mine) Bond=TEXT("Bonded to you");
    else if (!Free) Bond=FString::Printf(TEXT("Bonded to player %d"),Fox.owner+1);
    else if (!Present) Bond=TEXT("Visit Pip by day");
    else if (!Keeper.talked) Bond=TEXT("Talk to Mira first");
    else if (!Near) Bond=TEXT("Find Pip beside Mira");
    else Bond=Key(EWatchKey::Bond)+TEXT("    Bond with Pip");
    Button(0,Bond,Eligible,Gold);
    Say(TEXT("HOW TO TRAIN"),215,500,18,240,Gold,true);
    Say(TEXT("The first bond earns a point."),215,530,18,263,Ivory,true);
    Say(Match.seed ? TEXT("Stay bonded for a point after nights 1, 2, 4 and 5, up to three total.") :
        TEXT("Stay bonded for a point after nights 1 and 2."),
        215,567,17,263,Quiet,true,true);
    Say(Saved==Training::RankCap ? TEXT("All three points earned.") :
        Reachable==3 ? (Match.seed ? TEXT("Points carry to the outpost.") : TEXT("Spend up to three points in all.")) :
        Reachable==2 ? TEXT("Two points possible this watch.") :
        TEXT("One point possible this watch."),215,605,17,263,Reachable==3 ? Quiet : Gold,true);

    for (int32 Branch=0;Branch<2;++Branch)
    {
        const bool Guard=Branch==0;
        const float X=Guard ? 392.f : 805.f;
        const int32 Learned=Guard ? Fox.guard : Fox.scout;
        const int32 Other=Guard ? Fox.scout : Fox.guard;
        const bool Final=Learned==2 && Other==1;
        const FLinearColor Accent=Guard ? Gold : Pool;
        const FString Label=Guard ? TEXT("Guard") : TEXT("Scout");
        Say(Label,X+5,141,29,230,Accent);
        Say(FString::Printf(TEXT("%d  /  2"),Learned),X+345,141,20,75,Quiet,true);
        Fill(X,165,391,1,Edge);
        for (int32 Tier=1;Tier<=3;++Tier)
        {
            const float Y=192.f+79*(Tier-1);
            const bool Known=Tier==3 ? Final : Learned>=Tier;
            const bool OtherPath=Tier>1 && Other==2;
            const bool TooLate=Tier==3 ? Reachable<3 : Tier+Other>Reachable;
            const bool Sealed=OtherPath || TooLate;
            const bool Next=Tier==Learned+1 && Tier<3 && !Sealed && Fox.points && Mine && Present;
            const FLinearColor Marker=Known ? Accent : Next ? Ivory : Sealed ? Edge : Dim;
            if (Tier<3) Fill(X+18,Y+13,1,53,Known ? Accent : Edge);
            Diamond(OX+X+18,OY+Y,9,Marker);
            if (Known) Fill(X+15,Y-3,6,6,Accent);
            const TCHAR* Name;
            const TCHAR* Hint;
            if (Tier==1)
            {
                Name=Guard ? TEXT("I   /   Close watch") : TEXT("I   /   Forager");
                Hint=Guard ? TEXT("Block 3 damage per beacon strike.") : TEXT("Bring the keeper 4 charges at dusk.");
            }
            else if (Tier==2)
            {
                Name=Guard ? TEXT("II   /   Gatekeeper") : TEXT("II   /   Retriever");
                Hint=Guard ? TEXT("Raise protection to 6 per beacon hit and 2 per gate hit.") :
                    TEXT("Raise dusk supplies to 8. Gain 1 charge per weak-point kill.");
            }
            else
            {
                Name=Guard ? TEXT("Holdfast") : TEXT("Quickstep");
                Hint=Guard ? TEXT("Chill gate attackers for half a second on contact.") :
                    TEXT("Gain 8 light per weak-point kill.");
            }
            Say(Name,X+42,Y,21,206,Sealed ? Dim : Known ? Accent : Ivory);
            const TCHAR* Tag=Known ? TEXT("Learned") : OtherPath ? TEXT("Other path") : TooLate ? TEXT("Too few dawns") : Next ? TEXT("Available") :
                Tier==3 ? (Guard ? TEXT("Guard II + Scout I") : TEXT("Scout II + Guard I")) :
                Tier==2 && !Learned ? (Guard ? TEXT("Guard I needed") : TEXT("Scout I needed")) : TEXT("1 point");
            Say(Tag,X+320,Y,15,140,Known || Next ? Accent : Quiet,true);
            Say(Hint,X+42,Y+32,17,342,Sealed ? Dim : Quiet,false,true);
        }
        const bool Enabled=Present && Training::canSpend(Fox,Slot,Guard);
        FString Command;
        if (Enabled) Command=Key(Guard ? EWatchKey::Guard : EWatchKey::Scout)+TEXT("    Train ")+Label+
            (Learned ? TEXT(" II") : TEXT(" I"))+TEXT("    /    1 point");
        else if (Learned==2) Command=Label+TEXT(" fully trained");
        else if (!Mine) Command=Free ? TEXT("Bond with Pip first") : TEXT("Only Pip's keeper can train");
        else if (!Present) Command=TEXT("Train in town by day");
        else if (Effects.rank==3) Command=Guard ? TEXT("Scout II chosen") : TEXT("Guard II chosen");
        else if (Match.day>=3) Command=OutpostAhead ? TEXT("Next point after night 4") : TEXT("No more points this watch");
        else Command=TEXT("Next point at dawn");
        Button(1+Branch,Command,Enabled,Accent);
    }

    Fill(392,484,804,1,Edge);
    Fill(392,553,804,1,Edge);
    const char* Direction=Training::scent(Match,Slot);
    const bool Trail=Fox.guard>0 && Fox.scout>0;
    Say(TEXT("Trail Nose"),398,507,22,163,Trail ? Pool : Ivory);
    Say(TEXT("Guard I + Scout I"),398,533,16,163,Quiet);
    FString Tip;
    if (!Match.seed) Tip=TEXT("The relic trail is available in seeded valleys.");
    else if (Match.fieldMask()==7) Tip=Match.wayline ? TEXT("All three relays are lit.") : TEXT("All three well relics are home.");
    else if (Direction)
    {
        Tip=FString(UTF8_TO_TCHAR(Direction));
        Tip+=Keeper.slate.has(Watch::FieldSlate::Detector) ? TEXT("    /    Follow the coil as its signal grows.") :
            TEXT("    /    Fit the Slate's signal coil at the beacon for a closer search.");
    }
    else if (!Trail && (Reachable<2 || Reachable<=FMath::Max(Fox.guard,Fox.scout)))
        Tip=TEXT("Pip cannot learn both skills this late in the watch.");
    else Tip=Match.wayline ? TEXT("By day, Pip points his keeper toward an unlit relay within 10 m.") :
        TEXT("By day, Pip points his keeper toward a missing well relic within 10 m.");
    Say(Tip,579,519,19,614,Direction ? Pool : Quiet,false,true);
    Say(TEXT("Mira's bell"),398,576,22,163,Fox.bell ? Gold : Ivory);
    Say(Fox.bell ? TEXT("Earned") : TEXT("Blocks the first hit"),398,601,16,163,Quiet);
    if (Fox.bell)
    {
        Say(Free ? TEXT("Bond with Pip to protect the beacon each night.") :
            TEXT("The bell blocks the first beacon strike each night."),579,576,18,614,Ivory);
        Say(Effects.rank ? TEXT("It also chills the attacker for 2 seconds.") :
            TEXT("Train either skill to chill that attacker for 2 seconds."),579,601,18,614,Quiet);
    }
    else
    {
        Say(Match.epilogue ? TEXT("You can still earn the bell at the next outpost.") :
            TEXT("Keep the beacon untouched all night with Pip bonded."),579,576,18,614,Ivory);
        Say(Match.epilogue ? TEXT("With Pip bonded, protect the beacon and kill with a weak-point shot.") :
            TEXT("His keeper must kill with a shot to a weak point that same night."),579,601,18,614,Quiet);
    }
    const TCHAR* Detail=Free ? TEXT("Only one watcher can bond with Pip. Training stays with him if his keeper leaves.") :
        !Mine ? TEXT("Only Pip's keeper can spend points. Everyone benefits from Guard and the bell.") :
        Effects.rank==Reachable ? TEXT("Training complete. Weak-point rewards require a killing shot from Pip's keeper.") :
        Reachable==1 ? TEXT("Only one training point remains. Choose Guard for the beacon or Scout for charges.") :
        Reachable==2 ? TEXT("Choose two first levels for Trail Nose, or spend both points in one skill.") :
        Fox.guard==2 ? TEXT("Learn Scout I to unlock Holdfast. This choice lasts for the watch.") :
        Fox.scout==2 ? TEXT("Learn Guard I to unlock Quickstep. This choice lasts for the watch.") :
        TEXT("Choose one skill to reach level II. Taking both first levels unlocks Trail Nose.");
    Say(Detail,80,653,18,Match.seed ? 800:1117,Ivory);
}
