#include "SixArt.h"

namespace Watch::Six
{
namespace
{
    constexpr unsigned Night=0x132236, Steel=0x355364, Slate=0x27414a, Bronze=0xaa673c,
        Brass=0xe4ad65, Plum=0x603337, Carmine=0x984036, Pine=0x1c5055, Ivory=0xffd68d,
        Sprig=0x507954, Weed=0x264b42, Jade=0x349c98, Haze=0x4dc9bd;

    // A line in the plane of the coach. A few riveted joints have come
    // apart and individual braces end in midair.
    void strip(Brush& b,float x,float z,float end,float top,float y,float width,unsigned paint,bool lit=false)
    {
        const float a=end-x,c=top-z;
        b.box((x+end)*.5f,y,(z+top)*.5f,std::sqrt(a*a+c*c),width,width,paint,0,
            57.29578f*std::atan2(c,a),0,lit);
    }

    void bogie(Brush& b,float x)
    {
        for(int side:{-1,1})
        {
            const float a=x+side*1.30f;
            b.tube(a,0,-1.56f,.34f,.34f,3.6f,Steel,0,0,90);
            for(int wheel:{-1,1})
            {
                b.tube(a,wheel*1.41f,-1.56f,1.47f,1.47f,.28f,Night,0,0,90);
                b.tube(a,wheel*1.58f,-1.56f,1.21f,1.21f,.12f,Steel,0,0,90);
                b.tube(a,wheel*1.65f,-1.56f,.98f,.98f,.06f,Slate,0,0,90);
                b.tube(a,wheel*1.85f,-1.56f,.32f,.32f,.19f,Bronze,0,0,90);
            }
            strip(b,a,-1.56f,x,-1.35f,1.74f,.23f,Night);
        }
        b.box(x,1.55f,-1.24f,4.3f,.22f,.23f,Steel);
        b.box(x,1.83f,-1.30f,1.38f,.29f,.47f,Slate);
        for(int i=0;i<4;++i) b.box(x,2,-1.50f+.12f*i,1.37f,.08f,.049f,Bronze);
    }

    void viaduct(Brush& b)
    {
        for(int s:{-1,1})
        {
            b.box(1.6f,1.4f*s,-2.398f,35,.25f,.22f,Steel);
            b.box(.31f,1.4f*s,-2.95f,33,.29f,.37f,Slate);
            b.box(-2.4f,1.4f*s,-5.05f,25,.29f,.28f,Pine);
            for(int i=0;i<14;++i)
            {
                const float x=-14.8f+2*i;
                strip(b,x,i%2?-3.01f:-5.03f,x+2,i%2?-5.03f:-3.01f,s*1.4f,.205f,Steel);
            }
            strip(b,11.2f,-5.12f,14.37f,-6.42f,s*1.4f,.27f,Bronze);
            strip(b,12.92f,-3.f,14.37f,-6.42f,s*1.4f,.22f,Slate);
            strip(b,16.12f,-3.1f,18.5f,-4.6f,s*1.4f,.27f,Pine);
            strip(b,-15.24f,-2.91f,-17.65f,-1.24f,s*1.4f,.2f,Steel);
            strip(b,-14.95f,-5.f,-18.51f,-6.71f,s*1.4f,.29f,Steel);
        }
        for(int i=-15;i<=18;++i)
        {
            if(i==14 || i==-13 || i==16) continue;
            const float broken=i<13 ? 0.f:(i-12)*1.7f;
            b.box(float(i),.14f*(i%3),-2.637f,.53f,4.46f,.283f,i%3 ? Plum:Bronze,broken,0,broken*.5f);
        }
        // Copper line coming down, still lit on the other side. Each
        // section meets the next even at the hard break in the deck.
        for(int i=0;i<16;++i)
        {
            const float x=-14.8f+1.72f*i;
            const auto dip=[](float n){return -3.26f-.052f*n*(16.f-n);};
            strip(b,x,dip(float(i)),x+1.72f,dip(float(i+1)),2.f,.08f,Jade,true);
            if(i%2==0) strip(b,x,-2.9f,x,dip(float(i)),2.f,.062f,Bronze);
        }
        for(int i=0;i<13;++i)
        {
            const float x=-15.8f+i*2.46f;
            if(i>2 && i<8) continue;
            const float depth=1.05f+float(7*i%5)*.73f;
            b.ball(x,-.78f,-3.2f,3.9f,3.45f,2.1f,Weed,21.f*i);
            b.cone(x,-.78f,-3.38f-depth*.5f,3.5f,3.37f,depth,Slate,24.f*i,175.f);
            for(int j=0;j<4;++j)
            {
                const float a=x-.6f+.38f*j,t=-3.35f-depth*.31f;
                strip(b,a,-2.61f,a-.16f,t,1.8f,.108f,Sprig);
                strip(b,a-.16f,t,a-.06f,t-.83f-.50f*(i*j%5),1.8f,.075f,j%2?Pine:Weed);
            }
        }
        for(int i=0;i<19;++i)
        {
            const float x=i%2?-15.f+float(7*i%15)*.68f:9.8f+(i*5%17)*.66f;
            const float z=-5.4f-(i*11%13)*.38f;
            const float d=.125f+.063f*(i*11%7);
            b.box(x,float(i%5)-3.f,z,d,d*.84f,d*1.66f,i%4?Slate:Bronze,29.f*i,63.f*i);
        }
    }

