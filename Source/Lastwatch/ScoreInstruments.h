#pragma once

#include "ScoreArrangement.h"
#include <cmath>

namespace Watch::Score::Music
{
    constexpr double Tau = 6.2831853071795864769;
    inline float pole(float seconds) { return std::exp(-1.f / (Rate * seconds)); }

    struct Stereo
    {
        float left = 0, right = 0;
        Stereo scaled(float gain) const { return {left*gain,right*gain}; }
        Stereo operator+(Stereo b) const { return {left+b.left,right+b.right}; }
    };

    // Spectral envelopes for a little reed pipe, a warm bow section, stopped
    // horns, breath and short bows. All partials fit under Nyquist across the
    // written range. Only constructed once per score stream.
    struct Timbres
    {
        static constexpr int Size = 2048;
        enum Colour { Sine, Air, Reed, Bow, Horn, Cut, Total };
        float table[Total][Size+1]{};
        Timbres()
        {
            constexpr float Amplitude[Total][14] = {
                {1.f},
                {.94f,.24f,.11f,.065f,.044f,.012f,.018f},
                {.98f,.34f,.23f,.078f,.061f,.03f,.024f,.011f,.017f,.008f},
                {.70f,.48f,.38f,.23f,.16f,.19f,.065f,.085f,.079f,.055f,.066f,.028f,.017f,.026f},
                {.75f,.67f,.31f,.23f,.106f,.074f,.04f,.029f,.02f,.012f,.008f},
                {.62f,.57f,.37f,.28f,.165f,.12f,.114f,.092f,.048f,.051f,.057f,.052f,.049f,.041f}
            };
            // Chebyshev recurrence for sin(n w).
            for (int i=0; i<Size; ++i)
            {
                const double phase = Tau*i/Size;
                const double twice = 2.*std::cos(phase);
                double harmonic = std::sin(phase), previous = 0;
                for (int h=0; h<14; ++h)
                {
                    for (int c=0; c<Total; ++c) table[c][i] += float(harmonic)*Amplitude[c][h];
                    const double next = twice*harmonic - previous;
                    previous = harmonic;
                    harmonic = next;
                }
            }
            for (auto& row:table) row[Size] = row[0];
        }

        float read(Colour c, float& phase, float step) const
        {
            const int i = int(phase);
            const float result = table[c][i] + (phase-i)*(table[c][i+1]-table[c][i]);
            phase += step;
            if (phase >= Size) phase -= Size;
            return result;
        }
    };

    // A pair of conjugate poles. Double precision keeps cents and decay times
    // accurate down to the lowest strings even at a 48 kHz sampling rate.
    struct Mode
    {
        double last = 0, past = 0, a = 0, b = 0;

        void tune(double hz, double amplitude, double life, double phase)
        {
            const double phaseStep = Tau*hz/Rate;
            const double damping = std::exp(-1./(life*Rate));
            a = 2.*damping*std::cos(phaseStep);
            b = damping*damping;
            last = amplitude*std::sin(phase);
            past = amplitude*std::sin(phase-phaseStep)/damping;
        }
        double tick()
        {
            const double next = a*last - b*past;
            past = last;
            last = next;
            return next;
        }
    };

    struct Voice
    {
        Mode modes[17];
        int modeCount = 0;
        Part instrument = Part::Felt;
        bool battle = false;
        int age = 0, hold = 0, stop = 0;
        float attack = 0, release = 0, left = 0, right = 0;
        Dice noise;
        Timbres::Colour colour = Timbres::Sine;
        float phase[4]{};
        float step = 0, beating = 0, vibrato = 0, depth = 0;
        float noiseLow = 0, noiseBody = 0, hiss = 0, impulse = 0, absorb = 0;
        float energy = 1, decay = 1;

        void mode(float hz, float level, float life, float shift = 0)
        {
            if (modeCount < 17 && hz < Rate*.45f)
                modes[modeCount++].tune(hz, level, life, shift);
        }

