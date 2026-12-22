// Original lettering, stamps and relief for the 31 trades at Mercy.
// Included by the offline MaterialLab inside its lab namespace.
// An atlas tile occupies 1024 x 512 texels. Rasterise vertically at 2x,
// then put the tile on a roughly 4:1 fascia in the game.
namespace press {
constexpr int W=1024,H=512;
using Tint=unsigned;
constexpr Tint gold=0xEBB963, paper=0xFFEAC0,black=0x1B1D20,ivory=0xFFF3C5;
struct Trade {const char* name; const char* motto; Tint main,field;};
constexpr Trade order[]={
    {"GRANARY","SEED AND GRAIN",0x883321,0x344633},
    {"POST","LETTERS CARRIED",0x9C3D27,0x283848},
    {"FUEL","COAL AND OIL",0x235658,0x1E2F39},
    {"WIRELESS","NIGHT CALLS",0x305F68,0x1A2D3D},
    {"TAILOR","CUT AND MEND",0x833B38,0x22484A},
    {"FISHERY","RIVER LANDING",0x22616A,0x173D4C},
    {"FORGE","IRON AND FIRE",0x9B4025,0x31252B},
    {"INFIRMARY","WALK IN",0x2F655D,0x51272B},
    {"WATCH","GATE GUARD",0x315B65,0x1F2D41},
    {"GUNSMITH","BARREL AND LOCK",0x8F492B,0x2F3239},
    {"SALVAGE","CASH OR IRON",0x6A6038,0x263D47},
    {"HERBS","ROOT AND LEAF",0x536832,0x143E37},
    {"BAKERY","BREAD AT DAWN",0x9A5626,0x57272A},
    {"POTTERY","EARTHENWARE",0x93442A,0x21595B},
    {"COOPER","CASK AND HOOP",0x7F4325,0x38312C},
    {"POWDER","KEEP DRY",0x922D27,0x302733},
    {"CHAPEL","FOR THE LOST",0x3D506A,0x283749},
    {"SCHOOL","ALL AGES",0x287169,0x254448},
    {"BANK","IRON IN TRUST",0x4D6047,0x143844},
    {"SURVEY","MAPS AND CHARTS",0x316064,0x24354B},
    {"THE FERRY","ROOMS AND BOARD",0x8E3527,0x333544},
    {"CLOCKS","SPRING AND BELL",0x78452C,0x1E4345},
    {"ARCHIVE","RELIC KEEPERS",0x385771,0x283347},
    {"SADDLER","HIDE AND TACK",0x8E4B2E,0x513326},
    {"BATHS","HOT WATER",0x2B6567,0x133842},
    {"COUNCIL","MEETING HALL",0x8A3F32,0x283845},
    {"MERCY","HIGH WATER MARK",0x2C6163,0x233944},
    {"KITCHEN","HOT SOUP",0xAB4127,0x343F37},
    {"JOINERY","WOOD AND NAIL",0x596837,0x263F38},
    {"WHEELS","FELLOE AND HUB",0x844526,0x303443},
    {"COFFEE","FRESH ROAST",0x804426,0x3A2726},
    {"SMOKEHOUSE","SALT AND CURE",0x8D3922,0x2D3940}
};
// Original slab-serif skeletons. Each successive pair is a pen stop on a
// ten by fourteen grid. Spaces lift the brush. Serifs are separate strokes.
constexpr const char* faces[]={
    "0E50AE 2888 0E2E 8EAE",
    "101E 006091A3A5866717 678799AB9D7E0E",
    "A3A291705020010306090C1D3E7E9DAA",
    "101E 005081A4AA8D5E0E",
    "101E A3A000 1787 0EAEAB",
    "101E 00A0A3 1787 0E4E",
    "A2927030110205090C1D3E7E9DAB AEA767",
    "101E 909E 1797 0030 70A0 0E3E 7EAE",
    "2080 505E 2E8E",
    "50A0 808B7D5E3E1D0B",
    "101E 0030 0E3E 70A0 1990 567A9E 7EAE",
    "101E 0030 0EAEAB",
    "0E0058A0AE 0E2E 8EAE",
    "101E 109E90 0030 70A0 0E3E",
    "307091A3AB9D7E3E1D0B031130",
    "101E 0030 107091A3A5866818 0E4E",
    "307091A3AB9D7E3E1D0B031130 6BAF",
    "101E 007091A3A5866717 577A9E 0E3E 8EAE",
    "A2927030110305278798A9AB9D7E3E1D0C",
    "0200A0A2 505E 3E7E",
    "101A2D4E6E8D9A90 0030 70A0",
    "005EA0 0030 70A0",
    "002E578EA0 0020 80A0",
    "00AE A00E 0030 70A0 0E3E 7EAE",
    "0058A0 585E 0030 70A0 3E7E",
    "0300A00EAEAB"
};
struct Pigment {
    float r,g,b,l;
    Pigment()=default;
    Pigment(Tint c,float height):r(float(c>>16)),g(float((c>>8)&255)),b(float(c&255)),l(height){}
    void tint(Pigment p,float a){r=mix(r,p.r,a);g=mix(g,p.g,a);b=mix(b,p.b,a);l=mix(l,p.l,a);}
};
struct Sign {
    Pigment* data; int slot;
    Trade t;
    Pigment& at(int x,int y) {return data[(slot/4*H+y)*N+slot%4*W+x];}
    void line(float x,float y,float a,float b,float thickness,Tint hue,float level=.47f){
        const float w=thickness*.5f;
        int u=std::max(0,int(std::min(x,a)-w-1)),v=std::min(W-1,int(std::max(x,a)+w+1));
        int k=std::max(0,int((std::min(y,b)-w-1)*2)),q=std::min(H-1,int((std::max(y,b)+w+1)*2));
        const float dx=a-x,dy=b-y,d=1.f/std::max(.001f,dx*dx+dy*dy);
        for(int j=k;j<=q;++j)for(int i=u;i<=v;++i){
            float r=i-x,s=j*.5f-y,f=sat((r*dx+s*dy)*d);
            const float shade=sat(w+.55f-std::sqrt(sq(r-f*dx)+sq(s-f*dy)));
            if(shade>0)at(i,j).tint({hue,level},shade);
        }
    }
    void arc(float x,float y,float rx,float ry,float start,float end,float weight,Tint c,float level=.5f){
        auto X=[&](float f){return x+rx*std::cos(f*tau);};
        auto Y=[&](float f){return y+ry*std::sin(f*tau);};
        int n=std::max(12,int((end-start)*std::max(rx,ry)*1.34f));
        for(int i=0;i<n;++i){
            float a=mix(start,end,float(i)/n),b=mix(start,end,float(i+1)/n);
            line(X(a),Y(a),X(b),Y(b),weight,c,level);
        }
    }
    void disc(float x,float y,float r,Tint c){line(x,y,x,y,2*r,c);}
    void jewel(float x,float y,float w,float h,Tint c){
        for(float r:{-1.f,1.f})for(float s:{-1.f,1.f})line(x+w*r,y,x,y+h*s,3.f,c);
        line(x-.1f*w,y,x+.1f*w,y,4,c);
    }
    void legend(const char* word,float centre,float y,float height,float width,float pen,
                Tint ink,float lift,float curve,float slant=0.f){
        int n=0;while(word[n])++n;
        const float advance=std::min(width/n,.94f*height);
        auto number=[](char x){return x>='A'?x-'A'+10:x-'0';};
        for(int i=0;i<n;++i){
            if(word[i]==' ')continue;
            const char* a=faces[word[i]-'A'];
            float x0=0,y0=0;
            bool down=false;
            while(*a){
                if(*a==' '){++a;down=false;continue;}
                if(!a[1] || a[1]==' ') {++a;continue;}
                float fy=number(a[1])/14.f;
                float x=centre+advance*(i-.5f*(n-1)+(number(a[0])*.1f-.5f)*.733f)+slant*(.5f-fy);
                float z=y+(fy-.5f)*height+sq((x-centre)/width)*curve;
                if(down){
                    const float vertical=std::abs(z-y0)/(std::abs(x-x0)+std::abs(z-y0)+.001f);
                    line(x0,y0,x,z,pen*(.73f+.37f*vertical),ink,lift);
                }
                x0=x;y0=z;down=true;a+=2;
            }
        }
    }
    void seal(int mark) {
        const float x=147.f,y=126.f;
        auto L=[&](float a,float b,float c,float d,float w=7.f,Tint p=paper){line(x+a,y+b,x+c,y+d,w,p,.72f);};
        auto A=[&](float a,float b,float rx,float ry,float s=0.f,float e=1.f,float w=5.f,Tint p=paper){
            arc(x+a,y+b,rx,ry,s,e,w,p,.72f);
        };
        auto B=[&](float a,float b,float dx,float dy){
            L(a,b,a+dx,b);L(a+dx,b,a+dx,b+dy);L(a+dx,b+dy,a,b+dy);L(a,b+dy,a,b);};
        auto D=[&](float a,float b,float r,Tint c=paper){disc(x+a,y+b,r,c);};
        auto spoke=[&](int n,float r1,float r2,float angle=0.f){
            for(int i=0;i<n;++i){
                const float u=tau*(angle+float(i)/n),c=std::cos(u),s=std::sin(u);
                L(c*r1,s*r1,c*r2,s*r2,5.f);
            }
        };
        disc(x,y,91,black);disc(x,y,87,gold);disc(x,y,83,t.field);
        arc(x,y,77,77,0,1,2,gold);
        for(float j:{-1.f,1.f})jewel(x+j*88,y,8,12,t.main);
        switch(mark){
            case 0:
                for(float s:{-1.f,1.f})for(int i=0;i<4;++i)L(s*(16.f+4*i),i*15.f-40,s*2,i*15.f-26,11);
                L(0,-50,0,55,5);L(-22,43,22,38,6,gold);break;
            case 1:B(-51,-30,102,60);for(float s:{-1.f,1.f}){L(s*51,-30,0,5);L(s*50,30,s*14,0,4);}D(0,6,11,t.main);break;
            case 2:case 6:case 15:{
                if(mark==6){L(-46,3,47,3,13);L(-32,7,-8,25,9);L(23,7,8,25,9);L(-8,21,8,21,19);L(-28,37,29,37,9);L(-29,-48,15,-14,8);L(14,-35,31,-14,16);}
                else if(mark==2){B(-28,-22,56,64);L(-11,-22,-11,-40);L(-11,-40,11,-40);L(11,-40,11,-22);L(-25,24,25,-7,9,gold);A(41,-4,6,11);}
                else {A(-7,9,33,33);L(11,-23,19,-37);L(13,-42,29,-33);L(24,-38,35,-46,4);L(35,-50,35,-36,3,gold);L(27,-43,44,-43,3,gold);}
                break;
            }
            case 3: L(0,-12,0,51);D(0,-20,7);for(float s:{-1.f,1.f}){L(0,1,25*s,49);L(0,17,19*s,37,4,gold);}
                for(float r:{20.f,37.f}){A(0,-20,r,r,-.14f,.14f);A(0,-20,r,r,.36f,.64f);}break;
            case 4:L(-34,45,32,-42,6);A(31,-41,6,8,0,1,4);A(-12,-3,34,22,.24f,1.24f,4,gold);A(29,28,20,14,.5f,1.f,4,gold);break;
            case 5:case 31:
                A(-8,0,40,21);D(-31,-5,4);L(30,0,51,19);L(30,0,51,-19);L(51,-19,51,19);
                A(-27,0,10,20,-.25f,.25f,4);
                if(mark==31)for(float i:{-19.f,0.f,19.f}){L(i,-30,i+5,-38,4,gold);L(i+5,-38,i,-48,4,gold);}
                else {L(-9,20,5,35);L(-7,-20,4,-34);}break;
            case 7: L(-37,0,37,0,30);L(0,-37,0,37,30);L(-18,0,18,0,4,t.main);L(0,-18,0,18,4,t.main);break;
            case 8:for(float s:{-1.f,1.f}){L(0,-45,37*s,-32);L(37*s,-32,31*s,16);L(31*s,16,0,44);}
                jewel(x,y-5,16,24,gold);break;
            case 9:L(-43,34,0,-3,13);L(-21,40,-13,10,8);L(-3,-4,44,-45,6);L(-4,-3,24,-17,9,gold);L(-44,-34,32,39,5);L(28,40,44,31);break;
            case 10:case 29:case 21:
                A(0,0,43,43);A(0,0,10,10);
                if(mark==21){spoke(12,35,41);L(0,0,0,-28);L(0,0,20,9);}
                else if(mark==29) spoke(10,10,42);
                else{spoke(12,44,52,.04f);spoke(6,11,43);}
                break;
            case 11:L(-27,43,27,-43,5);A(15,-15,22,31);L(0,1,-10,-33);L(15,-18,40,-18);L(-16,27,-44,-9);A(-32,7,13,18);break;
            case 12:A(0,15,47,39,.5f,1.f,8);L(-47,15,47,15,9);
                for(float i:{-20.f,0.f,20.f})L(i+5,-20,i-7,-2,5,gold);break;
            case 13:for(float s:{-1.f,1.f}){L(s*22,-39,s*17,-22);L(s*17,-22,s*34,-7);L(s*34,-7,s*32,19);L(s*32,19,s*18,40);}
                L(-26,-40,26,-40);L(-19,40,19,40);L(-33,2,33,2,8,gold);break;
            case 14:A(0,-37,28,7);A(0,37,28,7);for(float s:{-1.f,1.f}){L(28*s,-36,34*s,0);L(34*s,0,28*s,36);L(-31,18*s,31,18*s,6,gold);}break;
            case 16:case 26: D(0,-8,21,gold);A(0,-8,29,29);for(float s:{-1.f,1.f}){L(s*25,-4,s*37,24);L(s*37,24,0,24);}D(0,35,6);break;
            case 17:for(float s:{-1.f,1.f}){L(0,-18,s*43,-34);L(s*43,-34,s*43,22);L(s*43,22,0,35);L(9*s,0,35*s,-10,3,gold);L(9*s,12,35*s,2,3,gold);}L(0,-18,0,35);break;
            case 18:L(0,-44,0,37);L(-22,37,22,37);L(-48,-20,48,-20);for(float s:{-1.f,1.f}){A(34*s,7,19,13,0,.5f);L(34*s,-20,14*s,7,4);L(34*s,-20,53*s,7,4);L(14*s,7,53*s,7,4);}break;
            case 19:A(0,0,43,43);jewel(x,y,12,54,paper);jewel(x,y,53,12,gold);D(0,0,7);break;
            case 20:L(-47,13,47,13);L(-47,13,-29,33);L(47,13,29,33);L(-29,33,29,33);L(-5,-46,-5,13);L(0,-38,34,1);L(34,1,0,1);break;
            case 22:A(-15,0,29,32);A(15,0,29,32);jewel(x,y,13,20,gold);break;
            case 23:A(0,5,36,31,0,.5f,13);for(float s:{-1.f,1.f}){L(36*s,5,29*s,-37,14);D(s*34,1,3,t.main);D(s*31,-15,3,t.main);D(s*23,29,3,t.main);}break;
            case 25:L(-48,-17,0,-44);L(48,-17,0,-44);L(-45,-14,45,-14);for(float i:{-32.f,-11.f,11.f,32.f})L(i,-14,i,32);L(-43,33,43,33);L(-50,42,50,42);break;
            case 27:case 24:case 30:
                A(0,1,40,31,0,.5f,8);L(-43,1,43,1);L(-20,36,20,36);if(mark==30)A(40,11,13,10,-.29f,.28f);
                for(float i:{-22.f,0.f,22.f}){A(i+5,-19,7,9,.23f,.75f,4,gold);A(i-1,-37,7,10,-.25f,.25f,4,gold);}
                if(mark==24){L(-31,23,-35,41);L(31,23,35,41);}break;
            case 28:L(-30,43,29,-41,8);L(10,-43,46,-21,15);L(-30,-40,36,38,6);L(-42,-31,-18,-49,7);break;
        }
        for(float s:{-1.f,1.f})for(int j=0;j<8;++j) {
            float a=(j-3.5f)*.23f;float u=x+s*99*std::cos(a),v=y+99*std::sin(a);
            line(u,v,u+s*(9+3*j)*std::cos(a),v+(8+3*j)*std::sin(a),j%2==0?2.f:4.f,gold,.44f);
        }
    }

