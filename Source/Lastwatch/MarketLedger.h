#pragma once
#include "WatchGame.h"
#include "JoSong.h"
#include <string>

// Mercy's counters share one book. A second keeper can read the receipt but
// cannot collect the same ration, even by reconnecting. Clear it at dawn.
namespace Watch::Market
{
    enum class Job { Read, Timber, Iron, Light, Meal, Spark, Charge, ForgePlate, BankTrade,
                     Primer, Braces, Refill, Patch, Route, GuardDuty, Bait, Relay, RollCall };
    struct Order
    {
        Job job;
        int units;
        const char* ask;
        const char* slip;
    };
    inline constexpr Order Board[]={
        {Job::Bait,0,"Pick grubs from the seed bin","Grubs for the backwater. A bite holds longer on your line."},
        {Job::Read,0,"Open a waterlogged letter","To Els at the inn. If the water climbs the stairs, tie the red sheets together. Love, Len."},
        {Job::Light,12,"Pour oil into the beacon  /  1 timber","The lantern breathes again. Up to 12 beacon health restored."},
        {Job::Relay,0,"Listen on the flood band","A woman taps the telegraph before she speaks. Three knocks, then two. Ask Hal about the little chair."},
        {Job::Read,0,"Inspect the torn hem","Els, six sheets. Someone has cut them on the bias to make a rope. The last hem still has a small handprint."},
        {Job::Meal,12,"Eat a smoked fillet","A pinch of salt and a strip of perch. Up to 12 health restored."},
        {Job::ForgePlate,1,"Forge 1 iron  /  2 timber","Bram draws a hinge out of the fire. One iron for the village."},
        {Job::Meal,40,"Change your bandages","Boiled linen and a clean knot. Up to 40 health restored."},
        {Job::GuardDuty,0,"Read the gate watch","The chalk is still warm."},
        {Job::Refill,0,"Refill both weapons","Both weapons topped up. Keep the dry cartridges close to your coat."},
        {Job::BankTrade,3,"Split 1 iron into 3 charges","Three charge cores, stamped out of a single iron plate."},
        {Job::Spark,50,"Steep a cup of starwort","The tea throws a blue reflection. Up to 50 spell energy restored."},
        {Job::Meal,18,"Break a warm loaf","They still bake one loaf for every missing house. Up to 18 health restored."},
        {Job::Charge,2,"Crack open a fired cell","Two charges. The clay keeps the rain from finding the spark."},
        {Job::Timber,1,"Take a spare barrel stave","One timber from the cooper. It smells of pears."},
        {Job::Primer,4,"Fill 4 charges  /  1 timber","Four dry charges. The empty box goes to the watch."},
        {Job::Read,0,"Turn the page of the flood register","Eight children struck from the list of the drowned. In the margin, a length of red thread."},
        {Job::Read,0,"Unfold the children's drawing","Eight wet children on an inn roof. A man in a ferryman's cap hangs from a long red line."},
        {Job::Iron,1,"Collect the watch allotment","One iron. A bent nail counts for as much as a coin here."},
        {Job::Route,0,"Check the surveyor's notes","The map only shows the places your Slate has seen."},
        {Job::Read,0,"Lift the loose floorboard","Els kept a cap and the end of a twisted red sheet. The knot is cut clean through. Why cut it?"},
        {Job::Read,0,"Wind the flood clock","At four past six the river ran up the hill. The clock ran backwards for nine minutes."},
        {Job::RollCall,0,"Read the ferryman's testimony","Find the letter, torn hem and inn floorboard. Then check the school drawing and the chapel register."},
        {Job::Patch,20,"Patch the weakest gate  /  1 timber","Rawhide stretches between the rails. Up to 20 gate health restored."},
        {Job::Spark,100,"Wash off the ash","A hot mineral bath replenished your spell energy."},
        {Job::Braces,30,"Brace the beacon  /  1 iron","A curved plate fits the beacon cage. Up to 30 beacon health restored."},
        {Job::Meal,15,"Eat a bowl of broth","Onion broth with a heel of bread. Up to 15 health restored."},
        {Job::Timber,2,"Pick up the cut planks","Two timber for the village. Sawdust sticks to the wet ends."},
        {Job::Iron,1,"Recover a wheel rim","The axle was rotten. One iron salvaged from the rim."},
        {Job::Spark,35,"Drink the watch tea","Bitter enough to wake the dead. Up to 35 spell energy restored."},
        {Job::Charge,2,"Pick up two sealed cells","Two charges from a box of blackened pipe fittings."}
    };
    static_assert(sizeof(Board)/sizeof(*Board)==Places);
    enum Slip : int { First=JoSong::ReceiveCoil+1, NeedBoard=First+Places, NeedMetal,
                      Whole, Full, RackBusy, Solid, Out, NoGate, Finished };
    static_assert(Finished<=255);
    inline constexpr unsigned Mark(int i) { return 1u<<i; }
    inline constexpr unsigned Threads=Mark(Mail)|Mark(Tailor)|Mark(Chapel)|Mark(School)|Mark(Inn);
    inline constexpr bool receipt(int n) { return n>=First && n<=Finished; }
    inline int stall(const Match& m,const Player& p)
    {
        if(!m.map.market() || !p.active || !p.armed() || p.hp<=0 || p.creel.active() ||
           p.onRoad() || p.outside() || p.z>.25f) return -1;
        const int id=counter(p.x,p.y);
        if(id==index(Kitchen) && p.y>-11.42f && JoSong::hatch(m,p)) return -1;
        return id;
    }
    inline std::string label(const Match& m,int id)
    {
        if(id<0 || id>=Places) return {};
        const auto& order=Board[id];
        const bool taken=(m.marketBook&Mark(id)) && order.job!=Job::Read &&
            order.job!=Job::GuardDuty && order.job!=Job::RollCall && order.job!=Job::Relay && order.job!=Job::Route;
        return std::string("E   ")+place(id).Name+"   /   "+(taken?"Read today's receipt":order.ask);
    }
    inline int weakest(const Match& m)
    {
        int best=-1;
        for(int i=0;i<3;++i)
            if(m.gates[i]>0 && (best<0 || m.gates[best]>m.gates[i])) best=i;
        return best;
    }
    inline int use(Match& m,Player& p,int id)
    {
        if(id<0 || id>=Places) return 0;
        const auto& job=Board[id];
        // Supplies belong to the town. Every visitor with a fitted log
        // can record the broadcast, including someone who fitted it later.
        if(job.job==Job::Relay) p.slate.hear(FieldSlate::CampStory);
        if(job.job==Job::RollCall && (m.marketBook&Threads)==Threads)
        {
            m.marketBook|=Mark(id);
            return Finished;
        }
        if(m.marketBook&Mark(id))
        {
            if(job.job==Job::Read || job.job==Job::GuardDuty || job.job==Job::Route ||
               job.job==Job::RollCall || job.job==Job::Relay) return First+id;
            return Out;
        }
        switch(job.job)
        {
        case Job::Read: case Job::Route: case Job::GuardDuty: case Job::RollCall: case Job::Relay: break;
        case Job::Timber:
            m.wood=std::min(65535,m.wood+job.units); break;
        case Job::ForgePlate: case Job::Iron:
            if(m.stores.iron>=63) return Full;
            if(job.job==Job::ForgePlate)
            {
                if(m.wood<2) return NeedBoard;
                m.wood-=2;
            }
            ++m.stores.iron; break;
        case Job::Charge: case Job::Primer: case Job::BankTrade:
            if(p.charges+job.units>65535) return Full;
            if(job.job==Job::Primer) { if(!m.wood) return NeedBoard; --m.wood; }
            if(job.job==Job::BankTrade) { if(!m.stores.iron) return NeedMetal; --m.stores.iron; }
            p.charges+=job.units; break;
        case Job::Light: case Job::Braces:
            if(m.core>=100.f) return Solid;
            if(job.job==Job::Light) { if(!m.wood) return NeedBoard; --m.wood; }
            else { if(!m.stores.iron) return NeedMetal; --m.stores.iron; }
            m.core=std::min(100.f,m.core+job.units); break;
        case Job::Meal:
            if(p.hp>=100.f) return Whole;
            p.hp=std::min(100.f,p.hp+job.units); break;
        case Job::Spark:
            if(p.magic.energy>=Resonance::EnergyCap) return Full;
            p.magic.gain(job.units); break;
        case Job::Refill:
            if(p.reload || p.switching || p.windup || p.cooldown) return RackBusy;
            if(p.ammo==p.capacity() && p.otherAmmo==Arsenal::get(p.other).magazine) return Full;
            p.topUp(); break;
        case Job::Patch:
        {
            const int i=weakest(m);
            if(i<0) return NoGate;
            if(m.gates[i]>=120) return Solid;
            if(!m.wood) return NeedBoard;
            --m.wood;
            m.gates[i]=std::min(120,m.gates[i]+job.units);
            break;
        }
        case Job::Bait:
            // Shelf bait is independent of the crop. Tilling a ripe bed
            // here would consume somebody else's harvest without their input.
            if(m.grubs || m.epilogue) return Full;
            break;
        }
        m.marketBook|=Mark(id);
        return First+id;
    }
    inline std::string read(const Match& m,int n)
    {
        if(n>=First && n<First+Places)
        {
            const int i=n-First;
            if(i==Guard)
            {
                const auto status=[&](int k){ return m.gates[k] ? std::to_string(m.gates[k]):std::string("open"); };
                return "Watch board   /   A  "+status(0)+"     B  "+status(1)+"     C  "+status(2)+"     /   Full strength 120";
            }
            if(i==Survey)
            {
                if(m.wayline) return "Light the three old relays. Listen for the answering bell at the well.";
                if(!(m.relics&1)) return "The book was close to the village, beside one of the old side rails.";
                if(!(m.relics&2)) return "The regulator fell between two roads past the gate. Sweep the middle of the valley.";
                return (m.relics&4) ? "Everything is accounted for. Take the three pieces to the well." :
                    "A brass hinge lies between the tracks at the far end of the road.";
            }
            return Board[i].slip;
        }
        switch(n)
        {
        case NeedBoard: return "Bring timber. The carpenter keeps spare planks across from the fuel depot.";
        case NeedMetal: return "Bring iron. Ask at the bank on Bell Terrace or work the vein outside town.";
        case Whole: return "You are healthy. Leave this ration for a wounded keeper.";
        case Full: return "No room for more. The allotment will wait here.";
        case RackBusy: return "Finish handling your weapon first.";
        case Solid: return "Already at full strength. Nothing spent.";
        case NoGate: return "Build a gate first. The saddler can repair it from here.";
        case Out: return "Signed out to the watch. The next delivery comes at dawn.";
        case Finished: return "Len's log. 'Eight kids on the roof. My weight started pulling them off. I cut the sheet.' Below it, eight grown hands signed their names.";
        default: return {};
        }
    }
}
