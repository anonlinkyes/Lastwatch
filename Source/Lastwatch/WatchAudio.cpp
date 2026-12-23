#include "WatchAudio.h"
#include "HunterStudy.h"
#include "Arsenal.h"
#include "GunCycle.h"
#include "RifleAudio.h"
#include "WeaponAudio.h"
#include "WeaponReports.h"
#include "WorldFoley.h"
#include "FoeMotion.h"
#include "ImpactAudio.h"
#include "WatchGame.h"
#include "WatchWeather.h"
#include "LandscapeRegions.h"
#include "WatchParty.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundWaveProcedural.h"
#include <atomic>

namespace WatchRifleAudio
{
namespace Detail
{
    // All sound design is deterministic. Build the six instrument settings once
    // per process. A scene change only allocates new playback components.
    constexpr int32 ReportFrames = Rate * 17 / 10;
    constexpr float TwoPi = 6.28318530718f;
    struct FStereo { float L, R; };

    static int32 Frame(float Seconds) { return FMath::RoundToInt(Rate * Seconds); }
    static float Noise(FRandomStream& Rng) { return (Rng.FRand() - .5f) * 3.4641016f; }
    static float Pole(float Hz) { return 1.f - FMath::Exp(-TwoPi * Hz / Rate); }
    static float Decay(float Seconds) { return FMath::Exp(-1.f / (Seconds * Rate)); }

    // Unity-noise-power band pass. Excite several broad, overlapping bands
    // independently so each shot has a new pressure trace and timbre.
    struct FBand
    {
        float A, B, G;
        float X1 = 0, X2 = 0, Y1 = 0, Y2 = 0;

        FBand(float Hz, float Q)
        {
            const float W = TwoPi * Hz / Rate;
            const float Width = FMath::Sin(W) / (2.f * Q);
            G = FMath::Sqrt(Width / (1.f + Width));
            A = 2.f * FMath::Cos(W) / (1.f + Width);
            B = (Width - 1.f) / (1.f + Width);
        }

        float Next(float White)
        {
            const float Y = G * (White - X2) + A * Y1 + B * Y2;
            X2 = X1; X1 = White;
            Y2 = Y1; Y1 = Y;
            return Y;
        }
    };

    // Damped modal response of a struck part. Each mode dies out on its
    // own timescale. The attack under it is a separate, broadband contact.
    static void Mode(TArray<float>& Track, int32 Start, float Hz, float Life, float Level)
    {
        const float D = Decay(Life);
        const float W = TwoPi * Hz / Rate;
        const float A = 2.f * D * FMath::Cos(W), B = D * D;
        float Last = Level * FMath::Sin(W), Older = 0;
        const int32 Stop = FMath::Min(Track.Num(), Start + Frame(7.f * Life));
        for (int32 I = Start; I < Stop; ++I)
        {
            Track[I] += Last;
            const float Current = A * Last - B * Older;
            Older = Last;
            Last = Current;
        }
    }

    static void Clack(TArray<float>& Track, FRandomStream& Rng, float Time, float Level, float Hz)
    {
        const int32 Start = Frame(Time);
        Hz *= Rng.FRandRange(.96f, 1.04f);
        Mode(Track, Start, Hz * .43f, .006f, Level * .30f);
        Mode(Track, Start, Hz, .010f, Level * .24f);
        Mode(Track, Start, Hz * 2.71f, .016f, Level * .10f);
        Mode(Track, Start, Hz * 4.23f, .009f, Level * .076f);
        FBand Tap(2700.f, .72f);
        float Env = Level, RollOff = Decay(.0028f);
        const int32 Stop = FMath::Min(Start + Frame(.020f), Track.Num());
        for (int32 I = Start; I < Stop; ++I)
        {
            Track[I] += Env * (.28f * Tap.Next(Noise(Rng)) + .12f * Noise(Rng));
            Env *= RollOff;
        }
    }

    static void Slide(TArray<float>& Track, FRandomStream& Rng, float From, float To, float Level)
    {
        FBand Steel(3900.f, 1.56f), Rub(820.f, .80f);
        const int32 Start = Frame(From), Stop = FMath::Min(Frame(To), Track.Num());
        float Friction = .65f, Target=.65f, Contact=0.f;
        int32 Next=Start;
        for (int32 I = Start; I < Stop; ++I)
        {
            const float T = float(I - Start) / (Stop - Start);
            const float Speed=4.f*T*(1.f-T);
            if (I>=Next)
            {
                Target=Rng.FRandRange(.20f,1.19f);
                Next=I+FMath::RoundToInt(Rng.FRandRange(57.f,168.f)/(Speed+.29f));
                Contact=Rng.FRandRange(.08f,.61f);
            }
            Friction+=.071f*(Target-Friction);
            Contact*=.963f;
            Track[I] += Level*Speed*((.73f*Friction+Contact)*Rub.Next(Noise(Rng))+
                (.21f*Friction+.28f*Contact)*Steel.Next(Noise(Rng)));
        }
    }

    // A brief rubbing onset, receiver resonances, and tiny, irregular contacts
    // as the load settles. Keep the friction under the latch, not the reverse.
    static void Settle(TArray<float>& Track, FRandomStream& Rng, float At, float Level, float Pitch)
    {
        Mode(Track, Frame(At), 184.f*Pitch, .019f, .19f*Level);
        Mode(Track, Frame(At), 367.f*Pitch, .011f, .072f*Level);
        Mode(Track, Frame(At+.0017f), 1721.f*Pitch, .032f, .036f*Level);
        float Strength=.21f*Level;
        for (int32 I=0; I<5; ++I)
        {
            At+=Rng.FRandRange(.0021f,.0092f);
            const float Hz=Pitch*Rng.FRandRange(723.f,1760.f);
            Clack(Track,Rng,At,Strength,Hz);
            Strength*=.69f;
        }
    }

#include "RecordedLayers.inl"

