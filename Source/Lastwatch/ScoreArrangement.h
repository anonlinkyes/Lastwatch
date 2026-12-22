#pragma once

#include "WatchScore.h"
#include <algorithm>
#include <array>

// "Two Lamps", in 6/8. The tune is stated in D major. Across the breach the
// same five notes become D A Bb A F, over the same dotted-quarter pulse.
namespace Watch::Score::Music
{
    enum class Part { Felt, Lute, Pizz, Chime, Air, Bow, Reed, Horn, Cut, Drum, Brush };

    struct Event
    {
        int start, hold, pitch;
        Part part;
        float level, pan;
        bool battle;
    };

    struct Dice
    {
        std::uint32_t state = 731;
        float unit()
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return float(state >> 8) * (1.f / 16777216.f);
        }
        float signedUnit() { return unit() * 2.f - 1.f; }
    };

    // Scale degrees above middle D. Each bar uses twelve sixteenth notes.
    // A negative start is a rest. The second voice answers in the spaces.
    struct Note { int tick = -1, length = 0, degree = 0; };
    struct Measure { Note notes[6]; };
    constexpr Measure Theme[] = {
        {{{0,3,0},{3,3,4},{6,2,5},{8,1,4},{9,3,2}}},
        {{{0,2,1},{2,6,0},{9,1,-1},{10,2,0}}},
        {{{0,4,3},{4,2,4},{6,3,5},{9,3,7}}},
        {{{0,4,8},{4,2,7},{6,4,6},{10,2,4}}},
        {{{0,3,4},{3,3,8},{6,2,9},{8,1,8},{9,3,6}}},
        {{{0,3,5},{3,3,3},{6,4,1},{10,2,2}}},
        {{{0,5,3},{5,1,2},{6,3,1},{9,3,-1}}},
        {{{0,9,0}}},
        // The answer starts above the old cadence, with an extra up-beat.
        {{{0,3,7},{3,2,5},{5,1,4},{6,3,2},{10,2,0}}},
        {{{0,6,3},{6,2,2},{8,1,3},{9,3,5}}},
        {{{0,2,4},{2,1,5},{3,3,7},{6,4,9},{10,2,8}}},
        {{{0,3,7},{3,3,6},{6,5,4}}},
        {{{0,3,5},{3,4,3},{7,2,1},{9,3,3}}},
        {{{0,4,2},{4,2,4},{6,3,5},{9,3,7}}},
        {{{0,2,8},{2,1,7},{3,3,6},{6,3,4},{9,3,1}}},
        {{{0,10,0}}},
        // Bridge. Let the player hear birds and the returning echoes.
        {{{2,1,4},{3,6,5},{10,2,7}}},
        {{{0,3,6},{3,6,4}}},
        {{{0,3,3},{3,2,2},{5,1,0},{6,6,1}}},
        {{{0,7,0}}},
        {{{0,2,5},{2,1,7},{3,6,8},{9,3,10}}},
        {{{0,3,9},{3,4,7},{9,3,4}}},
        {{{0,3,3},{3,3,2},{6,4,1},{10,1,0},{11,1,1}}},
        {{{0,6,2},{6,3,1}}}
    };

    // Bass and close upper voicing. Ninths, open fifths and delayed thirds
    // leave the middle register free for the tune.
    struct Harmony { int bass, middle, high, colour; };
    constexpr Harmony Changes[] = {
        {0, -5,-3, 1}, {5, -5,-3, 0}, {3, -4,-2, 0}, {4, -3,-1, 1},
        {2, -5,-3,-1}, {1, -4,-2, 1}, {3, -4,-2, 0}, {0, -5,-3, 0},
        {5, -5,-3, 0}, {3, -4,-2, 2}, {0, -5,-3, 0}, {4, -3,-1, 1},
        {1, -6,-4, 0}, {5, -5,-2, 0}, {4, -3,-1, 1}, {0, -5,-3, 1},
        {3, -4,-2, 1}, {2, -5,-3,-1}, {1, -6,-4,-2}, {5, -5,-2, 0},
        {3, -4,-2, 0}, {0, -5,-3, 1}, {1, -6,-4,-2}, {4, -3,-1, 1}
    };

    struct Bar
    {
        std::array<Event, 68> notes{};
        int count = 0, frames = 0;
        float tick = 0;
        Dice dice;
        bool minor = false, battle = false;

        int pitch(int degree) const
        {
            constexpr int Scale[2][7] = { {0,2,4,5,7,9,11}, {0,2,3,5,7,8,10} };
            const int shifted = degree + 28;
            return 62 + Scale[minor ? 1 : 0][shifted % 7] + (shifted / 7 - 4) * 12;
        }

        void put(Part part, float at, float length, int key, float gain, float pan)
        {
            if (count >= int(notes.size()) || gain < .0001f) return;
            const float delay = (part == Part::Drum ? .004f : .011f) * dice.signedUnit();
            const int when = std::clamp(int(at*tick + delay*Rate), 0, frames - 1);
            notes[count++] = {when, int(length*tick), key, part, gain*(1.f + .088f*dice.signedUnit()),
                              pan + .047f*dice.signedUnit(), battle};
        }

        void add(Part part, float at, float length, int degree, float gain, float pan)
        {
            put(part, at, length, pitch(degree), gain, pan);
        }

        void melody(int index, Part part, float volume, float pan, int transpose = 0, float hold = .95f)
        {
            for (auto note : Theme[index].notes)
            {
                if (note.tick < 0) break;
                const float accent = note.length == 1 ? .62f : (note.tick % 6 == 0 ? 1.f : .86f);
                add(part, float(note.tick), float(note.length)*hold, note.degree+transpose, volume*accent, pan);
            }
        }

        void strings(Harmony h, float level, Part texture = Part::Bow)
        {
            add(texture, .02f, 11.85f, h.bass-14, level, -.17f);
            add(texture, .26f, 11.5f, h.high, .56f*level, .58f);
            add(texture, .45f, 11.25f, h.middle, .53f*level, -.54f);
        }

        void picking(Harmony h, int index, Part instrument, float level, float pan)
        {
            // Alternating thumb with a soft, slightly late off-beat.
            const int bass = h.bass - 14;
            const int strings[] = { bass+7, h.middle, h.high, h.colour };
            constexpr int Fingers[][6] = {{0,2,1,3,2,1},{1,2,3,0,2,1},{0,1,2,3,1,2},{1,2,1,0,3,2}};
            const auto& pattern = Fingers[index%4];
            for (int i=0; i<6; ++i)
            {
                if (i == 5 && (index%4 == 3 || dice.unit() < .28f)) continue;
                const float emphasis = i%3 == 0 ? 1.f : i%3 == 1 ? .65f : .79f;
                add(instrument, 2.f*i + ((i%3 == 1) ? .105f : 0.f), 4.6f, strings[pattern[i]],
                    level*emphasis, pan + .09f*float(pattern[i]-1));
            }
        }

        void daylight(Cue cue, int index, int bar)
        {
            const bool menu = cue == Cue::Menu, road = cue == Cue::Journey;
            const bool dawn = cue == Cue::Dawn, victory = cue == Cue::Victory;
            const auto h = Changes[index];
            const int phrase = (bar/8)%8, beat = bar%8;
            const bool breakTime = !dawn && !victory && (phrase == 3 || phrase == 6);
            const bool rising = phrase == 1 || phrase == 4 || phrase == 7;
            const bool rest = beat == 7;
            const int bass = h.bass - 14;
            const float breath = rest ? .74f : beat == 4 ? 1.07f : 1.f;
            if (road || cue == Cue::Village)
            {
                add(Part::Pizz, 0, 5.25f, bass, .195f, -.1f);
                if (!rest && (road || beat%2 == 0))
                    add(Part::Pizz, 6, 4.2f, bass+4, .129f, -.12f);
                if (!rest)
                    picking(h, bar, road || phrase%2 == 0 ? Part::Lute : Part::Felt, road ? .126f : .101f, -.46f);
                else
                {
                    add(Part::Lute, .14f, 7, h.middle, .103f, -.42f);
                    add(Part::Lute, .27f, 8, h.high, .09f, -.25f);
                }

                if (road || rising)
                {
                    if (!rest)
                    {
                        put(Part::Drum, 0, 3, 40, road ? .105f : .066f, .1f);
                        put(Part::Drum, 6, 2, 50, road ? .064f : .037f, .28f);
                    }
                    for (int i=0; i<(rest ? 3 : 6); ++i)
                        put(Part::Brush, 2.f*i+.12f, 1, 60, i%3 == 2 ? .064f : .035f, .46f);
                    if (road && bar%4 == 2)
                        put(Part::Drum, 10, 1.6f, 48, .055f, -.25f);
                }
                if (rising || !road) strings(h, breakTime ? .042f : .077f);
                if (!breakTime)
                {
                    const Part lead = road ? (phrase%2 ? Part::Felt : Part::Reed)
                                           : (phrase%2 ? Part::Reed : Part::Felt);
                    melody(index, lead, (lead == Part::Felt ? .251f : .183f)*breath, .13f);
                    if (rising && beat < 6)
                        add(Part::Bow, .6f, 8.2f, h.colour, .055f, .44f);
                }
                else if (beat%4 < 2)
                    melody(index, Part::Lute, .137f, .39f, 0, .82f);
                if (beat == 1 || beat == 3 || rest)
                {
                    add(Part::Lute, 8.25f, 2, h.high+7, .089f, .45f);
                    add(Part::Lute, 10, 4, h.colour+7, .064f, .53f);
                }
                if (!road && beat == 0)
                    add(Part::Chime, 0, 9, 7, .055f, -.27f);
                return;
            }

            // Title, sunrise and epilogue share the long string counter-line.
            strings(h, dawn || victory ? .117f : .085f, breakTime ? Part::Air : Part::Bow);
            add(Part::Felt, 0, 8, bass, .163f, -.18f);
            add(Part::Felt, .22f, 6, bass+4, .087f, .07f);
            if (rising || victory)
                picking(h, bar, Part::Lute, .086f, -.43f);
            else
            {
                add(Part::Felt, 2, 7, h.middle, .11f, -.44f);
                add(Part::Felt, 4.15f, 6, h.high, .084f, -.32f);
                if (!rest)
                    add(Part::Felt, 6, 5, h.colour, .104f, -.40f);
            }
            const Part solo = victory || (menu && phrase == 4) ? Part::Horn :
                              (rising || dawn) ? Part::Reed : Part::Felt;
            if (!breakTime)
                melody(index, solo, (solo == Part::Felt ? .275f : .178f)*breath, .12f);
            else if (beat%4 != 2)
                add(Part::Reed, beat%2 ? 4.f : .1f, 7, h.high+7, .113f, .17f);
            if (victory || dawn || (rising && beat < 4))
            {
                add(Part::Bow, .08f, 8.25f, h.colour, .069f, .34f);
                add(Part::Felt, 6, 5, h.high+7, .076f, .45f);
            }
            if (beat == 0 || (victory && beat == 4) || (dawn && beat == 2))
            {
                add(Part::Chime, .1f, 11, 7, .087f, -.36f);
                if (victory || dawn) add(Part::Chime, 3, 12, 11, .052f, .44f);
            }
            if (victory && !rest)
            {
                put(Part::Drum, 0, 4, 38, .151f, -.12f);
                put(Part::Drum, 6, 3, 45, .098f, .20f);
                if (beat%2 == 1) put(Part::Drum, 9, 2, 47, .081f, -.19f);
            }
        }

        void reflections(Cue cue, int bar)
        {
            const bool glass = cue == Cue::Relic;
            const int pair = (bar/2)%8;
            constexpr int Root[] = {0,5,3,4,2,5,3,0};
            const int bass = (pair==7 && !glass ? 4 : Root[pair]) - 14;
            const bool answer = bar % 2 == 1;
            const bool quiet = bar%16 >= 12;
            if (!answer)
            {
                add(Part::Bow, 0, 23.75f, bass, .126f, -.16f);
                add(Part::Air, 1, 22, bass+4, .062f, .51f);
                add(Part::Felt, 0, 13, bass, .137f, .08f);
            }
            if (glass)
            {
                add(Part::Air, .08f, 11.65f, answer ? -3 : 0, .074f, -.54f);
                if (pair%2 == 0)
                    add(Part::Air, 3, 9, answer ? 1 : 4, .049f, .32f);
                if (bar%4 == 0)
                    add(Part::Chime, 0, 10, -7, .091f, -.31f);
                if (!quiet)
                {
                    const int turn = int(dice.unit()*3.f);
                    for (int i=0; i<3; ++i)
                    {
                        const int harmonic[] = {14,18,21};
                        const bool strike = dice.unit() > .39f;
                        if (strike)
                            add(Part::Chime, float(4*i)+dice.unit(), 6, bass+harmonic[(turn+i)%3],
                                .038f, dice.signedUnit()*.72f);
                    }
                }
            }
            else if (answer)
                add(Part::Bow, .05f, 10.5f, bass+9, .08f, .42f);

            // Twice as long as the tune over the village. In defeat the high
            // notes disappear into the bass register, with no final tonic.
            if (quiet && pair == 7) return;
            for (auto note : Theme[pair].notes)
            {
                if (note.tick < 0 || (note.tick>=6) != answer) continue;
                if (!glass && note.length == 1) continue;
                const float at = float((note.tick%6)*2);
                const int degree = note.degree - (glass ? 0 : 7);
                add(Part::Felt, at, note.length*1.9f, degree, glass ? .153f : .205f, .09f);
                if (glass && note.length >= 3)
                    add(Part::Chime, at+.21f, note.length*2.8f, degree+7, .078f, .43f);
            }
        }

        static constexpr int SiegeRoots[]={0,5,3,4,2,5,4,0, 0,3,5,4,5,6,4,0};
        void siege(int bar)
        {
            // The pulse, bass and harmony never restart on a threat change.
            // The conductor can open the second band at any point in the bar.
            const int index = bar%16, root = SiegeRoots[index]-14;
            const bool lift = bar%8 >= 4;
            add(Part::Bow, 0, 11.9f, root, .127f, -.2f);
            add(Part::Air, .3f, 11.5f, root+4, .093f, .43f);
            add(Part::Air, .87f, 10.35f, (bar%4 == 2) ? -4 : -3, .069f, -.55f);
            if (bar%2 == 0)
            {
                add(Part::Chime, 0, 19, root+7, .09f, .19f);
                add(Part::Felt, .05f, 11, root, .123f, -.28f);
            }
            if (bar%8 == 0 || bar%8 == 4)
            {
                add(Part::Felt, .1f, 6, -7, .122f, -.15f);
                add(Part::Felt, 6, 6, -3, .115f, .32f);
            }
            if (bar%8 == 1 || bar%8 == 5)
            {
                add(Part::Felt, 0, 4, -2, .134f, -.16f);
                add(Part::Felt, 4, 2, -3, .103f, .24f);
                add(Part::Felt, 6, 6, -5, .097f, .26f);
            }
            put(Part::Drum, 0, 5, 35, .105f, -.08f);
            if (index%4 != 3) put(Part::Drum, 2, 2, 41, .057f, .13f);

            battle = true;
            // Hemiola across the two strong beats, then a missing downstroke.
            constexpr unsigned Strokes[] = {
                0x555, 0x545, 0x599, 0xD51, 0x555, 0x595, 0x755, 0x049
            };
            const unsigned rhythm = Strokes[bar%8];
            for (int i=0; i<12; ++i)
            {
                if ((rhythm & (1u<<i)) == 0) continue;
                const float accent = i%6 == 0 ? .15f : .106f;
                add(Part::Cut, float(i), i%6 == 0 ? 1.65f : .94f, i%4 ? root+4 : root, accent, -.37f);
                add(Part::Cut, float(i)+.07f, 1.4f, i%4 ? root+9 : root+7, .078f, .51f);
                put(Part::Brush, float(i)+.08f, .9f, 60, .056f, .44f);
            }
            if (index < 8 || index >= 12)
                melody(index, Part::Horn, .158f, .12f, 0, .89f);
            else
            {
                add(Part::Horn, .05f, 5, root+7, .145f, .12f);
                add(Part::Horn, 6, 4.9f, root+11, .117f, .17f);
            }
            if (lift) add(Part::Bow, .15f, 10.2f, root+9, .069f, -.59f);
            put(Part::Drum, .08f, 4, 43, .161f, -.21f);
            put(Part::Drum, 6, 4, 37, .203f, .04f);
            put(Part::Drum, 3, 2, 51, .109f, .37f);
            if (bar%8 != 7)
            {
                put(Part::Drum, 8, 2, 47, .106f, -.41f);
                put(Part::Drum, lift ? 10.f : 9.f, 2, 52, .112f, .27f);
            }
            if (bar%4 == 3)
            {
                put(Part::Drum, 10, 1.6f, 51, .125f, -.24f);
                put(Part::Drum, 11, 1.5f, 46, .158f, .15f);
            }
        }

        void prepare(Cue cue, int bar, int region=0)
        {
            constexpr float Tempo[Count] = {55,77,62,44,88,88,65,73,41};
            constexpr int Phrases[8] = {0,8,16,8,0,16,0,8};
            const bool fight = cue == Cue::Night || cue == Cue::Combat;
            const int phrase = (bar/8)%8;
            // Dawn lasts six bars in play. Bring forward the two-bar cadence
            // so the village theme is home on D before control returns to it.
            constexpr int Sunrise[8] = {0,1,2,3,6,7,15,15};
            const int index = cue==Cue::Dawn && bar<8 ? Sunrise[bar] : Phrases[phrase] + bar%8;
            const float rubato = fight ? 1.f : (bar%8 == 7 ? 1.046f : 1.f) + .009f*dice.signedUnit();
            frames = int(Rate*120.f*rubato/Tempo[int(cue)]);
            tick = frames/12.f;
            count = 0;
            minor = fight || cue == Cue::Relic || cue == Cue::Defeat;
            battle = false;
            if (fight) siege(bar);
            else if (minor) reflections(cue, bar);
            else daylight(cue, index, bar);
            // Only the live ensemble answers the landscape. Leave recorded
            // masters untouched. The same response survives the first dawn.
            if (region && (fight || cue==Cue::Dawn))
            {
                const int root=fight ? SiegeRoots[bar%16]-7 : Changes[index].bass-7;
                battle=false;
                if (region==1 && bar%2==0)
                {
                    add(Part::Chime,2.1f,8.f,root+11,.046f,-.42f);
                    add(Part::Chime,8.f,7.f,root+7,.039f,.38f);
                }
                else if (region==2)
                {
                    add(Part::Lute,3.08f,2.8f,root+4,.079f,-.34f);
                    add(Part::Lute,8.04f,3.6f,root,.084f,-.32f);
                    put(Part::Brush,10.f,1.4f,58,.042f,.43f);
                }
                else if (region==3 && bar%4!=3)
                {
                    add(Part::Pizz,1.9f,2.7f,root,.071f,-.12f);
                    add(Part::Pizz,5.2f,3.9f,root+4,.062f,.22f);
                    add(Part::Reed,6.1f,5.1f,root+7,.044f,.39f);
                }
            }
            std::sort(notes.begin(), notes.begin()+count, [](const Event& a, const Event& b) { return a.start < b.start; });
        }
    };
}
