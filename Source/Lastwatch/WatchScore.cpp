#include "WatchScore.h"
#include "ScoreInstruments.h"
#include <cstring>

namespace Watch::Score
{
    Cue Director::update(const Situation& input, float seconds)
    {
        const float dt = std::max(0.f, seconds);
        const bool prologue = input.prologueSeconds >= 0 && input.prologueSeconds < 28.f;
        // A controller can follow the party between valleys even when
        // sound is disabled. Do not carry a former town's cues into a new one.
        if (playing && input.seed!=last.seed)
        {
            playing = away = false;
            dawn = danger = discovery = 0;
        }
        if (prologue || input.title || input.lost || input.won)
        {
            dawn = danger = discovery = 0;
            away = playing = false;
            if (prologue)
            {
                const float t = input.prologueSeconds;
                active = t < 6.f || t >= 27.5f ? Cue::Journey : t < 24.f ? Cue::Combat : Cue::Relic;
            }
            else active = input.title ? Cue::Menu : input.lost ? Cue::Defeat : Cue::Victory;
            return active;
        }

        if (input.night)
        {
            dawn = discovery = 0;
            bool fired = playing && input.shots != last.shots;
            const unsigned close = playing && last.night ? input.nearby & last.nearby : 0;
            for (int i=0; i<Situation::Slots && close && !fired; ++i)
                if ((close & (1u<<i)) && input.shotsHeard[i]>last.shotsHeard[i]) fired = true;
            danger = input.danger || fired ? 5.75f : std::max(0.f, danger-dt);
            active = danger > 0 ? Cue::Combat : Cue::Night;
        }
        else
        {
            danger = 0;
            const bool morning = playing && (last.night || input.day > last.day);
            const bool learned = playing && (input.discoveries & ~last.discoveries) != 0;
            constexpr float MorningLength=11.1f, FirstPhrase=3.f, MemoryLength=8.f;
            dawn = morning ? MorningLength : std::max(0.f,dawn-dt);
            if (morning) discovery=0.f;
            if (learned)
            {
                // Keep a short opening phrase. A confirmed discovery
                // then gets its full eight seconds, including when a
                // second page is read while waiting for that downbeat.
                if (dawn>0.f && discovery<MemoryLength)
                    dawn=std::max(0.f,dawn-(MorningLength-FirstPhrase));
                discovery=MemoryLength+dawn;
            }
            else
            {
                discovery=std::max(0.f,discovery-dt);
                if (input.closeRelic) discovery=std::max(4.5f,discovery);
            }
            away = input.road || input.x > (away ? 10.f : 12.f);
            if (dawn > 0) active = Cue::Dawn;
            else if (input.epilogue || discovery > 0) active = Cue::Relic;
            else active = away ? Cue::Journey : Cue::Village;
        }
        last = input;
        playing = true;
        return active;
    }

    namespace Riff
    {
        static unsigned word(const std::uint8_t* p)
        {
            return unsigned(p[0]) | (unsigned(p[1])<<8);
        }

        static std::uint32_t dword(const std::uint8_t* p)
        {
            return word(p) | (std::uint32_t(word(p+2))<<16);
        }

        static float sample(const std::uint8_t* p, int stride, bool floating)
        {
            if (floating)
            {
                float value;
                const std::uint32_t raw = dword(p);
                std::memcpy(&value, &raw, sizeof(value));
                return std::isfinite(value) ? std::clamp(value,-1.f,1.f) : 0.f;
            }
            // Integer PCM is signed, little endian. Work from the high
            // sixteen bits so negative values don't need signed shifts.
            const int high = int(word(p+stride-2));
            const float low = stride == 2 ? 0.f : p[stride-3]/256.f;
            return (float(high >= 32768 ? high-65536 : high)+low) / 32768.f;
        }
    }

