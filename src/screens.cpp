#include "draw.h"
#include "effects.h"
#include <QPainterPath>
namespace post {
using namespace paint;
using namespace layout;
using A=Action;
using M=Overlay;
using G=Glyph;
void Window::menuButton(QPainter&p,R r,Action a,const QString& name,int index,bool selected){
    add(a,r,index);
    if(pressed(a,index))r.translate(0,3);
    auto cy=r.center().y();
    double w=selected?std::round(std::sin(motion()*.005)*4):0;
    if(selected){
        cut(p,r.translated(0,6),7,dark);
        cut(p,r,7,C("#8e392a"));
        cut(p,r.adjusted(2,1,-2,-4),6,C("#ffbb57"));
        cut(p,r.adjusted(5,3,-5,-9),4,C("#ffdb87"));
        line(p,{r.left()+10,r.top()+4},{r.right()-10,r.top()+4},white,3);
        for(double x:{r.left()+30,r.right()-30}){
            line(p,{x,r.y()+7},{x,r.bottom()-12},C("#d6753e"),2,true);
            cut(p,box(x,r.y(),10,11),2,dark);cut(p,box(x,r.bottom()-2,10,13),2,dark);
        }
        for(int sign:{-1,1}){
            double x=r.center().x()+sign*(r.width()*.5+17+w);
            for(int k=0;k<4;k++)p.fillRect(R(x+sign*4*k,cy-4-3*k,4,6+6*k),gold);
        }
    }
    if(!selected)glowText(p,r,name,31,C("#ffe8b1"),center,4);
    else pix(p,r.translated(0,-3),name,34,C("#562239"),center,4);
}
void Window::titleScreen(QPainter&p){
    sprite(p,{0,0,W,H},art.title.frame(motion(),false,outfit));
    double drift=reduceMotion?0:2*std::sin(clock*.00125);
    R title(79,85+drift,672,185.6);
    sprite(p,title,art.title.emblem);
    constexpr int x=415;
    glowText(p,box(x,61+drift,297,38),"PINE  POST",26,cream,center,7);
    for(int sign:{-1,1}){
        for(int k=0;k<3;k++){
            int start=x+sign*(124+k*9);
            line(p,{double(start),55+drift+7*k},{double(start+sign*(60-19*k)),55+drift+7*k},k?warm:cream,4);
        }
    }
    for(int sign:{-1,1}){
        double a=x+sign*149.;
        line(p,{a,293+drift},{a+sign*91,293+drift},C("#cf8253"),3);
        line(p,{a,298+drift},{a+sign*60,298+drift},C("#90443c"),2);
        star(p,{a+sign*110,294+drift},10);
    }
    glowText(p,box(x,293+drift,300,56),"最后一班邮车",36,C("#ffd779"),center,6);
    bool exists=progress[0].visited;
    const QStringList list{completed()==int(progress.size())&&!seenEnding?"拆开来信":exists?"继续值班":"开始值班",
        "沿线各站","自由工坊","回信簿","游戏设置","退出游戏","站长急令","自由沙盒"};
    constexpr A items[]{A::Start,A::Book,A::ToLab,A::Album,A::Options,A::Quit,A::Orders,A::Yard};
    int row=0;
    for(int i:{0,1,6,2,7,3,4,5})menuButton(p,{118.,333.+row++*56,329,50},items[i],list[i],i,titlePick==i);
    button(p,{1179,27,200,52},A::Profiles,G::Note,QString("存档 %1").arg(two(slot+1)),"选择独立的值班档案  ·  P",0);
    if(exists||expedites())button(p,{1395,27,176,52},A::Badge,G::Star,"行李箱","查看晋升纪念物  ·  I",3);
    if(canSave&&titlePick==0&&exists)glowText(p,{96,790,378,40},jobTitle(front()),21,cream);
    if(!canSave)txt(p,{49,802,561,45},"本地存档无法读取，当前进度不会覆盖原件。",18,cream);
    if(clock<toastEnd)return;
    txt(p,{28,856,430,30},"PINE POST   /   NIGHT MAIL     0.10.0",16,C("#aaadc3"),left,true,2,1);
}
void Window::book(QPainter&p){
    bool free=bookTab==1;
    const auto& ch=stop(chapterView);
    p.fillRect(R(0,0,W,H),C("#14152a"));
    p.fillRect(R(0,0,W,99),deck);
    p.fillRect(R(0,96,W,5),brown);p.fillRect(R(0,99,W,2),brass);
    button(p,{32,23,136,51},A::Close,G::Prev,"返回","返回  ·  Esc");
    pix(p,{217,14,293,67},"夜邮线路图",38,white,left,3);
    for(int i=0;i<2;i++){
        R tab(553+i*207,19,195,58);
        button(p,tab,A::SwitchTab,i?G::Pen:G::Flag,i?"自由工坊":"主线旅程",i?"任意选关，修改样例":"按课程顺序完成委托",i==bookTab?1:0,true,i);
    }
    star(p,{1071,49},15);
    txt(p,{1101,19,148,61},QString("%1 / %2").arg(stars()).arg(3*levels().size()),26,cream,left,true,2);
    sprite(p,{1270,20,49,56},art.faces[0]);
    pix(p,{1332,16,222,64},rank(),27,white,left,2);
    frame(p,{32,132,990,690},deck,true);
    sprite(p,{47,147,960,660},art.map);
    for(int k=1;k<=12;k++){
        auto point=px::stationPoint(k);
        double x=47+point.x()*3,y=147+point.y()*3;
        int n=countIn(k),have=clearedAt(k);
        bool done=free?expedites(k)>0:have==n,locked=!free&&front()<firstOf(k),sel=k==chapterView;
        C col=locked?mute:sel?gold:done?teal:white;
        if(sel){
            int t=std::round(3*std::sin(motion()*.006));
            plate(p,box(x,y,67+t,67+t),12,C("#563849"),gold,4);
            pin(p,{x,y-54.+t},gold,3);
        }
        plate(p,box(x,y,49,46),7,locked?deep:sel?gold:done?C("#245755"):deck,col,3);
        if(locked)glyph(p,{x,y},24,G::Lock,mute);
        else txt(p,box(x,y,44,43),two(k),23,sel?ink:col,center,true,2);
        QString name=stop(k).name;
        R label=box(x,y+48,139,38);
        plate(p,label,4,hot(A::Station,k)?brown:C("#17192c"),sel?gold:dark,sel?2:1);
        pix(p,label,name,24,col,center,1);
        if(done){cut(p,box(x+21,y-21,23,23),3,green);glyph(p,{x+21,y-21},18,G::Tick,teal,3);}
        add(A::Station,box(x,y+12,149,116),k);
    }
    R padBox(1048,132,516,690);
    frame(p,padBox,C("#21223a"),true);
    sprite(p,{1078,164,82,93},art.stamps[chapterView-1]);
    pix(p,{1179,159,195,54},ch.name,34,white,left,3);
    txt(p,{1378,162,146,44},ch.time,24,gold,right,true,2);
    txt(p,{1180,214,348,36},QString("第 %1 章    %2").arg(two(chapterView),ch.topic),20,sky,left);
    line(p,{1080,274},{1534,274},C("#53415a"),2,true);
    int count=countIn(chapterView),first=firstOf(chapterView);
    for(int i=0;i<count;++i){
        int m=first+i;auto &l=levels()[m];auto &r=progress[m];
        bool can=free||m<=front(),selected=hot(A::Choose,m)||(!free&&m==front());
        int h=count>5?436/count:std::min(81,404/count);
        R row(1078,290+i*h,456,h-9);
        C color=!can?C("#25263b"):selected?C("#70503f"):C("#323751");
        bevel(p,row,color,selected?gold:C("#55546a"),C("#171728"),5);
        txt(p,{1097,row.y()-1,41,row.height()},two(i+1),22,can?warm:mute,left,true,2);
        pix(p,{1152,row.y()-1,234,row.height()},l.title,24,can?white:mute,left,1);
        if(!can)glyph(p,{1499.,row.center().y()},21,G::Lock,mute);
        else if(free){
            if(bench[m].delivered)glyph(p,{1449.,row.center().y()},22,G::Mail,gold);
            glyph(p,{1499.,row.center().y()},22,G::Next,teal);
        }
        else for(int b=0;b<3;b++)star(p,{1438.+b*27,row.center().y()-1},10,r.medals&(1<<b));
        if(can)add(A::Choose,row,m,l.topic);
    }
    if(count<=4){
        int y=299+81*count;
        sprite(p,{1089.,double(y+4),79,79},art.faces[ch.speaker]);
        para(p,{1187.,double(y+6),321,95},ch.arrival,18,cream,false,26,left);
    }
    button(p,{1082,744,112,47},A::NextStop,G::Prev,"上站","前一站",0,chapterView>1,-1);
    button(p,{1419,744,112,47},A::NextStop,G::Next,"下站","后一站",0,chapterView<12,1);
    txt(p,{1207,744,193,45},QString("第 %1 / 12 站").arg(two(chapterView)),19,sky);
    if(free)button(p,{989,836,230,48},A::Yard,G::Stack,"自由沙盒","直接搭建数据结构",0);
    button(p,{1236,836,323,48},A::Orders,G::Mail,deliveredLegs(dispatches[chapterView-1].stamps)==3?"急令已完成":"本站急令","三段连续任务，不改变主线进度",3);
    txt(p,{48,835,free?914.:1157.,42},free?QString("工坊可任选关卡   ·   E 自拟数据   ·   G 接加急件      已送达 %1 / 12 站    %2 / %3 关").arg(expressStations()).arg(expedites()).arg(levels().size()):
        QString("已投递 %1 / %2 份委托     ·     每一站盖完邮戳，就能收到一封回信。").arg(completed()).arg(levels().size()),20,sky,left);
}
} // namespace post
