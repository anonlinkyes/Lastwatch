#pragma once
#include "LandscapeMesh.h"

// The sixteen silhouettes are drawn in Tools/CanopyAtlas.cjs. A single
// masked section carries all of them. Branches are bent surfaces attached
// to their trees in world space, independent of the player's camera.
namespace Valley::Leaves
{
    inline constexpr uint32 Mask=0x40000000u;
    enum Tile : int32
    {
        Fir, Hemlock, Spruce, SnowFir, Maple, Birch, Acacia, WinterTwig,
        Palm, Fern, Sage, Spray, Grass, SeedHeads, Flowers, Bramble
    };
    using V=FVector;

    inline FLinearColor pigment(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    }

    inline FVector2D atlas(int32 Id,double U,double T,bool Reverse)
    {
        // Half a texel is not sufficient at the far end of a minified
        // limb. The tile also has 12..27px of transparent padding.
        return FVector2D(((Id&3)+.005+.99*(Reverse ? 1.-U : U))*.25,((Id>>2)+.993-.986*T)*.25);
    }

    inline double bendWeight(const FVector2D& UV)
    {
        const double T=FMath::Clamp((.992-FMath::Frac(UV.Y*4.))/.985,0.,1.);
        return .31*T*T;
    }

    struct FPoint
    {
        V P;
        V Normal;
        FLinearColor Color;
        FVector2D UV;
    };

    inline void facet(FCanvasMesh& M,uint32 Dye,const FPoint& A,const FPoint& B,const FPoint& C)
    {
        // Wind, colour and shading match across shared corners, including
        // the seam down each midrib. Author the winding here so the UVs
        // never trade places on the back fold.
        const V Axis=V::CrossProduct(C.P-A.P,B.P-A.P);
        if (Axis.IsNearlyZero(1.e-10)) return;
        const bool Back=V::DotProduct(Axis,A.Normal+B.Normal+C.Normal)<0;
        M.Swatches.Add(Dye|Mask);
        for (const FPoint* Corner : {&A,Back ? &C : &B,Back ? &B : &C})
        {
            M.Indices.Add(M.Positions.Add(Corner->P*100.));
            M.Normals.Add(Corner->Normal);
            M.Colors.Add(Corner->Color);
            M.UV.Add(Corner->UV);
        }
    }

    // Quadratic centre, folded wings and softly rounded normals. The
    // leading edge and tip share the same profile. Flow is a signed
    // twist over the full span, positive or negative to break symmetry.
    inline void frond(FCanvasMesh& M,int32 Id,const V& Root,const V& End,const V& Wing,
                      const V& Bend,const V& Facet,double Drop,uint32 Base,uint32 Tip,
                      float Light,int32 Steps,double Flow=0.,bool Reverse=false)
    {
        const V Rise=End-Root;
        const V Side=Wing.GetSafeNormal();
        const V Up=Facet.GetSafeNormal();
        const auto Dark=pigment(Base);
        const auto Bright=pigment(Tip);
        FPoint Row[2][3];
        for (int32 J=0;J<=Steps;++J)
        {
            const double T=double(J)/Steps;
            const double H=4.*T*(1.-T);
            const V Spine=Root+Rise*T+Bend*H;
            const V Lift=(Up+Side*(Flow*(T-.5))-.25*Rise.GetSafeNormal()*(1.-2.*T)).GetSafeNormal();
            auto& Current=Row[J&1];
            for (int32 I=0;I<3;++I)
            {
                const double S=I-1.;
                const double Reach=.78+.22*H+.083*S*Flow;
                const V P=Spine+Wing*(S*Reach)-Up*(Drop*(.56+.44*H)*S*S+S*Flow*(T-.5)*Wing.Size());
                const V N=(Lift+Side*(S*.47)+V::UpVector*.21).GetSafeNormal();
                const float Blend=FMath::Clamp(float(.04+.68*T+.24*S*S+.075*S),0.f,1.f);
                auto Tone=FMath::Lerp(Dark,Bright,Blend)*(Light*float(.73+.37*T+.09*S*S));
                Tone.A=1.f;
                Current[I]={P,N,Tone,atlas(Id,I*.5,T,Reverse)};
            }
            if (J==0) continue;
            const auto& Prev=Row[(J-1)&1];
            for (int32 I=0;I<2;++I)
            {
                facet(M,Base,Prev[I],Current[I],Prev[I+1]);
                facet(M,Base,Current[I],Current[I+1],Prev[I+1]);
            }
        }
    }
}
