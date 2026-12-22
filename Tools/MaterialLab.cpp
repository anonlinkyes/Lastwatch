// Original material studies for the Lastwatch workshop and river valley.
// The source is the recipe. All detail is evaluated at final resolution in
// periodic coordinates. There is no input photo, upscaling or stock library.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
#include "../Source/Lastwatch/MercyPrints.h"

namespace lab {
constexpr int N=4096;
constexpr float tau=6.28318530718f;
using u32=std::uint32_t;
using byte=std::uint8_t;
float mix(float a,float b,float t){return a+(b-a)*t;}
float sat(float x){return std::clamp(x,0.f,1.f);}
float ease(float x){return x*x*(3-2*x);}
float ramp(float a,float b,float x){return ease(sat((x-a)/(b-a)));}
float fraction(float x){return x-std::floor(x);}
float sq(float a){return a*a;}
float periodic(float x){return x-std::floor(x+.5f);}
u32 hash(u32 x,u32 y,u32 s=0) {
    u32 k=x*0xb5297a4du+y*0x68e31da4u+s*0x1b56c4e9u;
    k=(k^(k>>16))*0x21f0aaadu;
    k=(k^(k>>15))*0x735a2d97u;
    return k^(k>>15);
}
float unit(u32 h) { return float(h>>8)*(1.f/16777216.f); }
int wrap(int x,int s){return x<0 ? x+s : x>=s ? x-s : x;}
float noise(float u,float v,int a,int b,int seed=1) {
    const float x=fraction(u)*a,y=fraction(v)*b;
    const int ix=int(x),iy=int(y);
    const int jx=(ix+1==a?0:ix+1),jy=(iy+1==b?0:iy+1);
    const float sx=ease(x-ix),sy=ease(y-iy);
    return mix(mix(unit(hash(ix,iy,seed)),unit(hash(jx,iy,seed)),sx),
               mix(unit(hash(ix,jy,seed)),unit(hash(jx,jy,seed)),sx),sy);
}

struct Cell {
    float r2=100,edge=100,x=0,y=0,tone=0,salt=0;
    float radius() const { return std::sqrt(r2); }
    float seam() const { return std::sqrt(edge)-radius(); }
};
// Slightly irregular buried stones, pores, hide cells and rust islands.
Cell cell(float u,float v,int a,int b,int seed) {
    const float x=fraction(u)*a,y=fraction(v)*b;
    const int ix=int(x),iy=int(y);
    Cell c;
    for(int j=iy-1;j<=iy+1;++j) for(int i=ix-1;i<=ix+1;++i) {
        const u32 h=hash(wrap(i,a),wrap(j,b),seed);
        const float dx=x-i-.14f-.72f*float(h&255)/255;
        const float dy=y-j-.14f-.72f*float((h>>8)&255)/255;
        const float d=dx*dx+dy*dy;
        if(d<c.r2){
            c.edge=c.r2;
            c.r2=d; c.x=dx; c.y=dy;
            c.tone=float(h>>24)/255;
            c.salt=float((h>>16)&255)/255;
        } else c.edge=std::min(c.edge,d);
    }
    return c;
}
struct Ink {
    float red,green,blue,rough,height;
    void stain(float r,float g,float b,float t) {
        red=mix(red,r,t);green=mix(green,g,t);blue=mix(blue,b,t);
    }
};
// A few hairline fractures or submerged vessels can be read across an
// entire carving. Grow tapering polylines in both directions from each root.
// Bucket a segment into *all* tiles its skirt touches, wrapping its endpoints
// into that bucket's coordinates. The strokes stay continuous at both seams.
struct Channels {
    static constexpr int Grid=64;
    struct Stroke { float x,y,dx,dy,inv,w,delta; };
    std::array<std::vector<Stroke>,Grid*Grid> bins;
    u32 serial=0;
    bool soft;
    float random() { return unit(hash(++serial,soft ? 7001:7002)); }
    void segment(float x,float y,float dx,float dy,float w,float end) {
        const float skirt=std::max(w,end)*4.f;
        const auto cellIndex=[](float p){return int(std::floor(p*Grid));};
        const float ex=x+dx,ey=y+dy;
        const int x1=cellIndex(std::min(x,ex)-skirt),x2=cellIndex(std::max(x,ex)+skirt);
        const int y1=cellIndex(std::min(y,ey)-skirt),y2=cellIndex(std::max(y,ey)+skirt);
        for(int j=y1;j<=y2;++j) for(int i=x1;i<=x2;++i) {
            auto& bin=bins[(j&(Grid-1))*Grid+(i&(Grid-1))];
            bin.push_back({x-std::floor(float(i)/Grid), y-std::floor(float(j)/Grid),
                           dx,dy,1.f/(dx*dx+dy*dy),w,end-w});
        }
    }
    void grow(float x,float y,float angle,float length,float width,int depth) {
        const int count=std::max(3,int(length*(soft ? 118:72)));
        const float step=length/count;
        float previous=width, turn=0;
        for(int i=1;i<=count;++i) {
            const float remaining=1.f-float(i)/count;
            turn=(soft ? .8f:.29f)*turn+(soft ? .43f:1.51f)*(random()-.5f);
            const float a=angle+turn;
            const float dx=step*std::cos(a),dy=step*std::sin(a);
            const float size=width*(.065f+.935f*std::sqrt(remaining))*(.65f+.72f*random());
            segment(x,y,dx,dy,previous,size);
            x+=dx; y+=dy;
            previous=size;
            if(depth && remaining>.22f && random()<.19f) {
                const float split=(random()<.5f ? 1.f:-1.f)*(.49f+.94f*random());
                grow(x,y,a+split,(.17f+.32f*random())*length,size*.67f,depth-1);
            }
        }
    }
    // Fine straight cuts from brushing off grit across a hard face.
    // Several parallel scores are often from one pass with a dirty rag.
    struct Scrub {};
    explicit Channels(Scrub):soft(false) {
        serial=6143;
        for(int k=0;k<204;++k) {
            const float x=random(), y=random();
            const float angle=k%3 ? .73f*(random()-.5f) : tau*random();
            const float reach=.006f+.128f*sq(random());
            const int count=1+int(5.f*sq(random()));
            for(int j=0;j<count;++j) {
                const float a=angle+.026f*(random()-.5f);
                const float u=std::cos(a),v=std::sin(a);
                const float side=j*(.00057f+.00231f*random());
                const float along=(random()-.5f)*.53f*reach;
                const float px=x-v*side+u*along,py=y+u*side+v*along;
                const float length=reach*(.41f+.59f*random());
                const float radius=(1.19f+3.33f*sq(random()))/N;
                const float knee=.17f+.56f*random();
                const float dx=length*u,dy=length*v;
                segment(px,py,knee*dx,knee*dy,.14f*radius,radius);
                segment(px+knee*dx,py+knee*dy,(1-knee)*dx,(1-knee)*dy,radius,.09f*radius);
            }
        }
    }
    explicit Channels(bool vascular):soft(vascular) {
        const int runs=vascular ? 24 : 38;
        for(int i=0;i<runs;++i) {
            const float x=random(), y=random();
            const float a=soft ? tau*random() : tau*(.25f+.16f*(random()-.5f));
            const float width=(1.57f+3.8f*sq(random()))/N;
            const float length=.054f+.148f*sq(random());
            grow(x,y,a,length,width,2);
            grow(x,y,a+tau*.5f,length*(.27f+.82f*random()),width,1);
        }
    }
    float distance(float x,float y) const {
        // A tiny negative can round up to 1.0 during wrapping.
        x=fraction(x); y=fraction(y);
        if(x>=1.f)x=0;
        if(y>=1.f)y=0;
        float d=16;
        for(const auto& line:bins[int(y*Grid)*Grid+int(x*Grid)]) {
            const float dx=x-line.x,dy=y-line.y;
            const float t=sat((dx*line.dx+dy*line.dy)*line.inv);
            const float r2=sq(dx-t*line.dx)+sq(dy-t*line.dy);
            d=std::min(d,r2/sq(line.w+t*line.delta));
        }
        return std::sqrt(d);
    }
};
struct Sample {
    float u,v,mist,wash,chip,grain,dust,tooth;
    Sample(int x,int y) {
        u=(x+.5f)/N;v=(y+.5f)/N;
        mist= .53f*noise(u,v,5,5,40)+.30f*noise(u,v,11,11,94)+.17f*noise(u,v,27,27,85);
        wash= .53f*noise(u,v,28,28,13)+.29f*noise(u,v,61,61,51)+.18f*noise(u,v,106,120,22);
        chip= .57f*noise(u,v,177,196,43)+.43f*noise(u,v,385,385,37);
        grain=.52f*noise(u,v,750,750,12)+.48f*noise(u,v,1680,1680,16);
        dust=unit(hash(x,y,12));
        // Short oblique strokes, broken at the ends by the underlying wash.
        tooth=noise(u,v-u+.0022f*chip,79,360,44)*.57f+noise(u,v,156,652,88)*.43f;
    }
    Ink pine() const {
        // Wet pine cut along the grain. Annual rings flare around broken
        // branches. Narrow resin channels form in the latewood.
        float y=v+.022f*(noise(u,v,4,6,3)-.5f)+.012f*(noise(u,v,9,16,85)-.5f);
        float knot=0,knotInk=0,check=0;
        constexpr float scars[][3]={{.13f,.17f,.9f},{.68f,.53f,.64f},{.47f,.89f,.45f},{.83f,.27f,.58f}};
        for(const auto& center:scars) {
            float a=periodic(u-center[0]),b=periodic(v-center[1]);
            if(std::abs(b)>.125f||std::abs(a)>.29f) continue;
            float r=std::sqrt(sq(a*.62f)+sq(b+.1f*a))/center[2];
            const float d=ramp(.105f,.006f,r);
            y-=d*(b+.1f*a)*1.06f;
            knot=std::max(knot,ramp(.041f,.026f,r+.003f*(chip-.5f)));
            knotInk+=d*(.5f+.5f*std::cos(780*r+6*wash+1.4f*chip));
            check=std::max(check,d*ramp(.0009f,.00004f,std::abs(b+.124f*a+.0029f*(wash-.5f))));
        }
        y+=.0011f*(noise(u,v,33,83,88)-.5f)+.00036f*(chip-.5f);
        const float rings=74*y+1.75f*noise(u,y,3,23,912)+.28f*noise(u,y,7,63,8);
        const float summer=std::cos(tau*rings);
        const float fine=noise(u,y,18,1030,17);
        const float resin=ramp(.34f,.992f,summer);
        const float longSplit=ramp(.78f,.94f,noise(u,y,6,644,374)+.075f*chip);
        const float scratch=ramp(.76f,.97f,noise(u,y,75,1800,78));
        const float open=ramp(.53f,.93f,noise(u,y,22,381,9));
        const float pores=std::max(check,longSplit)*.85f+open*.34f;
        const float age=noise(u,y,3,16,929)*.6f+mist*.4f;
        const float light=.781f+.21f*(age-.5f)+.16f*(fine-.5f)+.063f*(tooth-.5f)+.058f*(grain-.5f)
                  -.102f*resin-.19f*knot-.12f*knotInk-.31f*pores+.126f*scratch+.034f*(dust-.5f);
        Ink p{light+.046f,light+.013f-.058f*resin,light-.039f-.083f*resin,
              .75f+.16f*(grain-.5f)-.155f*resin+.11f*pores, .78f*fine+1.1f*summer+.64f*scratch+
              .9f*tooth+1.38f*age+1.05f*wash+.24f*dust-4.4f*pores-1.4f*knotInk+.7f*grain};
        p.stain(light*.977f,light*1.01f,light*1.083f,.64f*ramp(.58f,.82f,age+.14f*chip));
        return p;
    }
    // A fox in its winter coat. Continuous brush grain under a layer of
    // curved guard hairs. Each stroke has its own bend, length and tip and
    // is sampled in the two neighbouring rows to wrap the ends cleanly.
    Ink guardHair() const {
        const float sway=.061f*(noise(u,v,6,5,901)-.5f)+.017f*(noise(u,v,15,11,899)-.5f);
        const float a=u+sway, b=v+.014f*(noise(u,v,7,18,900)-.5f);
        const float under=.48f*noise(a,b,140,22,904)+.37f*noise(a,b,488,65,903)+
                          .15f*noise(a,b,1186,184,907);
        const auto strokes=[&](int count,int rows,int seed){
            const float x=fraction(a)*count,y=fraction(b)*rows;
            const int i=int(x),j=int(y);
            float top=0, shade=0;
            for(int k=j-1;k<=j+1;k++)for(int h=i-1;h<=i+1;h++){
                const auto bits=hash(wrap(h,count),wrap(k,rows),seed);
                const float start=k+.12f+.76f*float(bits&255)/255;
                const float t=(y-start)/(.48f+.97f*float((bits>>8)&255)/255)+.5f;
                if(t<0 || t>=1)continue;
                const float l=float((bits>>16)&255)/255;
                const float mid=float(bits>>24)/255;
                const float bend=(l-.46f)*t*(1.05f-.65f*t);
                const float s=(x-h-.19f-.64f*mid-bend)/(.34f-.196f*t);
                const float life=ramp(0,.23f,t)*(1-ramp(.806f,1.f,t));
                top=std::max(top,life*(.52f+.48f*l)*sat(1.f-s*s));
                shade=std::max(shade,life*sat(1.f-sq(s-.86f)));
            }
            return top-.42f*shade;
        };
        const float tuft=strokes(114,26,919);
        const float hair=strokes(447,41,923);
        const float lint=(mist-.5f)*.135f+(under-.5f)*.331f+.018f*(dust-.5f);
        const float light=.735f+lint+tuft*.085f+hair*.134f;
        return {light+.018f,light,light-.019f+.023f*hair,
                .843f-.085f*hair-.041f*tuft+.043f*(grain-.5f),
                1.6f*under+.68f*tuft+.49f*hair+.098f*grain};
    }

