#pragma once

#include "ArtTypes.h"
#include <cmath>
#include <algorithm>

// The signal at Mercy started life as a railway lamp. Its copper cage
// carries the two orbits stamped on a watcher's book. Three missing links
// are wired to the recovered pump instruments. Dimensions in metres.
namespace Watch::MercySignal
{
    constexpr unsigned Iron=0x151e25, Patina=0x2b5d5c, Copper=0xa26a32, Brass=0xe8af60;
    constexpr unsigned Clay=0x786d63, Slab=0x47454a, Red=0x964833, Timber=0x58372e;
    constexpr unsigned Coal=0xff8c37, Flame=0xffebbf, Azure=0x60ffeb, Milk=0xeaffff;
    constexpr float Rad=.01745329252f;
    enum PieceSet : int { Solar, Tidal, Heart, SparkA, SparkB, SparkC, LampA, LampB,LampC,Count };

    inline void housing(Brush& b)
    {
        // Stone skirt, uneven foundation, a brass scale and a banded reservoir.
        b.tube(0,0,.134f,1.93f,1.93f,.264f,Slab);
        for(int i=0;i<16;++i)
        {
            const float yaw=i*22.5f, a=yaw*Rad, u=std::cos(a), v=std::sin(a);
            b.box(.87f*u,.87f*v,.151f,.26f,.339f,.286f-(i%3)*.013f,i%3?Clay:Slab,yaw);
            if(i%2==0) b.box(.85f*u,.85f*v,.306f,.119f,.043f,.027f,Copper,yaw);
        }
        b.tube(0,0,.312f,1.655f,1.655f,.129f,Iron);
        b.tube(0,0,.39f,1.563f,1.563f,.042f,Copper);
        b.tube(0,0,.483f,1.46f,1.46f,.155f,Iron);
        b.tube(0,0,.921f,1.149f,1.149f,.742f,Patina);
        b.tube(0,0,.592f,1.309f,1.309f,.056f,Brass);
        b.tube(0,0,1.229f,1.219f,1.219f,.082f,Copper);
        for(int i=0;i<12;++i)
        {
            const float yaw=i*30.f,a=Rad*yaw,u=std::cos(a),v=std::sin(a);
            b.box(.586f*u,.586f*v,.902f,.08f,.087f,.69f,Iron,yaw);
            b.box(.629f*u,.629f*v,.894f,.018f,.023f,.408f,Copper,yaw);
            for(float z:{.663f,1.141f})
                b.tube(.637f*u,.637f*v,z,.064f,.064f,.045f,Brass,yaw,90);
            b.box(.671f*u,.671f*v,1.393f,.055f,.183f,.131f,i%3?Iron:Red,yaw);
        }
        b.tube(0,0,1.315f,1.417f,1.417f,.104f,Iron);
        b.tube(0,0,1.396f,1.348f,1.348f,.119f,Patina);
        b.tube(0,0,1.49f,1.564f,1.564f,.091f,Copper);
        b.tube(0,0,1.577f,1.265f,1.265f,.093f,Iron);
        b.tube(0,0,1.656f,.69f,.69f,.069f,Brass);
        b.tube(0,0,1.712f,.412f,.412f,.062f,Patina);
        b.tube(0,0,1.76f,.306f,.306f,.056f,Coal,0,0,0,true);
        // Shields around three permanently visible empty enamel sockets.
        for(int i=0;i<3;++i)
        {
            const float yaw=i*120.f,a=Rad*yaw,u=std::cos(a),v=std::sin(a);
            b.box(.636f*u,.636f*v,.916f,.081f,.363f,.363f,Copper,yaw,0,45);
            b.box(.69f*u,.69f*v,.916f,.037f,.284f,.284f,Iron,yaw,0,45);
            b.box(.714f*u,.714f*v,.916f,.034f,.203f,.203f,Patina,yaw,0,45);
            b.box(.739f*u,.739f*v,.916f,.028f,.124f,.124f,Iron,yaw,0,45);
        }
        for(int i=0;i<4;++i)
        {
            const float yaw=i*90.f+45,a=Rad*yaw,u=std::cos(a),v=std::sin(a);
            b.tube(.588f*u,.588f*v,2.135f,.083f,.083f,1.114f,Timber);
            b.tube(.625f*u,.625f*v,2.135f,.034f,.034f,1.06f,Copper);
            for(float z:{1.654f,1.82f,2.508f,2.637f})
                b.tube(.588f*u,.588f*v,z,.128f,.128f,.062f,Brass);
            b.box(.711f*u,.711f*v,2.564f,.354f,.056f,.061f,Iron,yaw,36);
            b.tube(.81f*u,.81f*v,2.705f,.039f,.039f,.255f,Copper);
            b.ball(.81f*u,.81f*v,2.837f,.074f,.074f,.089f,Brass);
        }
        // Weather hood with ribs, iron rain covers and a forked repeater mast.
        b.tube(0,0,2.671f,1.381f,1.381f,.105f,Iron);
        b.tube(0,0,2.749f,1.68f,1.68f,.057f,Brass);
        b.cone(0,0,3.06f,1.777f,1.777f,.598f,Patina);
        for(int i=0;i<12;++i)
        {
            const float yaw=i*30.f,a=Rad*yaw,u=std::cos(a),v=std::sin(a);
            b.box(.536f*u,.536f*v,3.013f,.844f,.031f,.037f,Copper,yaw,-34);
            b.box(.71f*u,.71f*v,2.828f,.125f,.108f,.033f,Iron,yaw,-34);
        }
        b.tube(0,0,3.286f,.425f,.425f,.115f,Iron);
        b.tube(0,0,3.372f,.532f,.532f,.057f,Copper);
        b.tube(0,0,3.47f,.232f,.232f,.144f,Iron);
        b.cone(0,0,3.597f,.453f,.453f,.134f,Patina);
        for(int s:{-1,1})
        {
            b.box(0,s*.142f,3.712f,.046f,.043f,.399f,Copper,0,0,s*21.f);
            b.ball(0,s*.213f,3.92f,.077f,.077f,.14f,Brass);
        }
        b.box(0,0,3.775f,.065f,.149f,.149f,Azure,0,0,45,true);
    }

