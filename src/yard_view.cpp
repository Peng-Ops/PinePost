#include "atelier.h"
#include <algorithm>
#include <numeric>

namespace post {
using namespace paint;
using A=Action;
using K=yard::Kind;
using T=yard::Tool;
namespace {
R global(R local){return local.translated(38,222);}
QString num(int n){return QString::number(n);}
QString town(int i){return QString(QChar('A'+i));}
bool has(const Numbers& keys,int key){return std::find(keys.begin(),keys.end(),key)!=keys.end();}
QString chainOf(const Numbers& list,const QString& sep="   →   "){
    QStringList result;
    for(int value:list)result<<num(value);
    return result.join(sep);
}
void railLegend(QPainter& p,QString msg){
    tag(p,{36,409,810,43},C(18,21,40,231),cream,msg,20);
}
V heapPos(int i){
    int h=i==0?0:i<3?1:i<7?2:3;
    int count=1<<h;
    double x=441+(i-count+1-(count-1)*.5)*768./count;
    return V(x,115.+h*84);
}
}
void Window::yardCanvas(QPainter& p){
    auto k=experiments.kind;
    p.translate(38,222);
    if(k!=K::Tree)depot::scene(p,{0,0,882,468},k,motion());
    switch(k){
    case K::Tree:case K::Heap:yardTree(p);break;
    case K::Rail:yardNetwork(p);break;
    case K::Telegraph:yardTelegraph(p);break;
    case K::Archive:yardArchive(p);break;
    default:yardSlots(p);break;
    }
}
void Window::yardSlots(QPainter& p){
    auto k=experiments.kind;
    auto& tape=experiments.current();
    auto& s=tape.board;auto& v=yardView;
    auto& items=s.values;auto& before=v.before.values;
    int n=int(items.size()),prev=int(before.size());
    double f=yardMix();
    auto last=tape.pos?tape.moves[tape.pos-1].tool:T::Clear;
    if(k==K::Stack){
        depot::shelf(p,{323,20,236,376},8);
        for(int i=0;i<8;i++){
            double y=372.-47*i;
            if(i<n){
                int j=i;
                if(n==prev&&items!=before&&last==T::Turn&&i>=n-2)j=n-1-(i==n-1);
                double ty=lerp(372.-47*j,y,f);
                double shift=(i==j?0:(i>j?-55:55))*std::sin(f*3.14159);
                if(i>=prev&&last!=T::Demo)ty=lerp(-33,y,f);
                depot::crate(p,box(441+shift,ty,194,43),num(items[i]),i==n-1||has(s.path,i));
            }else{
                txt(p,box(441,y,76,40),two(i+1),17,mute,center,true,2);
            }
        }
        if(prev==n+1&&last==T::Take&&f<1){
            depot::crate(p,box(441-225*f,372-47.*n-128*std::sin(f*2),194,43),num(before.back()),true);
        }
        double top=372-47.*std::max(n-1,0);
        tag(p,box(210,top,150,42),deep,gold,n?"栈顶   "+num(items.back()):"等待入栈",21);
        glyph(p,{301,top},22,Glyph::Next,gold);
        p.fillRect(R(616,384,170,12),C(22,14,31,192));
        sprite(p,{611,206,210,192},px::panda(f<1?px::Pose::Take:px::Pose::Read,int(motion()/190),motion()%4813>4692,outfit));
        railLegend(p,n?"从顶端取出     "+chainOf(Numbers(items.rbegin(),items.rend())):"先入后出    ·    试试数字键和回车");
        return;
    }
    if(k==K::Queue){
        auto pos=[](int i){return 91.+100*i;};
        tag(p,{260,38,362,50},deep,cream,"出站    ←    排队    ←    进站",21);
        for(int i=0;i<8;i++){
            auto x=pos(i);tag(p,box(x,375,50,32),deep,i<n?teal:mute,two(i+1),18);
            if(i>=n){line(p,{x-29,310},{x+29,310},mute,3,true);continue;}
            int j=i;
            if(last==T::Shuffle&&prev==n)j=(i+1)%n;
            else if(prev==n+1)j=i+1;
            double x0=j>=prev?936:pos(j);
            double lift=last==T::Shuffle&&j==0?105:0;
            auto at=V(lerp(x0,x,f),268-lift*std::sin(3.14159*f));
            depot::bag(p,at,96,num(items[i]),i==0?1:has(s.path,i)?2:0);
        }
        if(prev==n+1&&last==T::Take&&f<1)depot::bag(p,{pos(0)-180*f,268},96,num(before[0]),1);
        if(n){
            tag(p,box(pos(0),161,88,36),deep,gold,n>1?"队首":"首 / 尾",19);
            if(n>1)tag(p,box(pos(n-1),161,88,36),deep,teal,"队尾",19);
        }
        railLegend(p,n?"出队顺序     "+chainOf(items):"先进先出    ·    邮袋会按到站次序排队");
        return;
    }
    if(k==K::Chain){
        auto location=[](int i,int size){return 441+(i-(size-1)*.5)*104;};
        tag(p,{278,30,326,48},deep,cream,"车号在车窗内，箭头指向后继",19);
        for(int i=0;i<n;i++){
            auto x=location(i,n);
            bool focus=i==v.mark||hot(A::YardPick,i);
            tag(p,box(x,146,89,35),deep,focus?gold:sky,i+1<n?"→ "+num(items[i+1]):"→ NIL",19);
            if(i+1<n)line(p,{x,253},{x+104,253},warm,5);
        }
        for(int i=0;i<n;i++){
            double x=location(i,n);
            auto found=std::find(before.begin(),before.end(),items[i]);
            int j=int(found-before.begin());double a=j<prev?location(j,prev):x;
            double dy=(j>=prev?-94*(1-f):(i!=j?std::sin(3.14159*f)*(j<i?-59:57):0));
            bool focus=i==v.mark||hot(A::YardPick,i);
            depot::coach(p,{lerp(a,x,f),235+dy},100,num(items[i]),!i,focus);
            auto tip=QString("第 %1 节    ·    车号 %2").arg(i+1).arg(items[i]);
            add(A::YardPick,global(box(x,234,100,99)),i,tip);
            tag(p,box(x,327,78,34),deep,focus?gold:sky,i==0?"头车":"# "+num(i+1),18);
        }
        railLegend(p,n?"从头车出发     "+chainOf(items)+"   →   NIL":"请先在车尾接入一节车厢");
        return;
    }
    // The probe order beneath the doors makes wraps and tombstones explicit.
    tag(p,{263,29,356,60},deep,cream,QString("预览    %1 mod 7  =  %2").arg(v.value).arg(v.value%7),23);
    for(int i=0;i<7;i++){
        int key=items.at(i);double x=114+i*109.;
        auto j=std::find(s.path.begin(),s.path.end(),i);
        bool seen=j!=s.path.end(),active=key>=0&&(v.value==key||hot(A::YardPick,key));
        auto door=box(x,225,104,170);
        depot::cabinet(p,door,i,key,active,seen);
        if(key>=0)add(A::YardPick,global(door),key,"选中编号 "+num(key));
        if(seen)tag(p,box(x,330,79,34),deep,teal,QString("第 %1 次").arg(j-s.path.begin()+1),17);
    }
    railLegend(p,s.path.empty()?QString("已登记 %1 / 7    ·    探测遇到已删柜仍然继续").arg(s.pattern.size()):"探测顺序    "+chainOf(s.path));
}
void Window::yardTree(QPainter& p){
    auto& tape=experiments.current();auto& s=tape.board;auto& v=yardView;
    double t=yardMix();
    if(experiments.kind==K::Tree){
        depot::LanternSelection sel;
        sel.focus=v.value;sel.hover=hover.action==A::YardPick?hover.id:-1;sel.trace=s.path;
        auto keys=depot::orchard(p,{0,0,882,468},s.tree,v.before.tree,t,sel,motion());
        for(auto& [key,r]:keys)add(A::YardPick,global(r),key,"选择 "+num(key)+" 号灯笼");
        railLegend(p,keys.empty()?"先插入一个节点，或装入示例":"R 红     B 黑     方点是黑色空叶     ·     黑高计入根与空叶");
        return;
    }
    auto& a=s.values;
    int n=int(a.size());
    int old=int(v.before.values.size());
    // Reverse the swaps to find where each parcel actually came from, even
    // if two weights are equal. The replacement after extraction is special.
    Numbers source(n);
    std::iota(source.begin(),source.end(),0);
    bool swapped=s.path.size()%2==0&&tape.pos&&tape.moves.at(tape.pos-1).tool!=T::Demo;
    if(old==n+1&&n)source[0]=n;
    if(swapped)for(int j=0;j<int(s.path.size());j+=2){
        int i=s.path[j],k=s.path[j+1];
        if(i<n&&k<n)std::swap(source[i],source[k]);
    }
    for(int i=1;i<n;i++){
        int j=(i-1)/2;auto a0=heapPos(j),b=heapPos(i);
        line(p,a0,b,dark,7);line(p,a0,b,a[i]>a[j]?red:C("#efb163"),3);
    }
    for(int i=0;i<n;i++){
        auto pt=heapPos(i);
        auto from=source[i]>=old?V(pt.x(),pt.y()-65):heapPos(source[i]);
        bool active=v.mark==i||hot(A::YardPick,i);
        auto here=from*(1-t)+pt*t;
        if(source[i]!=i)here+=V(source[i]<i?22:-22,-23)*std::sin(t*3.14159);
        depot::bag(p,here,78,num(a[i]),active?1:has(s.path,i)?2:0);
        add(A::YardPick,global(box(pt.x(),pt.y()-6,78,87)),i,QString("选择第 %1 位    ·    重量 %2").arg(i+1).arg(a[i]));
    }
    if(!n)tag(p,{257,207,368,52},deep,cream,"点「挂到末尾」增加邮袋",23);
    railLegend(p,n?"按层排列     "+chainOf(a,"      ")+"        ·      红线处孩子更重":"大根堆    ·    父项不轻于任何孩子");
}
void Window::yardNetwork(QPainter& p){
    static const std::array<V,towns> locations{{{95,236},{295,85},{450,346},{617,88},{790,267}}};
    // Preassigned signs for all ten possible undirected edges. Adding the
    // tenth line never moves an existing switch under the mouse.
    static constexpr double fractions[5][5]{
        {0,.67,.62,.26,.21},{0,0,.39,.50,.68},{0,0,0,.44,.58},{0,0,0,0,.59},{}
    };
    auto& s=experiments.current().board;auto& v=yardView;
    auto& net=s.graph;
    double f=yardMix();
    auto picked=[&](int i){
        const auto& e=net[i];
        return hot(A::YardEdge,i)||(std::min(v.mark,v.dest)==e.a&&std::max(v.mark,v.dest)==e.b);
    };
    for(int pass:{0,1})for(int i=0;i<int(net.size());i++){
        const auto& e=net[i];bool lit=s.lit.count(i);
        if(pass!=int(picked(i)||lit))continue;
        depot::bed(p,locations[e.a],locations[e.b],lit?f:0,picked(i));
    }
    for(int i=0;i<int(net.size());i++){
        const auto& e=net[i];
        auto a=locations[e.a],b=locations[e.b];
        auto sign=a+(b-a)*fractions[e.a][e.b];
        auto rect=box(sign.x(),sign.y(),56,38);
        bool lit=s.lit.count(i);
        bevel(p,rect,picked(i)?gold:lit?teal:deck,picked(i)?cream:lit?white:sky,dark);
        txt(p,rect,num(e.w),22,picked(i)||lit?ink:white,center,true,2);
        add(A::YardEdge,global(pad(rect,-3)),i,QString("%1 至 %2    ·    %3 公里").arg(town(e.a),town(e.b)).arg(e.w));
    }
    for(int i=0;i<towns;i++){
        auto point=locations[i];bool active=i==v.mark,over=hot(A::YardPick,i)||i==v.dest;
        depot::depotHouse(p,point,town(i),active?brown:over?green:deck,active,over);
        add(A::YardPick,global(box(point.x(),point.y()-8,86,84)),i,"选择邮站 "+town(i));
    }
    railLegend(p,v.mark<0?"点两座邮站连线，点里程牌选中一条线路":v.dest<0?"已选起点  "+town(v.mark)+"     ·     再点一站，或从这里广播":
        "起点  "+town(v.mark)+"     →     终点  "+town(v.dest)+"         里程牌可以直接点选");
}
void Window::yardTelegraph(QPainter& p){
    auto& s=experiments.current().board;auto& was=yardView.before;
    auto& pat=s.pattern;auto& input=s.values;
    int n=int(input.size()),m=int(pat.size());
    int count=std::max(10,n+m);
    double dx=std::min(63.,622./count);
    auto x=[&](double j){return 182+dx*(j+.5);};
    double offset=lerp(was.cursor-was.matched,s.cursor-s.matched,yardMix());
    QStringList matched;
    for(int i:s.hits)matched<<num(i);
    tag(p,{177,29,528,63},deep,cream,QString("文本 i = %1      模式 j = %2      比较 %3 次").arg(s.cursor).arg(s.matched).arg(s.comparisons),22);
    auto strip=[&](int row,const Numbers& data,double shift,QString label){
        double y=182.+96*row;txt(p,{62,y-30,104,60},label,21,white);
        for(int i=0;i<int(data.size());i++){
            auto rect=box(x(i+shift),y,dx-1,59);
            bool cursor=n&&m&&s.cursor<n&&(row==0?s.cursor==i:row==1&&s.matched==i);
            bool active=row==1?i<s.matched:row==0&&(i>=s.cursor-s.matched&&i<s.cursor);
            if(row==0)for(int h:s.hits)if(i>=h-1&&i<h-1+m)active=true;
            depot::telephone(p,rect,row==2?num(data[i]):town(data[i]),cursor,active);
            if(row==0)txt(p,box(x(i),133,dx,29),num(i+1),16,cursor?gold:sky,center,true,2);
        }
        if(data.empty())txt(p,{203,y-26,541,52},row==0?"接入电报字母":row==1?"接入呼号字母":"自动生成",20,mute,left);
    };
    strip(0,input,0,"电报");strip(1,pat,offset,"呼号");strip(2,s.pi,offset,"前缀表");
    if(m&&s.cursor<n){
        double cx=x(lerp(was.cursor,s.cursor,yardMix()));
        line(p,{cx,212},{cx,245},gold,3);glyph(p,{cx,235},15,Glyph::Down,gold);
    }
    tag(p,{94,413,694,33},deep,teal,"命中起点     "+(matched.empty()?QString("暂无"):matched.join("       ")),18);
}
void Window::yardArchive(QPainter& p){
    auto& s=experiments.current().board;auto& v=yardView;
    auto& pages=s.leaves;int n=int(pages.size());
    double pitch=std::min(229.,843./n);
    int keys=int(s.values.size());
    auto x=[&](int i){return 441+(i-(n-1)*.5)*pitch;};
    double width=std::clamp(87.*keys+32,226.,430.);
    tag(p,{317,16,248,36},deep,cream,keys?"根页    ·    分隔键":"单个根叶页",20);
    if(keys){
        for(int i=0;i<n;i++){
            V a(441+(i-keys*.5)*((width-56)/keys),116),b(x(i),241);
            line(p,a,b,dark,9);line(p,a,b,has(s.path,i)?gold:C("#d7894e"),4);
        }
        depot::page(p,box(441,96,width,70),false,true);
        for(int i=0;i<keys;i++){
            double dx=(width-56)/keys,cx=441+dx*(i-(keys-1)*.5);
            txt(p,box(cx,94,dx-6,51),num(s.values[i]),27,ink,center,true,2);
            if(i)line(p,{cx-dx*.5,74},{cx-dx*.5,115},brass,2);
        }
    }
    for(int i=0;i<n;i++){
        auto& page=pages[i];bool seen=has(s.path,i);
        double w=pitch-25,y=n==1?222:291;
        if(int(v.before.leaves.size())!=n)y+=26*(1-yardMix());
        if(i+1<n){
            line(p,{x(i)+w/2,y},{x(i+1)-w/2,y},teal,4);
            glyph(p,{x(i+1)-w/2-8,y},17,Glyph::Next,teal,3);
        }
        auto body=box(x(i),y,w,94);
        depot::page(p,body,seen);
        double dx=(w-27)/3;
        for(int j=0;j<3;j++){
            auto rect=box(x(i)+(j-1)*dx,y-2,dx-2,53);
            if(j>=int(page.size())){txt(p,rect,"·",26,dim);continue;}
            int key=page.at(j);bool focus=key==v.mark||hot(A::YardPick,key);
            if(has(s.hits,key)||focus)cut(p,rect,4,focus?gold:teal);
            txt(p,rect,num(key),24,ink,center,true,2);
            add(A::YardPick,global(rect),key,"选中门牌 "+num(key));
        }
        tag(p,box(x(i),y+73,101,33),deep,seen?gold:sky,QString("叶页 %1").arg(i+1),18);
    }
    railLegend(p,s.hits.empty()?"写入第 4 项时分裂     ·     查询时沿叶页顺序读取":"本次命中      "+chainOf(s.hits,"    "));
}
} // namespace post
