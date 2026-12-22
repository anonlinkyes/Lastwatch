#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "FerryLink.h"
#include "Engine/Canvas.h"
#include "Engine/EngineTypes.h"

namespace FerryLinkPage
{
    struct FRegion
    {
        float X,Y,A,B;
        bool Over(float U,float V) const { return X<=U && U<X+A && Y<=V && V<Y+B; }
    };

    constexpr FRegion Region(int32 Id)
    {
        switch (Id)
        {
        case 0: return {487,298,701,136};
        case 1: return {487,451,701,136};
        case 100: return {1090,51,118,44};
        default: return {};
        }
    }

    const FLinearColor Ink(.006f,.012f,.013f,.992f),Pine(.014f,.034f,.035f),Edge(.06f,.113f,.11f);
    const FLinearColor Brass(.72f,.363f,.108f),LinkGold(1.f,.668f,.233f),Ivory(.999f,.872f,.71f);
    const FLinearColor Ice(.316f,.806f,.985f),Rose(1.f,.398f,.285f),Quiet(.57f,.708f,.664f);

    // A paper silhouette of the ferry keeper's coat from the opening. The
    // empty sleeves, red cap and high collar make the ledger mark personal.
    static void Coat(UCanvas& Sheet,float CX,float CY,float Scale)
    {
        const FLinearColor Red(.614f,.047f,.018f),Rust(.344f,.02f,.006f),Shade(.131f,.014f,.008f);
        const FLinearColor Lining(.065f,.032f,.012f),Cord(.844f,.507f,.149f),Rim(.08f,.052f,.032f);
        TArray<FCanvasUVTri> Scraps;
        Scraps.Reserve(66);
        auto Point=[&](float U,float V){return FVector2D((CX+U)*Scale,(CY+V)*Scale);};
        for (float S : {-1.f,1.f})
        {
            const auto Cut=[&](float X,float Y,float X1,float Y1,float X2,float Y2,FLinearColor ShadeColor)
            {
                auto& Piece=Scraps.AddDefaulted_GetRef();
                Piece.V0_Pos=Point(X*S,Y);
                Piece.V1_Pos=Point(X1*S,Y1);
                Piece.V2_Pos=Point(X2*S,Y2);
                Piece.V0_Color=Piece.V1_Color=Piece.V2_Color=ShadeColor;
                Piece.V0_UV=Piece.V1_UV=Piece.V2_UV=FVector2D::ZeroVector;
            };
            auto Quad=[&](float X,float Y,float U,float V,float D,float E,float J,float K,FLinearColor Tint)
            {
                Cut(X,Y,U,V,D,E,Tint);
                Cut(X,Y,D,E,J,K,Tint);
            };
            const bool Light=S<0;
            const auto Dye=Light ? Red : Rust;
            // Shoulder yoke, loose sleeves, rolled ends, deep storm pockets.
            Quad(17,-57,69,-38,88,7,33,42,Dye);
            Quad(68,-38,90,9,112,71,64,58,Light ? Rust : Shade);
            Quad(68,-21,96,57,111,65,90,6,Dye);
            Quad(73,56,110,51,114,75,81,83,Lining);
            Quad(76,58,112,52,113,58,78,65,Cord);
            Quad(0,-54,55,-36,47,27,0,35,Dye);
            Quad(0,26,47,21,70,123,6,131,Dye);
            Cut(47,38,68,122,41,108,Light ? Rust : Shade);
            Quad(0,21,48,20,49,32,0,34,Lining);
            Quad(21,53,47,48,52,74,26,81,Light ? Rust : Shade);
            Quad(19,55,48,48,49,57,22,63,Rim);
            Cut(0,-57,36,-65,0,-5,Lining);
            Cut(0,-48,28,-68,29,-46,Light ? Cord : Brass);
            Cut(3,-2,39,-43,28,-64,Light ? Red : Rust);
            Cut(3,-2,38,-43,40,-30,Shade);
            // A cap suspended on the peg above the coat.
            Quad(0,-115,34,-102,43,-78,0,-80,Dye);
            Quad(0,-88,41,-84,56,-74,0,-74,Lining);
            Quad(0,-95,38,-91,40,-85,0,-89,Light ? Cord : Brass);
        }
        Sheet.K2_DrawTriangle(nullptr,MoveTemp(Scraps));
    }
}

