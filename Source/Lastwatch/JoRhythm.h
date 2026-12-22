#pragma once

// Time from the start of Jo's gesture to each spoon contact in seconds.
// The third stroke is held open before the short closing tap.
namespace Watch::JoRhythm
{
    inline constexpr float Tap[4]={.006f,.167f,.388f,.871f};
    inline constexpr int Held=2;
    inline constexpr float Repeat=1.41f;
}
