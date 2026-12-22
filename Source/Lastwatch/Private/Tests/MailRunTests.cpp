#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../MailArt.h"
#include <limits>
#include <string_view>

namespace Watch::MailChecks
{
    namespace Mail=MailRun;
    namespace Path=Road;

    // No teleports or climbing. Blend from the tread to each collecting
    // position, returning to the middle between stops. Either bypass can
    // also be walked with a full pack on the way back to Mercy.
    bool walk(unsigned Seed,int Rate,int Bypass)
    {
        const float Dt=1.f/Rate;
        const auto Last=Mail::spot(Seed,Mail::Pouch);
        auto Lane=[&](float X)
        {
            float Y=Path::center(X)-1.1f*Path::ramp(34.f-X,0.f,3.f);
            for(int Stage=Mail::First;Stage<=Mail::Pouch;++Stage)
            {
                const auto P=Mail::spot(Seed,Stage);
                const float S=P.y>Path::center(P.x) ? 1.f:-1.f;
                Y+=S*(Path::width(X)-1.15f)*Path::ramp(3.44f-std::abs(P.x-X),0.f,3.44f);
            }
            for(float At:{Path::DuckX,Path::JumpX})
                Y+=Bypass*2.05f*Path::ramp(3.49f-std::abs(At-X),0.f,2.52f);
            return Y;
        };

        float X=Path::Finish, Y=Lane(X);
        if(!Mail::nearStep(Seed,Mail::Offered,X,Y)) return false;
        int Stage=Mail::First;
        for(float Direction:{1.f,-1.f})
        {
            const float Goal=Direction>0 ? Last.x:Path::Finish;
            float Air=-1.f;
            for(int Frame=0;Frame<Rate*65 && X!=Goal;++Frame)
            {
                const float Prev=X, BeforeY=Y;
                const float Approach=(Path::JumpX-X)*Direction;
                if(!Bypass && Approach<=1.64f && Approach>1.f && Air<0.f) Air=0.f;
                if(Air>=0.f) Air+=Dt;
                const float Height=Air<0.f ? 0.f:std::max(0.f,Air*(5.5f-8.75f*Air));
                const bool Duck=!Bypass && std::abs(X-Path::DuckX)<1.86f;
                const float Speed=!Bypass && std::abs(Approach)<2.74f ? 5.1f:2.1f;
                X+=Direction*Speed*Dt;
                if((Goal-X)*Direction<0.f) X=Goal;
                Y=Lane(X);
                const float WantedX=X, WantedY=Y;
                Path::clamp(X,Y,Height,Duck ? 1.f:0.f,Prev);
                if(std::abs(X-WantedX)>.001f || std::abs(Y-WantedY)>.001f) return false;
                if(std::hypot(X-Prev,Y-BeforeY)>5.55f*Dt) return false;
                if(Direction>0 && Stage<=Mail::Pouch && Mail::nearStep(Seed,Stage,X,Y)) ++Stage;
            }
            if(X!=Goal || Stage!=Mail::Return) return false;
        }
        return Mail::nearStep(Seed,Mail::Return,X,Y);
    }

