#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"

// The pin passes through the repeater's rear shim, clear of the loader.
// The teammate gun uses a different grip, so it carries the same pin
// on the buttstock behind both hands. Both groups are local to the pin.
namespace Watch::SixTicket
{
    inline FVector hinge(bool Teammate=false)
    {
        return Teammate ? FVector(6.4,-6.15,-4.) : FVector(27.55,10.45,-12.55);
    }

    namespace Bench
    {
        using V=FVector;
        constexpr unsigned Ink=0x151e25, Bronze=0x926c49, Brass=0xd2a359,
            Rim=0xe8af60, Copper=0xce8e43, Wool=0xab3629, Scarlet=0xdf7443;

        // Dimensions below are millimetres. Face the stamp toward the
        // eye and tip back its top edge to catch a thin line of light.
        struct Stamp
        {
            Brush& Parts;
            V Origin=V::ZeroVector;
            FQuat Angle=FQuat::Identity;
            V at(const V& Point) const { return Origin+Angle.RotateVector(Point); }
            void add(int Shape,const V& Point,const V& Size,unsigned Tint,
                     const FQuat& Local=FQuat::Identity) const
            {
                const V P=at(Point)*.001;
                const FRotator R=(Angle*Local).Rotator();
                Parts.pieces.push_back({Shape,float(P.X),float(P.Y),float(P.Z),float(.001*Size.X),
                    float(.001*Size.Y),float(.001*Size.Z),Tint,float(R.Yaw),float(R.Pitch),float(R.Roll),false});
            }
            void stroke(const V& A,const V& B,double Depth,double Width,unsigned Tint,
                        double Lap=.5,int Shape=0) const
            {
                const V Axis=B-A;
                add(Shape,(A+B)*.5,V(Depth,Width,Axis.Size()+Lap),Tint,
                    FQuat::FindBetweenNormals(V::UpVector,Axis.GetSafeNormal()));
            }
            void coin(const V& Point,double Diameter,double Depth,unsigned Tint) const
            {
                add(3,Point,V(Diameter,Diameter,Depth),Tint,FRotator(90,0,0).Quaternion());
            }
        };

        inline void pin(const Stamp& S,bool Distant)
        {
            // Saddle, screw, shoulder pin and peened stop. The underside
            // of the saddle sinks into the side of the gun.
            const double Rail=Distant ? 29.5:23.;
            S.add(0,V(0,Rail,-3.5),V(11,5,15),Bronze);
            S.add(0,V(0,Rail-3,-3.8),V(8,2,12),Ink);
            S.stroke(V(0,Rail-1,0),V(0,-3.5,0),4.3,4.3,Bronze,.6,3);
            S.stroke(V(0,8,0),V(0,4,0),6.5,6.5,Copper,.4,3);
            S.stroke(V(0,-3.3,0),V(0,-5,0),7,7,Brass,.5,3);
            if(Distant) return;
            S.stroke(V(0,20,-7),V(0,18,-7),4.5,4.5,Brass,.5,3);
            S.add(0,V(0,18,-7),V(3.5,.85,.74),Ink,FRotator(18,0,0).Quaternion());
            for(double Y:{10.,13.,16.})
                S.stroke(V(0,Y-.8,0),V(0,Y+.8,0),4.85,4.85,Copper,.1,3);
            S.add(2,V(-.4,-5.2,.4),V(4.4,1.35,4.55),Bronze);
        }