    void paintwork(){
        for(int y=0;y<H;++y)for(int x=0;x<W;++x)
            at(x,y)=Pigment(t.field,.24f);
        for(float sign:{-1.f,1.f}){
            float y=128+sign*92;
            line(0,y,1024,y,83,t.main,.34f);
            line(12,128+sign*112,1011,128+sign*112,8,black);
            line(14,128+sign*110,1009,128+sign*110,3,gold);
            line(23,128+sign*103,1000,128+sign*103,1.75f,gold);
            line(37,128+sign*74,988,128+sign*74,2,gold);
            line(38,128+sign*70,986,128+sign*70,3,black);
            for(float x:{28.f,995.f}){
                float a=x<512?1.f:-1.f;
                line(x,128+sign*105,x,128+sign*31,3,gold);
                line(x,128+sign*59,x+a*44,128+sign*102,3,gold);
                disc(x+22*a,128+sign*81,8,t.main);
                arc(x+22*a,128+sign*81,7,7,0,1,3,gold);
            }
            jewel(968,128+sign*36,8,10,gold);
            for(float x:{310.f,932.f}){
                float side=x<512?1.f:-1.f;
                line(x,128+sign*89,x+side*65,128+sign*89,2,gold);
                jewel(x+side*15,128+sign*89,8,6,paper);
                disc(x-side*9,128+sign*89,2.5f,paper);
            }
        }
        seal(slot);
        const float centre=613;
        const float tilt=slot%4==1 ? 8.f:0.f;
        const float curve=slot%3==0 ? 35.f:slot%3==1 ? -22.f:0.f;
        int n=0;while(t.name[n])++n;
        const float weight=n>=9 ? 10.f : n>6 ? 12.f:14.f;
        constexpr float span=653.f;
        legend(t.name,centre+5,132,89,span,weight+6,black,.22f,curve,tilt);
        legend(t.name,centre+2,129,89,span,weight+2,0xC47835,.51f,curve,tilt);
        legend(t.name,centre,125,89,span,weight,ivory,.85f,curve,tilt);
        legend(t.name,centre,123,89,span,1.5f,paper,.88f,curve,tilt);
        legend("MERCY",centre,39,18,150,3,gold,.61f,0.f);
        for(float s:{-1.f,1.f}){
            jewel(centre+s*67,39,5.5f,4,paper);
            for(int i=0;i<3;++i)line(centre+s*(85.f+i*42),39,centre+s*(121.f+i*42),39,1.4f,gold);
        }
        legend(t.motto,centre,217,18.5f,410,2.6f,paper,.72f,0);
        jewel(970,128,9,13,paper);
    }
};

void make(Path dest,int threads){
    static_assert(W*4==N && H*8==N && std::size(order)==32);
    std::vector<Pigment> layers(N*N);
    for(int i=0;i<32;++i)Sign{layers.data(),i,order[i]}.paintwork();
    std::vector<Pixel> color(N*N),normal(N*N);
    std::vector<float> relief(N*N);
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            const float u=x/float(N),v=y/float(N);
            const float ox=float(x%W),oy=(y%H)*.5f;
            const float edge=std::min(std::min(ox,W-ox),std::min(oy,H*.5f-oy));
            const float grit=unit(hash(x,y,93)),spots=noise(u,v,693,350),painted=noise(u,v,262,172,22);
            const float warp=noise(u,v,25,61,8);
            const float timber=v+.0037f*warp+.002f*noise(u,v,44,77,11);
            const float grain=.53f*noise(u,timber,64,1117,6)+.29f*noise(u,timber,187,1986,7)+.18f*grit;
            const float scars=.52f*grain+.25f*painted+.23f*spots;
            float removal=ramp(.682f,.763f,scars+.21f*(1-ramp(2,24,edge))+.14f*(1-ramp(.7f,4.f,std::abs(oy-190.5f))));
            int xx=std::clamp(x+int(std::round(2.2f*(spots+grit*.34f-.67f))),0,N-1);
            int yy=std::clamp(y+int(std::round(3.1f*(grain+painted*.49f-.745f))),0,N-1);
            auto p=layers[xx+yy*N];
            p.tint({0xAE7448,.13f},removal);
            const float gain=(.94f+.29f*(grain-.5f)+.14f*(painted-.5f)+.22f*(warp-.5f)+.1f*(grit-.5f))*
                (.78f+.22f*ramp(5,24,edge));
            const float cut=1-ramp(.4f,1.6f,std::abs(oy-190.5f-warp));
            p.tint({0x241B1A,.08f},cut*.72f);
            color[x+y*N]=paint(p.r*gain/255,p.g*gain/255,p.b*gain/255,.73f+.16f*grain-.27f*p.l);
            relief[x+y*N]=p.l*.32f+grain*.13f+removal*.06f-cut*.23f+grit*.018f;
        }
    });
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            auto h=[&](int i,int j){return relief[wrap(i,N)+wrap(j,N)*N];};
            float a=(h(x-1,y)-h(x+1,y))*.93f,b=(h(x,y-2)-h(x,y+2))*.93f;
            float f=.5f/std::sqrt(1+a*a+b*b);
            normal[y*N+x]=paint(.5f+a*f,.5f+b*f,.5f+f);
        }
    });
    save(dest/"T_MercySigns_CR.tga",color,N);
    save(dest/"T_MercySigns_N.tga",normal,N);
    std::cout<<"Mercy sign shop: 32 original hand-lettered plates, 4096x4096"<<std::endl;
}
}
