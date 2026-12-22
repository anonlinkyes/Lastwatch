// Included from WatchAudio.cpp to share the pressure model, filters, modal
// synthesis and stereo mastering used by the original two chamberings.
namespace WatchWeaponAudio
{
namespace Detail
{
    using namespace WatchRifleAudio;
    using namespace WatchRifleAudio::Detail;
    using Watch::Arsenal::Family;

    // Narrow, moving bands of wind, fire or air displaced by a passing blade.
    static void Rush(TArray<float>& Signal, FRandomStream& Rng, float At, float Length,
                     float From, float To, float Width, float Level)
    {
        FBand A(From, Width), B(To, Width);
        const int32 Begin = Frame(At), Count = Frame(Length);
        const int32 Stop = FMath::Min(Begin+Count, Signal.Num());
        for (int32 I=Begin; I<Stop; ++I)
        {
            const float U = float(I-Begin)/Count;
            const float Arch = 4.f*U*(1.f-U);
            const float X = Noise(Rng);
            Signal[I] += Level*Arch*Arch*FMath::Lerp(A.Next(X),B.Next(X),U);
        }
    }

    static void Glide(TArray<float>& Signal, float At, float Length, float From, float To, float Level)
    {
        const int32 Begin = Frame(At), Count = Frame(Length);
        const int32 Stop = FMath::Min(Begin+Count,Signal.Num());
        float Phase = 0;
        for (int32 I=Begin; I<Stop; ++I)
        {
            const float U = float(I-Begin)/Count;
            const float Arch = 4.f*U*(1.f-U);
            Phase += (TwoPi/Rate)*FMath::Lerp(From,To,U*(2.f-U));
            Signal[I] += Level*Arch*Arch*FMath::Sin(Phase);
        }
    }

    // Earliest reflection and a diffuse stereo return. The first 250 ms
    // carry the lateral motion of a hand, edge or spark in front of the eyes.
    static void Spread(const TArray<float>& Source, TArray<FStereo>& Mix, float Pan, float Travel)
    {
        Mix.SetNumZeroed(Source.Num());
        float Left = 0, Right = 0;
        for (int32 I=0; I<Mix.Num(); ++I)
        {
            const float Time = FMath::Min(1.f,I/(Rate*.25f));
            const float Side = Pan + Travel*(Time-.5f);
            const float X = Source[I];
            Left += .31f*((I>=811 ? Source[I-811] : 0.f)-Left);
            Right += .25f*((I>=1259 ? Source[I-1259] : 0.f)-Right);
            const float A = I>=2381 ? Mix[I-2381].R : 0.f;
            const float B = I>=3149 ? Mix[I-3149].L : 0.f;
            Mix[I].L = (1.f-Side)*X+.23f*Left-.124f*A+.083f*B;
            Mix[I].R = (1.f+Side)*X+.21f*Right+.135f*B+.071f*A;
        }
    }

