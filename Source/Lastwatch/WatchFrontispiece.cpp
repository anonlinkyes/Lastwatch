#include "WatchHUD.h"
#include "WatchInk.h"

// A brass sign cut for Mercy's old rail office. Every letter and the four
// menu marks are drawn directly in viewport space, including at native 4K.
namespace
{
    using namespace Watch::Inkwork;
    constexpr float Ht=45.f;
    const C Gold(.918f,.60f,.27f), Cream(1.f,.93f,.73f), LetterShadow(.166f,.074f,.024f);
    const C Worn(.32f,.203f,.082f), Verdigris(.104f,.431f,.361f);

    void Wordmark(Sheet& paper,float offset)
    {
        constexpr double CharWidths[]={28,34,29,32,42,34,32,31,33};
        constexpr char Letters[]="LASTWATCH";
        for(int pass:{0,1})
        {
            const C high=pass?Cream:LetterShadow;
            const C low=pass?C(.85f,.585f,.328f):C(.055f,.03f,.015f);
            double x=62+(pass?0.:1.5);
            const double y=offset+(pass?87.:89.2);
            for(int i=0;i<9;++i)
            {
                const double w=CharWidths[i], m=w*.5, h=Ht;
                auto tone=[&](double v)
                { return FMath::Lerp(high,low,float(FMath::Clamp((v-20.)/25.,0.,1.))); };
                auto slab=[&](P a,P b,P c,P d)
                {
                    const P shift(x,y);
                    paper.quad(shift+a,shift+b,shift+c,shift+d,tone(a.Y),tone(b.Y),tone(c.Y),tone(d.Y));
                };
                auto stem=[&](double center,double top=0.,double base=Ht)
                {
                    slab({center-3.3,top},{center+3.3,top},{center+3.3,base},{center-3.3,base});
                    slab({center-7.,top},{center+7.,top},{center+3.3,top+4.6},{center-3.3,top+4.6});
                    slab({center-3.3,base-5},{center+3.3,base-5},{center+7.,base},{center-7.,base});
                };
                auto foot=[&](double at,double half)
                { slab({at-half,h},{at-2.4,h-4.7},{at+2.4,h-4.7},{at+half,h}); };
                switch(Letters[i])
                {
                case 'L':
                    stem(7);
                    slab({7,h-4},{w-6,h-4},{w,h},{7,h});
                    slab({w-8,h-4},{w,h-14},{w,h},{w-7,h});
                    break;
                case 'A':
                    slab({.7,h},{m-1.3,0},{m+2.5,0},{5.6,h});
                    slab({m-3.2,6},{m+2.5,0},{w-1,h},{w-8.7,h});
                    slab({8,27},{w-9,27},{w-8,31},{7,31});
                    foot(5.4,6); foot(w-5.6,6.5);
                    if(pass) paper.spark({x+m,y+35.5},1.5,Verdigris,1.75);
                    break;
                case 'S':
                    slab({0,8},{8,0},{w,0},{w-5,4.5});
                    slab({w-12,2},{w,0},{w,13},{w-7,5});
                    slab({0,8},{7,4.5},{7,14},{0,17});
                    slab({0,17},{6.8,13.5},{w,27.5},{w-6.8,31.5});
                    slab({w-7,30.7},{w,27.5},{w,37},{w-7,40.5});
                    slab({0,h},{5,h-4.5},{w,37},{w-8,h});
                    slab({0,h},{0,h-13},{7,h-5},{12,h-2});
                    break;
                case 'T':
                    stem(m,2);
                    slab({0,0},{w,0},{w-4,4.5},{4,4.5});
                    slab({0,0},{9,1},{3,10},{0,12});
                    slab({w,0},{w,12},{w-3,10},{w-9,1});
                    break;
                case 'W':
                    slab({0,0},{8,0},{15.2,h-7},{10,h});
                    slab({10,h},{m-1,9},{m+2,9},{14.5,h});
                    slab({m-2,9},{m+2,9},{32,h},{26,h});
                    slab({29,h-7},{38,0},{w,0},{32,h});
                    slab({0,0},{13,0},{8,5},{2,4});
                    slab({33,0},{w,0},{w-1,4},{38,5});
                    if(pass) paper.spark({x+m,y+32},2.05,Verdigris,2.4);
                    break;
                case 'C':
                    slab({0,8},{9,0},{w,0},{w-6,4});
                    slab({w-12,4},{w,0},{w,14},{w-7,5});
                    slab({0,8},{7.3,4.5},{7.3,h-4.5},{0,h-8});
                    slab({0,h-8},{w-5,h-4},{w,h},{9,h});
                    slab({w-8,h-4},{w,h-14},{w,h},{w-12,h-2});
                    break;
                default:
                    stem(6.5); stem(w-6.5);
                    slab({9,19},{w-8,19},{w-8,23.5},{9,23.5});
                    break;
                }
                x+=w+3.3;
            }
        }
    }
}