    static void AddMechanism(TArray<FStereo>& Mix, int32 Caliber, int32 Stage, FRandomStream& Rng,
                             int32 Id = 0, int32 Barrel = 0, float Duration = 0.f, bool bEmpty = false)
    {
        using Watch::Arsenal::Family;
        const auto& Gun=Watch::Arsenal::get(Id);
        const bool bHandgun=Gun.family==Family::Pistol;
        const bool bRapid=Gun.family==Family::SMG;
        const bool bBreech=Gun.family==Family::Shotgun;
        const bool bCylinder=Id==5;
        const bool bTimed=Duration>0.f && Stage>=0 && Stage<=2;
        const float Pitch = (Caliber ? 1.09f : .94f) * (bHandgun ? 1.25f : bRapid ? 1.14f : bBreech ? .82f : 1.f)
                          * (Barrel==1 ? .94f : Barrel==2 ? 1.07f : 1.f);
        TArray<float> Track;
        Track.SetNumZeroed(bTimed ? Mix.Num() : FMath::Min(Frame(.27f), Mix.Num()));
        if (Stage==3) // The repeater cycle, separate from the echoes outside.
        {
            constexpr auto Cycle=Watch::GunCycle::timing(0);
            Clack(Track, Rng, .016f, .14f, 1100.f * Pitch);
            Slide(Track, Rng, .021f, .067f, .026f);
            Clack(Track, Rng, Cycle.rear, .23f, 586.f * Pitch);
            const float Lock = Rng.FRandRange(Cycle.lock-Cycle.jitter,Cycle.lock+Cycle.jitter);
            Clack(Track, Rng, Lock, .24f, 791.f * Pitch);
            Clack(Track, Rng, Lock + .008f, .10f, 1389.f * Pitch);
            Settle(Track,Rng,Lock,.21f,Pitch);
        }
        else if (bBreech || bCylinder)
        {
            // Follow the rig: rotating cylinder or hinged breech, remove
            // the spent set, seat the replacement and snap the latch shut.
            const float Open=bTimed ? .072f*Duration : .084f*Gun.reload;
            const float Seat=bTimed ? .05f*Duration : .045f*Gun.reload;
            const float Lock=bTimed ? .088f*Duration : .032f*Gun.reload;
            if (Stage==0)
            {
                Clack(Track,Rng,.002f,.61f,1149.f*Pitch);
                Slide(Track,Rng,.009f,Open,.034f);
                Mode(Track,Frame(.014f),469.f*Pitch,.052f,.053f);
                Clack(Track,Rng,Open,.73f,486.f*Pitch);
                Settle(Track,Rng,Open,.73f,Pitch);
                Clack(Track,Rng,Open+.014f,.28f,1736.f*Pitch);
                if (bTimed)
                {
                    // The extractor clears the chambers. Falling brass and
                    // spent hulls meet the floor independently in WorldFoley.
                    const float Eject=(Watch::GunCycle::OpenAction-ReloadTimes[0])*Duration;
                    Slide(Track,Rng,Open+.016f,Eject,.043f);
                    Clack(Track,Rng,Eject,.47f,Pitch*(bCylinder ? 1420.f:892.f));
                    Settle(Track,Rng,Eject,.32f,Pitch);
                }
            }
            else if (Stage==1)
            {
                const int32 Contacts=bCylinder ? 6 : Gun.magazine;
                Slide(Track,Rng,.001f,Seat,.058f);
                for (int32 I=0; I<Contacts; ++I)
                {
                    const float At=.002f+Seat*(I+.1f)/Contacts;
                    const float Hz=Rng.FRandRange(1128.f,1785.f)*Pitch;
                    Clack(Track,Rng,At,bCylinder ? .23f : .35f,Hz);
                    Mode(Track,Frame(At),Hz*2.15f,.019f,.017f);
                }
                Clack(Track,Rng,Seat,.85f,714.f*Pitch);
                Settle(Track,Rng,Seat,.78f,Pitch);
            }
            else
            {
                Slide(Track,Rng,.001f,Lock,.036f);
                Clack(Track,Rng,Lock,1.04f,544.f*Pitch);
                Clack(Track,Rng,Lock+.005f,.54f,1322.f*Pitch);
                Settle(Track,Rng,Lock,1.24f,Pitch);
                if (bCylinder)
                {
                    Clack(Track,Rng,Lock+.041f,.38f,1785.f*Pitch);
                    Clack(Track,Rng,Lock+.048f,.25f,965.f*Pitch);
                }
                else Mode(Track,Frame(Lock),112.f*Pitch,.028f,.21f);
            }
        }
        else if (Stage==0) // Release and pull a side or base magazine free.
        {
            // Saltglass needs the glove at the bolt before it can reach
            // the magazine. The repeater's side cassette also travels later.
            const float Contact=bTimed ? Duration*(Id==0 ? .111f : Id==1 ? .128f : .072f) : 0.f;
            const float Draw=bTimed ? Duration*(Id==0 ? .195f : Id==1 ? .189f : .172f) :
                FMath::Min(.193f,.092f*Gun.reload);
            Clack(Track,Rng,Contact+.001f,.65f,1390.f*Pitch);
            Clack(Track,Rng,Contact+.014f,.34f,942.f*Pitch);
            Slide(Track,Rng,Contact+.019f,Draw,.052f);
            Clack(Track,Rng,Draw,.58f,491.f*Pitch);
            Settle(Track,Rng,Draw,.59f,Pitch);
            Clack(Track,Rng,Draw+.018f,.26f,1180.f*Pitch);
        }
        else if (Stage==1) // Magazine bottoms out, then the catch snaps home.
        {
            const float Seat=bTimed ? (Id==0 ? .080f:.050f)*Duration : (Id==0 ? .064f : .046f)*Gun.reload;
            Slide(Track,Rng,.001f,Seat,.061f);
            Clack(Track,Rng,.009f,.27f,924.f*Pitch);
            Clack(Track,Rng,Seat,1.04f,451.f*Pitch);
            Mode(Track,Frame(Seat),139.f*Pitch,.018f,.23f);
            Settle(Track,Rng,Seat,.84f,Pitch);
            Clack(Track,Rng,Seat+.011f,.55f,1580.f*Pitch);
            if (bRapid) Clack(Track,Rng,Seat+.035f,.29f,868.f*Pitch);
            if (bTimed && Id!=0 && !(bEmpty && (Id==1 || bHandgun)))
            {
                // Only the tactical reload pulls these slides back. On
                // empty the hand meets the already-open stop instead.
                Slide(Track,Rng,.144f*Duration,.202f*Duration,.071f);
                Clack(Track,Rng,.202f*Duration,.58f,836.f*Pitch);
            }
        }
        else // Carriage returns, a round chambers and the action locks.
        {
            const float Lock=bTimed ? (Id==0 ? .034f:.067f)*Duration : (Id==0 ? .049f : .035f)*Gun.reload;
            Clack(Track,Rng,.001f,bTimed && Id!=0 ? .27f:.58f,1080.f*Pitch);
            Slide(Track,Rng,.004f,Lock+.009f,.087f);
            Clack(Track,Rng,.47f*Lock,.33f,753.f*Pitch);
            Clack(Track,Rng,Lock,.92f,613.f*Pitch);
            Clack(Track,Rng,Lock+.006f,.62f,1242.f*Pitch);
            Clack(Track,Rng,Lock+.031f,.22f,1440.f*Pitch);
            Mode(Track,Frame(Lock),2650.f*Pitch,.024f,.032f);
            Settle(Track,Rng,Lock,.90f,Pitch);
            if (Id==2) Mode(Track,Frame(Lock+.009f),1576.f,.051f,.045f);
        }

        if (bTimed)
        {
            // Different speeds move the contacts in time, never the
            // frequencies of the steel or the weave of the canvas.
            FBand Cloth(523.f,.77f), Weave(1510.f,.86f);
            const auto WeavePass=[&](float Begin,float End,float Level)
            {
                const int32 First=Frame(Begin*Duration);
                const int32 Last=FMath::Min(Track.Num(),Frame(End*Duration));
                float Rub=.65f;
                for(int32 I=First;I<Last;++I)
                {
                    const float X=float(I-First)/(Last-First);
                    const float Arc=4.f*X*(1.f-X);
                    if((I&255)==0) Rub=Rng.FRandRange(.53f,1.f);
                    Track[I]+=Level*Arc*Arc*Rub*(.62f*Cloth.Next(Noise(Rng))+.16f*Weave.Next(Noise(Rng)));
                }
            };
            if(Stage==0)
            {
                // Stow and retrieve below frame. The soft rim at the mouth
                // of the pouch sits between the two fabric movements.
                WeavePass(.029f,.109f,.014f);
                WeavePass(.189f,.310f,.030f);
                Clack(Track,Rng,.288f*Duration,.169f,577.f*Pitch);
                Settle(Track,Rng,.288f*Duration,.27f,Pitch);
                WeavePass(.311f,.426f,.032f);
                Clack(Track,Rng,.354f*Duration,.152f,1067.f*Pitch);
            }
            else if(Stage==1) WeavePass(.052f,.161f,.026f);
            else WeavePass(.066f,.203f,.033f);
        }
        else if (Stage!=3)
        {
            // Leather, canvas and the player's hand moving across the gun.
            FBand Cloth(521.f,.69f), Buckle(1288.f,.92f);
            for (int32 I=0; I<Track.Num(); ++I)
            {
                const float T=float(I)/Track.Num();
                const float U=4.f*T*(1.f-T);
                Track[I]+=U*U*(.014f*Cloth.Next(Noise(Rng))+.007f*Buckle.Next(Noise(Rng)));
            }
        }
        FFieldTakes::Get().Fit(Track,Id,Stage,bTimed ? Duration:0.f,Pitch,bEmpty,Rng);
        for (int32 I=0; I<Track.Num(); ++I)
        {
            const float Side=Stage==3 ? .08f : Stage==0 ? .03f-.19f*I/Track.Num() :
                             Stage==1 ? -.13f+.18f*I/Track.Num() : .06f;
            Mix[I].L+=(.91f-Side)*Track[I];
            Mix[I].R+=(.91f+Side)*Track[I];
            if (I>=877) Mix[I].L+=Track[I-877]*.093f;
            if (I>=1253) Mix[I].R+=Track[I-1253]*.079f;
        }
    }