    static void Firearm(int32 Id, int32 Caliber, int32 Barrel, int32 V, TArray<int16>& PCM, FSource& Feed)
    {
        // Per model: resonant frequency, body, edge and pressure decay.
        constexpr FVoicing Tone[] = {
            {1.f,1.f,1.f,1.f}, {.86f,1.19f,.99f,1.21f}, {1.13f,.93f,1.15f,.89f},
            {1.58f,.58f,.42f,.51f}, {1.41f,.69f,.67f,.63f}, {1.22f,.79f,.81f,.78f},
            {.76f,1.12f,.82f,1.32f}, {.85f,1.05f,.96f,1.12f}, {.69f,1.15f,1.03f,1.41f},
            {1.58f,.56f,.65f,.45f}, {1.69f,.49f,.61f,.41f}, {1.41f,.65f,.73f,.56f}
        };
        const auto& Gun = Watch::Arsenal::get(Id);
        const bool Rapid = Gun.family==Family::SMG;
        const auto Cycle=Watch::GunCycle::timing(Id);
        const auto Profile = Tone[FMath::Clamp(Id,0,int32(UE_ARRAY_COUNT(Tone))-1)];
        FRandomStream Rng(18341+127*Id+691*Caliber+43*Barrel+1109*V);
        TArray<float> Pressure, Action, Held;
        MakeBlast(Pressure,Caliber,Barrel,Rng,Profile);
        Action.SetNumZeroed(Frame(.49f));
        const float Metal = Rng.FRandRange(.966f,1.034f);
        const auto LockTime=[&]()
        {
            return Cycle.jitter>0.f ? Rng.FRandRange(Cycle.lock-Cycle.jitter,Cycle.lock+Cycle.jitter) : Cycle.lock;
        };
        if (Gun.family==Family::Shotgun)
        {
            // Broad, low report under one spread of very short gas jets.
            // Seven separate gunshot samples would multiply the loudness.
            for (int32 P=0; P<Gun.pellets; ++P)
                Pulse(Pressure,.0011f+.00092f*P,Rng.FRandRange(.00025f,.0008f),Rng.FRandRange(.13f,.34f));
            Mode(Pressure,Frame(.004f),73.f*Metal,.037f,.38f);
            Mode(Pressure,Frame(.006f),148.f*Metal,.024f,.16f);
            Rush(Pressure,Rng,.003f,.066f,908.f,183.f,1.1f,.154f);
            Clack(Action,Rng,Cycle.rear,.20f,650.f*Metal);
            // These three guns all break at the hinge at reload. No pump
            // cycling or loose shell hits between shots on a closed breech.
            const float Lock=LockTime();
            Settle(Action,Rng,Lock,.24f,Metal*.81f);
            Mode(Action,Frame(Lock),289.f*Metal,.031f,.084f);
            Clack(Action,Rng,Lock+.009f,.126f,1020.f*Metal);
            if (Id==7) Rush(Action,Rng,.037f,.175f,1900.f,380.f,.75f,.026f);
            if (Id==8)
            {
                Mode(Action,Frame(.034f),393.f,.127f,.058f);
                Mode(Action,Frame(.034f),1001.f,.109f,.028f);
            }
        }
        else if (Gun.family==Family::Rifle)
        {
            RiflePressure(Pressure,Caliber,Barrel,25373+431*Id+157*Caliber+41*Barrel+179*V);
            if (Id==1)
            {
                Slide(Action,Rng,Cycle.start,Cycle.rear+.012f,.039f);
                Clack(Action,Rng,Cycle.rear,.227f,677.f*Metal);
                Mode(Action,Frame(Cycle.rear+.016f),2385.f*Metal,.077f,.023f);
                Held=Action;
                Slide(Action,Rng,Cycle.forward,Cycle.lock+.011f,.027f);
                Clack(Action,Rng,Cycle.lock,.202f,852.f*Metal);
            }
            else
            {
                // The station coil discharges even when the imbue is dry.
                Glide(Action,.005f,.13f,1640.f*Metal,394.f*Metal,.067f);
                Clack(Action,Rng,Cycle.rear,.283f,872.f*Metal);
                Clack(Action,Rng,Cycle.lock,.164f,592.f*Metal);
                Mode(Action,Frame(Cycle.lock+.005f),1576.f,.096f,.042f);
            }
        }
        else if (Id==5)
        {
            // Icehouse keeps the cases inside its rotating compressor.
            const float Pawl=LockTime();
            Clack(Action,Rng,Cycle.rear,.27f,966.f*Metal);
            Slide(Action,Rng,Cycle.forward,Pawl,.022f);
            Clack(Action,Rng,Pawl,.264f,1575.f*Metal);
            Clack(Action,Rng,Pawl+.008f,.139f,1210.f*Metal);
            Settle(Action,Rng,Pawl,.164f,Metal*1.18f);
        }
        else
        {
            const float Back = Cycle.rear;
            const float Return = LockTime();
            Clack(Action,Rng,Back,.155f,(Rapid ? 1380.f : 1190.f)*Metal);
            Mode(Action,Frame(Back),1986.f*Metal,.024f,Rapid ? .046f : .069f);
            if (!Rapid) Held=Action;
            Slide(Action,Rng,Back,Return,Rapid ? .024f : .034f);
            Clack(Action,Rng,Return,Rapid ? .147f : .235f,(Rapid ? 921.f : 789.f)*Metal);
            Clack(Action,Rng,Return+.0043f,.084f,1682.f*Metal);
            // Receiver and return spring underneath the muzzle. These
            // are fixed parts of the weapon even on an uncharged shot.
            if (Rapid)
            {
                const float Catch=Return+.0017f;
                Mode(Action,Frame(Catch),(Id==10 ? 526.f : Id==11 ? 311.f : 421.f)*Metal,.011f,.061f);
                Mode(Action,Frame(Catch+.001f),1225.f*Metal,.008f,.022f);
                if (Id==9) Clack(Action,Rng,Catch+.0053f,.053f,1141.f*Metal);
                if (Id==10) Mode(Action,Frame(Back+.003f),2813.f*Metal,.025f,.013f);
                if (Id==11) Rush(Action,Rng,.018f,.058f,2711.f,798.f,.81f,.022f);
            }
            else
            {
                // The small pistol has a dry, short slide stop. The
                // heavier pilot assembly settles with a small vent of air.
                Mode(Action,Frame(Return),Metal*(Id==3 ? 557.f : 393.f),.016f,.079f);
                Mode(Action,Frame(Return+.001f),Metal*(Id==3 ? 2362.f : 1627.f),.022f,.031f);
                if (Id==4) Rush(Action,Rng,.031f,.103f,1931.f,479.f,1.61f,.028f);
            }
            // First ground contacts are rendered separately by WorldFoley.
        }

        TArray<FStereo> Mix;
        Mix.SetNumZeroed(Rapid ? Frame(.742f) : ReportFrames);
        FFieldTakes::Get().Report(Pressure,Id,Caliber,Barrel,V);
        Muzzle(Mix,Pressure,Barrel,Rng,Gun.family==Family::Rifle);
        for (int32 I=0; I<Action.Num(); ++I)
        {
            Mix[I+4].L += .78f*Action[I];
            Mix[I].R += .97f*Action[I];
        }
        Feed.Capture(Mix,Pressure);
        if (!Held.IsEmpty())
        {
            // The last case clears at the same time. A little spring and
            // stop engagement replaces the closing stroke until reloading.
            FRandomStream Latch(14371+V*89+Id*127+Caliber*733);
            const float Contact=Cycle.rear+(Id==1 ? .009f:.004f);
            Clack(Held,Latch,Contact,Id==1 ? .19f:.26f,Metal*(Id==1 ? 1176.f:1542.f));
            Mode(Held,Frame(Contact),Metal*(Id==3 ? 718.f:522.f),.017f,.051f);
            Feed.OpenAction(Mix,Held,Action,Cycle.rear);
        }
        Reflections(Mix,Pressure,Rng);
        FFieldTakes::Get().Returns(Mix,Id,Barrel,V);
        Finish(Mix,PCM);
    }

