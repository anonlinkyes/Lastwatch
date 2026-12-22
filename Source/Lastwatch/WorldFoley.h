#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include "FootCycle.h"

namespace Watch::Collision { enum class Material : int; }
namespace Watch { struct Match; }

namespace Watch::Foley
{
    constexpr int Rate = 48000;
    enum class Sound
    {
        Dirt, Stone, Grass, Snow, Sand, Jump, Landing, Clothing, Hurt, Breathe, Hit, Chip, Chop,
        Birds, Owl, Gull, Cricket, Kindling, TownBell, Distant, Bones, Ghoul, Demon,
        Fall, Gate, Beacon, Lamp, Alarm, Roof, Breach, Bronze, Tumble,
        GiantStep, Kneel, Palm, Watcher, Blink, Reach, Sweep, Flash, Thunder, Drip,
        Strap, Sling, Latch, WetStep, Brass, Shell, SoftDrop, Slap, FrameWork, Kettle, Canvas, Harvest,
        Paper, Receiver, Mill, LakeIce, Cistern, AirHose, Recollection,
        FellTree, IronPick, IronLid,
        PouchClasp, Posthorn, WhistleReply, NightHorn,
        Mirror, Chimes, Windmill, GateSignal, OtherSide, LoadIron, LoadGlass, LoadTimber,
        HuskStep, BrineStep, WardenStep, ToeDrag, HuskDraw, BrineDraw, WardenDraw, Claw,
        TurnSoil, LineCast, FloatSet, Nibble, FloatDive, HookPull, ReelCatch, FishLift, TieBait, Snare,
        EnamelCall, EnamelAnswer, EnamelRound, LightGiven, LightTaken,
        OrraBinding, OrraBrine, OrraShard,
        FerryPenny, FerryList, FerryHeel, FerryWire, FerryThread,
        CapShear, PlankFall,
        Scald, ColdSplit, FlashFlame, IceWire, BloodDraw, BloodMend, WardCatch,
        Boardwalk, Bearing, GroundBreak
    };

    struct Event
    {
        Sound sound = Sound::Dirt;
        float gain = 1, pan = 0, pitch = 1, delay = 0, secondary = 0;
        Collision::Material contact{};
        float scrape=0.f;
    };

    struct Frame
    {
        float wind = 0, leaves = 0, fire = 0, firePan = 0;
        float water = 0, dread = 0, muffled = 0, rain = 0, dust = 0;
        std::array<Event,16> calls{};
        int count = 0;
        bool relocate = false;
        void add(Sound sound, float gain, float pan, float pitch = 1.f, float delay = 0.f, float secondary = 0.f,
                 Collision::Material contact={}, float scrape=0.f);
    };

    // Input coordinates in metres, yaw in degrees. No time or sound-device
    // dependency. Opening and game use independent local time origins.
    struct Listener { float x, y, yaw; };
    struct WeatherMix { float rain = 0, wind = 0, snow = 0, dust = 0, thunder = 0, spray = 0; };
    Sound surface(float x, float y, bool road);

    class Director
    {
    public:
        // Called for each visible enemy before live(), even on a frame
        // with no landing. Positions are in metres, side is -1, 0 or 1.
        // The optional arc is the length of the longest visible connection
        // in centimetres. Its endpoint is in world metres like the foot.
        void plant(int index, int side, float atX, float atY, bool stone, bool strike,
                   float orraCm=0.f, float toX=0.f, float toY=0.f);
        Frame opening(float seconds, Listener eye);
        Frame live(float seconds, Listener eye, const Match& match, int slot, bool onRoad, WeatherMix weather = {});
        // Only actual local case contacts enter this bounded queue. No
        // guessed timer at trigger time or additional game/audio components.
        void caseLand(int id, Listener eye, float atX, float atY, float relativeZ, float gain=1.f, float secondary=0.f,
                      Collision::Material contact={}, float scrape=0.f);

    private:
        std::uint32_t random = 0x17fa8b3du;
        bool intro = false, playing = false, night = false, grounded = true, low = false;
        FootCycle gait;
        int day = 0, oldGates[3]{}, shots = 0;
        int angler=-1, previousLine=0, previousBait=0;
        bool turnedSoil=false;
        void backwater(Listener eye, const Match& match, int slot, bool continuous, Frame& out);
        struct Supper
        {
            int slot=-1, verse=0, word=0, casts=0;
            float remaining=0, nextBowl=0, nextLight=0;
            bool answer=false;
        } supper;
        void kitchenSong(float seconds, Listener eye, const Match& match, int slot, bool continuous, Frame& out);
        int pupil=-1, almostTrained=0, heardPages=0;
        void training(const Match& match, int slot, bool restart, bool inPlay, Frame& out);
        // Last audible snapshot of each keeper. A stopped or newly occupied
        // slot has zero health here, so it can never replay an old contact.
        struct SpellTrace
        {
            int shot=0, cast=0, contact=0, shield=0, gift=-1;
            float health=0, injury=0;
        };
        std::array<SpellTrace,10> traces{};
        int observer=-1, coreShield=0;
        float nextArc=0, nextShield=0;
        // True if a health debit is entirely the cost of a blood cast.
        bool outcomes(float seconds, Listener eye, const Match& match, int slot, bool continuous, Frame& out);
        int salvage[3]{}, board=0;
        unsigned lastSeed=0;
        int lastMail=0, hornDay=0;
        int connected=0, contacts=0;
        bool otherTown=false, unloaded=false, heardAnswer=false;
        bool aiming = false, swapping = false, ripe = false;
        int weapon=0, fittings=0, round=0, memories=0, letters=0, relics=0;
        float prior = 0, x = 0, y = 0, hp = 0, core = 0, height = 0;
        float dawn = 0, wildlife = 0, threat = 0, embers = 0, breathe = 0, sprint = 0;
        float previousRange = 100, crushed = 0, hit = 0;
        float nextDrip = 0, priorThunder = 0, nextThunder = 0;
        float workshop=0, kitchen=0, rig=0, nextSlap=0;
        float nextBearing=0, nextFissure=0;
        struct Landing { float x, y, distance, pan, level, pitch, secondary; bool shell; Collision::Material contact; float scrape; };
        std::array<Landing,6> landings{};
        int landingCount=0;
        std::uint32_t enemies = 0;
        // The client drops a defeated enemy from the next snapshot. Keep
        // its last audible transform until we have played the body fall.
        struct Contact
        {
            float x=0, y=0, attack=0, phase=0;
            int kind=0;
            bool braced=false;
        };
        std::array<Contact,32> lastFoes{};
        struct SoleEvent { int side; float x,y; bool stone,strike; float arc,toX,toY; };
        std::array<SoleEvent,32> soles{};
        std::uint32_t posed=0;
        float nextPace=0, nextEnemyAction=0;
        float foes(float seconds, Listener eye, const Match& match, int slot, bool away, Frame& out);
        float roll();
    };

    // Feed commands only at audio block boundaries. The synth keeps ringing
    // voices and weather alive between frames with constant memory usage.
    class Engine
    {
    public:
        Engine();
        ~Engine();
        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;
        void feed(const Frame& commands);
        void render(std::int16_t* interleaved, int frames);

    private:
        struct Field;
        std::unique_ptr<Field> field;
    };
}
