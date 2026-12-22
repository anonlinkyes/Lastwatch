#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../WatchPacket.h"

namespace LastwatchYardChecks
{
namespace O=Watch::Oilskin;
using Zone=O::Zone;
void place(Watch::Player& P,float Y=O::LineY)
{
    P.x=O::X;
    P.y=Y;
}
bool hit(Watch::Match& M,int32 Slot,float X=O::X,float Y=O::Y,float Z=1.04f,bool Cast=false)
{
    const auto& P=M.players[Slot];
    constexpr float Degrees=57.29577951f;
    const float Yaw=std::atan2(Y-P.y,X-P.x)*Degrees;
    const float Pitch=std::atan2(Z-P.eyeZ(),std::sqrt((X-P.x)*(X-P.x)+(Y-P.y)*(Y-P.y)))*Degrees;
    return Cast ? M.cast(Slot,Yaw,Pitch):M.fire(Slot,Yaw,Pitch);
}
bool reads(const Watch::Match& M,int32 Slot,Zone Spot,int32 Score)
{
    const auto& P=M.players[Slot];
    return M.yard(Slot) && O::zone(P.notice)==Spot && P.coat==Score && !P.crit && !P.hit &&
        M.hud(Slot).notice.find("Bram's practice coat")!=std::string::npos;
}
bool replica(const Watch::Match& M)
{
    auto Data=Watch::encode(M);
    Watch::Match Guest;
    if(Data.empty() || !Watch::decode(Data.data(),int(Data.size()),Guest)) return false;
    for(int I=0;I<Watch::PlayerCount;++I)
    {
        if(!M.players[I].active) continue;
        if(M.yard(I)!=Guest.yard(I) || M.players[I].coat!=Guest.players[I].coat ||
           Guest.hud(I).notice!=M.hud(I).notice) return false;
    }
    return Watch::encode(Guest)==Data;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOilskinAimTest,"Lastwatch.Gameplay.Yard.Aim",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOilskinAimTest::RunTest(const FString&)
{
    using namespace LastwatchYardChecks;
    Watch::Match M;
    M.setValley(1048);
    M.join(0);
    auto& P=M.players[0];
    place(P);
    P.practice.marks[0]=3;
    P.practice.ready=0;
    P.magic.energy=30;
    TestTrue(TEXT("A normal impact reports the repeater's direct damage"),hit(M,0) && reads(M,0,Zone::Body,320) &&
        P.impact==1 && P.aimDistance<9.f && replica(M));
    M.tick(.17f);
    TestTrue(TEXT("Head impact"),hit(M,0,O::X+.09f,O::Y+.08f,1.79f) && reads(M,0,Zone::Head,480));
    M.tick(.17f);
    TestTrue(TEXT("Shoulder impact"),hit(M,0,O::X-.33f,O::Y+.10f,1.62f) && reads(M,0,Zone::Shoulder,640));
    M.tick(.17f);
    TestTrue(TEXT("Leg gives feedback without bonus damage"),hit(M,0,O::X-.25f,O::Y,.36f) &&
        reads(M,0,Zone::Leg,320) && replica(M));
    TestTrue(TEXT("No kill, gift discharge, marks, reward or material source"),
        !P.kills && !P.xp && P.rank==1 && !P.charges && P.ammo==8 && !M.remaining() && M.wood==2 &&
        P.magic.energy<34 && P.practice.ready==0 && P.practice.packed()==3 && !P.memories && !P.letters);
    M.tick(.17f);
    TestTrue(TEXT("Missing replaces the previous result"),M.fire(0,0,40) && !M.yard(0) && !P.coat);
    M.tick(.17f);
    P.x=12; P.y=-1.45f; P.crouch=1;
    M.gates[0]=120;
    TestTrue(TEXT("Reinforced cover stops a low training shot"),
        hit(M,0,O::X-.25f,O::Y,.30f) && P.impact==1 && !M.yard(0) && P.aimDistance<7);
    M.tick(.17f);
    M.gates[0]=0; P.crouch=0;
    place(P);
    TestTrue(TEXT("Another hit starts a fresh interval"),hit(M,0) && M.yard(0));
    M.tick(1); M.tick(1); M.tick(.54f);
    TestTrue(TEXT("Visible right up to expiration"),M.yard(0) && replica(M));
    M.tick(.1f);
    TestTrue(TEXT("Expiration clears both code and value"),!M.yard(0) && !P.notice && !P.coat && replica(M));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOilskinMagicTest,"Lastwatch.Gameplay.Yard.MeleeAndSpells",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOilskinMagicTest::RunTest(const FString&)
{
    using namespace LastwatchYardChecks;
    Watch::Match M;
    M.setValley(13);
    M.join(0); M.join(1);
    auto& P=M.players[0];
    auto& Ally=M.players[1];
    place(P,O::BladeY);
    place(Ally,O::BladeY);
    Ally.hp=55;
    P.letters=Watch::Letters::All; P.memories=Watch::FerryLink::RadioBit;
    P.link=Watch::FerryLink::Lent;
    TestTrue(TEXT("Draw the starter axe"),M.swap(0));
    M.tick(.45f);
    TestTrue(TEXT("No contact at windup"),M.fire(0,-90,0) && !M.yard(0));
    M.tick(.1f);
    TestFalse(TEXT("Wait for physical contact"),M.yard(0));
    M.tick(.06f);
    TestTrue(TEXT("Contact after windup"),reads(M,0,Zone::Blade,760) && replica(M));
    M.tick(.67f);
    M.fire(0,90,0);
    M.tick(.67f);
    TestFalse(TEXT("An axe turned away misses"),M.yard(0));
    place(P);
    M.fire(0,-90,0);
    M.tick(.67f);
    TestFalse(TEXT("An axe cannot cover nine metres"),M.yard(0));
    TestTrue(TEXT("A clean spell uses level and light without location multipliers"),
        M.learn(0,1) && hit(M,0,O::X-.33f,O::Y+.10f,1.62f,true) && reads(M,0,Zone::Spell,400) &&
        P.magic.energy==78 && !P.castHit && P.castDistance<9 && replica(M));
    M.tick(1); M.tick(1);
    P.hp=83; P.rank=3; M.relics=3;
    TestTrue(TEXT("A trained blood spell pays its cost without siphoning from cloth"),
        M.learn(0,9) && hit(M,0,O::X,O::Y,1.1f,true) &&
        reads(M,0,Zone::Spell,int(std::round(610.f*Watch::Resonance::strength(3,2,0)))) &&
        P.hp==73 && Ally.hp==55 && !P.practice.packed() && P.link==Watch::FerryLink::Lent && replica(M));
    TestTrue(TEXT("The next binding closes the slip"),M.learn(0,0) && !M.yard(0) && !P.coat);
    M.tick(1); M.tick(1); M.tick(1); M.tick(1);
    TestTrue(TEXT("A ward protects, never strikes the coat"),M.cast(0,-90,0) && P.magic.ward>0 &&
        !P.practice.packed() && !M.yard(0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOilskinSeedsTest,"Lastwatch.Gameplay.Yard.Corridor",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOilskinSeedsTest::RunTest(const FString&)
{
    using namespace LastwatchYardChecks;
    for(unsigned Seed=1;Seed<=4096;++Seed)
    {
        Watch::Match M;
        M.setValley(Seed);
        M.join(0);
        auto& P=M.players[0];
        for(int& Hp:M.gates) Hp=120;
        for(int I=0;I<=52;++I)
        {
            const float Y=3.f-.25f*I;
            float X=O::X, Moved=Y;
            Watch::Wild::pushOut(M.map,X,Moved);
            if(X!=O::X || Moved!=Y)
            {
                AddError(FString::Printf(TEXT("Obstructed training lane in seed %u"),Seed));
                return false;
            }
        }
        place(P);
        if(!hit(M,0) || !reads(M,0,Zone::Body,320))
        {
            AddError(FString::Printf(TEXT("Blocked sightline in seed %u"),Seed));
            return false;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOilskinTransitionTest,"Lastwatch.Gameplay.Yard.Transitions",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOilskinTransitionTest::RunTest(const FString&)
{
    using namespace LastwatchYardChecks;
    Watch::Match M;
    M.setValley(9127);
    for(int32 I=0;I<3;++I) M.join(I);
    auto& P=M.players[0];
    place(P);
    hit(M,0);
    M.tick(.17f);
    TestTrue(TEXT("Switching supersedes the shot slip"),M.swap(0) && !M.yard(0) && !P.coat);
    M.tick(.45f);
    M.swap(0);
    M.tick(.45f);
    hit(M,0);
    M.ready(1);
    TestTrue(TEXT("Another player's minority vote does not erase the result"),M.yard(0));
    M.ready(2);
    TestTrue(TEXT("Dusk closes the yard and removes the extension"),
        M.phase==Watch::Phase::Night && !M.yardActive() && !M.yard(0) && !P.coat && replica(M));
    TestTrue(TEXT("At night the same downward shot hits ground past the fence"),
        hit(M,0) && !P.coat && P.impact==1 && P.aimDistance>10.f);
    M.begin(9127,false);
    M.day=3; M.epilogue=true; M.relics=7;
    place(P);
    TestTrue(TEXT("The last daylight can still be used for training"),hit(M,0) && M.yard(0));
    for(int32 I=1;I<3;++I)
    {
        M.players[I].x=Watch::Wild::Well.x+1.5f;
        M.players[I].y=Watch::Wild::Well.y;
        M.act(I,Watch::Action::Reserve);
    }
    TestTrue(TEXT("The well vote ends the day directly, removing every practice result"),
        M.phase==Watch::Phase::Won && !M.yard(0) && !P.coat && !O::tagged(P.notice) && replica(M));
    M.begin(0,false);
    place(P);
    TestTrue(TEXT("Legacy waves retain the original empty fence"),hit(M,0) && !M.yardActive() && !P.coat);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchOilskinPacketTest,"Lastwatch.Gameplay.Yard.Packets",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchOilskinPacketTest::RunTest(const FString&)
{
    using namespace LastwatchYardChecks;
    Watch::Match M;
    M.setValley(1048);
    for(int32 I=0;I<Watch::PlayerCount;++I)
    {
        M.join(I);
        place(M.players[I]);
    }
    const auto Base=Watch::encode(M).size();
    for(int32 I=0;I<Watch::PlayerCount;++I)
        TestTrue(TEXT("Same target, independent results"),hit(M,I) && reads(M,I,Zone::Body,320));
    const auto Data=Watch::encode(M);
    if(!TestTrue(TEXT("Exactly two bytes per active slip, no change to other snapshots"),
        Base>0 && Data.size()==Base+2*Watch::PlayerCount && Data.size()<=Watch::Packet::MaxBytes && replica(M))) return false;
    Watch::Match Guest;
    Guest.join(0); Guest.players[0].kills=8;
    const auto Reject=[&](size_t Where,int Value)
    {
        auto Bad=Data;
        Bad[Where]=static_cast<unsigned char>(Value);
        return !Watch::decode(Bad.data(),int(Bad.size()),Guest) && Guest.players[0].kills==8;
    };
    // Last keeper's notice, two tenths bytes, shot counter, two store bytes.
    const size_t Notice=Data.size()-9;
    TestTrue(TEXT("Old format and invalid notices are rejected atomically"),
        Data[0]==0x63 && Data[1]==8 && Reject(0,0x62) && Reject(0,0x61) && Reject(0,0x60) && Reject(0,0x5f) &&
        Reject(Notice,Watch::JoSong::ReceiveCoil+1) &&
        Reject(Notice,O::Blade) && Reject(Notice,O::Spell) && Reject(Notice,O::Spread));
    TestTrue(TEXT("No surplus bytes, invalid direct value, or dark yard"),
        Reject(Notice,0) && Reject(Notice+2,255) && Reject(2,int(Watch::Phase::Night)));
    auto& P=M.players[0];
    P.noticeTime=0;
    TestTrue(TEXT("Expired readout cannot be serialized"),Watch::encode(M).empty());
    P.noticeTime=O::Duration;
    P.coat=0;
    TestTrue(TEXT("A tagged readout must have a value"),Watch::encode(M).empty());
    P.coat=320;
    M.enemies[0].alive=true;
    TestTrue(TEXT("Yard never competes with a live enemy for snapshot budget"),Watch::encode(M).empty());
    M.begin(28,false);
    P.weapon=6; P.owned|=1<<6; P.topUp();
    P.rank=255; P.power=254;
    P.x=O::X-.33f; P.y=-10.87f;
    TestTrue(TEXT("All seven pellets connecting at the maximum power fit in the direct damage field"),
        hit(M,0,O::X-.33f,O::Y+.10f,1.62f) && O::pellets(P.notice)==7 &&
        reads(M,0,Zone::Shoulder,O::MaxTenths) && replica(M));
    P.coat=O::MaxTenths+1;
    TestTrue(TEXT("Out-of-range power readings are rejected"),Watch::encode(M).empty());
    return true;
}
#endif