    // Short positive pressure front followed by a longer rarefaction.
    static void Pulse(TArray<float>& Blast, float Offset, float Width, float Amplitude)
    {
        const int32 Start = Frame(Offset);
        const int32 Stop = FMath::Min(Start + Frame(10.f * Width), Blast.Num());
        const float D = Decay(Width);
        for (int32 I = Start; I < Stop; ++I)
        {
            Blast[I] += Amplitude * (1.f - float(I - Start) / (Width * Rate));
            Amplitude *= D;
        }
    }

    struct FVoicing
    {
        float Pitch = 1.f, Body = 1.f, Crack = 1.f, Duration = 1.f;
    };

    static void MakeBlast(TArray<float>& Blast, int32 Caliber, int32 Barrel, FRandomStream& Rng,
                          FVoicing Tone = {})
    {
        // Artistic voicing for the first-person mix. .308 has more sustained
        // low-mid energy. The short tube has a wider, more abrupt muzzle crack.
        const float Cut = Barrel == 1 ? -1.f : Barrel == 2 ? 1.f : 0.f;
        const float Pitch = (Caliber == 0 ? 1.f : 1.25f) * (1.f + Cut * .085f) * Rng.FRandRange(.97f, 1.03f)*Tone.Pitch;
        const float Weight = (Caliber == 0 ? 1.f : .82f) * (1.f - .08f * Cut)*Tone.Body;
        const float Edge = (Caliber == 0 ? 1.f : .91f) * (1.f + .31f * Cut)*Tone.Crack;
        const float Life = (Caliber == 0 ? 1.f : .78f) * (1.f - .10f * Cut) * Rng.FRandRange(.94f, 1.06f)*Tone.Duration;

        Blast.SetNumZeroed(Frame(.19f));
        Pulse(Blast, .00010f, .00021f / Pitch, 1.4f * Edge);
        Pulse(Blast, .00024f, .00108f / Pitch, 1.04f * Weight);
        Pulse(Blast, .00086f, .00325f / Pitch, .91f * Weight);
        Mode(Blast, Frame(.001f), 98.f * Pitch, .015f * Life, .47f * Weight);
        // A short barrel throws a broad, fast side jet past the listener.
        // The longer barrel has a slower low-mid bloom and quieter hiss.
        // Let the chamber and the stock decay separately from the muzzle.
        const float Tube=(1.f+.17f*Cut)*Pitch;
        const float Delay=.0027f-.00065f*Cut;
        const float Chamber=Caliber ? 811.f : 602.f;
        Mode(Blast,Frame(Delay),Chamber*Tube,.009f*Life,.123f*Weight);
        Mode(Blast,Frame(Delay+.002f),(Caliber ? 178.f : 137.f)*Tube,.021f*Life,.133f*Weight);
        FBand Jet(1810.f*Tube,.71f), Vent(4140.f*Tube,.98f);
        float Hiss=.124f*Edge, Blow=.106f*Weight;
        const float Hush=Decay(.0105f*Life), Fade=Decay(.023f*Life);
        const int32 Begin=Frame(Delay), Stop=FMath::Min(Blast.Num(),Begin+Frame(.119f*Life));
        for (int32 I=Begin; I<Stop; ++I)
        {
            const float T=FMath::Min(1.f,(I-Begin)*.012f);
            Blast[I]+=T*(Hiss*Vent.Next(Noise(Rng))+Blow*Jet.Next(Noise(Rng)));
            Hiss*=Hush;
            Blow*=Fade;
        }
        FBand Chest(112.f * Pitch, 1.3f), Thump(266.f * Pitch, .88f), Bark(858.f * Pitch, .90f);
        FBand Crack(3150.f * Pitch, .86f), Air(8100.f, 1.35f);
        const float D0 = Decay(.034f * Life), D1 = Decay(.022f * Life), D2 = Decay(.014f * Life);
        const float D3 = Decay(.0077f * Life), D4 = Decay(.0038f * Life);
        float E0 = .25f * Weight, E1 = .34f * Weight, E2 = .44f * Weight;
        float E3 = .45f * Edge, E4 = .27f * Edge;
        float Subsonic = 0.f;
        const float HP = Pole(39.f);
        for (int32 I = 0; I < Blast.Num(); ++I)
        {
            const float Front = FMath::Min(I * .20f, 1.f);
            float V = Blast[I] + Front * (E0 * Chest.Next(Noise(Rng)) + E1 * Thump.Next(Noise(Rng)) +
                E2 * Bark.Next(Noise(Rng)) + E3 * Crack.Next(Noise(Rng)) + E4 * Air.Next(Noise(Rng)));
            E0 *= D0; E1 *= D1; E2 *= D2; E3 *= D3; E4 *= D4;
            Subsonic += HP * (V - Subsonic);
            Blast[I] = (V - Subsonic) * FMath::Min(1.f, (Blast.Num() - I) / 900.f);
        }
    }

    // A second turbulent front from gas expanding around the muzzle.
    // Make the pressure itself different so the field reflections carry
    // the same character, even at a distance where the action is inaudible.
    static void RiflePressure(TArray<float>& Wave,int32 Caliber,int32 Barrel,int32 Seed)
    {
        FRandomStream Gas(Seed);
        const bool bHeavy=Caliber==0;
        const float Cut=Barrel==1 ? -1.f : Barrel==2 ? 1.f:0.f;
        const float Pitch=Gas.FRandRange(.93f,1.07f)*(1.f+.12f*Cut);
        FBand Bloom((bHeavy ? 134.f:365.f)*Pitch,1.24f);
        FBand Shoulder((bHeavy ? 391.f:906.f)*Pitch,.79f);
        FBand Jet(2560.f*Pitch,.81f);
        const int32 Start=Frame(Gas.FRandRange(.0015f,.0028f)-.0006f*Cut);
        const float Fall=Decay((bHeavy ? .031f:.016f)*(1.f-.21f*Cut));
        const float Fast=Decay(.0086f);
        float Energy=bHeavy ? .17f:.19f;
        float Edge=Barrel==2 ? .188f:Barrel==0 ? .075f:.022f;
        const float Split=Pole(1720.f),Body=Pole(344.f),Block=Pole(56.f);
        float Low=0,Mid=0,Bias=0;
        for(int32 I=0;I<Wave.Num();++I)
        {
            Mid+=Split*(Wave[I]-Mid);
            Low+=Body*(Wave[I]-Low);
            // Hold back the treble on long barrels, and retain the short
            // tube's side jet when the stereo image is summed to mono.
            Wave[I]+=Cut*(.21f*(Wave[I]-Mid)-.095f*Low);
            if(I<Start) continue;
            const float Attack=FMath::Min(1.f,(I-Start)/114.f);
            const float Broad=.82f*Bloom.Next(Noise(Gas))+.56f*Shoulder.Next(Noise(Gas));
            const float X=Energy*Broad+Edge*Jet.Next(Noise(Gas));
            Bias+=Block*(X-Bias);
            Wave[I]+=Attack*(X-Bias)*FMath::Min(1.f,(Wave.Num()-I)/960.f);
            Energy*=Fall;
            Edge*=Fast;
        }
    }

