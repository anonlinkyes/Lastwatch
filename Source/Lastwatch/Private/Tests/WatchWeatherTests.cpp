#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchWeather.h"
#include "../../LandscapeRegions.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchWeatherTest,"Lastwatch.Gameplay.Weather",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchWeatherTest::RunTest(const FString&)
{
    namespace Weather=Watch::Weather;
    namespace Regions=Watch::Regions;
    bool bRegion=true, bBounds=true, bSmooth=true, bStorm=true, bTitles=true;
    bool bOvercast=true, bFronts=true, bNight=true;
    int WetStarts=0, WetEnds=0;
    // At least one full cycle, including the seam and both directions
    // of travel. Sample at low frame rate to exercise sound cue timing.
    for (unsigned Seed : {0u,1u,2u,3u,43328u,413u,1662u,1011u})
    {
        const auto Biome=Regions::biome(Seed);
        bool bClear=false, bRain=false, bSnow=false, bDust=false;
        float LastPeak=-1000.f, LastSound=-1000.f, Pulse=0;
        auto Prev=Weather::sample(Seed,0,Biome);
        for (int Frame=1; Frame<=5800; ++Frame)
        {
            const auto W=Weather::sample(Seed,Frame*.05f,Biome);
            bBounds &= W.Seed==Seed && W.Biome==Biome && W.Name && W.Name[0];
            for (float P : {W.Rain,W.Snow,W.Dust,W.Wind,W.Storm,W.Clear,W.Leaves,
                            W.Spray,W.Fireflies,W.Flash,W.Thunder})
                bBounds &= P>=0.f && P<=1.f;
            bBounds &= W.SunScale>.64f && W.SkyScale>.84f && W.FogScale<=1.45f;
            bSmooth &= FMath::Abs(W.Wind-Prev.Wind)<.03f && FMath::Abs(W.Rain-Prev.Rain)<.013f;
            // Check the sky even on the dry frame immediately before or after rain.
            // The island cycle includes a dry-to-wet transition across its seam.
            bFronts &= FMath::Abs(W.Clear-Prev.Clear)<.022f;
            if (Prev.Rain==0 && W.Rain>0)
            {
                ++WetStarts;
                bFronts &= Prev.Clear<.041f;
            }
            if (Prev.Rain>0 && W.Rain==0)
            {
                ++WetEnds;
                bFronts &= W.Clear<.041f;
            }
            if (W.Rain>.001f)
            {
                bOvercast &= W.Clear<.041f && W.SunScale<.71f && W.SkyScale<.89f
                    && W.FogScale>1.29f && W.Tint.B<.87f;
                const auto Night=Weather::sample(Seed,W.Time,Biome,1.f);
                bNight &= Night.Clear==W.Clear && Night.Rain==W.Rain
                    && Night.SkyScale>W.SkyScale && Night.FogScale<W.FogScale;
            }
            const double Travel=.5*(W.Wind+Prev.Wind)*(W.Time-Prev.Time);
            bSmooth &= FMath::Abs(W.WindSeconds-Prev.WindSeconds-Travel)<.00025;
            bRegion &= W.Rain==0 || Biome==Regions::Autumn || Biome==Regions::Island;
            bRegion &= W.Snow==0 || Biome==Regions::Boreal;
            bRegion &= W.Dust==0 || Biome==Regions::Desert;
            bRegion &= W.Leaves==0 || Biome==Regions::Autumn;
            bRegion &= W.Spray==0 || Biome==Regions::Island;
            bClear |= FCString::Strcmp(W.Name,TEXT("Clear"))==0 && W.Clear>.99f;
            bRain |= FCString::Strcmp(W.Name,TEXT("Rain"))==0 && W.Rain>.7f;
            bSnow |= FCString::Strcmp(W.Name,TEXT("Snow"))==0 && W.Snow>.7f;
            bDust |= FCString::Strcmp(W.Name,TEXT("Dust"))==0 && W.Dust>.6f;

            bStorm &= FMath::Abs(W.Flash-Prev.Flash)<.08f;
            if (W.Flash>.99f && Prev.Flash<=.99f)
            {
                bStorm &= W.Time-LastPeak>150.f;
                LastPeak=W.Time;
            }
            if (W.Thunder>.25f)
            {
                if (Prev.Thunder<=.25f)
                {
                    bStorm &= W.Time-LastPeak>.75f && W.Time-LastPeak<1.4f;
                    LastSound=W.Time;
                }
                Pulse+=.05f;
            }
            else if (Prev.Thunder>.25f)
            {
                bStorm &= Pulse>.8f;
                Pulse=0;
            }
            Prev=W;
        }
        bTitles &= bClear && (Biome==Regions::Boreal ? bSnow : Biome==Regions::Desert ? bDust : bRain);
        bStorm &= (LastSound>0)==(Biome==Regions::Island || Biome==Regions::Autumn);
    }
    TestTrue(TEXT("Weather stays within bounds during a full cycle"),bBounds);
    TestTrue(TEXT("Wind motion and precipitation blend across fronts"),bSmooth);
    TestTrue(TEXT("Cloud cover rolls in before the first drops and lingers after rain"),
        bFronts && WetStarts>0 && WetEnds>0);
    TestTrue(TEXT("Rain dims the sun and skylight under near-total cloud cover"),bOvercast);
    TestTrue(TEXT("Night rain keeps the same cloud deck with gentler fog and fill"),bNight);
    TestTrue(TEXT("Each biome gets its own precipitation and vegetation"),bRegion);
    TestTrue(TEXT("Weather titles include Rain, Snow, Dust and Clear"),bTitles);
    TestTrue(TEXT("A broad cloud pulse precedes a single audible rumble"),bStorm);

    bool bDraw=true, bStable=true, bFixed=true;
    for (unsigned Seed=0; Seed<4; ++Seed)
    {
        const float Time=Seed==0 ? 104.f : Seed==2 ? 128.f : 5.f;
        const auto W=Weather::sample(Seed,Time,Regions::biome(Seed),.78f);
        const FVector Eye(171,0,165);
        const FRotator Look(2,-9,0);
        TArray<FTransform> Instances;
        TArray<int32> Slots;
        Weather::weather([&](int32 Index,const FTransform& Pose)
        {
            const double Radius=FVector::Dist(Eye,Pose.GetTranslation());
            bDraw &= Index>=0 && Index<Weather::SwatchCount && Pose.IsValid();
            bDraw &= Radius>80. && Radius<1230. && Pose.GetScale3D().GetMin()>0.
                     && Pose.GetScale3D().GetMax()<.32;
            Instances.Add(Pose);
            Slots.Add(Index);
        },W,Eye,Look);
        bDraw &= Instances.Num()>8 && Instances.Num()<470;
        int Seen=0;
        Weather::weather([&](int32 Index,const FTransform& Pose)
        {
            bStable &= Instances.IsValidIndex(Seen) && Index==Slots[Seen] && Instances[Seen].Equals(Pose);
            ++Seen;
        },Weather::sample(Seed,Time,Regions::biome(Seed),.78f),Eye,Look);
        bStable &= Seen==Instances.Num();
        int Common=0;
        Weather::weather([&](int32,const FTransform& Pose)
        {
            for (const FTransform& Instance : Instances)
                if (Pose.GetTranslation().Equals(Instance.GetTranslation(),.01))
                {
                    ++Common;
                    break;
                }
        },W,Eye+FVector(7,2,-1),Look+FRotator(0,1,0));
        bFixed &= Common>Instances.Num()/2;
    }
    TestTrue(TEXT("Weather batches are bounded and clear of the muzzle"),bDraw);
    TestTrue(TEXT("Same region and clock reproduce the same transforms"),bStable);
    TestTrue(TEXT("The camera moves independently of the weather"),bFixed);
    TestTrue(TEXT("Insects emerge on a clear autumn night"),
             Weather::sample(0,1,0,0).Fireflies==0 && Weather::sample(0,1,0,1).Fireflies>.75f);
    return true;
}
#endif
