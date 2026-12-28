#include "pixel.h"

namespace post::px {
namespace {
struct Weather {
    Color zenith, blue, haze, low, peaks, hills, forest, deep;
    bool wet=false, snow=false;
};
constexpr Weather weather[]={
    {0x101230,0x313f88,0xa56593,0xffb277,0x4c4277,0x363561,0x1d3156,0x112239}, // dusk
    {0x101937,0x1d5984,0x5c90ac,0xffcf90,0x384577,0x304d6a,0x1a3b52,0x152839},
    {0x201334,0x4b386c,0xb4627e,0xffb775,0x634472,0x403964,0x282b51,0x161e36},
    {0x121934,0x274965,0x437483,0x9aa6aa,0x394b69,0x273c59,0x1a334a,0x132338,true},
    {0x111431,0x1a396a,0x427ba5,0xce9092,0x374476,0x1f3a67,0x152b4d,0x101d3b},
    {0x0e162e,0x154660,0x3b858a,0xa1d7b2,0x234766,0x223f60,0x143349,0x0d2239},
    {0x111332,0x363771,0x7b689f,0xe8a28f,0x493b76,0x343b6a,0x202956,0x151934},
    {0x0d142f,0x293760,0x464c79,0x9e819c,0x363d64,0x2c3554,0x1d2a4b,0x121e38,true},
    {0x101734,0x213e78,0x4979a9,0xc1d7e0,0x304e7c,0x243c67,0x153359,0x102544,false,true},
    {0x191335,0x433870,0xb27699,0xf5c098,0x634973,0x3e3364,0x272552,0x211d40,false,true},
    {0x261837,0x623b72,0xf27e77,0xffdb86,0x704273,0x573668,0x34294f,0x221737},
    {0x365581,0x94bfc7,0xffca96,0xffecaa,0xad7283,0x735671,0x494569,0x2b334a}
};
void sky(Sheet& s,int bottom,int mx,int my,int r,const Weather& pal,Dice& d,bool sun=false){
    Color high=pal.zenith;
    for(int y=0;y<=bottom;++y){
        double v=double(y)/bottom;
        Color c=v<.55?blend(high,pal.blue,v/.55):v<.805?blend(pal.blue,pal.haze,(v-.55)/.255):blend(pal.haze,pal.low,(v-.805)/.195);
        s.hline(0,y,s.w,c);
    }
    s.glow(mx,my,r*5,r*4,0x7ca7f9,.32);
    s.glow(mx-5,bottom,s.w/3,bottom/3,pal.low,.55);
    for(int i=0;i<s.w*bottom/(sun?900:240);i++){
        int x=d(s.w),y=d(bottom*7/10);
        Color c=blend(s.rgb(x,y),d.one(3)?0xffda97:0xd5f4ff,d(20,85)*.01);
        if(d.one(26))star(s,x,y,c,1);
        else s.pt(x,y,c);
    }
    if(!pal.wet){
        s.glow(mx,my,r*3,r*3,0xffd489,.43);
        s.glow(mx,my,r*2,r*2,0xffdd99,.45);
        s.circle(mx,my,r,sun?0xffe778:0xffdc90);
        s.circle(mx,my-1,r-1,0xffedb4);
        s.circle(mx+1,my-2,r-3,0xfff5cb);
        if(r>9&&!sun){
            for(int i=0;i<33;i++){
                int a=d(-r+1,r-1),b=d(-r+2,r-2);
                if(a*a+b*b<(r-3)*(r-3)&&(a<0||b>2))s.oval(mx+a,my+b,d(1,3),d(0,2),d.one(2)?0xffedb3:0xffe6a8);
            }
            s.hline(mx-6,my+r-5,11,0xffefbe);s.hline(mx-3,my+r-6,9,0xffefbe);
        }
    }
}
void cloud(Sheet& s,int x,int y,int w,int h,Color dark,Color lit,Dice& d){
    // A wind-swept anvil of cumulus with stepped, warm undersides.
    for(int i=0;i<16;i++){
        int xx=x+d(w),k=d(1,std::max(2,h/3)),f=d(0,h/2);
        s.hline(xx-w/6,y+f/2,d(3,w/2),blend(dark,lit,double(k)/h));
    }
    for(int i=0;i<w;++i){
        double t=double(i)/w;
        double body=std::sin(t*3.14)*(.37+.21*std::sin(t*10)+.14*std::cos(26*t));
        double tail=std::max(0.,1-std::abs((t-.6)*5.3));
        int amount=int(h*(body+.51*std::sqrt(tail)))+d(0,1);
        if(amount>0)s.vline(x+i,y-amount,amount,blend(dark,lit,.05+.16*t));
        if(amount>2)s.vline(x+i,y-std::min(3,amount),std::min(3,amount),blend(dark,lit,.37));
    }
    for(int i=0;i<11;i++){
        int a=d(15,85)*w/100;int k=d(1,std::max(1,h/3));
        s.oval(x+a,y-k-1,k+d(1,w/10),k,blend(dark,lit,d(0,22)*.01));
    }
    for(int i=0;i<15;i++)s.hline(x+d(0,w-3),y+d(-1,3),d(3,std::max(4,w/3)),blend(dark,lit,d(40,84)*.01));
}
void ridge(Sheet& s,std::initializer_list<P> points,int base,Color color,Color rim,Dice& d,bool snow=false){
    std::vector<int> height(s.w,base);
    auto a=*points.begin();
    for(auto b:points){
        if(b.x()<=a.x()){a=b;continue;}
        bool lit=b.y()>a.y();
        for(int i=a.x();i<b.x();i++){
            if(i<0||i>=s.w)continue;
            double u=double(i-a.x())/(b.x()-a.x());
            int y=int(a.y()+(b.y()-a.y())*u+1.2*std::sin(i*.47)+.72*std::sin(i*1.95)+d(0,1));
            y=std::min(y,base);height[i]=y;
            s.vline(i,y,base-y+1,color);
            if(lit){
                int k=qRound((base-y)*(.18+.15*std::sin(u*8+.7)+.03*d(4)));
                s.vline(i,y,k,blend(color,rim,.16));
            }
        }
        a=b;
    }
    for(int x=0;x<s.w;++x){
        int top=height[x];
        if(top>=base-2)continue;
        bool lit=height[std::min(s.w-1,x+3)]>top;
        if(!lit&&!d.one(4))continue;
        int k=std::min(base-top-2,d(1,5)+(lit&&d.one(6)?d(2,8):0));
        Color c=blend(color,rim,(lit?.3:.12)+d(0,18)*.01);
        for(int i=0;i<=k;i++){
            int j=x-i/2-i/4;
            if(j>=0&&height[j]<=top+i)s.pt(j,top+i,c);
        }
        if(snow&&top<base-18){
            int n=std::clamp((base-top-16)/4+d(0,2),1,k+1);
            for(int i=0;i<n;++i)if(x-i/2>=0&&height[x-i/2]<=top+i)s.pt(x-i/2,top+i,blend(rim,0xffdec2,lit?.43:.1));
        }
    }
    for(int x=0;x<s.w;x++)for(int y=height[x];y<=base;y++){
        double v=double(y-height[x])/std::max(1,base-height[x]);
        s.tint(x,y,rim,v*v*.32);
    }
}
void forest(Sheet& s,int base,int height,int number,Color deep,Color high,Dice& d){
    for(int i=0;i<number;i++){
        int x=d(s.w),h=d(std::max(2,height/3),height);
        spruce(s,x,base,h,deep,high,d);
    }
}
}
void star(Sheet& s,int x,int y,Color c,int r){
    for(int k=1;k<=r;k++){
        double f=double(r-k+1)/(r+1);
        s.tint(x+k,y,c,f);s.tint(x-k,y,c,f);s.tint(x,y-k,c,f);s.tint(x,y+k,c,f);
    }
    s.pt(x,y,c);
}
void spruce(Sheet& s,int x,int base,int h,Color shade,Color rim,Dice& rng,int side){
    int y=base-h;
    s.vline(x,y,h,shade);
    if(h>32)s.box(x-h/115,y+h/4,h/115*2+1,h*3/4,shade);
    if(h<10){
        for(int k=2;k<h;k++){int w=k/5+rng(2);s.hline(x-w,y+k,2*w+1,shade);}
        if(h>6)s.vline(x,y,2,rim);
        return;
    }
    int dir=rng(2)?1:-1;
    for(int row=2;row<h*9/10;row+=std::max(2,row/9)+rng(2)){
        int w=std::max(1,row/5+1+rng(-row/28,row/28)),drop=w/2+rng(1,row/12+1);
        for(int sign:{dir,-dir}){
            int reach=w+rng(0,std::max(1,w/2)),end=drop+rng(-1,2);
            for(int i=0;i<=reach;i++){
                int top=y+row+end*i/reach+rng(-1,0);
                int len=std::max(1,(reach-i)*2/3+1+rng(0,1+reach/4));
                if(i>0&&i>reach-2&&rng.one(3))continue;
                s.vline(x+sign*i,top,len,shade);
                if(sign==side&&i>w/4&&!rng.one(3))s.vline(x+sign*i,top,rng(1,std::max(1,len/3)),rim);
                if(h>48&&rng.one(3))s.vline(x+sign*i,top+len-1,rng(1,3),shade);
            }
        }
        dir=-dir;
    }
    s.pt(x,y,rim);
}
void village(Sheet& s,int x,int base,int span,int layers,Dice& d,int kind){
    for(int layer=layers-1;layer>=0;--layer){
        int depth=base-layer*5;
        for(int a=x;a<x+span;){
            int w=d(6,13),h=d(4,10)+(kind==2?d(1,20):0);
            int y=depth-h-d(0,2);Color side=blend(0x1a2241,0x735477,.14*layer),front=blend(side,0x994c65,d(13,39)*.01);
            int peak=a+w/3;
            s.box(a,y,w,depth-y+1,side);s.box(a,y,w/2,depth-y,front);
            s.poly({{a-1,y},{peak,y-4},{a+w/2,y}},front);
            if(kind!=2){
                if(d.one(2))s.box(a+w-3,y-6,2,5,side);
                s.poly({{peak,y-4},{a+w-2,y-4},{a+w+1,y},{a+w/2,y}},side);
                s.hline(peak,y-4,w/2,layer?0xa16880:0xc47a68);
                s.stroke(a-1,y,peak,y-4,0x9c6074);
                if(d.one(3))s.pt(peak,y-2,gold);
            }else{
                s.hline(a,y,w,0x895376);s.box(a+1,y-2,w/2,2,side);s.vline(a+3,y-d(3,10),7,side);
            }
            for(int i=1;i<w-1;i+=3)for(int j=y+2;j<depth;j+=4)if(!d.one(3)){
                Color c=d.one(3)?0xff995b:0xffd780;
                if(d.one(6))s.glow(a+i,j,5,5,0xfd772f,.5);
                s.box(a+i,j,d(1,2),d(1,2),c);
            }
            a+=w+d(-1,3);
        }
        s.hline(x,depth+1,span,0x242644);
    }
    for(int i=x;i<x+span;i+=d(4,13))s.hline(i,base+1,d(1,4),d.one(2)?0xf4774c:0xffcc77);
}
namespace {
void clockTower(Sheet& s,int x,int base,int h){
    int y=base-h;
    s.box(x-5,y,11,h,0x2c254a);s.box(x-4,y,6,h,0x73405c);s.box(x-3,y+8,1,h-8,0x97505b);
    s.box(x-6,y-1,13,2,0x47274b);s.hline(x-5,y-1,11,0xf59469);
    s.poly({{x-6,y-2},{x-2,y-9},{x,y-15},{x+3,y-7},{x+6,y-2}},0x262649);
    s.path({{x-6,y-2},{x-2,y-9},{x,y-15}},0x9e647c);
    s.vline(x,y-19,7,0x30234d);s.pt(x,y-19,0xffdd91);
    s.glow(x,y+4,8,8,0xff773d,.55);s.circle(x,y+4,3,0x462334);s.circle(x,y+4,2,0xffdb86);
    s.path({{x-1,y+3},{x,y+4},{x+1,y+3}},0x623438);
    for(int i=10;i<h-1;i+=5){s.vline(x-1,y+i,3,honey);s.vline(x+2,y+i,3,0xea8057);}
}
void lakeWater(Sheet& s,int y,int mx,Dice& d){
    for(int i=y;i<s.h;i++){
        double f=double(i-y)/(s.h-y);
        Color c=blend(0x805884,0x162249,std::min(1.,f*1.45));
        s.hline(0,i,s.w,c);
        for(int x=0;x<s.w;x+=d(1,10)){
            int j=std::max(0,y-d(1,3)-(i-y)*2/3);
            Color k=s.rgb(std::clamp(x+d(-3,3),0,s.w-1),j);
            s.hline(x,i,d(1,12),blend(c,k,.54-.22*f));
        }
        if(d.one(2))s.hline(mx-d(3,17),i,d(9,31),blend(c,0xffbc71,.36));
        for(int k=0;k<4;k++)s.hline(mx+d(-7,6)+int(d(-31,31)*f),i,d(1,7),blend(c,0xffd78d,d(30,93)*.01));
    }
    for(int j=0;j<65;j++){
        int x=d(s.w),len=d(4,34);
        for(int k=0;k<len;k+=d(1,4))s.hline(x+d(-2,2),y+k,d(1,4),blend(0xffab5a,0x493a70,.27+.68*k/len));
    }
}
}
QImage titleLake(){
    Sheet s(480,270);Dice d(349036);
    Weather pal={0x0c1030,0x334b91,0xb16e9d,0xffc68b,0x51467e,0x38376b,0x22264b,0x141938};
    sky(s,132,318,49,22,pal,d);
    for(auto q:{QRect(85,81,80,10),QRect(174,76,102,9),QRect(230,70,43,5),QRect(354,55,126,22),QRect(396,37,64,11),
        QRect(-10,112,137,27),QRect(204,107,59,8),QRect(250,92,107,15),QRect(282,107,71,5),QRect(328,101,155,20),
        QRect(318,67,44,4),QRect(169,101,64,9)}){
        Color c=blend(s.rgb(q.center().x(),q.y()),0x242153,.39);
        cloud(s,q.x(),q.y(),q.width(),q.height(),c,blend(c,0xf79395,.7),d);
    }
    for(int i=0;i<42;i++){
        int x=d(175,422),y=d(76,127);
        for(int j=x;j<x+d(6,32);j++)s.tint(j,y,0xffbdd4,.2);
    }
    ridge(s,{{0,119},{79,96},{144,113},{202,87},{226,105},{267,87},{293,113},{314,98},{340,114},{387,79},{406,89},{425,69},{480,114}},147,0x655683,0xe8b1bb,d,true);
    ridge(s,{{0,87},{68,119},{146,97},{170,105},{187,90},{202,97},{222,73},{229,78},{234,75},{247,93},{255,97},{271,116},{283,108},{300,123},{343,98},{365,111},{389,95},{407,90},{433,66},{450,79},{480,60}},148,0x3c3e73,0x9685b6,d,true);
    ridge(s,{{0,67},{93,93},{139,116},{173,102},{194,119},{219,112},{245,130},{267,128},{296,142},{320,141},{359,115},{387,112},{439,82},{480,81}},151,0x2d3165,0x635583,d);
    s.glow(298,129,95,26,0xff947d,.31);
    s.glow(220,125,76,23,0xff8371,.21);
    for(int i=0;i<220;i++){
        int x=d(111,390),y=d(124,149);
        if(y>133||x<242||x>346)s.hline(x,y,d(1,2),d.one(3)?0xffc975:0x885171);
    }
    for(auto q:{QPoint(264,138),QPoint(340,136),QPoint(202,132)})
        s.glow(q.x(),q.y(),60,19,0xfa7750,.27);
    village(s,86,151,142,3,d);village(s,220,154,66,3,d);village(s,289,153,75,1,d);
    village(s,329,158,142,3,d);
    clockTower(s,272,151,24);clockTower(s,371,151,20);
    lakeWater(s,158,318,d);
    for(int i=0;i<39;i++){
        int x=d(12,200);spruce(s,x,180,180-x/2+d(-52,13),0x1a2346,0x343762,d);
    }
    for(int i=0;i<21;i++){
        int x=d(391,480);spruce(s,x,185,d(53,136),0x1a2346,0x323660,d,-1);
    }
    for(int i=0;i<330;i++){
        int x=d(0,160),y=d(0,255);
        if(y<115&&x>12)continue;
        if(y>110)s.tint(x,y,0x090e2d,.4);
    }
    return s.image;
}
QImage titleBridge(){
    Sheet s(480,270);Dice d(2765);
    constexpr Color rock=0x191932,rim=0x584665;
    for(int x=5;x<540;x+=65){
        for(int i=-32;i<=32;i++){
            int a=std::abs(i);
            int y=227-int(std::sqrt(std::max(0,27*27-i*i)));
            if(a<28){
                s.vline(x+i,188,y-188,rock);
                if(a<27)s.vline(x+i,y-4,3,i<0?0x503652:0x302644);
                if(a>=26)s.vline(x+i,y-8,8,0x302644);
            }else{
                s.vline(x+i,188,74,rock);
                if(a==28)s.vline(x+i,214,42,i<0?rim:0x362744);
            }
        }
        s.box(x+25,222,15,3,rock);s.hline(x+25,222,15,0x3b2e48);
        s.box(x+23,251,19,8,rock);s.hline(x+24,251,17,0x3e3045);
        for(int j=0;j<132;j++){
            int xx=x+d(-32,32),yy=d(193,249);
            if((s.rgb(xx,yy)&0xffffffu)==rock)s.hline(xx,yy,d(1,4),d.one(3)?0x292340:0x11172f);
        }
    }
    s.box(0,182,480,11,rock);
    s.hline(0,182,480,0x90738b);s.hline(0,183,480,0x473552);s.hline(0,186,480,0x543852);
    s.hline(0,192,480,0x392c47);s.hline(0,178,480,rock);
    for(int x=2;x<480;x+=6){s.vline(x,178,5,rock);s.box(x,185,4,2,0x10122c);}
    for(int x=8;x<480;x+=65){
        s.box(x-3,188,6,10,0x322541);s.hline(x-3,188,6,rim);
        s.glow(x,191,10,7,0xf2762d,.5);s.box(x-1,190,3,2,0xffb355);s.pt(x,190,0xffffbc);
    }
    return s.image;
}
} // namespace post::px
namespace post::px {
void Horizon::load(int station){
    station=std::clamp(station,0,11);
    if(station==region)return;
    region=station; const auto &pal=weather[region];
    Sheet top(312,106),mid(540,106),near(540,106),trees(666,106);
    Dice d(98134+region*291);
    int x0=region%2?109:207;
    int y0=region==11?47:region==10?36:27;
    if(region==4||region==8){x0=174;y0=20;}
    if(region==5)x0=128;
    px::sky(top,67,x0,y0,region==0||region>=10?13:10,pal,d,region>=10);
    for(int i=0;i<15;++i){
        int x=d(-40,310),y=d(13,57);
        if(std::abs(x-x0)<45&&y<y0+6)y+=19;
        Color c=blend(top.rgb(std::clamp(x,0,310),std::min(y,64)),pal.blue,.58);
        cloud(top,x,y,d(21,81),d(3,10),c,blend(c,pal.low,.58),d);
    }
    if(region==5||region==8)for(int i=0;i<312;i++){
        int y=16+int(7*std::sin(i*.061)+4*std::cos(i*.16));
        for(int k=0;k<25;k++)top.tint(i,y-k,0x66ffd2,.32*(1-k/25.)*(.67+.33*std::cos(i*.091)));
    }
    for(int y=68;y<106;y++)top.hline(0,y,312,blend(pal.blue,pal.deep,(y-68.)/37.));
    for(int i=0;i<180;i++){
        int x=d(300),y=d(68,105);
        top.hline(x,y,d(1,12),blend(pal.blue,pal.haze,d(4,45)*.01));
    }
    for(int y=68;y<106;y++){
        top.hline(x0+d(-6,3),y,d(2,9),blend(pal.blue,pal.low,d(2,7)*.1));
        if(d.one(2))top.hline(x0+d(-17,-7),y,d(2,8),blend(pal.blue,pal.low,.32));
    }
    if(region==3||region==6||region==10){
        ridge(mid,{{0,51},{27,41},{54,45},{84,29},{113,48},{138,53},{157,58},{230,57},{254,49},{263,44},{290,47},{327,52},{378,39},{402,57},{484,60},{511,52},{540,51}},67,pal.peaks,pal.haze,d);
    }else{
        ridge(mid,{{0,49},{37,28},{48,32},{74,45},{93,32},{99,35},{109,26},{129,41},{144,51},{172,41},{202,55},{238,34},{248,42},{267,22},{292,48},{326,30},{349,42},{383,34},{416,49},{482,36},{523,53},{540,49}},67,pal.peaks,pal.haze,d,region!=2&&region!=5);
    }
    ridge(mid,{{0,53},{44,41},{66,52},{90,44},{143,55},{170,51},{221,59},{269,42},{305,49},{324,58},{391,48},{415,54},{449,40},{504,48},{540,53}},68,pal.hills,pal.haze,d);
    for(int i=0;i<120;i++){int x=d(mid.w);mid.pt(x,d(58,67),d.one(3)?honey:pal.peaks);}
    if(region==3||region==6||region==10){
        // A harbour, with a lighthouse and anchored trawlers.
        for(int x:{44,287,461}){
            int y=region==6?39:34;
            near.poly({{x-7,73},{x-4,y},{x+4,y},{x+7,73}},pal.hills);
            near.box(x-5,y+10,11,6,0xab4551);near.box(x-6,y+21,13,5,0x80405a);
            near.box(x-6,y,13,3,night);near.box(x-5,y-7,11,7,0x753348);
            near.box(x-4,y-6,9,5,honey);near.box(x-2,y-6,5,4,paper);
            near.poly({{x-6,y-8},{x,y-13},{x+6,y-8}},pal.deep);
            near.glow(x,y-4,7,5,0xffed87,.4);
            village(near,x-10,75,52,1,d);
        }
        for(int x:{12,124,236,321,406,508}){
            int y=d(77,90);
            near.poly({{x-8,y},{x+10,y},{x+6,y+3},{x-4,y+3}},pal.deep);
            near.vline(x,y-15,16,pal.deep);
            near.poly({{x-6,y-2},{x-1,y-12},{x-1,y-2}},pal.peaks);near.pt(x+2,y-3,honey);
        }
    }else if(region==5||region==8){
        forest(near,82,37,145,pal.forest,pal.peaks,d);
        near.box(0,82,near.w,18,pal.forest);
        for(int x:{36,155,351,405}){
            village(near,x,87,53,1,d);
            if(pal.snow)near.hline(x,88,53,0xa7d9ef);
        }
    }else{
        bool city=region==2||region==7||region==9;
        for(int x=-7;x<near.w;x+=129){
            village(near,x,73,city?132:85,city?2:1,d,city?2:0);
            if(!city||x%2)clockTower(near,x+35,72,city?27:16);
            for(int i=0;i<18;i++){
                int a=x+d(80);near.hline(a,75+d(3),d(1,2),blend(pal.hills,honey,.56));
                if(d.one(2))near.pt(a,80+d(4),0xe28551);
            }
        }
    }
    for(int x=0;x<trees.w;x+=d(23,61)){
        int h=d(16,44);
        if(region==3||region==6||region==10)h/=2;
        for(int k=0;k<d(2,5);k++)spruce(trees,x+k*6,106,h-d(0,9),pal.deep,pal.forest,d,-1);
    }
    for(int x=64;x<trees.w;x+=222){
        trees.box(x,12,3,94,pal.deep);trees.box(x-6,20,15,2,pal.deep);
        trees.box(x-5,18,2,3,pal.deep);trees.box(x+6,18,2,3,pal.deep);
        trees.hline(x,14,3,0x895362);trees.pt(x+1,12,honey);
    }
    for(int x=0;x<trees.w;x++){
        double v=mod(x-64,222)/222.;
        int y=17+int(12*v*(1-v));trees.pt(x,y,pal.deep);
    }
    sky=std::move(top.image);mountains=std::move(mid.image);
    town=std::move(near.image);foreground=std::move(trees.image);
}
void Horizon::paint(Sheet& s,int x,int y,int w,int h,qint64 ms)const{
    if(region<0)return;
    {
        QPainter p(&s.image);p.setClipRect(x,y,w,h);p.drawImage(x,y,sky);
        auto scroll=[&](const QImage& a,int div,int shift){
            int offset=mod(int(ms/div)+shift,a.width());
            p.drawImage(x-offset,y,a);
            if(offset+w>a.width())p.drawImage(x-offset+a.width(),y,a);
        };
        scroll(mountains,280,16);scroll(town,93,23);scroll(foreground,18,88);
    }
    const auto &pal=weather[region];
    if(!pal.wet&&!pal.snow){
        for(int k=0;k<10;k++){
            int a=int(ms/150)+k*47;int b=y+mod(k*17,35);
            if(std::sin((k*921+ms)*.002)>.7)s.tint(x+mod(a,w),b,paper,.65);
        }
    }else{
        Dice d(88031);
        for(int k=0;k<(pal.wet?104:78);k++){
            int xx=x+mod(d(w)-int(ms/(pal.wet?7:24)),w);
            int yy=y+mod(d(h)+int(ms/(pal.wet?6:d(32,61))),h);
            int n=pal.wet?d(2,5):d(0,1);
            for(int j=0;j<=n;j++)
                if(xx-j>=x&&yy+j<y+h)s.tint(xx-j,yy+j,0xe1f8ff,pal.snow?.82:.29);
        }
    }
}
} // namespace post::px
