#pragma once

// Portable score engine. No engine objects, device handles, file access or
// clocks. The runtime and the offline preview consume the same stereo stream.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Watch::Score
{
    constexpr int Rate = 48000;
    constexpr int Channels = 2;
    enum class Cue { Menu, Journey, Village, Relic, Night, Combat, Dawn, Victory, Defeat, Count };
    constexpr int Count = int(Cue::Count);

    struct Situation
    {
        bool title = false, road = false, night = false, lost = false, won = false, epilogue = false;
        bool closeRelic = false, danger = false;
        int day = 1, shots = 0, discoveries = 0;
        float x = 0, prologueSeconds = -1;
        unsigned seed = 0;
        // A short trigger cycle can fall entirely between two snapshots.
        // Compare only peers inside earshot on both updates.
        static constexpr int Slots = 10;
        int shotsHeard[Slots]{};
        unsigned nearby = 0;
    };

    // The director only sees local information available to the listener.
    // It remains useful for captions when the game has no audio device.
    class Director
    {
    public:
        Cue update(const Situation& input, float seconds);
        Cue current() const { return active; }

    private:
        Situation last;
        Cue active = Cue::Menu;
        bool playing = false, away = false;
        float dawn = 0, danger = 0, discovery = 0;
    };

    // Optional user-supplied replacement. Decode away from the audio thread.
    // Only publish an immutable, complete Wave to a Renderer.
    struct Wave
    {
        static constexpr int MaxSeconds = 300;
        static constexpr std::size_t MaxBytes = 128u * 1024u * 1024u;
        std::vector<std::int16_t> stereo;
        int first = 0, end = 0, splice = 0;
        // One loader-computed trim per quarter second. Read once on
        // entering or resuming a recording. Never modulates a held phrase.
        std::vector<float> entry;
        float entryAt(int frame) const;
        bool decode(const std::uint8_t* riff, std::size_t bytes);
    };

    class Renderer
    {
    public:
        Renderer();
        ~Renderer();
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        // Audio-thread interface. A supplied Wave must outlive the Renderer,
        // including any pending transitions. Repeated requests keep time.
        void select(Cue cue, const Wave* replacement = nullptr);
        void region(int biome);
        void volume(float gain);
        void render(std::int16_t* stereo, int frames);

        // Audio-thread observation only. The caller never obtains a live
        // reference to a deck or to its immutable backing track.
        struct Playback
        {
            Cue cue;
            bool recorded;
            float blend, gain;
            int cursor;
        };
        Playback playback() const;

    private:
        struct Mixer;
        std::unique_ptr<Mixer> mixer;
    };
}