    bool clearFooting(unsigned Seed,int Stage,const Brush& Site)
    {
        const auto P=Mail::spot(Seed,Stage);
        const FRotator Facing(0,Mail::yaw(Seed,Stage),0);
        const float Side=P.y>Path::center(P.x) ? 1.f:-1.f;
        bool Readable=false, Anchored=false;
        for(const Piece& Part:Site.pieces)
        {
            if(Part.sx<=0 || Part.sy<=0 || Part.sz<=0 || Part.kind<0 || Part.kind>3) return false;
            Readable|=Part.glow && Part.z>=.94f;
            const FRotator Rotation(Part.pitch,Part.yaw,Part.roll);
            for(int I=0;I<8;++I)
            {
                const FVector Offset=Rotation.RotateVector(FVector(
                    Part.sx*(I&1 ? .5:-.5),Part.sy*(I&2 ? .5:-.5),Part.sz*(I&4 ? .5:-.5)));
                const FVector Corner=FVector(P.x,P.y,0)+
                    Facing.RotateVector(FVector(Part.x,Part.y,Part.z)+Offset);
                if(Corner.ContainsNaN() || Corner.Z>2.1) return false;
                if(Stage==Mail::Offered)
                {
                    // The village is playable to x=31. The striped pole
                    // is on the verge outside both movement corridors.
                    if(Corner.X<=Path::Finish || Corner.Y>=-Path::width(float(Corner.X))) return false;
                    Anchored|=FVector::Dist2D(Corner,FVector(31.843,-3.,0))<.16;
                }
                else
                {
                    const float X=float(Corner.X);
                    if((Corner.Y-Path::center(X))*Side<=Path::width(X)) return false;
                    if(std::abs(Corner.X-P.x)>1.05 || std::abs(Corner.Y-P.y)>.94) return false;
                    Anchored|=Corner.Z<=.01;
                }
            }
        }
        return Anchored && Readable;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMailRoute,"Lastwatch.Gameplay.Mail.Route",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMailRoute::RunTest(const FString&)
{
    namespace Mail=Watch::MailRun;
    namespace Path=Watch::Road;
    constexpr float OldLamps[]={50.f,58.f,65.3f,73.1f,82.f,94.8f,103.8f,111.f,118.8f,126.5f,131.5f,137.8f};
    unsigned Routes[Watch::Regions::BiomeCount]={};
    bool Good=true;
    for(unsigned Seed=1;Seed<=4096 && Good;++Seed)
    {
        unsigned Variant=0;
        float PreviousX=Path::Finish, PreviousSide=0;
        for(int Stage=Mail::First;Stage<=Mail::Pouch;++Stage)
        {
            const auto P=Mail::spot(Seed,Stage);
            const float Side=P.y>Path::center(P.x) ? 1.f:-1.f;
            const float Y=Path::center(P.x)+Side*(Path::width(P.x)-1.25f);
            float X=P.x, CheckY=Y;
            Path::clamp(X,CheckY,0,0,X);
            Good&=P.x>PreviousX+12.f && P.x<Path::Start && Side!=PreviousSide;
            Good&=X==P.x && CheckY==Y && Mail::nearStep(Seed,Stage,X,Y);
            Good&=!Mail::nearStep(Seed,Stage,X,Path::center(X));
            Good&=!Mail::nearStep(Seed,Stage,X,P.y-Side*(Mail::Reach+.015f));
            Good&=std::abs(X-Path::SatchelX)>2.4f && std::abs(X-Path::SparkX)>5.f;
            Good&=std::abs(X-Path::JumpX)>6.9f && std::abs(X-Path::DuckX)>6.9f;
            for(float Lamp:OldLamps) Good&=std::abs(X-Lamp)>2.9f;
            const auto Client=Mail::spot(Seed,Stage);
            Good&=P.x==Client.x && P.y==Client.y;
            const std::string_view Hint=Mail::hint(Seed,Stage);
            Good&=Hint.find(Side>0 ? "right":"left")!=std::string_view::npos;
            Good&=std::sin(Mail::yaw(Seed,Stage)*.01745329252f)*Side<-.57f;
            if(Stage==Mail::First && Side>0) Variant|=8u;
            if(X==Mail::Stops[Stage-Mail::First][1]) Variant|=1u<<(Stage-Mail::First);
            PreviousX=X;
            PreviousSide=Side;
        }
        Routes[Watch::Regions::biome(Seed)]|=1u<<Variant;
    }
    TestTrue(TEXT("Every stop has a walkable inward approach and an unambiguous road clue"),Good);
    for(unsigned Seen:Routes)
        TestTrue(TEXT("All sixteen letter routes can occur in this climate"),Seen==0xffffu);
    TestTrue(TEXT("The post can be reached from inside town before or after the walk"),
        Mail::nearStep(19,Mail::Offered,30.8f,-1.1f) && Mail::nearStep(19,Mail::Return,30.8f,-1.1f));
    const float Invalid=std::numeric_limits<float>::quiet_NaN();
    TestTrue(TEXT("Classic waves, sealed and completed rounds and invalid input have no interaction"),
        !Mail::nearStep(0,Mail::Offered,30.8f,-1.1f) && !Mail::nearStep(19,Mail::Closed,30.8f,-1.1f) &&
        !Mail::nearStep(19,Mail::Delivered,0,0) && !Mail::nearStep(19,9,30.8f,-1.1f) &&
        !Mail::nearStep(19,Mail::Return,Invalid,-1.1f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMailTravel,"Lastwatch.Gameplay.Mail.BothDirections",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMailTravel::RunTest(const FString&)
{
    for(int Rate:{30,60,144})
        for(int Bypass:{-1,0,1})
            for(unsigned Seed:{1048u,1049u,1050u,1051u})
                TestTrue(FString::Printf(TEXT("Climb and return at %d Hz, side %d, seed %u"),Rate,Bypass,Seed),
                    Watch::MailChecks::walk(Seed,Rate,Bypass));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMailStory,"Lastwatch.Gameplay.Mail.Story",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMailStory::RunTest(const FString&)
{
    namespace Mail=Watch::MailRun;
    using View=std::string_view;
    constexpr const char* Vessels[]={"oak leaf","tin","jar","float"};
    for(unsigned Seed=1048;Seed<1052;++Seed)
    {
        bool Fits=true;
        for(int Stage=Mail::Offered;Stage<=Mail::Delivered;++Stage)
        {
            const View Command=Mail::prompt(Stage), Clue=Mail::hint(Seed,Stage);
            const View Event=Mail::discovery(Seed,Stage);
            Fits&=Stage==Mail::Delivered ? Command.empty():Command.substr(0,4)=="E   ";
            Fits&=Command.size()<=47 && !Clue.empty() && Clue.size()<=47 && !Event.empty() && Event.size()<=115;
            Fits&=Event.find("Hal")==View::npos && Event.find("Annie")==View::npos;
        }
        TestTrue(TEXT("All notices fit the field journal and leave the rail mystery untouched"),Fits);
        const View Child=Mail::discovery(Seed,Mail::Second);
        const View Parent=Mail::discovery(Seed,Mail::Pouch);
        const View Answer=Mail::discovery(Seed,Mail::Delivered);
        TestTrue(TEXT("The container changes. The missing note connects the two generations."),
            Child.find(Vessels[Watch::Regions::biome(Seed)])!=View::npos && Child.find("Orra")!=View::npos &&
            Child.find("tooth")!=View::npos && Parent.find("my little girl")!=View::npos &&
            Answer.find("same note")!=View::npos && Answer.find("woman")!=View::npos);
    }
    TestTrue(TEXT("No story before accepting the lead"),View(Mail::discovery(12,Mail::Closed)).empty() &&
        View(Mail::prompt(Mail::Closed)).empty() && View(Mail::hint(12,Mail::Closed)).empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchMailArt,"Lastwatch.Gameplay.Mail.Art",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchMailArt::RunTest(const FString&)
{
    namespace Mail=Watch::MailRun;
    namespace Art=Watch::MailArt;
    bool Clear=true;
    for(unsigned Seed=1;Seed<=64 && Clear;++Seed)
    {
        for(int Stage=Mail::Offered;Stage<=Mail::Pouch;++Stage)
        {
            Watch::Brush Site;
            Art::site(Site,Seed,Stage);
            if(Site.pieces.size()<36 || Site.pieces.size()>110 || !Watch::MailChecks::clearFooting(Seed,Stage,Site))
            {
                AddError(FString::Printf(TEXT("Road clearance or detail at seed %u, stage %d, pieces %d"),
                    Seed,Stage,int(Site.pieces.size())));
                Clear=false;
                break;
            }
        }
    }
    Watch::Brush Fittings;
    Art::site(Fittings,0,Mail::Offered);
    Art::site(Fittings,1,Mail::Return);
    Art::site(Fittings,1,Mail::Delivered);
    TestTrue(TEXT("There is only one mailbox and no route on a classic wave map"),Fittings.pieces.empty());
    Fittings.box(3,0,2,.1f,.1f,.1f,0xdddddd);
    Art::horn(Fittings);
    bool Mounted=Fittings.pieces.size()>40 && Fittings.pieces.size()<76 && Fittings.pieces.front().x==3;
    for(size_t I=1;I<Fittings.pieces.size();++I)
    {
        const auto& P=Fittings.pieces[I];
        const float A=std::atan2(P.y,P.x)*57.2957795f, R=std::hypot(P.y,P.x);
        Mounted&=A>28.f && A<92.f && R>.62f && R<1.05f && P.z>.73f && P.z<1.35f;
    }
    TestTrue(TEXT("The two-note horn fits between the relic sockets below the signal mechanism"),Mounted);
    return true;
}
#endif