    Ink shale() const {
        // Granite chips breaking through mud. Both embedded aggregate and
        // larger irregular river stones have a damp rim and chipped tops.
        const float x=u+.006f*wash+.0016f*chip, y=v+.006f*noise(u,v,40,40,104)+.00165f*grain;
        const Cell slab=cell(x,y,12,10,956);
        const Cell peb=cell(u+.00067f*grain,v+.00046f*tooth,62,58,72);
        const Cell grit=cell(u,v,292,265,107);
        const float erosion=.35f*mist+.42f*wash+.23f*chip;
        const float outcrop=ramp(.36f,.72f,slab.tone*.66f+.34f*mist+.092f*chip);
        const float slabFace=ramp(.025f,.118f,slab.seam()-.045f*(1-chip)-.14f*(1-outcrop))*outcrop;
        const float stone=ramp(.035f,-.017f,peb.radius()-(.039f+.32f*sq(peb.tone))+.026f*grain)*
                           ramp(.1f,.56f,peb.salt)*(1-.82f*slabFace);
        const float top=ramp(.12f,.33f,slab.seam())*slabFace;
        const float border=ramp(.03f,.0f,grit.seam())*.5f;
        const float bit=ramp(.25f,.14f,grit.radius())*ramp(.34f,.83f,grit.tone);
        const float bleed=ramp(.47f,.29f,peb.radius())*ramp(.62f,.9f,peb.tone);
        const float wet=ramp(.57f,.23f,mist+.22f*(wash-.5f));
        const float l=.746f+.38f*(erosion-.5f)+.128f*(grain-.5f)+.081f*(tooth-.5f)+.054f*(dust-.5f)+
             .226f*bit-.116f*border-.11f*wet-.165f*bleed;
        const float h=5.f*wash+1.97f*chip+.89f*grain+.40f*dust+1.6f*bit-.72f*border;
        Ink p{l+.035f,l,l-.06f,.855f-.39f*wet+.12f*(grain-.5f),h};
        const float quartz=.72f+.20f*(slab.salt-.5f)+.083f*top+.055f*bit+.245f*(chip-.5f)+.16f*(grain-.5f)+.078f*(tooth-.5f);
        p.stain(quartz*.962f,quartz,quartz*1.036f,slabFace);
        p.height=mix(h,12.f+8*top+1.95f*chip+1.12f*tooth+1.03f*grain+.32f*dust,slabFace);
        const float luma=.70f+.265f*peb.salt+.061f*(dust-.5f)+.127f*(grain-.5f);
        p.stain(luma,luma+.01f,luma+.046f,stone);
        p.height+=stone*(4.8f+3.5f*peb.tone-5.f*peb.radius())-.8f*bleed;
        p.rough=mix(p.rough,.71f+.29f*(grain-.5f),sat(slabFace+stone));
        return p;
    }
    Ink steel() const {
        // Bluing worn back to raw iron. Narrow burnishing marks stay bright
        // under raking light; diffuse rust colonizes the pits.
        const float cut=noise(u+.00051f*grain,v,29,1482,47);
        const float polish=.5f*noise(u,v,11,720,45)+.5f*cut;
        const float hair=noise(u,v+u,26,1642,302);
        const float nick=std::max(ramp(.846f,.931f,hair)*ramp(.32f,.62f,wash),ramp(.875f,.97f,cut));
        const Cell c=cell(u+.00038f*grain,v+.00081f*tooth,176,148,71);
        const float wear=.36f*mist+.34f*wash+.3f*chip;
        const float pit=ramp(.246f,.037f,c.radius()+.052f*grain)*ramp(.6f,.95f,c.tone);
        const float rust=ramp(.636f,.766f,wear+.11f*pit+.069f*(grain-.5f));
        const float raw=ramp(.31f,.06f,wear+.05f*(grain-.5f));
        const float l=.756f+.245f*(polish-.5f)+.22f*(wear-.5f)+.087f*(tooth-.5f)-.29f*pit
                         +.30f*nick+.094f*(grain-.5f)+.038f*(dust-.5f)+.2f*raw;
        Ink p{l-.035f,l,l+.035f,.415f+.33f*(chip-.5f)+.14f*(polish-.5f)-.18f*raw-.2f*nick,
              2.3f*mist+.75f*wash+.38f*chip+.28f*polish+.19f*grain+.13f*dust-1.25f*nick-2.4f*pit+2.4f*rust};
        p.stain(.99f-.23f*pit,.61f-.17f*pit,.38f-.14f*pit,rust*.97f);
        p.rough=mix(p.rough,.785f,rust);
        return p;
    }
    Ink snow() const {
        // Wind slab, ice crust and irregular cuts of a snowplough.
        const float broad=noise(u+.019f*mist,v+.018f*wash,7,11,944);
        const float eddy=noise(u+.044f*mist,v+.029f*mist,24,21,945);
        const float rib=(v+u+.048f*broad+.013f*eddy+.012f*mist+.0042f*wash)*16.f;
        const float lee=ramp(.5f,.98f,.5f+.5f*std::cos(tau*(rib+.08f*chip)));
        const float bank=.55f*broad+.28f*eddy+.17f*wash;
        const float hard=ramp(.53f,.79f,bank+.055f*grain);
        const float scratch=noise(u+.01f*eddy,v-u+.0017f*mist,12,215,972);
        const float crust=ramp(.88f,.963f,scratch)*hard;
        const float fleck=ramp(.838f,.952f,dust)*ramp(.66f,.79f,chip);
        const float brine=ramp(.196f,.017f,.70f*wash+.22f*chip+.08f*grain);
        const float press=lee*ramp(.18f,.75f,eddy);
        const float lum=.773f+(bank-.5f)*.222f+.054f*(tooth-.5f)+.105f*(grain-.5f)
                        +.082f*(chip-.5f)+.051f*press+.17f*fleck-.073f*crust-.22f*brine;
        const float blue=.06f*(1.f-ramp(.09f,.84f,bank));
        return {lum-blue,lum+.013f,lum+blue*.85f,
            .875f-.255f*hard-.25f*fleck+.106f*(dust-.5f)-.18f*crust,
            7.2f*bank+1.2f*wash+1.04f*press+1.33f*chip+.47f*grain+.164f*dust-.71f*crust-2.f*brine};
    }
    Ink shoal() const {
        // Exposed sand remembers currents that no longer flow here. Use a
        // periodic phase for the long ripples, not a single repeated stamp.
        const float wave=.082f*(mist-.5f)+.023f*(noise(u,v,15,14,115)-.5f)+.0098f*(wash-.5f);
        const float p=(v+wave)*32.f+.33f*std::sin(tau*(u*4+v*3+mist));
        const float fork=.5f+.5f*std::cos(tau*(p+.44f*std::cos(tau*(u*6+v*11+mist))));
        const float ripple=.5f+.5f*std::sin(tau*p);
        const float curl=mix(ripple,fork,ramp(.37f,.73f,mist));
        const float soft=noise(u,v,9,15,773)*.29f+.34f*wash+.37f*mist;
        const auto pebble=cell(u+.0015f*chip,v+.0017f*chip,68,62,2215);
        const float pop=ramp(.087f+.066f*pebble.tone,.032f,pebble.radius())*ramp(.41f,.67f,pebble.salt);
        const float iron=ramp(.88f,.99f,grain)*ramp(.33f,.53f,soft);
        const float grit=.26f*dust+.34f*grain+.40f*chip;
        const float sun=.744f+.15f*(curl-.48f)+.29f*(soft-.5f)+.27f*(grit-.5f)
                        +.124f*(tooth-.5f)-.15f*iron;
        Ink color{sun+.036f,sun+.009f,sun-.057f,.85f+.11f*grain-.11f*iron,
            1.48f*curl+1.26f*wash+1.65f*chip+7.61f*soft+.54f*grain+.19f*dust-iron+3.35f*pop};
        color.stain(.42f+.5f*pebble.tone,.34f+.58f*pebble.tone,.31f+.64f*pebble.tone,pop);
        color.rough-=pop*.15f;
        return color;
    }
    Ink salt() const {
        // A sunlit shelf seen through crests and stretched foam. Detail
        // travels in two directions at runtime to keep stationary shores.
        const float a=u+.038f*mist+.006f*wash,b=v+.047f*mist+.013f*wash;
        const auto basin=cell(a,b,16,21,112);
        const auto small=cell(b-.23f,a+wash*.012f,46,53,927);
        const float streak=noise(a,b-u,32,229,71);
        const float wave=noise(a,b,41,61,77);
        const float lip=ramp(.102f,.001f,basin.seam())*(.27f+.73f*small.tone);
        const float spray=ramp(.077f,.003f,small.seam())*ramp(.42f,.57f,wave);
        const float head=.5f+.5f*std::sin(tau*(18.f*b-3.f*std::cos(tau*(3*a+mist*.48f))*.091f));
        const float cap=ramp(.61f,.84f,.46f*streak+.29f*wave+.25f*head);
        const float foam=sat(.72f*lip+.37f*spray+.58f*cap);
        const float val=.58f+.14f*wave+.098f*streak+.105f*(mist-.5f)+.209f*foam+.026f*chip;
        return {val-.038f*(1-foam),val+.031f,val+.059f-.04f*foam,
            .19f+.127f*wash+.35f*foam,
            2.6f*wave+9.3f*mist+7.3f*head+4.12f*wash+2.8f*streak+.65f*tooth+.9f*spray+.69f*lip};
    }
    Ink bark() const {
        const float x=u+.005f*chip+.006f*wash+.043f*mist;
        const auto plate=cell(x,v+.018f*mist,67,16,4);
        const float peel=ramp(.021f,.167f,plate.seam());
        const float split=noise(x+.00037f*grain,v,411,14,384);
        const float layer=noise(x,v,135,32,817);
        const float ridge=ramp(.643f,.803f,split+.064f*wash);
        const float moss=ramp(.57f,.735f,.32f*wash+.39f*mist+.23f*chip+.06f*dust);
        const float value=.736f+.174f*(plate.tone-.5f)+.184f*(layer-.5f)+.25f*(tooth-.5f)
            +.195f*(peel-.5f)-.12f*ridge+.112f*(wash-.5f)+.09f*(grain-.5f);
        Ink color{value+.031f,value-.018f,value-.067f,.92f-.1f*ridge-.08f*split,
            4.f*peel+.78f*plate.tone+2.f*layer-.62f*ridge+.22f*dust+.51f*grain+1.41f*chip+1.35f*tooth};
        color.stain(.58f,.764f,.532f,moss*.81f);
        return color;
    }
    Ink oilskin() const {
        const float x=u+.0054f*noise(u,v,14,10,64)+.0021f*wash+.00038f*grain;
        const float y=v+.0097f*mist+.00153f*wash+.00033f*chip;
        const Cell c=cell(x,y,95,89,773);
        const float crease=ramp(.017f,.147f,c.seam());
        const float furrow=1-ramp(.007f,.086f,c.seam());
        const float scuff=ramp(.64f,.91f,grain+.26f*(chip-.5f))*ramp(.4f,.7f,wash);
        const float weave=.45f*std::sin(tau*601*x)+.55f*std::cos(tau*640*y);
        const float roll=.53f*noise(x,y,52,26,111)+.47f*wash;
        const float oil=ramp(.32f,.79f,mist+.27f*(roll-.5f));
        const float l=.816f+.17f*(c.tone-.5f)+.194f*(wash-.5f)+.135f*(tooth-.5f)-
                      .085f*(1-crease)-.11f*furrow+.026f*weave-.134f*oil+.16f*scuff+.055f*(dust-.5f);
        Ink p{l+.022f,l,l-.04f,.612f-.32f*oil+.21f*(grain-.5f)+.163f*scuff,
              1.07f*crease-.52f*furrow+4.4f*roll+.51f*grain+.14f*dust+.115f*weave+.79f*tooth+1.55f*chip};
        p.stain(l*.89f,l*.96f,l*1.098f,ramp(.54f,.73f,roll)*.73f);
        return p;
    }

