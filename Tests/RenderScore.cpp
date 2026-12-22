#include "../Source/Lastwatch/Private/Tests/MusicScenarios.h"
#include "../Source/Lastwatch/Private/Tests/FoleyScenarios.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace Watch::Score;
namespace fs = std::filesystem;

constexpr const char* Names[Count] = {
    "Menu", "Journey", "Village", "Relic", "Night", "Combat", "Dawn", "Victory", "Defeat"
};

static bool save(const fs::path& path, const std::vector<std::int16_t>& data)
{
    const int n = int(data.size())*2;
    std::ofstream file(path,std::ios::binary);
    auto put = [&](unsigned v,int count)
    {
        for (int i=0; i<count; ++i) file.put(char((v>>(i*8))&255));
    };
    file.write("RIFF",4); put(n+36,4); file.write("WAVEfmt ",8);
    put(16,4); put(1,2); put(Channels,2); put(Rate,4); put(Rate*Channels*2,4);
    put(Channels*2,2); put(16,2); file.write("data",4); put(n,4);
    file.write(reinterpret_cast<const char*>(data.data()),n);
    return file.good();
}

static void report(const char* name,const Tests::Meter& m,int frames)
{
    std::cout << std::left << std::setw(13) << name << std::right << std::fixed << std::setprecision(4)
              << std::setw(9) << double(frames)/Rate << "s  RMS " << m.rms()
              << "  peak " << m.peak/32768. << "  width " << m.width()
              << "  max step " << m.step/32768. << "  DC " << m.sum/double(m.samples) << '\n';
}

static bool check(const char* name,bool pass)
{
    std::cout << (pass ? "PASS " : "FAIL ") << name << '\n';
    return pass;
}

static bool probe(const fs::path& folder)
{
    bool ok = true;
    int found = 0;
    for (int i=0; i<Count; ++i)
    {
        const auto file = folder/(std::string(Names[i])+".wav");
        if (!fs::exists(file)) continue;
        ++found;
        const auto bytes = fs::file_size(file);
        if (bytes > Wave::MaxBytes) { std::cerr << "Too large " << file << '\n'; ok = false; continue; }
        std::ifstream source(file,std::ios::binary);
        std::vector<std::uint8_t> data(std::size_t(bytes),0u);
        source.read(reinterpret_cast<char*>(data.data()),std::streamsize(bytes));
        Wave replacement;
        if (!source || !replacement.decode(data.data(),data.size()))
        {
            std::cerr << "Could not decode " << file << '\n';
            ok = false;
            continue;
        }
        Renderer music;
        music.select(Cue(i),&replacement);
        Tests::Meter meter;
        std::array<std::int16_t,4096> out{};
        // Include one complete restart and a little beyond the splice.
        const int frames = replacement.end-replacement.first + Rate;
        for (int offset=0; offset<frames; offset+=2048)
        {
            const int count = std::min(frames-offset,2048);
            music.render(out.data(),count);
            meter.read(out.data(),count);
        }
        report(Names[i],meter,frames);
        if (meter.rms()<.002 || meter.rms()>.19 || meter.peak>=28000) ok = false;
    }
    return found && ok;
}

static bool renderWorld()
{
    namespace World = Watch::Foley::Tests;
    bool ok = check("Bracken Ferry prop and footfall timing",World::performance());
    ok &= check("Surface, stance, threats, dawn and weather",World::play());
    ok &= check("Spatialized sound effects",World::textures());
    const auto intro = World::render(true);
    const auto walk = World::render(false);
    ok &= check("World audio independent of buffer size",World::render(true,true)==intro);
    ok &= check("Dynamics, hush and mix headroom",World::balanced(intro,walk));
    const fs::path destination = "Saved/Checks/Audio";
    fs::create_directories(destination);
    for (int i=0;i<2;++i)
    {
        const auto& clip = i==0 ? intro : walk;
        const char* name = i==0 ? "BrackenFerry" : "VillageFoley";
        Tests::Meter meter;
        meter.read(clip.data(),int(clip.size()/2));
        report(name,meter,int(clip.size()/2));
        ok &= save(destination/(std::string(name)+".wav"),clip);
    }
    return ok;
}

int main(int argc, char** argv)
{
    const auto start = std::chrono::steady_clock::now();
    if (argc>=2 && std::string(argv[1])=="--world") return renderWorld() ? 0 : 1;
    bool ok = check("Music director",Tests::scenes());
    ok &= check("Original stereo arrangements",Tests::synthesis());
    ok &= check("Block boundaries, crossfades and mute",Tests::transitions());
    ok &= check("RIFF validation, conversion and seamless repeat",Tests::replacement());
    if (argc >= 3 && std::string(argv[1])=="--probe")
        return check("Replacement track playback",probe(fs::path(argv[2]))) && ok ? 0 : 1;
    const int seconds = argc > 1 ? std::clamp(std::stoi(argv[1]),2,240) : 30;
    const fs::path destination = "Saved/Checks/Music";
    fs::create_directories(destination);
    const int frames = seconds*Rate;
    std::vector<std::int16_t> data(frames*Channels);
    for (int i=0; i<Count; ++i)
    {
        Renderer renderer;
        renderer.select(Cue(i));
        renderer.render(data.data(),frames);
        Tests::Meter meter;
        meter.read(data.data(),frames);
        report(Names[i],meter,frames);
        ok &= meter.clean();
        // A short preview fade. The runtime doesn't stop at this point.
        for (int n=0; n<Rate*Channels/2; ++n)
        {
            auto& sample = data[data.size()-1-n];
            sample = std::int16_t(int(sample)*n/(Rate*Channels/2));
        }
        ok &= save(destination/(std::string(Names[i])+".wav"),data);
    }
    Renderer player;
    data.clear();
    for (Cue choice:{Cue::Menu,Cue::Journey,Cue::Village,Cue::Relic,Cue::Night,
                     Cue::Combat,Cue::Night,Cue::Combat,Cue::Dawn,Cue::Victory})
    {
        const auto offset = data.size();
        const int length = Rate*(choice == Cue::Dawn ? 11 : 8);
        data.resize(offset+length*Channels);
        player.select(choice);
        player.render(data.data()+offset,length);
    }
    player.volume(0);
    const auto offset = data.size();
    data.resize(offset+Rate);
    player.render(data.data()+offset,Rate/Channels);
    ok &= save(destination/"Transitions.wav",data);
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout << "Rendered " << Count*seconds+double(data.size())/(Rate*Channels)
              << "s in " << elapsed << "s, single threaded\n";
    return ok ? 0 : 1;
}
