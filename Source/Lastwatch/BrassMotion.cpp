#include "BrassMotion.h"
#include "WatchGame.h"
#include "WatchCollision.h"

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
        static Hit sphere(const Match& world,const FVector& from,const FVector& delta,double r)
        {
            return Collision::sweep(world,float(.01*from.X),float(.01*from.Y),float(.01*from.Z),
                float(.01*delta.X),float(.01*delta.Y),float(.01*delta.Z),float(.01*r),.01f*Floor);
        }
        static FVector normal(const Hit& hit)
        {
            return FVector(hit.nx,hit.ny,hit.nz).GetSafeNormal();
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

        static void step(const Match& world,Motion& m,double half,double radius,bool hull,Impact& sound)
        {
            auto& p=m.pose;
            auto& v=m.velocity;
            if (m.sliding)
            {
                // Friction opposes existing travel. Never integrate past
                // zero and start a slow drift in the opposite direction.
                const double speed=v.Size();
                const double after=FMath::Max(0.,speed-Dt*response(m.support).brake);
                if (speed>0.) v*=after/speed;
            }

            double left=Dt;
            for (int32 pass=0;pass<3 && left>1.e-6;++pass)
            {
                const double acceleration=m.sliding ? 0.:-double(Gravity);
                const FVector delta=v*left+FVector(0,0,.5*acceleration*left*left);
                FQuat next=p.rotation;
                if (m.sliding)
                {
                    // Project the rolling speed around the long axis.
                    const FVector across=FVector::CrossProduct(FVector::UpVector,p.rotation.GetAxisX());
                    const double turn=FMath::Clamp(FVector::DotProduct(across,v)/radius,-62.,62.);
                    next*=FQuat(FVector::ForwardVector,turn*left);
                }
                else if (m.flatten)
                {
                    next=FQuat::Slerp(next,m.flat,1.-FMath::Exp(-left*26.));
                }
                else
                {
                    next*=FQuat(FVector::RightVector,m.tumble*left)*FQuat(FVector::UpVector,.43*m.tumble*left);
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
                p.location+=f*delta+Skin*n;
                p.rotation=FQuat::Slerp(p.rotation,next,f).GetNormalized();
                v.Z+=acceleration*left*f;
                left*=1.-f;

                const FVector point=p.location+p.rotation.GetAxisX()*offset-n*(radius+Skin);
                // The swept floor is continuous under the dressed paving.
                if (hit.material==Surface::Ground && point.SizeSquared2D()<324.*324.)
                    hit.material=Surface::Stone;
                const Contact mat=response(hit.material);
                const double vn=FVector::DotProduct(n,v);
                const double into=FMath::Max(0.,-vn);
                const FVector tangent=v-vn*n;
                const double run=tangent.Size();
                const double retainedSpeed=FMath::Max(mat.carry,1.-mat.grip*into/FMath::Max(run,.001));
                const double bounce=into*mat.rebound*(hull ? .68:1.);
                const bool floorHit=n.Z>.8;
                m.sliding=floorHit && bounce<33. && vn<=0.;
                v=retainedSpeed*tangent+(m.sliding ? 0.:FMath::Max(bounce,vn))*n;
                ++p.bounces;
                if (floorHit)
                {
                    m.flat=onSide(p.rotation);
                    m.flatten=true;
                }
                else m.tumble*=-.52;
                if (m.sliding)
                {
                    // The swept cap meets the surface first. Take the
                    // clearance of the former tilt out as it tips flat.
                    // The supporting point can be either end or the centre
                    // when crossing a narrow ledge. Use its true height.
                    p.location.Z=point.Z+radius+Skin;
                    p.rotation=m.flat;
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
            if (!m.sliding) return;

            // Check underneath the centre rather than pinning a case to
            // the height of the first ledge that intercepted it.
            const auto support=sphere(world,p.location,FVector(0,0,-.22),radius);
            if (!support.hit() || support.nz<.8f)
            {
                m.sliding=false;
                return;
            }
            m.support=support.material;
            if (m.support==Surface::Ground && p.location.SizeSquared2D()<324.*324.)
                m.support=Surface::Stone;
            if (v.SizeSquared()<2.25)
            {
                v=FVector::ZeroVector;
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
            m.tumble=spin;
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

