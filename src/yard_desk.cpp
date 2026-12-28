#include "draw.h"
#include <QKeyEvent>
#include <algorithm>

namespace post {
using namespace paint;
using K=yard::Kind;
using T=yard::Tool;
using A=Action;
using M=Overlay;
using G=Glyph;
namespace {
QString caption(K k,const yard::Button& tool){
    if(tool.op==T::Put){
        if(k==K::Chain)return "尾接车厢";
        if(k==K::Heap)return "挂到末尾";
        return k==K::Stack?"入栈":"入队";
    }
    if(tool.op==T::Take)return k==K::Stack?"出栈":"出队";
    if(tool.op==T::Look)return k==K::Stack?"查看栈顶":"查看队首";
    return tool.title;
}
QString target(K k,int value,int mark,int dest){
    if(k==K::Rail){
        auto town=[](int a){return a<0?QString("？"):QString(QChar('A'+a));};
        return "起点 "+town(mark)+"   →   终点 "+town(dest);
    }
    if(k==K::Telegraph)return "A 至 Z 选择字母";
    if(k==K::Heap||k==K::Chain)return mark<0?"点击场景选择位置":QString("已选中第 %1 位").arg(mark+1);
    if(k==K::Archive)return mark>=0?QString("范围 %1 至 %2").arg(mark).arg(value):"点门牌选择范围起点";
    if(k==K::Tree)return "拨号或点击灯笼";
    if(k==K::Hash)return "点击柜门选编号";
    return "数字键输入 0 至 99";
}
}
double Window::yardMix()const{
    return reduceMotion?1:ease((clock-yardView.movedAt)/(365./yardView.speed));
}
void Window::openYard(){
    yardView.back=overlay==M::Book?M::Book:M::Title;
    setOverlay(M::Yard);yardTab(int(experiments.kind));
}
void Window::yardTab(int i){
    if(i<0||i>=yard::count)return;
    experiments.kind=K(i);
    auto& view=yardView;auto& tape=experiments.current();
    restoreYardSelection();view.playing=false;view.error.clear();
    view.page=std::max(0,tape.pos-1)/10;view.before=tape.board;view.movedAt=clock-1000;
    hover={};hits.clear();syncAudio();save();fx(Effect::Page);update();
}
// A tab switch, undo/redo and live edits must all leave the same controls
// selected. In particular Demo chooses a fresh dial value, not the one that
// happened to be selected just before loading the example.
void Window::restoreYardSelection(){
    const auto k=experiments.kind;
    const auto& tape=experiments.current();auto& v=yardView;
    v.mark=v.dest=-1;v.retype=true;v.value=yard::station(k).initial;
    if(!tape.pos)return;
    const auto& op=tape.moves[tape.pos-1];
    if(op.tool==T::Demo){
        if(k==K::Archive||k==K::Tree)v.value=5;
        return;
    }
    v.value=op.value;
    if(op.tool==T::Clear)return;
    if(k==K::Rail||k==K::Archive){v.mark=op.at;v.dest=op.to;}
    if(k==K::Archive&&op.tool==T::Discard&&op.value==v.mark)v.mark=-1;
    if((k==K::Heap||k==K::Chain)&&!tape.board.path.empty())v.mark=tape.board.path.back();
}
void Window::yardChange(int delta){
    auto& view=yardView;
    view.playing=false;view.error.clear();view.retype=true;
    int range=experiments.kind==K::Telegraph?26:100;
    view.value=(view.value+range+delta)%range;fx(Effect::Tap);update();
}
void Window::yardPick(int id){
    auto& v=yardView;v.error.clear();v.playing=false;v.retype=true;
    switch(experiments.kind){
    case K::Rail:
        if(v.mark<0||v.dest>=0){v.mark=id;v.dest=-1;}
        else if(v.mark==id)v.mark=-1;
        else v.dest=id;
        break;
    case K::Heap:case K::Chain:v.mark=v.mark==id?-1:id;break;
    case K::Archive:v.mark=v.mark==id?-1:id;v.value=id;break;
    default:v.value=id;break;
    }
    fx(Effect::Tap);update();
}
void Window::yardDo(T tool){
    auto& v=yardView;auto k=experiments.kind;auto& tape=experiments.current();
    v.playing=false;v.retype=true;
    auto old=tape.board;
    v.error=tape.append(k,{tool,v.value,v.mark,v.dest});
    if(!v.error.isEmpty()){fx(Effect::Error);update();return;}
    v.before=std::move(old);v.movedAt=clock;
    restoreYardSelection();
    v.page=(tape.pos-1)/10;
    save();fx(tool==T::Paint?Effect::Ink:tool==T::Clear?Effect::Brake:Effect::Paper);
    hits.clear();update();
}
void Window::yardSeek(int pos,bool replay){
    auto k=experiments.kind;auto& tape=experiments.current();auto& v=yardView;
    auto old=tape.board;
    if(!tape.seek(k,pos)){v.playing=false;return;}
    v.before=std::move(old);v.error.clear();v.movedAt=clock;
    v.page=std::max(0,pos-1)/10;
    restoreYardSelection();
    v.playing=replay&&pos<int(tape.moves.size());
    v.nextAt=clock+1050/v.speed;
    if(!v.playing)save();
    fx(replay?Effect::Tap:Effect::Brake);
    hits.clear();update();
}
void Window::yardPlay(){
    auto& v=yardView;
    if(v.playing){v.playing=false;save();update();return;}
    const auto& tape=experiments.current();
    if(tape.moves.empty()){notify("先做几次操作，再回放它们。");return;}
    if(tape.pos==int(tape.moves.size()))yardSeek(0,true);
    v.playing=true;v.nextAt=clock+225;v.error.clear();update();
}
bool Window::yardKey(int k,bool ctrl){
    if(k==Qt::Key_Escape)return false;
    auto kind=experiments.kind;
    auto& v=yardView;
    if(k==Qt::Key_Space)yardPlay();
    else if((k==Qt::Key_Z&&ctrl)||k==Qt::Key_Left)yardSeek(experiments.current().pos-1);
    else if((k==Qt::Key_Y&&ctrl)||k==Qt::Key_Right)yardSeek(experiments.current().pos+1);
    else if(k==Qt::Key_Home)yardSeek(0);
    else if(k==Qt::Key_End)yardSeek(int(experiments.current().moves.size()));
    else if(k==Qt::Key_Tab)yardTab((int(kind)+1)%yard::count);
    else if(k==Qt::Key_Up||k==Qt::Key_Down)yardChange(k==Qt::Key_Up?1:-1);
    else if(k==Qt::Key_Return||k==Qt::Key_Enter)yardDo(yard::station(kind).tools.front().op);
    else if(!ctrl&&kind==K::Telegraph&&k>=Qt::Key_A&&k<=Qt::Key_Z){v.value=k-Qt::Key_A;yardChange(0);}
    else if(!ctrl&&kind==K::Rail&&k>=Qt::Key_A&&k<=Qt::Key_E)yardPick(k-Qt::Key_A);
    else if(kind!=K::Telegraph&&k>=Qt::Key_0&&k<=Qt::Key_9){
        int digit=k-Qt::Key_0;
        v.playing=false;v.error.clear();
        v.value=v.retype||v.value>=10?digit:v.value*10+digit;
        v.retype=!v.retype;update();
    }else if(kind!=K::Telegraph&&k==Qt::Key_Backspace){v.value/=10;v.retype=false;v.playing=false;update();}
    return true;
}
void Window::yardPanel(QPainter& p){
    const auto k=experiments.kind;
    const auto& subject=yard::station(k);
    const auto& tape=experiments.current();
    const auto& v=yardView;
    int total=int(tape.moves.size());
    p.fillRect(R(0,0,1600,900),C("#151629"));
    p.fillRect(R(0,0,1600,76),deck);line(p,{0,74},{1600,74},brass,3);
    button(p,{23,13,144,48},A::Close,G::Prev,"返回","离开沙盒  ·  Esc");
    pix(p,{195,8,199,56},"自由沙盒",32,white,left,3);
    txt(p,{398,10,728,52},"点击操作立即执行。随时可以回到某一步，改写后面的记录。",20,sky,left);
    tag(p,{1136,18,225,38},canSave?green:brown,white,canSave?QString("存档 %1   ·   自动保存").arg(two(slot+1)):"仅在本次有效");
    button(p,{1411,14,59,45},A::Sound,sound?G::Sound:G::Mute,{},"切换声音");
    button(p,{1485,14,76,45},A::Full,G::Full,{},"全屏  ·  F11");
    constexpr G icons[]{G::Stack,G::Arrow,G::Link,G::Note,G::Up,G::Pin,G::Ring,G::Book,G::Leaf};
    for(int i=0;i<yard::count;i++)
        button(p,{23.+174*i,88,161,50},A::YardTab,icons[i],yard::station(K(i)).title,yard::station(K(i)).hint,
               i==int(k)?1:0,true,i);
    frame(p,{21,156,916,554},deep,true);
    R board(38,222,882,468);
    pix(p,{58,170,305,48},subject.scene,26,cream,left,2);
    QString sub;
    switch(k){
    case K::Stack:case K::Chain:case K::Queue:sub=QString("容量  %1 / 8").arg(tape.board.values.size());break;
    case K::Tree:{
        auto issue=tape.board.tree.audit(tape.board.tree.keys());
        sub=issue.isEmpty()?"根黑    无双红    黑高一致":issue;break;
    }
    case K::Hash:sub=tape.board.stride?"双散列     步长 5 − 编号 mod 5":"线性探测     步长 1";break;
    case K::Rail:sub=QString("已铺 %1 条线路    ·    点选两站").arg(tape.board.graph.size());break;
    case K::Heap:sub=std::is_heap(tape.board.values.begin(),tape.board.values.end())?"满足大根堆性质":"有孩子重于父节点";break;
    case K::Archive:sub=QString("叶页  %1 / 5     每页至多 3 项").arg(tape.board.leaves.size());break;
    case K::Telegraph:sub=QString("KMP    ·    比较 %1 次    命中 %2 次").arg(tape.board.comparisons).arg(tape.board.hits.size());break;
    default:break;
    }
    txt(p,{371,169,530,49},sub,19,teal,right);
    p.save();p.setClipRect(board,Qt::IntersectClip);yardCanvas(p);p.restore();
    plate(p,{24,721,910,87},6,C("#302941"),brass,2);
    sprite(p,{42,729,69,69},art.faces[0]);
    auto status=tape.board.status.isEmpty()?subject.hint:tape.board.status;
    if(!v.error.isEmpty())status=v.error;
    para(p,{133,728,776,73},status,21,!v.error.isEmpty()&&status==v.error?warm:white,false,31,left);
    frame(p,{950,156,258,653},C("#251f36"),true);
    pix(p,{970,175,216,45},k==K::Telegraph?"字母拨盘":k==K::Rail?"铁路里程":"数字拨盘",25,cream);
    button(p,{975,231,48,55},A::YardDial,G::Prev,{},"减一  ·  ↓",0,true,-1);
    plate(p,{1030,225,98,65},5,deep,brass,2);
    txt(p,{1030,226,98,60},k==K::Telegraph?QString(QChar('A'+v.value)):QString::number(v.value),34,gold,center,true,2);
    button(p,{1135,231,48,55},A::YardDial,G::Next,{},"加一  ·  ↑",0,true,1);
    txt(p,{971,297,215,43},target(k,v.value,v.mark,v.dest),17,sky);
    line(p,{976,344},{1182,344},brass,2,true);
    int pitch=std::min(74,427/int(subject.tools.size()));
    for(int i=0;i<int(subject.tools.size());i++){
        const auto& item=subject.tools[i];
        int style=i==0?1:(i%2?3:0);
        button(p,{974,359.+pitch*i,209,double(pitch-10)},A::YardMove,G::More,caption(k,item),item.help,style,true,int(item.op));
    }
    frame(p,{1219,156,359,653},deck,true);
    pix(p,{1244,175,176,47},"操作记录",24,cream,left,1);
    txt(p,{1425,175,121,45},QString("%1 / %2").arg(tape.pos).arg(total),19,sky,right,true,2);
    int first=v.page*10;
    for(int i=0;i<10;i++){
        int idx=i+first;
        R row(1240,235+i*47,317,42);
        if(idx>=total){p.fillRect(R(1245,row.bottom(),300,2),C("#31344c"));continue;}
        bool focus=tape.pos==idx+1;
        auto op=tape.moves[idx];
        auto text=yard::describe(k,op);
        text.replace(0,yard::button(op.tool).title.size(),caption(k,yard::button(op.tool)));
        cut(p,row,3,focus?C("#7c503c"):hot(A::YardSeek,idx+1)?C("#4a435e"):deep);
        txt(p,{1252,row.y(),52,42},QString("%1").arg(idx+1,3,10,QChar('0')),17,focus?gold:mute,left,true,2);
        txt(p,{1306,row.y(),222,42},text,18,idx<tape.pos?white:mute,left);
        if(focus)glyph(p,{1536,row.center().y()},17,G::Prev,gold);
        add(A::YardSeek,row,idx+1,"回到这一步之后。新操作会替换后面的记录。");
    }
    if(!total){
        glyph(p,{1398,384},63,G::Note,mute);
        txt(p,{1250,445,288,52},"还没有操作",24,cream);
        txt(p,{1240,501,314,47},"可以先试试下面的示例",18,sky);
    }
    int pages=std::max(1,(total+9)/10);
    button(p,{1242,724,59,49},A::YardPage,G::Prev,{},"上一页",0,v.page>0,-1);
    txt(p,{1325,724,150,49},QString("%1 / %2").arg(v.page+1).arg(pages),19,cream);
    button(p,{1495,724,57,49},A::YardPage,G::Next,{},"下一页",0,v.page+1<pages,1);
    button(p,{25,827,168,53},A::YardBack,G::Undo,"撤销","回退一步  ·  ←",0,tape.pos>0);
    button(p,{203,827,168,53},A::YardStep,G::Redo,"重做","向前一步  ·  →",0,tape.pos<total);
    button(p,{381,827,224,53},A::YardPlay,v.playing?G::Pause:G::Play,v.playing?"暂停":"回放","播放整段记录  ·  空格",1,total);
    button(p,{615,827,124,53},A::YardSpeed,G::Speed,QString("%1x").arg(v.speed),"调整回放速度");
    button(p,{749,827,185,53},A::YardSeek,G::Back,"回到开头","回到空场景  ·  Home",0,tape.pos>0,0);
    button(p,{952,827,216,53},A::YardMove,G::Mail,"装入示例","在记录上追加示例，可以撤销",3,true,int(T::Demo));
    button(p,{1178,827,187,53},A::YardMove,G::Reset,"清空现场","清空结构，可以撤销",0,true,int(T::Clear));
    button(p,{1375,827,201,53},A::YardReset,G::Note,"另起一本","新建记录  ·  每本上限 256 步",0,total>0);
    if(overlay!=M::YardClear)return;
    hits.clear();p.fillRect(R(0,0,1600,900),C(8,9,27,178));
    basePanel(p,{434,255,732,390},"另起一本记录",subject.title);
    para(p,{489,381,626,112},QString("这会清除当前「%1」的现场和全部 %2 步记录，无法撤销。其他八种结构不受影响。只想清空现场，可以用下方的「清空现场」。").arg(subject.title).arg(total),21,white,false,32,left);
    button(p,{488,539,265,58},A::Close,G::Prev,"保留记录","取消  ·  Esc",3);
    button(p,{805,539,289,58},A::YardNew,G::Bin,"清除并新建","无法撤销",2);
}
} // namespace post
