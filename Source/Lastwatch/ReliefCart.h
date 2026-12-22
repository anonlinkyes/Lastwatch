#pragma once
#include "ArtTypes.h"
#include <cmath>

// Loaded at Mercy, towed behind the last wagon. The axle and bed follow
// local Y, so a watcher approaching along +X can see the dispatch plate.
namespace Watch::ReliefCart
{
    constexpr unsigned Pitch=0x44352a, Oak=0x895734, Pine=0xb98b59, Iron=0x343742;
    constexpr unsigned Brass=0xdea253, Red=0xa44032, White=0xede0bd, Ink=0x343033;
    constexpr unsigned Blue=0x255e65, Sky=0x377686;

    inline void wagon(Brush& b)
    {
        b.tube(0,0,.40f,.086f,.086f,1.43f,Iron,0,90);
        for(int side:{-1,1})
        {
            const float s=float(side);
            // Bent-iron wheel rims, ferrules and radial, mortised spokes.
            for (int i=0;i<16;++i)
            {
                const float a=i*.39269908f;
                const float y=std::cos(a),z=std::sin(a);
                b.box(.612f*s,.374f*y,.404f+.374f*z,.114f,.154f,.061f,i%4 ? Iron:Pitch,0,0,90-i*22.5f);
                if ((i&1)==0)
                {
                    b.box(.609f*s,.204f*y,.404f+.204f*z,.054f,.356f,.042f,Oak,0,0,-i*22.5f);
                    b.tube(.677f*s,.370f*y,.404f+.370f*z,.022f,.022f,.02f,Brass,0,90);
                }
            }
            b.tube(.638f*s,0,.404f,.199f,.199f,.17f,Iron,0,90);
            b.tube(.734f*s,0,.404f,.097f,.097f,.044f,Brass,0,90);
            b.box(.336f*s,0,.487f,.121f,1.407f,.125f,Pitch);
            b.box(.343f*s,-.682f,.307f,.069f,.074f,.541f,Iron,0,0,-18.f);
            b.box(.34f*s,-.73f,.05f,.1f,.112f,.066f,Iron);
            for(int post:{-1,1})
            {
                const float y=post*.683f;
                b.box(.495f*s,y,.759f,.098f,.096f,.566f,Pitch);
                b.box(.495f*s,y,1.025f,.113f,.114f,.066f,Iron);
                b.tube(.555f*s,y,.934f,.032f,.032f,.029f,Brass,0,90);
            }
            b.box(.49f*s,0,.694f,.061f,1.472f,.13f,Blue);
            b.box(.49f*s,0,.847f,.061f,1.472f,.127f,Sky);
            b.box(.49f*s,0,.936f,.084f,1.515f,.043f,Oak);
            b.box(0,s*.709f,.734f,.93f,.078f,.283f,Oak);
        }
        for (int i=-3;i<=3;++i)
            b.box(.135f*i,0,.568f,.13f,1.473f,.067f,i%2?Pine:Oak);
        // Cord, chalk marks and the wax seal on the manifest remain after opening.
        b.box(.523f,.406f,.826f,.017f,.243f,.196f,White,0,0,-7);
        for (int i=0;i<3;++i) b.box(.535f,.411f,.879f-i*.032f,.011f,.16f-i*.022f,.009f,Ink,0,0,-7);
        b.tube(.54f,.406f,.762f,.057f,.057f,.015f,Red,0,90);
        b.tube(-.474f,.656f,1.38f,.045f,.045f,1.033f,Pitch);
        b.box(-.474f,.475f,1.728f,.026f,.378f,.221f,Red);
        b.box(-.45f,.466f,1.728f,.023f,.134f,.124f,White,0,0,45);
        b.box(-.446f,.464f,1.728f,.031f,.073f,.066f,Blue,0,0,45);
        b.ball(-.474f,.656f,1.894f,.083f,.083f,.079f,Brass);
    }

    inline void load(Brush& b,int choice)
    {
        if(choice==3)
        {
            for(int layer=0;layer<3;++layer)
            for(int i=0;i<4-layer;++i)
            {
                const float x=(i-1.5f+.5f*layer)*.185f;
                b.tube(x,0,.70f+layer*.155f,.176f,.176f,1.275f,(i+layer)%2 ? Oak : Pine,0,0,90);
                b.tube(x,-.64f,.70f+layer*.155f,.168f,.168f,.009f,Pine,0,0,90);
            }
            for(int side:{-1,1})
            {
                b.box(0,.386f*side,1.105f,.39f,.044f,.024f,Pitch);
                b.box(.278f*side,0,1.041f,.046f,.823f,.023f,Brass);
            }
            return;
        }
        if(choice==2)
        {
            for (int i=-1;i<=1;++i)
            for (int j:{-1,1})
            {
                const float x=.184f*j,y=i*.389f;
                b.tube(x,y,.867f,.321f,.321f,.48f,Blue);
                for(float z:{.685f,1.014f,1.101f}) b.tube(x,y,z,.337f,.337f,.039f,Brass);
                b.tube(x,y,1.162f,.108f,.108f,.102f,Iron);
                b.tube(x,y,1.224f,.084f,.084f,.03f,0x7ce2ff,0,0,0,true);
            }
            return;
        }
        for(int layer=0;layer<4;++layer)
        for(int s:{-1,1})
        {
            const float z=.68f+.139f*layer;
            b.box(0,s*.309f,z,.707f,.52f,.126f,layer%2?0x505969:0x404856,layer%2?2.f:-2.f);
            for (int edge:{-1,1}) b.box(edge*.272f,s*.306f,z+.068f,.048f,.531f,.016f,Brass);
        }
    }
}
