#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../SculptProfiles.h"
#include "Misc/AutomationTest.h"
#include "../../TownLife.h"
#include "../../FerryLink.h"
#include "../../WatchGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchVillageWork,"Lastwatch.Gameplay.Town.Work",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchVillageWork::RunTest(const FString&)
{
    namespace Life=Watch::TownLife;
    Watch::Brush Art[Life::Count];
    Life::build(Art);
    int32 Pieces=0;
    bool Valid=true,Attached=true,Clear=true,Visibility=true;
    double Span[Life::Workers]={};
    FVector Initial[Life::Workers]={};
    for(const auto& B:Art)
    {
        Valid &= !B.pieces.empty();
        for(const auto& P:B.pieces)
        {
            ++Pieces;
            Valid &= P.sx>0 && P.sy>0 && P.sz>0 && P.kind>=0 && P.kind<Watch::Sculpt::LibraryEnd &&
                FMath::IsFinite(P.x+P.y+P.z+P.sx+P.sy+P.sz+P.yaw+P.pitch+P.roll);
        }
    }
    // Three expressive faces, with four extra joints each. Eye detail
    // reuses the same pigment and smoothed primitive across the crew.
    AddInfo(FString::Printf(TEXT("Town work parts including the shelter and signs: %d"),Pieces));
    TestTrue(TEXT("Only bounded reusable work parts"),Valid && Pieces>160 && Pieces<420);
    for(int Sign:{-1,1})
    {
        const Watch::Wild::Point Tent{17.f,9.25f*Sign};
        const FVector Site(Tent.x*100,Tent.y*100,0);
        for(int Frame=0;Frame<160;++Frame)
        {
            const FVector Guest=Site+FVector(0,-221*Sign,165);
            Life::Frame Work;
            Life::sample(Work,Tent,true,1,0,Frame*.05f,Guest);
            for(int Who=0;Who<Life::Workers;++Who)
            {
                const int Offset=Life::first(Who);
                auto* Pose=Work.Poses+Offset;
                for(int I=0;I<Life::Bones;++I)
                {
                    Valid &= Work.Show[Offset+I] && Pose[I].IsValid();
                    for(const auto& P:Art[Offset+I].pieces)
                    {
                        const FVector At=Pose[I].TransformPosition(FVector(P.x,P.y,P.z)*100.);
                        Clear &= Who==Life::Ada ? FVector::DistSquared2D(At,Site)<135.*135. :
                                                   FMath::Abs(At.Y)>1148.;
                    }
                }
                const auto Head=Pose[Life::Head].GetLocation();
                Clear &= Who==Life::Ada ? Head.Z>107 && Head.Z<125 :
                                           Head.Z>174 && Head.Z<201;
                for(int I=0;I<2;++I)
                {
                    const auto& Arm=Pose[Life::UpperL+I];
                    const auto& Sleeve=Pose[Life::LowerL+I];
                    Attached &= Arm.TransformPosition(FVector(0,0,100)).Equals(Sleeve.GetLocation(),.01) &&
                        Sleeve.TransformPosition(FVector(0,0,100)).Equals(Pose[Life::PalmL+I].GetLocation(),.01);
                }
                FVector Grip=Pose[Life::Tool].GetLocation();
                if(Who==Life::Bram)
                    Grip=Pose[Life::Tool].TransformPosition(FVector(0,-22,8.6));
                else if(Who==Life::Ada)
                    Grip=Pose[Life::Tool].TransformPosition(FVector(0,-17,0));
                Attached &= Grip.Equals(Pose[Life::PalmL].GetLocation(),.01);
                const auto Tip=Pose[Who==Life::Jo ? Life::PalmL : Life::PalmR].GetLocation();
                if(Frame==0) Initial[Who]=Tip;
                Span[Who]=FMath::Max(Span[Who],FVector::Distance(Initial[Who],Tip));
            }
        }
        for(int Choice=0;Choice<=3;++Choice)
        {
            for(float Night:{0.f,.35f,.55f,.94f,1.f})
            {
                Life::Frame State;
                Life::sample(State,Tent,true,Choice,Night,23.f,Site);
                const bool Open=Night<.9f,Present=Choice!=2;
                Visibility &= State.Show[Life::FishSign]==Present && State.Show[Life::Chalk]==!Present &&
                    State.Show[Life::Bucket]==(Choice==1) && State.Show[Life::Bag]==(Choice==3) &&
                    State.Show[Life::Fly]==(Present && Night>0) && State.Show[Life::CookBlind]==(Night>0) &&
                    State.Show[Life::ShopBlind]==(Night>0);
                for(int Who=0;Who<Life::Workers;++Who)
                    Visibility &= State.Show[Life::first(Who)+Life::Head]==(Open && (Who!=Life::Ada || Present));
            }
        }
    }
    Life::Frame Practice;
    Life::sample(Practice,{},false,0,0,4,FVector::ZeroVector);
    TestTrue(TEXT("Dusk, shelter, the well outcomes and no Ada in practice"),
             Visibility && !Practice.Show[Life::Head] && !Practice.Show[Life::FishSign]);
    TestTrue(TEXT("Workers remain in their sites with heads above furniture"),Valid && Clear);
    TestTrue(TEXT("Every hand follows its implement and both elbows stay connected"),Attached);
    TestTrue(TEXT("Shuttle, spoon and drawknife all travel"),Span[Life::Ada]>1 && Span[Life::Jo]>6 && Span[Life::Bram]>12);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWillowLeg,"Lastwatch.Gameplay.Town.Willow",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchWillowLeg::RunTest(const FString&)
{
    namespace Life=Watch::TownLife;
    const int Base=Life::first(Life::Bram);
    Watch::Brush Art[Life::Count];
    Life::build(Art);
    bool Stays=true,Visible=true,Blue=false,Wood=false,Copper=false;
    for(const auto& P:Art[Life::WillowShank].pieces)
    {
        Blue|=P.rgb==0x297aaf;
        Wood|=P.rgb==0x58372e;
        Copper|=P.rgb==0xce8e43;
    }
    const auto Shop=Life::Detail::at(FVector(12.063,15.829,0),0,-96);
    const FVector Visitor(1227,1090,165);
    const FVector From=Shop.InverseTransformPosition(Visitor);
    FVector PinAtRest=FVector::ZeroVector;
    double Least=1.e4,Most=-1.e4;
    for(int I=0;I<400;++I)
    {
        Life::Frame Crew;
        Life::sample(Crew,{},false,0,0,I/60.f,Visitor);
        const FTransform& Thigh=Crew.Poses[Life::WillowThigh];
        const FTransform& Leg=Crew.Poses[Life::WillowShank];
        const FVector Pin=Leg.GetLocation();
        const FVector Knee=Leg.TransformPosition(FVector(0,0,100*Life::Detail::WillowLength));
        if(I==0) PinAtRest=Pin;
        Stays &= Pin.Equals(PinAtRest,.001) && Leg.GetScale3D().Equals(FVector::OneVector,.001) &&
            Thigh.TransformPosition(FVector(0,0,100)).Equals(Knee,.01) &&
            Pin.Equals(Crew.Poses[Base+Life::Legs].TransformPosition(100.*Life::Detail::willowAnkle()),.01) &&
            Thigh.GetLocation().Equals(Crew.Poses[Base+Life::Coat].TransformPosition(FVector(0,-9.8,0)),.01);
        // The blue strap must stay visible between the two hanging
        // aprons and beneath the worktop from inside the yard.
        const FVector Strap=Shop.InverseTransformPosition(Leg.TransformPosition(FVector(7,0,30.7)));
        const FVector Crossing=FMath::Lerp(Strap,From,(230.8-Strap.X)/(From.X-Strap.X));
        Visible &= Crew.Show[Life::WillowThigh] && Crew.Show[Life::WillowShank] &&
            FMath::Abs(Crossing.Y)<68. && Crossing.Z<101.;
        Least=FMath::Min(Least,Knee.Y);
        Most=FMath::Max(Most,Knee.Y);
    }
    Life::Frame Closed;
    Life::sample(Closed,{},false,0,1,2.f,Visitor);
    TestTrue(TEXT("The willow socket, copper shank and blue strap stay clear of the apron"),Blue && Wood && Copper && Visible);
    TestTrue(TEXT("Bram shifts his weight while the shoe and joint stay planted"),Stays && Most-Least>3.);
    TestTrue(TEXT("Both fitted parts retire with the workshop"),!Closed.Show[Life::WillowShank] && !Closed.Show[Life::WillowThigh]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAdaAtCamp,"Lastwatch.Gameplay.Town.Ada",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchAdaAtCamp::RunTest(const FString&)
{
    namespace Link=Watch::FerryLink;
    bool Camp=true,Private=true,Clue=true;
    for(unsigned Seed=1048;Seed<1056;++Seed)
        for(int Choice=0;Choice<=3;++Choice)
            for(int Stage=Link::Unfound;Stage<=Link::MendUsed;++Stage)
            {
                Watch::Match M;
                M.join(0);
                M.join(1);
                M.setValley(Seed);
                M.choice=Choice;
                for(int Index:{0,1})
                {
                    auto& P=M.players[Index];
                    P.x=M.map.camp.x;
                    P.y=M.map.camp.y+(M.map.camp.y>0 ? -2.24f : 2.24f);
                    if(!Index)
                    {
                        P.letters=Watch::Letters::All; P.memories=Watch::Mercy::All;
                        P.link=Stage;
                    }
                    const bool Gone=Choice==2;
                    const bool Spent=!Index && Stage>=Link::FrostUsed;
                    const std::string Prompt=M.hud(Index).prompt;
                    Camp &= (Prompt.find("chalk")!=std::string::npos)==Gone &&
                            (Prompt.find("broken link")!=std::string::npos)==(Spent && !Gone);
                    M.act(Index,Watch::Action::Use);
                    const std::string Reply=M.hud(Index).notice;
                    Private &= (Reply.find("Kit")!=std::string::npos)==
                        (Gone ? !Index && Stage>=Link::Heard : Spent);
                    Clue &= !P.slate.rumors && (Gone || Reply.find("Hal")!=std::string::npos);
                    P.slate.upgrades=3;
                    M.act(Index,Watch::Action::Use);
                    Clue &= P.slate.rumors==(Gone ? 0 : 8) && M.hud(Index).notice==Reply &&
                            P.link==(Index ? 0 : Stage) && Reply.size()<150;
                }
                M.phase=Watch::Phase::Night;
                Camp &= M.hud(0).prompt.empty();
            }
    TestTrue(TEXT("Ada works in the seeded tent during the day until the market leaves"),Camp);
    TestTrue(TEXT("A late visitor never learns a companion's personal story"),Private);
    TestTrue(TEXT("All living branches keep the railway clue and support fitting a log later"),Clue);
    return true;
}
#endif
