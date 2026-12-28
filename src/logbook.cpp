#include "draw.h"

namespace post {
using namespace paint;
using M=Overlay;
using A=Action;
using G=Glyph;
namespace {
QString recent(const Level& l,const Numbers& row){
    if(row.size()<=4)return series(l,row," ");
    return "… "+series(l,Numbers(row.end()-4,row.end())," ");
}
QString details(const Level& l,const State& s){
    using P=Puzzle;
    auto pos=[](int n){return n<0?QString("NIL"):QString::number(n);};
    if(!s.error.isEmpty())return s.error;
    if(l.mail()){
        QString hand=s.hand?value(l,*s.hand):"—";
        QString third=l.usesStack()?QString("栈 %1").arg(s.stack.size()):l.puzzle==P::Weave?QString("队 %1").arg(s.queue.size()):
            l.puzzle==P::Total?QString("计 %1").arg(s.counter):QString("余 %1").arg(s.a.size()+s.b.size()+s.c.size());
        return "手 "+hand+"   "+third+QString("   已寄 %1").arg(s.out.size());
    }
    if(l.rb()||l.puzzle==P::Splay||l.puzzle==P::AVL)return QString("根 %1   游标 %2   旋转 %3").arg(pos(s.tree.root),pos(s.cursor)).arg(s.work);
    if(l.tree())return QString("游标 %1    栈 %2    已访 %3").arg(pos(s.cursor)).arg(s.stack.size()).arg(s.out.size());
    if(l.puzzle==P::Match||l.puzzle==P::Prefix)return QString("位置 %1     j %2     比较 %3").arg(s.cursor+1).arg(s.border).arg(s.work);
    if(l.sort()||l.puzzle==P::Partition)return series(l,s.a,"  ");
    if(l.puzzle==P::Search||l.puzzle==P::Lower)return QString("区间 [%1, %2]   查验 %3").arg(s.lo+1).arg(s.hi+1).arg(s.work);
    if(l.puzzle==P::Shortest)return "里程  "+series(l,s.table);
    if(l.puzzle==P::Breadth)return "候车队  "+series(l,s.queue);
    if(l.graph())return QString("已连 %1 条边").arg(s.links.size());
    if(l.puzzle==P::Fenwick)return QString("i %1     小计 %2").arg(pos(s.cursor)).arg(s.counter);
    if(l.puzzle==P::ReverseLinks)return QString("P %1   C %2   T %3").arg(pos(s.prev),pos(s.cursor),pos(s.cached));
    if(!s.out.empty())return "记录   "+recent(l,s.out);
    if(!s.stack.empty())return "栈   "+recent(l,s.stack);
    return metric(l)+"   "+QString::number(workScore(l,s));
}
}
void Window::openLog(){
    if(!state.steps){notify("先运行几步，再翻阅行车记录。");return;}
    argPage=(state.steps-1)/8;
    setOverlay(M::Log);
}
void Window::seekHistory(int steps){
    if(steps<0||steps>=int(history.size())){setOverlay(M::None);return;}
    rewindTo(steps,state,history);
    playing=stoppedOnLine=resolved=false;elapsed=duration=0;
    selectedRow=selected=-1;wrongBatch=-1;failure.clear();verdict={};
    seeRow(state.pc);setOverlay(M::None);
    notify(steps?QString("已回到第 %1 步之后，下一行 %2。").arg(steps).arg(two(state.pc+1)):"已回到程序开头。",1500);
    fx(Effect::Brake);
}
void Window::logbook(QPainter& p){
    const auto& l=level();int pages=std::max(1,(state.steps+7)/8);
    QString name=onDuty()?deskName():where(mission);
    if(grouped())name=training().groups[drill].title+QString("    样例 %1").arg(batch+1);
    basePanel(p,{223,81,1154,738},grouped()&&!failure.isEmpty()?"错例复盘":"行车记录",QString("%1     共 %2 步").arg(name).arg(state.steps));
    int first=argPage*8;
    const double x[]={276,355,437,690,925,1219,1331};
    QStringList names{"步","行","执行指令","执行结果","现场记录","下一行"};
    auto rect=[&](int i,double y){return R(x[i],y,x[i+1]-x[i]-14,46);};
    for(int k=0;k<6;k++)txt(p,rect(k,185),names[k],18,teal,left);
    for(int k=0;k<8;k++){
        int j=first+k+1;double y=238+k*54;
        if(j>state.steps)break;
        const auto &s=j==state.steps?state:history.at(j);
        R r(263,y,1072,49);
        bool focus=hot(A::SeekStep,j);
        plate(p,r,4,focus?C("#355866"):!s.error.isEmpty()?brown:j==state.steps?C("#624033"):k%2?C("#2e2c45"):deep);
        auto code=s.last>=0?script().at(s.last):Card{Op::End};
        QString name=def(code.op).name;
        if(def(code.op).arg!=Arg::None)name+="   "+argument(code);
        txt(p,rect(0,y),QString("%1").arg(j,3,10,QChar('0')),20,sky,left,true,2);
        txt(p,rect(1,y),two(s.last+1),21,cream,left,true,2);
        txt(p,rect(2,y),name,19,white,left);
        QString result=s.error.isEmpty()?s.message:"执行出错";
        txt(p,rect(3,y),result,18,cream,left);
        QString d=details(l,s);
        txt(p,rect(4,y),QFontMetrics(paint::font(18)).elidedText(d,Qt::ElideRight,278),18,white,left);
        txt(p,rect(5,y),s.ended?"结束":two(s.pc+1),18,teal,left);
        glyph(p,{1302,y+23},20,j==state.steps?G::Eye:G::Back,focus?gold:sky);
        add(A::SeekStep,r,j,j==state.steps?"查看当前现场":"回到这一步执行之后，后面的记录会清除。");
    }
    if(grouped()&&!failure.isEmpty())txt(p,{273,665,1054,46},failure+"    ·    点记录回到这一步，继续调试。",19,warm,left);
    else txt(p,{273,665,1054,46},"点击记录回到这一步之后。更晚的记录会清除，程序和已获星星保留。",18,sky,left);
    button(p,{270,722,188,53},A::SeekStep,G::Reset,"回到开头",{},0,true,0);
    button(p,{539,722,153,53},A::PrevPage,G::Prev,"上一页",{},0,argPage>0);
    txt(p,{693,719,196,56},QString("%1 / %2").arg(argPage+1).arg(pages),22,cream,center,true,2);
    button(p,{889,722,152,53},A::NextPage,G::Next,"下一页",{},0,argPage+1<pages);
    button(p,{1148,722,177,53},A::Close,G::Tick,"返回","关闭  ·  Esc",1);
}
} // namespace post