        void wire(float hz, Dice& dice)
        {
            const bool felt = instrument == Part::Felt, bass = instrument == Part::Pizz;
            const float contact = bass ? .26f : felt ? .128f : .174f + .025f*dice.signedUnit();
            const float stiffness = bass ? .00015f : felt ? .00018f : .000048f;
            const float life = bass ? .31f : felt ? .94f : .52f;
            const float brightness = 1.f + dice.signedUnit()*.13f;
            const float course = 1.f + (felt ? .00128f : .00365f) * (1.f+.27f*dice.signedUnit());
            for (int i=1; i<=12; ++i)
            {
                const float freq = hz*i*std::sqrt(1.f+stiffness*(i*i-1));
                const float weight = std::sin(float(Tau)*.5f*i*contact)/std::sin(float(Tau)*.5f*contact);
                const float falloff = 1.f + (i-1) * (felt ? 1.58f : .82f) / brightness;
                const float amp = weight / (i * falloff);
                const float sustain = life / (1.f + .105f*(i-1) + .00018f*freq);
                const bool pair = !bass && i<=3;
                mode(freq, amp*(pair ? .61f : 1.f), sustain, .08f*i);
                if (pair) mode(freq*course, amp*.39f, sustain*.87f, -.067f*i);
            }
            mode(bass ? 91.f : 182.f, .148f, .039f);
            mode(felt ? 441.f : 503.f, .075f, .023f);
        }

        void start(const Event& event, Dice& dice)
        {
            instrument = event.part;
            battle = event.battle;
            age = 0;
            modeCount = 0;
            hold = event.hold;
            noise.state = dice.state;
            const float hz = 440.f*std::exp2(float(event.pitch-69)/12.f)*(1.f+.00075f*dice.signedUnit());
            step = (float(Timbres::Size)/Rate)*hz;
            beating = .00215f + .0007f*dice.signedUnit();
            vibrato = (float(Timbres::Size)/Rate)*(5.2f + .61f*dice.signedUnit());
            for (float& angle:phase) angle = dice.unit()*Timbres::Size;
            depth = .0031f;
            hiss = 0;
            noiseLow = noiseBody = 0;
            energy = 1.f;
            decay = 1.f;
            float rise = .006f, tail = .15f, knock = .012f;
            float gain = event.level;
            switch (instrument)
            {
                case Part::Pizz:
                case Part::Felt:
                case Part::Lute:
                    wire(hz, dice);
                    if (instrument == Part::Felt)
                    {
                        rise = .0045f;
                        tail = .34f;
                        hiss = .074f;
                    }
                    else
                    {
                        rise = .0024f;
                        tail = .084f;
                        hiss = instrument == Part::Pizz ? .061f : .19f;
                    }
                    break;
                case Part::Chime:
                {
                    constexpr float Ratios[] = {.5f,1.f,1.002f,1.501f,2.006f,2.684f,3.015f,4.19f,5.42f,6.34f};
                    constexpr float Levels[] = {.13f,.62f,.28f,.061f,.42f,.12f,.18f,.096f,.082f,.048f};
                    for (int i=0; i<10; ++i)
                        mode(hz*Ratios[i], Levels[i], 1.92f/(1.f+.10f*Ratios[i]*Ratios[i]), .31f*i);
                    rise = .0039f;
                    tail = 2.2f;
                    hiss = .056f;
                    break;
                }
                case Part::Air:
                    colour = Timbres::Air;
                    rise = .46f;
                    tail = .96f;
                    depth = .0014f;
                    beating = .0049f;
                    vibrato *= .29f;
                    break;
                case Part::Reed:
                    colour = Timbres::Reed;
                    rise = .043f;
                    tail = .109f;
                    depth = .0047f;
                    beating = .00194f;
                    hiss = .21f;
                    knock = .039f;
                    break;
                case Part::Bow:
                    colour = Timbres::Bow;
                    rise = .241f;
                    tail = .51f;
                    depth = .0037f;
                    beating = .00415f;
                    hiss = .128f;
                    knock = .142f;
                    break;
                case Part::Horn:
                    colour = Timbres::Horn;
                    rise = .081f;
                    tail = .17f;
                    hiss = .051f;
                    knock = .041f;
                    break;
                case Part::Cut:
                    colour = Timbres::Cut;
                    rise = .015f;
                    tail = .062f;
                    hiss = .41f;
                    gain *= 1.25f;
                    decay = pole(.083f);
                    break;
                case Part::Drum:
                    mode(hz*1.53f, .49f, .143f);
                    mode(hz*1.96f, .256f, .097f);
                    mode(hz*2.58f, .21f, .072f);
                    mode(hz*3.91f, .14f, .037f);
                    mode(hz*5.86f, .11f, .022f);
                    rise = .0019f;
                    tail = .094f;
                    phase[0] = 0;
                    hiss = .67f;
                    knock = .017f;
                    decay = pole(.18f);
                    break;
                case Part::Brush:
                    rise = .006f;
                    tail = .041f;
                    decay = pole(.036f);
                    break;
            }
            const float seat = std::clamp(event.pan*1.34f,-.93f,.93f);
            left = gain * std::sqrt(.5f-.5f*seat);
            right = gain * std::sqrt(.5f+.5f*seat);
            attack = 1.f/std::min(float(hold)*.74f, rise*Rate);
            release = 1.f/(tail*Rate);
            stop = hold + int(tail*Rate);
            impulse = 1.f;
            absorb = pole(knock);
        }