    static void Swing(int32 Id, int32 V, TArray<int16>& PCM)
    {
        const bool Pike = Id==14, Saber = Id==13, Hammer = Id==15;
        FRandomStream Rng(19799+Id*591+V*41);
        const float Pitch = Rng.FRandRange(.94f,1.06f);
        const float Length = Saber ? .147f : Pike ? .202f : Hammer ? .31f : .214f;
        TArray<float> Stroke;
        Stroke.SetNumZeroed(Frame(Hammer ? 1.15f : .84f));
        // Cloth and hand movement start under the stroke. No confirmation
        // thump here. A swing through air must not promise the player a hit.
        Rush(Stroke,Rng,.001f,.083f,545.f,1281.f,.65f,.036f);
        Clack(Stroke,Rng,.017f,.074f,(Pike ? 389.f : 311.f)*Pitch);
        Rush(Stroke,Rng,.01f,Length,(Saber ? 1367.f : 738.f)*Pitch,
             (Hammer ? 112.f : Pike ? 298.f : 192.f)*Pitch,.93f,Saber ? .125f : .154f);
        Rush(Stroke,Rng,.037f,Length*.7f,336.f*Pitch,107.f*Pitch,1.5f,Hammer ? .206f : .125f);
        if (Saber || Pike)
        {
            Glide(Stroke,.019f,Length,1012.f*Pitch,(Pike ? 488.f : 363.f)*Pitch,.065f);
            Mode(Stroke,Frame(Length*.71f),(Pike ? 798.f : 1230.f)*Pitch,.112f,.045f);
            Mode(Stroke,Frame(Length*.74f),(Pike ? 1355.f : 2041.f)*Pitch,.087f,.023f);
        }
        else
        {
            Mode(Stroke,Frame(.089f),(Hammer ? 94.f : 147.f)*Pitch,.056f,.087f);
            Mode(Stroke,Frame(Length*.63f),(Hammer ? 297.f : 587.f)*Pitch,.098f,.049f);
            if (Hammer) Mode(Stroke,Frame(.188f),447.f*Pitch,.249f,.047f);
        }
        Rush(Stroke,Rng,Length,.148f,215.f,532.f,.61f,.026f);
        TArray<FStereo> Mix;
        Spread(Stroke,Mix,.037f,Pike ? -.19f : Saber ? 1.19f : -.95f);
        Finish(Mix,PCM);
    }