    static void Muzzle(TArray<FStereo>& Mix,const TArray<float>& Dry,int32 Barrel,FRandomStream& Rng,
                       bool bRifle=false)
    {
        // Right shoulder. The leading wave reaches the near ear first.
        // The far ear loses a little treble and receives a different
        // reflection off the torso. These paths precede the ground bounce.
        const int32 Lag=Barrel==1 ? 1 : Barrel==2 && !bRifle ? 3 : 2;
        const int32 Body=FMath::RoundToInt(Rng.FRandRange(56.f,83.f));
        const float Shadow=Barrel==1 ? .12f : Barrel==2 ? .29f : .21f;
        float Mask=0, Jacket=0, Chest=0;
        for (int32 I=0; I<Dry.Num(); ++I)
        {
            const float Near=Dry[I];
            Mask+=.58f*(Near-Mask);
            Jacket+=.24f*(Near-Jacket);
            Chest+=.19f*(Jacket-Chest);
            Mix[I].R+=Near;
            Mix[I+Lag].L+=.972f*(Near+Shadow*(Mask-Near));
            Mix[I+Body].R+=.142f*Jacket;
            Mix[I+Body+19].L+=.184f*Chest;
            Mix[I+Body+41].R-=.079f*Chest;
            Mix[I+Body+67].L-=.061f*Jacket;
        }
    }

    static void Reflections(TArray<FStereo>& Mix, const TArray<float>& Dry, FRandomStream& Rng)
    {
        // Extra path length in metres, gain, lateral direction, bandwidth.
        // First the ground and nearby timber, then the treeline and ridge.
        struct FPath { float Meters, Gain, Pan, Hz; };
        constexpr FPath Paths[] = {
            {  2.38f,  .29f,  .09f, 6300.f}, {  4.84f,  .16f, -.67f, 5270.f},
            {  7.13f,  .13f,  .72f, 3970.f}, {  9.45f, -.10f, -.35f, 3320.f},
            { 12.04f,  .14f,  .63f, 4360.f}, { 16.08f,  .11f, -.88f, 3150.f},
            { 22.90f, -.068f, .24f, 2760.f}, { 26.35f,  .06f, -.52f, 3100.f},
            { 37.20f,  .054f, .77f, 2480.f}, { 51.30f,  .044f,-.47f, 2160.f},
            { 69.80f,  .034f,-.74f, 1860.f}, { 94.70f, -.029f, .65f, 1390.f},
            {128.60f,  .021f,-.26f, 1130.f}, {163.00f,  .015f, .52f,  850.f}
        };
        for (const FPath& Path : Paths)
        {
            const int32 At = Frame(Path.Meters / 343.f * Rng.FRandRange(.993f, 1.007f));
            const int32 Lag = FMath::RoundToInt(27.f * Path.Pan);
            const int32 Left = At + FMath::Max(0, Lag), Right = At - FMath::Min(0, Lag);
            const float A = Pole(Path.Hz);
            const float L = Path.Gain * (1.f - .61f * Path.Pan);
            const float R = Path.Gain * (1.f + .61f * Path.Pan);
            float Wall = 0, Scatter = 0;
            for (int32 I = 0; I < Dry.Num(); ++I)
            {
                Wall += A * (Dry[I] - Wall);
                Scatter += A * (Wall - Scatter);
                Mix[Left + I].L += L * Scatter;
                Mix[Right + I].R += R * Scatter;
            }
        }

        // Send the actual barrel pressure through a damped valley at half
        // rate. Three all-pass sections scatter the first return across the
        // trees, avoiding a succession of identical quieter muzzle attacks.
        // Each unequal path gets a different combination of the scattered
        // wavefront. The feedback mix is an orthogonal reflection, with
        // treble loss and a small amount of absorption on each trip.
        struct FScatter
        {
            TArray<float> Memory;
            int32 Head=0;
            float MixIn(float Sample,float Amount)
            {
                const float Out=Memory[Head]-Amount*Sample;
                Memory[Head]=Sample+Amount*Out;
                if (++Head==Memory.Num()) Head=0;
                return Out;
            }
        };
        FScatter A,B,C;
        A.Memory.SetNumZeroed(113);
        B.Memory.SetNumZeroed(257);
        C.Memory.SetNumZeroed(449);
        constexpr int32 Lengths[]={947,1327,1733,2311};
        struct FLine
        {
            TArray<float> Delay;
            int32 Index=0;
            float Gain=0, Low=0;
        };
        FLine Lines[4];
        for (int32 J=0; J<4; ++J)
        {
            Lines[J].Delay.SetNumZeroed(Lengths[J]);
            Lines[J].Gain=FMath::Exp(-6.90776f*Lengths[J]/(.5f*Rate*1.78f));
        }
        float Air=0,OldL=0,OldR=0;
        for (int32 I=0; I+1<Mix.Num(); I+=2)
        {
            const float Wave=I+1<Dry.Num() ? .5f*(Dry[I]+Dry[I+1]) : 0.f;
            Air+=.61f*(Wave-Air);
            const float X=A.MixIn(Air,.67f);
            const float Y=B.MixIn(X,-.61f);
            const float Z=C.MixIn(Y,.65f);
            const float Input[]={.092f*Y,-.105f*Z,.089f*X,.098f*Z};
            float Sum=0;
            for (auto& Line:Lines)
            {
                Line.Low+=.58f*(Line.Delay[Line.Index]-Line.Low);
                Sum+=Line.Low;
            }
            for (int32 J=0; J<4; ++J)
            {
                auto& Line=Lines[J];
                Line.Delay[Line.Index]=Input[J]+Line.Gain*(.5f*Sum-Line.Low);
                if (++Line.Index==Lengths[J]) Line.Index=0;
            }
            const float L=.57f*(Lines[0].Low-Lines[2].Low)+.21f*Lines[3].Low;
            const float R=.55f*(Lines[1].Low+Lines[3].Low)+.23f*Lines[2].Low;
            Mix[I].L+=.5f*(OldL+L); Mix[I].R+=.5f*(OldR+R);
            Mix[I+1].L+=L; Mix[I+1].R+=R;
            OldL=L; OldR=R;
        }
    }

    // The DC blocker and the optional imbue can add a few percent to an
    // already loud shotgun front. Keep the shoulder tangent to the dry
    // signal instead of flattening adjacent peaks at the PCM ceiling.
    static int16 Quantize(float X)
    {
        constexpr float Knee=.87f;
        const float Over=FMath::Abs(X)-Knee;
        if (Over>0.f)
        {
            const float Y=Knee+Over/(1.f+Over/(1.f-Knee));
            X=X<0.f ? -Y : Y;
        }
        return int16(30000.f*X);
    }

    static void Finish(const TArray<FStereo>& Mix, TArray<int16>& PCM, int32 Limit = MAX_int32)
    {
        const int32 End = FMath::Min(Mix.Num(),Limit);
        PCM.SetNumUninitialized(End * Channels);
        float DC[2] = {};
        const float A = Pole(28.f);
        for (int32 I = 0; I < End; ++I)
        {
            const float Tail = FMath::Min(1.f, float(End - I - 1) / 1300.f);
            for (int32 C = 0; C < Channels; ++C)
            {
                const float X = C == 0 ? Mix[I].L : Mix[I].R;
                // Round off only the highest pressure peaks, then DC block.
                const float Soft = X / FMath::Sqrt(1.f + X * X);
                DC[C] += A * (Soft - DC[C]);
                PCM[I * Channels + C] = Quantize(Tail*(Soft-DC[C]));
            }
        }
    }

