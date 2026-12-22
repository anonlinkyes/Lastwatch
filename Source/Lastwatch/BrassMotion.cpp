#include "BrassMotion.h"
#include "WatchGame.h"
#include "WatchCollision.h"
#include "MarketArt.h"

namespace Watch::CaseMotion
{
    namespace ContactMath
    {
        using Surface=Collision::Material;
        using Hit=Collision::Hit;
        constexpr double Dt=1./Motion::Hz;
        constexpr double Skin=.026; // separation in centimetres, below one rim thickness
        struct Contact
        {
            double rebound, grip, carry, brake;
        };
        static Contact response(Surface material)
        {
            // Normal restitution, Coulomb impulse, minimum tangential
            // retention and rolling deceleration in cm/s^2.
            switch (material)
            {
                case Surface::Stone: return {.31,.23,.55,321.};
                case Surface::Metal: return {.41,.16,.66,217.};
                case Surface::Wood:  return {.245,.31,.49,427.};
                case Surface::Ice:   return {.36,.07,.83,94.};
                case Surface::Cloth: return {.052,.61,.24,914.};
                case Surface::Sand:  return {.068,.56,.23,873.};
                default:             return {.139,.44,.37,684.};
            }
        }
        static int32 supports(const Match& world)
        {
            int32 mask=0;
            for (int32 lane=0;lane<3;++lane)
                if (world.gates[lane]>0) mask|=1<<lane;
            for (int32 work=0;work<Reclaim::Count;++work)
                if (world.stores.stage[work]>=2) mask|=1<<(work+3);
            return mask;
        }
        // The broad walking hull fills the space underneath a bench and
        // across the service area. Small debris can pass under, ricochet
        // off the edge or stay on the actual work top. Reuse the drawing
        // dimensions, in lot metres, with no scene queries or actor spawns.
        struct Fixture
        {
            float x,y,z,hx,hy,hz;
            Surface material;
            bool round;
        };
        using Fixtures=std::array<std::vector<Fixture>,Market::Count>;

        static const Fixtures& rooms()
        {
            static const Fixtures all=[]{
                Fixtures result;
                Brush brush;
                using namespace SurvivorArt::Salvage;
                for(int i=0;i<Market::Count;++i)
                {
                    const auto trade=Market::place(i).Sign;
                    auto& list=result[i];
                    // Keep the same supporting structure, open doors,
                    // weatherproof ceiling and outside store as gameplay.
                    Market::blocks(i,[&](Market::Block b){
                        using Role=Market::Role;
                        if(b.role==Role::Goods || b.role==Role::Table) return;
                        if(b.role==Role::Deck)
                        {
                            if(b.z1==Market::Step) return;
                            // The dressed boards meet the lining. Treat the
                            // sub-centimetre seams as one continuous surface.
                            b.z1+=.009f;
                        }
                        list.push_back({(b.x0+b.x1)*.5f,(b.y0+b.y1)*.5f,(b.z0+b.z1)*.5f,
                            (b.x1-b.x0)*.5f,(b.y1-b.y0)*.5f,(b.z1-b.z0)*.5f,
                            Surface::Wood,false});
                    });
                    brush.pieces.clear();
                    MarketArt::room(brush,trade);
                    MarketArt::porch(brush,trade);
                    // The shelf just inside the front window belongs to
                    // the shell rather than the trade-specific furniture.
                    brush.box(1.851f,1.113f,1.118f,.814f,1.437f,.119f,Sap);
                    brush.box(1.736f,1.113f,.699f,.485f,1.268f,.8f,Beam);
                    // The four reclaimed approach boards in MarketArt::walks.
                    for(int j=0;j<4;++j)
                        brush.box(3.142f+j*.307f,Market::DoorY+.015f*(j%3),.029f,
                                  .285f,1.581f+.066f*(j%3),.055f,Oak);
                    for(const auto& piece:brush.pieces)
                    {
                        // Ignore lettering, handles, the tiny exposed nails
                        // and diagonal braces. A conservative box covers the
                        // shallow pitch of the awning above the doorway.
                        if(piece.glow || piece.z>2.7f || piece.sx<.055f || piece.sy<.055f ||
                           (piece.z==Market::Floor && piece.sz==.018f) ||
                           piece.sz<.012f || std::abs(piece.pitch)>10.f ||
                           std::abs(piece.roll)>10.f || std::abs(piece.yaw)>15.f) continue;
                        const float hx=.5f*piece.sx,hy=.5f*piece.sy;
                        const float hz=.5f*piece.sz+Radians*(std::abs(piece.pitch)*hx+std::abs(piece.roll)*hy);
                        const auto color=piece.rgb;
                        Surface material=Surface::Wood;
                        if(color==Slate || color==Fieldstone) material=Surface::Stone;
                        else if(color==Canvas || (piece.z>.339f && piece.z<.354f && piece.sz<.02f))
                            material=Surface::Cloth;
                        else if(color==Brass || color==Iron || color==Zinc || color==Tin) material=Surface::Metal;
                        list.push_back({piece.x,piece.y,piece.z,hx,hy,hz,material,piece.kind!=0});
                    }
                }
                return result;
            }();
            return all;
        }

