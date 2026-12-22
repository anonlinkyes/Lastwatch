#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchGame.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchShoveCase,"Lastwatch.Gameplay.Physics.Shove",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchShoveCase::RunTest(const FString&)
{
    namespace S=Watch::StrikeMotion;
    const auto Layout=Watch::Wild::layout(1048);
    float Last=0;
    int Free[3]={};
    for(int Hz:{30,60,144})
    {
        S::Reaction Push;
        Push.add(1,0,.77f,0);
        float X=11.5f,Y=0;
        for(int Frame=0;Frame<Hz;++Frame) Push.move(X,Y,&Layout,Free,1.f/Hz);
        TestTrue(TEXT("No extra travel from differing rates"),FMath::IsNearlyEqual(X,12.27f,.002f) &&
            Y==0 && Push.size()==0 && (!Last || FMath::IsNearlyEqual(X,Last,.002f)));
        Last=X;
    }
    for(int Lane=0;Lane<3;++Lane)
    for(float Side:{-1.f,1.f})
    {
        int Gates[3]={}; Gates[Lane]=60;
        S::Reaction Push;
        Push.add(-Side,.15f,.77f,0);
        float X=10.f+Side*1.18f,Y=(Lane-1)*6.f;
        for(int Frame=0;Frame<48;++Frame)
        {
            Push.move(X,Y,&Layout,Gates,1.f/30);
            if((X-10)*Side<.909f) {AddError(TEXT("Gate crossing on stagger"));return false;}
        }
    }
    S::Reaction Heavy,Light;
    Heavy.add(1,0,.77f,2); Light.add(1,0,.77f,0);
    TestTrue(TEXT("Wardens have more inertia"),Heavy.size()<Light.size()*.4f);
    for(int Id=0;Id<32;++Id) Heavy.add(.82f,-.61f,.77f,2);
    TestTrue(TEXT("Concurrent hits bounded by mass"),Heavy.size()<.28f);
    TestTrue(TEXT("Partial scatter load delivers a partial shove"),
        S::push(6,17,119,false,0,false)<.09f && S::push(6,119,119,false,0,false)>.56f);
    TestTrue(TEXT("Melee and sorcery use different responses"),
        S::push(15,100,100,false,0,false)>S::push(15,100,100,true,3,false) &&
        S::push(0,32,32,true,2,true)>S::push(0,32,32,true,2,false));
    float X=39.92f,Y=10.91f;
    Light.move(X,Y,&Layout,Free,.05f);
    TestTrue(TEXT("Arrival boundary stays encodable"),X<=40.f && X>39.f && Y<=11.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchShoveContact,"Lastwatch.Gameplay.Physics.CloseHit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchShoveContact::RunTest(const FString&)
{
    Watch::Match Game;
    Game.join(0); Game.begin(1048,false);
    auto& P=Game.players[0];
    P.owned=Watch::Arsenal::All; P.rank=5;
    P.x=14.f; P.y=0; P.yaw=0;
    TestTrue(TEXT("Take the bell hammer"),Game.equip(0,15,0));
    Game.phase=Watch::Phase::Night;
    Game.nightLeft=31; Game.spawnTimer=9;
    auto& Victim=Game.enemies[0];
    Victim.alive=true; Victim.kind=0; Victim.hp=500; Victim.x=P.x+1.02f; Victim.y=0;
    TestTrue(TEXT("Begin swing before pushing"),Game.fire(0,0,0) && P.windup>0 && Victim.recoil.size()==0);
    for(int Frame=0;Frame<35 && P.windup>0;++Frame) Game.tick(1.f/120.f);
    const auto First=Victim.x;
    TestTrue(TEXT("One confirmed contact"),P.impact==2 && Victim.hp<500 && Victim.recoil.size()>.59f);
    for(int Frame=0;Frame<12;++Frame) Game.tick(1.f/120.f);
    TestTrue(TEXT("Force interrupts closing distance"),Victim.x>First+.26f && P.hp==100);
    const auto Wire=Watch::encode(Game);
    TestTrue(TEXT("Motion does not grow the packet"),!Wire.empty() && Wire.size()<=1100);
    const float After=Victim.x;
    Game.tick(.55f);
    TestTrue(TEXT("Movement recovers and closes again"),Victim.x<After && Victim.recoil.size()<.01f);
    return true;
}
#endif