    // Keep the direct receiver independent of the valley. The early
    // returns use the actual muzzle pressure, never the bolt or enchantment.
    // Three pre-filtered wavefronts replace a filter per path per trigger.
    struct FSource
    {
        TArray<int16> Direct;
        TArray<int16> Pressure[3];
        // Only the three receivers that stay open on empty have a second
        // action. Store its small difference, never a second outdoor tail.
        TArray<int16> OpenDelta;
        int32 OpenOffset=0;

        void OpenAction(const TArray<FStereo>& Mix,const TArray<float>& Stopped,
                        const TArray<float>& Cycling,float Rear)
        {
            TArray<FStereo> Alt;
            Alt.Append(Mix.GetData(),Direct.Num()/Channels);
            for(int32 I=0;I<Stopped.Num();++I)
            {
                const float Change=Stopped[I]-Cycling[I];
                Alt[I+4].L+=.78f*Change;
                Alt[I].R+=.97f*Change;
            }
            TArray<int16> Held;
            Finish(Alt,Held);
            int32 End=Held.Num();
            OpenOffset=Channels*Frame(Rear);
            while(End>OpenOffset && Held[End-1]==Direct[End-1]) --End;
            OpenDelta.SetNumUninitialized(End-OpenOffset);
            for(int32 I=OpenOffset;I<End;++I)
                OpenDelta[I-OpenOffset]=int16(FMath::Clamp(int32(Held[I])-Direct[I],-32767,32767));
        }

        void Capture(const TArray<FStereo>& Mix,const TArray<float>& Wave)
        {
            Finish(Mix,Direct,Frame(.52f));
            constexpr float Cuts[]={5730.f,2850.f,1040.f};
            const int32 End=FMath::Min(Wave.Num(),Frame(.092f));
            for(int32 Colour=0;Colour<3;++Colour)
            {
                const float Smooth=Pole(Cuts[Colour]);
                float Wall=0,Spread=0;
                auto& Trace=Pressure[Colour];
                Trace.SetNumUninitialized(End);
                for(int32 I=0;I<End;++I)
                {
                    Wall+=Smooth*(Wave[I]-Wall);
                    Spread+=Smooth*(Wall-Spread);
                    const float Fade=FMath::Min(1.f,float(End-1-I)/370.f);
                    Trace[I]=int16(29200.f*Fade*Spread/FMath::Sqrt(.68f+Spread*Spread));
                }
            }
        }
    };

    static void MakeReport(int32 Caliber, int32 Barrel, int32 Variation, TArray<int16>& PCM, FSource& Feed)
    {
        FRandomStream Rng(190713 + 6619 * Caliber + 293 * Barrel + 31 * Variation);
        TArray<float> Dry;
        MakeBlast(Dry, Caliber, Barrel, Rng);
        RiflePressure(Dry,Caliber,Barrel,16493+157*Caliber+41*Barrel+179*Variation);
        FFieldTakes::Get().Report(Dry,0,Caliber,Barrel,Variation);
        TArray<FStereo> Mix;
        Mix.SetNumZeroed(ReportFrames);
        Muzzle(Mix,Dry,Barrel,Rng,true);
        TArray<FStereo> Outside;
        Outside.SetNumZeroed(ReportFrames);
        Reflections(Outside, Dry, Rng);
        FFieldTakes::Get().Returns(Outside,0,Barrel,Variation);
        AddMechanism(Mix, Caliber, 3, Rng, 0, Barrel);
        Feed.Capture(Mix,Dry);
        for(int32 I=0;I<ReportFrames;++I)
        {
            Mix[I].L+=Outside[I].L;
            Mix[I].R+=Outside[I].R;
        }
        Finish(Mix, PCM);
    }

    static void Confirm(bool bCritical, TArray<int16>& PCM)
    {
        TArray<float> Tone;
        Tone.SetNumZeroed(Frame(.28f));
        const float Hz = bCritical ? 1480.f : 927.f;
        Mode(Tone, 1, Hz, .04f, .26f);
        Mode(Tone, 1, Hz * 2.04f, .018f, .12f);
        if (bCritical) Mode(Tone, Frame(.048f), 1975.f, .050f, .21f);
        PCM.SetNumUninitialized(Tone.Num() * Channels);
        for (int32 I = 0; I < Tone.Num(); ++I)
        {
            const float Shape = FMath::Min(1.f, FMath::Min(I / 19.f, (Tone.Num() - 1 - I) / 1200.f));
            PCM[I * 2] = PCM[I * 2 + 1] = int16(32767.f * Shape * Tone[I]);
        }
    }

    // Short, local gestures. Pre-render them into the same bank as the
    // action so opening a menu never performs file I/O or starts a new mix.
    static void MakeTouch(FWatchAudio::ETouch Gesture,TArray<int16>& Output)
    {
        using E=FWatchAudio::ETouch;
        FRandomStream Rng(31019+int32(Gesture)*313);
        const bool Page=Gesture==E::Open || Gesture==E::Fold;
        const bool Tick=Gesture==E::Tab;
        const float Length=Tick?.103f:Page?.255f:.313f;
        TArray<float> Cloth;
        Cloth.SetNumZeroed(Frame(Length));
        FBand Grain(Tick?1800.f:Page?2500.f:942.f,.84f),Hide(286.f,1.7f);
        for(int32 I=0;I<Cloth.Num();++I)
        {
            const float T=float(I)/Cloth.Num();
            const float Press=FMath::Square(4*T*(1-T))*(1.f-T);
            const float Drag=.71f+.23f*FMath::Sin(43*T)+.17f*FMath::Sin(139*T);
            Cloth[I]=Press*Drag*((Page?.091f:.038f)*Grain.Next(Noise(Rng))+.051f*Hide.Next(Noise(Rng)));
        }
        if(Tick || Page)
        {
            const float At=Gesture==E::Fold?.165f:.002f;
            Clack(Cloth,Rng,At,.32f,Tick?1403.f:698.f);
            Clack(Cloth,Rng,At+.011f,.18f,Tick?945.f:480.f);
            Mode(Cloth,Frame(At),Tick?938.f:336.f,.026f,.068f);
        }
        else
        {
            const float At=Gesture==E::Turn?.084f:.016f;
            Mode(Cloth,Frame(At),Gesture==E::Grip ? 157.f:221.f,.032f,.061f);
            Clack(Cloth,Rng,At,.18f,Gesture==E::Return?727.f:482.f);
            Slide(Cloth,Rng,At+.006f,At+.137f,.027f);
        }
        TArray<FStereo> Mix;
        Mix.SetNumZeroed(Cloth.Num());
        for(int32 I=0;I<Cloth.Num();++I)
        {
            const float Pan=Tick?0.f:(Gesture==E::Return?-.3f:.3f)*(float(I)/Cloth.Num()-.55f);
            Mix[I]={Cloth[I]*(1-Pan),Cloth[I]*(1+Pan)};
        }
        Finish(Mix,Output);
    }

    struct FBank
    {
        TArray<int16> Reports[2][3][Variations], Parts[2][3], Feedback[2];
        FSource Feeds[2][3][Variations];
        TArray<int16> Touches[int32(FWatchAudio::ETouch::Count)];

