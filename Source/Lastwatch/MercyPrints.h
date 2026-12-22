#pragma once
#include "MarketLots.h"

// Layout shared by MaterialLab and the town layout. Keep the
// order stable unless the pair of MercyPaper textures is regenerated.
namespace Watch::PrintShop
{
    enum Print { Lesson, Survey, Council, Orbits, Register, Hem, Letter, Oven,
                 Wireless, Ferry, Starwort, Clock, Landing, Warning, Baths, Forge, Count };
    static_assert(Count==16);
    inline constexpr int Across=4, Size=1024, Trim=12;
    enum class Mount { Panel, Pin, Cloth, Plate, Inset, Dial };
    struct Piece
    {
        Market::Trade Shop;
        Print Tile;
        float X,Y,Z,Width,Height; // Centre of the printed face in lot space
        Mount Base;
        int Top=Trim, Bottom=Size-Trim;
    };
    // Backing blocks and their UVs must move together. The wireless has
    // two plates on the same tile. The glass sits on the set itself.
    inline constexpr Piece Prints[]={
        {Market::School,Lesson,-1.843f,0,1.876f,1.559f,1.029f,Mount::Panel},
        {Market::Survey,Survey,-1.843f,0,1.876f,1.559f,1.029f,Mount::Panel},
        {Market::Council,Council,-1.843f,0,1.876f,1.559f,1.029f,Mount::Panel},
        {Market::Relics,Orbits,-1.817f,.009f,1.886f,1.173f,1.106f,Mount::Panel},
        {Market::Chapel,Register,-1.854f,-.789f,1.923f,.742f,.941f,Mount::Pin},
        {Market::Tailor,Hem,-1.869f,-.46f,1.989f,.864f,.878f,Mount::Cloth},
        {Market::Mail,Letter,-1.447f,-.327f,1.902f,.456f,.604f,Mount::Pin},
        {Market::Bakery,Oven,-1.855f,.097f,1.943f,1.269f,.915f,Mount::Panel},
        {Market::Wireless,Wireless,-1.861f,.01f,2.085f,.888f,.565f,Mount::Panel,Trim,740},
        {Market::Wireless,Wireless,-1.261f,-.303f,1.547f,.301f,.113f,Mount::Inset,787,992},
        {Market::Inn,Ferry,-1.853f,-1.013f,1.889f,.633f,.903f,Mount::Panel},
        {Market::Herbarium,Starwort,-1.858f,-1.166f,1.884f,.598f,.826f,Mount::Pin},
        {Market::Clockmaker,Clock,-1.486f,0,2.046f,.626f,.626f,Mount::Dial},
        {Market::Landing,Landing,-1.864f,-1.094f,1.865f,.571f,.739f,Mount::Panel},
        {Market::Powder,Warning,-1.303f,0,1.541f,.639f,.529f,Mount::Inset},
        {Market::Bathhouse,Baths,-1.904f,0,1.756f,1.31f,1.314f,Mount::Plate},
        {Market::Forge,Forge,-1.865f,.526f,2.056f,.815f,.681f,Mount::Pin}
    };
}