        static Hit sphere(const Match& world,const FVector& from,const FVector& delta,double r)
        {
            const double x=.01*from.X,y=.01*from.Y,z=.01*from.Z;
            const double dx=.01*delta.X,dy=.01*delta.Y,dz=.01*delta.Z,rad=.01*r;
            Hit best=Collision::sweep(world,float(x),float(y),float(z),float(dx),float(dy),
                                      float(dz),float(rad),.01f*Floor,false);
            if(!world.map.market() || std::min(z,z+dz)-rad>3.25 ||
               (std::min(x,x+dx)-rad>=-19. && std::max(std::abs(y),std::abs(y+dy))+rad<=10.85))
                return best;
            for(int i=0;i<Market::Count;++i)
            {
                const auto& f=Market::frame(i);
                const double a=x-f.x,b=y-f.y,reach=4.65*f.scale+rad;
                if(std::abs(a)>reach+std::abs(dx) || std::abs(b)>reach+std::abs(dy)) continue;
                Collision::Detail::Segment s{(a*f.c+b*f.s)/f.scale,(b*f.c-a*f.s)/f.scale,z/f.scale,
                    (dx*f.c+dy*f.s)/f.scale,(dy*f.c-dx*f.s)/f.scale,dz/f.scale,rad/f.scale};
                const double mx=s.X+.5*s.DX,my=s.Y+.5*s.DY,mz=s.Z+.5*s.DZ;
                const double ex=s.Radius+.5*std::abs(s.DX),ey=s.Radius+.5*std::abs(s.DY),ez=s.Radius+.5*std::abs(s.DZ);
                for(const auto& o:rooms()[i])
                {
                    if(std::abs(mz-o.z)>ez+o.hz || std::abs(mx-o.x)>ex+o.hx || std::abs(my-o.y)>ey+o.hy)
                        continue;
                    if(o.round) s.post(o.x,o.y,o.z-o.hz,std::min(o.hx,o.hy),o.z+o.hz,o.material);
                    else s.slab(o.x,o.y,o.z-o.hz,o.hx,o.hy,o.z+o.hz,o.material);
                }
                const auto& h=s.Result;
                if(h.hit() && (!best.hit() || h.fraction<best.fraction))
                    best={h.fraction,h.nx*f.c-h.ny*f.s,h.ny*f.c+h.nx*f.s,h.nz,h.material};
            }
            return best;
        }
        static FVector normal(const Hit& hit)
        {
            return FVector(hit.nx,hit.ny,hit.nz).GetSafeNormal();
        }

