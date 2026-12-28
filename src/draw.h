#pragma once
#include "window.h"
#include <cmath>
namespace post::paint {
using R=QRectF;
using V=QPointF;
using C=QColor;
inline const C ink("#372234"),dim("#966049"),dark("#100f22"),white("#fff2d3"),cream("#ffdea1"),
    gold("#ffc85b"),green("#10464b"),teal("#6ddeb6"),red("#eb6450"),orange("#f78b45"),blue("#87c8ee"),
    deck("#222139"),deep("#181a31"),sea("#19404b"),sky("#b4c9dd"),mute("#8391a9"),brown("#643740"),
    brass("#c97942"),warm("#f8b565"),ice("#dde6ee");
constexpr int center=Qt::AlignCenter,left=Qt::AlignVCenter|Qt::AlignLeft,right=Qt::AlignVCenter|Qt::AlignRight;
inline R box(double x,double y,double w,double h){return {x-w/2,y-h/2,w,h};}
inline R pad(R r,double k){return r.adjusted(k,k,-k,-k);}
inline double clamp(double x){return std::min(1.,std::max(0.,x));}
inline double ease(double x){x=clamp(x);return x*x*(3-2*x);}
inline double lerp(double x,double y,double f){return x+(y-x)*f;}
inline QString two(int n){return QString("%1").arg(n,2,10,QChar('0'));}
inline C alpha(C c,int a){c.setAlpha(std::clamp(a,0,255));return c;}
inline C mixColor(C a,C b,double f){return C::fromRgb(px::blend(a.rgb(),b.rgb(),f));}
extern bool systemType;
QFont font(int size,bool bold=true,int family=0,double spacing=0);
void txt(QPainter&,R,const QString&,double,C,int align=center,bool bold=true,int face=0,double spacing=0);
void pix(QPainter&,R,const QString&,int,C,int align=center,double tracking=0);
void glowText(QPainter&,R,const QString&,int,C,int align=center,double tracking=0);
void para(QPainter&,R,const QString&,int,C,bool bold=false,int line=0,int align=Qt::AlignLeft);
void cut(QPainter&,R,int border,C);
void plate(QPainter&,R,int cutSize,C fill,C line=Qt::transparent,int width=0);
void line(QPainter&,V,V,C,double width=2,bool dash=false);
void dot(QPainter&,V,double,C,C outline=Qt::transparent,double w=0);
void rivet(QPainter&,V,int r=5);
void glyph(QPainter&,V,double,Glyph,C,double w=2.4);
void bevel(QPainter&,R,C fill,C shine,C edge,int k=4,bool depressed=false);
void frame(QPainter&,R,C fill=deck,bool wood=false);
void note(QPainter&,R,const QImage&,bool airmail=true);
void tag(QPainter&,R,C,C,const QString&,int size=18);
void letter(QPainter&,R,const QString&,bool active=false);
void star(QPainter&,V,double,bool on=true);
void sprite(QPainter&,R,const QImage&);
void pin(QPainter&,V,C,int size);
Glyph opIcon(Op);
} // namespace post::paint