    static void Conjure(int32 Element, bool Greater, bool Infusion, int32 V, TArray<int16>& PCM)
    {
        FRandomStream Rng(10541+Element*113+V*97+(Greater ? 713 : 0)+(Infusion ? 31 : 0));
        TArray<float> Trace;
        Trace.SetNumZeroed(Frame(Infusion ? .71f : Greater ? 2.22f : 1.68f));
        const float Pitch = Rng.FRandRange(.968f,1.032f);
        const float Arc = Infusion ? .015f : Greater ? .089f : .054f;
        if (!Infusion)
        {
            Rush(Trace,Rng,.001f,Arc*1.61f,322.f,2117.f,.72f,.085f);
            Glide(Trace,.002f,Arc*1.24f,179.f,666.f,.044f);
        }
        if (Element==0)
        {
            // Lamplight: two lamps, an open fifth and the folded answer of
            // the village melody. A shelter adds another pair of low bells.
            constexpr float Keys[] = {293.665f,440.f,493.883f,440.f,369.994f};
            const int32 Count = Greater ? 5 : 3;
            for (int32 I=0; I<Count; ++I)
            {
                const float At = Arc + .099f*I;
                const float Hz = Keys[I];
                const float Life = Greater ? .39f : .27f;
                Mode(Trace,Frame(At),Hz,Life,.128f);
                Mode(Trace,Frame(At),Hz*2.004f,Life*.68f,.064f);
                Mode(Trace,Frame(At),Hz*3.018f,Life*.42f,.019f);
                if (Greater && (I==0 || I==1))
                    Mode(Trace,Frame(At+.025f),Hz*.5f,.51f,.065f);
            }
            Rush(Trace,Rng,Arc,.49f,440.f,1570.f,1.87f,.037f);
        }
        else if (Element==1)
        {
            // Embers flutter above the slower, descending pressure wave.
            const float Body = Greater ? .57f : .31f;
            Pulse(Trace,Arc,.00106f,.53f);
            Mode(Trace,Frame(Arc),117.f*Pitch,.056f,.221f);
            Rush(Trace,Rng,Arc,Body,512.f*Pitch,108.f*Pitch,.92f,.158f);
            Rush(Trace,Rng,Arc,Body*.83f,1075.f,428.f,.63f,.116f);
            Rush(Trace,Rng,Arc,.14f,2916.f,1521.f,.94f,.083f);
            Glide(Trace,Arc,Body*.67f,207.f*Pitch,71.f,.082f);
            for (int32 I=0; I<(Greater ? 39 : 20); ++I)
            {
                const float At = Arc+Rng.FRandRange(.015f,Body*1.31f);
                Pulse(Trace,At,Rng.FRandRange(.00014f,.00065f),Rng.FRandRange(.034f,.117f));
            }
            if (Greater)
            {
                Pulse(Trace,Arc+.215f,.0025f,.392f);
                Rush(Trace,Rng,Arc+.21f,.37f,343.f,150.f,1.f,.118f);
            }
        }
        else if (Element==2)
        {
            // Each shard has a distinct resonant pair and a much shorter
            // brittle fracture at the front. Keep the top octave restrained.
            Rush(Trace,Rng,Arc,.205f,3790.f,1698.f,.85f,.078f);
            Glide(Trace,Arc,.18f,413.f,1628.f,.074f);
            Mode(Trace,Frame(Arc),636.f*Pitch,.12f,.125f);
            for (int32 I=0; I<(Greater ? 21 : 12); ++I)
            {
                const float At = Arc+Rng.FRandRange(.002f,Greater ? .52f : .26f);
                const float Hz = Rng.FRandRange(985.f,3021.f);
                const float Level = Rng.FRandRange(.024f,.067f);
                Mode(Trace,Frame(At),Hz,.063f,Level);
                Mode(Trace,Frame(At),Hz*1.715f,.025f,.46f*Level);
                Pulse(Trace,At,.00024f,1.93f*Level);
            }
            if (Greater)
            {
                Rush(Trace,Rng,Arc+.16f,.33f,2825.f,396.f,.78f,.114f);
                Mode(Trace,Frame(Arc+.174f),227.f*Pitch,.109f,.112f);
            }
        }
        else if (Element==4)
        {
            // A paired heartbeat travels into the hand, then reopens as a
            // rising, warm interval. The stronger transfer adds a second beat.
            const float Beat = Greater ? .52f : .62f;
            for (int32 N=0; N<(Greater ? 2 : 1); ++N)
            {
                const float At = Arc+N*Beat;
                const float Force = N ? .74f : 1.f;
                Mode(Trace,Frame(At),88.f*Pitch,.044f,.292f*Force);
                Mode(Trace,Frame(At+.148f),119.f*Pitch,.036f,.207f*Force);
                Rush(Trace,Rng,At,.084f,184.f,84.f,1.4f,.139f*Force);
                Rush(Trace,Rng,At+.138f,.074f,263.f,113.f,1.2f,.121f*Force);
                Glide(Trace,At+.059f,.36f,224.f*Pitch,97.f*Pitch,.098f*Force);
                Rush(Trace,Rng,At+.081f,.376f,829.f,244.f,2.1f,.079f*Force);
            }
            const float Bloom = Greater ? .82f : .39f;
            Glide(Trace,Bloom,.44f,143.f,293.665f,.094f);
            Mode(Trace,Frame(Bloom+.18f),293.665f,.221f,.101f);
            Mode(Trace,Frame(Bloom+.24f),440.f,.18f,.063f);
            if (Greater) Mode(Trace,Frame(Bloom+.34f),587.33f,.21f,.045f);
        }
        else
        {
            // One branching discharge, then several darker, later fronts.
            const int32 Count = Greater ? 5 : 3;
            for (int32 I=0; I<Count; ++I)
            {
                const float At = Arc + .044f*I + .013f*I*I;
                const float Gain = 1.f/(1.f+.28f*I);
                Pulse(Trace,At,.00035f,.84f*Gain);
                Pulse(Trace,At+.00063f,.00132f,.58f*Gain);
                Rush(Trace,Rng,At,.024f,3904.f*Pitch,738.f,.84f,.257f*Gain);
                Mode(Trace,Frame(At+.001f),137.f*Pitch,.041f,.197f*Gain);
                for (int32 N=0; N<11; ++N)
                    Pulse(Trace,At+Rng.FRandRange(.001f,.031f),.00014f,.191f*Gain);
            }
            Rush(Trace,Rng,Arc+.05f,Greater ? 1.11f : .48f,189.f,69.f,1.2f,.107f);
            Rush(Trace,Rng,Arc+.11f,.381f,315.f,172.f,.66f,.087f);
        }
        TArray<FStereo> Mix;
        Spread(Trace,Mix,-.056f,Element==2 ? -.89f : .66f);
        Finish(Mix,PCM);
    }

