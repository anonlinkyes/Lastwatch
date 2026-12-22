#pragma once

#include <vector>

namespace Watch
{
    // Coordinates are in metres. Rotations use Unreal's yaw, pitch, roll in degrees.
    struct Piece
    {
        int kind;
        float x, y, z, sx, sy, sz;
        unsigned rgb;
        float yaw, pitch, roll;
        bool glow;
    };

    struct Brush
    {
        std::vector<Piece> pieces;

        void box(float x, float y, float z, float sx, float sy, float sz, unsigned rgb,
                 float yaw = 0, float pitch = 0, float roll = 0, bool glow = false)
        {
            pieces.push_back({0,x,y,z,sx,sy,sz,rgb,yaw,pitch,roll,glow});
        }
        void cone(float x, float y, float z, float sx, float sy, float sz, unsigned rgb,
                  float yaw = 0, float pitch = 0, float roll = 0, bool glow = false)
        {
            pieces.push_back({1,x,y,z,sx,sy,sz,rgb,yaw,pitch,roll,glow});
        }
        void ball(float x, float y, float z, float sx, float sy, float sz, unsigned rgb,
                  float yaw = 0, float pitch = 0, float roll = 0, bool glow = false)
        {
            pieces.push_back({2,x,y,z,sx,sy,sz,rgb,yaw,pitch,roll,glow});
        }
        void tube(float x, float y, float z, float sx, float sy, float sz, unsigned rgb,
                  float yaw = 0, float pitch = 0, float roll = 0, bool glow = false)
        {
            pieces.push_back({3,x,y,z,sx,sy,sz,rgb,yaw,pitch,roll,glow});
        }
    };
}