    void window(Brush& b,float x,int i)
    {
        // Electric classroom, wooden sash, transom and rolled shade.
        b.box(x,1.86f,1.37f,2.38f,.26f,1.98f,Plum);
        b.box(x,1.999f,1.37f,2.12f,.065f,1.76f,i==3 || i==7 ? 0xb56335:0xf3a952,0,0,0,true);
        b.box(x,2.074f,1.86f,2.13f,.091f,.085f,Slate);
        b.box(x+.41f,2.074f,1.38f,.082f,.091f,1.77f,Slate);
        b.box(x,2.11f,.414f,2.44f,.28f,.13f,Brass);
        b.box(x,2.06f,2.26f,2.27f,.151f,.126f,Bronze);
        b.box(x-.86f,2.10f,1.36f,.18f,.091f,1.74f,Carmine,0,-3);
        b.box(x+.96f,2.1f,1.36f,.12f,.091f,1.71f,Carmine,0,4);
        // The missing teacher's chair faces the other way. There is a
        // loop of red wool caught on the chair back.
        if(i==5)
        {
            b.box(x-.33f,2.13f,.96f,.19f,.10f,.97f,Night);
            b.box(x+.12f,2.13f,.75f,.74f,.11f,.15f,Night);
            b.box(x-.29f,2.23f,1.37f,.35f,.12f,.15f,0xf23321,0,6,0,true);
            b.box(x-.42f,2.225f,1.11f,.13f,.11f,.57f,0xf23321,0,-12,0,true);
        }
        else if(i==0 || i==1 || i==4 || i==6)
        {
            const float height=i==0 ? .38f:0.f;
            b.ball(x-.15f,2.13f,1.23f+height,.45f,.16f,.511f,Night);
            b.ball(x-.22f,2.13f,.74f+height*.5f,.83f,.16f,.86f+height,Night);
            b.box(x+.29f,2.21f,.68f,.87f,.11f,.36f,Slate,0,9.f);
        }
        else
        {
            for(int j=0;j<4;++j) b.box(x-.54f+j*.18f,2.13f,.76f,.156f,.15f,.34f+.10f*j,Weed,0,4.f*j);
        }
    }

    void board(Brush& b)
    {
        b.box(0,2.08f,1.37f,1.68f,.16f,2.68f,Brass);
        b.box(0,2.19f,1.37f,1.51f,.08f,2.45f,Pine);
        // Cast brass 6, with the same broken stroke as Hal's dial.
        const float X[]={.38f,-.15f,-.47f,-.47f,.34f,.46f,.46f,.24f,-.47f};
        const float Z[]={2.31f,2.27f,1.88f,.73f,.60f,.80f,1.24f,1.42f,1.42f};
        for(int i=0;i<8;++i) strip(b,X[i],Z[i],X[i+1],Z[i+1],2.29f,.171f,Ivory,true);
    }