    bool Wave::decode(const std::uint8_t* riff, std::size_t bytes)
    {
        stereo.clear();
        entry.clear();
        first = end = splice = 0;
        if (!riff || bytes < 44 || bytes > MaxBytes || std::memcmp(riff,"RIFF",4)
            || std::memcmp(riff+8,"WAVE",4)) return false;
        const std::size_t payload = Riff::dword(riff+4);
        if (payload > bytes-8 || payload < 36) return false;

        const std::uint8_t* fmt = nullptr;
        const std::uint8_t* pcm = nullptr;
        std::size_t fmtBytes = 0, dataBytes = 0;
        for (std::size_t pos=12; pos+8<=payload+8; )
        {
            const auto* chunk = riff+pos;
            const std::size_t length = Riff::dword(chunk+4);
            if (length > payload-pos) return false;
            if (std::memcmp(chunk,"fmt ",4) == 0) { fmt = chunk+8; fmtBytes = length; }
            else if (std::memcmp(chunk,"data",4) == 0) { pcm = chunk+8; dataBytes = length; }
            pos += 8+length+(length&1);
        }
        if (!fmt || !pcm || fmtBytes < 16) return false;
        unsigned format = Riff::word(fmt);
        const unsigned channels = Riff::word(fmt+2);
        const unsigned rate = Riff::dword(fmt+4);
        const unsigned align = Riff::word(fmt+12);
        const unsigned bits = Riff::word(fmt+14);
        if (format == 65534 && fmtBytes >= 40 && Riff::word(fmt+16) >= 22)
        {
            constexpr std::uint8_t Suffix[] = {0,0,16,0,128,0,0,170,0,56,155,113};
            if (std::memcmp(fmt+28,Suffix,sizeof(Suffix))) return false;
            format = Riff::dword(fmt+24);
        }
        const bool floating = format == 3 && bits == 32;
        if (!floating && (format != 1 || (bits != 16 && bits != 24 && bits != 32))) return false;
        if ((channels != 1 && channels != 2) || (rate != 44100 && rate != Rate)) return false;
        const int stride = int(bits / 8);
        if (align != channels*stride || Riff::dword(fmt+8) != rate*align || dataBytes%align) return false;

        const int frames = int(dataBytes/align);
        if (frames < int(rate) || frames > int(rate)*MaxSeconds) return false;
        const int output = int(std::int64_t(frames)*Rate/rate);
        stereo.resize(std::size_t(output)*Channels);
        int peak = 0;
        double energy = 0;
        // Decode, interpolate 44.1 kHz sources and gather short-window powers.
        constexpr int Window = Rate/4;
        std::array<double, MaxSeconds*4+1> powers{};
        for (int frame=0; frame<output; ++frame)
        {
            const std::int64_t position = std::int64_t(frame)*rate;
            const int offset = int(position/Rate);
            const float mix = float(position%Rate)/Rate;
            for (int ch=0; ch<Channels; ++ch)
            {
                const auto* p = pcm + offset*align + (channels == 1 ? 0 : ch*stride);
                float v = Riff::sample(p, stride, floating);
                if (mix > 0 && offset+1 < frames)
                    v += mix*(Riff::sample(p+align,stride,floating)-v);
                const int value = int(32767.f*v);
                stereo[frame*Channels+ch] = std::int16_t(value);
                peak = std::max(peak, std::abs(value));
                if (std::abs(value) > 93)
                {
                    if (!end) first = frame;
                    end = frame+1;
                }
                const double power = double(v)*v;
                energy += power;
                powers[frame/Window] += power;
            }
        }
        if (end-first < Rate/4 || peak < 256)
        {
            stereo.clear();
            return false;
        }
        // Gate quiet breaks so gaps in a song don't raise the apparent level.
        const double floor = energy*.075*Window/output;
        double audible = 0;
        int blocks = 0;
        for (double power:powers)
            if (power > floor) { audible += power; ++blocks; }
        const double rms = std::sqrt(audible/std::max(1,blocks*Channels*Window));
        const float gain = float(std::min({2.5, .74*32767/peak, .10/std::max(.0001,rms)}));
        for (auto& v : stereo) v = std::int16_t(float(v)*gain);
        first = std::max(0, first-Rate/22);
        end = std::min(output, end+Rate/22);
        splice = std::min((end-first)/4, Rate*2);

        // Match the arriving phrase, not just the full-song average.
        // Use a broad 2.5 s look-ahead and correct only half the dB
        // difference. Respect silence, short loops and intentional swells.
        if (end-first>=6*Rate)
        {
            const int count=(output+Window-1)/Window;
            entry.resize(count,1.f);
            for (int i=0; i<count; ++i)
            {
                const int stop=std::min(count,i+10);
                const int spanFrames=std::min(stop*Window,output)-i*Window;
                if (spanFrames<Rate) break;
                double sum=0;
                for (int j=i; j<stop; ++j) sum+=powers[j];
                const double local=std::sqrt(sum/(spanFrames*Channels))*gain;
                if (local>.014)
                    entry[i]=float(std::clamp(std::sqrt(.09/local),.90,1.30));
            }
        }
        return true;
    }

