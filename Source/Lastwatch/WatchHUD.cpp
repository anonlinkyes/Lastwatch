#include "WatchHUD.h"

#include "WatchController.h"
#include "WatchGame.h"
#include "WatchMode.h"
#include "WatchParty.h"
#include "WatchReticle.h"
#include "WatchRoster.h"
#include "FieldAdvice.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "FallOfHome.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Misc/NetworkVersion.h"
#include "UnrealClient.h"

namespace TrailUI
{
    const FLinearColor Ink(.008f,.016f,.019f,.93f);
    const FLinearColor Brass(.63f,.355f,.126f,.91f);
    const FLinearColor Tarnish(.26f,.154f,.068f,.81f);
    const FLinearColor Track(.09f,.15f,.16f,.85f);
    const FLinearColor Parchment(1.f,.937f,.80f);
    const FLinearColor Mist(.69f,.75f,.71f);
    const FLinearColor Amber(1.f,.645f,.218f);
    const FLinearColor OpticRed(1.f,.008f,.002f);
    const FLinearColor Sea(.122f,.837f,.688f);
    const FLinearColor Danger(1.f,.143f,.076f);

    struct FLabel : public FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };

    FString Read(const std::string& Source)
    {
        return FString(UTF8_TO_TCHAR(Source.c_str()));
    }
}

void AWatchHUD::Block(float X, float Y, float Width, float Height, FLinearColor Color)
{
    if (Width > 0 && Height > 0)
        DrawRect(Color, X*Unit, Y*Unit, Width*Unit, Height*Unit);
}

void AWatchHUD::Stroke(float X, float Y, float EndX, float EndY, FLinearColor Color, float Weight)
{
    DrawLine(X*Unit, Y*Unit, EndX*Unit, EndY*Unit, Color, Weight*Unit);
}

void AWatchHUD::Plate(float X, float Y, float Width, float Height, FLinearColor Accent)
{
    using namespace TrailUI;
    const float R = X+Width, B = Y+Height;
    // Folded corners and the edge of a second, offset sheet of metal.
    Block(X+5,Y+5,Width-8,Height-2,FLinearColor(.002f,.004f,.005f,.55f));
    Block(X,Y,Width-8,Height,Ink);
    for (int32 I=0; I<4; ++I)
        Block(R-8+2*I,Y+2+2*I,2,Height-2-2*I,Ink);
    Stroke(R-8,Y,R,Y+8,Brass,1);
    Block(X,Y,Width-8,1,Tarnish);
    Block(X+1,B-1,Width-1,1,Tarnish);
    Block(X,Y,4,Height,Brass);
    Block(X,Y+9,4,Height-18,Accent);
    Block(X+4,Y,36,2,Accent);
    Block(X+5,Y+2,17,1,Brass);
    Block(X+17,Y+1,4,2,Tarnish);
    Block(X+26,Y,2,1,Ink);
    for (int32 I=0; I<3; ++I)
        Stroke(R-34+6*I,Y+6,R-31+6*I,Y+2,I==0?Brass:Tarnish,1.4f);
    Block(R-9,B-9,5,5,Tarnish);
    Block(R-9,B-9,4,2,Brass);
    Block(R-57,B-2,37,1,Brass);
}

void AWatchHUD::RealmMark(float X, float Y, float Radius)
{
    using namespace TrailUI;
    // Two overlapping orbits around the watch light.
    for (int32 Side : {-1,1})
    {
        const float CX = X+Side*Radius*.45f;
        const float Rad = Radius*.8f;
        float PX = CX+Rad, PY = Y;
        for (int32 I=1; I<=20; ++I)
        {
            const float A = I*.31415927f;
            const float NX = CX+Rad*FMath::Cos(A), NY = Y+Rad*FMath::Sin(A);
            Stroke(PX,PY,NX,NY,Side<0?Amber:Sea,1.65f);
            PX=NX; PY=NY;
        }
        Stroke(X,Y+Side*Radius*.48f,X,Y+Side*Radius*1.18f,Brass,1.5f);
    }
    Diamond(X,Y,Radius*.19f,Parchment);
}

