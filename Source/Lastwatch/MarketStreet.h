#pragma once
#include "MarketLots.h"
#include <algorithm>
#include <array>
#include <cmath>

// Shared, deterministic walking and cover geometry. Do not derive gameplay
// collision from individual roof shingles or the thousands of brush pieces.
namespace Watch::Market
{
    inline constexpr int Seats=int(sizeof(Stalls)/sizeof(*Stalls));
    inline constexpr int Places=Count+Seats;
    static_assert(Places==31 && int(Smokehouse)==Places);
    inline constexpr float West=-38.25f, BankEdge=29.25f;
    inline constexpr float DoorTop=2.46f, Ceiling=2.52f;
    inline constexpr float Radius=.32f;
    inline constexpr int index(Trade trade) { return trade>Count ? int(trade)-1 : int(trade); }
    inline constexpr const Lot& place(int id) { return id<Count ? Lots[id]:Stalls[id-Count]; }

    struct XY { float x,y; };
    struct Frame
    {
        float c,s,scale,x,y;
        Frame() = default;
        explicit Frame(const Lot& t)
            : c(std::cos(t.Yaw*.01745329252f)), s(std::sin(t.Yaw*.01745329252f)),
              scale(t.Scale),x(t.X),y(t.Y) {}
        XY local(float a,float b) const { return {((a-x)*c+(b-y)*s)/scale,((b-y)*c-(a-x)*s)/scale}; }
        XY world(float a,float b) const { return {x+(a*c-b*s)*scale,y+(b*c+a*s)*scale}; }
        bool near(float a,float b,float pad=0.f) const
        {
            const float range=4.58f*scale+pad;
            return std::abs(x-a)<range && std::abs(y-b)<range;
        }
    };
    inline const Frame& frame(int i)
    {
        static const auto all=[]{
            std::array<Frame,Places> frames{};
            for(int j=0;j<Places;++j) frames[j]=Frame(place(j));
            return frames;
        }();
        return all[i];
    }

    enum class Role { Wall, Goods, Store, Table, Deck, Roof, Lintel, Post };
    struct Block
    {
        float x0,x1,y0,y1,z0,z1;
        Role role;
        bool solid() const { return role!=Role::Deck && role!=Role::Roof && role!=Role::Lintel; }
        bool displace(XY& p,float r) const
        {
            if(p.x<=x0-r || p.x>=x1+r || p.y<=y0-r || p.y>=y1+r) return false;
            const float ax=std::clamp(p.x,x0,x1), ay=std::clamp(p.y,y0,y1);
            const float dx=p.x-ax,dy=p.y-ay,d2=dx*dx+dy*dy;
            if(d2>=r*r) return false;
            if(d2>.00000001f)
            {
                const float k=(r+.00001f)/std::sqrt(d2);
                p={ax+dx*k,ay+dy*k};
            }
            else
            {
                const float side=std::min({p.x-x0,x1-p.x,p.y-y0,y1-p.y});
                if(side==p.x-x0) p.x=x0-r;
                else if(side==x1-p.x) p.x=x1+r;
                else if(side==p.y-y0) p.y=y0-r;
                else p.y=y1+r;
            }
            return true;
        }
        // Expanded box for path planning and eye-height visibility tests.
        bool crosses(XY from,XY to,float pad) const
        {
            float start=0.f,end=1.f;
            auto axis=[&](float a,float b,float lo,float hi)
            {
                if(std::abs(b-a)<.00001f) return a>lo-pad && a<hi+pad;
                float u=(lo-pad-a)/(b-a), v=(hi+pad-a)/(b-a);
                if(u>v) std::swap(u,v);
                start=std::max(start,u); end=std::min(end,v);
                return start<end;
            };
            return axis(from.x,to.x,x0,x1) && axis(from.y,to.y,y0,y1);
        }
    };
    template<class F>
    inline void blocks(int i,F use)
    {
        if(i>=Count)
        {
            use(Block{-2.07f,2.43f,-2.64f,2.64f,0,1.18f,Role::Table});
            use(Block{-2.07f,-1.87f,-2.64f,2.64f,1.18f,2.54f,Role::Wall});
            use(Block{-2.32f,2.56f,-2.75f,2.75f,2.55f,2.78f,Role::Roof});
            return;
        }
        use(Block{-OuterX,-InnerX,-OuterY,OuterY,0,Ceiling,Role::Wall});
        use(Block{-InnerX,OuterX,-OuterY,-InnerY,0,Ceiling,Role::Wall});
        use(Block{-InnerX,OuterX,InnerY,OuterY,0,Ceiling,Role::Wall});
        use(Block{InnerX,OuterX,-InnerY,DoorY-DoorHalf,0,Ceiling,Role::Wall});
        use(Block{InnerX,OuterX,DoorY+DoorHalf,InnerY,0,Ceiling,Role::Wall});
        use(Block{InnerX,OuterX,DoorY-DoorHalf,DoorY+DoorHalf,DoorTop,Ceiling,Role::Lintel});
        use(Block{-InnerX,RearLimit,-InnerY,InnerY,Floor,1.31f,Role::Table});
        use(Block{RearLimit,InnerX,-InnerY,LeftLimit,Floor,1.02f,Role::Goods});
        use(Block{RearLimit,InnerX,RightLimit,InnerY,Floor,1.06f,Role::Goods});
        use(Block{1.44f,2.24f,.36f,1.89f,.68f,1.13f,Role::Goods});
        if(i<=Guard) use(Block{OuterX,3.65f,.22f,2.44f,0,1.06f,Role::Store});
        use(Block{-OuterX,OuterX,-OuterY,OuterY,0,Floor,Role::Deck});
        use(Block{OuterX,2.79f,DoorY-.86f,DoorY+.86f,0,Step,Role::Deck});
        use(Block{-OuterX,OuterX,-OuterY,OuterY,Ceiling,Ceiling+.18f,Role::Roof});
    }