    Ink husk() const {
        // The ivory bleaches at the surface. Interrupted splits run with
        // the fibre and branch where the old cortex turns porous.
        const float curl=noise(u,v,6,4,1234);
        const float x=u+.039f*(curl-.5f)+.012f*(noise(u,v,17,11,1235)-.5f)+.0021f*(wash-.5f);
        const float y=v+.047f*(mist-.5f)+.0082f*(noise(u,v,35,23,1236)-.5f);
        const float bed=.49f*noise(x,y,4,7,1237)+.31f*mist+.20f*wash;
        const float patina=ramp(.52f,.77f,bed+.084f*(chip-.5f));
        const float fibre=noise(x,y,138,15,1238)*.60f+noise(x,y,391,44,1239)*.40f;
        const float reed=x+.00048f*(chip-.5f);
        const float comb=noise(reed,y,782,88,1240);
        static const Channels splits(false);
        const float distance=splits.distance(x+.00064f*(chip-.5f),y);
        const float old=.43f+.57f*ramp(.22f,.73f,wash+.17f*(fibre-.5f));
        const float line=ramp(1.54f,.07f,distance)*old;
        const float halo=ramp(3.98f,.7f,distance)*old;
        const float craze=ramp(.828f,.951f,noise(x,y,517,27,1241)+.087f*(chip-.5f));
        const float spall=ramp(.54f,.75f,.46f*wash+.35f*chip+.19f*tooth)*halo;
        const float fracture=sat(line+.238f*craze+.211f*halo+.46f*spall);
        const float bare=ramp(.52f,.72f,.38f*mist+.36f*wash+.26f*fibre+.083f*halo);
        const auto pore=cell(reed,v,293,161,1244);
        const float canal=ramp(.151f,.037f,pore.radius()+.033f*(chip-.5f))*
                          ramp(.51f,.66f,pore.salt)*(.17f+.83f*bare);
        const float flake=ramp(.646f,.84f,.58f*tooth+.42f*chip);
        const float l=.842f+.243f*(wash-.5f)+.203f*(fibre-.5f)+.095f*(comb-.5f)
                     +.064f*(tooth-.5f)+.059f*(grain-.5f)+.063f*flake-.183f*patina-.065f*bare;
        Ink p{l+.021f,l-.037f*patina,l-.043f-.091f*patina,
              .66f+.102f*chip+.112f*bare+.12f*fracture+.073f*canal-.122f*flake-.043f*fibre,
              6.8f*bed+2.4f*wash+2.f*fibre+.82f*comb+.66f*tooth+.4f*chip+.22f*grain
              +.056f*dust+1.81f*halo-5.38f*fracture-2.85f*canal+.29f*flake};
        p.stain(l*.828f,l*.914f,l*1.035f,ramp(.19f,.76f,curl)*(.23f+.59f*bare));
        p.stain(.653f,.423f,.317f,.78f*halo);
        p.stain(.38f,.269f,.261f,sat(.92f*fracture+.54f*canal));
        return p;
    }

