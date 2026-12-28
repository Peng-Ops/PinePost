#include "atelier.h"
#include <QLineF>
#include <QPainterPath>

namespace post::depot {
using namespace paint;
namespace {
QImage mailbag(int state){
    px::Sheet s(32,36);
    px::Color rim=state==1?0xffda5f:state==2?0x86e3b8:0xf0ba74;
    px::Color body=state==1?0xea812b:state==2?0x2c977c:0xb05c40;
    px::Color shade=px::blend(body,0x381932,.55);
    s.poly({{10,1},{21,1},{19,7},{24,10},{30,21},{31,30},{27,35},{4,35},{0,31},{1,20},{6,10},{12,7}},px::line);
    s.poly({{11,2},{20,2},{17,7},{22,10},{28,20},{29,29},{26,33},{5,33},{2,30},{3,20},{7,11},{14,7}},shade);
    s.poly({{11,2},{20,2},{17,7},{21,11},{26,20},{26,29},{20,32},{5,32},{2,28},{4,19},{8,11},{14,7}},body);
    s.path({{11,2},{19,2},{16,6},{20,10}},rim);
    s.path({{11,9},{6,15},{3,24}},rim,2);
    s.path({{19,10},{24,17},{25,25}},px::blend(body,rim,.33),2);
    s.path({{6,27},{4,30},{9,32}},shade);s.path({{22,29},{27,27},{25,31}},shade);
    s.cut(8,6,15,4,1,px::line);s.box(9,7,13,2,px::gold);s.vline(21,9,5,px::honey);
    s.cut(5,14,22,15,2,0x482339);s.cut(6,15,20,13,1,state==1?0xffde6a:0xffebbc);
    s.hline(7,15,18,0xfffbd4);s.pt(7,16,0x7b3541);
    return s.image;
}
QImage carriage(bool engine,bool focus){
    px::Sheet s(40,38);
    auto main=focus?0xe68a35u:engine?0xc14d39u:0x257071u;
    auto hi=focus?0xffdd6eu:engine?0xffab53u:0x63c6a5u;
    for(int x:{9,30}){
        s.circle(x,32,5,px::line);s.circle(x,32,4,0x8c4a3d);s.circle(x,32,3,0x321b30);
        s.circle(x,32,1,px::honey);
    }
    s.box(0,25,40,4,px::line);s.hline(1,26,38,0xbd633a);
    if(engine){s.box(6,2,8,8,px::line);s.cut(4,1,12,4,1,px::line);s.hline(5,2,10,px::honey);}
    s.cut(2,7,36,23,2,px::line);s.box(3,8,34,20,main);
    s.box(5,12,30,14,px::blend(main,0x1e2032,.45));s.hline(4,26,32,hi);
    s.cut(1,6,38,5,2,px::line);s.hline(4,7,32,hi);s.hline(5,8,31,main);
    for(int x:{5,31}){
        s.box(x,12,4,9,px::line);s.box(x+1,13,2,7,px::honey);
        s.hline(x+1,14,2,px::paper);s.hline(x,16,4,px::line);
        s.box(x,22,4,1,hi);
    }
    s.cut(9,11,22,15,2,0x4a2536);s.cut(10,12,20,13,1,focus?px::gold:px::paper);
    s.hline(4,28,32,px::honey);s.box(5,29,30,2,px::line);
    return s.image;
}
QImage lantern(bool red){
    px::Sheet s(36,46);
    auto main=red?0xce3536u:0x22263cu,hi=red?0xff9260u:0xc1d6d8u;
    auto mid=red?0x972335u:0x101128u;
    s.vline(17,0,46,0xd59949);s.box(15,39,5,6,0x9b3836);s.vline(16,39,5,px::honey);
    s.cut(0,5,36,30,8,0x1b1022);s.cut(1,6,34,28,7,hi);s.cut(2,7,32,26,7,mid);
    s.cut(4,7,28,26,7,main);
    for(int i:{0,1}){
        int a=i?35:0,dir=i?-1:1;
        auto c=px::blend(main,hi,.38);
        s.path({{a+dir*13,7},{a+dir*9,13},{a+dir*8,21},{a+dir*11,29},{a+dir*13,32}},c);
        s.path({{a+dir*10,8},{a+dir*5,14},{a+dir*5,23},{a+dir*9,30}},mid);
        s.vline(a+dir*3,15,7,hi);
    }
    s.cut(8,9,20,21,6,red?0xb42432:0x17182b);
    s.cut(9,2,18,6,2,0x1f1829);s.cut(10,3,16,4,1,0x9e482a);
    s.hline(11,3,14,px::honey);s.hline(14,4,5,px::paper);
    s.cut(10,32,16,6,1,0x211a2d);s.box(11,33,14,3,0xb66738);
    s.hline(12,33,12,px::gold);s.hline(14,37,8,px::honey);
    return s.image;
}
QImage door(int state){
    px::Sheet s(36,52);
    auto color=state==1?0xc86c32u:state==2?0x368472u:0x265264u;
    auto edge=state==1?0xffcf55u:state==2?0x74d3aeu:0x719394u;
    s.cut(0,0,36,52,2,px::line);s.cut(1,1,34,49,2,edge);s.box(2,2,32,47,color);
    s.box(3,3,30,22,0x132232);s.hline(4,24,28,edge);
    for(int y:{8,19,30}){s.box(0,y,4,4,px::line);s.box(1,y,2,3,0xb87039);}
    for(int y:{27,30,33}){s.hline(7,y,14,0x112935);s.hline(7,y+1,14,edge);}
    s.circle(28,29,4,px::line);s.circle(28,29,3,0xffcf63);s.box(27,28,2,4,0x662e30);
    s.cut(8,36,20,12,1,px::line);s.box(9,37,18,10,state==1?0xffcd5e:0xf7dfac);
    return s.image;
}
}
void bag(QPainter& p,V point,double w,QString text,int state){
    static const QImage bags[]{mailbag(0),mailbag(1),mailbag(2)};
    R r=box(point.x(),point.y()-w*.09,w,w*36/32);
    sprite(p,r,bags[state]);
    txt(p,box(point.x(),point.y()+w*.013,w*.56,w*.39),text,w*.33,ink,center,true,2);
}
void coach(QPainter& p,V mid,double w,const QString& number,bool engine,bool focus){
    static const QImage sprites[]{carriage(false,false),carriage(false,true),carriage(true,false),carriage(true,true)};
    auto r=box(mid.x(),mid.y(),w,w*.95);
    sprite(p,r,sprites[int(engine)*2+int(focus)]);
    txt(p,box(mid.x(),mid.y(),w*.48,w*.33),number,w*.275,ink,center,true,2);
}
void lamp(QPainter& p,V at,double r,int key,bool redLamp,bool focus,bool over,double flash){
    static const QImage sprites[]{lantern(false),lantern(true)};
    if(focus||over||redLamp||flash>.01){
        QRadialGradient gradient(at,r*2.1);
        auto c=focus?gold:over?teal:redLamp?red:cream;
        gradient.setColorAt(0,alpha(c,230));gradient.setColorAt(.5,alpha(c,focus||over?150:74+int(flash*100)));
        gradient.setColorAt(1,alpha(c,0));
        p.fillRect(box(at.x(),at.y(),4.2*r,4.2*r),gradient);
    }
    if(focus||over)plate(p,box(at.x(),at.y(),2*r+9,r*1.74+10),qRound(r*.48),focus?gold:teal,dark,2);
    sprite(p,box(at.x(),at.y()+r/6,2*r,r*46/18),sprites[redLamp]);
    txt(p,box(at.x(),at.y(),r*1.36,r*1.18),QString::number(key),r*.86,white,center,true,2);
    double b=std::clamp(r*.64,14.,24.);
    tag(p,box(at.x()+.78*r,at.y()+.7*r,b,b),redLamp?C("#ff9276"):ice,ink,redLamp?"R":"B",qRound(b*.76));
}
void cabinet(QPainter& p,R r,int slot,int value,bool focus,bool passed){
    static const QImage sprites[]{door(0),door(1),door(2)};
    sprite(p,r,sprites[focus?1:passed?2:0]);
    double x=r.center().x(),y=r.y()+r.height()*.26;
    if(value>=0)letter(p,box(x,y,r.width()*.69,r.height()*.32),QString::number(value),focus);
    else if(value==-2)txt(p,box(x,y,r.width()*.68,r.height()*.34),"已删",19,warm);
    else line(p,{x-9,y},{x+9,y},mute,3);
    txt(p,box(x,r.y()+r.height()*.8,r.width()*.5,r.height()*.22),QString::number(slot),r.height()*.18,ink,center,true,2);
}
void telephone(QPainter& p,R r,const QString& ch,bool focus,bool done){
    C paper=focus?gold:done?teal:C("#ffe8b6");
    plate(p,r,2,paper,C("#ab6e44"),1);
    for(double y:{r.y()+5,r.bottom()-8})for(double x=r.x()+6;x<r.right()-5;x+=10)
        p.fillRect(R(x,y,4,4),C("#4a3940"));
    txt(p,r.adjusted(1,2,-1,-3),ch,std::min(33.,r.height()*.5),ink,center,true,2);
}
void page(QPainter& p,R r,bool active,bool index){
    cut(p,r.translated(0,6),5,dark);
    plate(p,r,5,active?C("#9a542d"):index?C("#21484e"):C("#4c2d3d"),active?gold:index?teal:brass,3);
    p.fillRect(r.adjusted(5,6,-5,-7),index?C("#d7d6ab"):C("#ffe8b8"));
    for(int k=0;k<2;k++)line(p,{r.x()+5,r.bottom()-8-k*3},{r.right()-6,r.bottom()-8-k*3},C("#bf7a50"),1);
    for(int side:{0,1}){
        double x=side?r.right()-12:r.left()+7;
        p.fillRect(R(x,r.top()+8,5,r.height()-20),C("#d49055"));
    }
    if(active)cut(p,{r.right()-19,r.top()-5,10,23},2,C("#d64335"));
}
void bed(QPainter& p,V a,V b,double lit,bool selected){
    V delta=b-a;double len=std::hypot(delta.x(),delta.y());
    if(len<1)return;
    V unit=delta/len,side(-unit.y(),unit.x());
    line(p,a,b,C("#13182b"),19);
    for(double x=0;x<len;x+=13){
        V v=a+unit*x;
        line(p,v-side*8,v+side*8,C("#a76548"),6);
    }
    for(int k:{-1,1}){
        V off=side*(k*4);
        line(p,a+off,b+off,selected?gold:C("#9ba2a5"),3);
        if(lit>0)line(p,a+off,a+delta*lit+off,teal,4);
    }
    if(lit>0&&lit<1)dot(p,a+delta*lit,6,white);
}
void depotHouse(QPainter& p,V a,const QString& name,C tile,bool active,bool marked){
    double x=a.x(),y=a.y();auto r=box(x,y,73,56);
    auto roof=active?gold:marked?teal:C("#cd5144");
    cut(p,pad(r,-4).translated(0,3),7,dark);
    plate(p,r,4,tile,active?gold:marked?teal:cream,3);
    p.fillRect(R(x+14,y-44,10,20),ink);p.fillRect(R(x+12,y-46,14,5),brass);
    for(int j=0;j<5;j++){
        p.fillRect(box(x,y-45+j*5,35+j*13,6),dark);
        p.fillRect(box(x,y-43+j*5,28+j*13,5),roof);
    }
    line(p,{x-37,y-21},{x+37,y-21},dark,4);
    line(p,{x-33,y-23},{x+33,y-23},cream,2);
    for(int k:{-1,1}){
        auto win=box(x+k*25,y+3,10,20);
        p.fillRect(win,ink);p.fillRect(pad(win,1),active||marked?gold:warm);
        line(p,{x+k*25-4,y+1},{x+k*25+4,y+1},ink,2);
    }
    txt(p,box(x,y+3,35,46),name,30,white,center,true,2);
}
void branch(QPainter& p,V a,V b,C c,bool bright){
    V off=(b-a)*.48;off.setY(off.y()*.73);
    V elbow=a+off;
    for(int i=0;i<3;i++){
        C tint=i==0?dark:i==1?C("#8f4944"):c;
        double w=i==0?12:i==1?9:bright?6:3;
        line(p,a,elbow,tint,w);line(p,elbow,b,tint,w);
    }
    if(QLineF(a,b).length()>110){
        int k=b.x()>a.x()?1:-1;
        line(p,elbow,elbow+V(14*k,-10),brass,3);
        cut(p,box(elbow.x()+k*14,elbow.y()-10,11,8),2,bright?c:C("#cd6348"));
    }
}
void shelf(QPainter& p,R r,int floors){
    plate(p,r,5,C(22,24,43,219),brass,3);
    for(double x:{r.x(),r.right()-10}){
        p.fillRect(R(x,r.y(),10,r.height()),ink);
        p.fillRect(R(x+2,r.y(),5,r.height()),brass);
        for(int i=0;i<=floors;i++)rivet(p,{x+5,r.y()+i*r.height()/floors},4);
    }
    for(int i=0;i<=floors;i++){
        double y=r.y()+r.height()*i/floors;
        p.fillRect(R(r.x()-5,y-3,r.width()+10,6),brown);
        p.fillRect(R(r.x()-5,y-3,r.width()+10,2),brass);
    }
}
void crate(QPainter& p,R r,const QString& value,bool focus){
    bevel(p,r,focus?C("#d66d32"):C("#915040"),focus?gold:brass,dark,4);
    for(double x:{r.x()+r.width()*.16,r.x()+r.width()*.8}){
        p.fillRect(R(x,r.y()+2,r.width()*.06,r.height()-6),focus?cream:warm);
        p.fillRect(R(x+1,r.y()+4,2,r.height()-11),ink);
    }
    R face=box(r.center().x(),r.center().y()-1,r.width()*.45,r.height()*.76);
    cut(p,face,3,focus?gold:white);
    txt(p,face,value,r.height()*.63,ink,center,true,2);
}
} // namespace post::depot
