#include "WatchRoster.h"
#include "WatchHUD.h"
#include "WatchController.h"

void AWatchHUD::DrawRoster(AWatchController& PC,const Watch::Match& Match,int32 Slot,bool Full)
{
    namespace R=Watch::Roster;
    const bool Focus=!Full && PC.Aiming();
    const auto T=R::read(Match,Slot,float(PC.GetControlRotation().Yaw),Focus);
    if (!T.total || (!Full && T.total<2)) return;
    const bool Day=Match.phase==Watch::Phase::Day && !Match.epilogue;
    const bool Result=Match.phase==Watch::Phase::Lost || Match.phase==Watch::Phase::Won;
    const FLinearColor Paper(.98f,.914f,.749f), Mint(.22f,.94f,.77f), Amber(.99f,.66f,.23f);
    const FLinearColor Mist(.67f,.78f,.77f), Red(1.f,.28f,.16f), Rule(.19f,.26f,.24f,.76f);
    const FLinearColor Ink(.006f,.018f,.021f,.87f);
    const auto Name=[](int32 I) { return FString::Printf(TEXT("%02d   %s"),I+1,R::call(I)); };
    const auto Color=[&](const R::Ally& A)
    {
        if (A.care<=R::Care::Critical) return Red;
        return A.care==R::Care::Hurt || Match.players[A.slot].hp<=60 ? Amber : Mint;
    };
    // A bearing belongs to the teammate and stays clear of the sights and
    // the threat strip. At point-blank range there is no useful heading.
    const auto Compass=[&](const R::Ally& A,float X,float Y)
    {
        const FLinearColor C=Color(A);
        if (A.metres<.4f) { Diamond(X,Y,4,C); return; }
        const float Angle=FMath::DegreesToRadians(A.bearing);
        const float DX=FMath::Sin(Angle), DY=-FMath::Cos(Angle);
        Arc(X,Y,10,-90,360,Rule,1.f);
        Stroke(X-DX*6,Y-DY*6,X+DX*6,Y+DY*6,C,1.8f);
        for (const float Side:{-4.5f,4.5f})
            Stroke(X+DX*7,Y+DY*7,X+DY*Side,Y-DX*Side,C,2.f);
    };
    const auto Health=[&](int32 I,float X,float Y,float Width)
    {
        const auto& P=Match.players[I];
        const auto& A=T.members[I];
        const auto C=Color(A);
        if (A.care==R::Care::Returning)
        {
            const auto Label=FString::Printf(TEXT("Back in %ds"),FMath::Max(1,FMath::CeilToInt(P.down)));
            Caption(Label,X,Y,16,Width,C);
            return;
        }
        const int32 HP=FMath::CeilToInt(P.hp);
        Caption(FString::FromInt(HP),X+15,Y,16,30,C,true);
        Meter(X+36,Y-2,Width-36,P.hp*.01f,C);
    };

    if (!Full)
    {
        if (Focus && !T.shown) return;
        const float Y=Focus ? 59.f : 164.f;
        const float Top=Focus ? Y+17 : Y+43;
        Ribbon(0,Y,334,(Focus ? 7.f : 32.f)+T.shown*26.f,Ink);
        if (!Focus)
        {
            Caption(FString::Printf(TEXT("You  %02d   ·   %d / 10"),Slot+1,T.total),28,Y+15,15,107,Paper);
            const auto Hint=Day ? FString::Printf(TEXT("%d / %d votes for night"),T.votes,T.majority()) :
                FString(TEXT("Esc   Watch roster"));
            Caption(Hint,143,Y+15,15,135,Day && T.votes ? Amber:Mist);
            if (T.shown) Block(28,Y+28,235,1,Rule);
        }
        for (int32 J=0; J<T.shown; ++J)
        {
            const int32 I=T.field[J];
            const auto& A=T.members[I];
            const float Row=Top+J*26;
            Compass(A,39,Row);
            Caption(Name(I),58,Row,16,93,A.urgent()?Color(A):Paper);
            Health(I,155,Row,76);
            Caption(FString::Printf(TEXT("%dm"),FMath::RoundToInt(A.metres)),258,Row,15,37,Mist,true);
        }
        return;
    }

    // The menu folio ends at x 542. Keep the open watch on the right page
    // and reserve all ten rows, so joining or leaving can't move the panel.
    const float X=542+(W-542-612)*.5f, Y=(H-550)*.5f;
    Plate(X,Y,612,550,Amber);
    RealmMark(X+42,Y+41,17);
    const FString Heading=Match.wayline ? FString(UTF8_TO_TCHAR(Watch::Wayline::outpost(Match.seed)))+TEXT(" watch") : FString(TEXT("Mercy watch"));
    Caption(Heading,X+76,Y+34,29,276,Paper);
    const bool Waiting=Day && T.total==1;
    const auto Count=Match.canDepart() ? FString::Printf(TEXT("%d travel    %d restart"),Match.departures(),T.votes) : Waiting ? FString(TEXT("9 open posts")) : (Day || Result) ?
        FString::Printf(TEXT("%d / %d votes to %s"),T.votes,T.majority(),Day?TEXT("start night"):TEXT("restart")) :
        FString::Printf(TEXT("%d of 10 defenders"),T.total);
    Caption(Count,X+363,Y+36,18,226,Amber);
    Caption(Waiting ? TEXT("Friends choose Join a Friend, then press V to paste your code.") :
        TEXT("Call signs follow watch posts. Arrows point from your view."),X+76,Y+60,16,502,Mist);
    Block(X+24,Y+81,564,1,Rule);
    Caption(TEXT("POST"),X+37,Y+98,14,108,Amber);
    Caption(TEXT("ROLE"),X+177,Y+98,14,94,Amber);
    Caption(TEXT("HEALTH"),X+270,Y+98,14,99,Amber);
    Caption(TEXT("BEARING"),X+396,Y+98,14,91,Amber);
    Caption(Day || Result ? TEXT("VOTE"):TEXT("STATUS"),X+495,Y+98,14,86,Amber);
    for (int32 I=0; I<Watch::PlayerCount; ++I)
    {
        const float Row=Y+131+I*36;
        const auto& A=T.members[I];
        const auto& P=Match.players[I];
        if (I==Slot || !(I%2))
            Block(X+24,Row-17,564,34,I==Slot ? FLinearColor(.024f,.17f,.15f,.78f):FLinearColor(.043f,.086f,.082f,.57f));
        if (I==Slot) Block(X+24,Row-17,3,34,Mint);
        Caption(Name(I),X+37,Row,18,123,P.active ? Paper:Mist);
        if (!P.active)
        {
            Caption(TEXT("Open"),X+177,Row,16,88,Mist);
            continue;
        }
        const TCHAR* Duty=I==Slot ? (I==0 ? TEXT("You · Host"):TEXT("You")) :
            (I==0 ? TEXT("Host"):TEXT("Guest"));
        Caption(Duty,X+177,Row,16,87,I==Slot ? Mint:Mist);
        Health(I,X+270,Row,105);
        if (I!=Slot)
        {
            Compass(A,X+409,Row);
            Caption(FString::Printf(TEXT("%d m"),FMath::RoundToInt(A.metres)),X+431,Row,16,50,Mist);
        }
        const TCHAR* State=P.depart ? TEXT("Travel") : Match.canDepart() && P.ready ? TEXT("Restart") : Day || Result ? (P.ready ? TEXT("Ready"):TEXT("Waiting")) :
            A.care==R::Care::Returning ? TEXT("Returning") :
            A.care==R::Care::Critical ? TEXT("Critical") :
            A.care==R::Care::Hurt ? TEXT("Hit") :
            P.magic.ward>0 ? TEXT("Warding") : TEXT("On watch");
        Caption(State,X+495,Row,16,85,(Day || Result) ? (P.ready || P.depart ?Mint:Mist):Color(A));
    }
    Block(X+24,Y+482,564,1,Rule);
    Caption(TEXT("The watch stays live. Fallen allies return automatically."),X+37,Y+503,17,533,Paper);
    Caption(TEXT("Steam guests can recover a kit within 2 minutes if a post is free."),
        X+37,Y+526,15,538,Mist);
}
