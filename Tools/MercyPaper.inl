// Printwork from Mercy's shops. Original pen plates, flood stains and cloth.
// Included in MaterialLab, where press::faces supplies the local alphabet.
namespace paper {
using namespace Watch::PrintShop;
using press::Pigment;
using press::Tint;
constexpr Tint ivory=0xffedbf,ink=0x17273a,blue=0x256281,teal=0x185361,
    ochre=0xe7b44d,brick=0xa4372a,vermilion=0xfa5638,stock=0xe5c497,grass=0x506147;
struct Pt { float x,y; };
struct Plate {
    Pigment* data;
    int tile;
    Pigment& at(int x,int y) {return data[(tile/Across*Size+y)*N+tile%Across*Size+x];}
    void box(int l,int t,int r,int b,Tint c,float lift=.26f){
        for(int j=std::max(t,0);j<=std::min(b,Size-1);++j)
            for(int i=std::max(l,0);i<=std::min(r,Size-1);++i)at(i,j)={c,lift};
    }
    void ground(Tint c){box(0,0,Size-1,Size-1,c,.14f);}
    void line(float x,float y,float a,float b,float thickness,Tint hue,float lift=.52f){
        const float w=thickness*.5f,dx=a-x,dy=b-y,d=1.f/std::max(.001f,dx*dx+dy*dy);
        int u=std::max(0,int(std::min(x,a)-w-1)),v=std::min(Size-1,int(std::max(x,a)+w+1));
        int k=std::max(0,int(std::min(y,b)-w-1)),q=std::min(Size-1,int(std::max(y,b)+w+1));
        for(int j=k;j<=q;++j)for(int i=u;i<=v;++i){
            float r=i-x,s=j-y,f=sat((r*dx+s*dy)*d);
            const float coverage=sat(w+.5f-std::sqrt(sq(r-f*dx)+sq(s-f*dy)));
            if(coverage>0)at(i,j).tint({hue,lift},coverage);
        }
    }
    void path(std::initializer_list<Pt> knots,float w,Tint c){
        auto a=knots.begin();
        for(auto b=a+1;b!=knots.end();a=b++)line(a->x,a->y,b->x,b->y,w,c);
    }
    void border(int lo,int hi,int w,Tint c){
        box(lo,lo,hi,lo+w,c); box(lo,hi-w,hi,hi,c);
        box(lo,lo,lo+w,hi,c); box(hi-w,lo,hi,hi,c);
    }
    void oval(float x,float y,float a,float b,Tint c){
        for(int j=std::max(0,int(y-b));j<=std::min(Size-1,int(y+b));++j){
            const float r=std::sqrt(sat(1-sq((j-y)/b)))*a;
            box(int(x-r),j,int(x+r),j,c,.39f);
        }
    }
    void arc(float x,float y,float a,float b,float w,Tint c,float start=0,float end=1){
        const int n=std::max(20,int((end-start)*std::max(a,b)*.81f));
        float u=x+a*std::cos(tau*start),v=y+b*std::sin(tau*start);
        for(int i=1;i<=n;++i){
            float angle=mix(start,end,float(i)/n)*tau,r=x+a*std::cos(angle),s=y+b*std::sin(angle);
            line(u,v,r,s,w,c);
            u=r; v=s;
        }
    }
    void word(const char* text,float mid,float y,float h,float width,float weight,Tint c,float italic=0){
        int n=0;while(text[n])++n;
        const float adv=std::min(width/n,h*1.05f);
        auto digit=[](char v){return v>='A'?v-'A'+10:v-'0';};
        for(int i=0;i<n;++i){
            if(text[i]<'A' || text[i]>'Z')continue;
            const char* pen=press::faces[text[i]-'A'];
            float lastX=0,lastY=0;bool down=false;
            while(*pen){
                if(*pen==' '){++pen;down=false;continue;}
                if(!pen[1] || pen[1]==' '){++pen;continue;}
                float t=digit(pen[1])/14.f-.5f;
                float x=mid+adv*(i-.5f*(n-1)+.72f*(digit(*pen)*.1f-.5f))-italic*t;
                float z=y+t*h;
                if(down)line(lastX,lastY,x,z,weight*(std::abs(lastX-x)<weight?1.13f:.86f),c);
                lastX=x;lastY=z;down=true;pen+=2;
            }
        }
    }
    void star(float x,float y,float r,Tint c){
        line(x-r,y,x+r,y,r*.25f,c);
        line(x,y-r*1.4f,x,y+r*1.4f,r*.25f,c);
        oval(x,y,r*.46f,r*.46f,c);
    }
    void waves(int first,Tint c,float thickness=6){
        for(int j=first;j<1050;j+=42)
            for(int i=-1;i<=9;++i)arc(i*121.f+(j%4?16.f:84.f),float(j),60,28,thickness,c,0,.5f);
    }

