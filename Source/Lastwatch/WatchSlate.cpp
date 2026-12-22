#include "WatchHUD.h"
#include "WatchController.h"
#include "WatchParty.h"
#include "WatchGame.h"
#include "Mercy.h"
#include "LetterCache.h"
#include "FerryLink.h"
#include "JoSong.h"
#include "FieldAdvice.h"
#include "SixTicketStory.h"
#include "MailRun.h"
#include "WatchGuide.h"
#include "Wayline.h"
#include "Engine/World.h"

namespace WatchSlateUI
{
    constexpr int32 LettersFirst = Watch::Mercy::SiteCount+3;
    constexpr int32 PostEntry = LettersFirst+Watch::Letters::Count;
    constexpr int32 DispatchEntry = PostEntry+1;
    static_assert(DispatchEntry==Watch::FieldNotes::HomeEntries);
    using Color = FLinearColor;
    const Color Black(.004f,.010f,.011f), Enamel(.008f,.030f,.032f), Deep(.006f,.019f,.022f);
    const Color Rail(.107f,.066f,.033f), Edge(.38f,.224f,.086f), Brass(.75f,.46f,.178f);
    const Color Gold(1.f,.72f,.326f), Cream(1.f,.94f,.797f), Mist(.59f,.741f,.697f);
    const Color Etch(.064f,.162f,.159f), Sea(.173f,.905f,.694f), Aqua(.027f,.178f,.154f);
    const Color Panel(.013f,.058f,.059f), Hot(.035f,.113f,.105f), Alert(1.f,.364f,.176f);
    const Color Paper(.784f,.617f,.387f), Ink(.026f,.030f,.023f), Oxide(.187f,.076f,.021f);

    struct FRegion
    {
        float X, Y, Width, Height;
        bool Contains(float Px, float Py) const
        {
            return Px >= X && Px < X+Width && Py >= Y && Py < Y+Height;
        }
    };

    // One layout for both interaction and drawing. These indices are the
    // controller's page, module, navigation and notebook actions.
    static FRegion Region(int32 Page, int32 Id, bool Away=false)
    {
        if (Id >= 0 && Id < 4) return {126.f + Id*259.f, 126, 251, 49};
        if (Id == 10) return {1032, 66, 122, 42};
        if (Page == 0 && Id >= 4 && Id < 8) return {126, 232.f+(Id-4)*87.f, 656, 79};
        if (Page >= 2)
        {
            if (Id == 8 || Id == 9) return {Id == 8 ? 519.f : 983.f, 514, 136, 42};
            const int32 Entries = Watch::FieldNotes::entries(Page,Away);
            const float Spacing = Watch::FieldNotes::rowHeight(Page,Away);
            if (Id >= 11 && Id < 11+Entries) return {126, 232.f+(Id-11)*Spacing, 320, Spacing-3.f};
        }
        return {};
    }

    static int32 Tally(std::uint64_t Mask)
    {
        int32 Total = 0;
        while (Mask) { ++Total; Mask &= Mask-1; }
        return Total;
    }

    static FString Words(const char* Text)
    {
        return Text ? FString(UTF8_TO_TCHAR(Text)) : FString();
    }

    // A strip chart for the gorge. Distances follow the bends of the
    // road, not a straight line through the rocks to the gate.
    static float RoadDistance(float At)
    {
        namespace Path=Watch::Road;
        float Metres=0.f;
        for(float X=Path::Finish;X<At;X+=1.f)
        {
            const float Next=FMath::Min(At,X+1.f);
            Metres+=FMath::Sqrt(FMath::Square(Next-X)+FMath::Square(Path::center(Next)-Path::center(X)));
        }
        return Metres;
    }

    // Break on whole words, allowing a little more room for narrow letters.
    // Caption still uses the font's real metrics when fitting each line.
    static TArray<FString> Lines(const FString& Text)
    {
        TArray<FString> Tokens, Result;
        Text.ParseIntoArrayWS(Tokens);
        FString Row;
        int32 Units = 0;
        for (const FString& Token : Tokens)
        {
            int32 Add = 2;
            for (const TCHAR C : Token)
                Add += (C == 'i' || C == 'l' || C == '.' || C == ',') ? 1 :
                       (C == 'w' || C == 'm' || C == 'W' || C == 'M') ? 3 : 2;
            if (Units+Add > 105 && !Row.IsEmpty())
            {
                Result.Add(Row);
                Row.Reset();
                Units = 0;
            }
            if (!Row.IsEmpty()) Row += TEXT(" ");
            Row += Token;
            Units += Add;
        }
        if (!Row.IsEmpty()) Result.Add(Row);
        return Result;
    }
}

