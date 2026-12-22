#include "OrraReach.h"

namespace Watch::Orra
{
namespace
{
    bool activeSide(int32 Kind,int32 Index,int32 Side)
    {
        return Kind==2 || Side==(Index%3==1 ? 1:0);
    }

    Link span(const FoeMotion::FState& S,const FTransform* Bones,const FTransform& Root,
        int32 Kind,int32 Side)
    {
        Link Result;
        if(!S.bAimed || !Bones || Kind<0 || Kind>2) return Result;
        Result.Base=Root.TransformPosition(FoeMotion::ClawPoint(Kind,Side,Bones));
        Result.Tip=Root.TransformPosition(FoeMotion::ContactGoal(S,Kind,Side,Root));
        const FVector Ray=Result.Tip-Result.Base;
        const double Length=Ray.Size();
        if(Length>=5. && Length<=232.) Result.Distance=float(Length);
        return Result;
    }

    void segment(MagicArt::FEmit Emit,Tint Part,FVector A,FVector B,double Width)
    {
        const FVector Axis=B-A;
        const double Length=Axis.Size();
        if(Length<.03 || Width<.025) return;
        const bool Cone=Palette[Part].kind==1 || Palette[Part].kind==3;
        Emit(Part,FTransform(FQuat::FindBetweenNormals(Cone ? FVector::UpVector:FVector::ForwardVector,
            Axis/Length),(A+B)*.5,(Cone?FVector(Width,Width,Length):FVector(Length,Width,Width))*.01));
    }

    void drop(MagicArt::FEmit Emit,FVector At,double Size,double Drip)
    {
        if(Size>.05) Emit(Bead,FTransform(FQuat::Identity,At,FVector(Size,Size,Drip*Size)*.01));
    }

    // Form a knot between shadow and light. Cohesion falls as the hit
    // subsides, freeing individual pieces of the original cord or shard.
    void project(MagicArt::FEmit Emit,int32 Kind,int Side,const Link& L,double Clock,
                 double LengthFraction,double Weight,double Shed)
    {
        if(L.Distance<5.f || Weight<.001 || LengthFraction<.001) return;
        const FVector Axis=(L.Tip-L.Base).GetSafeNormal();
        const FVector Cross=FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)<.9 ?
            FVector::UpVector : FVector::RightVector).GetSafeNormal()*(Side?1.:-1.);
        const FVector Spine=FVector::CrossProduct(Cross,Axis);
        const FVector Tip=FMath::Lerp(L.Base,L.Tip,LengthFraction);
        const double Length=LengthFraction*L.Distance;
        const double W=Weight*FMath::Clamp(Length/32.,.31,1.1);
        const double Phase=Clock*9.4+Side*2.5;
        const auto wind=[&](double N)
        {
            const double Arc=FMath::Sin(N*PI);
            const double Coil=Phase+N*8.1;
            const double Bow=Kind==0 ? 3.5 : 6.;
            return FMath::Lerp(L.Base,Tip,N)+(FVector::DownVector*Bow+
                Cross*FMath::Sin(Coil)*2.+Spine*FMath::Cos(Coil)*1.9)*(Arc*W);
        };

        // A few curls and splinters scatter away from the impact point.
        // Nothing reaches the recipient before the confirmed blow.
        if(LengthFraction>=.999 && W>.075)
        {
            const auto Hue=Kind==2 ? Crack:Kind==1 ? Salt:Cord;
            const int Splinters=Kind==2 ? 4:6;
            for(int I=0;I<Splinters;++I)
            {
                const double A=I*2.*PI/Splinters+Phase*.4;
                const FVector Dir=(Cross*FMath::Cos(A)+Spine*FMath::Sin(A)-.52*Axis).GetSafeNormal();
                const double Span=FMath::Min(16.,Length*.36)*(1.+.21*(I%3));
                const FVector End=Tip+Dir*(Span*(.21+.73*Shed))+FVector::DownVector*(Shed*Shed*3.);
                if(Kind==1) drop(Emit,End,1.26*W,1.4);
                else segment(Emit,Hue,End,End+Dir*(W*Span*.34),.53*W);
            }
        }

