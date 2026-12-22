#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchArtPrimer.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPrimerTrial,"Lastwatch.Gameplay.Magic.RoundTrials",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPrimerTrial::RunTest(const FString&)
{
    namespace A=Watch::ArtPrimer;
    namespace R=Watch::Resonance;
    const Watch::Player P;
    const auto Fire=A::study(P,A::preview(1,2),0,0);
    TestTrue(TEXT("Ice shatters a burning target"),
        Fire.castFirst.reaction()==R::Fracture && FMath::IsNearlyEqual(Fire.castFirst.direct(),92.8f,.001f) &&
        Fire.castFirst.chill==3.5f && !Fire.castFirst.burn && !Fire.castFirst.second.splash);
    TestTrue(TEXT("A spell consuming cold gains the extra spell multiplier and steam splash"),
        Fire.shotFirst.reaction()==R::Steam && FMath::IsNearlyEqual(Fire.shotFirst.direct(),86.f,.001f) &&
        Fire.shotFirst.burn==3 && !Fire.shotFirst.chill && Fire.shotFirst.second.radius==3 &&
        FMath::IsNearlyEqual(Fire.shotFirst.second.splash,22.f,.001f));
    const auto Arc=A::study(P,A::preview(3,2),0,0);
    const auto Firefly=A::study(P,A::preview(7,1),0,0);
    TestTrue(TEXT("Only the second impact can consume an earlier condition"),
        Arc.shotFirst.reaction()==R::Conduction && Arc.shotFirst.second.radius==9 &&
        !Arc.shotFirst.chill && Arc.castFirst.chill==3.5f && !Arc.castFirst.reaction() &&
        Firefly.shotFirst.reaction()==R::Flashover && Firefly.shotFirst.second.radius==10 && !Firefly.shotFirst.burn);
    TestTrue(TEXT("Locked trials create no casts, progress, energy debt or rounds"),
        !P.practice.marks[3] && P.magic.energy==100 && !P.casts && !P.round && !P.charges && P.spell==0);
    TestTrue(TEXT("Zero charges warn even on locked trials but never on FMJ"),
        Fire.needsCharge && Firefly.needsCharge && !A::study(P,A::preview(7,0),0,0).needsCharge);
    Watch::Player Reader;
    Reader.charges=1;
    Reader.hp=7.f;
    const auto Oath=A::study(Reader,A::preview(9,1),3,0);
    TestTrue(TEXT("At seven HP only the stronger blood spell lacks health"),
        Oath.lowHealth && !Oath.needsCharge && !A::study(Reader,A::preview(8,1),3,0).lowHealth);
    Reader.hp=10.f;
    TestTrue(TEXT("Exactly the price still blocks casting"),A::study(Reader,A::preview(9,0),3,0).lowHealth);
    Reader.hp=10.01f;
    TestFalse(TEXT("A fraction above the price is sufficient"),A::study(Reader,A::preview(9,0),3,0).lowHealth);
    Watch::Player Axe;
    Axe.weapon=12;
    Axe.other=1;
    Axe.otherParts=11;
    Axe.power=3;
    const auto Reserve=A::study(Axe,A::preview(1,0),2,1);
    const auto Override=A::study(Axe,A::preview(1,1),2,1);
    TestTrue(TEXT("The gun in the other slot keeps its caliber, power and enchantment"),
        Reserve.arm.source==A::Source::Sling && Reserve.shotLight==8 && Reserve.element==2 &&
        Reserve.arm.stats.damage==Watch::Arsenal::stats(1,1,2,1,3).damage &&
        Reserve.shotFirst.reaction()==R::Steam);
    TestTrue(TEXT("Paid rounds replace the gun enchantment, identical elements refresh"),
        !Override.shotLight && Override.element==1 && !Override.shotFirst.reaction() && Override.shotFirst.burn==3);
    Axe.other=13;
    TestTrue(TEXT("Two blades show a clearly separate example"),A::gun(Axe).source==A::Source::Example);
    Axe.weapon=1; Axe.quest=1;
    TestTrue(TEXT("No weapon shown as held before the armory"),A::gun(Axe).source==A::Source::Example);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPrimerCombat,"Lastwatch.Gameplay.Magic.RoundTrialCombat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPrimerCombat::RunTest(const FString&)
{
    namespace A=Watch::ArtPrimer;
    namespace R=Watch::Resonance;
    // Compare the page with two real actions against a stationary demon.
    // Stay close enough for every pellet to hit the torso. Two witnesses
    // at different distances distinguish a local splash from a long arc.
    for(const int32 Gun:{0,1,2,7,11})
    for(int32 Id=0;Id<R::SpellCount;++Id)
    for(int32 Load=0;Load<A::Loads;++Load)
    for(const bool CastFirst:{true,false})
    {
        Watch::Match M;
        M.join(0);
        M.relics=7;
        M.choice=(Id+Load)%4;
        auto& P=M.players[0];
        P.rank=4; P.power=2; P.charges=20;
        if(!M.equip(0,Gun,Gun<3?1:0) || !M.learn(0,Id)) { AddError(TEXT("Trial equipment setup")); return false; }
        M.select(0,Load);
        M.phase=Watch::Phase::Night;
        int32 Index=0;
        for(float Y:{0.f,2.6f,8.5f})
        {
            auto& Foe=M.enemies[Index++];
            Foe.alive=true; Foe.x=4.1f; Foe.y=Y; Foe.kind=2; Foe.hp=1000;
        }
        const int32 Charges=P.charges;
        const auto Trial=A::study(P,A::preview(Id,Load),M.recovered(),M.choice);
        const auto& Path=CastFirst?Trial.castFirst:Trial.shotFirst;
        const auto Nearby=[&](float Distance)
        {
            return (Path.first.radius>=Distance ? Path.first.splash:0.f)+
                (Path.second.radius>=Distance ? Path.second.splash:0.f);
        };
        const bool First=CastFirst?M.cast(0,0,0):M.fire(0,0,0);
        // Isolate impact math without introducing movement or burn ticks.
        P.castLock=P.cooldown=0;
        const bool Last=CastFirst?M.fire(0,0,0):M.cast(0,0,0);
        const auto& Target=M.enemies[0];
        if(!First || !Last || P.crit || P.lastRound!=Trial.element ||
            P.magic.energy!=100-R::spell(Id).cost-Trial.shotLight || P.charges!=Charges-(Load!=0) ||
            !FMath::IsNearlyEqual(1000-Target.hp,Path.direct(),.001f) || P.reaction!=Path.reaction() ||
            Target.burn!=Path.burn || Target.chill!=Path.chill ||
            !FMath::IsNearlyEqual(1000-M.enemies[1].hp,Nearby(2.6f),.001f) ||
            !FMath::IsNearlyEqual(1000-M.enemies[2].hp,Nearby(8.5f),.001f))
        {
            AddError(FString::Printf(TEXT("Combat differs from trial for weapon %d, spell %d, load %d, cast first %d"),
                Gun,Id,Load,int32(CastFirst)));
            return false;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPrimerCare,"Lastwatch.Gameplay.Magic.RoundTrialCare",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPrimerCare::RunTest(const FString&)
{
    namespace A=Watch::ArtPrimer;
    for(const int32 Id:{8,9})
    for(const float Remaining:{8.f,1000.f})
    {
        Watch::Match M;
        for(int32 I=0;I<4;++I) M.join(I);
        M.relics=7;
        M.phase=Watch::Phase::Night;
        auto& P=M.players[0];
        P.rank=3;
        P.hp=50;
        M.players[1].y=5; M.players[1].hp=50;
        M.players[2].y=5.1f; M.players[2].hp=50;
        M.players[3].hp=0;
        auto& Foe=M.enemies[0];
        Foe.hp=Remaining; Foe.alive=true; Foe.x=4.1f; Foe.kind=2;
        const auto Spell=A::study(P,A::preview(Id,1),M.recovered(),0).spell;
        const auto Example=A::blood(Spell,Remaining);
        TestTrue(TEXT("The last scraps of health cannot repay a cast"),Remaining>8 ? Example.net()>0:Example.net()<0);
        TestTrue(TEXT("Learn a blood binding"),M.learn(0,Id));
        P.hp=float(Example.paid);
        TestFalse(TEXT("A keeper cannot spend their last HP"),M.cast(0,0,0));
        P.hp=50;
        TestTrue(TEXT("The same example in combat"),M.cast(0,0,0));
        TestTrue(TEXT("Only living keepers in reach share an oath"),
            P.hp==50+Example.net() && M.players[1].hp==50+Example.shared &&
            M.players[2].hp==50 && !M.players[3].hp && Example.shared==(Id==9?Example.drawn*.5f:0.f));
    }
    for(const int32 Id:{0,4})
    for(int32 Choice=0;Choice<=3;++Choice)
    {
        Watch::Match M;
        M.join(0);
        M.players[0].rank=2;
        M.choice=Choice;
        M.relics=7;
        TestTrue(TEXT("Raise this ward"),M.learn(0,Id) && M.cast(0,0,0));
        const auto& Pool=M.players[0].magic;
        const float Limit=Choice==1?6.f:Choice==3?1.5f:3.f;
        TestTrue(TEXT("Duration and last protected inch track the well"),
            Pool.ward==(Id==0?2.8f:4.f)+(Choice==1 ? 1.f:0.f) &&
            Pool.protect(10,Limit,Choice)==5 && Pool.protect(10,Limit+.01f,Choice)==10);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPrimerControls,"Lastwatch.Gameplay.Magic.RoundTrialControls",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchPrimerControls::RunTest(const FString&)
{
    namespace A=Watch::ArtPrimer;
    namespace UI=WatchPrimerUI;
    const FWatchKeys Defaults;
    TestTrue(TEXT("Closed is distinct from the first trial"),!A::open(INDEX_NONE) && A::preview(0,0)==0 &&
        !A::open(A::preview(10,0)) && !A::open(A::preview(0,-1)) && !A::open(A::preview(0,4)));
    for(int32 I=0;I<40;++I)
    {
        TestTrue(TEXT("Every spell and round has a unique page"),A::open(I) &&
            A::preview(Watch::Resonance::atPage(A::school(I),A::tier(I)),A::roundIndex(I))==I);
    }
    for(const auto& Opener:{EKeys::I,EKeys::J,EKeys::Enter,EKeys::LeftMouseButton})
    for(const auto& Copper:{EKeys::I,EKeys::J,EKeys::Tab,EKeys::F})
    {
        if(Opener==Copper) continue;
        FWatchKeys Keys;
        Keys.Rebind(int32(EWatchKey::Arts),Opener);
        Keys.Rebind(int32(EWatchKey::Cast),Copper);
        const FKey Toggle=UI::Toggle(Keys);
        TestTrue(TEXT("Never steal a spend or a close"),Toggle!=Keys[EWatchKey::Arts] &&
            Toggle!=Keys.PennyKey() && !FWatchKeys::PageControl(EWatchKey::Arts,Toggle));
    }
    for(const int32 Id:{0,1,2,3,4,5,6,11,12,13,14,15})
    {
        const auto B=UI::Area(Id);
        TestEqual(TEXT("Trial button centers resolve to their own control"),UI::Hit(B.X+.5f*B.SX,B.Y+.5f*B.SY),Id);
    }
    TestEqual(TEXT("A click where Hang penny used to be does nothing"),UI::Hit(1042,591),INDEX_NONE);
    const int32 Start=A::preview(9,2);
    const auto Key=[&](const FKey& K)
    {
        return UI::Browse(Start,INDEX_NONE,Defaults,[&](const FKey& Current) { return Current==K; });
    };
    TestEqual(TEXT("Round selection leaves school and tier alone"),Key(EKeys::Four),A::preview(9,3));
    TestEqual(TEXT("School wraps with tier preserved"),Key(EKeys::Right),A::preview(4,2));
    TestEqual(TEXT("Tier I retains the round"),Key(EKeys::Up),A::preview(8,2));
    TestEqual(TEXT("Preview cannot hang a penny"),Key(Defaults.PennyKey()),Start);
    TestEqual(TEXT("Enter goes back"),Key(EKeys::Enter),A::Closed);
    TestEqual(TEXT("Toggle goes back"),Key(UI::Toggle(Defaults)),A::Closed);
    const auto Idle=[](const FKey&) { return false; };
    TestEqual(TEXT("Mouse round choice"),UI::Browse(Start,12,Defaults,Idle),A::preview(9,0));
    TestEqual(TEXT("Mouse tier choice"),UI::Browse(Start,5,Defaults,Idle),A::preview(8,2));
    TestEqual(TEXT("Mouse school choice"),UI::Browse(Start,2,Defaults,Idle),A::preview(6,2));
    TestEqual(TEXT("Mouse returns"),UI::Browse(Start,11,Defaults,Idle),A::Closed);
    return true;
}
#endif
