#pragma once

#include "ArtTypes.h"
#include <cmath>

namespace Watch
{
namespace Gatecraft
{
    constexpr unsigned Basalt = 0x302b43, Slate = 0x514862, Ash = 0x796b74;
    constexpr unsigned Brass = 0xc68e51, Oil = 0x293345, Bronze = 0x825039;
    constexpr unsigned Ice = 0x70f2e6, Verdigris = 0x257880, Ember = 0xffac4c;
    constexpr float Rad = .01745329252f;

    // A stroke in the plane of the gate. A small overlap seals the mitres
    // between successive glyph strokes viewed at an oblique angle.
    inline void stroke(Brush& b, float x, float y, float z, float toY, float toZ,
                       float width, unsigned color, bool glow = false)
    {
        const float dy = toY - y, dz = toZ - z;
        b.box(x, (y + toY) * .5f, (z + toZ) * .5f, .047f, width,
              std::sqrt(dy * dy + dz * dz) + .29f * width, color,
              0, 0, std::atan2(dy, dz) / Rad, glow);
    }

    // Three related marks appear on both the human ward lamps and the older stones.
    inline void mark(Brush& b, float x, float y, float z, float size, int form, unsigned color)
    {
        const float w = size * .075f;
        stroke(b, x, y, z - .58f * size, y, z + .55f * size, w, color, true);
        for (int side : {-1, 1})
        {
            const float tip = y + side * .31f * size;
            stroke(b, x, y, z + .12f * size, tip, z + (form == 1 ? -.14f : .43f) * size, w, color, true);
            if (form != 1)
                stroke(b, x, y, z - .42f * size, tip, z - .11f * size, w, color, true);
            if (form == 2)
                stroke(b, x, tip, z - .11f * size, tip, z + .43f * size, w, color, true);
        }
    }

    inline void standingStone(Brush& b, float x, float y, float h, float s)
    {
        const float w = h * .245f;
        b.box(x, y, .48f * h, w * .82f, w, h * .96f, Basalt);
        for (int i = 0; i < 6; ++i)
        {
            const float k = .99f - .031f * i;
            b.box(x, y, (i + .53f) * h * .148f, w * k, w * 1.13f * k,
                  h * .142f, i % 3 == 0 ? Ash : Slate, 3.f * s * (i % 2));
        }
        b.box(x, y, .055f * h, w * 1.42f, w * 1.51f, h * .11f, Basalt);
        b.box(x, y, .122f * h, w * 1.23f, w * 1.35f, h * .036f, Ash);
        for (int side : {-1, 1})
        {
            const float edge = y + w * .43f * side;
            b.box(x - w * .436f, edge, h * .50f, .23f, .12f, .64f * h, Bronze);
            b.box(x - w * .457f, edge, h * .50f, .23f, .054f, .54f * h, Brass);
            b.box(x, edge, h * .934f, w * .51f, w * .28f, .23f * h, Slate, 0, 0, 16.f * side);
        }
        b.box(x - w * .505f, y, .501f * h, .15f, w * .69f, h * .54f, Basalt);
        for (int i = 0; i < 3; ++i)
            mark(b, x - w * .505f - .1f, y, h * (.33f + .174f * i), w * .45f, i, Ice);
        for (float t : {.19f, .815f, .865f})
        {
            b.box(x, y, t * h, w * 1.11f, w * 1.20f, h * .035f, Basalt);
            b.box(x, y, t * h, w * 1.125f, w * 1.21f, h * .012f, Brass);
        }
        b.box(x, y, h * .99f, w * .73f, w * .65f, w * .65f, Basalt, 0, 0, 45);
        b.box(x - w * .41f, y, h * .99f, .18f, w * .43f, w * .43f, Verdigris, 0, 0, 45);
        b.box(x - w * .47f, y, h * .99f, .13f, w * .24f, w * .24f, Ice, 0, 0, 45, true);
        b.cone(x, y, h * 1.19f, w * .39f, w * .32f, h * .21f, Slate, 0, 3, 6 * s);
    }

