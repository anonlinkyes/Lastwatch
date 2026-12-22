#pragma once

// Mercy only. The market survives in the autumn valley, on the high ground
// above the flood line. Shared by the street builder and match simulation.
// Distances are in metres. Local +X faces the street. Apply scale, then yaw
// in degrees and finally the world translation. Do not reorder the trades.
namespace Watch::Market
{
    enum Trade : int
    {
        Grain, Mail, Fuel, Wireless, Tailor, Landing, Forge, Infirmary, Guard,
        Gunsmith, Salvage, Herbarium, Bakery, Kiln, Cooper, Powder,
        Chapel, School, Bank, Survey, Inn, Clockmaker, Relics,
        Saddler, Bathhouse, Council, Count,
        Kitchen, Carpenter, Wheelwright, Canteen, Smokehouse
    };
    struct Lot
    {
        Trade Sign;
        const char* Name;
        float X,Y,Yaw,Scale;
        // The interaction focus rests on the work surface. Stand in front
        // of it, not at the marker itself. All three coordinates are local.
        float DeskX=-1.51f, DeskY=0.f, DeskZ=1.31f;
    };
    inline constexpr float Floor=.324f, Step=.233f;
    inline constexpr float DoorX=2.05f, DoorY=-.974f, DoorHalf=.72f;
    inline constexpr float OuterX=2.09f, OuterY=2.54f;
    inline constexpr float InnerX=1.93f, InnerY=2.42f;
    inline constexpr float RearLimit=-1.18f, LeftLimit=-1.96f, RightLimit=1.62f;

    inline constexpr Lot Lots[Count]={
        {Grain,      "Granary",       -25.1f,  -5.046f,   9.f,1.f},
        {Mail,       "Post office",   -25.4f,   4.716f,  -5.f,1.07f},
        {Fuel,       "Fuel depot",     12.046f,-16.443f, 94.f,1.f},
        {Wireless,   "Radio room",     22.337f,-16.627f, 99.f,1.056f},
        {Tailor,     "Tailor",          2.628f, 16.425f,-83.f,.993f},
        {Landing,    "Fish market",    22.86f,  16.614f,-100.f,1.074f},
        {Forge,      "Blacksmith",     -7.5f,  -16.4f,  88.f,.93f},
        {Infirmary,  "Infirmary",     -16.2f,   16.6f, -94.f,1.02f},
        {Guard,      "Guardhouse",    -25.4f,  -13.04f, 24.f,.94f},
        // Kiln Row. A dog-leg leaves the wind pump and its trough clear.
        {Gunsmith,   "Gunsmith",      -19.6f,  -25.7f,  87.f,1.04f},
        {Salvage,    "Scrap exchange",-12.3f,  -25.4f,  92.f,.98f},
        {Herbarium,  "Apothecary",     -5.1f,  -25.9f,  94.f,1.08f},
        {Bakery,     "Bakehouse",       2.1f,  -25.6f,  89.f,1.01f},
        {Kiln,       "Pottery",         9.3f,  -25.8f,  86.f,.97f},
        {Cooper,     "Cooper",         16.5f,  -26.2f,  94.f,1.02f},
        {Powder,     "Powder store",   24.7f,  -25.9f,  93.f,1.05f},
        // Bell Terrace, sheltered from the south wind.
        {Chapel,     "Chapel",        -19.6f,   25.8f, -88.f,1.09f},
        {School,     "Schoolhouse",   -12.1f,   25.6f, -92.f,1.01f},
        {Bank,       "Bank",           -4.6f,   25.5f, -87.f,1.04f},
        {Survey,     "Map room",        2.9f,   25.8f, -94.f,.98f},
        {Inn,        "Ferryman's Inn", 10.4f,   26.1f, -89.f,1.11f},
        {Clockmaker, "Clockmaker",     18.f,    25.9f, -93.f,.99f},
        {Relics,     "Relic archive",  25.4f,   25.7f, -87.f,1.06f},
        // Old yards across from the bell.
        {Saddler,    "Saddler",       -34.f,   -10.9f,   4.f,1.04f},
        {Bathhouse,  "Bathhouse",     -34.4f,    -.1f,  -3.f,1.06f},
        {Council,    "Council hall",  -34.f,    10.5f,  -5.f,1.09f}
    };
    // Open street counters. Their backs are occupied by workbenches.
    inline constexpr Lot Stalls[]={
        {Kitchen,    "Kitchen",          2.88f,-15.37f, 90.f,1.f,2.2f,0.f,1.16f},
        {Carpenter,  "Carpenter",       12.063f,15.829f,-96.f,1.f,2.2f,0.f,1.16f},
        {Wheelwright,"Wheelwright",    -16.1f, -15.5f,  93.f,1.f,2.2f,0.f,1.16f},
        {Canteen,    "Canteen",         -9.5f,  15.6f, -87.f,1.f,2.2f,0.f,1.16f},
        {Smokehouse, "Smokehouse",     -25.6f,  12.86f,-18.f,1.f,2.2f,0.f,1.16f}
    };
}