    Ink drowned() const {
        // Waterlogged hide buckles under pressure. Irregular bifurcating
        // contours, offset ridges and pools of translucent bruising keep
        // the folds continuous and let the direction change across a limb.
        const float pull=noise(u,v,4,3,1300);
        const float squeeze=noise(u,v,9,6,1301);
        const float x=u+.105f*(mist-.5f)+.035f*(squeeze-.5f)+.0032f*(wash-.5f);
        const float y=v+.126f*(pull-.5f)+.037f*(squeeze-.5f)+.004f*(wash-.5f);
        const float wet=.54f*noise(x,y,4,6,1302)+.27f*mist+.19f*wash;
        const float tide=noise(x,y,19,56,1303);
        const float drift=noise(x,y,12,26,1304);
        const float field=.51f*noise(x,y,6,20,1305)+.29f*drift+.20f*tide;
        const float slope=field-.49f+.007f*(chip-.5f)+.009f*(tooth-.5f);
        const float stress=ramp(.389f,.627f,.29f*mist+.18f*drift+.38f*noise(x,y,10,9,1306)+.15f*wash);
        const float crease=std::abs(slope);
        const float fold=ramp(.113f,.012f,crease)*(.116f+.884f*stress);
        const float line=ramp(.026f+.011f*stress,.002f,crease)*(.047f+.953f*stress);
        const float lip=ramp(.029f,.002f,std::abs(slope+.037f))*stress;
        const float open=ramp(.492f,.665f,.44f*wet+.38f*stress+.18f*wash)*line;
        const float ripple=noise(x,y,41,238,1307)*.59f+noise(x,y,66,432,1308)*.41f;
        const float bunch=noise(x,y,20,86,1311);
        const float welt=ramp(.69f,.91f,bunch)*ramp(.29f,.76f,wet+.16f*(chip-.5f));
        const float net=noise(x,y+x,121,594,1312)*.54f+noise(x,y-x,109,401,1313)*.46f;
        const float shed=ramp(.549f,.716f,.27f*wash+.24f*drift+.32f*bunch+.17f*chip);
        const float lipEdge=ramp(.772f,.875f,net)*shed;
        const float pleat=ramp(.688f,.91f,ripple)*(.38f+.62f*stress);
        static const Channels veins(true);
        const float film=ramp(.552f,.763f,.54f*squeeze+.27f*wash+.19f*chip);
        const float vein=veins.distance(u+.013f*(squeeze-.5f),v+.01f*(pull-.5f)+.00065f*(chip-.5f));
        const float vessel=ramp(3.82f,.09f,vein)*(.44f+.56f*ramp(.27f,.79f,wet));
        const float pebbled=noise(x,y,430,733,1310);
        const float puckered=ramp(.21f,.72f,.48f*pebbled+.33f*chip+.19f*grain);
        const float scurf=ramp(.686f,.86f,.49f*tooth+.33f*chip+.18f*grain);
        const float l=.774f+.32f*(wet-.5f)+.215f*(wash-.5f)+.19f*(ripple-.5f)
                     +.087f*(tooth-.5f)+.081f*(puckered-.5f)+.048f*(grain-.5f)
                     +.146f*lip-.136f*pleat+.078f*scurf-.132f*welt+.131f*(net-.5f)+.18f*lipEdge;
        Ink p{l-.028f,l+.014f,l+.014f,
              .646f-.249f*wet-.143f*fold-.078f*line-.08f*film+.089f*scurf+.083f*shed+.08f*(chip-.5f),
              16.f*wet+14.2f*field+4.8f*wash+3.2f*lip-12.4f*fold-4.5f*line-.9f*vessel
              +2.18f*ripple-1.37f*pleat+.62f*tooth+.75f*puckered+.113f*dust+.26f*grain
              +.891f*net-2.63f*welt+1.36f*lipEdge};
        p.stain(l*.676f,l*.862f,l*1.262f,ramp(.417f,.719f,.58f*pull+.42f*mist)*.89f);
        p.stain(l*1.134f,l*.965f,l*.778f,film*.85f);
        p.stain(l*1.065f,l*.922f,l*.853f,.61f*shed);
        p.stain(l*1.041f,l*.614f,l*1.051f,sat(.71f*fold+.16f*lip+.41f*welt));
        p.stain(.683f,.377f,.713f,sat(.54f*vessel+.805f*line));
        p.stain(.453f,.279f,.434f,.81f*open);
        return p;
    }