    void roof(Brush& b)
    {
        b.box(0,0,2.60f,26.4f,4.36f,.33f,Pine);
        b.box(0,0,2.98f,24.9f,2.95f,.48f,Slate);
        for(int side:{-1,1})
        {
            b.box(0,side*1.76f,2.89f,25.44f,1.18f,.19f,Steel,0,0,side*27.f);
            b.box(0,side*2.16f,2.61f,26.51f,.16f,.113f,Brass);
        }
        // Clerestory and copper raised seams. Daylight just catches the
        // ridge running down the centre of the old lead roof.
        b.box(0,0,3.39f,18.67f,1.85f,.48f,Plum);
        b.box(0,0,3.67f,19.13f,2.11f,.212f,Bronze);
        for(int i=-6;i<=6;++i)
        {
            b.box(i*1.4f,.954f,3.396f,1.24f,.088f,.238f,0xba6737,0,0,0,true);
            b.box(i*1.4f,1.8f,2.94f,.056f,1.12f,.168f,Pine,0,0,27.f);
        }
        for(int i=0;i<Lamps;++i)
        {
            const float x=Lights[i];
            b.box(x,1.4f,3.87f,.12f,.15f,1.85f,Night);
            b.tube(x,1.58f,4.05f,1.12f,1.12f,.37f,Bronze,0,0,90);
            b.tube(x,1.82f,4.05f,.91f,.91f,.14f,Slate,0,0,90);
            b.cone(x,1.47f,4.68f,1.32f,1.27f,.46f,Pine);
        }
        b.tube(-10.43f,0,3.97f,.62f,.62f,2.2f,Bronze);
        b.tube(-10.43f,0,4.89f,.97f,.97f,.16f,Night);
        b.cone(-10.43f,0,5.15f,1.28f,1.28f,.42f,Steel);
        for(int i=0;i<5;++i)
        {
            const float x=8.66f+.77f*i;
            b.box(x,1.37f,3.28f,.85f,.94f,.63f,Plum,0,0,2.f*i);
            for(int j=0;j<3;++j)
            {
                const float t=float((i*3+j)%5);
                b.ball(x+.22f*j,1.43f,3.86f,.5f,.57f,.84f+t*.23f,j==0 ? Weed:Sprig,11.f*i,34.f-t*14.f);
            }
        }
        // A pollarded willow has taken root in the last roof box.
        strip(b,11.24f,3.61f,11.91f,5.46f,.45f,.29f,Plum);
        strip(b,11.91f,5.46f,10.35f,6.64f,.45f,.20f,Plum);
        strip(b,11.91f,5.46f,13.24f,6.24f,.45f,.22f,Plum);
        strip(b,11.91f,5.46f,12.60f,7.26f,.45f,.21f,Plum);
        for(int i=0;i<11;++i)
        {
            const float x=9.52f+i*.46f,z=7.42f-.18f*(x-12)*(x-12);
            b.ball(x,(i%3)*.6f,z,1.95f,1.85f,.95f+(i%4)*.27f,i%3==1?Sprig:Weed,float(18*i),12.f*i-60.f);
            b.ball(x+.38f,(i%3)*.61f,z-.87f,.32f,.52f,1.07f+(i%4)*.55f,i%2?Sprig:Weed,0,-6.f);
        }
    }
}

void coach(Brush& b)
{
    viaduct(b);
    bogie(b,-8.86f);
    bogie(b,8.86f);
    b.box(0,0,-.72f,26.02f,4.08f,.48f,Night);
    b.box(0,0,-.32f,24.34f,3.97f,.65f,Carmine);
    b.box(0,0,1.30f,24.08f,3.68f,2.87f,Pine);
    b.box(0,0,.175f,24.21f,4.14f,.24f,Bronze);
    b.box(0,0,-.45f,24.34f,4.13f,.084f,Brass);
    for(int i=0;i<8;++i) window(b,(i<4?-9.77f:2.09f)+(i%4)*2.56f,i);
    board(b);
    for(int side:{-1,1})
    {
        // Vestibuled ends with a folding door and its boarding steps.
        b.box(11.59f*side,0,1.03f,1.34f,3.89f,3.23f,Plum);
        b.box(11.59f*side,1.99f,1.53f,.88f,.11f,1.41f,0xdb814e,0,0,0,true);
        b.box(11.59f*side,2.12f,.89f,.09f,.14f,3.34f,Bronze);
        b.box(12.36f*side,0,1.06f,.57f,2.34f,3.43f,Night);
        for(int j=0;j<3;++j)
        {
            b.box(11.55f*side,2.17f+.19f*j,-.678f-.21f*j,1.41f,.31f,.115f,Bronze);
            b.box((12.85f+.25f*j)*side,0,1.05f,.12f,1.98f,3.18f,Slate);
        }
        b.box(13.58f*side,0,-.694f,.88f,.53f,.39f,Night);
        b.box(13.8f*side,0,-.66f,.23f,1.13f,.43f,Steel);
        for(int j=0;j<10;++j)
        {
            b.box((.72f+j)*side,2,-.22f,.88f,.08f,.26f,Plum);
            b.box((.72f+j)*side,2.064f,-.22f,.7f,.08f,.202f,Carmine);
        }
    }
    b.box(1.21f,0,-1.34f,4.45f,2.61f,.84f,Steel);
    b.tube(-3.6f,.39f,-1.32f,.87f,.87f,3.97f,Pine,0,90.f);
    for(int j=0;j<3;++j) b.box(-4.9f+j*1.32f,.4f,-1.32f,.148f,.92f,.91f,Bronze);
    roof(b);
}

void signal(Brush& b)
{
    b.ball(0,0,0,1.08f,.35f,1.08f,0xffb631,0,0,0,true);
    b.tube(0,.16f,0,.78f,.78f,.12f,0xffefab,0,0,90,true);
    b.box(0,.22f,0,.157f,.08f,1.55f,Ivory,0,0,0,true);
    b.box(0,.224f,0,1.41f,.08f,.137f,Ivory,0,0,0,true);
}

void pollen(Brush& b)
{
    for(int i=0;i<47;++i)
    {
        const float t=2.39996323f*i;
        const float x=std::cos(t)*(16.5f+.24f*(i%17));
        const float z=std::sin(t)*(6.6f+.41f*(i%11));
        const float d=.066f+.019f*(i%7);
        b.box(x,float(i%8)-4.f,z,d,d,d*1.91f,i%4 ? Haze:Ivory,0,float(i%21)-13.f,0,true);
    }
}
}
