#include "atelier.h"
#include <QPainterPath>
#include <functional>
#include <numeric>
namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using O=Op;
using P=Puzzle;
namespace {
using Points=std::map<int,V>;
Points treePositions(const Tree& t,bool siblings){
    Points out;
    if(t.nodes.empty())return out;
    auto order=t.ordered();int n=int(order.size());
    int depth=std::max(1,heightOf(t,t.root));
    if(siblings){
        std::map<int,Numbers> ranks;int last=0;
        std::function<void(int,int)> walk=[&](int k,int level){
            if(k<0)return;
            auto& v=t.nodes.at(k);
            ranks[level].push_back(k);last=std::max(last,level);
            walk(v.left,level+1);walk(v.right,level);
        };
        walk(t.root,0);
        for(auto& [row,ids]:ranks){
            double width=std::min(677.,(ids.size()-1)*178.);
            for(int j=0;j<int(ids.size());j++){
                double dx=width/std::max(1,int(ids.size())-1);
                out[ids[j]]=V(465-width/2+dx*j,237+302.*row/qMax(1,last));
            }
        }
        return out;
    }
    double stride=std::min(147.,704./std::max(1,n-1));
    double dy=std::min(133.,298./std::max(1,depth-1));
    double top=depth==1?372:depth==2?297:depth==3?251:222;
    for(int i=0;i<n;i++){
        int k=order[i],parent=k,d=0;
        while((parent=t.parent(parent))>=0)++d;
        out[k]=V(464+(i-(n-1)*.5)*stride,top+dy*d);
    }
    return out;
}
void nodeBadge(QPainter&p,V at,double r,C bg,C rim,QString text,bool marker,bool over,bool darkText=false){
    double x=qRound(at.x()),y=qRound(at.y());
    if(over||marker){
        int extra=over?8:6;
        plate(p,box(x,y,2*(r+extra),2*(r+extra)),int(r*.58),marker?gold:teal,dark,2);
    }
    auto q=box(x,y,2*r,2*r);int k=int(r*.52);
    cut(p,q.translated(0,4),k,dark);plate(p,q,k,bg,rim,3);
    cut(p,pad(q,6),k-4,mixColor(bg,white,.044));
    line(p,{x-r*.45,y-r+4},{x+r*.43,y-r+4},mixColor(rim,white,.24),2);
    txt(p,pad(q,3),text,qMin(32.,r*.98),darkText?ink:white,center,true,2);
}
void chalkEdge(QPainter&p,V a,V b,C c,bool dashed=false){
    line(p,a+V(0,3),b+V(0,3),dark,6);
    line(p,a,b,c,5,dashed);
}
QString listOf(const Level& l,const Numbers& a,int count=12){
    if(int(a.size())<=count)return series(l,a,"  ");
    return "… "+series(l,Numbers(a.end()-count,a.end()),"  ");
}
}
void Window::chalk(QPainter&p){
    auto& s=state;auto& l=level();auto puzzle=l.puzzle;
    bool forest=puzzle==P::ForestWalk,balance=puzzle==P::Balance;
    auto &t=s.tree;auto& old=history.empty()?s:history.back();
    int focus=selected>=0?selected:s.cursor;
    auto currentText=focus>=0?QString::number(focus):"NIL";
    bool editable=l.chapter==12&&!l.fixedCursor();
    if(l.rb()){
        depot::LanternSelection sel;
        sel.focus=focus;sel.hover=hover.action==A::Node?hover.id:-1;
        bool repairing=balance&&!t.nodes.count(sample().goal);
        if(repairing&&s.debt&&s.gapParent>=0){
            sel.gap=s.gap;sel.missingAt=s.gap<0?s.gapParent:-1;sel.missingLeft=s.gapLeft;
        }
        auto keys=depot::orchard(p,{41,173,854,464},t,old.tree,reduceMotion?1:ease(mix()),sel,motion());
        if(editable)for(auto& [key,r]:keys)
            add(A::Node,r,key,"选择灯笼 "+QString::number(key)+" 作为下一条指令的参数");
        if(repairing){
            for(int role=0;role<=Distant;++role){
                int k=relative(s,role);
                auto text=roleName(role)+"  "+(k<0?"NIL":QString::number(k));
                tag(p,R(68+role*160,589,151,40),deep,role==0?gold:ice,text,17);
            }
        }else{
            cut(p,{67,586,802,44},4,alpha(deep,232));
            txt(p,{84,583,209,49},"游标   "+currentText,20,gold,left);
            txt(p,{297,583,551,49},"R 红   ·   B 黑   ·   方点是空叶，计入黑高",19,sky,right);
        }
        auto audit=t.audit(t.keys());
        report(p,QString("旋转  %1 次").arg(s.work),audit.isEmpty()?"根黑    无双红    黑高一致":audit);
        return;
    }
    auto after=treePositions(t,forest),before=treePositions(old.tree,forest);
    double f=reduceMotion?1:ease(mix());
    auto now=after;
    for(auto& [key,point]:now)if(before.count(key))point=before.at(key)*(1-f)+point*f;
    double radius=std::clamp(168./std::max(1,heightOf(t,t.root)),17.,34.);
    if(t.nodes.size()>10)radius=std::min(radius,24.);
    if(t.nodes.size()>7)radius=std::min(radius,26.);
    if(forest&&t.nodes.size()>8)radius=std::min(radius,18.);
    for(auto& [key,node]:t.nodes)for(int dir:{-1,1}){
        int child=dir<0?node.left:node.right;
        V at=now[key];
        if(child>=0){
            bool lit=focus==child||focus==key;
            V target=now[child];
            chalkEdge(p,at,target,lit?warm:C("#75aaa5"),forest&&dir>0);
            if(forest&&dir>0)glyph(p,(at+target)*.5,22,G::Next,cream,3);
        }
    }
    if(t.nodes.empty())pix(p,{175,321,586,64},"空树   NIL",35,sky);
    for(auto& [key,node]:t.nodes){
        V at=now[key];bool cursor=focus==key,over=hot(A::Node,key);
        double r=radius;
        nodeBadge(p,at,r,C("#23565b"),teal,QString::number(key),cursor,over);
        if(puzzle==P::AVL){
            int bf=heightOf(t,node.left)-heightOf(t,node.right);
            tag(p,box(at.x()+r,at.y()-r,47,24),deep,std::abs(bf)>1?red:teal,QString::number(bf),16);
        }
        if(cursor)pin(p,{at.x(),at.y()-r-20},gold,2);
        if(editable)add(A::Node,box(at.x(),at.y(),2*r+10,2*r+10),key,"选择节点 "+QString::number(key)+" 作为下一条指令的参数");
    }
    if(f<1){
        for(auto& [k,at]:before)if(!t.nodes.count(k)){
            p.save();p.setOpacity((1-f)*p.opacity());
            nodeBadge(p,at+V(-70*f,69*f-34*std::sin(f*3.14159)),radius,ink,red,QString::number(k),false,false);
            p.restore();
        }
    }
    if(l.chapter==12){
        QString msg=puzzle==P::AVL?"角标显示左高减右高":"当前根   "+QString::number(t.root);
        txt(p,{66,590,795,41},msg,19,sky);
        report(p,"中序排列",series(l,t.ordered(),"   "));
    }else{
        auto text=QString("游标  %1       %2     %3").arg(currentText,l.recursive()?"调用栈":"暂存栈",listOf(l,s.stack,10));
        if(puzzle==P::Inorder)text="游标  "+currentText+"     ·     访问后才写入记录";
        txt(p,{65,585,797,47},text,19,sky);
        report(p,"访问记录",listOf(l,s.out));
    }
}
namespace {
QString townsText(const Numbers& v){
    QStringList a;for(int k:v)a<<QString(QChar('A'+k));return a.empty()?"空":a.join("   ");
}
}
void Window::network(QPainter&p){
    auto &l=level();auto &s=state;auto &g=sample().graph;
    bool bfs=l.puzzle==P::Breadth,dist=l.puzzle==P::Shortest,dsu=l.puzzle==P::Districts;
    std::array<V,5> pts{V(149,392),V(342,249),V(415,503),V(607,264),V(779,413)};
    if(g.size()>7)pts={V(138,370),V(357,235),V(449,516),V(672,264),V(790,466)};
    depot::scene(p,{41,173,854,464},yard::Kind::Rail,motion());
    bool selectable=l.allows(O::Add)||dsu;
    double t=reduceMotion?1:ease(mix());
    std::vector<V> labels;
    for(int i=0;i<int(g.size());i++){
        auto& e=g[i];V a=pts[e.a],b=pts[e.b];
        bool laid=s.links.count(i),prev=history.empty()?laid:history.back().links.count(i);
        bool hoverNow=hot(A::Edge,i)||selected==i,action=s.chosen==i;
        depot::bed(p,a,b,laid==prev?double(laid):laid?t:1-t,hoverNow||action);
        double f=.5;
        if(e.a==0&&e.b==4)f=.49;
        if(e.a==1&&e.b==4)f=.35;
        if(e.a==0&&e.b==3)f=.42;
        V point=a+(b-a)*f;
        auto free=[&](V v){
            for(auto q:pts)if(QLineF(q,v).length()<67)return false;
            for(auto q:labels)if(std::abs(q.x()-v.x())<64&&std::abs(q.y()-v.y())<44)return false;
            return true;
        };
        if(!free(point))for(double frac:{.28,.66,.39,.72,.21,.61})if(free(a+(b-a)*frac)){point=a+(b-a)*frac;break;}
        labels.push_back(point);
    }
    for(int i=0;i<int(g.size());i++){
        auto& e=g[i];V v=labels[i];
        bool laid=s.links.count(i),hoverNow=hot(A::Edge,i)||selected==i,action=s.chosen==i;
        R tagBox=box(v.x(),v.y(),dsu?71:56,39);
        C head=hoverNow||action?gold:laid?teal:C("#2a4050");
        bevel(p,tagBox,head,mixColor(head,white,.3),dark,4);
        txt(p,tagBox.translated(0,-2),dsu?edgeName(g,i):QString::number(e.w),dsu?17:22,laid||hoverNow||action?ink:white);
        if(selectable)add(A::Edge,pad(tagBox,-5),i,QString("%1    %2 公里").arg(edgeName(g,i)).arg(e.w));
    }
    for(int k=0;k<towns;k++){
        V point=pts[k];bool cursor=s.cursor==k;
        C bg=s.tried.count(k)&&l.network()?C("#1a625d"):C("#2a303e");
        if(dsu)bg=connected(g,s.links,0,k)?C("#915434"):connected(g,s.links,4,k)?C("#14605a"):C("#2b3544");
        depot::depotHouse(p,point,QString(QChar('A'+k)),bg,cursor||s.neighbour==k,s.tried.count(k)&&l.network());
        if(dist){
            R r=box(point.x(),point.y()+51,74,30);tag(p,r,dark,s.tried.count(k)?teal:white,value(l,s.table[k]),19);
        }
    }
    R strip(69,584,796,47);cut(p,strip,4,C("#122433"));
    if(bfs){
        txt(p,strip,"候车队     "+townsText(s.queue),20,teal);
        report(p,"广播次序",townsText(s.out));
    }else if(dist){
        txt(p,strip,"金顶为本站     绿色表示距离已确定",18,teal);
        report(p,"暂定里程",series(l,s.table,"       "));
    }else if(dsu){
        QStringList sets;
        std::set<int> used;
        for(int a=0;a<towns;a++)if(!used.count(a)){
            QString group;
            for(int b=a;b<towns;b++)if(connected(g,s.links,a,b)){group+=QChar('A'+b);used.insert(b);}
            sets<<group;
        }
        txt(p,strip,QString("%1 个独立邮区").arg(sets.size()),21,cream);
        report(p,"当前集合",sets.join("     /     "));
    }else{
        QString t=QString("已铺   %1 / 4        里程   %2 公里").arg(s.links.size()).arg(weight(g,s.links));
        if(sample().budget){
            Graph open;for(int id:s.links)open.push_back(g[id]);
            int toE=distances(open).at(4);
            t=QString("建路 %1 / %2 公里      A 到 E   %3 / %4 公里").arg(weight(g,s.links)).arg(sample().budget)
                .arg(toE==infinity?QString("未通"):QString::number(toE)).arg(sample().deadline);
        }else if(s.chosen>=0)t+="        候选   "+edgeName(g,s.chosen);
        txt(p,strip,t,21,cream);
        auto status=routeCheck(sample(),s.links);
        report(p,"路网检查",status.isEmpty()?(sample().budget?"材料够用，药箱能准时送到。":"五座邮站全部连通，里程最短。"):status);
    }
}
} // namespace post