    Ink cinder() const {
        // Each scute grows from a staggered bed. The lower tips meet the
        // shoulders of the row beneath. Pressure shears whole groups rather
        // than repeating a grid of identical stamped scales.
        const float warp=noise(u,v,6,5,1401);
        const float drift=noise(u,v,4,3,1402);
        const float s=u+.117f*(drift-.5f)+.046f*(warp-.5f)+.0103f*(wash-.5f)+.0013f*(chip-.5f);
        const float t=v+.056f*(mist-.5f)+.034f*(noise(u,v,13,7,1403)-.5f)+.009f*(wash-.5f);
        constexpr int cols=9, rows=14;
        const float x=fraction(s)*cols,y=fraction(t)*rows;
        Cell shingle;
        for(int j=int(y)-2;j<=int(y)+2;++j) {
            const float rowX=x-(wrap(j,rows)%2)*.5f;
            const int first=int(std::floor(rowX))-2;
            for(int i=first;i<=first+4;++i) {
                const u32 h=hash(wrap(i,cols),wrap(j,rows),1404);
                const float dx=rowX-i-.5f-.47f*(float(h&255)/255-.5f);
                const float dy=y-j-.5f-.36f*(float((h>>8)&255)/255-.5f);
                const float lean=dx+.41f*dy*(float(h>>24)/255-.5f);
                const float cap=std::sqrt(.004f+sq(lean));
                const float grade=.735f+.55f*float((h>>16)&255)/255;
                const float dist=(sq(lean)+sq(dy+.61f*cap)+.12f*cap)*grade;
                if(dist<shingle.r2) {
                    shingle.edge=shingle.r2;
                    shingle.r2=dist;
                    shingle.x=lean; shingle.y=dy;
                    shingle.tone=float(h>>24)/255;
                    shingle.salt=float((h>>16)&255)/255;
                } else shingle.edge=std::min(shingle.edge,dist);
            }
        }
        const float d=shingle.seam();
        const float split=ramp(.061f,.003f,d);
        const float plate=ramp(.013f,.189f,d);
        const float edge=plate*ramp(.39f,.092f,d);
        const float crown=ramp(.004f,.57f,d);
        const float keel=ramp(.134f,.012f,std::abs(shingle.x+.062f*(wash-.5f)));
        const float wear=ramp(.36f,.71f,.41f*drift+.38f*wash+.21f*chip);
        const float arc=t+.047f*std::abs(shingle.x)+.004f*chip;
        const float growth=noise(s,arc,31,295,1405);
        const float rings=ramp(.635f,.907f,noise(s,arc,21,139,1408)+.072f*(tooth-.5f));
        const float flute=noise(s+.0034f*warp,t,239,46,1406);
        const auto grainCell=cell(s+.0016f*chip,t+.0014f*tooth,127,69,1407);
        const float check=ramp(.117f,.009f,grainCell.seam())*ramp(.39f,.65f,.54f*wash+.46f*chip);
        const float charred=ramp(.55f,.83f,.43f*warp+.35f*mist+.22f*chip);
        const float heat=ramp(.45f,.77f,.36f*warp+.36f*wash+.28f*chip);
        const float scuff=ramp(.687f,.884f,.58f*tooth+.42f*chip)*wear;
        const float l=.818f+.135f*(tooth-.5f)+.23f*(wash-.5f)+.062f*(grain-.5f)
                     -.284f*charred-.101f*check+.167f*scuff;
        const float face=l+.243f*(shingle.tone-.5f)+.164f*(shingle.y+.5f)+.106f*keel
                         +.168f*(growth-.5f)+.137f*(flute-.5f)-.115f*rings-.086f;
        const float oxide=edge*(.31f+.69f*wear)*(.61f+.39f*shingle.salt);
        Ink p{l-.089f,l-.22f,l-.17f,
              .786f-.162f*plate+.15f*charred-.18f*oxide+.082f*(chip-.5f)+.083f*check,
              6.2f*mist+3.7f*wash+8.7f*plate+7.6f*crown-2.3f*split
              +plate*(6.77f*shingle.y+5.44f*keel+2.6f*growth+1.2f*flute-1.27f*rings)
              -1.14f*check+.77f*tooth+.35f*chip+.22f*grain+.083f*dust};
        p.stain(face*.956f,face,face*(1.03f+.16f*charred),plate);
        p.stain(face*1.22f,face*1.013f,face*.629f,oxide);
        p.stain(.95f,.602f,.348f,heat*(1-plate)*.84f);
        p.stain(.38f,.254f,.293f,.91f*split);
        return p;
    }
    Ink saddle() const {
        // A right and left welt run up the outside edges of each glove.
        // U=.5 is the back of the hand, U=0 the contact side, V the length.
        const float cross=noise(u,v,12,9,1501);
        const float lift=noise(u,v,29,41,1502);
        const float s=u+.022f*(mist-.5f)+.006f*(wash-.5f)+.0011f*(chip-.5f);
        const float t=v+.028f*(cross-.5f)+.01f*(lift-.5f)+.0017f*(tooth-.5f);
        const float crown=std::cos(tau*(u-.5f));
        const float warmth=.49f*mist+.31f*cross+.2f*wash;

        // Wrinkles in loose leather taper at both ends, with a narrow
        // valley and a rounder, smoother lip on the loaded side. Do not
        // carry a crease all the way around the finger like a ring.
        struct Fold { float x,y,radius,tilt,bow,width,power; };
        constexpr Fold folds[]={
            {.447f,.157f,.116f, .092f, .027f,.013f,.52f},
            {.479f,.195f,.182f, .130f, .032f,.006f,.43f},
            {.536f,.361f,.188f,-.225f, .026f,.012f,.84f},
            {.591f,.400f,.148f,-.137f, .018f,.007f,.72f},
            {.366f,.397f,.104f, .322f,-.017f,.008f,.58f},
            {.456f,.590f,.159f, .118f,-.019f,.009f,.64f},
            {.522f,.652f,.208f, .203f,-.042f,.016f,.98f},
            {.626f,.687f,.115f, .019f,-.015f,.006f,.53f},
            {.474f,.704f,.121f, .081f,-.018f,.006f,.42f},
            {.427f,.850f,.136f,-.245f, .013f,.009f,.46f},
            {.059f,.206f,.161f, .358f,-.074f,.014f,.76f},
            {.913f,.284f,.124f,-.607f, .037f,.008f,.56f},
            {.956f,.417f,.167f, .492f, .064f,.015f,.84f},
            {.989f,.466f,.197f, .398f, .051f,.007f,.52f},
            {.103f,.505f,.095f,-.342f,-.022f,.012f,.69f},
            {.031f,.680f,.190f,-.341f,-.031f,.018f,.87f},
            {.948f,.761f,.146f,-.133f,-.011f,.009f,.69f},
            {.034f,.900f,.132f, .273f, .028f,.006f,.52f}
        };
        float crease=0,lip=0;
        for(const auto& f:folds) {
            const float x=periodic(u-f.x);
            if(std::abs(x)>=f.radius) continue;
            const float d=sq(x/f.radius);
            const float a=(1-d)*(.85f+.3f*cross);
            const float z=periodic(v-f.y-x*f.tilt-d*f.bow+.012f*(wash-.5f)+.005f*(lift-.5f)
                                  +.0011f*(chip-.5f));
            if(std::abs(z)>.069f) continue;
            const float q=z/(f.width*(.36f+.67f*a));
            const float fold=a*f.power;
            crease=std::max(crease,fold*(.56f*ramp(1.53f,.02f,std::abs(q))+
                                         .44f*ramp(.49f,0.f,std::abs(q))));
            lip=std::max(lip,fold*std::max(ramp(1.88f,0.f,std::abs(q-1.43f)),
                                            .47f*ramp(1.16f,0.f,std::abs(q+1.09f))));
        }

        // Broken pebbles of full-grain hide transition into the smoother
        // burnished areas where the palm rubs on the stock and sling.
        const Cell surface=cell(s,t,156,94,1503);
        const Cell pore=cell(s+.00061f*tooth,t,486,282,1504);
        const float rubbing=ramp(.39f,.73f,.51f*mist+.32f*wash+.17f*chip-.085f*crown+.18f*lip);
        const float grainEdge=ramp(.194f,.004f,surface.seam())*(.95f-.54f*rubbing);
        const float pillow=ramp(.03f,.46f,surface.seam())*(1.f-.62f*rubbing);
        const float hole=ramp(.233f,.039f,pore.radius())*ramp(.47f,.79f,pore.tone);
        const float splits=ramp(.133f,.01f,pore.seam())*ramp(.27f,.65f,chip);
        const float fibres=noise(s,t+.002f*wash,301,945,1505);
        const float scratch=ramp(.70f,.91f,.61f*tooth+.39f*fibres)*ramp(.42f,.82f,wash);
        const float l=.743f+.236f*(warmth-.5f)+.104f*(wash-.5f)+.126f*(tooth-.5f)
            +.098f*(chip-.5f)+.051f*(grain-.5f)+.029f*(dust-.5f)
            +.114f*rubbing+.112f*lip-.263f*crease+.036f*pillow-.102f*grainEdge
            -.173f*hole-.059f*splits+.145f*scratch;
        Ink p{l+.025f,l,l-.046f,
            .67f-.206f*rubbing+.099f*crease+.057f*grainEdge+.159f*hole+.13f*(chip-.5f)
                +.066f*(fibres-.5f)-.089f*lip,
            5.2f*mist+2.1f*lift+.97f*wash+3.84f*lip-8.97f*crease+.38f*chip
                +1.18f*pillow-.92f*grainEdge-1.04f*hole-.41f*splits+
                .32f*fibres+.17f*grain+.13f*dust-.31f*scratch};
        p.stain(.989f,.918f,.798f,.42f*scratch+.132f*rubbing);
        p.stain(.43f,.368f,.327f,.49f*crease);

        // Recessed edge with a saddle stitch on the dorsal panel.
        // Slight irregularity in pitch, insertion angle and thread lay.
        const float hand=u<.5f ? 1.f:-1.f;
        const float drift=noise(0,v,1,4,hand>0 ? 1506:1507);
        const float x=(u-(hand>0 ? .239f:.761f))*hand+.029f*(drift-.5f)+.0024f*(wash-.5f);
        if(std::abs(x)<.048f) {
            const float border=ramp(.0047f,.0005f,std::abs(x));
            const float bead=ramp(.0091f,.001f,std::abs(std::abs(x)-.0063f));
            const float groove=ramp(.0088f,.002f,std::abs(x-.015f));
            const float shadow=ramp(.0081f,.0021f,std::abs(x));
            const float wear=.36f+.64f*wash;
            p.height+=3.5f*bead-7.f*border-1.75f*groove;
            p.stain(.967f,.869f,.711f,.62f*bead*wear);
            p.stain(.318f,.287f,.248f,.47f*shadow+.52f*border+.36f*groove);
            p.rough+=.144f*border-.187f*bead*wear;
            constexpr float stitches=27.f;
            const float y=v+.009f*(noise(0,v,1,13,1510)-.5f)+(hand>0 ? .016f:0.f);
            const float j=fraction(y)*stitches;
            const float off=j-std::floor(j)-.5f;
            const float weight=unit(hash(unsigned(j),hand>0 ? 1:2,1511));
            const float dx=x-.015f-.0047f*off-.0011f*(weight-.5f);
            const float awl=ramp(.0055f,.0014f,std::sqrt(sq(x-.015f)+sq((.5f-std::abs(off))*.025f)));
            const float cut=ramp(.51f,.35f,std::abs(off));
            const float thread=ramp(.00265f,.00142f,std::abs(dx))*cut;
            const float ply=std::sin(tau*(7.5f*off+dx*155.f)+.31f*grain);
            const float yarn=.914f+.068f*ply+.105f*(weight-.5f)+.076f*(grain-.5f);
            p.height-=4.21f*awl;
            p.height+=thread*(1.75f+2.4f*ramp(.0025f,.0001f,std::abs(dx))+.39f*ply);
            p.stain(.287f,.247f,.22f,.82f*awl);
            p.stain(yarn+.062f,yarn,yarn-.113f,thread);
            p.rough=mix(p.rough,.728f+.082f*ply,thread);
        }
        return p;
    }