    // Short, dry responses at the struck point, separate from the rite
    // itself. Only a confirmed remote hit may add one of these layers.
    static void Contact(int32 Element,int32 V,TArray<int16>& PCM)
    {
        FRandomStream Rng(7453+Element*571+V*29);
        const float Pitch=Rng.FRandRange(.956f,1.041f);
        TArray<float> Track;
        Track.SetNumZeroed(Frame(.63f));
        if (Element==1)
        {
            Pulse(Track,.001f,.0021f,.52f);
            Mode(Track,Frame(.002f),124.f*Pitch,.031f,.27f);
            Rush(Track,Rng,.001f,.094f,861.f,204.f,.86f,.162f);
            for (int32 I=0; I<6; ++I)
            {
                const float At=.019f+.006f*I*I;
                Rush(Track,Rng,At,.022f,3970.f,1634.f,1.25f,.044f/(1.f+.4f*I));
            }
        }
        else if (Element==2)
        {
            Clack(Track,Rng,.001f,.48f,1350.f*Pitch);
            Mode(Track,Frame(.002f),312.f*Pitch,.039f,.12f);
            Mode(Track,Frame(.006f),2271.f*Pitch,.082f,.084f);
            Mode(Track,Frame(.009f),3610.f*Pitch,.057f,.041f);
            Clack(Track,Rng,.048f,.19f,1684.f*Pitch);
            Rush(Track,Rng,.032f,.122f,5100.f,1642.f,1.2f,.037f);
        }
        else if (Element==3)
        {
            Pulse(Track,.001f,.00071f,.72f);
            Mode(Track,Frame(.003f),102.f*Pitch,.073f,.182f);
            Rush(Track,Rng,.001f,.034f,5113.f,956.f,.77f,.161f);
            Pulse(Track,.021f,.00049f,.31f);
            Rush(Track,Rng,.028f,.235f,370.f,119.f,1.22f,.066f);
        }
        else
        {
            // A dull double pulse and a narrow drawn breath at the victim.
            Mode(Track,Frame(.002f),99.f*Pitch,.051f,.214f);
            Mode(Track,Frame(.112f),142.f*Pitch,.032f,.113f);
            Rush(Track,Rng,.001f,.077f,431.f,154.f,.91f,.138f);
            Rush(Track,Rng,.041f,.221f,629.f,1641.f,1.9f,.051f);
        }
        TArray<FStereo> Mix;
        Spread(Track,Mix,.01f,.13f);
        Finish(Mix,PCM);
    }