void AWatchHUD::Meter(float X, float Y, float Width, float Fraction, FLinearColor Color)
{
    Block(X, Y, Width, 4, TrailUI::Track);
    Block(X, Y, Width*FMath::Clamp(Fraction, 0.f, 1.f), 4, Color);
    for (int32 I=1; I<4; ++I)
        Block(X+Width*.25f*I,Y,1,4,TrailUI::Ink);
}

void AWatchHUD::Diamond(float X, float Y, float Radius, FLinearColor Color)
{
    for (int32 Side : {-1, 1})
    {
        Stroke(X, Y-Radius, X+Side*Radius, Y, Color, 2);
        Stroke(X, Y+Radius, X+Side*Radius, Y, Color, 2);
    }
}

// Width-aware two-line captions keep longer NPC clues and objectives legible.
// Measure the engine's actual font rather than relying on a fixed point size.
void AWatchHUD::Caption(const FString& Words, float X, float Y, float Height, float Width,
                        FLinearColor Color, bool bCenter, bool bWrap)
{
    if (Words.IsEmpty()) return;
    // Rasterize the glyphs at the target resolution instead of stretching
    // the engine's fixed-size debug font across a high DPI viewport.
    const int32 Size = FMath::Max(8,FMath::RoundToInt(Height*Unit*.64f));
    const UFont* Font = GEngine->GetLargeFont();
    if (!Font) return;
    FSlateFontInfo Face(Font,Size,Height>=23.f ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
    TrailUI::FLabel Label(FVector2D::ZeroVector,FText::FromString(Words),Face,Color);
    if (!Label.Font) return;
    const FVector2D Extent = Label.GetTextSize(1.f);
    const float TextWidth = float(Extent.X);
    const float TextHeight = float(Extent.Y);
    if (TextWidth <= 0 || TextHeight <= 0) return;
    if (bWrap && TextWidth*Height > Width*TextHeight)
    {
        int32 Cut = 0;
        for (int32 I = 1; I < Words.Len()-1; ++I)
        {
            if (Words[I] == TEXT(' ') && FMath::Abs(2*I-Words.Len()) < FMath::Abs(2*Cut-Words.Len()))
                Cut = I;
        }
        if (Cut)
        {
            Caption(Words.Left(Cut), X, Y-Height*.54f, Height, Width, Color, bCenter);
            Caption(Words.Mid(Cut+1), X, Y+Height*.54f, Height, Width, Color, bCenter);
            return;
        }
    }
    const float Fit = FMath::Min(1.f,FMath::Min(Height*Unit/TextHeight,Width*Unit/TextWidth));
    Label.Scale = FVector2D(Fit, Fit);
    const float Left = bCenter ? X*Unit - TextWidth*Fit*.5f : X*Unit;
    Label.Position = FVector2D(FMath::RoundToFloat(Left),FMath::RoundToFloat(Y*Unit-TextHeight*Fit*.5f));
    Canvas->DrawItem(Label);
}

void AWatchHUD::DrawBearings(AWatchController& PC, const Watch::Match& Match, const Watch::Player& Local)
{
    using namespace TrailUI;
    // A 360-degree strip with the forward view in the middle. Neighbouring
    // threats share a tick, keeping the closest one's warning colour.
    const float ViewYaw = float(PC.GetControlRotation().Yaw);
    const float Mid = W*.5f;
    int32 Alerts[25] = {};
    for (const Watch::Enemy& Foe : Match.enemies)
    {
        if (!Foe.alive) continue;
        const float DX = Foe.x-Local.x, DY = Foe.y-Local.y;
        const float Bearing = FMath::RadiansToDegrees(FMath::Atan2(DY,DX));
        const float Angle = float(FRotator::NormalizeAxis(Bearing-ViewYaw));
        const int32 I = FMath::Clamp(12+FMath::RoundToInt(Angle/15.f), 0, 24);
        const int32 Level = DX*DX + DY*DY <= 8.f*8.f ? 2 : 1;
        Alerts[I] = FMath::Max(Alerts[I], Level);
    }
    Plate(Mid-150,20,300,49,Brass);
    Block(Mid-132,36,264,2,Track);
    for (int32 I = 0; I < 25; ++I)
    {
        const float X = Mid+(I-12)*11.f;
        if (I%6 == 0) Block(X-1,31,2,12,I==12?Amber:Mist);
        else Block(X-.5f,34,1,4,Brass);
        if (Alerts[I]) Diamond(X,37,5,Alerts[I]==2 ? Danger : Amber);
    }
    const TCHAR* Directions[] = {TEXT("Rear"),TEXT("Left"),TEXT("Front"),TEXT("Right"),TEXT("Rear")};
    for (int32 I = 0; I < 5; ++I)
        Caption(Directions[I],Mid+(I-2)*64.f,55,14,41,I==2 ? Parchment : Mist,true);
}

void AWatchHUD::DrawSight(const Watch::Player& Local, bool bAiming)
{
    using namespace TrailUI;
    const float X = W*.5f, Y = H*.5f;
    const bool bRedDot=bAiming && Local.optic && !Local.melee();
    const float Gap = (bAiming ? 3.f : 7.f) + FMath::Min(7.f, Local.cooldown*36.f);
    for (int32 Side : {-1,1})
    {
        const float Start = Side*Gap, End = Start + Side*(bAiming ? 4.f : 7.f);
        if(!bRedDot && !Local.melee() && Local.armed())
        {
            Stroke(X+Start,Y,X+End,Y,Ink,3);
            Stroke(X,Y+Start,X,Y+End,Ink,3);
            Stroke(X+Start,Y,X+End,Y,Parchment,1.5f);
            Stroke(X,Y+Start,X,Y+End,Parchment,1.5f);
        }
        if (Local.hit > 0)
        {
            constexpr float Span = 16.f;
            for (int32 Other : {-1,1})
            {
                Stroke(X+Side*9,Y+Other*9,X+Side*Span,Y+Other*Span,Ink,4);
                Stroke(X+Side*9,Y+Other*9,X+Side*Span,Y+Other*Span,Parchment,2);
            }
        }
    }
    Block(X-2, Y-2, 4, 4, Ink);
    if(bRedDot) Block(X-1.5f,Y-1.5f,3,3,OpticRed);
    else Block(X-1, Y-1, 2, 2, Amber);
}

int32 AWatchHUD::HoveredRow(AWatchController& PC, const UWatchParty& Party) const
{
    float X = 0, Y = 0;
    if (!PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X /= Unit;
    Y = Y / Unit - (H-720.f)*.5f - 200.f;
    if (X < 62 || X > 506 || Y < 0) return INDEX_NONE;
    const float Step = Party.RowStep();
    return FMath::Fmod(Y,Step) <= Step-8 ? FMath::FloorToInt(Y/Step) : INDEX_NONE;
}

void AWatchHUD::DrawMenu(AWatchController& PC, const UWatchParty& Party, int32 Players)
{
    using namespace TrailUI;
    const float Offset = (H-720.f)*.5f;
    const EWatchPage Page = Party.Page;
    const bool bBindings = Page == EWatchPage::Keys;
    const bool bSettings = Page == EWatchPage::Options || bBindings;
    const bool bCompact=bSettings || Page==EWatchPage::NewGame;
    const bool bHome = Page == EWatchPage::Welcome;
    const bool bParty = Page == EWatchPage::Party;
    const TCHAR* Title = bHome ? TEXT("LASTWATCH") : bBindings ? TEXT("Keybinds") : bSettings ? TEXT("Options") :
        Page == EWatchPage::NewGame ? TEXT("New Game") : Page == EWatchPage::Join ? TEXT("Join a Friend") :
        Page == EWatchPage::Connecting ? TEXT("Joining...") :
        Page == EWatchPage::ConfirmLeave ? TEXT("Leave watch?") : TEXT("Your watch");
    Block(0,0,W,H,FLinearColor(.001f,.008f,.014f,.19f));
    Frontispiece(Offset,bHome);

    // Two binding rails, punched brass indices and a worn stamped folio.
    Block(0,0,21,H,FLinearColor(.029f,.025f,.021f,.79f));
    Block(20,0,2,H,Tarnish);
    Block(26,0,1,H,Track);
    Block(534,0,1,H,Tarnish);
    Block(540,0,2,H,Brass);
    for (int32 I=0; I<=8; ++I)
    {
        const float IndexY=Offset+32+82*I;
        Block(537,IndexY-7,8,14,Tarnish);
        Block(538,IndexY-6,5,10,Brass);
        Stroke(538,IndexY+1,543,IndexY-2,Ink,1);
        Block(21,IndexY,I%2==0?14:7,2,Brass);
    }
    Block(62,Offset+37,326,1,Tarnish);
    Block(62,Offset+37,55,3,Brass);
    Block(83,Offset+38,6,2,Ink);
    Caption(TEXT("M E R C Y    /    W A T C H"),64,Offset+60,17,234,Amber);
    Stroke(271,Offset+60,338,Offset+60,Tarnish,1);
    Block(347,Offset+48,41,24,Brass);
    Block(348,Offset+48,39,1,Amber);
    Caption(TEXT("0 4"),367,Offset+60,17,35,Ink,true);
    const float SealX=460, SealY=Offset+92;
    for (int32 I=0; I<32; ++I)
    {
        const float A=I*.19634954f;
        const float DX=FMath::Cos(A), DY=FMath::Sin(A);
        const float Length=I%4==0?51.f:46.f;
        Stroke(SealX+42*DX,SealY+42*DY,SealX+Length*DX,SealY+Length*DY,
               I%4==0?Brass:Tarnish,I%4==0?2.f:1.f);
    }
    RealmMark(SealX,SealY,30);
    if(!bHome)
    {
        Caption(Title,62,Offset+114,48.f,333,Tarnish);
        Caption(Title,60,Offset+112,48.f,333,Parchment);
    }
    Block(62,Offset+143,327,1,Tarnish);
    // Distinguish the current drawable area from the uncommitted display
    // choice on row one. Windows can scale the desktop or move this window.
    FString CurrentView;
    if(Page==EWatchPage::Options)
    {
        const FViewport* Screen=GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
        const FIntPoint Pixels=Screen ? Screen->GetSizeXY() : FIntPoint(Canvas->SizeX,Canvas->SizeY);
        const TCHAR* Mode=!Screen ? TEXT("Viewport") :
            Screen->GetWindowMode()==EWindowMode::WindowedFullscreen ? TEXT("Borderless") :
            Screen->GetWindowMode()==EWindowMode::Fullscreen ? TEXT("Fullscreen") : TEXT("Windowed");
        CurrentView=FString::Printf(TEXT("Now   %d x %d   /   %s"),Pixels.X,Pixels.Y,Mode);
    }
    const FString Subtitle = bBindings ? Party.KeysHint() : bParty ?
        FString::Printf(TEXT("%s    /    %d of 10 defenders"), Party.IsHosting() || (Players>1 && !Party.IsGuest()) ? TEXT("Hosting") :
                        Party.IsGuest() ? TEXT("Guest") : TEXT("Solo"), Players) :
        bSettings ? CurrentView :
        Page==EWatchPage::NewGame ? FString(TEXT("Hold Mercy, then follow a call beyond the pass.")) :
        Page == EWatchPage::Connecting ? FString(TEXT("Waiting for the host to answer.")) :
        Page == EWatchPage::ConfirmLeave ? FString(Party.IsGuest() ?
            TEXT("The watch continues without you.") : Party.bDawnRecorded ?
            TEXT("Changes since the last dawn will be lost.") : TEXT("This watch has no saved dawn.")) :
        Page == EWatchPage::Join ? FString(TEXT("You must be Steam friends with the host.")) :
        FString(TEXT("The line has been silent for twenty years. Tonight it rings."));
    Caption(Subtitle,64,Offset+164,18,438,Mist);
    const auto Rows = Party.Choices();
    const int32 Hover = HoveredRow(PC,Party);
    const float Step = Party.RowStep();
    for (int32 I=0; I<Rows.Num(); ++I)
    {
        const FWatchRow& Row = Rows[I];
        const float Y = Offset+200.f+Step*I;
        const bool bHot = I == Hover;
        const auto Color = bHot || (Hover == INDEX_NONE && I==0) ? Amber : Mist;
        const float RowHeight = Step-8;
        const FLinearColor FaceTint = bHot ? FLinearColor(.116f,.088f,.048f,.98f)
                                           : FLinearColor(.021f,.042f,.048f,.97f);
        Block(65,Y+3,433,RowHeight,Ink);
        Block(62,Y,436,RowHeight,FaceTint);
        for (int32 J=0; J<4; ++J)
            Block(498+2*J,Y+2+2*J,2,RowHeight-2-2*J,FaceTint);
        Block(62,Y,436,1,bHot?Amber:Track);
        Stroke(498,Y,506,Y+8,bHot?Amber:Tarnish,1);
        Block(62,Y,4,RowHeight,bHot?Amber:Brass);
        Block(67,Y+1,58,RowHeight-1,bHot?Brass:FLinearColor(.006f,.014f,.017f,.65f));
        Block(66,Y,17,2,bHot?Parchment:Brass);
        Block(470,Y+RowHeight-1,36,1,bHot?Amber:Tarnish);
        const float Mid = Y+(Step-8)*.5f;
        if (bHot) Diamond(45,Mid,6,Amber);
        if(bHome)
        {
            const int32 Stamp=Row.Action==EWatchButton::Continue ? 4 : Row.Action==EWatchButton::NewGame ? 0 :
                Row.Action==EWatchButton::Join ? 1 : Row.Action==EWatchButton::Options ? 2 : 3;
            MenuStamp(Stamp,463,Mid,bHot);
        }
        Caption(Row.Key,96,Mid,18,46,bHot?Ink:Color,true);
        Stroke(126,Y+5,126,Y+RowHeight-5,bHot?Amber:Tarnish,1);
        Caption(Row.Label,144,bCompact ? Mid : Mid-12,bCompact ? 20 : 24,bCompact ? 178 : bHome?280:340,Parchment);
        Caption(Row.Detail,bCompact ? 332 : 144,bCompact ? Mid : Mid+14,16,bCompact ? 164 : bHome?281:349,bCompact ? Sea : Mist);
    }
    if(Page==EWatchPage::ConfirmLeave && Party.IsGuest() && Party.Online() && !Party.IsTestingRoom())
    {
        Stroke(64,Offset+384,504,Offset+384,Tarnish,1);
        Caption(TEXT("Rejoin within two minutes"),65,Offset+413,22,425,Amber);
        Caption(TEXT("Use the same Steam account and host code."),65,Offset+448,17,433,Parchment);
        Caption(TEXT("Your kit can return if a post is free."),65,Offset+474,17,433,Mist);
        Caption(TEXT("A restart, new outpost or host exit clears it."),65,Offset+500,17,433,Mist);
        Caption(TEXT("Pip stays in town. Your votes lapse."),65,Offset+526,17,433,Mist);
    }
    if(!bBindings && !Party.Message.IsEmpty()) Caption(Party.Message,64,Offset+608,16,432,Amber,false,true);
    else if(bHome && !Party.Dawn.Message.IsEmpty()) Caption(Party.Dawn.Message,64,Offset+608,16,432,Amber,false,true);
    else if(Page==EWatchPage::NewGame && Party.Dawn.bAvailable && !Party.Dawn.bBlocked)
        Caption(TEXT("Your next solo dawn replaces Continue."),64,Offset+608,16,432,Amber);
    else if((bParty || Page==EWatchPage::ConfirmLeave) && !Party.IsHosting() && !Party.IsGuest() &&
        !Party.DawnStatus.IsEmpty()) Caption(Party.DawnStatus,64,Offset+608,16,432,Amber,false,true);
    Stroke(62,Offset+636,506,Offset+636,Tarnish,1);
    Block(62,Offset+635,49,3,Brass);
    for (int32 I=0; I<4; ++I)
        Stroke(475+8*I,Offset+640,480+8*I,Offset+632,Brass,2);
    Diamond(71,Offset+660,5,Party.Online() ? Sea : Amber);
    Caption(Party.SteamSummary(),88,Offset+660,16,319,Party.Online() ? Sea : Mist);
    // The same identifier used by the connection handshake, even if Steam
    // is offline. Friends can check it before one player opens the watch.
    Stroke(419,Offset+651,419,Offset+669,Tarnish,1);
    Caption(FNetworkVersion::GetProjectVersion(),464,Offset+660,17,72,Amber,true);
}

void AWatchHUD::DrawHUD()
{
    using namespace TrailUI;
    Super::DrawHUD();
    if (!Canvas || !GEngine || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;
    Unit = FMath::Min(Canvas->SizeX/1280.f, Canvas->SizeY/720.f);
    W = Canvas->SizeX/Unit;
    H = Canvas->SizeY/Unit;
    const float Center = W*.5f;
    auto* PC = Cast<AWatchController>(GetOwningPlayerController());
    const Watch::Match* Match = PC ? PC->ViewMatch() : nullptr;
    const UWatchParty* Party = GetGameInstance<UWatchParty>();
    if(PC && Party && !Party->InStory() && PC->TerrainFade()>0)
    {
        const float Fade=PC->TerrainFade();
        Block(0,0,W,H,FLinearColor(Ink.R,Ink.G,Ink.B,Fade));
        if(!Party->InMenu())
        {
            const float Pulse=.5f+.5f*FMath::Cos(float(FMath::Fmod(FPlatformTime::Seconds(),2.))*UE_PI);
            Diamond(Center,H*.5f-17.f,6.f+Pulse*3.f,FLinearColor(Amber.R,Amber.G,Amber.B,Fade));
            Caption(TEXT("Following the bells"),Center,H*.5f+13.f,18,340,
                FLinearColor(Parchment.R,Parchment.G,Parchment.B,Fade),true);
            return;
        }
    }
    if (PC && Party && Party->InMenu())
    {
        const int32 Who=PC->GetSlot();
        if(Match && Who>=0 && Who<Watch::PlayerCount && Party->Page==EWatchPage::Slate)
            DrawSlate(*PC,*Party,*Match,Who);
        else if(Match && Who>=0 && Who<Watch::PlayerCount && Party->Page==EWatchPage::Arts)
            DrawArts(*PC,*Party,*Match,Who);
        else if(Match && Who>=0 && Who<Watch::PlayerCount && Party->Page==EWatchPage::Link)
            DrawLink(*PC,*Party,*Match,Who);
        else if(Match && Who>=0 && Who<Watch::PlayerCount && Party->Page==EWatchPage::Pip)
            DrawFox(*PC,*Party,*Match,Who);
        else if(Match && Who>=0 && Who<Watch::PlayerCount && (Party->Page==EWatchPage::Bench ||
             Party->Page==EWatchPage::Guide || Party->Page==EWatchPage::Well))
            DrawField(*PC,*Party,*Match,Who);
        else
        {
            const int32 Players=Match ? Match->count() : 0;
            DrawMenu(*PC,*Party,Players);
            if (Match && Party->Page==EWatchPage::Party && Watch::Roster::menuVisible(Players,Party->IsHosting()))
                DrawRoster(*PC,*Match,Who,true);
        }
        // The same top margin is free on every field page. Keep focus on
        // the open book when another keeper calls dusk, but show the clock.
        if(Match && !Party->FrontEnd())
        {
            const auto Status=Watch::FieldAdvice::menu(*Match,Who,PC->GetNetMode()==NM_Standalone,Party->FieldDisplay()==2);
            if(!Status.text.empty())
            {
                const float Y=(H-720.f)*.5f+15.f;
                const float Half=Status.text.size()>54 ? 304.f : Status.text.size()>34 ? 218.f : 149.f;
                const auto& Accent=Status.alert ? Danger : PC->GetNetMode()==NM_Standalone ? Sea : Amber;
                Block(Center-Half,Y-11.f,2*Half,22.f,Ink);
                Diamond(Center-Half+11.f,Y,4.f,Accent);
                Diamond(Center+Half-11.f,Y,4.f,Accent);
                Caption(Read(Status.text),Center,Y,17.f,2*Half-42.f,Status.alert ? Amber : Parchment,true);
            }
        }
        return;
    }
    if(Party && Party->InStory())
    {
        FallOfHome::FFrame Frame;
        FallOfHome::Sample(Party->Intro,Frame);
        if(Frame.Flash>0) Block(0,0,W,H,FLinearColor(.59f,1.f,.96f,Frame.Flash));
        const float Letter=H*.079f;
        Block(0,0,W,Letter,FLinearColor::Black);
        Block(0,H-Letter,W,Letter,FLinearColor::Black);
        if(Party->Intro<5.8f)
        {
            Caption(TEXT("B R A C K E N   F E R R Y"),48,Letter*.5f,19,446,Parchment);
            Caption(TEXT("Before the last bell"),W-230,Letter*.5f,18,200,Mist);
        }
        if(Frame.Subtitle && *Frame.Subtitle)
        {
            Block(0,H-Letter-67,W,67,FLinearColor(0,0,0,.49f));
            Caption(FString(Frame.Subtitle),Center,H-Letter-35,24,W-163,Parchment,true);
        }
        Caption(TEXT("Enter    Skip"),W-158,H-Letter*.5f,16,140,Mist);
        if(Frame.Black>0) Block(0,0,W,H,FLinearColor(0,0,0,Frame.Black));
        return;
    }
    const int32 Slot = PC ? PC->GetSlot() : -1;
    if (!Match || Slot < 0 || Slot >= Watch::PlayerCount || !Match->players[Slot].active)
    {
        Plate(Center-155, H*.5f-23, 310, 46, Amber);
        Caption(TEXT("Joining the watch..."), Center, H*.5f, 23, 280, Parchment, true);
        return;
    }

    const Watch::Player& Local = Match->players[Slot];
    const Watch::Hud Copy = Match->hud(Slot);
    if (!Party) return;
    const FWatchKeys& Keys = Party->Keys;
    const bool bDay = Match->phase == Watch::Phase::Day;
    if (!bDay && Match->phase != Watch::Phase::Night)
    {
        const FLinearColor Result = Match->phase == Watch::Phase::Won ? Amber : Danger;
        const float Mid = H*.5f;
        Block(0, 0, W, H, FLinearColor(.003f,.009f,.013f,.67f));
        if (Match->seed && Match->phase == Watch::Phase::Won)
        {
            // The watch can settle the well on day one or after the last
            // dawn. Give that decision the same space in either ending.
            Plate(Center-382, Mid-204, 764, 408, Result);
            RealmMark(Center,Mid-167,16);
            Caption(Match->wayline ? TEXT("T H E   N E X T   L I G H T     /     SIX NIGHTS HELD") :
                TEXT("M E R C Y     /     THREE NIGHTS HELD"),Center,Mid-128,17,632,Mist,true);
            Caption(Read(Copy.title),Center,Mid-82,42,686,Amber,true);
            Caption(Read(Copy.objective),Center,Mid-30,21,682,Sea,true,true);
            Caption(Read(Copy.notice),Center,Mid+25,21,698,Parchment,true,true);
            for (int32 Side : {-1,1})
                Stroke(Center+Side*12,Mid+70,Center+Side*292,Mid+70,Tarnish,1);
            Diamond(Center,Mid+70,4,Brass);
            Caption(Read(Copy.health)+TEXT("     /     ")+Read(Copy.skill),Center,Mid+93,18,600,Mist,true);
            if(Match->canDepart())
            {
                const unsigned Next=Watch::Wayline::nextSeed(Match->seed);
                const FString Choice=FString::Printf(TEXT("%s    %s %s    /    %d of %d"),
                    *Keys.Short(EWatchKey::Ready),Local.depart ? TEXT("Withdraw vote for") : TEXT("Carry your gear to"),
                    UTF8_TO_TCHAR(Watch::Wayline::outpost(Next)),Match->departures(),Match->count());
                const bool Crew=Match->count()>1;
                if(Crew)
                    Caption(TEXT("A majority takes everyone to the outpost. Unfinished Mercy pages stay blank."),
                        Center,Mid+117,16,694,Amber,true);
                Caption(Choice,Center,Mid+(Crew?146:133),22,690,Sea,true);
                Caption(Keys.Format(Copy.prompt)+TEXT("    /    New crew in Mercy"),Center,Mid+(Crew?177:171),17,690,Mist,true);
            }
            else
            {
                Caption(Keys.Format(Copy.prompt),Center,Mid+136,22,662,Sea,true,true);
                Caption(FString::Printf(TEXT("Restart begins in Mercy    /    Seed %u"),Match->homeSeed),
                    Center,Mid+174,16,641,Mist,true);
            }
            return;
        }
        Plate(Center-335, Mid-143, 670, 286, Result);
        RealmMark(Center,Mid-105,17);
        Caption(Read(Copy.title), Center, Mid-56, 41, 595, Result, true);
        Caption(Read(Copy.objective), Center, Mid+4, 21, 606, Parchment, true, true);
        Caption(Read(Copy.health)+TEXT("     /     ")+Read(Copy.skill), Center, Mid+57, 18, 600, Mist, true);
        Caption(Keys.Format(Copy.prompt),
                Center, Mid+104, 22, 575, Sea, true, true);
        return;
    }

    // Preserve the opening, menus, respawn and results in every mode.
    if (Party->FieldDisplay()==2 && Local.down<=0)
    {
        // Only the physical sight's point. Keep hit marks, crosshairs and
        // the rest of the field display off, even on a confirmed hit.
        const auto* Body=Cast<AWatchPawn>(PC->GetPawn());
        if(Body && Body->Eye && Watch::Reticle::hiddenDot(Local,PC->Aiming(),Body->Eye->FieldOfView))
            Block(Center-1.5f,H*.5f-1.5f,3,3,OpticRed);
        return;
    }

    if (Local.hurt > 0)
    {
        for (int32 I = 0; I < 9; ++I)
        {
            const float Pulse = FMath::Min(1.f, Local.hurt*5.f)*(.34f-.037f*I);
            const FLinearColor Wash(.68f,.013f,.008f,Pulse);
            Block(0, I*6.f, W, 6, Wash);
            Block(0, H-6-I*6.f, W, 6, Wash);
            Block(I*6.f, 0, 6, H, Wash);
            Block(W-6-I*6.f, 0, 6, H, Wash);
        }
    }
    if (Local.down > 0)
    {
        Block(0, 0, W, H, FLinearColor(.033f,.008f,.012f,.57f));
        Plate(Center-162, H*.5f-30, 324, 60, Danger);
        Caption(FString::Printf(TEXT("Returning in %.1f s"), double(Local.down)),
                Center, H*.5f, 24, 298, Parchment, true);
    }
    else
    {
        if (!bDay) DrawBearings(*PC, *Match, Local);
        const bool bClear = Watch::Reticle::clear(Local);
        if (bClear && (Local.armed() || (Local.lessons&2))) DrawSight(Local, PC->Aiming());
    }

    DrawFieldWatch(*PC,*Party,*Match,Slot);
    if(bDay && !Party->IsGuest() && !Party->IsHosting() && Party->DawnBannerUntil>Match->clock &&
        !Party->DawnStatus.IsEmpty() && !PC->Aiming() && H>=700.f)
    {
        Slip(Center-179,81,358,29,FLinearColor(.006f,.021f,.025f,.93f),Brass);
        Diamond(Center-162,96,3.8f,Sea);
        Diamond(Center+162,96,3.8f,Sea);
        Caption(Party->DawnStatus,Center,96,16,304,Parchment,true);
    }
}
