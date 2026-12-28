#include "atelier.h"
#include "inspection.h"

namespace post::depot {
using namespace paint;
namespace {
using Points=std::map<int,V>;
Points layoutOf(const Tree& tree,R r){
    Points out;
    auto keys=tree.ordered();int n=int(keys.size());
    if(!n)return out;
    int height=heightOf(tree,tree.root);
    double dx=std::min(160.,(r.width()-125)/std::max(1,n-1));
    double dy=std::min(123.,(r.height()-201)/std::max(1,height-1));
    double top=r.center().y()-15-dy*(height-1)*.5;
    for(int i=0;i<n;i++){
        int key=keys[i],level=0;
        for(int p=tree.parent(key);p>=0;p=tree.parent(p))++level;
        out[key]=V(r.center().x()+dx*(i-(n-1)*.5),top+dy*level);
    }
    return out;
}
bool onBranch(const BlackPath& path,int key,int child,bool right){
    if(child<0)return !path.keys.empty()&&path.keys.back()==key&&path.right==right;
    return std::find(path.keys.begin(),path.keys.end(),child)!=path.keys.end();
}
}
std::map<int,R> orchard(QPainter& p,R r,const Tree& t,const Tree& old,double f,
                        const LanternSelection& sel,qint64 ms){
    p.save();p.setClipRect(r,Qt::IntersectClip);
    scene(p,r,yard::Kind::Tree,ms);
    auto now=layoutOf(t,r),before=layoutOf(old,r);
    for(auto& [key,at]:now)if(before.count(key))at=before.at(key)*(1-f)+at*f;
    TreeInspection check(t);
    auto& few=check.paths[check.shortest];auto& many=check.paths[check.longest];
    int n=int(t.nodes.size()),height=heightOf(t,t.root);
    double radius=std::clamp(157./std::max(height,1),20.,38.);
    if(n>=8)radius=std::min(radius,n>11?23.:29.);
    if(n==0)tag(p,box(r.center().x(),r.center().y(),276,58),deep,sky,"空树   NIL",26);
    auto traced=[&](int id){return std::find(sel.trace.begin(),sel.trace.end(),id)!=sel.trace.end();};
    // A NIL leaf is identified by its side as well as its parent. Two missing
    // children at the same vertex need separate markers even on a tall spine.
    for(auto& [key,node]:t.nodes)for(bool right:{false,true}){
        int child=right?node.right:node.left;
        auto start=now.at(key);
        bool lo=!check.equal()&&onBranch(few,key,child,right);
        bool hi=!check.equal()&&onBranch(many,key,child,right);
        C tint=hi&&lo?cream:lo?gold:hi?teal:traced(key)&&traced(child)?blue:C("#be6d50");
        if(child>=0){
            bool duplicate=key==check.redParent&&child==check.redChild;
            branch(p,start,now.at(child),duplicate?red:tint,lo||hi||duplicate||traced(child));
        }else{
            bool debt=sel.missingAt==key&&right!=sel.missingLeft;
            double dx=std::min(radius*1.05,(r.width()-125)/std::max(1,n-1)*.5);
            if(height>7)dx=radius*1.25;
            auto tip=start+V(right?dx:-dx,radius*(height>6?1.18:1.46));
            auto edge=debt?gold:(lo||hi)?tint:C("#b39894");
            line(p,start,tip,edge,debt||hi||lo?4:2,true);
            if(debt)tag(p,box(tip.x(),tip.y(),27,25),gold,ink,"X",19);
            else plate(p,box(tip.x(),tip.y(),12,12),2,dark,edge,lo||hi?3:2);
        }
    }
    if(f<1)for(auto& [key,at]:before)if(!now.count(key)){
        p.save();p.setOpacity((1-f)*p.opacity());
        lamp(p,at+V(-51*f,64*f-48*std::sin(f*3.14159)),radius,key,old.nodes.at(key).red,false,false);
        p.restore();
    }
    std::map<int,R> touch;
    for(auto& [key,node]:t.nodes){
        auto point=now.at(key);
        bool changed=!before.count(key)||old.nodes.at(key).red!=node.red;
        double flash=changed?std::sin(3.14159*f):0;
        double rad=radius+3*flash;
        bool focus=sel.focus==key;
        lamp(p,point,rad,key,node.red,focus,sel.hover==key||traced(key),flash);
        if(focus&&point.y()-rad>=r.y()+17)pin(p,{point.x(),point.y()-rad-14},gold,2);
        if(sel.gap==key)tag(p,box(point.x()-rad,point.y()-rad*.7,25,24),gold,ink,"X",17);
        touch[key]=box(point.x(),point.y(),2*rad+6,2*rad+4);
    }
    if(!check.equal()){
        tag(p,R(r.left()+14,r.top()+9,135,32),deep,gold,QString("最少  %1 黑").arg(few.black),18);
        tag(p,R(r.right()-149,r.top()+9,135,32),deep,teal,QString("最多  %1 黑").arg(many.black),18);
    }else if(!check.rootBlack||check.redParent>=0){
        tag(p,R(r.left()+14,r.top()+9,138,32),deep,warm,!check.rootBlack?"根灯为红":"父子双红",18);
    }
    p.restore();
    return touch;
}
} // namespace post::depot
