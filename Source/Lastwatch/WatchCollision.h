#pragma once

#include "WatchGame.h"
#include <algorithm>
#include <cmath>

// Contact proxies use simulation metres. Trace and debris share silhouettes
// and gate state without per-instance collision on the decorative meshes.
// A finite segment gives frame-rate independent contacts for small objects.
namespace Watch::Collision
{
enum class Material : int { None, Ground, Wood, Metal, Stone, Cloth, Ice, Sand };
struct Hit
{
    float fraction=1.f, nx=0,ny=0,nz=0;
    Material material=Material::None;
    bool hit() const { return material!=Material::None; }
};

namespace Detail
{
constexpr double Small=1.e-8, Skin=.00001;
struct Segment
{
    double X,Y,Z,DX,DY,DZ,Radius;
    Hit Result{};

    void accept(double t,double nx,double ny,double nz,Material material)
    {
        if(t<-Skin || t>1.+Small || (Result.hit() && t>=Result.fraction) ||
           DX*nx+DY*ny+DZ*nz>=-Small) return;
        Result={float(std::clamp(t,0.,1.)),float(nx),float(ny),float(nz),material};
    }

    void slab(double a,double b,double bottom,double sx,double sy,double top,Material material)
    {
        const double x=X-a,y=Y-b;
        sx+=Radius; sy+=Radius; bottom-=Radius; top+=Radius;
        const double Mid=(top+bottom)*.5, h=(top-bottom)*.5;
        const double offset[]={x,y,Z-Mid}, limit[]={sx,sy,h}, step[]={DX,DY,DZ};
        double start=-1.e20, end=Result.fraction;
        int axis=-1;
        // Use the separating plane at the latest entry. Parallel tangency
        // has no area and should never stop a shot or trap a resting case.
        for(int i=0;i<3;++i)
        {
            const double speed=step[i], pos=offset[i], bound=limit[i];
            if(std::abs(speed)<Small)
            {
                if(std::abs(pos)>=bound-Small) return;
                continue;
            }
            const double side=speed>0 ? -bound:bound;
            const double in=(side-pos)/speed;
            if(in>start) { start=in; axis=i; }
            end=std::min(end,(-side-pos)/speed);
            if(end<start-Small) return;
        }
        if(axis<0 || end<=0. || start<-Skin) return;
        const double n=step[axis]>0 ? -1.:1.;
        accept(start,axis==0?n:0.,axis==1?n:0.,axis==2?n:0.,material);
    }