        if(Kind==2)
        {
            // Three overlapping volcanic scales with a line of old fire
            // running across the broken faces, then chips peeling away.
            for(int i=0;i<3;++i)
            {
                const double T=i/3.;
                const FVector J=Cross*((i==1?-1.:1.)*.72*W);
                const FVector A=FMath::Lerp(L.Base,Tip,T)+J;
                const FVector B=FMath::Lerp(L.Base,Tip,FMath::Min(1.,T+.59));
                const double D=(8.-i*1.8)*W;
                segment(Emit,Cinder,A,B,D);
                segment(Emit,Crack,A+Spine*(D*.51),B,.94*W);
                segment(Emit,Crack,A-Spine*(D*.50),B,.82*W);
                const FVector Chip=FMath::Lerp(A,B,.31)+J*(4.+Shed*12.);
                segment(Emit,Flint,Chip,Chip+Axis*FMath::Min(Length*.18,6.),W*1.34);
            }
            return;
        }
        if(Kind==1)
        {
            // A rolling, broken bead of dark river water. Smaller droplets
            // carry their forward velocity before falling away.
            FVector Previous=L.Base;
            for(int i=1;i<=8;++i)
            {
                const double T=i*.125;
                const FVector At=wind(T);
                const double D=(1.96+.98*FMath::Cos(Phase-13.*T))*W;
                segment(Emit,Brine,Previous,At,D*1.8);
                segment(Emit,Salt,Previous+Spine*W,At+Spine*W,.83*W);
                if(i<8) drop(Emit,At+Cross*(1.5*W),D,1.27);
                if(i&1)
                {
                    const FVector Tail=At+Cross*(i%3?3.4:-3.4)*W+FVector::DownVector*
                        ((i%5+1)*1.2+Shed*Shed*14.)+Axis*(Shed*5.5);
                    drop(Emit,Tail,1.43*W,1.+1.8*Shed);
                }
                Previous=At;
            }
            return;
        }

        // The same twisted cord that holds the bones together. Wrap the
        // two filaments in opposite directions and fray them at impact.
        for(int strand:{-1,1})
        {
            FVector Previous=L.Base;
            for(int i=1;i<=9;++i)
            {
                const double T=i/9.;
                const double Roll=Phase+T*13.;
                const FVector Thread=Spine*FMath::Cos(Roll)+Cross*FMath::Sin(Roll);
                const FVector At=wind(T)+Thread*(strand*W*FMath::Sin(PI*T)*(1.7+5.*Shed));
                segment(Emit,strand==1 ? Cord:Sinew,Previous,At,(strand==1?1.07:2.38)*W);
                if(i%3==1) segment(Emit,Cord,At,At+Thread*(strand*4.*W)-Axis*1.5,.46*W);
                Previous=At;
            }
        }
    }
}

float Echo::capture(const FoeMotion::FState& S,const FTransform* Bones,const FTransform& Root,
            int32 Body,int32 Index,float Delta)
{
    Time=FMath::Min(.25f,Time+FMath::Clamp(Delta,0.f,.25f));
    if(Body!=Kind) reset();
    if(!S.bImpact || !S.bAimed || !Bones) return 0;
    Kind=Body;
    Time=0;
    float Longest=0;
    for(int Side=0;Side<2;++Side)
    {
        Hand[Side]=activeSide(Body,Index,Side) ? span(S,Bones,Root,Body,Side):Link{};
        Longest=FMath::Max(Longest,Hand[Side].Distance);
    }
    return Longest;
}

void Echo::draw(MagicArt::FEmit Emit,const FoeMotion::FState& S,const FTransform* Bones,
            const FTransform& Root,int32 Body,int32 Index,float Clock,bool bEngaged) const
{
    if(!(Body>=0 && Body<=2) || !Bones) return;
    // Before the strike, never promise a hit. Show only the loose end
    // forming on the fingertip. An evasion immediately cancels the thread.
    const bool Winding=bEngaged && S.bAimed && S.LastAttack>0.f && S.LastAttack<.125f && S.FocusWeight>.05f;
    const float Lifetime=Body==0?.158f:Body==1?.211f:.189f;
    if(!Winding && (Time>=Lifetime || Kind!=Body)) return;
    for(int Side=0;Side<2;++Side)
    {
        if(!activeSide(Body,Index,Side)) continue;
        if(Winding)
        {
            const auto L=span(S,Bones,Root,Body,Side);
            const float W=FMath::SmoothStep(.18f,.99f,S.FocusWeight);
            project(Emit,Body,Side,L,Clock,.63*W,.75*W,0.);
            continue;
        }
        Link L=Hand[Side];
        if(L.Distance<5.f) continue;
        // The strike belongs to the point hit on that simulation step.
        // It never follows a keeper who has already dodged away.
        const double Shed=FMath::SmoothStep(.23,1.,double(Time/Lifetime));
        const FVector Claw=Root.TransformPosition(FoeMotion::ClawPoint(Body,Side,Bones));
        L.Base+=(Claw-L.Base).GetClampedToMaxSize(18.);
        L.Base=FMath::Lerp(L.Base,L.Tip,.71*Shed);
        project(Emit,Body,Side,L,Clock,1.,1.-Shed,Shed);
    }
}
}