        // The leading rim, centre and trailing rim can all clear the corner
        // of a beam while the brass between them grazes it. Test the entire
        // axial segment against the expanded box after the swept contacts.
        static bool separate(FVector& centre,const FVector& arm,double radius,const Fixture& o)
        {
            const FVector d=centre-FVector(o.x,o.y,o.z);
            const FVector h(o.hx+radius,o.hy+radius,o.hz+radius);
            const double px=h.X+FMath::Abs(arm.X)-FMath::Abs(d.X);
            const double py=h.Y+FMath::Abs(arm.Y)-FMath::Abs(d.Y);
            const double pz=h.Z+FMath::Abs(arm.Z)-FMath::Abs(d.Z);
            if(px<=0. || py<=0. || pz<=0.) return false;
            double depth=pz;
            FVector push(0,0,d.Z<0. ? -1.:1.);
            if(py<depth) { depth=py; push=FVector(0,d.Y<0. ? -1.:1.,0); }
            if(px<depth) { depth=px; push=FVector(d.X<0. ? -1.:1.,0,0); }
            if(o.round)
            {
                // Closest horizontal approach while the axis is inside
                // the post's vertical span, including both end caps.
                double lo=-1.,hi=1.;
                if(FMath::Abs(arm.Z)>1.e-9)
                {
                    const double a=(-h.Z-d.Z)/arm.Z,b=(h.Z-d.Z)/arm.Z;
                    lo=FMath::Max(lo,FMath::Min(a,b));
                    hi=FMath::Min(hi,FMath::Max(a,b));
                }
                const double along=-(d.X*arm.X+d.Y*arm.Y)/FMath::Max(1.e-16,arm.SizeSquared2D());
                FVector radial=d+arm*FMath::Clamp(along,lo,hi);
                radial.Z=0.;
                const double penetration=FMath::Min(h.X,h.Y)-radial.Size();
                if(penetration<=0.) return false;
                if(penetration<depth && radial.Normalize()) { depth=penetration; push=radial; }
            }
            else
            {
                // Three more separating axes, perpendicular to the case
                // and one edge of the box. All dimensions are lot metres.
                for(FVector a : {FVector(0,arm.Z,-arm.Y),FVector(-arm.Z,0,arm.X),FVector(arm.Y,-arm.X,0)})
                {
                    const double length=a.Size();
                    if(length<1.e-9) continue;
                    const double side=FVector::DotProduct(a,d);
                    const double gap=h.X*FMath::Abs(a.X)+h.Y*FMath::Abs(a.Y)+h.Z*FMath::Abs(a.Z)-FMath::Abs(side);
                    if(gap<=0.) return false;
                    if(gap<depth*length) { depth=gap/length; push=a*((side<0. ? -1.:1.)/length); }
                }
            }
            centre+=push*(depth+.00004);
            return true;
        }

        static void clearCorners(const Match& world,Motion& m,double half,double radius)
        {
            Sample& p=m.pose;
            if(!world.map.market() || p.location.Z>330. ||
                (p.location.X>=-1900. && FMath::Abs(p.location.Y)<=1085.)) return;
            const double x=.01*p.location.X, y=.01*p.location.Y;
            for(int i=0;i<Market::Count;++i)
            {
                const auto& f=Market::frame(i);
                if(!f.near(float(x),float(y),.05f)) continue;
                const double scale=100.*f.scale;
                auto local=[&](const FVector& v)
                {
                    return FVector(v.X*f.c+v.Y*f.s,v.Y*f.c-v.X*f.s,v.Z)/scale;
                };
                const FVector start=local(p.location-FVector(100.*f.x,100.*f.y,0.));
                const FVector arm=local(half*p.rotation.GetAxisX());
                FVector centre=start;
                const auto& shapes=rooms()[i];
                constexpr int limit=8;
                for(int pass=0;pass<limit;++pass)
                {
                    bool moved=false;
                    for(const auto& o:shapes)
                    {
                        if(FMath::Abs(centre.Z-o.z)>o.hz+(half+radius)/scale) continue;
                        moved|=separate(centre,arm,radius/scale,o);
                    }
                    if(!moved) break;
                    // A pair of closely spaced pots can leave less than a
                    // rim's width between them. If the constraints conflict,
                    // fall back to the last clear pose and damp the recoil.
                    if(pass==limit-1 && m.ticks>=0)
                    {
                        p.location=m.previous.location;
                        p.rotation=m.previous.rotation;
                        m.velocity*=-.17;
                        m.omega*=-.32;
                        m.sliding=false;
                        return;
                    }
                }
                const FVector d=centre-start;
                const FVector translation=scale*FVector(d.X*f.c-d.Y*f.s,d.X*f.s+d.Y*f.c,d.Z);
                p.location+=translation;
                if(translation.SizeSquared()>1.e-6)
                {
                    const FVector escape=translation.GetSafeNormal();
                    m.velocity-=escape*FMath::Min(0.,FVector::DotProduct(m.velocity,escape));
                }
            }
        }
        static Hit cylinder(const Match& world,const Sample& pose,const FVector& delta,
                            const FQuat& next,double half,double radius,double& offset)
        {
            // Sweep the mouth, rim and centre so the pivot cannot tunnel
            // through a thin plank or leave the rotating mouth buried in it.
            const FVector a=half*pose.rotation.GetAxisX();
            const FVector b=half*next.GetAxisX();
            auto best=sphere(world,pose.location,delta,radius);
            offset=0.;
            for (double sign:{-1.,1.})
            {
                const auto rim=sphere(world,pose.location+sign*a,delta+sign*(b-a),radius);
                if (rim.hit() && (!best.hit() || rim.fraction<best.fraction))
                {
                    best=rim;
                    offset=sign*half;
                }
            }
            return best;
        }