    inline void lamp(Brush& b, float y, float s)
    {
        constexpr float x = 31.697f;
        // Stepped masonry, brackets and the iron cage around the light.
        for (int i = 0; i < 3; ++i)
        {
            const float w = 1.62f - .145f * i;
            b.box(x, y, .112f + .202f * i, w, w, .183f, i == 1 ? Ash : Slate);
        }
        for (float z : {.89f, 1.37f, 1.68f, 2.42f, 3.876f, 4.28f})
        {
            const float w = z < 1.5f ? 1.25f : .768f;
            b.box(x, y, z, w, w, .104f, Oil);
            b.box(x, y, z + .033f, w + .018f, w + .018f, .031f, Brass);
        }
        for (int side : {-1, 1})
        {
            const float dir = float(side);
            b.box(x - .349f, y + .272f * dir, 2.89f, .087f, .058f, 2.84f, Bronze);
            b.box(30.901f, y + .177f * dir, 3.25f, .053f, .045f, .662f, Oil);
            b.box(31.287f, y + .191f * dir, 3.25f, .053f, .046f, .662f, Brass);
            b.box(31.57f, y + .577f * dir, 4.25f, .24f, .91f, .129f, Bronze, 0, 0, -25.f * dir);
            b.box(31.60f, y + .652f * dir, 4.52f, .51f, .57f, .126f, Brass, 0, 0, -14.f * dir);
            b.box(31.60f, y + .862f * dir, 4.665f, .27f, .156f, .389f, Oil, 0, 0, 17.f * dir);
            b.box(31.04f, y + .461f * dir, 1.034f, .084f, .111f, .73f, Basalt);
        }
        b.box(30.888f, y, 3.252f, .045f, .393f, .042f, Bronze);
        b.cone(31.1f, y, 3.727f, .775f, .775f, .366f, Oil);
        b.tube(31.1f, y, 3.565f, .75f, .75f, .059f, Brass);
        b.tube(31.1f, y, 2.921f, .599f, .599f, .084f, Bronze);
        b.cone(31.1f, y, 2.774f, .508f, .508f, .296f, Oil, 0, 180);
        b.ball(31.1f, y, 2.623f, .12f, .12f, .18f, Brass);
        b.box(31.041f, y, 1.048f, .12f, .756f, .636f, Oil);
        mark(b, 30.971f, y, 1.047f, .475f, 0, Ember);
        b.tube(x, y, 5.662f, .12f, .12f, .78f, Bronze);
        b.ball(x, y, 5.679f, .29f, .29f, .294f, Brass);
        b.cone(x, y, 6.052f, .171f, .171f, .54f, Brass);
        // A short, forked red pennant hangs clear of the firing lane.
        const float banner = y + .701f * s;
        b.box(x, banner, 4.01f, .13f, 1.03f, .123f, Bronze);
        b.box(x, banner + s * .096f, 3.353f, .067f, .578f, 1.249f, 0xa33d31);
        for (int i : {-1, 1})
            b.box(x, banner + s * .096f + i * .142f, 2.728f, .064f, .273f, .30f, 0xa33d31, 0, 0, i * 19.f);
        mark(b, x - .058f, banner + s * .096f, 3.45f, .58f, 1, 0xffce72);
    }
}

inline void portalStonework(Brush& b)
{
    using namespace Gatecraft;
    for (int side : {-1, 1})
    {
        const float s = float(side);
        lamp(b, 3 * s, s);
        lamp(b, 9 * s, s);
        standingStone(b, 42.53f, 8.55f * s, 6.35f, s);
        standingStone(b, 40.12f, 10.38f * s, 4.52f, s);
        for (int i = 0; i < 7; ++i)
        {
            const float t = float(i) / 6.f;
            b.box(42.38f - t * 2.2f, s * (8.81f + 1.57f * t), 5.6f - 1.65f * t - .55f * std::sin(t * 3.14159f),
                  .168f, .226f, .224f, i % 2 == 0 ? Brass : Oil, 0, 0, 45);
        }
    }
    // A second course of broken voussoirs, crowned by the paired blades.
    for (int i = -7; i <= 7; ++i)
    {
        const float angle = i * 11.25f;
        const float s = std::sin(angle * Rad), c = std::cos(angle * Rad);
        const float h = .74f + .16f * std::cos(i * 2.54f);
        b.box(45.06f, 8.89f * s, .922f + 8.89f * c, 1.506f, 1.637f, h, Slate, 0, 0, angle);
        b.box(44.23f, 8.89f * s, .922f + 8.89f * c, .216f, 1.321f, h * .63f, Basalt, 0, 0, angle);
        b.box(44.09f, 8.89f * s, .922f + 8.89f * c, .10f, .816f, .091f, Brass, 0, 0, angle);
        if (i % 3 == 0 || std::abs(i) == 1)
        {
            const float length = std::abs(i) == 1 ? 3.76f : 1.77f;
            const float radius = 9.14f + length * .46f;
            b.box(45, radius * s, .922f + radius * c, .97f, .62f, length, Basalt, 0, 0, angle);
            b.box(44.48f, radius * s, .922f + radius * c, .14f, .207f, length * .79f, Verdigris, 0, 0, angle);
            b.box(44.375f, radius * s, .922f + radius * c, .077f, .077f, length * .68f, Ice, 0, 0, angle, true);
            const float tip = radius + length * .49f;
            b.box(45, tip * s, .922f + tip * c, .85f, .52f, .52f, Slate, 0, 0, angle + 45);
        }
    }
}

// Local coordinates about the spring line of the stone arch. Depth increases
// into the other world. Keep the edges of the tear ahead of the currents.
inline void portalVeil(Brush& b)
{
    using namespace Gatecraft;
    b.ball(.69f, 0, 0, 1.04f, 15.40f, 15.40f, 0x132b59, 0, 0, 0, true);
    for (int side : {-1, 1})
    {
        const float s = float(side);
        // Cold striations curl behind the central split, like an aurora.
        for (int strand = 0; strand < 6; ++strand)
        {
            float y = s * (7.06f - .684f * strand);
            float z = -.91f;
            for (int j = 1; j <= 13; ++j)
            {
                const float t = float(j) / 13.f;
                const float a = t * (1.43f + .105f * std::sin(strand * 1.3f));
                const float bend = std::sin(6.7f * t + strand * .83f + s);
                const float ny = s * ((7.06f - .684f * strand) * std::cos(a) + .28f * bend);
                const float nz = -.91f + (7.85f - .58f * strand) * std::sin(a) + .16f * bend;
                if ((strand * 3 + j + side) % 7 != 0)
                {
                    const float w = (.061f + .143f * (1.f - t)) * (1.f + .34f * bend);
                    stroke(b, -.055f * strand, y, z, ny, nz, w,
                           strand % 3 == 0 ? 0x218eb9 : 0x244e87, true);
                }
                y = ny;
                z = nz;
            }
        }
        // Fractures in the stone throw short, uneven forks toward the centre.
        for (int i = 0; i < 4; ++i)
        {
            const float a = .29f + i * .33f;
            float y = s * 7.33f * std::cos(a);
            float z = 7.33f * std::sin(a);
            for (int j = 1; j <= 4; ++j)
            {
                const float r = 7.33f - j * .69f;
                const float da = a + .079f * std::sin(i * 3.1f + j * 2.5f + s);
                const float ny = s * r * std::cos(da), nz = r * std::sin(da);
                stroke(b, -.32f, y, z, ny, nz, .121f - .021f * j, j == 1 ? Ice : 0x388dbb, true);
                y = ny;
                z = nz;
            }
        }
    }
    // A crooked, nearly black slit, cut into facets rather than a circular disc.
    constexpr int count = 27;
    float lastLeft = -.63f, lastRight = .24f, lastZ = -1.04f;
    for (int i = 1; i <= count; ++i)
    {
        const float t = float(i) / count;
        const float z = -1.04f + 7.38f * t;
        const float axis = .41f * std::sin(5.1f * t - .47f) + .191f * std::sin(14.f * t);
        const float radius = .102f + 1.365f * std::sin(t * 3.14159f) + .21f * (1.f - t);
        const float left = axis - radius * (1.f + .142f * std::sin(i * 1.81f));
        const float right = axis + radius * (1.f + .095f * std::cos(i * 2.1f));
        b.box(-.51f, (left + right + lastLeft + lastRight) * .25f, (z + lastZ) * .5f,
              .202f, .5f * (right - left + lastRight - lastLeft), z - lastZ + .021f, 0x06071a);
        for (int side : {-1, 1})
        {
            const float y = side < 0 ? left : right;
            const float prev = side < 0 ? lastLeft : lastRight;
            stroke(b, -.421f, prev, lastZ, y, z, .71f + .20f * std::sin(i * .87f), 0x1c6c85, true);
            stroke(b, -.668f, prev, lastZ, y, z, .217f, 0x219da8, true);
            stroke(b, -.728f, prev, lastZ, y, z, .088f, Ice, true);
            if ((i + side) % 6 == 0)
            {
                stroke(b, -.453f, y, z, y + side * .62f, z + .47f, .078f, 0x57dad5, true);
                stroke(b, -.453f, y + side * .62f, z + .47f, y + side * 1.63f, z + .68f,
                       .053f, 0x398cbe, true);
            }
        }
        lastLeft = left;
        lastRight = right;
        lastZ = z;
    }
}

} // namespace Watch
