// Included once, alongside the original cold-cache pressure synthesis.
// All scene preparation and waveform construction run on the game thread.
namespace Watch::Reports
{
namespace Space
{
    using WatchRifleAudio::Rate;
    using WatchRifleAudio::Detail::Frame;

    static float Range(float x,float y)
    {
        return FMath::Sqrt(x*x+y*y);
    }

    static int16 Limit(float v)
    {
        const float excess=FMath::Abs(v)-25400.f;
        if(excess<=0.f) return int16(v);
        const float q=25400.f+excess/(1.f+excess/5800.f);
        return int16(v<0.f ? -q : q);
    }

    static void Locate(Plan& p,const Match& world,const Player& a,const Player& b,float yaw)
    {
        const float s=FMath::Sin(FMath::DegreesToRadians(yaw));
        const float c=FMath::Cos(FMath::DegreesToRadians(yaw));
        const float dx=a.x-b.x,dy=a.y-b.y;
        const float horizontal=Range(dx,dy);
        p.meters=Range(horizontal,a.eyeZ()-b.eyeZ());
        p.pan=(c*dy-s*dx)/FMath::Max(.01f,p.meters);

        // Each path is measured relative to direct arrival. Pan from
        // the reflecting surface, independent of which way the gun faces.
        const auto Path=[&](float extra,float side,float amount,Colour colour)
        {
            if(p.returns>=Plan::MaxTaps || FMath::Abs(amount)<.002f || !(extra>=0 && extra<175.f)) return;
            const int32 delay=Frame(FMath::Max(.24f,extra)/343.f);
            side=FMath::Clamp(side,-1.f,1.f);
            const int32 lag=FMath::RoundToInt(27.f*side);
            auto& tap=p.taps[p.returns++];
            tap={colour,delay+FMath::Max(0,lag),delay-FMath::Min(0,lag),
                (1.f-.59f*side)*amount,(1.f+.59f*side)*amount};
        };
        const auto Bounce=[&](float x,float y,float level,Colour colour)
        {
            const float in=Range(x-a.x,y-a.y),out=Range(x-b.x,y-b.y);
            const float extra=FMath::Max(.35f,in+out-horizontal);
            const float pan=(c*(y-b.y)-s*(x-b.x))/FMath::Max(.35f,out);
            Path(extra,pan,level/(1.f+.029f*extra),colour);
        };
        const auto region=Regions::biome(world.seed);
        const float town=1.f-Road::ramp(a.x,9.f,24.f);
        const float cut=Road::ramp(a.x,39.f,56.f);
        const float trace=Road::center(a.x);
        const float opening=22.3f-5.9f*Road::ramp(a.x,24.f,36.f);
        const float bank=opening+(Road::width(a.x)-opening)*Road::ramp(a.x,46.f,55.f);
        const bool beach=region==Regions::Island;
        const bool snow=region==Regions::Boreal;
        const bool sand=region==Regions::Desert;
        const float hard=1.f-Road::ramp(Range(a.x,a.y),2.45f,4.2f);
        const float wild=1.f-town;
        const float ridges=beach ? 0.f : cut;
        p.country=town>.5f ? Country::Town : beach ? Country::Shore :
            ridges>.5f ? Country::Gorge : sand ? Country::Sand : snow ? Country::Snow : Country::Trees;
        // The existing diffuse pressure recording stays underneath these
        // geometry-timed returns. An open dune gives little energy back.
        const float open=beach ? .29f : sand ? .10f : snow ? .25f : .65f;
        p.bed=.54f*town+wild*(open+(snow ? .61f-open : .88f-open)*ridges);
        const float low=sand || snow ? .044f : beach ? .112f : .083f;
        const float ground=Range(horizontal,a.eyeZ()+b.eyeZ())-p.meters;
        Path(ground,p.pan*.45f,low+.128f*hard,hard>.5f ? Colour::Hard : Colour::Dull);

        if(town>0.f)
        {
            // Two rows of timber facades, the rear cottages and the
            // current barricade. A dismantled gate makes no reflection.
            const float x=a.x<7.f ? 2.f : a.x<17.f ? 12.f : 22.5f;
            Bounce(x,13.2f,.22f*town,Colour::Wood);
            Bounce(x,-13.6f,-.19f*town,Colour::Wood);
            Bounce(-7.65f,a.y<0.f ? -4.8f:4.8f,.169f*town,Colour::Wood);
            const int32 lane=a.y< -3.f ? 0 : a.y>3.f ? 2:1;
            if(world.gates[lane]>0)
                Bounce(10.f,6.f*(lane-1),.138f*town,world.gates[lane]>60 ? Colour::Hard:Colour::Wood);
            if(town>.55f) Bounce(19.25f,-21.18f,.128f*town,Colour::Hard);
        }
        if(wild>0.f)
        {
            // Weathered trees break up a dull return. A water edge has
            // fewer obstructions; use two bright, unequal reflected paths.
            if(beach)
            {
                Bounce(a.x+1.14f,trace+bank+3.8f,.203f*wild,Colour::Hard);
                Bounce(a.x-4.3f,trace-bank-4.1f,.16f*wild,Colour::Hard);
                Bounce(a.x+17.f,trace+bank+4.9f,-.087f*wild,Colour::Wood);
            }
            else
            {
                const float fringe=wild*(1.f-cut);
                Bounce(a.x-6.f,trace+bank+1.3f,(sand?.043f:snow?.105f:.176f)*fringe,Colour::Dull);
                Bounce(a.x+8.f,trace-bank-5.6f,(sand?.036f:snow?.074f:.132f)*fringe,Colour::Wood);
                if(cut>0.f)
                {
                    // Beyond the toll ruins the stone faces track the
                    // actual bend and half-width of the traversable road.
                    const float shelf=Road::width(a.x)+3.88f;
                    const float hardRock=cut*(snow?.66f:1.f);
                    Bounce(a.x+.9f,trace+shelf,.262f*hardRock,Colour::Hard);
                    Bounce(a.x-1.4f,trace-shelf-.93f,-.238f*hardRock,Colour::Hard);
                    Bounce(a.x+9.7f,trace+shelf+2.5f,.179f*hardRock,Colour::Wood);
                    Bounce(a.x-18.3f,trace-shelf-5.5f,.226f*hardRock,Colour::Wood);
                    Bounce(a.x+36.4f,trace+shelf+12.f,.205f*hardRock,Colour::Dull);
                    Bounce(a.x-51.4f,trace-shelf-24.f,-.195f*hardRock,Colour::Dull);
                }
            }
        }
    }