        static FQuat onSide(const FQuat& orientation)
        {
            const FVector axis=orientation.GetAxisX();
            FVector flat(axis.X,axis.Y,0);
            if (!flat.Normalize()) flat=FVector::ForwardVector;
            return (FQuat::FindBetweenNormals(axis,flat)*orientation).GetNormalized();
        }

        // A unit-mass cylinder has different moments about the long axis
        // and about either transverse axis. The off-centre contact impulse
        // spins the shell as well as changing the centre of mass velocity.
        struct Inertia
        {
            FVector axis;
            double axial, transverse;
            FVector response(const FVector& torque) const
            {
                return transverse*torque+(axial-transverse)*FVector::DotProduct(torque,axis)*axis;
            }
            double apply(Motion& m,const FVector& lever,const FVector& direction,
                         double speed,double limit) const
            {
                const FVector torque=FVector::CrossProduct(lever,direction);
                const FVector angular=response(torque);
                const double impulse=FMath::Min(limit,speed/(1.+FVector::DotProduct(torque,angular)));
                m.velocity+=direction*impulse;
                m.omega+=angular*impulse;
                return impulse;
            }
        };

        static void roll(Motion& m,double radius)
        {
            const Contact surface=response(m.support);
            const FVector axis=onSide(m.pose.rotation).GetAxisX();
            const FVector across=FVector::CrossProduct(FVector::UpVector,axis);
            double spin=FVector::DotProduct(m.omega,axis);
            const double slip=FVector::DotProduct(m.velocity,across)+spin*radius;
            // Tangential friction transfers slip to roll until the bottom
            // point is at rest. A pure roll spins opposite to its travel.
            const double grip=Dt*surface.grip*Gravity;
            const double transfer=FMath::Clamp(-slip/3.,-grip,grip);
            m.velocity+=across*transfer;
            spin+=2.*transfer/radius;
            const double speed=m.velocity.Size();
            const double brake=surface.brake*Dt;
            if(speed>0.) m.velocity*=FMath::Max(0.,1.-brake/speed);
            spin-=FMath::Clamp(spin,-brake/radius,brake/radius);
            const double yaw=m.omega.Z*FMath::Exp(-Dt*13.);
            m.omega=axis*spin+FVector::UpVector*yaw;
        }