    // The eight children, the ferryman's cap and the red line are also
    // described by the roll call. The sketch leaves the final cut open.
    void lesson(){
        ground(0x214345);
        for(int i=0;i<80;++i){
            float x=1000*unit(hash(i,1,91)),y=1000*unit(hash(i,2,91));
            line(x,y,x+100,y-31,2,0x395953);
        }
        word("OUR ROOF",343,110,91,515,9,ivory,-6);
        path({{62,179},{230,185},{458,168},{585,178}},6,ochre);
        for(int i=0;i<4;++i)arc(665.f+74*i,95.f,42.f,34.f,8,stock,.48f,1);
        line(625,98,925,100,7,stock);
        for(int j=0;j<3;++j)for(int i=0;i<6;++i)
            line(653.f+54*i,137.f+j*54,639.f+54*i,164.f+j*54,5,0x7cd2dc);
        for(int i=0;i<8;++i){
            float x=120.f+i*84,y=342+float((i%3)*28),t=x+(i%2?14.f:-11.f);
            Tint c=i%3==1?ochre:i%3==2?0x8adbd6:ivory;
            arc(x,y,26,32,8,c);
            oval(x-10,y-6,3,4,c);oval(x+10,y-6,3,4,c);
            arc(x,y+9,10,4,3,c,0,.5f);
            line(x,y+33,t,525,10,c);
            path({{x-42,y+48},{x,y+77},{x+42,y+47}},9,c);
            path({{t-28,593},{t,525},{t+22,594}},10,c);
        }
        path({{46,705},{113,596},{743,596},{803,697},{46,705}},13,ivory);
        for(int i=0;i<17;++i)line(81.f+i*40,678,113.f+i*40,625,7,stock);
        for(int i=0;i<4;++i){
            int x=133+152*i;
            box(x,727,x+68,805,ochre);
            line(float(x+34),724,float(x+33),810,8,teal);
        }
        line(99,704,99,849,11,ivory);line(739,708,739,825,12,ivory);
        waves(783,0x72ccd3,10);
        path({{692,472},{826,490},{861,587},{833,667},{878,734}},14,vermilion);
        path({{727,474},{807,549},{852,509}},10,vermilion);
        arc(873,750,59,37,10,ivory,.45f,1.f);
        line(815,750,933,750,11,ivory);line(830,766,916,764,10,ochre);
        star(871,731,10,ivory);
    }
    void chart(bool town){
        ground(town?0x25404a:0xd9c796);
        Tint pen=town?stock:ink;
        for(int i=50;i<1000;i+=66){
            Tint grid=town?0x3d585e:0xc6ad7e;
            line(float(i),25,float(i),990,2,grid);line(23,float(i),998,float(i),2,grid);
        }
        for(int x=0;x<1024;++x){
            float y=638.f+std::sin(x*.009f)*111.f-191.f*std::cos(x*.0055f)+33.f*std::sin(x*.02f);
            int lo=int(y*.78f-62.f),hi=lo+119+int(45*std::cos(x*.012f));
            box(x,lo,x,hi,town?0x447c8a:0x6ca8a7);
            for(int i:{lo,hi})box(x,i,x,i+4,pen);
            if(!town)for(int i=1;i<7;++i){
                int j=lo-i*19+int(std::sin(.032f*x+i)*7.f);
                box(x,j,x,j+2,0x926445);
                j=hi+i*16+int(std::sin(.027f*x-i)*9.f);
                box(x,j,x,j+2,0x966d49);
            }
        }
        if(town){
            for(int i=0;i<8;++i){
                int x=i*105+85;
                int y=615+75*(i%2);
                box(x,y,x+64,y+65,stock);
                box(x+6,y+6,x+58,y+59,teal);
                box(x,195,x+67,253,stock);
                if(i>=5)for(float s:{-1.f,1.f})line(x+32.f+39*s,602,x+32.f-39*s,y+78.f,12,vermilion);
            }
            for(float x:{110.f,563.f}) {
                for(float s:{-1.f,1.f})line(x+s*22,269,x+s*22,606,7,ivory);
                for(int i=0;i<15;++i)line(x-21,285.f+i*21,x+21,285.f+i*21,5,ochre);
            }
        }else{
            for(int i=0;i<80;++i){
                float x=unit(hash(i,21,3))*910+35,y=unit(hash(i,13,31))*218+678;
                if(x<223 || x>717 || y<700)continue;
                path({{x-12,y},{x,y-32},{x+12,y}},4,grass);
            }
            path({{108,901},{255,711},{452,667},{605,806},{761,713},{942,462}},9,brick);
            for(int i=0;i<4;++i)line(310.f+i*27,338,309.f+i*27,593,8,ink);
        }
        float a=town?511.f:866.f,b=town?848.f:844.f;
        arc(a,b,75,110,4,pen);
        for(int i=0;i<8;++i){
            float t=tau*i/8.f,d=i%2?44.f:105.f;
            line(a,b,a+std::sin(t)*d*.68f,b+std::cos(t)*d,i%2?4.f:9.f,pen);
        }
        word("N",a,town?717.f:695.f,37,46,5,pen);
        word(town?"MERCY   EAST BANK":"HIGH WATER",406,109,69,667,9,pen);
        border(34,989,7,pen);border(51,973,2,pen);
    }
    void heavens(){
        ground(0x132c46);
        for(int i=0;i<520;++i){
            float x=unit(hash(i,2,77))*1023,y=unit(hash(i,3,76))*1023;
            if(i%19)oval(x,y,2,2,ivory);else star(x,y,8,ochre);
        }
        for(int i=0;i<90;++i){
            float a=i*tau/90,x=std::sin(a),y=std::cos(a),r=i%5==0?412.f:438.f;
            line(512+x*r,512+y*r,512+x*450,512+y*450,4,stock);
        }
        arc(512,512,455,455,5,ochre);
        for(float r:{89.f,225.f,324.f,407.f})arc(512,512,r,r,3,0x74b1c1);
        arc(512,512,482,134,4,stock);arc(512,512,146,482,4,stock);
        for(float x:{110.f,912.f})for(float y:{110.f,912.f}){
            star(x,y,31,ivory);arc(x,y,58,58,5,ochre);
        }
        oval(502,211,62,62,ivory);oval(538,226,55,55,ink);
        arc(538,226,56,56,4,0x8adbd6);
        word("NADIR",512,837,38,256,4,stock);
    }
    void flood(){
        ground(0xe8d4a8);
        word("THE MISSING",500,114,65,783,8,ink);
        box(63,190,962,201,ink);
        box(202,210,206,956,0xb18256);box(824,210,828,956,0xb18256);
        for(int j=0;j<10;++j){
            int y=267+75*j;
            box(62,y,963,y+2,0xa2825e);
            for(int k=0;k<2+j%3;++k)
                line(85.f+k*23,y-37.f,80.f+k*23,y-16.f,5,ink);
            float x=236;
            // Inked lines taper like the pen strokes in a pocket register.
            for(int n=0;n<2;++n){
                int length=4+int(unit(hash(n,j,69))*6);
                float baseline=y-22.f+4*std::sin(j*3.f+n);
                for(int i=0;i<length;++i){
                    float h=unit(hash(i+n*4,j,68));
                    float dx=h*11+13,top=baseline-(i?14+16*h:37);
                    if(i==0 || h>.81f)arc(x+17,top+5,7,14,3,ink,.17f,1.f);
                    path({{x,baseline},{x+dx*.63f,top},{x+dx,top+6},
                          {x+dx-9,baseline+2},{x+dx,baseline}},4,ink);
                    x+=dx;
                    baseline+=std::sin(x*.09f);
                }
                x+=39;
            }
            if(j>0 && j<9){
                line(85,y-16.f,793,y-45.f+j,10,brick);
                path({{854,y-39.f},{882,y-19.f},{937,y-62.f}},8,brick);
            }
        }
        // A loose red running stitch follows just the eight cancellations.
        for(int i=0;i<20;++i)line(802.f,295.f+i*30,803.f,313.f+i*30,7,brick);
    }
    void hem(){
        ground(0x9a3027);
        for(int j=0;j<2;++j)for(int i=20;i<1024;i+=24){
            float d=47.f+j*26;
            line(float(i),d,i+13.f,d,5,stock);
            line(d,float(i),d,i+13.f,5,stock);
            line(1024-d,float(i),1023-d,i+13.f,5,stock);
        }
        for(int i=0;i<48;++i){
            float x=i*21.f,y=484+x*.47f;
            line(x,y,x+12,y+6,5,ivory);
            line(x,y+12,x+9,y+16,3,stock);
        }
        for(int i=0;i<6;++i)line(125.f+46*i,145,104.f+46*i,232,11,stock);
        word("ELS",252,300,50,210,6,stock,11);
        constexpr Tint ash=0xe2a57b;
        oval(632,518,124,111,ash);oval(581,570,73,80,ash);
        line(568,541,466,433,56,ash);line(471,438,441,422,46,ash);
        for(int i=0;i<4;++i){
            float x=565.f+i*57,y=i==0?269.f:i==1?224.f:i==2?246.f:324.f;
            line(x,427,x+(i-1.1f)*34,y,46-i*2.f,ash);
            line(x+5,388,x+12,386,5,brick);
        }
        for(int i=0;i<3800;++i){
            float x=400+unit(hash(i,4,29))*470,y=188+unit(hash(i,7,53))*496;
            line(x,y,x-3,y+1,3,0x992d25);
        }
    }
    void post(){
        ground(0xf1d3a2);
        for(int i=0;i<12;++i)box(43,110+i*74,977,113+i*74,0xcab080);
        word("ELS",341,387,150,445,16,ink,36);
        word("THE FERRY",456,574,92,724,10,ink,23);
        line(118,659,811,630,6,ink);
        word("MERCY",338,748,63,363,8,blue,12);
        for(float r:{101.f,113.f,151.f})arc(809,201,r,r,6,brick);
        word("POST",808,202,54,190,8,brick);
        for(int i=0;i<4;++i)line(437,173.f+i*23,732,101.f+i*23,5,brick);
        word("L",774,861,94,116,14,brick,31);
        line(712,916,873,880,9,brick);
    }
    void oven(){
        ground(0x753728);
        border(30,993,11,ochre);border(49,974,4,stock);
        for(int i=0;i<5;++i){
            float x=224.f+i*143,y=311+std::abs(i-2)*47.f;
            box(int(x)-54,int(y),int(x)+54,int(y)+134,stock);
            path({{x-62,y+4},{x,y-81},{x+62,y+4}},21,ivory);
            box(int(x)-18,int(y)+57,int(x)+18,int(y)+134,brick);
            line(x+39,y-25,x+39,y-96,19,stock);
        }
        star(510,147,42,ochre);
        oval(508,555,332,137,brick);
        oval(508,551,308,118,ochre);
        for(float x:{351.f,455.f,559.f,663.f}){
            line(x+30,464,x-9,569,29,ivory);
            line(x+52,481,x+6,576,11,brick);
        }
        for(float d:{-1.f,1.f})for(int i=0;i<9;++i){
            float y=547-i*37.f,x=512+d*368+y*.035f;
            line(x,y,x+7*d,y-166,5,ochre);
            for(float s:{-1.f,1.f})line(x,y,x+28*s,y-45,16,ochre);
        }
        word("ONE FOR EACH HOUSE",512,820,100,843,10,ivory);
        line(203,721,821,721,4,ochre);
    }
    // The upper three quarters are a broadcast card. The lower strip is
    // the set's backlit tuning glass. Leave both full mip gutters intact.
    void radio(){
        ground(0x1c4555);
        border(35,988,6,stock);box(36,703,986,708,stock);
        word("FLOOD BAND",512,157,91,809,13,ivory);
        line(139,245,885,245,6,ochre);
        for(int i=0;i<5;++i){
            float x=206+i*121.f+(i>=3?130:0);
            oval(x,368,36,47,ochre);
            arc(x,368,46,58,5,ochre);
        }
        word("CALL   THEN LISTEN",511,568,57,800,7,ivory);
        box(0,760,1023,1023,0xffce72);
        for(int i=0;i<=60;++i){
            float x=51+i*15.4f;
            line(x,819,x,i%5?851.f:889.f,i%5?3.f:7.f,ink);
        }
        word("RIVER",188,934,43,246,7,ink);
        word("WATCH",809,934,43,250,7,ink);
        line(596,773,596,981,13,brick);
    }
    void ferry(){
        ground(0x14384b);
        oval(590,385,283,249,0xe5a04e);
        oval(540,356,232,214,ivory);
        for(int i=0;i<8;++i){
            int x=i*161,y=423+int(69*std::sin(float(i)*48));
            for(int k=0;k<176;++k){
                int l=x+k;
                box(l,y+std::abs(k-88),l,634,i%2?0x436771:teal);
            }
        }
        waves(620,0x70a3ac);
        for(float r:{1.f,-1.f}){
            float x=548+109*r;
            path({{x-58,287},{x,317},{x+65,279}},13,teal);
        }
        box(331,502,567,581,brick);box(371,527,439,585,ochre);box(482,527,544,585,ochre);
        box(303,485,576,503,ink);box(571,318,593,628,ink);
        box(593,342,724,393,vermilion);
        for(int i=0;i<87;++i)box(177+i,584+i,850-i,584+i,ink);
        line(746,669,797,784,12,vermilion);
        box(59,816,963,962,ink);
        word("THE FERRY",512,884,88,827,13,ivory);
        border(47,977,11,stock);
    }
    void flower(){
        ground(0xd9c799);border(46,977,4,teal);border(59,964,2,teal);
        word("STARWORT",512,880,92,764,10,teal,13);
        path({{419,764},{527,599},{473,393},{534,271}},17,grass);
        for(int j=0;j<5;++j){
            float s=j%2?1.f:-1.f,x=504.f,y=422.f+j*72;
            if(j==4)x=466;
            for(int i=0;i<155;++i){
                float t=i/155.f,a=x+270*s*t,b=y-109*t-22*std::sin(t*tau);
                float r=48*std::sin(t*tau*.5f);
                line(a,b-r,a,b+r,4,j%2?0x38695a:grass);
                line(a,b,a,b+r,4,i%14?0x739359:stock);
            }
            line(x,y,x+s*218,y-90,4,stock);
        }
        for(int i=0;i<8;++i){
            float a=tau*i/8,c=std::cos(a),s=std::sin(a);
            for(int j=0;j<174;++j){
                float r=37*std::sin(j/174.f*tau*.5f),x=530+c*j,y=291+s*j;
                line(x-r*s,y+c*r,x+r*s,y-c*r,4,j<75?teal:blue);
            }
            line(530+54*c,291+54*s,530+147*c,291+147*s,6,0x84cfe2);
        }
        oval(530,291,54,54,ochre);star(530,291,29,ivory);
        line(129,217,129,643,4,brick);
        for(int i=0;i<12;++i)line(129,217.f+38*i,i%3?147.f:168.f,217.f+38*i,5,brick);
    }
    void dial(){
        ground(0xf6d599);
        for(float r:{180.f,189.f,369.f,442.f,465.f})arc(512,512,r,r,5,ink);
        const char* names[]={"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};
        for(int i=0;i<60;++i){
            float t=tau*i/60,x=std::sin(t),y=-std::cos(t);
            line(512+393*x,512+393*y,512+425*x,512+425*y,i%5?5.f:16.f,i==4?brick:ink);
            if(i%5==0)word(names[i/5],512+x*281,512+y*281,69,125,8,ink);
        }
        word("MERCY",512,408,39,189,5,brick);
        for(int i=0;i<9;++i)oval(446.f+i*16,596,4,5,brick);
    }
    void perch(){
        ground(0x0f3f4f);border(40,984,12,stock);
        word("RIVER PERCH",512,166,93,811,12,ivory);
        waves(833,0x5f98aa);
        oval(469,523,304,177,ivory);
        for(int i=0;i<128;++i) {
            int r=i*129/128+19;
            box(726+i,520-r,726+i,520+r,ochre);
        }
        for(int i=0;i<7;++i)line(372+i*45.f,402,390+i*45.f,261.f+12*i,21,ochre);
        for(int i=0;i<6;++i)line(415+i*48.f,576,473+i*48.f,656,11,blue);
        arc(223,523,165,199,12,teal,.89f,1.12f);
        oval(266,491,32,43,ink);oval(258,481,9,12,ivory);
        line(169,552,251,556,11,ink);
        for(int j=0;j<4;++j)for(int i=0;i<5;++i)
            arc(426.f+i*53,412.f+j*39,32,32,5,teal,-.18f,.18f);
        line(159,754,891,754,5,ivory);
        for(int i=0;i<20;++i)line(169.f+i*37,754,169.f+i*37,i%5?773.f:802.f,6,stock);
    }
    void hazard(){
        ground(0x993224);border(37,987,14,stock);border(62,962,4,stock);
        word("KEEP DRY",512,837,111,755,14,ivory);
        path({{512,122},{247,413},{512,709},{781,413},{512,122}},16,ivory);
        oval(512,494,111,85,ivory);
        for(int i=0;i<137;++i){
            int l=436+i/2,r=593-i/2;
            box(l+i/8,434-i,r+i/8,434-i,ivory);
            box(474+i/5,509-i/2,555-i/3,509-i/2,brick);
        }
        for(int i=0;i<11;++i)for(int s:{-1,1}){
            int x=s*356+512;
            box(x-40,163+i*50,x+39,174+i*50,ochre);
        }
    }
    void tiles(){
        ground(0x786550);
        for(int i=0;i<4;++i)for(int j=0;j<4;++j){
            int u=20+i*247,v=20+j*247;
            box(u,v,u+238,v+238,(i+j)%2?0xe1e0c6:0xbcd5ce,.46f);
            for(float a:{0.f,239.f})for(float b:{0.f,239.f}){
                float start=b==0?(a==0?0.f:.25f):(a==0?.75f:.5f);
                for(float r:{44.f,59.f})arc(u+a,v+b,r,r,7,blue,start+.007f,start+.243f);
            }
            for(int k=0;k<8;++k){
                float x=std::sin(k*tau/8),y=std::cos(k*tau/8);
                line(u+119+29*x,v+119+29*y,u+119+87*x,v+119+87*y,k%2?13.f:21.f,blue);
            }
            oval(u+119.f,v+119.f,20,20,teal);
        }
    }
    void forging(){
        ground(0x243e53);border(47,975,7,ivory);
        for(int i=90;i<940;i+=45){
            line(float(i),77,float(i),922,2,0x405869);
            line(77,float(i),922,float(i),2,0x405869);
        }
        word("GATE HINGE",513,153,74,692,9,ivory);
        for(float s:{-1.f,1.f}){
            float x=512+s*83;
            path({{x,373},{x+s*235,417},{x+s*278,485},{x+s*235,542},{x,595},{x,373}},8,ivory);
            for(float y:{437.f,535.f})arc(x+s*78,y,23,23,8,ochre);
            arc(x+s*211,484,21,21,8,ochre);
        }
        for(int i=0;i<4;++i){
            int y=295+i*103;
            box(471,y,553,y+87,stock);box(477,y+6,547,y+81,ink);
        }
        line(152,763,871,763,6,ochre);
        for(int i=0;i<31;++i)line(152.f+i*24,765,152.f+i*24,i%5?787.f:815.f,5,ochre);
        for(float x:{148.f,871.f})line(x,261,x,742,3,stock);
    }
    void draw(){
        switch(tile){
        case Lesson:lesson();break;
        case Survey:chart(false);break;
        case Council:chart(true);break;
        case Orbits:heavens();break;
        case Register:flood();break;
        case Hem:hem();break;
        case Letter:post();break;
        case Oven:oven();break;
        case Wireless:radio();break;
        case Ferry:ferry();break;
        case Starwort:flower();break;
        case Clock:dial();break;
        case Landing:perch();break;
        case Warning:hazard();break;
        case Baths:tiles();break;
        case Forge:forging();break;
        default:throw std::runtime_error("Unknown Mercy illustration");
        }
    }
};

void make(Path dest,int threads){
    static_assert(Size*Across==N && Count==Across*Across);
    std::vector<Pigment> layers(N*N);
    for(int i=0;i<Count;++i)Plate{layers.data(),i}.draw();
    std::vector<Pixel> color(N*N),normal(N*N);
    std::vector<float> relief(N*N);
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            const int tile=x/Size+y/Size*Across;
            const float a=float(x%Size),b=float(y%Size),u=x/float(N),v=y/float(N);
            const float edge=std::min({a,Size-a,b,Size-b})-Trim;
            const bool glazed=tile==Baths || tile==Clock || (tile==Wireless && b>760);
            const bool fibre=tile==Hem;
            const float cloud=noise(u,v,41,36,7),tooth=noise(u,v,665,884,6);
            const float fold=noise(u,v,146,16,87);
            const float thread=std::cos(a*1.52f)*std::sin(b*1.37f);
            const float wear=ramp(.70f,.96f,tooth*.56f+.44f*cloud+.23f*(1-ramp(0,35,edge)));
            const float jitter=tile==Lesson?4.f:glazed?.47f:1.64f;
            int i=std::clamp(x+int(std::round((tooth-.5f)*jitter)),x/Size*Size,x/Size*Size+Size-1);
            int j=std::clamp(y+int(std::round((noise(u,v,775,638,3)-.5f)*jitter)),y/Size*Size,y/Size*Size+Size-1);
            Pigment p=layers[i+j*N];
            float field=.96f+.22f*(cloud-.5f)+.17f*(tooth-.5f);
            if(fibre)field+=.39f*(fold-.5f)+.082f*thread;
            if(tile==Lesson)field+=.36f*(noise(u,v,81,682,41)-.5f);
            if(tile==Letter || tile==Register || tile==Survey){
                float water=b+cloud*63+noise(u,v,123,157,33)*17-755;
                p.tint({0x855033,.24f},.31f*ramp(0,12,water)+.32f*(1-ramp(2,11,std::abs(water))));
            }
            p.tint({0xb28259,.07f},wear*(glazed?.17f:.73f));
            field*=.76f+.24f*ramp(-2,38,edge);
            float rough=glazed?.29f:fibre?.88f:.8f-p.l*.16f;
            color[x+y*N]=paint(p.r*field/255,p.g*field/255,p.b*field/255,rough+.06f*cloud);
            relief[x+y*N]=p.l*(tile==Baths?.87f:.24f)+tooth*.061f+wear*.073f+
                (fibre?fold*.55f+thread*.046f:cloud*.111f);
        }
    });
    rows(threads,[&](int y){
        for(int x=0;x<N;++x){
            auto h=[&](int i,int j){return relief[wrap(i,N)+wrap(j,N)*N];};
            float a=h(x-1,y)-h(x+1,y),b=h(x,y-1)-h(x,y+1);
            float f=.5f/std::sqrt(1+a*a+b*b);
            normal[y*N+x]=paint(.5f+a*f,.5f+b*f,.5f+f);
        }
    });
    save(dest/"T_MercyPaper_CR.tga",color,N);
    save(dest/"T_MercyPaper_N.tga",normal,N);
    std::cout<<"Mercy interiors: 16 original plates, 4096x4096"<<std::endl;
}
}