        inline void tag(const Stamp& S,bool Distant)
        {
            // A real opening between two cheeks for the thread. The
            // torn shoulders step inward under the top strip.
            S.add(0,V(0,0,-1.05),V(2.05,18.6,19.9),Bronze);
            S.add(0,V(-.4,0,-1),V(1.61,17.78,19.34),Brass);
            S.add(0,V(0,0,-12.23),V(2.02,15.4,2.8),Copper);
            S.add(0,V(0,0,14.48),V(2.08,15,2.4),Copper);
            for(double Side : {-1.,1.})
            {
                S.add(0,V(0,Side*5.19,11.13),V(2.03,5.18,5.2),Brass);
                if(!Distant)
                {
                    S.add(0,V(-1.05,Side*7.82,-.98),V(.57,.48,17.9),Rim);
                    S.add(0,V(-1.,Side*4.95,11.02),V(.48,.57,4.52),Copper);
                    S.coin(V(-1.17,Side*6.29,10.6),1.4,.45,Ink);
                }
            }
            // Wide upper hook and offset bowl of the stamped six. Short
            // bevelled strokes keep the counter open at hip-fire size.
            const V Numeral[]={{-1.22,3.61,7.1},{-1.22,-.42,6.6},{-1.22,-3.31,4.1},
                {-1.22,-4.54,.6},{-1.22,-4.59,-4.39},{-1.22,-2.82,-7.37},
                {-1.22,.41,-8.22},{-1.22,3.77,-6.67},{-1.22,4.46,-3.28},
                {-1.22,2.9,-.42},{-1.22,.18,.61},{-1.22,-2.43,.05},{-1.22,-4.41,-2.1}};
            for(int32 I=1;I<int32(UE_ARRAY_COUNT(Numeral));++I)
                S.stroke(Numeral[I-1],Numeral[I],.66,1.87,Ink,1.04);
            // Five punches in three and two. Dark centres are smaller
            // than the die marks so the copper rim survives at distance.
            for(double Y:{-5.77,-3.52,-1.27,2.19,4.44})
            {
                if(!Distant) S.coin(V(-1.04,Y,-12.16),1.86,.41,Rim);
                S.coin(V(-1.24,Y,-12.16),1.17,.42,Ink);
            }
            if(Distant) return;
            S.add(0,V(-1.21,0,8.32),V(.48,14.2,.64),Copper);
            S.add(0,V(-1.18,0,-9.89),V(.47,14.3,.53),Copper);
            S.stroke(V(-1.21,-7.33,5.62),V(-1.21,-5.01,6.49),.49,.66,Rim,.17);
            S.stroke(V(-1.22,5.34,-7.41),V(-1.22,7.47,-5.21),.53,.47,Bronze,.12);
            S.add(0,V(-1.14,-8.87,2.04),V(.51,.56,4.41),Rim);
        }

        inline void lashing(const Stamp& S,const Stamp& Tag,bool Distant)
        {
            // Red wool loops over the pin, splits around the top edge,
            // threads through the punched eye, then returns to the knot.
            const V Knot(-.6,-.15,-5.65);
            S.stroke(V(0,-2.87,0),V(0,2.84,0),7.41,7.41,Wool,.31,3);
            S.add(2,Knot,V(6.55,6.14,5.28),Wool);
            for(double Side:{-1.,1.})
            {
                const V Bend=Tag.at(V(Side*2.21,.21,15.86));
                const V End=Tag.at(V(Side*2.04,0,11.2));
                S.stroke(V(2.73*Side,-Side*.7,.24),Knot+V(Side*1.47,0,.1),2.21,2.21,Wool,1.,3);
                S.stroke(Knot+V(Side*1.47,0,.1),Bend,2.36,2.36,Wool,1.,3);
                S.stroke(Bend,End,2.38,2.38,Wool,1.72,3);
            }
            Tag.stroke(V(-2.14,0,11.2),V(2.14,0,11.2),2.22,2.22,Wool,1.52,3);
            if(Distant) return;
            S.stroke(V(-2.32,-.88,-5.81),V(-1.95,-6.11,-10.84),1.44,1.44,Wool,.82,3);
            S.stroke(V(-1.95,-6.11,-10.84),V(-2.14,-8.11,-10.58),1.24,1.24,Wool,.41,3);
            S.stroke(V(-3.64,-1.,-5.38),V(-2.32,1.63,-6.91),.92,.92,Scarlet,.83,3);
            S.stroke(V(-3.43,-2.68,.43),V(-3.43,2.61,-.38),.88,.88,Scarlet,.43,3);
        }
    }

    // Append once to reusable fixed and swinging groups. Apply the pin
    // translation to both. Only the pendant receives a local rotation.
    inline void make(Brush& Fixed,Brush& Pendant,bool Teammate=false)
    {
        const Bench::Stamp Ticket{Pendant,FVector(0,0,-27.),FRotator(-8,Teammate ? 34 : 13,0).Quaternion()};
        Bench::pin({Fixed},Teammate);
        Bench::tag(Ticket,Teammate);
        Bench::lashing({Pendant},Ticket,Teammate);
    }
}