    static const WatchRifleAudio::Detail::FSource& Source(int32 id,int32 caliber,int32 barrel,int32 variation)
    {
        // Physical() has already initialized the corresponding immutable
        // pair behind the cache lock; never synthesize a second dry gun.
        if(!id) return WatchRifleAudio::Detail::Bank().Feeds[caliber][barrel][variation];
        return WatchWeaponAudio::Detail::Cache().Feeds[id][caliber][barrel][variation];
    }

    static void AddTake(const Plan& p,const Player& actor,int32 index,int32 variation,
                        TArray<int16>& layered,TArray<int16>& target)
    {
        const int32 id=actor.weapon;
        const int32 cal=Arsenal::get(id).family==Arsenal::Family::Rifle && actor.caliber==1 ? 1:0;
        const int32 tube=FMath::Clamp(actor.barrel,0,2);
        // Only the latest trigger's element is actually in the packet.
        const int32 element=index==p.rounds-1 ? actor.lastRound : 0;
        const auto& wet=WatchWeaponAudio::Detail::Physical(id,cal,tube,variation);
        const auto& shot=element ? WatchWeaponAudio::Take(id,cal,tube,element,variation,layered) : wet;
        if(Arsenal::melee(id)) { target=shot; return; }
        const auto& stem=Source(id,cal,tube,variation);
        if(!index)
        {
            target.Reset();
            target.SetNumZeroed(wet.Num()+2*(p.rounds-1)*p.spacing);
        }
        int16* dest=target.GetData()+2*index*p.spacing;
        const int32 direct=FMath::Min(wet.Num(),stem.Direct.Num());
        for(int32 i=0;i<direct;++i)
            dest[i]=Limit(dest[i]+shot[i]+(1.f-p.bed)*(stem.Direct[i]-wet[i]));
        for(int32 i=direct;i<wet.Num();++i)
            dest[i]=Limit(dest[i]+shot[i]-(1.f-p.bed)*wet[i]);

        // A delayed burst can contain more than one shot. Only the newest
        // one can be responsible for the slide held back in this snapshot.
        if(actor.ammo==0 && index==p.rounds-1)
            for(int32 i=0;i<stem.OpenDelta.Num();++i)
                dest[stem.OpenOffset+i]=Limit(dest[stem.OpenOffset+i]+stem.OpenDelta[i]);

        for(int32 j=0;j<p.returns;++j)
        {
            const auto& tap=p.taps[j];
            const auto& pulse=stem.Pressure[int32(tap.tone)];
            const int32 n=FMath::Min(pulse.Num(),wet.Num()/2-FMath::Max(tap.left,tap.right));
            for(int32 i=0;i<n;++i)
            {
                const int32 l=2*(i+tap.left),r=2*(i+tap.right)+1;
                dest[l]=Limit(dest[l]+pulse[i]*tap.gainL);
                dest[r]=Limit(dest[r]+pulse[i]*tap.gainR);
            }
        }
    }
}

void Mixer::reset()
{
    for(auto& heard:last) heard={};
}

Plan Mixer::render(const Match& world,int32 source,int32 listener,float yaw,int32 recent,uint32 take,TArray<int16>& out)
{
    using namespace Space;
    Plan p;
    out.Reset();
    if(source<0 || source>=PlayerCount || listener<0 || listener>=PlayerCount ||
       recent<=0 || !FMath::IsFinite(yaw) || !FMath::IsFinite(world.clock)) return p;
    const auto& a=world.players[source];
    const auto& b=world.players[listener];
    if(!a.active || !b.active || !Arsenal::valid(a.weapon) || a.shots<=0 ||
       !FMath::IsFinite(a.x) || !FMath::IsFinite(a.y) || !FMath::IsFinite(b.x) || !FMath::IsFinite(b.y) ||
       !FMath::IsFinite(a.eyeZ()) || !FMath::IsFinite(b.eyeZ())) return p;
    Locate(p,world,a,b,yaw);
    if(!(p.meters>=0.f && p.meters<=343.f)) return {};
    const bool remote=source!=listener;
    auto& heard=last[source];
    const float dt=world.clock-heard.at;
    const bool same=heard.id==a.weapon && world.seed==heard.seed && dt>=0.f && dt<.5f;
    if(same && a.shots==heard.serial) return {};
    p.spacing=Frame(a.shotDelay());
    const int32 natural=Frame(p.meters/343.f);
    p.first=natural;
    p.rounds=1;
    if(remote && !a.melee())
    {
        // Use propagation time to fit preceding rounds at their real
        // spacing. At arm's length there is no audio in the past to edit.
        // Carry a small phase debt forward, then catch up over the next
        // few shots without colliding with the previous recovered burst.
        constexpr int32 Budget=int32(Rate*.22f);
        const bool fresh=heard.id<0;
        const int32 available=same ? a.shots-heard.serial : fresh ? a.shots : 1;
        const int32 count=FMath::Min(recent,FMath::Max(1,available));
        const int32 maximum=FMath::Min(4,1+Budget/p.spacing);
        p.rounds=FMath::Min(count,maximum);
        const int32 next=same && available>0 ? FMath::Clamp(Frame(heard.lead-dt)+
            FMath::RoundToInt(.87f*p.spacing),0,natural+Budget) : 0;
        while(p.rounds>1 && next+(p.rounds-1)*p.spacing>natural+Budget) --p.rounds;
        p.first=FMath::Max(next,natural-(p.rounds-1)*p.spacing);
    }
    heard={world.seed,world.clock,float(p.first+(p.rounds-1)*p.spacing)/Rate,a.weapon,a.shots};
    auto& clip=remote ? local:out;
    for(int32 i=0;i<p.rounds;++i)
        AddTake(p,a,i,WatchRifleAudio::TakeIndex(take+uint32(i)),layered,clip);
    if(remote) WatchWeaponAudio::Project(clip,a.weapon,a.caliber,a.barrel,p.meters,p.pan,out,p.first);
    return p;
}

Bus::Bus()
{
    // Preallocate on the game thread. Three seconds covers the longest
    // take, a second of flight, recovered rounds and inter-message spacing.
    future.SetNumZeroed(2*WatchRifleAudio::Rate*3);
}

bool Bus::send(TArray<int16>& data,double when)
{
    if(data.IsEmpty() || (data.Num()&1) || data.Num()>future.Num() || !FMath::IsFinite(when)) return false;
    const uint32 at=head.load(std::memory_order_relaxed);
    const uint32 next=(at+1u)%Slots;
    if(next==tail.load(std::memory_order_acquire)) return false;
    auto& m=messages[at];
    Swap(m.pcm,data); // recycle render buffers on the producer only
    m.stamp=when;
    m.generation=generation.load(std::memory_order_relaxed);
    head.store(next,std::memory_order_release);
    return true;
}

void Bus::travel()
{
    generation.fetch_add(1,std::memory_order_release);
}

void Bus::receive(double now)
{
    // No allocation, synthesis or component calls on this thread. Combine
    // overlapping arrivals here, never by stopping a still-travelling cue.
    uint32 at=tail.load(std::memory_order_relaxed);
    const uint32 end=head.load(std::memory_order_acquire);
    const uint32 current=generation.load(std::memory_order_acquire);
    const int32 size=future.Num();
    if(playing!=current)
    {
        FMemory::Memzero(future.GetData(),size*sizeof(int32));
        playing=current;
        remaining=0;
    }
    double first=0;
    bool got=false;
    for(;at!=end;at=(at+1u)%Slots)
    {
        const auto& m=messages[at];
        if(m.stamp<now-.25 || m.generation!=current) continue;
        if(!got) { first=m.stamp; got=true; }
        const int32 gap=2*Space::Frame(float(FMath::Clamp(m.stamp-first,0.,.046)));
        const int32 n=FMath::Min(m.pcm.Num(),size-gap);
        remaining=FMath::Max(remaining,n+gap);
        const int32 index=(cursor+gap)%size;
        const int32 part=FMath::Min(n,size-index);
        for(int32 i=0;i<part;++i) future[index+i]+=m.pcm[i];
        for(int32 i=part;i<n;++i) future[i-part]+=m.pcm[i];
    }
    tail.store(at,std::memory_order_release);
}

void Bus::mix(int16* field,int32 frames)
{
    if(!field || frames<=0 || remaining<=0) return;
    const int32 n=2*FMath::Min(frames,remaining/2);
    for(int32 i=0;i<n;++i)
    {
        int32& sample=future[cursor];
        if(sample)
        {
            // Rounding is deferred until all shooters and ambient sound
            // are present, so opposing pressures may actually cancel.
            const float v=field[i]+WatchRifleAudio::ShotLevel*sample;
            const float excess=FMath::Abs(v)-19400.f;
            if(excess>0.f)
            {
                const float k=19400.f+excess/(1.f+excess/9600.f);
                field[i]=int16(v<0.f ? -k:k);
            }
            else field[i]=int16(v);
            sample=0;
        }
        if(++cursor==future.Num()) cursor=0;
    }
    remaining-=n;
}
} // namespace Watch::Reports