    // Cache only the combinations actually heard. Once populated each
    // slot is immutable and can be safely referenced.
    struct FCache
    {
        FCriticalSection Lock;
        TArray<int16> Dry[Watch::Arsenal::Count][2][3][Variations];
        FSource Feeds[Watch::Arsenal::Count][2][3][Variations];
        TArray<int16> Reloads[Watch::Arsenal::Count][2][3][3];
        TArray<int16> Spells[Watch::Resonance::SpellCount][Variations];
        TArray<int16> Contacts[4][Variations];
        TArray<int16> Infusions[3][Variations];
    };

    static FCache& Cache()
    {
        static FCache Instance;
        return Instance;
    }

    static const TArray<int16>& Impact(int32 Element,int32 V)
    {
        auto& Store=Cache();
        FScopeLock Guard(&Store.Lock);
        auto& Clip=Store.Contacts[Element-1][V];
        if (Clip.IsEmpty()) Contact(Element,V,Clip);
        return Clip;
    }

    // Close up, the two ears can be nearly 0.6 ms apart. Narrow the
    // first-person stereo image, roll off the far ear and allow a little
    // original width for diffuse tails. Both paths share one playback voice.
    struct FEarPath
    {
        float Gain=0, Side=0, Cut=0;
        int32 Left=0, Right=0;

        FEarPath(const FVector& Delta,const FVector& Forward,float Level,float Lag)
        {
            const float Cm=float(Delta.Size());
            if (!(Cm<3500.f) || Level<=0) return;
            const float D=Cm*.01f;
            const float Radius=FMath::Max(Cm,63.f);
            Side=FMath::Clamp(float(Forward.X*Delta.Y-Forward.Y*Delta.X)/Radius,-1.f,1.f);
            const float Behind=FMath::Max(0.f,-float(Delta|Forward)/Radius);
            Gain=Level*(1.f-D/35.f)/(1.f+D*.012f);
            Cut=12600.f/(1.f+D*.049f+.69f*Behind);
            const int32 Arrival=Frame(Lag+D/343.f), Delay=FMath::RoundToInt(28.f*Side);
            Left=Arrival+FMath::Max(0,Delay);
            Right=Arrival-FMath::Min(0,Delay);
        }

        void Add(const TArray<int16>& Clip,TArray<int16>& Out) const
        {
            const int32 Samples=Clip.Num()+2*FMath::Max(Left,Right);
            if (Out.Num()<Samples) Out.SetNumZeroed(Samples);
            const float GainL=Gain*FMath::Sqrt(1.f-.77f*Side), GainR=Gain*FMath::Sqrt(1.f+.77f*Side);
            const float LP=Pole(Cut/(1.f+FMath::Max(0.f,Side)));
            const float RP=Pole(Cut/(1.f+FMath::Max(0.f,-Side)));
            float L=0, R=0;
            for (int32 I=0; I<Clip.Num(); I+=2)
            {
                const float Mid=.5f*(Clip[I]+Clip[I+1]);
                L+=LP*(Mid+.23f*(Clip[I]-Mid)-L);
                R+=RP*(Mid+.23f*(Clip[I+1]-Mid)-R);
                int16& A=Out[I+2*Left];
                int16& B=Out[I+2*Right+1];
                A=int16(FMath::Clamp(A+GainL*L,-30000.f,30000.f));
                B=int16(FMath::Clamp(B+GainR*R,-30000.f,30000.f));
            }
        }
    };

    static const TArray<int16>& Physical(int32 Id, int32 Caliber, int32 Barrel, int32 V)
    {
        if (Id==0) return Report(Caliber,Barrel,V);
        const Family Type = Watch::Arsenal::get(Id).family;
        const int32 C = Type==Family::Rifle ? FMath::Clamp(Caliber,0,1) : 0;
        const int32 B = Type==Family::Melee ? 0 : FMath::Clamp(Barrel,0,2);
        auto& Store = Cache();
        FScopeLock Guard(&Store.Lock);
        auto& Clip = Store.Dry[Id][C][B][V];
        if (Clip.IsEmpty())
        {
            if (Type==Family::Melee) Swing(Id,V,Clip);
            else Firearm(Id,C,B,V,Clip,Store.Feeds[Id][C][B][V]);
        }
        return Clip;
    }