    inline void mechanism(Brush* parts)
    {
        for(int hoop:{Solar,Tidal})
        {
            const float r=hoop==Solar?.381f:.32f;
            for(int i=0;i<24;++i)
            {
                const float yaw=i*15.f,a=Rad*yaw,u=std::cos(a),v=std::sin(a);
                parts[hoop].box(u*r,v*r,0,.021f,.267f*r,.023f,hoop==Solar?Brass:Azure,yaw,0,0,hoop!=Solar);
                if(i%4==0)
                {
                    parts[hoop].box((r+.011f)*u,(r+.011f)*v,0,.098f,.032f,.031f,hoop==Solar?Copper:Iron,yaw);
                    parts[hoop].ball((r+.061f)*u,(r+.061f)*v,0,.029f,.029f,.029f,hoop==Solar?Flame:Milk,0,0,0,true);
                }
            }
        }
        auto& core=parts[Heart];
        core.box(0,0,0,.287f,.287f,.287f,Coal,0,35,45,true);
        core.box(0,0,0,.273f,.273f,.273f,Flame,0,0,45,true);
        core.box(0,0,0,.148f,.148f,.438f,Flame,45,0,0,true);
        core.cone(0,0,.238f,.185f,.185f,.191f,Milk,0,-11,0,true);
        core.cone(0,0,-.238f,.185f,.185f,.191f,Coal,0,169,0,true);
        for(int i=0;i<3;++i)
        {
            parts[SparkA+i].box(0,0,0,.053f,.053f,.053f,i==1?Azure:Flame,15,35,45,true);
            parts[LampA+i].box(0,0,0,.033f,.178f,.178f,Azure,0,0,45,true);
        }
    }

    struct Pose { float x,y,z,yaw,pitch,roll,scale; };
    inline Pose pose(int joint,float t,float core,int relics)
    {
        const float health=std::clamp(core*.01f,0.f,1.f);
        const float life=core>0 ? 1.f:0.f;
        const float beat=.5f+.5f*std::cos(2.432f*t);
        const float intensity=life*(.72f+health*.21f+.09f*beat);
        const float pulse=std::sin(t*1.617f);
        // Constant speed allows visible phase differences between the orbits
        // without jumping their orientation when the beacon is hit.
        if(joint==Solar) return {0,0,213.f,47*t,61,7*pulse,life};
        if(joint==Tidal) return {0,0,213.f,81-39*t,-27,41,life};
        if(joint==Heart) return {0,0,212+3.2f*pulse,t*32.f,4*pulse,2*pulse,intensity};
        if(joint>=LampA && joint<=LampC)
        {
            const int link=joint-LampA;
            const float yaw=120.f*link;
            return {75.7f*std::cos(yaw*Rad),75.7f*std::sin(yaw*Rad),91.6f,yaw,0,0,
                relics&(1<<link)?life:0.f};
        }
        const float a=2.0944f*(joint-SparkA)+t*1.991f;
        return {39.f*std::cos(a),39.f*std::sin(a),213.f+21.f*std::cos(a*1.32f),
            118.f*t,35,0,intensity};
    }
}
