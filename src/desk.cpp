#include "draw.h"
#include <QPaintEvent>
#include <QPainterPath>
namespace post {
using namespace layout;
using namespace paint;
using G=Glyph;
using A=Action;
using M=Overlay;
using O=Op;
using P=Puzzle;
namespace {
struct Stock {C paper,shine,edge,text;};
const Stock stocks[]={
    {C("#75d1ab"),C("#acf5cb"),C("#378778"),C("#103e41")},
    {C("#f5ad62"),C("#ffdb84"),C("#b65c38"),C("#59293a")},
    {C("#84bbee"),C("#c2e3fd"),C("#4a6aa3"),C("#222d5c")},
    {C("#ef7e69"),C("#ffb889"),C("#a24048"),C("#5d192e")},
    {C("#bba1e6"),C("#ead0ff"),C("#755589"),C("#423156")}
};
}
void Window::paintEvent(QPaintEvent*){
    QPainter p(this);p.fillRect(rect(),dark);
    qreal k=qMin(width()/double(W),height()/double(H));
    p.translate((width()-W*k)/2,(height()-H*k)/2);p.scale(k,k);p.setClipRect(R(0,0,W,H));
    p.setRenderHint(QPainter::SmoothPixmapTransform,false);
    p.setRenderHint(QPainter::Antialiasing,false);
    render(p);
}
void Window::render(QPainter& p){
    hits.clear();p.fillRect(R(0,0,W,H),dark);
    bool special=overlay==M::Title||overlay==M::Story||overlay==M::Ending||overlay==M::Credits||
                 overlay==M::Book||overlay==M::Orders||overlay==M::Yard||overlay==M::YardClear||overlay==M::Album||overlay==M::Badges;
    if(special){
        if(overlay==M::Title)titleScreen(p);
        else if(overlay==M::Story||overlay==M::Ending)cutscene(p);
        else if(overlay==M::Book)book(p);
        else if(overlay==M::Orders)orders(p);
        else if(overlay==M::Yard||overlay==M::YardClear)yardPanel(p);
        else if(overlay==M::Album)collection(p);
        else if(overlay==M::Badges)locker(p);
        else credits(p);
    }else{
        if(overlay==M::Profiles||(originScreen==M::Title&&(overlay==M::Options||overlay==M::Help)))titleScreen(p);
        else{header(p);scene(p);toolbox(p);task(p);notebook(p);console(p);}
        if(overlay!=M::None){hits.clear();p.fillRect(R(0,0,W,H),C(8,9,27,173));popup(p);}
    }
    transient(p);
}
void Window::button(QPainter&p,R r,A a,G icon,const QString& label,const QString& tip,int style,bool enabled,int id){
    bool focus=hot(a,id)&&enabled,held=pressed(a,id)&&enabled;
    C bg=style==1?gold:style==2?C("#a73f43"):style==3?C("#22625e"):style==4?C("#f7db9c"):C("#343b54");
    C edge=style==1?C("#bb5c31"):style==2?C("#63213a"):style==3?C("#14343e"):style==4?C("#ae653e"):C("#1b2038");
    C fg=style==1||style==4?ink:white;
    if(focus){bg=mixColor(bg,style==0?sky:white,.18);fg=style==0?gold:fg;}
    if(!enabled){bg=C("#25263d");fg=C("#68677b");edge=C("#181a2c");}
    C shine=mixColor(bg,style==1||style==4?white:sky,enabled?.37:.12);
    if(held)r.translate(0,3);
    bevel(p,r,bg,shine,edge,5,held);
    if(enabled)add(a,r.adjusted(-1,-1,1,4),id,tip);
    double cy=r.center().y()-1;
    if(label.isEmpty())glyph(p,V(r.center().x(),cy),qMin(r.width()*.55,27.),icon,fg,2.55);
    else{
        int sz=24;
        auto w=QFontMetricsF(paint::font(sz,true,1)).horizontalAdvance(label);
        double ico=icon==G::More?0:qMin(27.,r.height()*.44);
        double needed=std::min(w+ico+(ico?8:0),r.width()-14);
        double start=r.center().x()-needed*.5;
        if(ico)glyph(p,{start+ico*.5,cy},ico,icon,fg);
        double tx=start+(ico?ico+8:0);
        if(icon==G::More)pix(p,r.adjusted(6,0,-6,-2),label,sz,fg,center,1);
        else pix(p,R(tx,r.y()-1,r.right()-tx-5,r.height()),label,sz,fg,left);
    }
}
void Window::header(QPainter& p){
    p.fillRect(R(0,0,W,72),C("#191a30"));
    p.fillRect(R(0,0,W,4),C("#353149"));
    p.fillRect(R(0,65,W,3),C("#77423e"));p.fillRect(R(0,68,W,4),dark);
    button(p,{17,10,144,44},A::Book,onDuty()?G::Mail:G::Pin,onDuty()?"急令簿":"线路图",onDuty()?"回到站长急令  ·  B":"选择沿线车站  ·  B",3);
    auto& info=stop(onDuty()?relayStation:level().chapter);
    tag(p,{184,15,87,36},lab?C("#466089"):C("#543246"),lab?white:cream,onDuty()?"急令":lab?"工坊":where(mission),19);
    pix(p,{289,7,142,50},info.name,30,white,left,2);
    glyph(p,{442,33},20,G::Clock,warm);
    txt(p,{460,7,93,50},info.time,22,warm,left,true,2);
    line(p,{555,14},{555,51},C("#513646"),3);
    R sampleButton(577,10,175,44);
    QString title=grouped()?training().groups[drill].title:orderId()?expressName(orderId()):custom?"自拟数据":QString("样例 %1 / %2").arg(two(batch+1)).arg(two(int(level().samples.size())));
    button(p,sampleButton,A::SampleList,G::Down,title,grouped()?"切换练习范围":"选择输入数据。当前关有 "+QString::number(level().samples.size())+" 组标准样例。");
    button(p,{755,10,43,44},A::Sample,G::Next,{},"下一组样例",0,custom||level().samples.size()>1);
    if(onDuty())button(p,{807,10,111,44},A::Orders,G::Flag,QString("%1 / 3").arg(leg+1),"查看本单的交接步骤",1);
    else button(p,{807,10,111,44},lab?A::Lab:A::ToLab,G::Pen,lab?"改数据":"试验",lab?"编辑数据  ·  E":"带到自由工坊试一组自拟数据",lab?1:0);
    line(p,{936,6},{936,62},C("#56374a"),3);
    R album(955,5,57,54);
    if(onDuty()){
        pix(p,{964,8,300,50},dispatch(relayStation).title,24,cream,left);
    }else if(level().puzzle==P::Balance){
        button(p,{957,10,lab?166.:300.,44},A::Clinic,G::Chart,lab?"修复班":"黑印修复班  F7","按六种树形分组诊断  ·  F7",3);
        if(lab)button(p,{1133,10,138,44},A::Packet,G::Mail,"加急件","按编号生成可复玩的新题  ·  G");
    }else if(!lab){
        sprite(p,{961,8,42,48},art.stamps[level().chapter-1]);
        pix(p,{1015,7,158,50},rank(),24,hot(A::Badge)?gold:white,left,1);
        txt(p,{1167,9,94,46},QString("%1 / 12").arg(two(seals())),19,cream,right,true,2);
        add(A::Album,album,0,"回信簿  ·  收集沿线十二枚邮戳");
        add(A::Badge,{1013,5,259,54},0,"行李箱  ·  换制服或挂件  ·  I");
    }else{
        pix(p,{965,8,135,51},"自由工坊",24,teal,left);
        button(p,{1102,10,163,44},A::Packet,G::Mail,"加急件","按编号生成可复玩的新题  ·  G",3);
    }
    button(p,{1291,10,49,44},A::Sound,sound?G::Sound:G::Mute,{},sound?"关闭所有声音":"打开游戏声音");
    button(p,{1352,10,49,44},A::Guide,G::Help,{},"操作手册  ·  F1");
    button(p,{1413,10,49,44},A::Options,G::Settings,{},"显示和声音设置");
    button(p,{1474,10,49,44},A::Full,G::Full,{},"切换全屏  ·  F11");
    button(p,{1535,10,49,44},A::BackMenu,G::Menu,{},"暂停菜单  ·  Esc");
}
void Window::card(QPainter& p,R r,Card c,bool source,bool bright,bool active){
    auto& d=def(c.op);
    auto tone=stocks[int(d.ink)];
    auto bg=bright?mixColor(tone.paper,white,.25):tone.paper;
    if(active){cut(p,pad(r,-4),6,gold);cut(p,pad(r,-1),5,dark);}
    bevel(p,r,bg,tone.shine,tone.edge,5,false);
    const double cy=r.center().y()-1;
    bool tall=source&&r.height()>=56;
    int front=source?42:38;
    for(int edge:{int(r.left()),int(r.right())-4})cut(p,R(edge,cy-3,4,7),1,dark);
    for(int y=int(r.top()+6);y<r.bottom()-7;y+=6)p.fillRect(R(r.x()+front,y,2,3),alpha(tone.text,96));
    glyph(p,V(r.x()+front*.5+2,cy),source?24:21,opIcon(c.op),tone.text,2.7);
    R label(r.left()+front+10,r.top(),r.width()-front-19,r.height()-2);
    bool arg=def(c.op).arg!=Arg::None;
    if(!source&&arg){
        bool fixed=def(c.op).arg==Arg::Node&&level().fixedCursor();
        QString text=argument(c);double w=(text.size()<3?58:79);
        R a(r.right()-w-11,cy-14,w,29);
        bool missing=!argumentIssue(level(),sample(),int(script().size()),c).isEmpty();
        cut(p,a,3,missing?C("#a32a3c"):tone.text);
        if(missing)txt(p,R(a.right()-19,a.top(),17,a.height()),"!",21,cream,center,true,2);
        else if(!fixed)glyph(p,V(a.right()-11,cy+1),13,G::Down,tone.paper,2.6);
        txt(p,a.adjusted(3,0,fixed?-3:-18,0),text,text.size()<4?19:16,white);
        label.setRight(a.x()-5);
    }
    if(tall){
        pix(p,{label.x(),r.y()+4,label.width(),r.height()*.53},d.name,24,tone.text,left,1);
        txt(p,{label.x()+1,r.y()+r.height()*.53,label.width()-2,r.height()*.35},d.code,16,alpha(tone.text,222),left,true,2,.8);
    }else{
        pix(p,label,d.name,24,tone.text,left);
        if(!source&&!arg)txt(p,r.adjusted(165,0,-15,-2),d.code,15,alpha(tone.text,178),right,true,2);
    }
}
void Window::toolbox(QPainter& p){
    int n=int(level().palette.size());
    R area(shelf,72,shelfW,828);
    p.fillRect(area,C("#201a30"));
    for(int x:{shelf,shelf+shelfW-9}){
        p.fillRect(R(x,72,9,828),brown);p.fillRect(R(x+2,72,3,828),brass);
        for(int y:{86,868})rivet(p,V(x+4,y),3);
    }
    p.fillRect(R(shelf+9,72,shelfW-18,61),C("#3a2738"));
    p.fillRect(R(shelf+9,131,shelfW-18,3),C("#81503d"));
    glowText(p,{shelf+16,79,shelfW-32,44},"指令匣",26,cream,center,4);
    for(int x:{shelf+29,shelf+shelfW-29})rivet(p,V(x,102),4);
    int gap=n>=11?7:10;
    int pitchPx=std::min(82,732/std::max(n,1));
    int h=pitchPx-gap;
    int i=0;
    for(auto op:level().palette){
        int id=int(op);R r(shelf+16,146+i*pitchPx,shelfW-32,h);
        bool focus=hot(A::Add,id);
        if(focus)r.translate(0,-2);
        card(p,r,{op},true,focus);
        add(A::Add,r,id,QString(def(op).help));i++;
    }
    int top=146+n*pitchPx+8;
    if(top<760){
        R tagBox(shelf+20,top+2,shelfW-40,872-top);
        if(tagBox.height()>200)tagBox.setTop(675);
        if(dragging&&down.action==A::Row){
            cut(p,tagBox,4,C("#742d3e"));glyph(p,{tagBox.center().x(),tagBox.center().y()-22},39,G::Bin,white);
            pix(p,tagBox.translated(0,26),"放回以移除",22,white);
        }else{
            line(p,{tagBox.left()+7,tagBox.y()},{tagBox.right()-7,tagBox.y()},C("#594055"),2,true);
            if(tagBox.height()>145){
                sprite(p,box(tagBox.center().x(),tagBox.y()+57,76,76),px::icon(outfit));
            }
            int y=tagBox.height()>145?int(tagBox.y()+106):int(tagBox.y()+22);
            txt(p,{tagBox.x(),double(y),tagBox.width(),28},"点击或拖动指令",18,cream);
            txt(p,{tagBox.x(),double(y+31),tagBox.width(),27},"悬停查看用法",16,sky,center,false);
        }
    }
}
void Window::task(QPainter&p){
    p.fillRect(R(page,72,pageW,828),C("#2f1e31"));
    R r(page+10,78,pageW-20,173);
    note(p,r,art.paper);
    R badge(r.right()-60,93,44,50);
    sprite(p,badge,art.stamps[(onDuty()?relayStation:level().chapter)-1]);
    pix(p,{1186,95,345,41},level().title,31,ink,left,1);
    para(p,{1187,139,371,55},custom?workshopBrief(level(),sample()):level().brief,19,ink,false,25,left);
    line(p,{1187,195},{1573,195},C("#d5a76e"),2,true);
    txt(p,{1186,199,282,39},goalText(),19,C("#125552"),left);
    button(p,{1480,199,94,38},A::Hint,G::Bulb,"提示","查看来信和提示  ·  H",1);
}
void Window::notebook(QPainter&p){
    const auto& codes=script();int n=int(codes.size());
    R paper(page+9,263,pageW-18,623);
    frame(p,paper,C("#20243c"));
    p.fillRect(R(1179,275,400,42),C("#37334d"));
    pix(p,{1192,274,90,42},"程序",24,white,left,1);
    for(int i=0;i<3;i++){
        R tab(1246+i*38,278,34,35);
        bool selected=record().active==i;
        cut(p,tab,3,selected?gold:hot(A::Tab,i)?C("#58617d"):deck);
        txt(p,tab,QString(QChar('A'+i)),22,selected?ink:white,center,true,2);
        if(!selected&&!record().scripts[i].empty())p.fillRect(R(tab.x()+10,tab.bottom()-4,15,2),gold);
        add(A::Tab,tab,i,"切换到程序 "+QString(QChar('A'+i))+"   ·   Tab");
    }
    auto tool=[&](int x,A a,G g,const QString& tip,bool enabled){
        R r(x,277,39,36);
        if(hot(a)&&enabled)cut(p,r,3,deep);
        glyph(p,r.center(),22,g,enabled?(hot(a)?gold:white):C("#777587"));
        if(enabled)add(a,r,0,tip);
    };
    tool(1363,A::Compare,G::Chart,"试跑对比  ·  F6    同时检查三张程序单",true);
    tool(1406,A::Copy,G::Copy,"复制到空白程序  ·  Ctrl+D",!codes.empty());
    tool(1449,A::Undo,G::Undo,"撤销  ·  Ctrl+Z",!undo.empty());
    tool(1492,A::Redo,G::Redo,"重做  ·  Ctrl+Y",!redo.empty());
    tool(1535,A::Clear,G::Bin,"清空或恢复初始程序",!codes.empty()||!level().starter.empty());
    int cap=first+pitch*visible;
    int xr=1227,ww=297;
    auto rowY=[&](int id){return first+(id-scroll)*pitch;};
    auto visibleRow=[&](int i){return i>=scroll&&i<scroll+visible;};
    p.fillRect(R(1179,319,45,cap-319),C("#191b31"));
    p.fillRect(R(1223,319,2,cap-319),C("#4e3a50"));
    for(int j=0;j<visible;j++){
        int i=j+scroll,top=rowY(i),y=top+21;
        line(p,{1181.,double(top+45)},{1577.,double(top+45)},C("#373551"),2);
        if(i<n){
            bool active=state.last==i&&state.steps>0;
            bool chosen=selectedRow==i||hot(A::Row,i)||hot(A::Param,i);
            if(active||chosen)cut(p,R(1179,top-2,399,47),2,active?C("#6c443b"):C("#444859"));
            R idx(1180,top,43,42);
            if(breakLine==i)cut(p,pad(idx,2),4,C("#b03d4c"));
            txt(p,idx,two(i+1),20,active?gold:(breakLine==i||hot(A::Breakpoint,i)?white:sky),center,true,2);
            add(A::Breakpoint,idx,i,"点击行号"+QString(breakLine==i?"移除":"设置")+"断点  ·  F9");
            R cell(xr,top,ww,41);
            if(dragging&&down.action==A::Row&&down.id==i){cut(p,cell,4,dark);continue;}
            auto c=codes[i];auto type=def(c.op).arg;
            card(p,cell,c,false,chosen,active);
            add(A::Row,cell,i,def(c.op).help);
            if(type!=Arg::None&&!(type==Arg::Node&&level().fixedCursor())){
                int size=argument(c).size()<3?62:85;
                R param(cell.right()-size-10,top+3,size+4,35);
                QString issue=argumentIssue(level(),sample(),n,c);
                QString tip=type==Arg::Line?"点击选行，或拖到目标行。Ctrl + 点击可定位。":"修改参数    "+argument(c);
                add(A::Param,param,i,issue.isEmpty()?tip:issue+"点击重选。");
                if(hot(A::Param,i))line(p,param.bottomLeft(),param.bottomRight(),white,2);
            }
            R del(1530,top,31,41);
            glyph(p,del.center(),17,G::Close,hot(A::Delete,i)?red:mute,2.8);
            add(A::Delete,del,i,"删除此行  ·  右键");
            if(active||(!state.steps&&i==0)||stoppedOnLine){
                if(!stoppedOnLine||i==breakLine)glyph(p,{1175.,double(y)},18,G::Play,stoppedOnLine?red:gold);
            }
        }else if(i==n&&i<maxLines&&!dragging){
            R empty(xr,top+1,ww,40);if(hot(A::Drop))cut(p,empty,3,C("#343c53"));
            txt(p,{1180.,double(top),43,41},two(i+1),20,mute,center,true,2);
            if(mission==0&&codes==level().starter&&!lab){
                bool lit=(motion()/620)%2==0;
                cut(p,empty,3,lit?C("#41405b"):C("#2e354e"));
                glyph(p,{1253.,double(y)},20,G::Plus,gold);
                pix(p,empty.translated(6,0),"接上「跳转」",24,cream);
            }else{
                glyph(p,{1254.,double(y)},19,G::Plus,mute);
                txt(p,empty.translated(8,0),n?"拖到这里添加指令":"从指令匣拖入第一张票",17,sky,center,false);
            }
            add(A::Drop,empty);
        }
    }
    // Keep the destination visible when the jump crosses the scroll boundary.
    int focus=selectedRow;
    if(state.last>=0&&state.last<n&&def(codes[state.last].op).arg==Arg::Line)focus=state.last;
    if(hover.action==A::Row||hover.action==A::Param)focus=hover.id;
    if(!dragging&&focus>=0&&focus<n&&visibleRow(focus)&&def(codes[focus].op).arg==Arg::Line&&codes[focus].arg>=0&&codes[focus].arg<n){
        int to=codes[focus].arg;
        double a=rowY(focus)+19,b=std::clamp(rowY(to)+22,first+6,cap-8),x=1563;
        if(focus==to)b+=12;
        line(p,{1524,a},{x,a},gold,3);line(p,{x,a},{x,b},gold,3);line(p,{x,b},{1525,b},gold,3);
        glyph(p,{1528,b},14,G::Prev,gold,3);
    }
    if(n>=visible){
        R rail(1567,first+24,10,cap-first-54);
        cut(p,rail,2,dark);
        double h=std::max(25.,rail.height()*visible/(n+1));
        cut(p,R(rail.x(),rail.y()+(rail.height()-h)*scroll/(n+1-visible),10,h),2,brass);
        for(int i:{0,1}){
            R r(1559,i?cap-27:first-2,22,25);
            glyph(p,r.center(),20,i?G::Down:G::Up,cream);add(i?A::ScrollDown:A::ScrollUp,r);
        }
    }
    if(dragging&&lineParameter(down)){
        int target=jumpTarget(mouse);
        double y1=std::clamp(rowY(down.id)+20,first+5,cap-8);
        double y2=target>=0?rowY(target)+20:std::clamp(mouse.y(),first+5.,cap-8.);
        auto shade=target>=0?teal:gold;
        if(target>=0){
            auto outline=R(1181,rowY(target)-2,381,47);
            p.save();p.setBrush(Qt::NoBrush);p.setPen(QPen(teal,3));
            p.drawRect(outline);p.restore();
            cut(p,R(1184,rowY(target)+1,37,40),3,green);
            txt(p,R(1184,rowY(target)+1,37,40),two(target+1),21,white,center,true,2);
        }
        line(p,{1526,y1},{1563,y1},shade,3);
        line(p,{1563,y1},{1563,y2},shade,4,true);
        line(p,{1563,y2},{1530,y2},shade,3);
        glyph(p,{1528,y2},17,G::Prev,shade,3);
        R flag(970,y2-26,197,51);
        plate(p,flag,6,dark,shade,3);
        QString title=target>=0?QString("跳转   %1 → %2").arg(two(down.id+1),two(target+1)):"拖到目标行";
        txt(p,pad(flag,5),title,21,shade);
    }else if(dragging&&mouse.x()>=page-8&&dragSlot>=0){
        double y=std::clamp(rowY(dragSlot)-3,first-3,cap-2);line(p,{1182,y},{1569,y},gold,4);glyph(p,{1184,y},21,G::Play,gold);
    }
    p.fillRect(R(1177,860,405,24),deep);
    if(onDuty())txt(p,{1189,859,384,26},QString("站长急令   ·   第 %1 段   ·   已交接 %2 / 3").arg(leg+1).arg(deliveredLegs(dispatches[relayStation-1].stamps)),16,gold,left);
    else if(drill>=0)txt(p,{1189,859,384,26},QString("练习  %1 组   ·   当前样例 %2   ·   F7 换组").arg(trialCount()).arg(batch+1),16,teal,left);
    else if(lab)txt(p,{1189,859,384,26},"工坊练习   ·   不计入主线评级",16,teal,left);
    else{
        for(int i=0;i<3;i++)star(p,{1196.+21*i,872},8.5,record().medals&(1<<i));
        txt(p,{1258,859,312,26},QString("挑战   ≤ %1 行    %2 ≤ %3").arg(level().parLines).arg(workName()).arg(level().parWork),16,cream,right);
    }
}
void Window::console(QPainter&p){
    p.fillRect(R(0,795,936,105),C("#211a2c"));
    p.fillRect(R(0,798,936,94),C("#35283a"));p.fillRect(R(0,799,936,4),C("#895147"));
    p.fillRect(R(0,888,936,4),C("#5a3943"));
    for(int x:{9,926})for(int y:{812,880})rivet(p,{double(x),double(y)},4);
    button(p,{24,814,110,61},A::Reset,G::Reset,"重置","回到本组起点，保留程序  ·  R");
    button(p,{144,814,106,61},A::Back,G::Back,"回退","退回上一步  ·  ←",0,!history.empty());
    button(p,{261,810,185,68},A::Play,playing?G::Pause:G::Play,playing?"暂停":state.ended?"重跑":state.steps?"继续":"运行","运行或暂停  ·  Space",1);
    button(p,{457,814,107,61},A::Step,G::Step,"单步","只执行一行  ·  →");
    static const QStringList speed{"0.5×","1×","2×","4×","8×"};
    button(p,{575,814,100,61},A::Speed,G::Speed,speed[rate],"切换运行速度",3);
    button(p,{686,814,112,61},A::Fast,G::Fast,"快检","跳过动画，直接验收  ·  Ctrl+Enter",3);
    plate(p,{812,814,100,64},5,hot(A::Log)?C("#354861"):dark,hot(A::Log)?gold:C("#855657"),3);
    add(A::Log,{812,814,100,64},0,"翻阅每步执行记录，回到任意一步  ·  T");
    txt(p,{817,817,90,33},QString("%1").arg(state.steps,3,10,QChar('0')),26,gold,center,true,2,1);
    txt(p,{818,849,88,23},"行车记录",16,hot(A::Log)?gold:sky);
}
void Window::transient(QPainter&p){
    if(dragging&&overlay==M::None&&!lineParameter(down)){
        Card c=down.action==A::Add?newCard(Op(down.id)):down.id<int(script().size())?script()[down.id]:Card{O::In};
        card(p,box(mouse.x(),mouse.y(),296,43),c,false,true,true);
    }else if(hover&&clock-hoverAt>560&&!hover.tip.isEmpty()&&!down){
        auto s=hover.tip;
        double w=std::clamp(QFontMetricsF(paint::font(18)).horizontalAdvance(s)+36,115.,397.);
        double h=QFontMetricsF(paint::font(18)).horizontalAdvance(s)>w-35?82:48;
        double x=std::clamp(mouse.x()+19,10.,1590.-w),y=mouse.y()+h+39<890?mouse.y()+29:mouse.y()-h-15;
        R r(x,y,w,h);
        plate(p,r.translated(0,4),5,dark);plate(p,r,5,C("#111629"),brass,2);
        para(p,r.adjusted(14,5,-14,-5),s,18,white,false,24,left);
    }
    if(clock<toastEnd&&!toast.isEmpty()){
        double w=std::min(950.,QFontMetricsF(paint::font(20)).horizontalAdvance(toast)+68);
        R r=box(800,815,w,61);plate(p,r,6,dark,gold,3);txt(p,pad(r,8),toast,20,white);
    }
}
} // namespace post