        static void step(const Match& world,Motion& m,double half,double radius,bool hull,Impact& sound)
        {
            auto& p=m.pose;
            auto& v=m.velocity;
            m.previous=p;
            if (m.sliding) roll(m,radius);

            double left=Dt;
            for (int32 pass=0;pass<5 && left>1.e-6;++pass)
            {
                const double acceleration=m.sliding ? 0.:-double(Gravity);
                FVector delta=v*left+FVector(0,0,.5*acceleration*left*left);
                FQuat next=p.rotation;
                if (m.sliding)
                {
                    const FQuat flat=onSide(p.rotation);
                    const double spin=FVector::DotProduct(m.omega,flat.GetAxisX());
                    next=FQuat(FVector::UpVector,m.omega.Z*left)*
                        FQuat::Slerp(p.rotation,flat,1.-FMath::Exp(-left*24.))*
                        FQuat(FVector::ForwardVector,spin*left);
                    // As the casing tips onto its side the low rim remains
                    // supported. Sweep that motion too, including near walls.
                    delta.Z=half*(FMath::Abs(next.GetAxisX().Z)-FMath::Abs(p.rotation.GetAxisX().Z));
                }
                else
                {
                    const double speed=m.omega.Size();
                    if(speed>1.e-6) next=FQuat(m.omega/speed,speed*left)*p.rotation;
                }
                next.Normalize();
                double offset;
                auto hit=cylinder(world,p,delta,next,half,radius,offset);
                if (!hit.hit())
                {
                    p.location+=delta;
                    p.rotation=next;
                    v.Z+=acceleration*left;
                    break;
                }

                const double f=FMath::Clamp(double(hit.fraction),0.,1.);
                const FVector n=normal(hit);
                if (n.IsNearlyZero()) break;
                const FVector chord=FMath::Lerp(p.rotation.GetAxisX(),next.GetAxisX(),f);
                p.rotation=FQuat::Slerp(p.rotation,next,f).GetNormalized();
                const FVector axis=p.rotation.GetAxisX();
                const double correction=offset*FVector::DotProduct(n,chord-axis);
                p.location+=f*delta+(Skin+correction)*n;
                v.Z+=acceleration*left*f;
                left*=1.-f;

                const FVector lever=axis*offset-n*radius;
                const FVector point=p.location+lever-Skin*n;
                // The swept floor is continuous under the dressed paving.
                if (hit.material==Surface::Ground && point.SizeSquared2D()<324.*324.)
                    hit.material=Surface::Stone;
                const Contact mat=response(hit.material);
                const Inertia inertia{axis,2./(radius*radius),12./(4.*half*half+3.*radius*radius)};
                const FVector relative=v+FVector::CrossProduct(m.omega,lever);
                const double vn=FVector::DotProduct(n,relative);
                const double into=FMath::Max(0.,-vn);
                const double run=(relative-vn*n).Size();
                const double bounce=into*mat.rebound*(hull ? .68:1.);
                const double impulse=inertia.apply(m,lever,n,into+bounce,2400.);
                const FVector after=v+FVector::CrossProduct(m.omega,lever);
                const FVector slip=after-FVector::DotProduct(after,n)*n;
                const double slidingSpeed=slip.Size();
                if(slidingSpeed>.001)
                    inertia.apply(m,lever,-slip/slidingSpeed,slidingSpeed,
                                  FMath::Min(mat.grip*impulse,(1.-mat.carry)*slidingSpeed));
                m.omega=m.omega.GetClampedToMaxSize(65.);
                ++p.bounces;
                m.sliding=n.Z>.8 && bounce<33. && v.Z>-42. && v.Z<=33.;
                if (m.sliding)
                {
                    // A stair or counter may catch just one end. Do not
                    // stick the unsupported centre to the edge of the step.
                    const auto base=sphere(world,p.location,FVector(0,0,-half-.23),radius);
                    m.sliding=base.hit() && base.nz>.8f &&
                        FMath::Abs(p.location.Z-(half+.23)*base.fraction-radius-point.Z)<.08;
                }
                if (m.sliding)
                {
                    p.location.Z=point.Z+radius+Skin+half*FMath::Abs(axis.Z);
                    m.support=hit.material;
                    v.Z=0.;
                }

                const double stamp=(m.ticks+1)*Dt-left;
                if (into>36. && m.taps<4 && stamp>=m.lastSound+.041)
                {
                    const float gain=float(FMath::Min(1.,FMath::Sqrt(into/548.)));
                    const float scrape=float(FMath::Min(1.,run/327.));
                    if (gain>sound.gain)
                        sound={point,hit.material,gain,scrape,stamp};
                    m.lastSound=stamp;
                    ++m.taps;
                }
            }
            // A swept chord and interpolated rotation differ slightly for
            // the fastest tumbling shells. Keep the entire rim clear.
            p.location.Z=FMath::Max(p.location.Z,
                Floor+radius+half*FMath::Abs(p.rotation.GetAxisX().Z));
            clearCorners(world,m,half,radius);
            // A case straddling a rug edge can rest at a slight incline.
            // Require low linear and angular energy for a sustained run of
            // fixed steps. A wedged shell may also be held by two sides.
            if(v.SizeSquared()<12.*12. && m.omega.SizeSquared()<8.*8. &&
               (p.location-m.previous.location).SizeSquared()<.13*.13)
            {
                if(++m.quiet>=14)
                {
                    const FVector end=half*p.rotation.GetAxisX();
                    const auto a=sphere(world,p.location-end,FVector(0,0,-.22),radius);
                    const auto b=sphere(world,p.location+end,FVector(0,0,-.22),radius);
                    if((a.nz>.8f && b.nz>.8f) || p.location.Equals(m.previous.location,.0001) ||
                       (m.sliding && m.quiet>24 && (a.nz>.8f || b.nz>.8f)))
                    {
                        v=m.omega=FVector::ZeroVector;
                        p.settled=true;
                        m.supportMask=supports(world);
                    }
                }
            }
            else m.quiet=0;
            if (!m.sliding || p.settled) return;

            // Check underneath the centre rather than pinning a case to
            // the height of the first ledge that intercepted it.
            const double clearance=half*FMath::Abs(p.rotation.GetAxisX().Z);
            const auto support=sphere(world,p.location,FVector(0,0,-clearance-.22),radius);
            if (!support.hit() || support.nz<.8f)
            {
                m.sliding=false;
                return;
            }
            m.support=support.material;
            if (m.support==Surface::Ground && p.location.SizeSquared2D()<324.*324.)
                m.support=Surface::Stone;
            if (v.SizeSquared()<2.25 && m.omega.SizeSquared()<2.25 && clearance<.016)
            {
                v=FVector::ZeroVector;
                m.omega=FVector::ZeroVector;
                p.location.Z-=clearance;
                p.rotation=onSide(p.rotation);
                clearCorners(world,m,half,radius);
                p.settled=true;
                m.supportMask=supports(world);
            }
        }
    }