int32 AWatchHUD::SlateHover(AWatchController& PC) const
{
    const UWatchParty* Party = PC.GetGameInstance<UWatchParty>();
    float X=0, Y=0;
    if (!Party || Unit <= 0.f || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    X = X/Unit - (W-1280.f)*.5f;
    Y = Y/Unit - (H-720.f)*.5f;
    const auto* View=PC.ViewMatch();
    const bool Away=View && View->wayline;
    const int32 Entries=Watch::FieldNotes::entries(Party->SlatePage,Away);
    for (int32 I=0; I<11+Entries; ++I)
        if (WatchSlateUI::Region(Party->SlatePage,I,Away).Contains(X,Y)) return I;
    return INDEX_NONE;
}

void AWatchHUD::DrawSlate(AWatchController& PC, const UWatchParty& Party,
                          const Watch::Match& Match, int32 Slot)
{
    using namespace WatchSlateUI;
    using Kit = Watch::FieldSlate;
    namespace Post=Watch::MailRun;
    namespace Lineside=Watch::Wayline;
    if (Slot < 0 || Slot >= Watch::PlayerCount) return;
    const auto& Local = Match.players[Slot];
    const auto& Device = Local.slate;
    const bool Away=Match.wayline;
    const unsigned ArchiveSeed=Away ? Match.homeSeed:Match.seed;
    const int32 Page = FMath::Clamp(int32(Party.SlatePage),0,3);
    const int32 Hover = SlateHover(PC);
    const bool bDay = Match.phase == Watch::Phase::Day;
    const bool bNight = Match.phase == Watch::Phase::Night;
    const float X0 = (W-1280.f)*.5f, Y0 = (H-720.f)*.5f;
    const auto Box = [&](float X,float Y,float DX,float DY,Color C) { Block(X0+X,Y0+Y,DX,DY,C); };
    const auto Line = [&](float X,float Y,float X2,float Y2,Color C,float Weight=1.f)
        { Stroke(X0+X,Y0+Y,X0+X2,Y0+Y2,C,Weight); };
    const auto Text = [&](const FString& S,float X,float Y,float Size,float Width,Color C,bool Center=false)
        { Caption(S,X0+X,Y0+Y,Size,Width,C,Center); };
    const auto Ring = [&](float X,float Y,float Radius,Color C,float Weight=1.f,int32 N=20)
    {
        float PX=X+Radius, PY=Y;
        for (int32 I=1; I<=N; ++I)
        {
            const float A = I*2.f*UE_PI/N;
            const float TX=X+Radius*FMath::Cos(A), TY=Y+Radius*FMath::Sin(A);
            Line(PX,PY,TX,TY,C,Weight);
            PX=TX; PY=TY;
        }
    };
    const auto Key = [&](const FString& Label,float X,float Y,float Width,Color Tint,Color Surface)
    {
        Box(X,Y-12,Width,24,Tint);
        Box(X+1,Y-11,Width-2,21,Surface);
        Text(Label,X+Width*.5f,Y,16,Width-6,Tint,true);
    };

    // Brass frame, dark enamel, recessed glass, worn edges and slotted rivets.
    Block(0,0,W,H,Color(.001f,.005f,.007f,.65f));
    Box(94,43,1110,658,Color(0,0,0,.55f));
    Box(82,28,1116,664,Black);
    Box(85,31,1110,658,Edge);
    Box(87,33,1106,654,Rail);
    Box(101,47,1078,626,Black);
    Box(105,51,1070,618,Enamel);
    Box(89,33,1102,2,Brass);
    Box(103,49,1074,1,Brass);
    Box(103,669,1074,2,Edge);
    for (int32 Side : {-1,1})
    {
        const float X=640+Side*546.f;
        Box(X-4,143,9,92,Black);
        Box(X-4,488,9,92,Black);
        for (int32 J=0; J<10; ++J)
        {
            Box(X-4,146+J*9.f,9,4,Edge);
            Box(X-4,491+J*9.f,9,4,Edge);
        }
        for (float Y : {41.f,360.f,679.f})
        {
            Ring(X,Y,6,Black,2,12);
            Ring(X,Y,4,Brass,2,12);
            Line(X-3,Y+Side*2,X+3,Y-Side*2,Black,2);
        }
        for (int32 I=0; I<57; ++I)
        {
            const float PX=128.f+((I*139+Side*47+990)%1009);
            const float PY=360.f+Side*(319.f+(I*37)%8);
            Line(PX,PY,PX+(I*13)%22,PY+Side*(I%3),I%3?Edge:Black);
        }
    }
    Box(107,52,1066,69,Deep);
    RealmMark(X0+154,Y0+86,19);
    Text(TEXT("Field Slate"),193,86,36,222,Cream);
    Box(401,70,1,33,Etch);
    const int32 Secs = FMath::Max(0,FMath::CeilToInt(Match.nightLeft));
    const FString Phase = bNight ? FString::Printf(TEXT("Night %d    %d:%02d"),Match.worldDay(),Secs/60,Secs%60) :
        bDay ? FString::Printf(TEXT("Day %d"), Match.worldDay()) : FString(TEXT("Watch ended"));
    Text(Phase,428,86,21,162,bNight ? Gold : Cream);
    const Color CoreTint = Match.core > 30.f ? Sea : Alert;
    Text(FString::Printf(TEXT("Beacon   %d%%"),FMath::RoundToInt(Match.core)),618,80,18,155,CoreTint);
    Meter(X0+618,Y0+97,137,Match.core*.01f,CoreTint);
    for (int32 I=0; I<4; ++I)
        Box(799.f+I*8,78,5,17,Local.charges >= (I+1)*Kit::Cost ? Gold : Edge);
    Text(FString::Printf(TEXT("%d %s"),Local.charges,Local.charges==1?TEXT("charge"):TEXT("charges")),
         844,86,21,165,Gold);
    const FRegion Exit = Region(Page,10);
    Box(Exit.X,Exit.Y,Exit.Width,Exit.Height,Hover==10?Hot:Panel);
    Key(TEXT("Esc"),1042,87,39,Hover==10?Gold:Mist,Deep);
    Text(TEXT("Close"),1092,87,17,56,Hover==10?Gold:Cream);

    const TCHAR* Tabs[] = {TEXT("Workbench"),TEXT("Field chart"),TEXT("Rumor log"),TEXT("Journal")};
    for (int32 I=0; I<4; ++I)
    {
        const FRegion R=Region(Page,I);
        const bool Active=I==Page;
        const Color Tint=Active?Gold:Hover==I?Sea:Mist;
        Box(R.X,R.Y,R.Width,R.Height,Active?Color(.135f,.086f,.039f):Hover==I?Hot:Panel);
        Box(R.X,R.Y+R.Height-3,R.Width,3,Active?Brass:Hover==I?Sea:Etch);
        if (Active) Box(R.X+4,R.Y+R.Height-3,47,3,Gold);
        Key(FString::FromInt(I+1),R.X+15,R.Y+23,26,Tint,Deep);
        Text(Tabs[I],R.X+56,R.Y+23,23,177,Active?Cream:Tint);
    }

    // Common navigation strip.
    Box(126,593,1028,1,Etch);
    Key(TEXT("Tab"),126,625,47,Mist,Deep);
    Text(TEXT("Next page"),185,625,18,125,Cream);
    if (Page >= 2)
    {
        Key(TEXT("Left"),333,625,48,Mist,Deep);
        Key(TEXT("Right"),388,625,56,Mist,Deep);
        Text(TEXT("Browse entries"),457,625,18,154,Cream);
        if(Page==3)
        {
            Text(TEXT("Shared    Relics and dispatches"),620,614,15,299,Sea);
            Text(TEXT("Yours      Letters and valley notes"),620,636,15,299,Mist);
        }
    }
    else Text(Page==0?TEXT("Select a part or press its letter to craft."):
                       Away && Device.has(Kit::Chart) ? TEXT("Relay letters match the gates they call at dusk.") :
                       Local.outside() && Device.has(Kit::Chart) ? TEXT("The postmarks belong to everyone on this watch.") :
                       TEXT("Only places you visit with the chart fitted appear here."),
              333,625,18,555,Mist);
    const int32 Health = FMath::Clamp(FMath::RoundToInt(Local.hp),0,100);
    const Color LifeTint = Health>30 ? Sea : Alert;
    Box(935,622,16,5,LifeTint);
    Box(940.5f,616.5f,5,16,LifeTint);
    Text(FString::Printf(TEXT("Health   %d"),Health),963,625,18,138,LifeTint);
    for (int32 I=0; I<5; ++I) Box(1110+I*9.f,617+I%2*3.f,4,16-I%2*6.f,Etch);

    if (Page == 0)
    {
        const bool Near = Kit::atBeacon(Local.x,Local.y);
        const bool bReady = bDay && Local.hp>0 && Near;
        Text(TEXT("Fit the slate"),126,204,25,245,Cream);
        Text(FString::Printf(TEXT("%d charges each    /    Daylight at the beacon"),Kit::Cost),
             373,205,18,409,Gold);
        const TCHAR* Shortcuts[] = {TEXT("Q"),TEXT("W"),TEXT("E"),TEXT("R")};
        const TCHAR* Names[] = {TEXT("Slate body"),TEXT("Rumor log"),TEXT("Field chart"),
            Away ? TEXT("Relay detector"):TEXT("Relic detector")};
        const TCHAR* Purpose[] = {TEXT("Holds the three optional modules."),
            TEXT("Records conversations you hear."),
            TEXT("Marks ground and landmarks you visit."),
            Away ? TEXT("Senses unlit relays within 8 m."):TEXT("Senses unclaimed relics within 8 m.")};
        for (int32 I=0; I<4; ++I)
        {
            const int32 Part = 1 << I;
            const FRegion R = Region(Page,4+I);
            const bool bHot = Hover==4+I;
            const bool Fitted = Device.has(Part);
            const bool Allowed = Local.hp > 0 && Device.canCraft(Part,Local.charges,bDay,Local.x,Local.y);
            const Color Tint = Fitted ? Sea : Allowed ? Gold : Mist;
            const float Mid = R.Y+39.f;
            Box(R.X,R.Y,R.Width,R.Height,bHot?Hot:Panel);
            Box(R.X,R.Y,3,R.Height,Fitted?Sea:Allowed?Brass:Etch);
            Box(R.X+3,R.Y,R.Width-3,1,bHot?Tint:Etch);
            Key(Shortcuts[I],142,Mid,30,Tint,Deep);
            const float CX=210;
            // Distinct engraved silhouettes for the mounts, not font glyphs.
            if (I==0)
            {
                Box(CX-18,Mid-13,36,27,Tint);
                Box(CX-16,Mid-11,32,23,Deep);
                RealmMark(X0+CX,Y0+Mid,8);
            }
            else if (I==1)
            {
                Box(CX-12,Mid-16,26,32,Tint);
                Box(CX-10,Mid-14,22,28,Deep);
                for (int32 J=-1; J<=1; ++J)
                {
                    Box(CX-16,Mid+8*J,8,2,Tint);
                    Box(CX-4,Mid+8*J,12,1,Tint);
                }
            }
            else if (I==2)
            {
                for (int32 J=0; J<=3; ++J)
                {
                    const float TX=CX-17+J*11.f, TY=Mid+(J%2?-3.f:3.f);
                    Line(TX,TY-12,TX,TY+12,Tint,1.6f);
                    if (J<3) for (float End : {-12.f,12.f})
                        Line(TX,TY+End,TX+11,2*Mid-TY+End,Tint,1.6f);
                }
            }
            else
            {
                Ring(CX,Mid,16,Tint,1.5f);
                Line(CX,Mid,CX+8,Mid-9,Tint,2);
                Diamond(X0+CX,Y0+Mid,3,Tint);
                Box(CX-17,Mid+15,34,3,Tint);
            }
            Text(Names[I],248,Mid-12,23,323,Cream);
            Text(Purpose[I],248,Mid+14,17,340,Mist);
            const TCHAR* StateText = Fitted ? TEXT("Fitted") : !Device.has(Kit::Device) && I ?
                TEXT("Fit body first") : !bDay ? TEXT("Daylight only") : !Near ? TEXT("Go to beacon") :
                Local.hp<=0 ? TEXT("Recover first") : Local.charges<Kit::Cost ? TEXT("Need charges") :
                I==0 ? TEXT("Craft body") : TEXT("Fit module");
            Box(603,Mid-19,162,38,Allowed?(bHot?Gold:Brass):Fitted?Aqua:Deep);
            if (Fitted)
            {
                Line(620,Mid,625,Mid+5,Sea,2);
                Line(625,Mid+5,636,Mid-7,Sea,2);
            }
            Text(StateText,Fitted?695:684,Mid,19,145,Allowed?Black:Tint,true);
        }

        const bool HasSensor = Device.has(Kit::Detector);
        const float Strength = HasSensor && Match.seed ?
            Device.signal(Local.x,Local.y,Match.map,Match.fieldMask()) : 0.f;
        Box(803,197,351,377,Deep);
        Box(804,197,349,2,Edge);
        Box(804,572,349,2,Edge);
        Text(Away ? TEXT("RELAY DETECTOR"):TEXT("RELIC DETECTOR"),979,230,18,280,HasSensor?Cream:Mist,true);
        // A brass pivot below a graduated arc. The needle reads amplitude,
        // independent of the player's orientation or the direction of a find.
        constexpr float AX=979, AY=384;
        const auto Angle = [](float Value){ return -2.76f+2.3784f*Value; };
        for (int32 I=0; I<=48; ++I)
        {
            const float T=I/48.f, A=Angle(T), C=FMath::Cos(A), S=FMath::Sin(A);
            const float Inside=I%8==0?107.f:I%2==0?114.f:119.f;
            const Color Tint = !HasSensor ? Etch : Strength>0 && T<=Strength ? Sea : I%8==0 ? Gold : Edge;
            Line(AX+Inside*C,AY+Inside*S,AX+124*C,AY+124*S,Tint,I%8==0?2.6f:1.3f);
            if (I)
            {
                const float Prev=Angle((I-1)/48.f);
                Line(AX+129*FMath::Cos(Prev),AY+129*FMath::Sin(Prev),AX+129*C,AY+129*S,
                     HasSensor?Edge:Etch,1.2f);
            }
        }
        Text(TEXT("Far"),858,364,16,61,Mist,true);
        Text(TEXT("Near"),1098,364,16,65,Mist,true);
        if (HasSensor)
        {
            const float A=Angle(Strength), C=FMath::Cos(A), S=FMath::Sin(A);
            Line(AX-12*C,AY-12*S,AX+106*C,AY+106*S,Gold,2.6f);
            Line(AX,AY,AX+65*C,AY+65*S,Brass,5);
        }
        else RealmMark(X0+AX,Y0+325,26);
        Ring(AX,AY,8,Edge,4);
        Ring(AX,AY,4,Gold,3);
        const TCHAR* Reading = !HasSensor ? TEXT("Not fitted") : Away && Match.relays==Lineside::All ?
            TEXT("All relays lit") : Strength <= 0 ? TEXT("No signal") :
            Strength<.34f ? TEXT("Faint signal") : Strength<.67f ? TEXT("Steady signal") : TEXT("Strong signal");
        Text(Reading,AX,422,24,308,Strength>0?Sea:Mist,true);
        Box(820,453,317,1,Etch);
        Text(!bDay ? TEXT("Return in daylight") : !Near ? TEXT("Away from beacon") :
             bReady ? TEXT("Beacon in reach") : TEXT("Recover first"),AX,478,20,306,bReady?Sea:Gold,true);
        if (Local.charges<Kit::Cost)
        {
            Text(TEXT("Mira gives 8 charges each day."),AX,517,18,317,Cream,true);
            Text(Local.talked==Match.day ? TEXT("You took today's supply.") :
                 FString::Printf(TEXT("Press %s beside her in daylight."),*Party.Keys.Short(EWatchKey::Use)),
                 AX,542,17,317,Mist,true);
        }
        else
        {
            Text(TEXT("Use your own charges to craft."),AX,517,18,317,Cream,true);
            Text(TEXT("Keep some for elemental rounds."),AX,542,17,317,Mist,true);
        }
        return;
    }

    if ((Page==1 && !Device.has(Kit::Chart)) || (Page==2 && !Device.has(Kit::Log)))
    {
        // A closed instrument cover never draws the map or reads NPC text.
        Box(126,199,1028,375,Deep);
        for (int32 I=0; I<36; ++I)
        {
            const float A=I*UE_PI/18.f, C=FMath::Cos(A), S=FMath::Sin(A);
            const float Extend=I%3?53.f:59.f;
            Line(640+48*C,300+48*S,640+Extend*C,300+Extend*S,I%3?Edge:Brass,1.5f);
        }
        RealmMark(X0+640,Y0+300,30);
        Text(Page==1 ? TEXT("Chart not fitted") : TEXT("Rumor log not fitted"),640,399,31,674,Cream,true);
        Text(Page==1 ? TEXT("Fit a chart to record your own route and the landmarks you approach.") :
             TEXT("Fit a log, then ask Mira to repeat her tip. Only conversations you hear will appear."),
             640,443,20,897,Mist,true);
        Text(TEXT("Choose 1 for the workbench. Craft at the beacon during daylight."),640,505,20,851,Gold,true);
        return;
    }

    if (Page==1 && !Away && Local.outside())
    {
        // Off the village grid, use only the return bearing and stops a
        // member of this watch has actually opened. No unseen marker or
        // terrain is plotted, even when the party already knows the seed.
        const float Position=RoadDistance(FMath::Min(Local.x,Watch::Road::End));
        const int32 Home=FMath::Max(1,FMath::RoundToInt(Position));
        const int32 Found=FMath::Clamp(Match.mail-int32(Post::First),0,3);
        const float Span=RoadDistance(Watch::Road::End);
        constexpr float Left=174, Run=552, Base=380;
        const float Here=Left+Run*Position/Span;
        float Stations[3]={};
        float Furthest=Position;
        for(int32 I=0;I<Found;++I)
        {
            Stations[I]=RoadDistance(Post::spot(Match.seed,Post::First+I).x);
            Furthest=FMath::Max(Furthest,Stations[I]);
        }
        Box(126,202,648,372,Deep);
        Box(126,202,648,2,Edge);
        Text(TEXT("Bracken Gorge"),151,237,28,287,Cream);
        Text(FString::Printf(TEXT("%d m to Mercy"),Home),525,237,25,223,Sea);
        Line(151,268,748,268,Etch);
        for(int32 I=0;I<=FMath::FloorToInt(Furthest/5.f);++I)
        {
            const float X=Left+Run*(5.f*I)/Span;
            const float MarkHeight=I%2 ? 5.f:9.f;
            Line(X,Base-MarkHeight,X,Base+MarkHeight,I%2 ? Etch:Edge,1.5f);
        }
        Line(Left,Base,Left+Run*Furthest/Span,Base,Edge,3);
        Line(Left,Base,Here,Base,Sea,3);
        // Striped gate, a hanging seal for each known stop and a moving
        // compass needle. Above and below stay clear even at the same X.
        for(float X:{Left-5.f,Left+5.f})
        {
            Box(X-3,Base-14,6,29,Alert);
            Box(X-3,Base-8,6,5,Cream);
        }
        Text(TEXT("Mercy"),Left,444,18,90,Gold,true);
        for(int32 I=0;I<Found;++I)
        {
            const float X=Left+Run*Stations[I]/Span;
            Line(X,Base,X,Base+31,Brass,2);
            Ring(X,Base,5,Deep,5);
            Diamond(X0+X,Y0+Base,5,Gold);
            Ring(X,Base+45,14,Brass,2);
            Text(FString::FromInt(I+1),X,Base+45,17,22,Gold,true);
            Text(FString::Printf(TEXT("%d m"),FMath::RoundToInt(Stations[I])),X,Base+77,16,59,Mist,true);
        }
        Line(Here,Base-9,Here,Base-43,Sea,2);
        Ring(Here,Base-43,7,Sea,2);
        Text(TEXT("You"),Here,Base-72,19,72,Sea,true);
        const float Sign=FMath::Cos(FMath::DegreesToRadians(Local.yaw))<0.f ? -1.f:1.f;
        for(float S:{-1.f,1.f}) Line(Here+Sign*8,Base-43+S*6,Here+Sign*17,Base-43,Sea,2);
        Line(151,493,748,493,Etch);
        const FString Direction=Match.recall ? FString(TEXT("The watch has called you home.")) :
            Match.mail==Post::Delivered ? FString(TEXT("June's posthorn is on Mercy's beacon.")) :
            Match.mail==Post::Return ? Words(Post::hint(Match.seed,Match.mail)) :
            Match.mail>=Post::First ? TEXT("Uphill    /    ")+Words(Post::hint(Match.seed,Match.mail)) :
            FString(TEXT("Follow the lamps downhill to Mercy."));
        Text(Direction,450,532,21,585,Match.recall ? Gold:Cream,true);

        Box(795,202,359,372,Panel);
        Box(795,202,359,2,Brass);
        Text(TEXT("Postmarks"),816,238,24,199,Cream);
        Text(FString::Printf(TEXT("%d of 3"),Found),1046,238,19,92,Gold);
        const TCHAR* Marks[]={TEXT("A child's letter"),TEXT("The wire reel"),TEXT("June's pouch")};
        for(int32 I=0;I<3;++I)
        {
            const float Mid=304.f+68.f*I;
            Line(816,Mid-34,1132,Mid-34,Etch);
            Ring(841,Mid,15,I<Found ? Brass:Etch,2);
            Text(FString::FromInt(I+1),841,Mid,18,27,I<Found ? Gold:Mist,true);
            Text(I<Found ? Marks[I]:TEXT("Uncollected"),878,Mid,19,245,I<Found ? Cream:Mist);
        }
        Line(816,479,1132,479,Etch);
        Text(TEXT("Read the letters again in"),817,514,17,305,Mist);
        Text(TEXT("Journal    /    The Last Pickup"),817,540,18,313,Gold);
        return;
    }

    if (Page==1)
    {
        constexpr float GX=146, GY=204, CellW=62, CellH=61.5f;
        constexpr float MapW=CellW*Kit::Columns, MapH=CellH*Kit::Rows;
        Box(GX-3,GY-3,MapW+6,MapH+6,Edge);
        Box(GX-2,GY-2,MapW+4,MapH+4,Black);
        // +X is right and +Y is down. The map and heading arrow therefore
        // rotate in the same sense as the first-person camera.
        for (int32 Row=0; Row<Kit::Rows; ++Row)
            for (int32 Col=0; Col<Kit::Columns; ++Col)
            {
                const int32 Id=Row*Kit::Columns+Col;
                const float X=GX+Col*CellW, Y=GY+Row*CellH;
                const bool bSeen=(Device.visited & (std::uint64_t{1} << Id)) != 0;
                Box(X,Y,CellW-1,CellH-1,bSeen ? Color(.061f,.176f,.146f) : Deep);
                if (!bSeen)
                {
                    const float MX=X+CellW*.5f, MY=Y+CellH*.5f;
                    Line(MX-3,MY,MX+3,MY,Etch);
                    Line(MX,MY-3,MX,MY+3,Etch);
                    continue;
                }
                // Fine ink hatching only on explored paper. These accents are
                // decorative, independent of the seed and of unseen objects.
                for (int32 J=0; J<4; ++J)
                {
                    const float PX=X+5.f+(Id*17+J*11)%43, PY=Y+8.f+(Id*7+J*23)%44;
                    Line(PX,PY,PX+6,PY-3,Color(.115f,.244f,.185f));
                }
                for (int32 D : {-1,1})
                {
                    const float YY=D<0?Y:Y+CellH-1, XX=D<0?X:X+CellW-1;
                    if ((D<0?Row==0:Row==Kit::Rows-1) || !(Device.visited & (std::uint64_t{1}<<(Id+D*Kit::Columns))))
                        Line(X,YY,X+CellW-1,YY,Mist);
                    if ((D<0?Col==0:Col==Kit::Columns-1) || !(Device.visited & (std::uint64_t{1}<<(Id+D))))
                        Line(XX,Y,XX,Y+CellH-1,Mist);
                }
            }
        for (int32 I=0; I<Kit::Columns; ++I)
            Text(FString::Chr(TCHAR('A'+I)),GX+(I+.5f)*CellW,GY-12,14,45,Mist,true);
        for (int32 I=0; I<Kit::Rows; ++I)
            Text(FString::FromInt(I+1),GX-13,GY+(I+.5f)*CellH,14,18,Mist,true);

        Box(795,202,359,372,Deep);
        Text(Away ? Words(Lineside::outpost(Match.seed)):FString(TEXT("Surveyed")),814,225,23,175,Cream);
        Text(FString::Printf(TEXT("%d / 60 cells"),Tally(Device.visited)),1003,225,18,138,Sea);
        Meter(814+X0,244+Y0,317,Tally(Device.visited)/60.f,Sea);
        const auto MapX = [&Match](float X)
        {
            const float West=Watch::Wild::westLimit(Match.seed);
            return GX+FMath::Clamp((X-West)/(31.f-West),0.f,1.f)*MapW;
        };
        const auto MapY = [&Match](float Y)
        {
            const float HalfSpan=Match.map.sides();
            return GY+FMath::Clamp((Y+HalfSpan)/(2.f*HalfSpan),0.f,1.f)*MapH;
        };
        if(Match.map.market())
        {
            // Stamp only services actually used by the party on a surveyed
            // square. No other shop, relic or unexplored terrain leaks in.
            for(int32 I=0;I<Watch::Market::Places;++I)
            {
                if(!(Match.marketBook & (1u<<I))) continue;
                const auto Counter=Watch::Market::servicePoint(I);
                const float X=MapX(Counter.x),Y=MapY(Counter.y);
                const int32 Col=FMath::Clamp(int32((X-GX)/CellW),0,Kit::Columns-1);
                const int32 Row=FMath::Clamp(int32((Y-GY)/CellH),0,Kit::Rows-1);
                if(!(Device.visited&(std::uint64_t{1}<<(Row*Kit::Columns+Col))))continue;
                const auto Stamp=I<Watch::Market::Count ? Gold:Sea;
                Line(X-4,Y+3,X-4,Y-1,Stamp); Line(X-4,Y-1,X,Y-4,Stamp);
                Line(X,Y-4,X+4,Y-1,Stamp); Line(X+4,Y-1,X+4,Y+3,Stamp);
                Line(X-4,Y+3,X+4,Y+3,Stamp);
            }
        }
        const TCHAR* Labels[] = {TEXT("Beacon"), TEXT("Barricade A"), TEXT("Barricade B"), TEXT("Barricade C"),
            TEXT("Sunreed"), TEXT("Mira"), Away ? TEXT("Wagon stop"):TEXT("Village well"), TEXT("Roadside camp")};
        const float PX=MapX(FMath::Min(Local.x,Watch::Road::Finish)), PY=MapY(Local.y);
        Watch::FieldNotes::Mark Marks[Kit::SiteCount];
        int32 Visible[Kit::SiteCount];
        int32 Known=0;
        for(int32 Id=0;Id<Kit::SiteCount;++Id)
        {
            Watch::Wild::Point P;
            if(Id==Kit::Camp && Match.choice==2) continue;
            if(!Device.location(Id,Match.map,P)) continue;
            Visible[Known]=Id;
            Marks[Known++]={MapX(P.x),MapY(P.y)};
        }
        for (int32 Row=0; Row<Known; ++Row)
        {
            const int32 Id=Visible[Row];
            const bool bRelic=Id>=Kit::Relic0;
            const bool bTaken=bRelic && (Match.fieldMask() & (1 << (Id-Kit::Relic0)));
            const Color Tint=bRelic?(bTaken?(Away?Sea:Mist):Gold):Cream;
            const auto Site=Marks[Row];
            const auto LabelAt=Watch::FieldNotes::label(Site,{PX,PY},{GX,GY},{GX+MapW,GY+MapH},Marks,Known);
            const float X=LabelAt.x, Y=LabelAt.y;
            Marks[Row]=LabelAt;
            if(X!=Site.x || Y!=Site.y)
            {
                Line(Site.x,Site.y,X,Y,Black,4);
                Line(Site.x,Site.y,X,Y,Tint,1.5f);
                Diamond(X0+Site.x,Y0+Site.y,3,Tint);
            }
            const FString Num=FString::FromInt(Row+1);
            Box(X-11,Y-11,22,22,Black);
            Box(X-10,Y-10,20,20,Tint);
            Text(Num,X,Y,15,18,Black,true);
            const float LY=266.f+Row*23.f;
            Text(Num,830,LY,16,27,Tint,true);
            Line(851,LY-6,851,LY+6,Etch);
            FString Label=bRelic ? (bTaken?TEXT("Recovered relic"):TEXT("Relic")) : Labels[Id];
            if (bRelic && Away)
            {
                const int32 Lane=Id-Kit::Relic0;
                Label=FString::Printf(TEXT("%c    %s    /    %s"),TCHAR('A'+Lane),
                    *Words(Lineside::relay(Lane)),bTaken?TEXT("Lit"):TEXT("Dark"));
            }
            if (Away && Id==Kit::Well && Match.wagon) Label+=TEXT("    /    Unpacked");
            Text(Label,869,LY,17,247,Tint);
        }
        if (Known==0)
        {
            Text(TEXT("No landmarks yet"),974,355,22,308,Cream,true);
            Text(TEXT("Approach a site to mark it."),974,388,18,315,Mist,true);
        }
        const float Facing=FMath::DegreesToRadians(Local.yaw);
        const float DX=FMath::Cos(Facing), DY=FMath::Sin(Facing);
        Ring(PX,PY,14,Deep,5);
        Ring(PX,PY,14,Sea,2.5f);
        for (int32 Side : {-1,1})
        {
            const float X=PX+11*DX+Side*9*DY, Y=PY+11*DY-Side*9*DX;
            Line(X,Y,PX+24*DX,PY+24*DY,Deep,6);
            Line(X,Y,PX+24*DX,PY+24*DY,Sea,3);
        }
        Line(814,522,1132,522,Etch);
        Ring(830,548,7,Sea,2);
        Line(830,541,830,534,Sea,2);
        Text(TEXT("You"),852,548,17,95,Sea);
        Box(986,548,84,2,Brass);
        for (int32 I=0; I<=5; ++I) Box(986+I*16.8f,542,1,8,Brass);
        Text(TEXT("5 m"),1085,546,16,53,Gold);
        return;
    }

    // A pencilled journal remains readable before the brass device is built.
    // Look up the current story version on every draw, so newly discovered
    // context changes older pages without granting an unread entry.
    const bool bLog = Page==2;
    const int32 Entries=Watch::FieldNotes::entries(Page,Away);
    const int32 Mask=bLog ? Device.rumors :
        Local.memories | (Match.relics<<Watch::Mercy::SiteCount) | (Local.letters<<LettersFirst) |
        (Match.mail>=Post::Offered ? 1<<PostEntry:0) | (Away ? 1<<DispatchEntry:0);
    const int32 Selected=FMath::Clamp(int32(Party.SlateEntry),0,Entries-1);
    const bool Recorded=(Mask & (1<<Selected)) != 0;
    const TCHAR* Speakers[] = {Away ? TEXT("Mira   /   Day 4"):TEXT("Mira   /   Day 1"),
        Away ? TEXT("Mira   /   Day 5"):TEXT("Mira   /   Day 2"),
        Away ? TEXT("Mira   /   Day 6"):TEXT("Mira   /   Day 3"),TEXT("Ada   /   Camp")};
    const TCHAR* Tips[] = {TEXT("A cord inside the ribs"),TEXT("The drowned"),TEXT("The warden's horn"),TEXT("Low water")};
    const TCHAR* Reports[] = {TEXT("The brass letters"),TEXT("The quiet gates"),TEXT("The warden's horn"),TEXT("A local memory")};
    Text(bLog?TEXT("Conversations"):TEXT("Field notes"),126,206,23,209,Cream);
    Text(FString::Printf(TEXT("%d of %d"),Tally(Mask),Entries),358,206,17,83,Sea);
    FString Heading, Byline, Memo;
    for (int32 I=0; I<Entries; ++I)
    {
        const auto R = Region(Page,11+I,Away);
        const bool bKnown=(Mask & (1<<I)) != 0;
        const bool bSelected=I==Selected;
        const bool bHot=Hover==11+I;
        FString NameText=bLog ? TEXT("Not recorded") : TEXT("Unwritten");
        if (bKnown && bLog)
        {
            NameText=Speakers[I];
            if (bSelected)
            {
                Heading=Away ? Reports[I]:Tips[I];
                Byline=NameText;
                Memo=Words(Away ? Lineside::rumor(Match.seed,I):Watch::rumor(I));
            }
        }
        else if (bKnown && I==PostEntry)
        {
            NameText=TEXT("The Last Pickup");
        }
        else if (bKnown && I==DispatchEntry)
        {
            NameText=TEXT("The Next Light");
        }
        else if (bKnown)
        {
            const bool bLetter=I>=LettersFirst;
            const auto Entry=bLetter ? Watch::Letters::entry(ArchiveSeed,I-LettersFirst,Local.letters) :
                I<4 ? Watch::Mercy::site(I,Local.memories) : Watch::Mercy::relic(I-4,Match.relics);
            NameText=Words(Entry.label);
            const int32 Added=bLetter ? Watch::FerryLink::margin(I-LettersFirst,Local.link) : 0;
            if (Added) NameText+=TEXT("  /  Kit");
            if(I==Watch::Mercy::Chair && Local.song) NameText+=TEXT("  /  Jo");
            if (bSelected)
            {
                Heading=Words(Entry.title);
                Memo=Words(Entry.text);
                if (bLetter)
                {
                    const TCHAR* Arts[]={TEXT("Blood"),TEXT("Lightning"),TEXT("Frost"),TEXT("Flame")};
                    Byline=FString::Printf(TEXT("Bracken Ferry    /    %s    /    %s"),Arts[I-LettersFirst],*NameText);
                    if (Added)
                    {
                        const auto Extra=Watch::FerryLink::entry(Added,Match.choice);
                        Heading=Words(Extra.title);
                        Memo+=TEXT("    /    ")+Words(Extra.text);
                    }
                }
                else
                {
                    Byline=(I<4 ? FString(TEXT("My notes    /    ")) : FString(TEXT("Village finds    /    "))) + NameText;
                    if(I==Watch::Mercy::Radio)
                    {
                        if(const char* Ticket=Watch::SixTicket::inscription(Match,Slot))
                            Memo+=TEXT("    /    ")+Words(Ticket);
                    }
                    if(I==Watch::Mercy::Chair && Local.song)
                    {
                        Heading=Local.song>=Watch::JoSong::Learned ? TEXT("Jo's second helping") : TEXT("Four spoon dents");
                        Memo+=TEXT("    /    ")+Words(Watch::JoSong::journal(Local));
                    }
                }
            }
        }
        Box(R.X,R.Y,R.Width,R.Height,bSelected?Aqua:bHot?Hot:Panel);
        if (bSelected || bHot) Box(R.X,R.Y,3,R.Height,bSelected?Sea:Gold);
        const float Mid=R.Y+R.Height*.5f;
        Text(FString::Printf(TEXT("%02d"),I+1),R.X+29,Mid,16,36,bSelected?Sea:Mist,true);
        Text(NameText,R.X+58,Mid,bLog?19.f:17.f,223,bKnown ? Cream : Mist);
        if (!bLog && I==DispatchEntry)
        {
            const float X=R.X+R.Width-22;
            for(int32 J=0;J<3;++J)
            {
                const float Beam=X+(J-1)*8.f;
                Box(Beam-2,Mid-3-J*1.7f,4,6+J*3.4f,(Match.relays&(1<<J)) ? Sea:Brass);
            }
        }
        else if (!bLog && I==PostEntry)
        {
            const float X=R.X+R.Width-22;
            Ring(X,Mid,7,bKnown?Gold:Etch,2,12);
            if (bKnown)
            {
                Line(X+1,Mid-7,X+9,Mid-7,Gold,2);
                Line(X+9,Mid-10,X+9,Mid-4,Gold,2);
            }
        }
        else if (!bLog && I>=LettersFirst)
        {
            const float X=R.X+R.Width-22;
            Box(X-10,Mid-6,20,12,bKnown?Paper:Etch);
            Line(X-10,Mid-6,X,Mid+1,Ink);
            Line(X,Mid+1,X+10,Mid-6,Ink);
            if (bKnown) Diamond(X0+X,Y0+Mid+1,3,Oxide);
        }
        else if (bKnown) Diamond(X0+R.X+R.Width-22,Y0+Mid,5,bSelected?Sea:Brass);
    }
    if (bLog)
    {
        Box(126,453,320,1,Etch);
        Text(TEXT("Heard something before fitting"),130,484,17,313,Mist);
        Text(TEXT("the log? Ask to hear it again."),130,509,17,313,Mist);
    }
    if (!Recorded)
    {
        Heading=bLog?TEXT("Nothing recorded yet"):TEXT("A blank page");
        Byline=bLog?TEXT("Rumor log"):TEXT("Field journal");
        Memo=bLog && Selected==3 && Match.choice==2 ?
            TEXT("The camp took its market elsewhere when Mercy kept the water in reserve. Ada is traveling with them.") :
            bLog ? TEXT("Talk to people during the day. Your slate records only the words you hear while the log is fitted.") :
            Away && Selected==PostEntry ? TEXT("The watch left Mercy before the post round began. The Next Light holds dispatches from this outpost.") :
            Away ? TEXT("Each keeper had to inspect these finds in Mercy. Another keeper's notes cannot fill your page. Look in The Next Light for outpost news.") :
            Selected==PostEntry ? TEXT("Ask Mira about the road out of Mercy. Look for a red postbox on the striped poles in daylight.") :
            Selected>=LettersFirst ? TEXT("Who rang the bell at Bracken Ferry? Find the red wax seals along the edges of Mercy. Read all four letters yourself, in any order.") :
            Selected<Watch::Mercy::SiteCount && Match.seed ? TEXT("What happened to the last train out of Mercy? Inspect four keepsakes in any order. Each keeper fills these pages for themselves.") :
            TEXT("Look closely at objects left behind in the valley. Your discoveries and the relics your village recovers will fill these pages.");
    }
    if(!bLog && !Away && Match.seed && Selected<Watch::Mercy::SiteCount)
    {
        // Keep the lower margin free for Jo's supper song.
        Byline=TEXT("My notes    /    ")+Words(Watch::FieldAdvice::railway(Local.memories).c_str());
    }

    // The paper sits above the case. A folded corner, ruled lines and two
    // little spine clasps distinguish handwritten notes from the electronics.
    Box(480,207,675,372,Black);
    Box(474,201,676,371,Edge);
    Box(477,204,670,365,Paper);
    Box(478,204,668,2,Cream);
    Box(493,207,1,360,Color(.56f,.34f,.17f));
    for (float Y : {250.f,516.f})
    {
        Box(467,Y-5,33,13,Rail);
        Box(469,Y-5,29,9,Brass);
        Box(470,Y-4,26,2,Gold);
    }
    for (int32 I=0; I<9; ++I)
    {
        Box(1147-4*(9-I),204+4*I,4*(9-I),4,Deep);
        Box(1111,204+4*I,4*I,4,Brass);
    }
    if (!bLog && (Selected==PostEntry || Selected==DispatchEntry) && Recorded)
    {
        // One leaf per journey. A new arrival can read the same dispatch
        // as the crew that received it, never a broadcast still to come.
        const bool Dispatch=Selected==DispatchEntry;
        Text(Dispatch?TEXT("The Next Light"):TEXT("The Last Pickup"),519,232,27,331,Ink);
        Text(Dispatch ? Words(Lineside::outpost(Match.seed)) : FString(TEXT("June's missing daughter")),
            874,232,17,237,Oxide);
        Box(519,253,596,1,Oxide);
        const TCHAR* Sources[]={TEXT("Mira"),TEXT("June"),TEXT("Orra"),TEXT("The reel"),TEXT("The bag"),TEXT("Mercy")};
        const TCHAR* Calls[]={TEXT("Mercy"),TEXT("Arrival"),TEXT("Day 4"),TEXT("Day 5"),TEXT("Day 6")};
        const int32 Begin=Dispatch ? 0 : Match.mail==Post::Offered ? int32(Post::Offered):int32(Post::First);
        const int32 End=Dispatch ? 1+Lineside::lit(Match.relays):FMath::Min(Match.mail,int32(Post::Delivered));
        for(int32 I=0;I<5;++I)
        {
            const int32 Stage=Begin+I;
            const float Mid=275.f+42.f*I;
            Line(519,Mid+21,1115,Mid+21,Color(.52f,.377f,.196f,.55f));
            if(Stage>End) continue;
            // Split on the nearest word boundary. Each unlocked incident
            // keeps its own two lines, including the longest winter letter.
            const FString Story=Words(!Dispatch ? Post::discovery(ArchiveSeed,Stage) :
                Stage==0 ? Lineside::departure(Match.choice) :
                Stage==1 ? Lineside::arrival(Match.seed) : Lineside::broadcast(Match.seed,Stage-1));
            const int32 Middle=Story.Len()/2;
            int32 BreakAt=0;
            for(int32 J=1;J<Story.Len();++J)
                if(Story[J]==TCHAR(' ') && FMath::Abs(J-Middle)<FMath::Abs(BreakAt-Middle)) BreakAt=J;
            Text(Dispatch?Calls[Stage]:Sources[Stage-Post::Offered],520,Mid,16,76,Oxide);
            Text(Story.Left(BreakAt),606,Mid-9,17.5f,506,Ink);
            Text(Story.Mid(BreakAt+1),606,Mid+9,17.5f,506,Ink);
        }
        FString Follow;
        if(Dispatch)
        {
            if(Match.mustLight() || Match.relayLane<0 || Match.relayLane>=Lineside::Count)
                Follow=TEXT("Light one dark relay today. Its letter marks the gate to defend.");
            else
                Follow=FString::Printf(TEXT("Gate %c carries the call. The first three prowlers will hear it."),
                    TCHAR('A'+Match.relayLane));
        }
        else Follow=Match.mail==Post::Delivered ?
            FString(TEXT("The horn calls prowlers toward the sorting shed once each night.")) :
            Away ? FString(TEXT("June's unfinished round is still on the books in Mercy.")) :
            Match.recall ? FString(TEXT("Return to Mercy. The post road opens again in daylight.")) :
            Match.mail==Post::Offered ? FString(TEXT("Find the red postbox on the striped poles in daylight.")) :
            Words(Post::hint(ArchiveSeed,Match.mail));
        Text(Follow,520,483,17,594,Oxide);
    }
    else
    {
        const auto Paragraph=Lines(Memo);
        const float Leading=FMath::Min(31.f,153.f/FMath::Max(1,Paragraph.Num()));
        for (int32 I=0; I<FMath::Max(5,Paragraph.Num()); ++I)
        {
            const float Rule=315.f+Leading*(I+.405f);
            Line(518,Rule,1116,Rule,Color(.52f,.377f,.196f,.55f));
        }
        Text(Byline,520,239,18,449,Oxide);
        Text(FString::Printf(TEXT("%02d  /  %02d"),Selected+1,Entries),1019,239,17,96,Oxide);
        Text(Heading,518,276,30,593,Ink);
        Box(519,299,596,1,Oxide);
        for (int32 I=0; I<Paragraph.Num(); ++I)
            Text(Paragraph[I],520,315+Leading*I,FMath::Min(22.f,Leading-1),595,Ink);
        if (!bLog && Selected>=LettersFirst && Recorded)
        {
            Text(Away && Local.link<Watch::FerryLink::Lent ?
                FString::Printf(TEXT("From the Mercy journal    /    %d of %d ferry letters"),Tally(Local.letters),Watch::Letters::Count) :
                Local.letters==Watch::Letters::All ?
                Words(Watch::FerryLink::next(Local.link)) :
                FString::Printf(TEXT("Letters from the ferry    %d / %d"),Tally(Local.letters),Watch::Letters::Count),
                520,473,18,594,Oxide);
        }
        else if(!bLog && Recorded && Watch::JoSong::byStory(Selected) &&
            (!Away || Local.song) && (Selected==Watch::Mercy::Chair || Local.song<Watch::JoSong::Learned))
        {
            const FString Hint=Away && Local.song<Watch::JoSong::Learned ?
                FString(TEXT("The unfinished verse is back in Mercy.")) : Words(Watch::JoSong::margin(Local));
            Text(Hint,520,473,18,594,Oxide);
        }
        else if (!bLog && Selected>=4 && Recorded)
        {
            const FString Progress=Match.choice ? Words(Watch::Mercy::outcome(Match.choice).notice) :
                Match.relics==7 ? Words(Watch::Mercy::Joined) :
                FString::Printf(TEXT("Relics for the well    %d / 3    /    Shared by the watch"),Match.recovered());
            Text(Progress,520,473,18,594,Oxide);
        }
    }
    Box(519,498,596,1,Oxide);
    for (int32 I : {8,9})
    {
        const FRegion R=Region(Page,I);
        Box(R.X,R.Y,R.Width,R.Height,Hover==I?Hot:Enamel);
        Text(I==8?TEXT("Previous"):TEXT("Next"),R.X+68,R.Y+21,18,110,Hover==I?Gold:Cream,true);
    }
    for (int32 I=0; I<Entries; ++I)
    {
        const float X=818+(I-(Entries-1)*.5f)*21;
        Diamond(X0+X,Y0+535,I==Selected?6:3,I==Selected?Oxide:Edge);
        if (I==Selected) Box(X-2,533,4,4,Oxide);
    }
}