    float Wave::entryAt(int frame) const
    {
        if (frame<first || frame>=end) return 1.f;
        const auto index=std::size_t(frame/(Rate/4));
        return index<entry.size() ? entry[index] : 1.f;
    }


    namespace Music
    {
        static bool siege(Cue cue) { return cue == Cue::Night || cue == Cue::Combat; }
        static float curve(float t) { return t*t*(3.f-2.f*t); }
        static Stereo fade(Stereo a, Stereo b, float t)
        {
            const float u = curve(t);
            return a.scaled(std::sqrt(1.f-u)) + b.scaled(std::sqrt(u));
        }

        struct Source
        {
            Cue cue = Cue::Count;
            const Wave* wave = nullptr;
            bool matches(const Source& other) const
            {
                return (cue==other.cue && wave==other.wave) ||
                       (!wave && !other.wave && siege(cue) && siege(other.cue));
            }
        };

        struct PartBook
        {
            int nextBar = 0, nextFrame = 0;
            Dice dice;
        };

        struct Deck
        {
            Source source;
            PartBook* book = nullptr;
            Bar bar;
            int sample = 0, next = 0, playing = 0;
            std::array<Voice,40> pool;
            std::array<int,40> order{};
            float combat = 0, trim = 1;

            void open(Source requested, PartBook& playhead)
            {
                source = requested;
                book = &playhead;
                playing = next = sample = 0;
                combat = source.cue == Cue::Combat ? 1.f : 0.f;
                if (source.wave)
                {
                    const auto& wav = *source.wave;
                    if (book->nextFrame < wav.first || book->nextFrame >= wav.end)
                        book->nextFrame = wav.first;
                    trim=wav.entryAt(book->nextFrame);
                    return;
                }
                bar.frames = 0;
                bar.dice = book->dice;
                for (int i=0; i<int(order.size()); ++i) order[i] = i;
            }

            Stereo recorded()
            {
                const auto& wav = *source.wave;
                const int i = book->nextFrame;
                auto read = [&wav](int f) -> Stereo
                {
                    return {wav.stereo[f*2]/32768.f, wav.stereo[f*2+1]/32768.f};
                };
                Stereo out = read(i);
                const int overlap = i - (wav.end-wav.splice);
                if (overlap >= 0)
                    out = fade(out, read(wav.first+overlap), float(overlap)/wav.splice);
                book->nextFrame = i+1 == wav.end ? wav.first+wav.splice : i+1;
                // One continuous handoff. No ongoing compression and no
                // pumping on the loop seam or repeated select calls.
                if (sample<Rate*6)
                {
                    const float t=std::max(0.f,float(sample-Rate*2)/(Rate*4));
                    ++sample;
                    return out.scaled(1.f+(trim-1.f)*(1.f-curve(t)));
                }
                return out;
            }

            Stereo nextSample(const Timbres& timbres, int region)
            {
                if (source.wave) return recorded();
                if (sample == bar.frames)
                {
                    bar.prepare(source.cue, book->nextBar,region);
                    book->nextBar = (book->nextBar+1)%64;
                    book->dice = bar.dice;
                    sample = next = 0;
                }
                while (next < bar.count && bar.notes[next].start <= sample)
                {
                    if (playing < int(order.size()))
                        pool[order[playing++]].start(bar.notes[next],bar.dice);
                    ++next;
                }
                ++sample;
                const float target = source.cue == Cue::Combat ? 1.f : 0.f;
                combat += std::clamp(target-combat, -1.f/(1.72f*Rate), 1.f/(.57f*Rate));
                const float accent = curve(combat);
                Stereo main, band;
                for (int i=0; i<playing; )
                {
                    Voice& voice = pool[order[i]];
                    const float mono = voice.sample(timbres);
                    Stereo& group = voice.battle ? band : main;
                    group.left += voice.left*mono;
                    group.right += voice.right*mono;
                    if (voice.age == voice.stop) std::swap(order[i],order[--playing]);
                    else ++i;
                }
                constexpr float Level[Count] = {.74f,.73f,.77f,.79f,.82f,.82f,.72f,.68f,.86f};
                return main.scaled(Level[int(source.cue)]*(1.f-.31f*accent)) + band.scaled(.71f*accent);
            }
        };
    }

    struct Renderer::Mixer
    {
        Music::Timbres timbres;
        Music::Room room;
        Music::PartBook clock[Count];
        Music::Deck decks[2];
        Music::Source request{Cue::Menu,nullptr};
        int primary = 0, region = 0;
        float blend = 1, step = 0;
        float level = 1.f, desired = 1.f;
        Music::Stereo dc;