        FBank()
        {
            for (int32 Caliber = 0; Caliber < 2; ++Caliber)
            {
                for (int32 Barrel = 0; Barrel < 3; ++Barrel)
                    for (int32 V = 0; V < Variations; ++V)
                        MakeReport(Caliber, Barrel, V, Reports[Caliber][Barrel][V], Feeds[Caliber][Barrel][V]);
                for (int32 Stage = 0; Stage < 3; ++Stage)
                {
                    TArray<FStereo> Mix;
                    Mix.SetNumZeroed(Frame(Stage == 1 ? .18f : .261f));
                    FRandomStream Rng(8763 + 147 * Caliber + 47 * Stage);
                    AddMechanism(Mix, Caliber, Stage, Rng);
                    Finish(Mix, Parts[Caliber][Stage]);
                }
            }
            Confirm(false, Feedback[0]);
            Confirm(true, Feedback[1]);
            for(int32 I=0;I<int32(UE_ARRAY_COUNT(Touches));++I)
                MakeTouch(FWatchAudio::ETouch(I),Touches[I]);
        }
    };

    static const FBank& Bank()
    {
        static const FBank Shared;
        return Shared;
    }
} // namespace Detail

    const TArray<int16>& Report(int32 Caliber, int32 Barrel, int32 Variation)
    {
        return Detail::Bank().Reports[FMath::Clamp(Caliber, 0, 1)][FMath::Clamp(Barrel, 0, 2)]
                                     [FMath::Clamp(Variation, 0, Variations - 1)];
    }

    const TArray<int16>& Mechanism(int32 Caliber, int32 Stage)
    {
        return Detail::Bank().Parts[FMath::Clamp(Caliber, 0, 1)][FMath::Clamp(Stage, 0, 2)];
    }

    int32 Crossings(float Previous, float Current)
    {
        int32 Mask = 0;
        for (int32 I = 0; I < 3; ++I)
            if (Previous < ReloadTimes[I] && Current >= ReloadTimes[I]) Mask |= 1 << I;
        return Mask;
    }

    void FullReload(int32 Caliber, float Duration, TArray<int16>& Output)
    {
        Output.Reset();
        if (!(Duration>0.f) || !FMath::IsFinite(Duration)) return;
        // Very fast reloads can overlap the last mechanism's 261 ms tail.
        Output.SetNumZeroed(Detail::Frame(Duration + .27f) * Channels);
        for (int32 I = 0; I < 3; ++I)
        {
            const auto& Cue = Mechanism(Caliber, I);
            const int32 Offset = Detail::Frame(Duration * ReloadTimes[I]) * Channels;
            for (int32 J = 0; J < Cue.Num(); ++J)
                Output[Offset + J] = int16(FMath::Clamp(int32(Output[Offset + J]) + Cue[J], -32767, 32767));
        }
    }

    static void Propagate(const TArray<int16>& Input, float DistanceMeters, float Pan,
                          float Projection, float AirCutoff, TArray<int16>& Output, int32 Lead = INDEX_NONE)
    {
        // The direct report reaches the ears separately. Air and head shadow
        // soften the snap. Further out the surrounding valley fills in between
        // the ears, no longer panning every late reflection with the gun.
        // The gorge runs beyond a rifle's effective range. A distant
        // report still travels the full source-to-ear path. Reject corrupt
        // distances before allocating more than one second of lead-in.
        Output.Reset();
        if (Input.IsEmpty() || !(DistanceMeters>=0.f && DistanceMeters<=343.f) ||
            !FMath::IsFinite(Pan)) return;
        const float D=DistanceMeters;
        const float Side=FMath::Clamp(Pan,-1.f,1.f);
        const float Level=.53f/(1.f+D*.107f/Projection);
        const int32 Delay=Lead<0 ? Detail::Frame(D/343.f) : FMath::Min(Lead,Rate*5/4);
        const int32 Lag=FMath::RoundToInt(28.f*Side);
        const int32 L=Delay+FMath::Max(Lag,0), R=Delay-FMath::Min(Lag,0);
        const float Filter=AirCutoff/(1.f+.053f*D);
        const float AL=Detail::Pole(Filter/(1.f+.93f*FMath::Max(0.f,Side)));
        const float AR=Detail::Pole(Filter/(1.f+.93f*FMath::Max(0.f,-Side)));
        const float Depth=D/(D+14.f);
        const float Shade=.31f*Depth;
        Output.SetNumZeroed(Input.Num()+(Delay+FMath::Abs(Lag))*Channels);
        float NearL=0.f, NearR=0.f, AirL=0.f, AirR=0.f;
        for (int32 I=0; I<Input.Num()/Channels; ++I)
        {
            const float InL=Input[2*I], InR=Input[2*I+1];
            const float Mid=.5f*(InL+InR);
            const float Bloom=FMath::Clamp((I-Rate*.026f)/(Rate*.134f),0.f,1.f);
            const float Width=.26f+.67f*Bloom;
            const float Bearing=Side*(.64f-.43f*Bloom);
            const float Spread=Level*(1.f+Depth*.48f*Bloom);
            NearL+=AL*(Mid+Width*(InL-Mid)-NearL);
            NearR+=AR*(Mid+Width*(InR-Mid)-NearR);
            AirL+=AL*(NearL-AirL);
            AirR+=AR*(NearR-AirR);
            const float OutL=Spread*(1.f-Bearing)*(NearL+Shade*(AirL-NearL));
            const float OutR=Spread*(1.f+Bearing)*(NearR+Shade*(AirR-NearR));
            Output[2*(L+I)]=int16(FMath::Clamp(OutL,-30000.f,30000.f));
            Output[2*(R+I)+1]=int16(FMath::Clamp(OutR,-30000.f,30000.f));
        }
    }

    void Distant(const TArray<int16>& Input, float DistanceMeters, float Pan, TArray<int16>& Output)
    {
        Propagate(Input,DistanceMeters,Pan,1.f,10400.f,Output);
    }
} // namespace WatchRifleAudio

#include "WeaponAudio.inl"
#include "WeaponReports.inl"

struct FWatchFieldStream
{
    static_assert(Watch::Foley::Rate==Watch::ImpactAudio::Rate);
    Watch::Reports::Mixer Reports; // game thread only
    uint32 ShotOrder[Watch::PlayerCount]{};
    Watch::Reports::Bus Teammates;
    Watch::ImpactAudio::Batch Pending; // game thread only
    Watch::ImpactAudio::Mixer Impacts; // audio thread only
    Watch::Foley::Director Director; // game thread only
    Watch::Foley::Engine Synthesis; // audio thread only
    // One writer and one reader. Never wait for an audio device that has
    // been suspended in the background, or touch game objects in the mixer.
    static constexpr uint32 Capacity = 64;
    struct FMessage
    {
        Watch::Foley::Frame Frame;
        Watch::ImpactAudio::Batch Contacts;
        double Published=0;
    };
    FMessage Queue[Capacity];
    double CheckVoice=0;
    std::atomic<uint32> Head{0}, Tail{0};
    int16 Scratch[2048]{};

    void Send(const Watch::Foley::Frame& Data)
    {
        if(Data.relocate)
        {
            Reports.reset();
            Teammates.travel();
        }
        const uint32 At = Head.load(std::memory_order_relaxed);
        const uint32 Next = (At+1)%Capacity;
        if (Next==Tail.load(std::memory_order_acquire)) { Pending.count=0; return; }
        Queue[At]={Data,Pending,FPlatformTime::Seconds()};
        Pending.count=0;
        Head.store(Next,std::memory_order_release);
    }
    void Fill(USoundWaveProcedural* Wave,int32 Samples)
    {
        uint32 At = Tail.load(std::memory_order_relaxed);
        const uint32 End = Head.load(std::memory_order_acquire);
        const double Now=FPlatformTime::Seconds();
        const double Expiry=Now-.25;
        Teammates.receive(Now);
        while (At!=End)
        {
            // Do not replay a suspended tab's entire footstep and storm
            // history in the first audio block after returning to the game.
            if (Queue[At].Published>=Expiry)
            {
                Synthesis.feed(Queue[At].Frame);
                Impacts.feed(Queue[At].Contacts,Queue[At].Frame.relocate);
            }
            At=(At+1)%Capacity;
        }
        Tail.store(At,std::memory_order_release);
        while (Samples>0)
        {
            const int32 Frames = FMath::Min(1024,(Samples+1)/2);
            Synthesis.render(Scratch,Frames);
            Impacts.mix(Scratch,Frames);
            Teammates.mix(Scratch,Frames);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Scratch),Frames*2*int32(sizeof(int16)));
            Samples-=Frames*2;
        }
    }
};