    static const TArray<int16>& Infusion(int32 Element, int32 V)
    {
        auto& Store = Cache();
        FScopeLock Guard(&Store.Lock);
        auto& Clip = Store.Infusions[Element-1][V];
        if (Clip.IsEmpty()) Conjure(Element,false,true,V,Clip);
        return Clip;
    }
}

    const TArray<int16>& Reload(int32 Id,int32 Caliber,int32 Barrel,int32 Stage)
    {
        using namespace WatchRifleAudio;
        if (!Watch::Arsenal::valid(Id) || Watch::Arsenal::melee(Id) || Stage<0 || Stage>2)
        {
            static const TArray<int16> Silent;
            return Silent;
        }
        const auto& Gun=Watch::Arsenal::get(Id);
        const int32 C=Gun.family==Watch::Arsenal::Family::Rifle ? FMath::Clamp(Caliber,0,1) : 0;
        const int32 B=FMath::Clamp(Barrel,0,2);
        if (Id==0 && B==0) return Mechanism(C,Stage);
        auto& Store=WatchWeaponAudio::Detail::Cache();
        FScopeLock Guard(&Store.Lock);
        auto& Clip=Store.Reloads[Id][C][B][Stage];
        if (Clip.IsEmpty())
        {
            TArray<WatchRifleAudio::Detail::FStereo> Mix;
            Mix.SetNumZeroed(WatchRifleAudio::Detail::Frame(Stage==1 ? .18f : .261f));
            FRandomStream Rng(8763+147*C+47*Stage+577*Id+1013*B);
            WatchRifleAudio::Detail::AddMechanism(Mix,C,Stage,Rng,Id,B);
            WatchRifleAudio::Detail::Finish(Mix,Clip);
        }
        return Clip;
    }

    void Motion(int32 Id,int32 Caliber,int32 Barrel,int32 Stage,float Duration,
                bool bEmpty,uint32 Variation,float Current,TArray<int16>& Output)
    {
        using namespace WatchRifleAudio;
        namespace R=WatchRifleAudio::Detail;
        Output.Reset();
        if (!Watch::Arsenal::valid(Id) || Watch::Arsenal::melee(Id) || Stage<0 || Stage>2 ||
            !(Duration>=.5f && Duration<=Watch::Arsenal::MaxReload) ||
            !(Current>=ReloadTimes[Stage] && Current<=1.f)) return;

        // Work on the game thread only when crossing a gesture. Trim the
        // travel already visible on screen, including network catch-up.
        constexpr float Length[]={.436f,.226f,.216f};
        const int32 Frames=R::Frame(Duration*Length[Stage]);
        const int32 Skip=R::Frame(Duration*(Current-ReloadTimes[Stage]));
        if (Skip>=Frames) return;
        const int32 C=Watch::Arsenal::get(Id).family==Watch::Arsenal::Family::Rifle ? FMath::Clamp(Caliber,0,1) : 0;
        const int32 B=FMath::Clamp(Barrel,0,2);
        FRandomStream Rng(8763+147*C+47*Stage+577*Id+1013*B+271*int32(Variation%11));
        TArray<R::FStereo> Mix;
        Mix.SetNumZeroed(Frames);
        R::AddMechanism(Mix,C,Stage,Rng,Id,B,Duration,bEmpty);
        R::Finish(Mix,Output);
        if (Skip>0)
        {
            Output.RemoveAt(0,Channels*Skip,EAllowShrinking::No);
            const int32 Fade=FMath::Min(Frames-Skip,24);
            for(int32 I=0;I<Fade;++I)
                for(int32 J=0;J<Channels;++J)
                    Output[Channels*I+J]=int16(int32(Output[Channels*I+J])*I/Fade);
        }
    }

    static void Project(const TArray<int16>& Input,int32 Id,int32 Caliber,int32 Barrel,
                        float DistanceMeters,float Pan,TArray<int16>& Output,int32 Lead)
    {
        const auto& Gun=Watch::Arsenal::get(Id);
        const bool bMelee=Gun.family==Watch::Arsenal::Family::Melee;
        const bool bRifle=Gun.family==Watch::Arsenal::Family::Rifle;
        const float Reach=bMelee ? .26f : FMath::Sqrt(Gun.noise/37.f);
        const float Tube=bMelee ? 1.f : Barrel==1 ? .83f : Barrel==2 ? 1.14f : 1.f;
        const float Air=10400.f*Tube*(bRifle && Caliber==1 ? 1.08f : 1.f);
        WatchRifleAudio::Propagate(Input,DistanceMeters,Pan,Reach,Air,Output,Lead);
    }