        void choose()
        {
            auto& now = decks[primary];
            if (now.source.matches(request))
            {
                now.source.cue = request.cue;
                return;
            }
            auto& previous = decks[1-primary];
            if (blend < 1.f)
            {
                if (previous.source.matches(request))
                {
                    primary = 1-primary;
                    previous.source.cue = request.cue;
                    blend = 1.f-blend;
                }
                else
                {
                    // Finish the current transition briskly. No discontinuity
                    // or third simultaneous orchestra on a rapid scene change.
                    step = std::max(step,1.f/(.21f*Rate));
                }
                return;
            }
            primary = 1-primary;
            const Cue cue = request.cue;
            const Cue resume = !request.wave && Music::siege(cue) ? Cue::Night : cue;
            auto& playhead = clock[int(resume)];
            if (cue==Cue::Dawn || cue==Cue::Defeat || cue==Cue::Victory)
                playhead = Music::PartBook{};
            previous.open(request,playhead);
            blend = 0;
            const float seconds = now.source.cue == Cue::Count ? .055f :
                                  cue == Cue::Combat || cue == Cue::Defeat ? .71f :
                                  cue == Cue::Relic || cue == Cue::Dawn ? 1.24f : 1.93f;
            step = 1.f/(seconds*Rate);
        }

        Music::Stereo frame()
        {
            auto& now = decks[primary];
            auto& old = decks[1-primary];
            Music::Stereo dry = now.nextSample(timbres,region);
            Music::Stereo send = now.source.wave ? Music::Stereo{} : dry;
            if (blend < 1.f)
            {
                Music::Stereo previous;
                if (old.source.cue != Cue::Count) previous = old.nextSample(timbres,region);
                dry = Music::fade(previous,dry,blend);
                send = Music::fade(old.source.wave ? Music::Stereo{} : previous,send,blend);
                blend = std::min(1.f,blend+step);
                if (blend == 1.f && !now.source.matches(request)) choose();
            }
            Music::Stereo mixed = dry + room.send(send);
            dc.left += .0019f*(mixed.left-dc.left);
            dc.right += .0019f*(mixed.right-dc.right);
            level += .00043f*(desired-level);
            return Music::Stereo{mixed.left-dc.left,mixed.right-dc.right}.scaled(level);
        }

        static std::int16_t limit(float v)
        {
            // Below -9 dB keep the exact contour of the quiet instruments.
            // Round only the loudest coincident transients, leaving headroom.
            const float a = std::abs(v);
            if (a > .35f)
            {
                const float excess = a-.35f;
                v = std::copysign(.35f + .5f*excess/(excess+.5f), v);
            }
            return std::int16_t(32767.f*v);
        }
    };

    Renderer::Renderer() : mixer(std::make_unique<Mixer>()) {}
    Renderer::~Renderer() = default;

    Renderer::Playback Renderer::playback() const
    {
        const auto& now=mixer->decks[mixer->primary];
        return {now.source.cue,now.source.wave!=nullptr,mixer->blend,mixer->level,
                now.source.wave && now.book ? now.book->nextFrame : now.sample};
    }

    void Renderer::region(int biome)
    {
        mixer->region=std::clamp(biome,0,3);
    }

    void Renderer::select(Cue cue, const Wave* replacement)
    {
        if (int(cue) < 0 || int(cue) >= Count) cue = Cue::Menu;
        if (replacement && (replacement->first < 0 || replacement->splice <= 0 ||
            replacement->end <= replacement->first ||
            replacement->splice > (replacement->end-replacement->first)/2 ||
            std::size_t(replacement->end) > replacement->stereo.size()/Channels))
            replacement = nullptr;
        mixer->request = {cue,replacement};
    }

    void Renderer::volume(float gain)
    {
        mixer->desired = std::isfinite(gain) ? std::clamp(gain, 0.f, 1.f) : 0.f;
        if (mixer->decks[mixer->primary].source.cue == Cue::Count) mixer->level = mixer->desired;
    }

    void Renderer::render(std::int16_t* stereo, int frames)
    {
        if (!stereo || frames <= 0) return;
        mixer->choose();
        for (int i=0; i<frames; ++i)
        {
            const Music::Stereo signal = mixer->frame();
            *stereo++ = Mixer::limit(signal.left);
            *stereo++ = Mixer::limit(signal.right);
        }
    }
}
