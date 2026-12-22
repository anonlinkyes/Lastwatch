#pragma once

#include "CoreMinimal.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

// Resolution-independent painted shapes. Adjacent quads share vertices
// exactly, so translucent edges do not accumulate into stripes at high DPI.
namespace Watch::Inkwork
{
    using P=FVector2D;
    using C=FLinearColor;

    inline C alpha(C tint,float a) { tint.A*=a; return tint; }

    struct Sheet
    {
        FCanvasTriangleItem item;
        float unit;

        explicit Sheet(float scale,int32 expected=32) :
            item(P::ZeroVector,P::ZeroVector,P::ZeroVector,GWhiteTexture),unit(scale)
        {
            item.BlendMode=SE_BLEND_Translucent;
            item.TriangleList.Reset(expected);
        }
        void flush(UCanvas* canvas)
        {
            if(canvas && GWhiteTexture && !item.TriangleList.IsEmpty()) canvas->DrawItem(item);
        }
        void tri(P a,P b,P c,C A,C B,C D)
        {
            auto& t=item.TriangleList.AddDefaulted_GetRef();
            t.V0_Pos=a*unit; t.V1_Pos=b*unit; t.V2_Pos=c*unit;
            t.V0_Color=A; t.V1_Color=B; t.V2_Color=D;
            t.V0_UV=t.V1_UV=t.V2_UV=P::ZeroVector;
        }
        void tri(P a,P b,P c,C tint) { tri(a,b,c,tint,tint,tint); }
        void quad(P a,P b,P c,P d,C A,C B,C D,C E)
        {
            tri(a,b,c,A,B,D);
            tri(a,c,d,A,D,E);
        }
        void quad(P a,P b,P c,P d,C tint) { quad(a,b,c,d,tint,tint,tint,tint); }
        void wash(double x,double y,double w,double h,C a,C b,bool horizontal=true)
        {
            quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},a,horizontal?b:a,b,horizontal?a:b);
        }
        void line(P a,P b,double width,C tint,double end=-1.)
        {
            const P side=P(a.Y-b.Y,b.X-a.X).GetSafeNormal()*.5;
            const P u=side*width, v=side*(end<0 ? width:end);
            quad(a+u,b+v,b-v,a-u,tint);
        }
        void spark(P p,double r,C tint,double stretch=1.35)
        {
            quad(p+P(0,-r*stretch),p+P(r,0),p+P(0,r*stretch),p+P(-r,0),tint);
        }
        void halo(P center,double radius,C tint,float core=1.f,int32 divisions=32)
        {
            P from=center+P(radius,0);
            const C outside=alpha(tint,0);
            for(int32 i=1;i<=divisions;++i)
            {
                const double a=UE_TWO_PI*i/divisions;
                const P to=center+P(FMath::Cos(a),FMath::Sin(a))*radius;
                tri(center,from,to,alpha(tint,core),outside,outside);
                from=to;
            }
        }
        void curve(P a,P control,P b,double width,C color,int count=7)
        {
            P before=a;
            for(int i=1;i<=count;++i)
            {
                const double t=double(i)/count;
                const P point=a*((1-t)*(1-t))+control*(2*t*(1-t))+b*(t*t);
                line(before,point,width,color);
                before=point;
            }
        }
        void ring(P p,double r,double start,double degrees,double width,C tint,int count=32)
        {
            auto at=[&](double d){const double a=FMath::DegreesToRadians(d);return p+P(FMath::Cos(a),FMath::Sin(a))*r;};
            P prev=at(start);
            for(int i=1;i<=count;++i)
            {
                const P next=at(start+degrees*i/count);
                line(prev,next,width,tint);
                prev=next;
            }
        }
    };
}