int32 AWatchHUD::LinkHover(AWatchController& PC) const
{
    float X=0,Y=0;
    if (Unit<=0 || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X=X/Unit-(W-1280.f)*.5f;
    Y=Y/Unit-(H-720.f)*.5f;
    for (int32 I : {100,0,1}) if (FerryLinkPage::Region(I).Over(X,Y)) return I;
    return INDEX_NONE;
}

void AWatchHUD::DrawLink(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot)
{
    using namespace FerryLinkPage;
    if (!Canvas || Slot<0 || Slot>=Watch::PlayerCount) return;
    const auto& Keeper=Match.players[Slot];
    const float OX=(W-1280)*.5f,OY=(H-720)*.5f;
    const int32 Hover=LinkHover(PC);
    const auto Say=[&](const FString& Text,float X,float Y,float Height,float Span,FLinearColor Color,bool Center=false)
    { Caption(Text,OX+X,OY+Y,Height,Span,Color,Center); };
    const auto Fill=[&](float X,float Y,float A,float B,FLinearColor Color){ Block(OX+X,OY+Y,A,B,Color); };
    const auto Line=[&](float X,float Y,float A,float B,FLinearColor Color,float Width=1.5f)
    { Stroke(OX+X,OY+Y,OX+A,OY+B,Color,Width); };
    Block(0,0,W,H,FLinearColor(.004f,.007f,.006f,.76f));
    Fill(47,35,1186,650,Ink);
    Fill(50,38,1180,1,Brass);
    Fill(50,681,1180,1,Brass);
    Fill(52,104,1176,1,Edge);
    Fill(79,619,1120,1,Edge);
    RealmMark(OX+99,OY+73,17);
    Say(TEXT("THE RED COAT"),139,73,32,423,Ivory);
    Say(TEXT("BRACKEN FERRY    /    A page from Mira's ledger"),609,74,18,433,Quiet);
    const auto Close=FerryLinkPage::Region(100);
    Fill(Close.X,Close.Y,Close.A,Close.B,Hover==100 ? Edge : Pine);
    Say(TEXT("Esc   Close"),1149,73,17,103,Hover==100 ? LinkGold : Ivory,true);

    const FLinearColor Paper(.757f,.568f,.329f),Pencil(.105f,.052f,.021f),Faded(.49f,.31f,.155f);
    Fill(93,139,351,456,FLinearColor(.002f,.005f,.004f));
    Fill(86,132,351,456,Paper);
    Fill(104,132,1,456,Faded);
    for (float Y : {185.f,493.f,559.f}) Fill(114,Y,304,1,Faded);
    for (float Y : {162.f,549.f})
    {
        Fill(76,Y-4,25,9,Pencil);
        Fill(77,Y-3,22,3,Brass);
    }
    Say(TEXT("KIT    /    Night shift"),263,160,23,273,Pencil,true);
    // Peg and hanger. Two brass links are drawn over the breast pocket.
    Line(261,214,261,284,Pencil,3);
    for (float S : {-1.f,1.f}) Line(261,280,261+64*S,309,Pencil,3);
    Coat(*Canvas,OX+261,OY+343,Unit);
    for (float Y : {350.f,369.f,400.f,419.f}) Diamond(OX+261,OY+Y,3.8f,LinkGold);
    Arc(OX+224,OY+342,10,0,360,LinkGold,3);
    Arc(OX+231,OY+355,10,0,360,LinkGold,3);
    Say(TEXT("Ran"),132,525,23,54,Pencil);
    Line(123,531,183,516,Pencil,2.5f);
    Say(TEXT("Drew them off."),213,525,23,197,Pencil);
    Say(TEXT("Mira takes out her pencil."),489,152,30,669,Ivory);
    Say(TEXT("\"I wrote that he ran. That was all I knew.\""),489,191,22,685,LinkGold);
    Say(TEXT("Kit dragged a chain up the cut so the hunters would follow him."),489,228,19,690,Quiet);
    Say(TEXT("The children got away. He sent you the last brass link."),489,255,19,690,Quiet);
    for (int32 I=0;I<2;++I)
    {
        const auto Card=FerryLinkPage::Region(I);
        const float Y=Card.Y;
        const FLinearColor Hue=I ? Rose : Ice;
        Fill(Card.X,Y,Card.A,Card.B,Hover==I ? Edge : Pine);
        Fill(Card.X,Y,Hover==I ? 5.f : 2.f,Card.B,Hover==I ? Ivory : Hue);
        Rune(I ? 0 : 2,OX+540,OY+Y+68,28,Hue);
        Say(I ? TEXT("2    Wear it on Mira's thread") : TEXT("1    Lend it to Ivo"),593,Y+29,25,574,Hover==I ? LinkGold : Ivory);
        Say(I ? TEXT("Cast a ward at night to restore up to 28 HP to each") :
                TEXT("Hit an enemy with a spell at night. Foes within 5 m"),593,Y+63,19,575,Quiet);
        Say(I ? TEXT("wounded watcher inside, including yourself.") :
                TEXT("are chilled for 3.5 seconds unless burning or already cold."),593,Y+87,19,575,Quiet);
        Say(I ? TEXT("A healthy group keeps the link.") : TEXT("A miss or no new chill keeps the link."),593,Y+114,17,565,Hue);
    }
    const TCHAR* Effect=Keeper.link!=Watch::FerryLink::Heard ? TEXT("Mira has closed the ledger.") :
        Match.epilogue ? TEXT("The last night has passed. Choose who keeps the link as a memento.") :
        TEXT("Your choice lasts this watch. The link breaks after one use.");
    Say(Effect,88,651,19,756,LinkGold);
    Say(Party.Keys.Short(EWatchKey::Slate)+TEXT("    Journal after closing"),909,651,18,286,Quiet,true);
    Say(TEXT("Esc   Decide later"),1065,651,18,138,Ivory);
}