    inline constexpr Block Yards[]={
        {-6.49f,-3.78f,11.37f,17.10f,0,.38f,Role::Goods},
        {-6.49f,-3.78f,11.37f,11.59f,.38f,1.04f,Role::Post},
        {2.09f,4.16f,-11.96f,-11.4f,0,1.04f,Role::Table}
    };
    struct Obstacle { float x,y,r,h; };
    inline constexpr Obstacle Street[]={
        {19.248f,-21.181f,1.47f,2.f},{-23.2f,15.7f,1.47f,2.f},{-22.f,0.f,.88f,2.85f},
        {-16.1f,12.18f,.19f,3.2f},{-16.1f,-12.18f,.19f,3.2f},
        {-7.55f,12.18f,.19f,3.2f},{-7.55f,-12.18f,.19f,3.2f},
        {-18.8f,11.68f,.15f,2.5f},{-18.8f,-11.68f,.15f,2.5f},
        {-12.25f,11.68f,.15f,2.5f},{-12.25f,-11.68f,.15f,2.5f},
        {-5.85f,11.68f,.15f,2.5f},{-5.85f,-11.68f,.15f,2.5f},
        {0.f,12.23f,.12f,3.1f},{0.f,-12.23f,.12f,3.1f},
        {12.f,12.23f,.12f,3.1f},{12.f,-12.23f,.12f,3.1f},
        {24.f,12.23f,.12f,3.1f},{24.f,-12.23f,.12f,3.1f}
    };
    inline bool outer(float x,float y) { return x<-19.f || std::abs(y)>10.85f; }
    inline void separate(float& x,float& y,float radius=Radius)
    {
        if(!outer(x,y)) return;
        // Rounding the jambs lets the keeper slide through a narrow opening
        // when approaching on a diagonal. Resolve adjacent planes together.
        for(int pass=0;pass<3;++pass)
        {
            bool again=false;
            XY foot{x,y};
            for(auto yard:Yards) if(yard.displace(foot,radius)) again=true;
            x=foot.x; y=foot.y;
            for(int i=0;i<Places;++i)
            {
                const auto& f=frame(i);
                if(!f.near(x,y,radius)) continue;
                auto p=f.local(x,y);
                bool moved=false;
                blocks(i,[&](Block b){ if(b.solid() && b.displace(p,radius/f.scale)) moved=true; });
                if(moved)
                {
                    const auto q=f.world(p.x,p.y);
                    x=q.x; y=q.y; again=true;
                }
            }
            for(auto o:Street)
            {
                const float dx=x-o.x,dy=y-o.y,d2=dx*dx+dy*dy,r=o.r+radius;
                if(d2>=r*r) continue;
                if(d2<.000001f) x=o.x+r;
                else
                {
                    const float k=(r+.00001f)/std::sqrt(d2);
                    x=o.x+dx*k; y=o.y+dy*k;
                }
                again=true;
            }
            if(!again) break;
        }
    }
    struct Surface { float ground=0.f, headroom=100.f; int room=-1; };
    inline Surface support(float x,float y)
    {
        if(!outer(x,y)) return {};
        for(int i=0;i<Count;++i)
        {
            const Frame& f=frame(i);
            if(!f.near(x,y)) continue;
            const auto p=f.local(x,y);
            if(p.x<-OuterX || std::abs(p.y)>OuterY) continue;
            if(p.x<InnerX) return {Floor*f.scale,(Ceiling-Floor)*f.scale,i};
            const float side=std::abs(p.y-DoorY);
            if(p.x>3.04f || side>1.10f) continue;
            // Ease the camera across the two short risers, while keeping the
            // actual treads flat under the foot and debris impacts.
            const auto ease=[](float t)
            {
                const float u=std::clamp(t,0.f,1.f);
                return u*u*(3.f-2.f*u);
            };
            const float h=(Step*ease((3.04f-p.x)/.55f)+(Floor-Step)*ease((2.39f-p.x)/.46f))*ease((1.10f-side)/.45f);
            return {h*f.scale,p.x<OuterX+.28f ? (DoorTop-h)*f.scale:100.f,p.x<OuterX ? i:-1};
        }
        return {};
    }
    // Mark the customer's side of the counter. A stall can be in a
    // different survey cell from its own back wall.
    inline XY servicePoint(int i)
    {
        const auto& lot=place(i);
        return frame(i).world(lot.DeskX+(i<Count?.87f:.72f),lot.DeskY);
    }
    inline int counter(float x,float y)
    {
        if(!outer(x,y)) return -1;
        for(int i=0;i<Places;++i)
        {
            const auto& f=frame(i);
            if(!f.near(x,y)) continue;
            const auto t=f.local(x,y);
            if(i<Count)
            {
                if(t.x>=RearLimit && t.x<=.48f && t.y>LeftLimit && t.y<RightLimit)
                    return i;
            }
            else if(t.x>=2.4f && t.x<=3.96f && std::abs(t.y)<=1.5f) return i;
        }
        return -1;
    }
    inline bool underRoof(float x,float y,float z)
    {
        if(!outer(x,y) || z>3.2f) return false;
        for(int i=0;i<Places;++i)
        {
            const auto& f=frame(i);
            if(!f.near(x,y)) continue;
            const auto t=f.local(x,y);
            if(t.x>=-OuterX-.08f && t.x<=(i<Count ? OuterX+.1f:2.5f) && std::abs(t.y)<=OuterY+.12f &&
               z<=(Ceiling+.2f)*f.scale) return true;
        }
        return false;
    }
    inline bool obstructed(XY from,XY to,float pad=0.f)
    {
        if(!outer(from.x,from.y) && !outer(to.x,to.y)) return false;
        if(pad>0) for(auto yard:Yards) if(yard.crosses(from,to,pad)) return true;
        const float xmin=std::min(from.x,to.x),xmax=std::max(from.x,to.x);
        const float ymin=std::min(from.y,to.y),ymax=std::max(from.y,to.y);
        for(int i=0;i<Places;++i)
        {
            const auto& f=frame(i);
            const float range=4.58f*f.scale+pad;
            if(f.x<xmin-range || f.x>xmax+range || f.y<ymin-range || f.y>ymax+range) continue;
            const auto a=f.local(from.x,from.y),b=f.local(to.x,to.y);
            bool blocked=false;
            blocks(i,[&](Block box){
                if(!blocked && box.solid() && (pad>0 || box.role==Role::Wall) && box.crosses(a,b,pad/f.scale))
                    blocked=true;
            });
            if(blocked) return true;
        }
        for(auto o:Street)
        {
            if(!pad && o.r<.7f) continue;
            const float dx=to.x-from.x,dy=to.y-from.y;
            const float t=std::clamp(((o.x-from.x)*dx+(o.y-from.y)*dy)/std::max(.00001f,dx*dx+dy*dy),0.f,1.f);
            const float ex=from.x+t*dx-o.x,ey=from.y+t*dy-o.y;
            if(ex*ex+ey*ey<(o.r+pad)*(o.r+pad)) return true;
        }
        return false;
    }
}