    Ink flint() const {
        // Fresh bluing has a fine, directional wheel finish under the
        // oxide. Slightly off-axis hand polishing and oily wipes break
        // the reflection up without turning the receiver into rusty scrap.
        const float wheel=.47f*noise(u,v,7,778,1611)+.31f*noise(u,v,29,1548,1612)
                         +.22f*noise(u,v+.00021f*chip,43,2048,1613);
        const float strokes=noise(u,v+.079f*(mist-.5f),18,138,1614);
        const float wipe=.46f*mist+.37f*strokes+.17f*tooth;
        const float oil=ramp(.513f,.744f,.57f*wipe+.3f*wash+.13f*chip);
        const float slant=noise(u,v+u+.023f*wash,17,169,1619);
        const float buff=ramp(.533f,.76f,.52f*mist+.18f*slant+.17f*strokes+.13f*chip);

        // Local UV borders coincide with the hard edges of a machined
        // face at Pitch=1. Smooth the peak over the wrap. Bites taken out
        // of the finish cross the boundary, so both edges remain seamless.
        const float du=std::abs(periodic(u)),dv=std::abs(periodic(v));
        const float edge=std::min(du*1.38f,dv);
        const float corner=ramp(.14f,.0f,std::max(du*1.38f,dv));
        const float contact=.32f*mist+.31f*wash+.17f*chip+.12f*tooth+.08f*grain;
        const float width=.004f+.056f*sq(ramp(.29f,.71f,contact))+.029f*corner;
        const float strip=ramp(1.21f,.13f,edge/width);
        const float polish=ramp(2.81f,.16f,edge/width);
        const float rub=ramp(.604f,.790f,.44f*wipe+.32f*wash+.16f*chip+.08f*tooth);
        const float bright=strip*(.29f+.71f*ramp(.276f,.63f,contact));
        const float fresh=sat(bright+.47f*rub+.32f*buff);

        // Concentrate the scars into short dragged groups. A lifted burr
        // catches the sky on one side of the darker incised line.
        static const Channels scores{Channels::Scrub{}};
        const float mark=scores.distance(u+.00021f*chip,v+.00015f*dust);
        const float bare=ramp(1.18f,.14f,mark);
        const float burr=ramp(.96f,.16f,std::abs(mark-1.18f));
        const float score=(.53f+.47f*wash)*bare;
        const float fringe=ramp(1.5f,.05f,std::abs(mark-1.45f))*(.62f+.38f*chip);
        const float strop=ramp(.805f,.962f,noise(u,v,27,1288,1616)+.065f*(grain-.5f));
        const float glaze=.42f*oil+.58f*(1-polish);

        // Pitting is sparse, deepest in the old finish. Grain-scale
        // pores follow the same cloudy mask as the larger corrosion.
        const float w=u+.00236f*(wash-.5f)+.00077f*(grain-.5f);
        const float z=v+.00283f*(chip-.5f)+.00082f*(tooth-.5f);
        const auto pock=cell(w,z,177,101,1617);
        const auto pore=cell(u+.00029f*chip,v+.00051f*grain,582,369,1618);
        const float stain=ramp(.479f,.714f,.53f*wash+.23f*mist+.24f*chip);
        const float age=ramp(.51f,.87f,pock.tone)*(.22f+.78f*stain)*(.46f+.54f*glaze);
        const float d=pock.radius()/(.53f+.65f*pock.salt);
        const float pit=age*ramp(.271f,.048f,d);
        const float rim=age*ramp(.096f,.01f,std::abs(d-.206f));
        const float freckle=ramp(.17f,.03f,pore.radius())*ramp(.6f,.96f,pore.salt)*(.44f+.56f*stain);
        const float oxide=age*ramp(.341f,.065f,d)*ramp(.65f,.96f,pock.salt);

        const float l=.758f+.222f*(wheel-.5f)+.267f*(wipe-.5f)+.235f*(wash-.5f)
            +.083f*(chip-.5f)+.091f*(grain-.5f)+.029f*(dust-.5f)
            -.113f*oil-.46f*pit-.284f*freckle+.11f*rim+.042f*polish+.062f*strop
            -.157f*fringe+.083f*buff*(slant-.5f);
        Ink p{l-.021f,l,l+.023f,
            .452f+.177f*(wheel-.5f)+.213f*(wash-.5f)+.081f*(grain-.5f)
                +.073f*(slant-.5f)+.068f*fringe
                -.185f*oil-.094f*polish+.283f*pit+.152f*freckle+.106f*oxide,
            .74f*mist+.31f*wash+.419f*wheel+.39f*strokes+.121f*grain+.106f*dust
                -.13f*strop-.7f*polish-1.75f*strip-.43f*bright-.25f*rub
                -3.45f*pit+.32f*rim-1.21f*freckle-1.86f*score+.41f*burr};
        p.stain(.567f,.661f,.826f,oil*.48f);
        p.stain(.754f,.581f,.438f,oxide*.78f);
        const float steel=.964f+.172f*(wheel-.5f)+.095f*(tooth-.5f)-.164f*pit-.112f*freckle;
        p.stain(steel+.013f,steel,steel-.023f,fresh);
        p.stain(1.f,.992f,.935f,sat(1.18f*score+.15f*burr+.36f*strop));
        p.rough=mix(p.rough,.254f+.087f*(wheel-.5f)+.054f*chip,sat(fresh+.91f*score+.55f*strop));
        return p;
    }
    // A twelve to sixteen centimetre patch. Shallow pits, freckles, small
    // changes of undertone and broken skin lines. The complexion itself
    // comes from the artist's palette on each face.
    Ink weathered() const {
        const float du=noise(u,v,6,7,54)-.5f,dv=noise(v,u,11,6,73)-.5f;
        const float a=u+.016f*du+.0012f*wash, b=v+.011f*dv+.0012f*chip;
        const Cell pores=cell(a,b,358,327,218);
        const Cell patches=cell(u,v,36,42,237);
        const float pits=ramp(.21f,.036f,pores.radius())*(.43f+.57f*pores.salt);
        const float flakes=ramp(.098f,.012f,pores.seam())*ramp(.22f,.81f,chip);
        const float dots=ramp(.85f,.966f,patches.tone)*ramp(.031f+.284f*patches.salt,.021f,
            patches.radius()+.047f*(grain-.5f))*ramp(.36f,.62f,mist);
        const float vein=noise(u+v+.012f*du,v,39,27,567);
        const float fold=ramp(.71f,.9f,noise(a,b+u,18,343,49)+.058f*dust)*ramp(.27f,.8f,wash);
        const float pigment=.779f+.087f*(wash-.5f)+.071f*(grain-.5f)+.061f*(chip-.5f)
            +.041f*(dust-.5f)-.074f*fold-.21f*pits-.059f*flakes-.247f*dots;
        return {pigment+.087f*du+.056f*(mist-.5f),pigment-.046f*du,
            pigment-.084f*du+.065f*(vein-.5f),.62f+.186f*(mist-.5f)+.087f*fold,
            .093f*grain+.12f*wash-.29f*pits-.075f*flakes-.126f*fold+.038f*dust};
    }
    // Broken herringbone. Every warp crosses two threads, then goes
    // underneath two. Stagger the reversal at each selvage.
    Ink twill() const {
        float x=(u+.0023f*noise(u,v,17,11,751)+.00062f*wash)*448.f;
        float y=(v+.0026f*noise(u,v,10,15,631)+.00078f*chip)*384.f;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const int k=i%28,zig=k<14?k:27-k;
        const bool over=((j+zig)&3)<2;
        const float warp=std::sqrt(sat(1.f-4.f*sq(fraction(x)-.5f)));
        const float weft=std::sqrt(sat(1.f-4.f*sq(fraction(y)-.5f)));
        const float nap=over?warp:weft,cross=over?weft:warp;
        const float lift=nap*(.68f+.32f*cross);
        const float d=over?noise(u,v,448,46,419):noise(u,v,61,384,451);
        const float fibre=std::sin(tau*(3.f*(over?x:y)+.28f*grain));
        const float scuff=ramp(.73f,.92f,tooth+.131f*chip+.076f*mist);
        const float ink=.497f+.296f*lift+.094f*cross+.069f*fibre+.10f*(dust-.5f)
            +.133f*(d-.5f)+.124f*(mist-.5f)+.147f*(wash-.5f)+scuff*.114f;
        const float tint=over?.027f:-.024f;
        return {ink+tint+.031f*scuff,ink,ink-tint,.91f-.19f*d+.048f*grain,
                .497f*lift+.19f*cross+.073f*fibre+.155f*grain+.28f*tooth+.227f*scuff};
    }
    // Crumbling lime render, applied in several passes, washed by the old
    // river. Use broken fracture lines and a few exposed sand inclusions.
    // Four and a half metres of river gravel trampled into muddy clay.
    // Anchor the pebble field independently of road alignment. Wheel ruts
    // come from the geometry and can cross these grains at any angle.
    Ink cartRoad() const {
        const float x=u+.0021f*(chip-.5f)+.0015f*(tooth-.5f);
        const float y=v+.0023f*(tooth-.5f)+.0014f*(mist-.5f);
        const Cell nodule=cell(x,y,55,62,1691);
        const Cell sand=cell(x,y,235,267,1285);
        const Cell silt=cell(u+.011f*(wash-.5f)+.003f*chip,v+.008f*(tooth-.5f),26,31,1063);
        const float patch=ramp(.35f,.69f,mist*.44f+wash*.34f+tooth*.22f);
        const float radius=nodule.radius()-.08f*(grain-.5f);
        const float gravel=ramp(.23f,.12f,radius-.18f*nodule.tone)*ramp(.055f,.17f,nodule.seam())
                          *ramp(.19f,.53f,nodule.salt+.19f*patch-.1f);
        const float crumb=ramp(.35f,.09f,sand.radius()-.094f*(dust-.5f))*ramp(.43f,.79f,sand.tone);
        const float fracture=ramp(.044f,.003f,silt.seam())*ramp(.53f,.76f,
                            .37f*mist+.53f*silt.tone+.1f*wash)*(.6f+.4f*chip);
        const float moss=ramp(.55f,.683f,.54f*mist+.17f*wash+.24f*chip+.05f*tooth)*(.48f+.52f*grain);
        const float sink=ramp(.04f,.41f,radius)*ramp(.63f,.24f,radius)*ramp(.23f,.47f,nodule.salt);
        const float dull=.416f+.149f*mist+.201f*wash+.118f*chip+.076f*grain+.06f*tooth+.051f*dust
                          -.119f*sink-.212f*fracture;
        const float shade=.62f*dull+.176f;
        Ink k{dull*1.018f,dull*.989f,shade+.043f,
            .62f+.23f*wash+.135f*grain-.19f*patch,
            .38f*mist+.11f*tooth+.18f*wash+.21f*chip+.108f*grain+.058f*dust-.17f*fracture-.14f*sink};
        k.stain(.39f,.59f,.32f,moss);
        k.stain(.68f+.26f*sand.salt,.647f+.29f*sand.salt,.60f+.26f*sand.salt,crumb*.77f);
        k.height+=.151f*crumb+.016f*moss;
        const float value=.418f+.269f*nodule.tone+.23f*wash+.073f*dust;
        const float cool=ramp(.38f,.71f,nodule.salt);
        k.stain(value*(1.f-.09f*cool),value*(.91f+.09f*cool),value*(.86f+.23f*cool),gravel);
        k.height+=gravel*(.396f-.49f*radius+.11f*chip+.118f*nodule.tone);
        k.rough=mix(k.rough,.39f+.29f*chip,gravel);
        return k;
    }
    Ink lime() const {
        const float a=u+.019f*(wash-.5f)+.007f*tooth+.0017f*grain;
        const float b=v+.018f*(chip-.5f)+.015f*(noise(u,v,12,17,699)-.5f);
        const Cell slab=cell(a,b,7,9,511);
        const Cell stones=cell(a,b,306,292,571);
        const float shadow=ramp(.32f,.73f,chip);
        const float seam=ramp(.019f,.001f,slab.seam())*ramp(.48f,.76f,mist+.18f*wash);
        const float dry=noise(u+v,v+.016f*(mist-.5f),22,73,717);
        const float plaster=.39f*mist+.22f*wash+.15f*tooth+.14f*chip+.1f*grain;
        const float lost=ramp(.361f,.286f,plaster+.13f*(dry-.5f));
        const float lime=ramp(.42f,.85f,grain+.11f*chip);
        const float grit=ramp(.48f,.14f,stones.radius())*stones.salt;
        const float line=ramp(.82f,.93f,noise(u,v-u+.002f*chip,14,314,116)+.1f*dry);
        const float c=.738f+.51f*(plaster-.5f)+.101f*(dry-.5f)+.076f*(dust-.5f)+.092f*(lime-.42f)
            +.117f*(grit-.38f)-.178f*lost-.094f*line-.337f*seam;
        return {c+.048f*lost+.021f*shadow,c,c-.079f*lost-.06f*shadow,.85f+.11f*dry-.07f*lime,
            .3f*dust+.37f*grit+1.33f*plaster+.28f*lime+.89f*wash-1.4f*lost-.26f*line-1.09f*seam};
    }
    // Old ferry enamel. Islands of bare metal beneath lifted paint,
    // fine crazing, rust blooms and pale vertical mineral streaks.
    Ink ferryPaint() const {
        const float runoff=noise(u+.004f*mist,v,331,7,672);
        const float streak=noise(u+.007f*wash,v,83,4,323);
        const float t=.38f*mist+.28f*wash+.12f*chip+.11f*tooth+.07f*grain+.04f*runoff;
        const float loss=ramp(.358f,.304f,t);
        const float lifted=ramp(.067f,.0f,std::abs(t-.338f));
        const Cell scale=cell(u+.008f*wash+.00082f*grain,v+.006f*chip,64,56,93);
        const float craze=ramp(.063f,.016f,scale.seam())*ramp(.523f,.317f,t);
        const float scrape=ramp(.78f,.91f,noise(u-v,v+.0012f*tooth,18,777,294)+.061f*grain);
        const float salt=ramp(.65f,.89f,runoff+.22f*streak)*ramp(.36f,.77f,noise(u,v,25,17,129));
        const float g=.724f+.52f*(t-.5f)+.11f*(dust-.5f)+.118f*salt+.189f*scrape
            +.11f*lifted-.214f*craze-.11f*loss;
        Ink out={g-.017f,g+.01f,g+.025f,.46f+.148f*chip+.171f*loss-.23f*scrape,
            .122f*dust+.3f*grain+.37f*wash-.662f*loss+.384f*lifted-.46f*craze-.19f*scrape};
        out.stain(.78f+.093f*grain,.46f+.186f*chip,.293f+.128f*grain,loss*.91f);
        return out;
    }
};
struct Pixel {byte b,g,r,a;};
byte unit8(float f){return byte(sat(f)*255.f+.5f);}
Pixel paint(float r,float g,float b,float a=1){return {unit8(b),unit8(g),unit8(r),unit8(a)};}
using Path=std::filesystem::path;
void save(Path path,const std::vector<Pixel>& pixels,int size) {
    std::array<byte,18> header{};
    header[2]=2; header[12]=byte(size&255);header[13]=byte(size>>8);
    header[14]=header[12];header[15]=header[13];header[16]=32;header[17]=40;
    std::ofstream f(path,std::ios::binary);
    f.write(reinterpret_cast<char*>(header.data()),18);
    f.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*sizeof(Pixel));
    if(!f)throw std::runtime_error("Cannot write texture");
}
template<class F> void rows(int count,F fun){
    std::atomic<int> cursor{0};
    std::vector<std::thread> jobs;
    for(int i=0;i<count;++i) jobs.emplace_back([&] {
        for(;;) {
            int y=cursor.fetch_add(1);
            if(y>=N)break;
            fun(y);
        }
    });
    for(auto& t:jobs)t.join();
}
// Four independent, tileable light fields for the conjunction sky. Red is
// stratified water vapour, green is a small-scale curl, blue contains cloud
// rims and glacial fissures, and alpha holds a sparse star catalogue.
void heavens(Path dest,int threads){
    std::vector<Pixel> sky(N*N);
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            const float u=(x+.5f)/N,v=(y+.5f)/N;
            const float du=.030f*(noise(u,v,9,8,74)-.5f)+.008f*(noise(u,v,27,26,151)-.5f);
            const float dv=.035f*(noise(u,v,12,10,312)-.5f)+.004f*(noise(u,v,39,34,981)-.5f);
            const float a=u+du,b=v+dv;
            const float big=.48f*noise(a,b,7,6,35)+.26f*noise(a,b,15,13,68)+
                .145f*noise(a,b,33,29,24)+.066f*noise(a,b,76,67,115)+
                .032f*noise(a,b,137,158,224)+.017f*noise(a,b,362,311,116);
            const auto m=cell(a,b,26,24,724);
            const auto n=cell(a+dv,b-du,67,64,168);
            const float curl=.31f*sat(1.f-m.radius())+.17f*sat(1.f-n.radius())+
                .32f*noise(a,b,39,38,25)+.13f*noise(a,b,113,103,14)+
                .045f*noise(a,b,241,239,311)+.025f*noise(a,b,699,711,142);
            const float billow=.52f*sat(1.f-m.radius())+.19f*sat(1.f-n.radius())+
                .115f*noise(a,b,41,38,981)+.09f*noise(a,b,181,220,420)+
                .044f*noise(u,v,453,512,41)+.041f*noise(a,b,981,976,12);
            const auto point=cell(u,v,145,145,38);
            const float d=point.radius()*(53.f-38.f*point.salt);
            const float star=point.tone<.63f ? 0.f :
                ramp(.63f,.98f,point.tone)*(.86f*std::exp(-d*d)+.14f*std::exp(-.13f*d*d));
            sky[y*N+x]=paint(.5f+(big-.5f)*1.29f,curl,billow,star);
        }
    });
    save(dest/"T_Conjunction.tga",sky,N);
    std::cout<<"Conjunction  "<<N<<"x"<<N<<"  cloud fields and starlight ready"<<std::endl;
}
void make(Path dest,int threads,int id){
    using Proc=Ink(Sample::*)() const;
    struct Study{const char* name;Proc bake;float relief;};
    const Study all[]={{"RiverShale",&Sample::shale,.62f},{"PitchPine",&Sample::pine,.78f},
        {"BlueIron",&Sample::steel,.48f},{"Oilskin",&Sample::oilskin,.79f},
        {"SnowSlab",&Sample::snow,.43f},{"TidalSand",&Sample::shoal,.57f},
        {"SaltTide",&Sample::salt,.62f},{"BurntBark",&Sample::bark,.54f},
        {"Husk",&Sample::husk,.65f},{"Brine",&Sample::drowned,.67f},
        {"Cinder",&Sample::cinder,.54f},
        {"Saddle",&Sample::saddle,.67f},{"Flint",&Sample::flint,.61f},
        {"GuardHair",&Sample::guardHair,.76f},
        {"WeatheredSkin",&Sample::weathered,.53f},{"Herringbone",&Sample::twill,.77f},
        {"Limewash",&Sample::lime,.87f},{"FerryEnamel",&Sample::ferryPaint,.84f},
        {"CartTrack",&Sample::cartRoad,.94f}};
    const Study job=all[id];
    std::vector<Pixel> color(N*N),normal(N*N);
    std::vector<float> h(N*N);
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            const auto ink=(Sample(x,y).*job.bake)();
            color[y*N+x]=paint(ink.red,ink.green,ink.blue,ink.rough);
            h[y*N+x]=ink.height;
        }
    });
    rows(threads,[&](int y){
        const auto at=[&](int a,int b){return h[(b&(N-1))*N+(a&(N-1))];};
        for(int x=0;x<N;++x){
            // Sobel derivative of surface in texels, including wrapped edges.
            float a=0,b=0;
            for(int k=-1;k<=1;++k){
                const float t=(k==0?.25f:.125f);
                a+=(at(x-1,y+k)-at(x+1,y+k))*t*job.relief;
                b+=(at(x+k,y-1)-at(x+k,y+1))*t*job.relief;
            }
            const float f=.5f/std::sqrt(1+a*a+b*b);
            normal[y*N+x]=paint(.5f+a*f,.5f+b*f,.5f+f);
        }
    });
    const std::string stem="T_"+std::string(job.name);
    save(dest/(stem+"_CR.tga"),color,N);
    save(dest/(stem+"_N.tga"),normal,N);
    std::cout<<job.name<<"  "<<N<<"x"<<N<<"  color/roughness + tangent normal ready"<<std::endl;
}
}
namespace lab {
#include "Letterpress.inl"
#include "MercyPaper.inl"
}
int main(int argc,char** argv){
    if(argc==4 && std::string(argv[3])=="paper"){
        lab::paper::make(argv[1],std::clamp(std::atoi(argv[2]),1,12));
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="track"){
        lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),18);
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="signs"){
        lab::press::make(argv[1],std::clamp(std::atoi(argv[2]),1,12));
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="mercy"){
        for(int i=14;i<18;++i)lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),i);
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="sky"){
        lab::heavens(argv[1],std::clamp(std::atoi(argv[2]),1,12));
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="world"){
        for(int i=4;i<8;++i)lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),i);
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="hide"){
        for(int i=8;i<11;++i)lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),i);
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="gear"){
        for(int i=11;i<13;++i)lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),i);
        return 0;
    }
    if(argc==4 && std::string(argv[3])=="pelt"){
        lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),13);
        return 0;
    }
    if(argc!=3)return 2;
    for(int i=0;i<4;++i)lab::make(argv[1],std::clamp(std::atoi(argv[2]),1,12),i);
    return 0;
}