    void Remote(const TArray<int16>& Input,int32 Id,int32 Caliber,int32 Barrel,
                float DistanceMeters,float Pan,TArray<int16>& Output)
    {
        Project(Input,Id,Caliber,Barrel,DistanceMeters,Pan,Output,INDEX_NONE);
    }

    const TArray<int16>& Spell(int32 Id, int32 Variation)
    {
        auto& Store = Detail::Cache();
        FScopeLock Guard(&Store.Lock);
        const int32 Kind = Watch::Resonance::validSpell(Id) ? Id : 0;
        auto& Clip = Store.Spells[Kind][FMath::Clamp(Variation,0,WatchRifleAudio::Variations-1)];
        if (Clip.IsEmpty())
            Detail::Conjure(Watch::Resonance::spell(Kind).element,Kind>=4 && Kind!=8,false,
                            FMath::Clamp(Variation,0,WatchRifleAudio::Variations-1),Clip);
        return Clip;
    }

    void SpatialCast(int32 Id,int32 Variation,const FVector& Origin,const FVector& Target,bool bHit,
                     const FVector& Listener,float ViewYaw,float CastAge,TArray<int16>& Output)
    {
        Output.Reset();
        if (!Watch::Resonance::validSpell(Id) || !FMath::IsFinite(ViewYaw) || !FMath::IsFinite(CastAge)) return;
        const int32 V=FMath::Clamp(Variation,0,WatchRifleAudio::Variations-1);
        const int32 Element=Watch::Resonance::spell(Id).element;
        const FVector Forward=FRotator(0,ViewYaw,0).Vector();
        constexpr float Levels[]={.39f,.37f,.40f,.33f,.365f};
        if (Element<0 || Element>=int32(UE_ARRAY_COUNT(Levels))) return;
        const float Accent=V==1 ? .96f : V==2 ? 1.025f : 1.f;
        const Detail::FEarPath Hand(Origin-Listener,Forward,Levels[Element]*Accent,0);
        if (Hand.Gain>0.f) Hand.Add(Spell(Id,V),Output);
        if (bHit && Element!=0)
        {
            // The visible burst occurs at 126 ms for a bolt, 186 ms for
            // thrown spells. Correct for the age of the received snapshot.
            const float Delay=FMath::Max(0.f,(Element==3 ? .126f : .186f)-FMath::Max(0.f,CastAge));
            const float Level=Watch::Resonance::spell(Id).rank>1 ? .33f : .284f;
            const Detail::FEarPath Hit(Target-Listener,Forward,Level*Accent,Delay);
            if (Hit.Gain>0.f) Hit.Add(Detail::Impact(Element,V),Output);
        }
    }

    const TArray<int16>& Take(int32 Id, int32 Caliber, int32 Barrel, int32 Element, int32 Variation,
                              TArray<int16>& Scratch)
    {
        const int32 V = FMath::Clamp(Variation,0,WatchRifleAudio::Variations-1);
        const int32 Kind = Watch::Arsenal::valid(Id) ? Id : 0;
        const auto& Dry = Detail::Physical(Kind,Caliber,Barrel,V);
        if (Element<=0 || Element>3) return Dry;

        const auto& Magic = Detail::Infusion(Element,V);
        const auto Type = Watch::Arsenal::get(Kind).family;
        const bool Melee = Type==Watch::Arsenal::Family::Melee;
        const bool Rapid = Type==Watch::Arsenal::Family::SMG;
        const float Send = Rapid ? .196f : Melee ? .49f : .371f;
        const int32 Offset = WatchRifleAudio::Detail::Frame(Melee ? .087f : Rapid ? .006f : .015f)*2;
        Scratch = Dry;
        const int32 Count = FMath::Min(Magic.Num(),Scratch.Num()-Offset);
        for (int32 I=0; I<Count; ++I)
        {
            const float Mixed = Dry[Offset+I] + Send*Magic[I];
            if (FMath::Abs(Mixed)>26100.f)
                Scratch[Offset+I] = WatchRifleAudio::Detail::Quantize(Mixed/30000.f);
            else Scratch[Offset+I] = int16(Mixed);
        }
        return Scratch;
    }
}