bool FWatchAudio::HasRecordings()
{
    return !WatchRifleAudio::Detail::FFieldTakes::Get().Samples.IsEmpty();
}

const TArray<int16>& FWatchAudio::TouchPCM(ETouch Gesture)
{
    check(Gesture<ETouch::Count);
    return WatchRifleAudio::Detail::Bank().Touches[int32(Gesture)];
}

void FWatchAudio::Touch(ETouch Gesture)
{
    if(!Voices[0].IsValid() || Gesture>=ETouch::Count) return;
    Start(TouchStart+(Gesture<=ETouch::Fold?0:1),TouchPCM(Gesture),Gesture==ETouch::Tab?.37f:.53f);
}

void FWatchAudio::Initialize(AActor* Owner)
{
    if (!Owner || !Owner->GetWorld() || !Owner->GetWorld()->AllowAudioPlayback() || !FApp::CanEverRenderAudio()) return;
    WatchRifleAudio::Detail::Bank();
    for (auto& Slot : Voices)
    {
        auto* Voice = NewObject<UAudioComponent>(Owner);
        Voice->SetupAttachment(Owner->GetRootComponent());
        Voice->SetAutoActivate(false);
        Voice->bAutoDestroy = false;
        Voice->bStopWhenOwnerDestroyed = true;
        Voice->bAllowSpatialization = false; // The PCM already encodes the two ears.
        Voice->RegisterComponent();
        Slot = Voice;
    }
}

void FWatchAudio::FoeStep(int32 Index, const FoeMotion::FState& Pose, float OrraCm)
{
    // PoseFoes and the director both run on the game thread. Only the
    // selected foreground event is sent to the audio render callback.
    if (Field) Field->Director.plant(Index,Pose.StepSide,float(.01*Pose.StepPoint.X),
        float(.01*Pose.StepPoint.Y),Pose.StepPoint.Z>4.,Pose.bImpact,
        OrraCm,float(.01*Pose.Contact.X),float(.01*Pose.Contact.Y));
}

void FWatchAudio::Opening(float Clock, const FVector& ViewCm, float Yaw)
{
    if (!Voices[0].IsValid()) return;
    if (!Field) Field=MakeShared<FWatchFieldStream,ESPMode::ThreadSafe>();
    const Watch::Foley::Listener Eye{float(ViewCm.X*.01),float(ViewCm.Y*.01),Yaw};
    SendField(Field->Director.opening(Clock,Eye));
}

void FWatchAudio::Ambience(float Clock, const FVector& ViewCm, float Yaw, const Watch::Match& Match,
                           int32 Slot, bool bOnRoad)
{
    // The offscreen study copies the same foreground calls before mixing.
    // Keep the director running without opening an audio device for the test.
    const bool Audible=Voices[0].IsValid();
#if WITH_DEV_AUTOMATION_TESTS
    auto* Study=Watch::HunterStudy::Capture;
    if (!Audible && !(Study && Study->Audio)) return;
#else
    if (!Audible) return;
#endif
    if (!Field) Field=MakeShared<FWatchFieldStream,ESPMode::ThreadSafe>();
    const Watch::Foley::Listener Eye{float(ViewCm.X*.01),float(ViewCm.Y*.01),Yaw};
    Watch::Foley::WeatherMix Mix;
    const auto Weather = Watch::Weather::sample(Match.seed,Match.clock,int(Watch::Regions::biome(Match.seed)),Match.night());
    Mix = {Weather.Rain,Weather.Wind,Weather.Snow,Weather.Dust,Weather.Thunder,Weather.Spray};
    const auto Calls=Field->Director.live(Clock,Eye,Match,Slot,bOnRoad,Mix);
#if WITH_DEV_AUTOMATION_TESTS
    if (Study && Study->Audio) *Study->Audio=Calls;
#endif
    if (Audible) SendField(Calls);
}

void FWatchAudio::SendField(const Watch::Foley::Frame& Frame)
{
    auto* Anchor = Voices[0].Get();
    if (!Anchor || !Anchor->GetWorld() || !Anchor->GetOwner()) return;
    const auto* Party = Anchor->GetWorld()->GetGameInstance<UWatchParty>();
    const float Master = Party ? Party->SoundScale() : 1.f;
    Field->Send(Frame);
    auto* Voice = FieldVoice.Get();
    if (!Voice)
    {
        Voice = NewObject<UAudioComponent>(Anchor->GetOwner());
        Voice->SetupAttachment(Anchor->GetOwner()->GetRootComponent());
        Voice->SetAutoActivate(false);
        Voice->bAutoDestroy = false;
        Voice->bAllowSpatialization = false;
        Voice->bReverb = false;
        Voice->bStopWhenOwnerDestroyed = true;
        Voice->SetVolumeMultiplier(Master);
        Voice->RegisterComponent();
        auto* Sound=NewObject<USoundWaveProcedural>(Voice);
        Sound->NumChannels=2;
#if UE_VERSION_OLDER_THAN(5, 6, 0)
        Sound->SetSampleRate(Watch::Foley::Rate);
#else
        Sound->SetSampleRate(Watch::Foley::Rate,false);
#endif
        Sound->Duration=INDEFINITELY_LOOPING_DURATION;
        Sound->bLooping=true;
        Sound->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        Sound->OnSoundWaveProceduralUnderflow.BindLambda(
            [Shared=Field](USoundWaveProcedural* Wave,int32 Needed){ Shared->Fill(Wave,Needed); });
        Voice->SetSound(Sound);
        FieldVoice=Voice;
        Voice->Play();
        Field->CheckVoice=FPlatformTime::Seconds()+1.;
    }
    else if (FPlatformTime::Seconds()>=Field->CheckVoice)
    {
        if (!Voice->IsPlaying() && Master>0.f) Voice->Play();
        Field->CheckVoice=FPlatformTime::Seconds()+1.;
    }
    if (LastVolume!=Master)
    {
        Voice->SetVolumeMultiplier(Master);
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Voices));++I)
            if (auto* Active=Voices[I].Get())
                if (Active->IsPlaying()) Active->SetVolumeMultiplier(Master*Levels[I]);
        LastVolume=Master;
    }
}

void FWatchAudio::Start(int32 Index, const TArray<int16>& PCM, float Level)
{
    UAudioComponent* Voice = Voices[Index].Get();
    if (!Voice || PCM.IsEmpty()) return;
    Voice->Stop();
    Levels[Index] = Level;
    const auto* Party = Voice->GetWorld()->GetGameInstance<UWatchParty>();
    const float Gain = (Party ? Party->SoundScale() : 1.f) * Level;
    if (Gain <= 0.f) return;
    // A procedural queue is consumed on the audio thread. Each active voice
    // owns its own queue even when the same variation is playing elsewhere.
    auto* Sound = NewObject<USoundWaveProcedural>(Voice);
    Sound->NumChannels = WatchRifleAudio::Channels;
#if UE_VERSION_OLDER_THAN(5, 6, 0)
    Sound->SetSampleRate(WatchRifleAudio::Rate);
#else
    Sound->SetSampleRate(WatchRifleAudio::Rate, false);
#endif
    Sound->Duration = float(PCM.Num()) / (WatchRifleAudio::Rate * WatchRifleAudio::Channels);
    Sound->bLooping = false;
    Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * int32(sizeof(int16)));
    Voice->SetSound(Sound);
    Voice->SetVolumeMultiplier(Gain);
    Voice->Play();
    Voice->StopDelayed(Sound->Duration + .04f);
}