        float sample(const Timbres& timbres)
        {
            const float white = noise.signedUnit();
            noiseLow += .18f*(white-noiseLow);
            noiseBody += .63f*(white-noiseBody);
            const float fibre = noiseBody-noiseLow;
            const float contact = hiss*impulse;
            if (impulse > .0000001f) impulse *= absorb;
            float value;
            if (instrument == Part::Brush)
                value = (white-noiseBody+.41f*fibre)*energy;
            else if (modeCount)
            {
                double modesOut = 0;
                for (int i=0; i<modeCount; ++i) modesOut += modes[i].tick();
                value = float(modesOut) + contact*(.4f*fibre+noiseLow);
                if (instrument == Part::Drum)
                    value += energy*timbres.read(Timbres::Sine, phase[0], step*(1.f+.75f*impulse));
            }
            else
            {
                const float sway = timbres.read(Timbres::Sine,phase[3],vibrato);
                const float shape = std::min(age*(1.f/(Rate*.345f)),1.f);
                const float change = depth*sway*shape;
                const float pitch = step*(1.f + change - impulse*.0084f);
                const float core = timbres.read(colour, phase[0], pitch);
                const float light = timbres.read(colour, phase[1], step*(1.f+beating-change*.51f));
                const float dark = timbres.read(colour, phase[2], step*(1.f-beating+.37f*change));
                const bool single = instrument == Part::Reed;
                const float tone = single ? core*.89f+(light+dark)*.12f : core*.65f+(light+dark)*.55f;
                const float breath = (single ? .083f : .019f) + contact;
                value = energy*(tone*(1.f+.045f*sway)+fibre*breath);
            }
            energy *= decay;
            float envelope = std::min(1.f,age*attack);
            if (age > hold) envelope = (stop-age)*release;
            ++age;
            return value*(envelope*envelope*(3.f-2.f*envelope));
        }
    };

    // A short stereo early reflection and an eight-path, low-passed
    // scattering network. The room belongs to the mix, so sustained tails
    // hang over a change of scene instead of ending with the last note.
    class Room
    {
        float lines[8][4096]{};
        int pos[8]{};
        float air[8]{};
        float bassL = 0, bassR = 0;
        Stereo history[2048]{};
        int head = 0;
    public:
        Stereo send(Stereo in)
        {
            constexpr int Lengths[] = {1663,2017,2281,2591,2819,3187,3541,4001};
            bassL += .017f*(in.left-bassL);
            bassR += .017f*(in.right-bassR);
            const Stereo wet = {in.left-bassL,in.right-bassR};
            history[head] = wet;
            const Stereo near = history[(head-817)&2047];
            const Stereo far = history[(head-1487)&2047];
            head = (head+1)&2047;
            float sum = 0;
            for (int i=0; i<8; ++i)
            {
                air[i] += .34f*(lines[i][pos[i]]-air[i]);
                sum += air[i];
            }
            const float injection[] = {near.left,-near.right,far.left,-far.right,
                                       near.right,far.right,-near.left,-far.left};
            for (int i=0; i<8; ++i)
            {
                lines[i][pos[i]] = .74f*(sum*.25f-air[i]) + .28f*injection[i];
                if (++pos[i] >= Lengths[i]) pos[i] = 0;
            }
            // Opposing wall reflections broaden the acoustic section while
            // the centre and bass remain stable when folded down to mono.
            const float sides=.073f*(near.left+near.right-far.left-far.right);
            return {.116f*near.right+.07f*far.left + sides + .31f*(air[0]+air[1]-air[3]+air[7]),
                    .108f*near.left+.073f*far.right - sides + .31f*(air[2]-air[4]+air[5]+air[6])};
        }
    };
}