    void post(double a,double b,double bottom,double radius,double top,Material material)
    {
        const double x=X-a,y=Y-b;
        radius+=Radius;
        bottom-=Radius; top+=Radius;
        const double speed=DX*DX+DY*DY;
        const double d=x*DX+y*DY;
        const double gap=x*x+y*y-radius*radius;
        if(DZ>Small || DZ<-Small)
        {
            const double t=((DZ>0 ? bottom:top)-Z)/DZ;
            if(t>=-Skin && t<=Result.fraction && gap+t*(2.*d+t*speed)<=Small)
                accept(t,0,0,DZ>0?-1.:1.,material);
        }
        if(speed<Small*Small || d>=0) return;
        const double q=d*d-speed*gap;
        if(q<=0.) return;
        // Equivalent near root without subtracting two nearly equal
        // numbers. It stays well-behaved a fraction of a millimetre away.
        const double t=gap/(-d+std::sqrt(q));
        const double height=Z+DZ*t;
        if(t<-Skin || t>Result.fraction || height<bottom || height>top) return;
        accept(t,(x+DX*t)/radius,(y+DY*t)/radius,0,material);
    }
};
}

// Ground's optional height locates the drawn roadway in the caller's
// coordinate system. Only sphere radius offsets the other silhouettes.
inline Hit sweep(const Match& world,float x,float y,float z,float dx,float dy,float dz,
                 float radius=0.f,float ground=0.f,bool includeLots=true)
{
    if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(dx) ||
       !std::isfinite(dy) || !std::isfinite(dz) || !std::isfinite(ground) ||
       !std::isfinite(radius) || radius<0) return {};
    Detail::Segment r{double(x),double(y),double(z),dx,dy,dz,radius};
    if(dz<-Detail::Small)
    {
        const int climate=int(world.seed&3u);
        const auto soil=climate==1 ? Material::Ice : climate>=2 ? Material::Sand : Material::Ground;
        r.accept((double(ground)+radius-z)/dz,0,0,1,soil);
    }
    const double x0=std::min(r.X,r.X+r.DX)-radius, x1=std::max(r.X,r.X+r.DX)+radius;
    const double y0=std::min(r.Y,r.Y+r.DY)-radius, y1=std::max(r.Y,r.Y+r.DY)+radius;
    const double low=std::min(r.Z,r.Z+r.DZ)-radius;
    // Run in the same rotated local coordinates as the walking hull. The
    // parameter along a segment is invariant under a uniform transform.
    if(world.map.market() && low<4. && (x0<-19. || y0<-10.85 || y1>10.85))
    {
        // Brass has its own smaller fixture contacts within the enclosed
        // shops. The open stalls, yard, road, gates and props stay shared.
        for(int i=includeLots ? 0:Market::Count;i<Market::Places;++i)
        {
            const auto& f=Market::frame(i);
            const double reach=4.64*f.scale;
            if(f.x<x0-reach || f.x>x1+reach || f.y<y0-reach || f.y>y1+reach) continue;
            const double lx=r.X-f.x,ly=r.Y-f.y;
            Detail::Segment local{(lx*f.c+ly*f.s)/f.scale,(ly*f.c-lx*f.s)/f.scale,r.Z/f.scale,
                (r.DX*f.c+r.DY*f.s)/f.scale,(r.DY*f.c-r.DX*f.s)/f.scale,r.DZ/f.scale,r.Radius/f.scale};
            Market::blocks(i,[&](Market::Block b)
            {
                local.slab((b.x0+b.x1)*.5,(b.y0+b.y1)*.5,b.z0,(b.x1-b.x0)*.5,(b.y1-b.y0)*.5,
                    b.z1,Material::Wood);
            });
            const auto h=local.Result;
            if(h.hit()) r.accept(h.fraction,h.nx*f.c-h.ny*f.s,h.ny*f.c+h.nx*f.s,h.nz,h.material);
        }
        for(auto b:Market::Yards)
            r.slab((b.x0+b.x1)*.5,(b.y0+b.y1)*.5,b.z0,(b.x1-b.x0)*.5,(b.y1-b.y0)*.5,
                b.z1,b.role==Market::Role::Goods ? Material::Ground:Material::Wood);
        for(auto o:Market::Street)
            if(o.x>=x0-o.r && o.x<=x1+o.r && o.y>=y0-o.r && o.y<=y1+o.r)
                r.post(o.x,o.y,0,o.r,o.h,o.r>1.f ? Material::Stone:Material::Wood);
    }
    if(x0>32. || x1<-7. || y0>13. || y1<-13. || low>8.) return r.Result;
    const auto close=[&](double a,double b,double range)
    {
        return x0<=a+range && x1>=a-range && y0<=b+range && y1>=b-range;
    };
    if(close(0.,0.,1.))
    {
        r.post(0,0,0,.975,.27,Material::Stone);
        r.post(0,0,.26,.756,.54,Material::Metal);
        r.post(0,0,.54,.625,1.46,Material::Metal);
        // The cage above the lamp has open corners. Use its central core.
        r.post(0,0,1.46,.55,3.05,Material::Metal);
    }
    if(x0<=10.45 && x1>=9.59 && low<=.8)
    {
        for(int i=0;i<3;++i)
        {
            const double mid=(i-1)*6.;
            if(y0>mid+2.3 || y1<mid-2.3) continue;
            r.slab(10,mid,0,.395,2.295,.086,Material::Stone);
            if(world.gates[i]<=0) continue;
            r.slab(9.928,mid,.086,.082,2.27,.731,Material::Wood);
            r.slab(9.882,mid,.726,.104,2.288,.8,world.gates[i]>60 ? Material::Metal : Material::Wood);
            for(int stud=0;stud<4;++stud)
                r.slab(10.093,mid-2.085+1.39*stud,.086,.131,.102,.785,Material::Wood);
        }
    }
    if(!world.seed) return r.Result;
    if(close(3,4,1.)) r.slab(3,4,0,.98,.98,.259,Material::Ground);
    if(!world.map.market() && close(-5.,11.42,1.6)) r.slab(-5.03,11.42,0,1.4,.12,1.04,Material::Wood);
    const auto well=Wild::Well;
    if(close(well.x,well.y,1.))
    {
        if(world.wayline) r.post(well.x,well.y,.24,.88,1.03,Material::Wood);
        else r.post(well.x,well.y,0,.78,.837,Material::Stone);
    }
    const auto camp=world.map.camp;
    if(close(camp.x,camp.y,1.55))
    {
        const double side=camp.y>0 ? 1. : -1.;
        r.slab(camp.x,camp.y,0,.878,.62,.89,Material::Wood);
        r.slab(camp.x,camp.y+.865*side,.12,.835,.076,1.36,Material::Cloth);
        r.slab(camp.x,camp.y,1.38,1.04,1.106,1.49,Material::Cloth);
    }
    // A worked tree leaves a stump and a mined deposit a low plinth.
    // The same stage array is replicated to new arrivals.
    for(int id=0;id<Reclaim::Count;++id)
    {
        const auto point=world.map.works[id];
        if(!close(point.x,point.y,.7)) continue;
        const bool done=world.stores.stage[id]>=2;
        if(id==Reclaim::Pine)
            r.post(point.x,point.y,0,.254,done?.415:5.52,Material::Wood);
        else if(id==Reclaim::Vein)
            r.post(point.x,point.y,0,.53,done?.328:1.08,Material::Stone);
        else
            r.slab(point.x,point.y,0,.515,.414,.694,Material::Metal);
    }
    return r.Result;
}
}