void AWatchHUD::Frontispiece(float Offset,bool bHome)
{
    using namespace Watch::Inkwork;
    Sheet Print(Unit,1350);
    const C top(.008f,.022f,.026f,.993f),base(.003f,.010f,.015f,.97f);
    Print.wash(0,0,546,H,top,base,false);
    Print.wash(546,0,118,H,C(.002f,.005f,.007f,.79f),C(.002f,.005f,.007f,0));
    Print.wash(546,0,6,H,C(.001f,.003f,.004f,.73f),C(.001f,.003f,.004f,0));
    Print.wash(26,0,66,H,alpha(Worn,.045f),alpha(Worn,0));
    Print.wash(540,0,-60,H,alpha(Worn,.05f),alpha(Worn,0));
    Print.halo({460,Offset+92},185,alpha(Verdigris,.092f));
    // Curves from a survey map visible through the oilcloth panel.
    for(int band=0;band<13;++band)
    {
        const bool north=band<7;
        const double x=north?320:361,y=Offset+(north?-66.:766.);
        const double r=155.+9.*(band%7);
        P last(0,0);
        for(int j=0;j<=24;++j)
        {
            const double a=.097*j+.45;
            const double shift=FMath::Cos(4.*a)*.16+FMath::Sin(7.*a+band*.03)*.1;
            const P point(x+r*FMath::Cos(a)*(1.24+shift),y+(north?1.:-1.)*r*FMath::Sin(a)*(.92+shift));
            if(j && point.X<534 && last.X<534)
                Print.line(last,point,band%4?.72:1.2,alpha(Verdigris,band%4?.052f:.087f));
            last=point;
        }
    }
    for(int i=0;i<45;++i)
    {
        const P Where(39+(i*113)%481,Offset+17+(i*47)%681);
        Print.spark(Where,(i%9? .52:1.14),alpha(Gold,.25f),1.75);
    }
    Print.ring({460,Offset+92},40,0,360,.9,alpha(Gold,.63f),48);
    Print.ring({460,Offset+92},36.7,0,360,.8,alpha(Worn,.66f),44);
    Print.spark({460,Offset+92-52},3.6,Gold,2.3);
    Print.spark({460,Offset+92+52},3.6,Gold,2.3);
    if(bHome) Wordmark(Print,Offset);
    Print.flush(Canvas);
}

void AWatchHUD::MenuStamp(int32 Index,float X,float Y,bool bActive)
{
    using namespace Watch::Inkwork;
    Sheet Print(Unit,110);
    const C Main=bActive ? Cream:alpha(Gold,.87f);
    const C Edge=bActive ? Gold:alpha(Verdigris,.97f);
    const P At(X,Y);
    auto dot=[&](double x,double y){return At+P(x,y);};
    auto etch=[&](double x,double y,double u,double v,double width=1.5)
        {Print.line(dot(x,y),dot(u,v),width,Main);};
    if(Index==4)
    {
        // Open field ledger and a ribbon marking the last dawn.
        for(double Dir:{-1.,1.})
        {
            etch(0,-8,Dir*5,-11); etch(Dir*5,-11,Dir*14,-11);
            etch(Dir*14,-11,Dir*14,8); etch(Dir*14,8,Dir*5,8); etch(Dir*5,8,0,11);
            for(int I=0;I<3;++I) etch(Dir*4,-5+I*4,Dir*10,-6+I*4,.9);
        }
        Print.line(dot(0,-9),dot(0,12),2,Edge);
        Print.spark(dot(0,-13),3.2,Main,1.2);
    }
    else if(Index==0)
    {
        // Dawn breaking over the palisade.
        Print.ring(dot(0,3),9,180,180,1.8,Edge,15);
        for(int i=-2;i<=2;++i)
        {
            const double a=i*.57;
            const P Dir(FMath::Sin(a),-FMath::Cos(a));
            Print.line(dot(0,3)+11.*Dir,dot(0,3)+(i==0?18.:15.)*Dir,1.5,Main,.7);
        }
        etch(-15,4,15,4,2); etch(-10,8,10,8); etch(-5,12,5,12);
    }
    else if(Index==1)
    {
        for(double s:{-1.,1.})
        {
            Print.ring(dot(s*7,-4),5.1,0,360,1.5,s>0?Edge:Main,18);
            Print.curve(dot(s*1,10),dot(s*4,-2),dot(s*15,8.5),1.5,s>0?Edge:Main);
        }
        Print.spark(dot(0,-12),2.1,Main,1.9);
    }
    else if(Index==2)
    {
        for(int i=-1;i<=1;++i)
        {
            const double y=i*9.,x=i==0 ? 6.:-5.;
            etch(-13,y,x-3,y); etch(x+3,y,13,y);
            Print.spark(dot(x,y),3.25,Edge,1.2);
        }
    }
    else
    {
        etch(1,-12,-10,-12); etch(-10,-12,-10,12); etch(-10,12,1,12);
        etch(-2,0,14,0); etch(8,-6,14,0); etch(8,6,14,0);
        Print.line(dot(-7,-8),dot(-7,8),1.2,Edge);
    }
    Print.flush(Canvas);
}
