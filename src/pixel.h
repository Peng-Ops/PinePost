#pragma once
#include <QImage>
#include <QPoint>
#include <QRect>
#include <QPainter>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

// The art is composed at its native resolution. All coordinates in this
// namespace are whole texels. We never resample a character to animate it.
namespace post::px {
using P=QPoint;
using Color=unsigned;
constexpr Color line=0x15152b, night=0x10142b, paper=0xffefc2,
                honey=0xffbf56, gold=0xffdf81, amber=0xed773d,
                sprig=0x8ae0b4, mint=0x49c3ad, charcoal=0x211829;
inline int red(Color c){return int(c>>16)&255;}
inline int green(Color c){return int(c>>8)&255;}
inline int blue(Color c){return int(c)&255;}
inline Color color(int r,int g,int b){return (std::clamp(r,0,255)<<16)|(std::clamp(g,0,255)<<8)|std::clamp(b,0,255);}
inline Color blend(Color a,Color b,double f){
    return color(int(red(a)+(red(b)-red(a))*f+.5),
                 int(green(a)+(green(b)-green(a))*f+.5),
                 int(blue(a)+(blue(b)-blue(a))*f+.5));
}
inline int mod(int x,int n){return (x%n+n)%n;}
struct Dice {
    uint32_t seed;
    explicit Dice(uint32_t s):seed(s){}
    uint32_t next(){seed^=seed<<13u;seed^=seed>>17u;seed^=seed<<5u;return seed;}
    int operator()(int n){return int(next()%unsigned(std::max(n,1)));}
    int operator()(int a,int b){return a+(*this)(b-a+1);}
    bool one(int n){return (*this)(n)==0;}
};
struct Sheet {
    QImage image;
    int w,h;
    Sheet(int width,int height):image(width,height,QImage::Format_ARGB32_Premultiplied),w(width),h(height){image.fill(0);}
    explicit Sheet(QImage src):image(std::move(src)),w(image.width()),h(image.height()){}
    bool inside(int x,int y)const{return unsigned(x)<unsigned(w)&&unsigned(y)<unsigned(h);}
    Color rgb(int x,int y)const{return inside(x,y)?reinterpret_cast<const QRgb*>(image.constScanLine(y))[x]:0;}
    void pt(int x,int y,Color c){if(inside(x,y)) reinterpret_cast<QRgb*>(image.scanLine(y))[x]=c|0xff000000u;}
    void tint(int x,int y,Color c,double f){if(inside(x,y))pt(x,y,blend(rgb(x,y),c,f));}
    void box(int x,int y,int width,int height,Color c){
        const int l=std::max(0,x),r=std::min(w,x+width);
        if(l>=r)return;
        for(int j=std::max(0,y);j<std::min(y+height,h);++j){
            auto *row=reinterpret_cast<QRgb*>(image.scanLine(j));std::fill(row+l,row+r,c|0xff000000u);
        }
    }
    void hline(int x,int y,int n,Color c){box(x,y,n,1,c);}
    void vline(int x,int y,int n,Color c){box(x,y,1,n,c);}
    void stroke(int x,int y,int X,int Y,Color c,int n=1){
        int dx=std::abs(X-x),dy=-std::abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,err=dx+dy;
        for(;;){box(x,y,n,n,c);if(x==X&&y==Y)break;int e=err*2;
            if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
    }
    void path(std::initializer_list<P> list,Color c,int n=1){
        auto it=list.begin();auto last=*it++;for(;it!=list.end();++it){
            stroke(last.x(),last.y(),it->x(),it->y(),c,n);last=*it;}
    }
    void poly(std::initializer_list<P> list,Color c){
        auto a=*(list.end()-1);
        int top=h,bottom=-1;
        for(auto b:list){top=std::min(top,b.y());bottom=std::max(bottom,b.y());}
        for(int y=std::max(0,top);y<=std::min(h-1,bottom);y++){
            std::array<int,64> xs{};int n=0;
            for(auto b:list){
                if((a.y()<=y&&b.y()>y)||(b.y()<=y&&a.y()>y))
                    xs[n++]=qRound(a.x()+double((y-a.y())*(b.x()-a.x()))/(b.y()-a.y()));
                a=b;
            }
            std::sort(xs.begin(),xs.begin()+n);
            for(int i=1;i<n;i+=2)hline(xs[i-1],y,xs[i]-xs[i-1]+1,c);
        }
        for(auto b:list){stroke(a.x(),a.y(),b.x(),b.y(),c);a=b;}
    }
    void oval(int x,int y,int rx,int ry,Color c){
        if(!ry){hline(x-rx,y,rx*2+1,c);return;}
        for(int k=-ry;k<=ry;k++){double t=k/(ry+.31);int d=int((rx+.32)*std::sqrt(1-t*t));hline(x-d,y+k,d*2+1,c);}
    }
    void circle(int x,int y,int r,Color c){oval(x,y,r,r,c);}
    void glow(int x,int y,int rx,int ry,Color c,double strength=1.0){
        for(int j=std::max(0,y-ry);j<=std::min(h-1,y+ry);j++)
            for(int i=std::max(0,x-rx);i<=std::min(w-1,x+rx);i++){
                double u=double(i-x)/rx,v=double(j-y)/ry,d=1-u*u-v*v;
                if(d>0)tint(i,j,c,strength*d*d*d);
            }
    }
    void cut(int x,int y,int width,int height,int k,Color c){
        box(x+k,y,width-k*2,height,c);box(x,y+k,width,height-k*2,c);
        for(int j=1;j<k;j++){hline(x+k-j,y+j,width-2*(k-j),c);hline(x+k-j,y+height-1-j,width-2*(k-j),c);}
    }
    void over(const QImage& a,int x,int y,bool mirror=false,int scale=1){
        QPainter p(&image);p.translate(x+(mirror?a.width()*scale:0),y);
        p.scale(mirror?-scale:scale,scale);p.drawImage(0,0,a);
    }
};
enum class Pose { Idle, Walk, Hold, Carry, Take, Post, Jump, Think, Cheer, Sad, Read };
QImage panda(Pose pose,int cell,bool closed=false,int uniform=0);
QImage souvenir(int chapter);
QImage stamp(int station);
QImage face(int person,int blink=0,int uniform=0);
QImage icon(int uniform=0);
QImage railMap();
QPoint stationPoint(int chapter);
QImage titleLogo();
void bicycle(Sheet&,int x,int ground,double angle,bool mail);
void stationProps(Sheet&,int chapter,qint64 ms,int ending);
void spruce(Sheet&,int x,int base,int height,Color shade,Color rim,Dice&,int side=1);
void package(Sheet&,int x,int y,int w,int h,bool letter=false);
void village(Sheet&,int x,int base,int span,int layers,Dice&,int kind=0);
void star(Sheet&,int x,int y,Color c,int r=1);
void beam(Sheet&,int x,int y,int h,bool lit=true);
struct Horizon {
    QImage sky, mountains, town, foreground;
    int region=-1;
    void load(int station);
    void paint(Sheet& s,int x,int y,int w,int h,qint64 ms)const;
};
QImage dawnRide(Horizon&,qint64 ms,int uniform);
struct Coach {
    QImage room, inBox, outBox, tray, machine;
    Horizon view;
    Coach();
    QImage frame(int chapter,qint64 ms) ;
};
struct TitleArt {
    QImage lake, bridge, bank, locomotive, emblem;
    TitleArt();
    QImage frame(qint64 ms,bool end=false,int uniform=0)const;
};
} // namespace post::px
