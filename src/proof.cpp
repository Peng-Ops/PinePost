#include "draw.h"
#include "inspection.h"
#include <algorithm>
#include <functional>
namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using M=Overlay;
namespace {
const C pine("#19403f"),black("#141528"),ruby("#a32d38");
struct Vertex {
    V at;
    int key;
    int leaf;
};
C pathColor(int mark){
    return mark==1?gold:mark==2?teal:mark==3?white:C("#58767e");
}
}
void Window::openProof(){
    if(!level().rb())return;
    auto scan=TreeInspection(state.tree);
    proofPath={scan.shortest,scan.longest};proofSlot=0;
    setOverlay(M::Proof);
}
void Window::changeProof(int delta){
    int count=int(state.tree.nodes.size())+1;
    proofPath[proofSlot]=(proofPath[proofSlot]+delta+count)%count;
}
void Window::proofPanel(QPainter& p){
    const auto& t=state.tree;
    TreeInspection scan(t);
    int size=int(scan.paths.size());
    const auto& a=scan.paths.at(proofPath[0]);const auto& b=scan.paths.at(proofPath[1]);
    basePanel(p,{92,39,1416,824},"红黑树检查",jobTitle(mission)+QString("    第 %1 步").arg(state.steps));
    plate(p,{131,153,803,422},5,C("#132c38"),C("#48666e"),3);
    for(int y=179;y<565;y+=21)for(int x=148;x<926;x+=21)p.fillRect(R(x,y,2,2),C("#25424c"));
    txt(p,{154,160,381,41},"点方形空叶，切换对照路径",19,sky,left);
    txt(p,{547,160,366,41},QString("共 %1 个黑色空叶").arg(size),18,sky,right);
    const int high=std::max(1,heightOf(t,t.root));
    const double dx=std::min(168.,702./std::max(1,size-1)),firstX=532.-dx*(size-1)*.5;
    const double dy=std::min(87.,294./high),firstY=374-dy*high*.5;
    double r=std::min({27.,.44*dx,.54*dy+2});
    double nilSize=std::min(34.,dx*.66);
    std::vector<Vertex> draw;
    int leaf=0;
    auto pathContains=[](const BlackPath& path,int key){
        return std::find(path.keys.begin(),path.keys.end(),key)!=path.keys.end();
    };
    auto mark=[&](const Vertex& v){
        if(v.key<0)return int(proofPath[0]==v.leaf)+2*int(proofPath[1]==v.leaf);
        return int(pathContains(a,v.key))+2*int(pathContains(b,v.key));
    };
    auto connectEdge=[&](V from,const Vertex& to){
        int active=mark(to);
        line(p,from,to.at,dark,8);
        line(p,from,to.at,pathColor(active),active?5:3,!active);
    };
    std::function<Vertex(int,int)> layout=[&](int key,int depth){
        double y=firstY+dy*depth;
        if(key<0){
            Vertex v{{firstX+dx*leaf,y},key,leaf};++leaf;draw.push_back(v);return v;
        }
        const auto& node=t.nodes.at(key);
        auto child=layout(node.left,depth+1);
        Vertex v{{firstX+dx*(leaf-.5),y},key,-1};
        auto second=layout(node.right,depth+1);
        connectEdge(v.at,child);connectEdge(v.at,second);draw.push_back(v);return v;
    };
    layout(t.root,0);
    for(auto& v:draw){
        auto [at,key,i]=v;
        int active=mark(v);
        if(key<0){
            R leafBox=box(at.x(),at.y(),nilSize,nilSize-3);
            C color=hot(A::ProofLeaf,i)?white:pathColor(active);
            plate(p,leafBox,3,black,color,active?3:2);
            txt(p,leafBox,QString::number(i+1),17,active?color:ice,center,true,2);
            add(A::ProofLeaf,pad(leafBox,-4),i,QString("空叶 %1    黑点数 %2    点选为路径 %3").arg(i+1).arg(scan.paths[i].black).arg(proofSlot?"乙":"甲"));
            continue;
        }
        bool isRed=t.nodes.at(key).red;
        auto outline=active?pathColor(active):(isRed?red:sky);
        R vertex=box(at.x(),at.y(),2*r,2*r);
        plate(p,vertex,int(r*.58),isRed?ruby:black,outline,active?3:2);
        txt(p,pad(vertex,2),QString::number(key),std::min(25.,r),white,center,true,2);
    }
    if(t.root<0)txt(p,{156,405,756,52},"空树只剩一个黑色空叶",19,sky);
    auto expected=sample().tree.keys();
    if(sample().goal>=0)expected.erase(sample().goal);
    bool same=expected==t.keys();
    int count=0;
    auto verdict=[&](bool good,const QString& title,const QString& info){
        double y=156+count++*63;
        plate(p,{955,y,511,55},4,good?C("#19353b"):C("#512b38"));
        glyph(p,{984,y+27},25,good?G::Tick:G::Close,good?teal:red,3);
        txt(p,{1012,y,154,54},title,20,good?teal:cream,left);
        txt(p,{1160,y,287,54},info,18,white,right);
    };
    QString objective=same?"应保留的节点均在":sample().goal>=0&&t.nodes.count(sample().goal)?
        QString("尚未删除 %1").arg(sample().goal):"缺少要保留的节点";
    verdict(same,"节点集合",objective);
    verdict(scan.ordered,"中序次序",scan.ordered?"从小到大":"次序不符");
    verdict(scan.rootBlack,"根节点",t.root<0?"空叶为黑色":QString("%1 为%2色").arg(t.root).arg(scan.rootBlack?"黑":"红"));
    verdict(scan.redChild<0,"相邻红点",scan.redChild<0?"没有连续红点":QString("%1 与 %2 相邻").arg(scan.redParent).arg(scan.redChild));
    int lo=scan.paths[scan.shortest].black,hi=scan.paths[scan.longest].black;
    verdict(scan.equal(),"路径黑高",scan.equal()?QString("每条都经过 %1 个黑点").arg(lo):QString("最少 %1，最多 %2").arg(lo).arg(hi));
    QString note="每条路径从根出发。黑点数包含黑根和末端的黑色空叶，红点不计。";
    para(p,{963,466,500,64},note,18,sky,false,26,left);
    txt(p,{964,535,495,40},a.black==b.black?"所选两条路径的黑点数相等":
        QString("路径%1少 %2 个黑点").arg(a.black<b.black?"甲":"乙").arg(std::abs(a.black-b.black)),22,a.black==b.black?teal:gold,left);
    for(int slot=0;slot<2;++slot){
        int i=proofPath[slot];auto& path=scan.paths[i];
        double y=596+slot*74;
        bool focus=slot==proofSlot;
        C tone=slot?teal:gold;
        R row(131,y,1336,64);
        plate(p,row,4,focus?C("#313247"):deep,focus?tone:C("#46405a"),focus?3:2);
        add(A::ProofSlot,row,slot,"选中本行，再点树上的方形空叶。");
        tag(p,{148,y+13,55,39},tone,ink,slot?"乙":"甲",22);
        button(p,{216,y+10,41,41},A::ProofChange,G::Prev,{},"前一个空叶",0,size>1,slot*2);
        txt(p,{268,y,106,63},"空叶 "+two(i+1),18,tone);
        button(p,{387,y+10,41,41},A::ProofChange,G::Next,{},"后一个空叶",0,size>1,slot*2+1);
        double stride=std::min(81.,824./std::max(1,int(path.keys.size())));
        for(int step=0;step<=int(path.keys.size());step++){
            double x=479+step*stride;
            bool end=step==int(path.keys.size());
            bool redNode=!end&&t.nodes.at(path.keys[step]).red;
            if(step)line(p,{x-stride+18,y+32},{x-16,y+32},tone,3);
            auto item=box(x,y+32,end?47:40,38);
            plate(p,item,end?3:9,redNode?ruby:black,redNode?red:sky,2);
            txt(p,item,end?"NIL":QString::number(path.keys[step]),end?16:19,white,center,true,2);
        }
        txt(p,{1338,y,103,64},QString("%1 黑点").arg(path.black),20,tone,right);
    }
    txt(p,{137,762,861,58},"Tab 切换甲乙    ← → 更换空叶    V 关闭     检查不会改动树",18,sky,left);
    button(p,{1000,761,245,58},A::ProofExtreme,G::Eye,"对照最少与最多","选中黑点最少与最多的路径",3);
    button(p,{1260,761,206,58},A::Close,G::Tick,"返回现场","返回  ·  Esc",1);
}
} // namespace post