void FWatchAudio::Shot(int32 Caliber, int32 Barrel)
{
    if (!Voices[0].IsValid()) return;
    const uint32 Event = LocalCount++;
    Start(Event % LocalVoices, WatchRifleAudio::Report(Caliber, Barrel, WatchRifleAudio::TakeIndex(Event)),
          WatchRifleAudio::ShotLevel);
}

void FWatchAudio::RemoteShot(int32 Caliber, int32 Barrel, float DistanceMeters, float Pan)
{
    if (!Voices[0].IsValid()) return;
    const uint32 Event = RemoteCount++;
    const auto& PCM = WatchRifleAudio::Report(Caliber, Barrel, WatchRifleAudio::TakeIndex(Event));
    WatchWeaponAudio::Remote(PCM,0,Caliber,Barrel,DistanceMeters,Pan,RemoteBuffer);
    Start(LocalVoices + Event % RemoteVoices, RemoteBuffer, WatchRifleAudio::ShotLevel);
}

void FWatchAudio::Weapon(int32 Id, int32 Caliber, int32 Barrel, int32 Element, float Gain)
{
    if (!Voices[0].IsValid() || Gain <= 0.f) return;
    const uint32 Event = LocalCount++;
    const auto& PCM = WatchWeaponAudio::Take(Id, Caliber, Barrel, Element, WatchRifleAudio::TakeIndex(Event), WeaponBuffer);
    Start(Event % LocalVoices, PCM, WatchRifleAudio::ShotLevel * FMath::Min(1.f,Gain));
}

void FWatchAudio::RemoteWeapon(int32 Id, int32 Caliber, int32 Barrel, int32 Element, float DistanceMeters, float Pan)
{
    if (!Voices[0].IsValid()) return;
    const uint32 Event = RemoteCount++;
    const auto& PCM = WatchWeaponAudio::Take(Id, Caliber, Barrel, Element, WatchRifleAudio::TakeIndex(Event+5u), WeaponBuffer);
    WatchWeaponAudio::Remote(PCM,Id,Caliber,Barrel,DistanceMeters,Pan,RemoteBuffer);
    Start(LocalVoices + Event % RemoteVoices, RemoteBuffer, WatchRifleAudio::ShotLevel);
}

void FWatchAudio::FieldReport(const Watch::Match& World,int32 Source,int32 Listener,float Yaw,int32 Recent)
{
    if(!Voices[0].IsValid() || Recent<=0 || Source<0 || Source>=Watch::PlayerCount) return;
    if(!Field) Field=MakeShared<FWatchFieldStream,ESPMode::ThreadSafe>();
    if(Source==Listener)
    {
        const auto Plan=Field->Reports.render(World,Source,Listener,Yaw,1,LocalCount,WeaponBuffer);
        if(Plan.rounds) Start(LocalCount++ % LocalVoices,WeaponBuffer,WatchRifleAudio::ShotLevel);
    }
    else
    {
        auto& Serial=Field->ShotOrder[Source];
        const auto Plan=Field->Reports.render(World,Source,Listener,Yaw,Recent,Serial+7u*uint32(Source),RemoteBuffer);
        if(!Plan.rounds) return;
        Serial+=uint32(Plan.rounds);
        Field->Teammates.send(RemoteBuffer,FPlatformTime::Seconds());
    }
}

void FWatchAudio::Cast(int32 Spell, float Gain)
{
    if (!Voices[0].IsValid() || !Watch::Resonance::validSpell(Spell) || Gain <= 0.f) return;
    const uint32 Event = MagicCount++;
    Start(ActionStart + 5 + Event % 3, WatchWeaponAudio::Spell(Spell, Event % WatchRifleAudio::Variations),
          WatchWeaponAudio::CastLevel * FMath::Min(1.f,Gain));
}

void FWatchAudio::RemoteCast(int32 Spell, const FVector& Origin, const FVector& Target, bool bHit,
                             const FVector& Listener, float ViewYaw, float CastAge)
{
    if (!Voices[0].IsValid()) return;
    WatchWeaponAudio::SpatialCast(Spell,WatchRifleAudio::TakeIndex(RemoteCount),Origin,Target,bHit,
                                  Listener,ViewYaw,CastAge,RemoteBuffer);
    if (RemoteBuffer.IsEmpty()) return;
    const uint32 Event=RemoteCount++;
    Start(LocalVoices + Event % RemoteVoices,RemoteBuffer,WatchWeaponAudio::CastLevel);
}

void FWatchAudio::SurfaceHit(int32 WeaponId, Watch::Collision::Material Surface, const FVector& StartCm,
                             const FVector& EndCm, const FVector& Normal, const FVector& ListenerCm,
                             float ViewYaw, bool bLocal, const Watch::Match& World)
{
    if (!Field || !Voices[0].IsValid()) return;
    // PoseMagic runs before Ambience. Submit the hit in that same field
    // block, under the shared sound fader and independent of music volume.
    Field->Pending.add(Watch::ImpactAudio::locate(WeaponId,Surface,StartCm,EndCm,
                                                 Normal,ListenerCm,ViewYaw,bLocal,World));
}

void FWatchAudio::CaseLand(int32 WeaponId, const FVector& WorldPoint, const FVector& Listener, float ViewYaw,
                           float Gain, Watch::Collision::Material Surface, float Slide)
{
    if (!Field || !Voices[0].IsValid()) return;
    Field->Director.caseLand(WeaponId,{float(Listener.X*.01),float(Listener.Y*.01),ViewYaw},
        float(WorldPoint.X*.01),float(WorldPoint.Y*.01),float((WorldPoint.Z-Listener.Z)*.01),Gain,0.f,Surface,Slide);
}

void FWatchAudio::ReloadProgress(float Previous, float Current, int32 Caliber, int32 Id, int32 Barrel,
                                float Duration,bool bEmpty)
{
    if (!Voices[0].IsValid()) return;
    const int32 Cues = WatchRifleAudio::Crossings(Previous, Current);
    for (int32 I = 0; I < 3; ++I)
    {
        if (!(Cues & (1 << I))) continue;
        if (Duration>0.f)
        {
            WatchWeaponAudio::Motion(Id,Caliber,Barrel,I,Duration,bEmpty,LocalCount,Current,WeaponBuffer);
            Start(ActionStart+I,WeaponBuffer,WatchRifleAudio::ReloadLevel);
        }
        else Start(ActionStart+I,WatchWeaponAudio::Reload(Id,Caliber,Barrel,I),WatchRifleAudio::ReloadLevel);
    }
}

void FWatchAudio::CancelReload()
{
    WatchRifleAudio::FadeReload(Voices+ActionStart);
}

void FWatchAudio::Play(ECue Cue)
{
    if (!Voices[0].IsValid()) return;
    if (Cue == RifleA || Cue == RifleB) Shot(0, 0);
    else if (Cue == Reload)
    {
        TArray<int16> PCM;
        WatchRifleAudio::FullReload(0, 1.65f, PCM);
        Start(ActionStart, PCM, WatchRifleAudio::ReloadLevel);
    }
    else if (Cue == Impact || Cue == Critical)
    {
        const int32 Kind = Cue == Critical ? 1 : 0;
        Start(ActionStart + 3 + Kind, WatchRifleAudio::Detail::Bank().Feedback[Kind], .48f);
    }
}
