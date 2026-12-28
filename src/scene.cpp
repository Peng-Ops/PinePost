#include "atelier.h"
#include <QPainterPath>
namespace post {
using namespace layout;
using namespace paint;
using A=Action;
using G=Glyph;
using O=Op;
using P=Puzzle;
namespace {
void speechBubble(QPainter& p,R r,QString text,double anchor,bool error=false){
    C fill=error?C("#ffc4a1"):C("#fff0c3");
    plate(p,r.translated(0,5),6,dark);plate(p,r,6,fill,ink,3);
    anchor=std::clamp(anchor,r.left()+20,r.right()-20);
    for(int k=0;k<5;k++){
        p.fillRect(R(anchor-13+k*3,r.bottom()+k*3-1,26-k*6,6),ink);
        if(k<4)p.fillRect(R(anchor-10+k*3,r.bottom()+k*3-3,20-k*6,4),fill);
    }
    txt(p,r.adjusted(11,0,-11,0),text,20,ink);
}
double place(const Level& l,Op op){
    switch(op){
    case O::In:case O::ReadA:return 82;
    case O::Out:case O::Yes:case O::No:case O::SendSum:return 228;
    case O::ReadB:case O::ReadC:return 82;
    case O::Push:case O::Enqueue:case O::Pop:case O::Dequeue:case O::Top:case O::Sum:return 153;
    case O::Drop:return 190;
    case O::Shift:return 92;
    default:return l.usesStack()||l.puzzle==P::Weave?128:155;
    }
}
bool usesHands(Op op){
    switch(op){
    case O::In:case O::ReadA:case O::ReadB:case O::ReadC:case O::Out:case O::Drop:
    case O::Push:case O::Pop:case O::Top:case O::Enqueue:case O::Dequeue:case O::Shift:
    case O::Yes:case O::No:case O::Sum:case O::SendSum:return true;
    default:return false;
    }
}
}
void Window::scene(QPainter& p){
    p.save();p.setClipRect(R(0,72,936,723),Qt::IntersectClip);
    if(level().mail())mail(p);
    else{
        auto frame=art.coach.frame(level().chapter-1,motion());
        sprite(p,{stageX,stageY,stageW,stageH},frame);
        p.fillRect(R(0,72,936,624),C(13,11,30,57));
        for(int x:{144,788}){
            p.fillRect(R(x,72,7,60),dark);p.fillRect(R(x+2,73,3,47),brass);
        }
        R board(25,103,886,565);
        paint::frame(p,board,C("#132c38"),true);
        p.save();p.setClipRect(pad(board,14),Qt::IntersectClip);
        for(int y=137;y<654;y+=23)for(int x=57;x<897;x+=23)p.fillRect(R(x,y,2,2),C("#25424c"));
        p.fillRect(R(41,118,854,52),C("#173643"));
        line(p,{49,170},{886,170},C("#386065"),2);
        pix(p,{65,118,428,52},level().topic,24,cream,left,1);
        QString msg=speech();
        if(msg.isEmpty())msg=state.steps?"":"点击提示查看操作方法";
        txt(p,{489,119,385,51},msg,18,!failure.isEmpty()?red:teal,right);
        if(level().extended())practiceBoard(p);
        else if(level().tree())chalk(p);
        else if(level().graph())network(p);
        else if(level().puzzle==P::Prefix||level().puzzle==P::Match)patternBoard(p);
        else if(level().puzzle==P::Splice||level().puzzle==P::ReverseLinks||level().puzzle==P::Compress)linkBoard(p);
        else if(level().puzzle==P::Trie)trieBoard(p);
        else if(level().chapter==11)indexBoard(p);
        else rack(p);
        p.restore();
        for(int x:{145,787})rivet(p,V(x,113),6);
        p.fillRect(R(674,643,44,7),C("#e1dac1"));p.fillRect(R(726,643,35,7),C("#dc6352"));
        p.fillRect(R(762,631,63,17),C("#7b4839"));p.fillRect(R(756,646,75,6),ink);
        p.fillRect(R(666,650,180,8),brass);
    }
    p.restore();
}
void Window::mail(QPainter&p){
    using Pose=px::Pose;
    const Level& l=level();
    const auto& s=state;const auto& before=history.empty()?s:history.back();
    auto opAt=[&](const State& st){return st.last>=0&&st.last<int(script().size())?script()[st.last].op:O::End;};
    auto last=opAt(s);
    bool rack=l.usesStack()||l.puzzle==P::Weave;
    auto ms=motion();
    double t=reduceMotion?1:mix();
    // The last physical station survives jumps and tests between two moves.
    double from=place(l,O::End);bool prevRight=false;
    for(auto it=history.rbegin();it!=history.rend();++it)if(usesHands(opAt(*it))){
        from=place(l,opAt(*it));prevRight=from>100&&from!=190;break;
    }
    double to=usesHands(last)?place(l,last):from;
    bool rightward=to==from?prevRight:to>from;
    if(t>.68&&usesHands(last))rightward=to>100&&to!=190;
    double travel=from==to?1:ease(t/.68);
    int x=qRound(lerp(from,to,travel));
    int y=186+(from==to?0:qRound(4*std::sin(travel*3.14159)));
    bool moving=travel<1;
    bool acted=t>=.79||!usesHands(last);
    const State& visual=acted?s:before;
    px::Sheet room(art.coach.frame(level().chapter-1,ms));
    if(souvenir>=0){
        int wobble=reduceMotion?0:qRound(2*std::sin(ms*.00185));
        room.stroke(157,14,157+wobble,29,0x35162a,2);
        room.stroke(157,14,157+wobble,29,0xffc957);
        if(souvenir==3)room.glow(158+wobble,36,27,26,0xffa624,.56);
        room.over(art.keepsakes[souvenir],146+wobble,24);
    }
    room.over(art.coach.inBox,12,106);room.over(art.coach.outBox,244,106);
    if(rack){
        room.over(art.coach.tray,174,154);
        const Numbers& a=l.puzzle==P::Weave?visual.queue:visual.stack;
        for(int i=0;i<std::min(8,int(a.size()));i++)px::package(room,182+(i%2)*2,157-5*i,32,11,true);
    }
    if(l.puzzle==P::Total){
        room.cut(177,149,46,31,3,0x2a1729);room.cut(179,151,42,27,3,0xa0472c);
        room.cut(181,153,38,17,2,0x162437);room.box(184,172,32,3,0xf6b55a);
    }
    if(l.allows(O::Drop)&&!rack){
        room.poly({{202,163},{226,163},{223,184},{205,184}},0x211629);
        room.poly({{204,164},{224,164},{221,182},{207,182}},0x384353);
        room.cut(201,162,27,6,1,0x172231);room.hline(203,163,23,0x8d8888);
        for(int j=208;j<223;j+=5)room.vline(j,169,11,0x172834);
    }
    room.oval(x,y-1,23,4,0x392332);
    Pose pose=visual.hand?Pose::Hold:Pose::Idle;
    if(moving)pose=before.hand?Pose::Carry:Pose::Walk;
    if(!moving&&t<.9&&usesHands(last))pose=visual.hand?Pose::Take:Pose::Think;
    if(!usesHands(last)&&t<.58&&s.steps&&!visual.hand)pose=Pose::Think;
    if(s.ended&&t>.86&&!visual.hand)pose=!failure.isEmpty()||!s.error.isEmpty()?Pose::Sad:Pose::Cheer;
    int cell=moving?int(t*15):int(ms/197);
    bool blink=ms%4319>4151;
    auto hero=px::panda(pose,cell,blink,outfit);
    int origin=x-(rightward?45:24);
    room.over(hero,origin,y-63,rightward);
    int sourceX=40;
    bool taking=last==O::In||last==O::ReadA||last==O::ReadB||last==O::ReadC;
    auto& currentQ=last==O::ReadB?visual.b:last==O::ReadC?visual.c:visual.a;
    if(!currentQ.empty())px::package(room,29,143,23,13,true);
    if(!visual.out.empty())px::package(room,261,143,23,13,true);
    if(t>=.56&&t<1&&s.error.isEmpty()&&usesHands(last)){
        bool receive=taking||last==O::Pop||last==O::Top||last==O::Dequeue;
        auto held=receive?s.hand:before.hand;
        int station=taking?sourceX:last==O::Out?272:last==O::Drop?212:198;
        int sy=taking||last==O::Out?143:last==O::Drop?163:149;
        double z=ease((t-.56)/.44);if(receive)z=1-z;
        int a=qRound(lerp(to+(rightward?8:-8),station,z));
        int b=qRound(lerp(166,sy,z)-14*std::sin(z*3.14159));
        if(held)px::package(room,a-10,b,21,13,true);
    }
    sprite(p,{0,72,936,624},room.image);
    for(int i:{0,1}){
        double cx=(i?272:40)*3;
        txt(p,box(cx,468,84,31),i?"OUTBOX":"INBOX",20,ink,center,true,2,.7);
        const auto &a=i?visual.out:currentQ;
        if(!a.empty()){
            QString v=value(l,i?a.back():a.front());
            cut(p,box(cx,519,54,30),2,white);txt(p,box(cx,519,51,30),v,24,ink,center,true,2);
        }
    }
    if(visual.hand){
        double cx=(x+(rightward?6:-6))*3;
        double cy=(y-15)*3+72;
        cut(p,box(cx,cy,34,24),2,white);
        txt(p,box(cx,cy,40,24),value(l,*visual.hand),20,ink,center,true,2);
    }
    if(rack){
        bool q=l.puzzle==P::Weave;
        auto& a=q?visual.queue:visual.stack;
        int count=int(a.size()),visible=std::min(count,8);
        tag(p,box(598,591,91,26),ink,cream,QString(q?"队 %1":"栈 %1").arg(count),17);
        // A suspended goods lift keeps the next removable item visible while
        // the courier crosses the room. Stacks go up, queue items go left.
        if(q){
            R rails(167,170,602,154);
            plate(p,rails,6,alpha(deep,220),brass,3);
            tag(p,{177,180,93,31},green,teal,"队首");
            txt(p,{298,181,330,30},"出队     ←     先进先出     ←     入队",18,cream);
            tag(p,{665,180,93,31},brown,cream,"队尾");
            line(p,{180,220},{756,220},warm,4);
            double shift=acted&&last==O::Dequeue?1-ease((t-.79)/.21):0.;
            for(int i=0;i<8;i++){
                double x=212.+73*i;
                if(i<visible)depot::bag(p,{x+73*shift,275},72,value(l,a[i]),i?0:1);
                else line(p,{x-20,298},{x+20,298},mute,3,true);
            }
        }else{
            R lift(551,169,157,256);
            tag(p,{544,127,171,35},deep,cream,QString("升降货架   %1").arg(count),18);
            depot::shelf(p,lift,8);
            for(int i=0;i<visible;i++){
                double y=409.-32*i;
                bool top=i==visible-1;
                if(top&&acted&&last==O::Push&&!reduceMotion)y-=23*(1-ease((t-.79)/.21));
                depot::crate(p,box(629,y,127,30),value(l,a[i+count-visible]),top);
                if(top){
                    tag(p,box(769,y,91,34),deep,gold,"栈顶",18);
                    glyph(p,{717,y},16,G::Prev,gold);
                }
            }
            if(!count)tag(p,{574,277,110,40},deep,sky,"空栈",19);
        }
    }
    if(l.puzzle==P::Total)txt(p,box(600,555,96,45),QString::number(visual.counter),30,gold,center,true,2);
    R hint(x*3-77,447,158,189);
    add(A::Courier,hint,0,"找小栗看提示  ·  H");
    if(l.merge()){
        int count=l.puzzle==P::ThreeWay?3:2;
        for(int k=0;k<count;k++){
            const auto& row=k==0?visual.a:k==1?visual.b:visual.c;
            int ypos=219+k*57;
            R r(201,ypos,535,52);plate(p,r,6,C(20,22,40,232),brown,3);
            pix(p,{214.,double(ypos+3),58,44},QStringList{"甲","乙","丙"}[k],24,cream);
            for(int j=0;j<int(row.size());j++)letter(p,R(276+j*55,ypos+8,49,36),value(l,row[j]),j==0);
            if(row.empty())txt(p,{282.,double(ypos),150,51},"空卷",17,mute,left);
        }
    }else{
        QString talk=speech();
        if(!s.steps&&talk.isEmpty())talk=level().topic;
        if(!talk.isEmpty()&&(!moving||!failure.isEmpty())&&(!s.steps||!usesHands(last)||!playing)){
            double w=std::clamp(QFontMetricsF(paint::font(20)).horizontalAdvance(talk)+46,137.,511.);
            bool lift=rack&&l.puzzle!=P::Weave;
            double xx=std::clamp(x*3.-w/2, lift?22.:134.,(lift?539.:802.)-w);
            speechBubble(p,{xx,353,w,57},talk,x*3,!failure.isEmpty());
        }
    }
    p.fillRect(R(0,696,936,100),C("#17172c"));
    if(l.merge()){
        deliveryTray(p,{15,706,905,77},"寄出",visual.out,false);
    }else{
        deliveryTray(p,{13,706,440,77},"收件",visual.a,true);
        glyph(p,{468,745},22,Glyph::Arrow,brass);
        deliveryTray(p,{483,706,440,77},"寄出",visual.out,false);
    }
}
void Window::deliveryTray(QPainter& p,R r,const QString& name,const Numbers& a,bool in){
    plate(p,r,6,C("#282339"),C("#633940"),3);
    C light=in?teal:C("#ff9474");
    cut(p,r.adjusted(6,6,-r.width()+73,-6),3,in?C("#164444"):C("#692d3b"));
    pix(p,{r.x()+7,r.y()+7,65,32},name,24,light);
    txt(p,{r.x()+7,r.y()+38,65,26},QString("%1 封").arg(a.size()),16,white);
    // Keep the next incoming and most recent outgoing letters legible even if
    // an incorrect program sends hundreds of duplicates before the step limit.
    int n=int(a.size()),capacity=r.width()>600?13:8;
    int slotsShown=std::clamp(n,capacity==13?13:6,capacity);
    double dx=std::min(57.,(r.width()-88)/slotsShown);
    for(int i=0;i<slotsShown;i++){
        R t(r.x()+82+i*dx,r.y()+15,dx-5,46);
        if(n>capacity&&i==(in?capacity-1:0)){
            txt(p,t,"…",24,cream);
        }else if(i<n){
            int index=i+(!in&&n>capacity?n-capacity:0);
            auto str=value(level(),a[index]);
            if(level().puzzle==P::Brackets&&!in)str=a[index]?"合格":"退件";
            letter(p,t,str,in?index==0:index==n-1);
        }else plate(p,t,4,C("#211e34"),C("#473046"),2);
    }
}
void Window::report(QPainter& p,const QString& title,const QString& value){
    p.save();p.setClipRect(R(0,696,936,99),Qt::ReplaceClip);
    p.fillRect(R(0,696,936,99),C("#17172b"));
    plate(p,{14,705,908,78},5,C("#242741"),C("#4a4659"),3);
    sprite(p,{28,709,68,68},art.faces[0]);
    add(A::Courier,{26,706,73,72},0,"找小栗看提示  ·  H");
    pix(p,{110,719,157,48},title,24,cream,left,1);
    line(p,{269,720},{269,768},C("#59526a"),3);
    bool tree=level().rb();
    double limit=(tree?754.:907.)-(souvenir>=0?75:0);
    // Long traces keep both ends, so a looping program still shows its latest value.
    QString shown=QFontMetrics(paint::font(16)).elidedText(value,Qt::ElideMiddle,int(limit-294));
    txt(p,{289,716,limit-294,54},shown,22,white,left);
    if(souvenir>=0)sprite(p,{limit+5,712,65,65},art.keepsakes[souvenir]);
    if(tree)button(p,{764,718,141,48},A::Proof,G::Eye,"查黑高","比较通往两个空叶的路径  ·  V",3);
    p.restore();
}
} // namespace post
