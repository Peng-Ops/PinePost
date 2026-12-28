#include "draw.h"
#include <algorithm>
#include <numeric>

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using M=Overlay;
int Window::stamped()const{
    return int(std::count_if(dispatches.begin(),dispatches.end(),[](auto& d){return deliveredLegs(d.stamps)==legCount;}));
}
int Window::legTotal()const{
    int total=0;for(auto& d:dispatches)total+=deliveredLegs(d.stamps);
    return total;
}
QString Window::deskName()const{
    return onDuty()?QString("急令 %1    第 %2 段    ").arg(two(relayStation)).arg(leg+1)+level().title:jobTitle(mission);
}
void Window::openOrders(int station){
    orderBack=overlay==M::Title?M::Title:overlay==M::Book?M::Book:M::None;
    if(station>=1&&station<=stationCount)orderView=station;
    setOverlay(M::Orders);fx(Effect::Page);
}
void Window::enterLeg(int station,int part){
    if(station<1||station>stationCount||part<0||part>=legCount)return;
    const auto& book=dispatches.at(station-1);
    if(part>deliveredLegs(book.stamps)){notify("请先交接上一段的结果。");return;}
    auto task=makeLeg(station,part,book.stamps);
    if(!task){notify("无法重建这份委托，请检查存档。");return;}
    relayStation=orderView=station;leg=part;lab=false;drill=-1;review={};
    assignment=std::move(task);
    seat(baseIndex(assignment->puzzle));fx(Effect::Whistle);
}
void Window::deliverLeg(){
    auto& saved=dispatches[relayStation-1];
    firstClear=saved.stamps[leg].empty();
    // Keep the first accepted program as the receipt. Replaying a previous leg
    // with a different valid tree must not change another leg's saved puzzle.
    if(firstClear)saved.stamps[leg]=script();
    const auto& first=level().samples.front();
    auto delivered=simulate(level(),first,saved.stamps[leg]);
    receiptText=handover(relayStation,leg,first,delivered);
    if(relayStation==10&&leg==2){
        auto previous=*makeLeg(10,1,saved.stamps);
        auto linear=simulate(previous,previous.samples[0],saved.stamps[1]);
        receiptText=QString("线性探测 %1 次     ·     双散列 %2 次").arg(linear.work).arg(state.work);
    }
    starNow=0;save();fx(leg==2?Effect::Win:Effect::Ink);setOverlay(M::Done);
}
void Window::relayNext(){
    if(leg<legCount-1){enterLeg(relayStation,leg+1);return;}
    openOrders(relayStation%stationCount+1);orderBack=M::Title;
}
namespace {
void stageMarks(QPainter& p,double x,double y,int count,bool hot){
    for(int i=0;i<legCount;i++){
        auto v=V(x+25*i,y);
        if(i<2)line(p,v,v+V(25,0),hot?ink:mute,2);
        plate(p,box(v.x(),v.y(),15,15),3,i<count?(hot?green:teal):deep,hot?ink:sky,2);
    }
}
void miniTrain(QPainter& p,V pos,qint64 ms){
    px::Sheet s(38,28);
    s.box(5,12,24,8,px::line);s.box(6,13,14,6,0x24877a);s.box(20,14,10,5,0x275261);
    s.box(7,7,12,8,px::line);s.box(8,8,10,7,0x318d86);s.box(10,9,6,4,px::gold);
    s.box(5,5,16,3,px::line);s.hline(6,5,14,0xed7652);
    s.box(24,8,4,5,px::line);s.box(23,7,6,2,0x563042);
    s.box(3,19,29,3,px::line);s.hline(4,19,27,0xed7652);
    for(int x:{9,17,25}){s.circle(x,22,3,px::line);s.circle(x,22,2,0xc06142);s.pt(x,22,px::gold);}
    s.box(29,14,3,3,px::gold);s.glow(31,15,8,8,px::gold,.65);
    for(int i=0;i<3;++i){
        int u=(int(ms/80)+i*4)%12;
        s.oval(26-u,6-u/2,1+u/5,1+u/6,0xb7c4d3);
    }
    sprite(p,box(pos.x(),pos.y()-21,114,84),s.image);
}
void medicine(QPainter& p,const Sample& t,const State& result,double progress,qint64 ms,const QImage& map){
    R panel(359,250,879,288);
    std::array<V,5> points{{{433,426},{607,333},{785,458},{971,326},{1156,420}}};
    p.save();p.setClipRect(panel);sprite(p,panel,map);
    p.fillRect(panel,C(13,19,42,150));
    for(int id:result.links){
        auto e=t.graph[id];auto a=points[e.a],b=points[e.b];
        line(p,a,b,dark,18);line(p,a,b,brass,13);line(p,a,b,deep,8,true);
    }
    auto path=rescuePath(t,result.links);
    V engine=points[0];
    Graph lines;
    for(int id:result.links)lines.push_back(t.graph.at(id));
    double travelled=progress*distances(lines).at(4);
    for(int i=1;i<int(path.size());++i){
        int u=path[i-1],v=path[i];
        auto a=points[u],b=points[v];
        int cost=1;for(auto e:t.graph)if((e.a==u&&e.b==v)||(e.a==v&&e.b==u))cost=e.w;
        double f=clamp(travelled/cost);
        if(f>0){engine=a+(b-a)*f;line(p,a,engine,gold,5);}
        travelled-=cost;
        tag(p,box((a.x()+b.x())/2.,(a.y()+b.y())/2.+25,34,30),ink,white,QString::number(cost));
    }
    for(int k=0;k<5;k++)tag(p,box(points[k].x(),points[k].y()+30,53,33),k==4?brown:deep,cream,QString(QChar('A'+k)),20);
    miniTrain(p,engine,ms);
    tag(p,{384,266,182,42},green,white,progress<1?"药箱在路上":"药箱已送达",22);
    p.restore();
}
}
void Window::orders(QPainter& p){
    const int ch=orderView;
    const auto& story=dispatch(ch);
    int done=deliveredLegs(dispatches[ch-1].stamps);
    p.fillRect(R(0,0,1600,900),C("#16182e"));
    p.fillRect(R(0,0,1600,100),deck);
    line(p,{0,99},{1600,99},brass,3);
    button(p,{39,23,141,51},A::Close,G::Prev,"返回","保留当前现场  ·  Esc");
    pix(p,{220,16,374,63},"站长急令",39,white,left,4);
    tag(p,{448,29,154,38},brown,cream,"综合挑战",21);
    txt(p,{624,24,558,54},"每站三段，前一段的结果会交给下一段。",20,sky,left);
    txt(p,{1140,22,397,60},QString("签收 %1 / 12    交接 %2 / 36").arg(stamped()).arg(legTotal()),23,cream,right);
    frame(p,{36,132,556,689},C("#24243d"),true);
    for(int i=1;i<=12;++i){
        int n=deliveredLegs(dispatches[i-1].stamps);
        double y=162.+(i-1)*53;
        bool focus=ch==i,over=hot(A::SelectOrder,i);
        R row(62,y,504,48);
        if(focus)bevel(p,row,gold,cream,brass);
        else cut(p,row,4,over?C("#574355"):i%2?C("#30334e"):deck);
        txt(p,{78,y,48,45},two(i),21,focus?ink:warm,left,true,2);
        pix(p,{134,y,291,45},dispatch(i).title,23,focus?ink:n==3?teal:white,left,1);
        stageMarks(p,459,y+22,n,focus);
        if(n==3)glyph(p,{539,y+23},20,G::Tick,focus?ink:teal);
        add(A::SelectOrder,row,i,stop(i).name);
    }
    R card(620,132,941,689);
    note(p,card,art.paper);
    auto& route=art.route;route.load(ch-1);
    px::Sheet panorama(295,58);
    route.paint(panorama,0,0,295,58,motion()/16+ch*2431);
    for(int x=0;x<295;x+=6)panorama.box(x,54,3,4,0x633849);
    panorama.hline(0,53,295,0xcb8e63);
    panorama.over(px::panda(done==3?px::Pose::Cheer:px::Pose::Read,int(motion()/155)%6,false,outfit),192,0);
    sprite(p,{648,160,885,174},panorama.image);
    p.fillRect(R(648,160,885,174),C(22,12,37,62));
    tag(p,{677,185,195,39},deep,cream,stop(ch).name+"  "+stop(ch).time,20);
    glowText(p,{674,237,676,76},story.title,36,white,left,2);
    sprite(p,{1398,190,100,115},art.stamps[ch-1]);
    para(p,{677,354,826,83},done==3?story.reply:story.letter,22,ink,false,32,left);
    for(int k=0;k<3;k++){
        const auto& task=story.tasks[k];
        bool locked=k>done,passed=k<done;
        double y=450.+k*85;
        line(p,{673,y-6},{1507,y-6},C("#c98d55"),2,true);
        tag(p,{680,y+13,54,44},passed?green:locked?C("#aa8762"):brown,white,two(k+1),20);
        pix(p,{756,y+6,284,59},task.title,25,ink,left,1);
        txt(p,{1042,y+8,232,57},ch==7&&k==2?QString("救援铁路 · 预算与时限"):levels()[baseIndex(task.kind)].topic,18,brown,left);
        button(p,{1290,y+8,214,56},A::Leg,locked?G::Lock:passed?G::Tick:G::Next,
               locked?"待交接":passed?"再跑一次":dispatches[ch-1].drafts[k].visited?"继续":"接手",task.brief,passed?3:1,!locked,k);
    }
    line(p,{672,703},{1507,703},brass,2,true);
    txt(p,{678,727,590,50},done==3?"三段均已交接，下一站也有来信。":"首次交接结果会保留，重玩不会改写后续数据。",18,brown,left);
    button(p,{1291,727,211,49},A::NextOrder,G::Next,"下一站","浏览其他急令  ·  →",0);
    txt(p,{55,839,1330,39},"← → 选择车站     1 / 2 / 3 接手     Enter 继续      ·      急令独立存档，随时可以挑战，不改变主线星级。",19,sky,left);
    if(onDuty())button(p,{1385,835,166,46},A::Title,G::Home,"回到标题",{},0);
}
void Window::receipt(QPainter& p){
    const auto& t=level().samples.front();
    bool medicineRun=t.budget>0;
    note(p,{316,86,967,631},art.paper);
    tag(p,{361,127,194,40},brown,cream,QString("急令 %1    %2 / 3").arg(two(relayStation)).arg(leg+1),21);
    pix(p,{360,173,777,66},leg==2?"全程签收  ·  "+dispatch(relayStation).title:level().title+"  ·  交接完成",32,ink,left,2);
    sprite(p,{1123,116,100,114},art.stamps[relayStation-1]);
    if(medicineRun){
        double progress=reduceMotion?1:ease((clock-popupAt-200)/3300.);
        medicine(p,t,state,progress,motion(),art.map);
        Graph lines;
        for(int id:state.links)lines.push_back(t.graph.at(id));
        txt(p,{363,554,870,41},QString("建设 %1 / %2 公里     ·     送药 %3 / %4 公里     ·     五站通车").arg(weight(t.graph,state.links)).arg(t.budget)
            .arg(distances(lines).at(4)).arg(t.deadline),24,green);
        txt(p,{364,600,869,56},"最省材料的树要绕行。新铺的 C–E 让药箱提前两公里到达。",21,ink);
    }else{
        line(p,{359,249},{1237,249},brass,2,true);
        sprite(p,{375,289,137,137},art.faces[stop(relayStation).speaker]);
        para(p,{551,281,648,141},relayStation==10&&leg==2?dispatch(10).reply:receiptText,24,ink,false,37,left);
        plate(p,{361,462,878,127},5,C("#edc88e"));
        if(relayStation==10&&leg==2){
            txt(p,{388,474,805,64},receiptText,26,green);
            txt(p,{388,528,805,46},"同一批来信，两种探测顺序。换一批信，结论可能会变。",19,brown);
        }else{
            pix(p,{390,476,784,44},leg==2?"本站交接完成":"下一段   "+dispatch(relayStation).tasks[leg+1].title,24,green,left,1);
            para(p,{390,526,803,58},leg==2?insight(level().puzzle):dispatch(relayStation).tasks[leg+1].brief,18,ink,false,26,left);
        }
        txt(p,{362,607,871,55},QString("%1 组通过   ·   %2 行   ·   最长 %3 步   ·   ").arg(verdict.checked).arg(script().size()).arg(verdict.maxSteps)+
            (firstClear?"已保留交接程序":"重跑成功，保留首次交接单"),19,brown);
    }
    button(p,{345,743,228,62},A::Continue,G::Eye,"看现场",{},0);
    button(p,{595,743,252,62},A::Orders,G::Mail,"查看急令簿",{},3);
    button(p,{869,743,379,62},A::Next,G::Next,leg==2?"看看下一站":"接手下一段","继续  ·  Enter",1);
}
} // namespace post
