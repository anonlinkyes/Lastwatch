// Included inside WatchRifleAudio::Detail. Tools/CutFoley.py lays the
// contacts out in one small, canonical 48 kHz mono WAV. Preload on the
// same path as the rifle bank, never on a trigger or audio render thread.
struct FFieldTakes
{
    enum { Reports=13, Frames=21600, Actions=6, Contact=9600, ReturnFrames=36000 };
    TArray<int16> Samples;
    FFieldTakes()
    {
        TArray<uint8> Data;
        constexpr int32 Size=Reports*Frames+Actions*Contact+4*ReturnFrames;
        const FString Asset=FPaths::ProjectContentDir()/TEXT("Sounds/MercyField.wav");
        if(FFileHelper::LoadFileToArray(Data,*Asset) && Data.Num()==44+2*Size &&
           !FMemory::Memcmp(Data.GetData(),"RIFF",4) && !FMemory::Memcmp(Data.GetData()+8,"WAVEfmt ",8) &&
           Data[20]==1 && Data[22]==1 && Data[24]==0x80 && Data[25]==0xbb && Data[34]==16 &&
           !FMemory::Memcmp(Data.GetData()+36,"data",4))
        {
            Samples.SetNumUninitialized(Size);
            FMemory::Memcpy(Samples.GetData(),Data.GetData()+44,Size*sizeof(int16));
            UE_LOG(LogTemp,Display,TEXT("LASTWATCH FIELD AUDIO loaded reports=%d actions=%d returns=4"),int(Reports),int(Actions));
        }
        else UE_LOG(LogTemp,Warning,TEXT("LASTWATCH FIELD AUDIO missing bank, using synthesized receivers"));
    }

    static const FFieldTakes& Get()
    {
        static const FFieldTakes Takes;
        return Takes;
    }

    // Near microphone detail feeds the same shoulder, muffling, distant
    // filters and town reflections as the modeled muzzle. Shorten the tail
    // before those paths so the original recording space doesn't echo twice.
    void Report(TArray<float>& Wave,int32 Id,int32 Caliber,int32 Barrel,int32 Take) const
    {
        if(Samples.IsEmpty()) return;
        using Family=Watch::Arsenal::Family;
        const Family Kind=Watch::Arsenal::get(Id).family;
        const bool Rifle=Kind==Family::Rifle;
        const int32 Base=Rifle ? (Caliber?2:0) : Kind==Family::Pistol ? 5:Kind==Family::SMG ? 8:11;
        const int32 Index=Base+Take%((Base==0 || Base==11)?2:3);
        const int16* Near=Samples.GetData()+Frames*Index;
        const float Cut=Barrel==1 ? -1.f : Barrel==2 ? 1.f:0.f;
        const float Speed=(Rifle && !Caliber ? .918f : 1.f)+Cut*.039f+
            (Take-1)*.021f+.028f*((Id+1)%3-1);
        const float Low=Pole(5200.f);
        float Smooth=0.f,Receiver=0.f;
        const float Amount=Kind==Family::SMG?.97f:Kind==Family::Pistol?1.09f:1.33f;
        const float Mass=Pole((Rifle || Kind==Family::Shotgun)?384.f:612.f);
        const float Body=Rifle && !Caliber?.81f:.54f;
        const float Bloom=Decay(Kind==Family::SMG?.028f:.053f);
        float Recovery=1.f;
        for(int32 I=0;I<Wave.Num();++I)
        {
            const float T=Speed*I;
            const int32 J=int32(T);
            if(J>=Frames-1) break;
            const float Peak=FMath::Lerp(float(Near[J]),float(Near[J+1]),T-J)/32768.f;
            Smooth+=Low*(Peak-Smooth);
            const float Edge=Peak+(.44f*Cut-.09f)*(Peak-Smooth);
            const float End=FMath::Min(1.f,float(Wave.Num()-1-I)/3100.f);
            // Preserve the unvoiced crack at the front, then let the
            // stock and the recorded scatter sustain the body separately.
            Receiver+=Mass*(Wave[I]-Receiver);
            Wave[I]=.73f*Wave[I]+Receiver*Body+End*Amount*Edge*(1.f+4.f*(1.f-Recovery));
            Recovery*=Bloom;
        }
    }

    // Keep the two distance mics out of the direct stem. The scene's
    // occlusion and reflection mix controls how much exterior is audible.
    void Returns(TArray<FStereo>& Mix,int32 Id,int32 Barrel,int32 V) const
    {
        if(Samples.IsEmpty()) return;
        const auto* Capture=Samples.GetData()+Reports*Frames+Actions*Contact;
        const float RateScale=.93f+.035f*V+.018f*(Id%3)+(Barrel==1?-.036f:Barrel==2?.062f:0.f);
        const float Weight=(Id>=9?.099f:Id>=6?.306f:Id>=3?.187f:.286f)/32768.f;
        for(int32 I=0;I<Mix.Num();++I)
        {
            const float Pos=RateScale*I;
            const int32 J=int32(Pos);
            if(J>=ReturnFrames-1) break;
            const float K=Weight*FMath::Min(1.f,(Mix.Num()-I-1)/4200.f);
            const auto Take=[&](int32 Channel)
            {
                const auto* P=Capture+Channel*ReturnFrames+J;
                return K*FMath::Lerp(float(P[0]),float(P[1]),Pos-J);
            };
            Mix[I].L+=Take(0)+.63f*Take(3);
            Mix[I].R+=Take(1)+.68f*Take(2);
        }
    }

    void Fit(TArray<float>& Track,int32 Id,int32 Stage,float Time,float Pitch,bool Empty,FRandomStream& Rng) const
    {
        if(Samples.IsEmpty() || Stage>2) return;
        const bool Hinge=Watch::GunCycle::retained(Id);
        const float ContactAt=Stage==0 ? (Hinge?.072f:Id==0?.195f:Id==1?.189f:.172f):
            Stage==1 ? (Id==0?.080f:.050f) : Hinge?.088f:Id==0?.034f:.067f;
        const float At=Time>0 ? Time*ContactAt:Stage==0 ? .005f:.061f;
        const auto Layer=[&](int32 Clip,float Start,float Gain,float RateScale)
        {
            const int16* Raw=Samples.GetData()+Reports*Frames+Clip*Contact;
            const float Speed=RateScale*FMath::Clamp(Pitch,.84f,1.14f)*Rng.FRandRange(.983f,1.019f);
            const int32 Offset=Frame(Start);
            for(int32 I=FMath::Max(0,-Offset);I+Offset<Track.Num();++I)
            {
                const float P=I*Speed;
                const int32 J=int32(P);
                if(J>=Contact-1) break;
                const float Weight=FMath::Min(1.f,float(Track.Num()-Offset-1-I)/210.f);
                Track[Offset+I]+=Weight*Gain*FMath::Lerp(float(Raw[J]),float(Raw[J+1]),P-J)/32768.f;
            }
        };
        // The cloth and timed catches still follow the animation. Lower
        // the synthetic ring under the more irregular recorded contacts.
        for(float& V:Track) V*=.69f;
        if(Stage==0)
        {
            Layer(Hinge ? 3:0,At,.83f,.96f);
            if(Time>0 && !Hinge) Layer(3,At-.093f,.33f,1.13f);
        }
        else if(Stage==1)
            Layer(1+Rng.RandRange(0,1),At,.96f,Hinge?.81f:1.f);
        else
        {
            Layer((Empty && (Id==1 || Id==3 || Id==4)) || Id>=9 ? 5:4,At,.87f,1.f);
            if(Id==0 || Hinge) Layer(5,At+.009f,.28f,.73f);
        }
    }
};