    void Case::clearRelease(const Match& world,const FVector& eye)
    {
        // A first-person weapon can visually overlap a wall. Start the
        // casing on the player's side, independent of first-person scaling.
        const FVector reach=port-eye;
        const auto hit=ContactMath::sphere(world,eye,reach,.5*length+1.075*radius);
        if (hit.hit())
            port=eye+reach*FMath::Clamp(double(hit.fraction),0.,1.)+ContactMath::Skin*ContactMath::normal(hit);
    }

    const Sample& Case::advance(const Match& world,double elapsed,Impact& sound)
    {
        using namespace ContactMath;
        sound={};
        auto& m=motion;
        if (m.ticks<0)
        {
            m.pose.location=port;
            m.pose.rotation=start;
            m.pose.location.Z=FMath::Max(m.pose.location.Z,
                Floor+1.075*radius+.5*length*FMath::Abs(start.GetAxisX().Z)+Skin);
            m.velocity=speed;
            clearCorners(world,m,.5*length,1.075*radius);
            m.omega=start.RotateVector(FVector(0.,spin,.43*spin));
            m.ticks=0;
        }
        const int32 goal=int32(FMath::Clamp(elapsed,0.,double(Lifetime))*Motion::Hz+.00001);
        if (m.pose.settled)
        {
            if (m.pose.location.Z>Floor+radius+1. && m.supportMask!=supports(world))
                m.pose.settled=false;
            else
            {
                m.ticks=goal;
                return m.pose;
            }
        }
        const bool hull=id>=6 && id<=8;
        while (m.ticks<goal && !m.pose.settled)
        {
            step(world,m,.5*length,1.075*radius,hull,sound);
            ++m.ticks;
        }
        if (m.pose.settled) m.ticks=goal;
        // Do not replay a stale cloud of impacts after a rendering stall.
        if (elapsed-sound.time>.14) sound={};
        return m.pose;
    }
}

