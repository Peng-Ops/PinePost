#include "atelier.h"
#include <algorithm>
#include <functional>

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using P=Puzzle;
namespace {
const C slate("#0e2531"),light("#96bdbc"),lineInk("#40646c"),patina("#286366"),lime("#b6e291");
QString number(int k){return QString::number(k);}
double column(int i,int n,double d){return 468.+(i-(n-1)/2.)*d;}
void strip(QPainter& p,R r){
    plate(p,r,5,slate,lineInk,2);
    for(double x:{r.x()+9,r.right()-9})for(double y:{r.y()+9,r.bottom()-9})dot(p,{x,y},2,light);
}
void badge(QPainter& p,V pt,const QString& value,C color,double w=66,double h=56){
    auto r=box(pt.x(),pt.y(),w,h);
    bevel(p,r,color,mixColor(color,white,.31),deep,5);
    txt(p,r.adjusted(3,-1,-3,-2),value,h<46?21:26,color.lightness()>155?ink:white,center,true,2);
}
void heading(QPainter&p,double y,const QString& title,const QString& detail){
    p.fillRect(R(73,y+5,6,25),teal);
    pix(p,{93,y,328,34},title,24,cream,left);
    txt(p,{408,y,446,34},detail,18,sky,right);
}
void queueStrip(QPainter& p,const Level& l,double y,const QString& title,const Numbers& row,int focus=0){
    R r(73,y,790,82);strip(p,r);pix(p,{91,y+5,154,69},title,24,teal,left);
    line(p,{235,y+12},{235,y+70},lineInk,3);
    if(row.empty())txt(p,{270,y+10,287,61},"空",20,mute,left);
    double dx=std::min(73.,597./std::max(1,int(row.size())));
    for(int i=0;i<int(row.size());i++)letter(p,{252+i*dx,y+17,dx-6,48},value(l,row[i]),i==focus);
}
void arrow(QPainter& p,V a,V b,C c,double thickness=4){
    V d=b-a;double len=std::hypot(d.x(),d.y());if(len<1)return;
    d/=len;
    line(p,a,b,c,thickness);
    V n(-d.y()*8,d.x()*8);
    line(p,b-d*13+n,b,c,thickness);line(p,b-d*13-n,b,c,thickness);
}
void circle(QPainter& p,V a,double r,C fill,C rim,const QString& word){
    dot(p,a+V(0,5),r+2,dark);dot(p,a,r,fill,rim,4);
    txt(p,box(a.x(),a.y(),r*1.7,r*1.3),word,r>32?30:24,fill.lightness()>155?ink:white,center,true,2);
}
QString groupTxt(int k){return k<0?"—":number(k+1);}
}
void Window::practiceBoard(QPainter& p){
    const Level& l=level();const State& s=state;
    const auto& t=sample();auto kind=l.puzzle;
    int n=int(t.a.size());
    if(kind==P::HashStride){rack(p);return;}
    if(kind==P::Fold||kind==P::MinStack||kind==P::Cascade){
        if(kind!=P::Fold)depot::scene(p,{41,173,854,464},yard::Kind::Stack,motion());
        queueStrip(p,l,201,kind==P::Cascade?"电码":"待处理",s.a);
        if(kind==P::Fold){
            heading(p,312,"折票台","每折一次，去掉不足一张的部分");
            strip(p,{73,371,790,202});
            int orig=s.hand&&s.a.size()<t.a.size()?t.a[t.a.size()-s.a.size()-1]:0;
            int leftCount=s.hand.value_or(0);
            for(int k=0;k<2;k++){
                int v=k?leftCount:orig;
                double y=395+k*83;
                txt(p,{95,y,99,55},k?"剩下":"原票",20,k?teal:cream);
                int width=orig?std::max(8,471*v/orig):0;
                for(int j=0;j<471;j+=15)p.fillRect(R(205+j,y+1,2,56),lineInk);
                if(v){
                    plate(p,R(205,y,width,53),4,k?teal:gold);
                    for(int j=15;j<width;j+=15)line(p,{205.+j,y+6},{205.+j,y+47},alpha(ink,120),2,true);
                }
                txt(p,{693,y,73,55},s.hand?number(v):"—",29,k?teal:cream,center,true,2);
            }
            tag(p,{774,407,69,107},patina,white,"× "+number(s.counter),21);
            report(p,"对折次数",series(l,s.out,"     "));
        }else{
            R paper(74,313,244,73);strip(p,paper);
            txt(p,{91,318,92,60},"手上",21,cream);
            if(s.hand)letter(p,{188,325,98,47},value(l,*s.hand),true);
            else txt(p,{188,321,94,54},"空",21,mute);
            auto stack=[&](double x,QString label,const Numbers& a){
                tag(p,box(x,316,201,36),deep,cream,label,20);
                depot::shelf(p,box(x,481,198,272),8);
                int n=int(a.size()),visible=std::min(n,8);
                for(int i=0;i<visible;i++)
                    depot::crate(p,box(x,600.-i*34,166,32),value(l,a[n-visible+i]),i+1==visible);
                if(!n)tag(p,box(x,483,99,35),deep,mute,"空栈");
            };
            sprite(p,{88,395,210,192},px::panda(s.hand?px::Pose::Hold:px::Pose::Read,int(motion()/180),false,outfit));
            if(kind==P::MinStack){
                stack(450,"原栈",s.trail);stack(716,"记录栈",s.stack);
                tag(p,{80,576,231,42},deep,gold,"亮色为栈顶",19);
                report(p,"逐次最小",series(l,s.out,"    "));
            }else{
                stack(445,"保留栈",s.stack);
                cut(p,{586,365,243,182},6,deep);
                pix(p,{596,382,222,42},"消除规则",24,gold);
                para(p,{611,432,196,108},"只有 B 或相邻的 AC 能被擦掉。亮色为栈顶。",18,cream,false,27,left);
                report(p,"栈底到顶",series(l,s.stack,"    "));
            }
        }
        return;
    }
    if(kind==P::Runner){
        depot::scene(p,{41,173,854,464},yard::Kind::Chain,motion());
        cut(p,{72,193,792,58},5,alpha(deep,232));
        heading(p,204,"一列车，两根指针","上方是序号，车窗内是节点的值");
        double d=std::min(150.,769./(n+1));
        for(int i=0;i<=n;i++){
            double x=column(i,n+1,d);
            if(i<n){
                tag(p,box(x,341,65,30),deep,sky,two(i+1),18);
                arrow(p,{x+d*.34,405},{x+d*.65,405},light,3);
                depot::coach(p,{x,405},std::min(100.,d*.76),number(s.a[i]),!i,i==s.cursor);
            }else txt(p,box(x,405,d*.67,59),"NIL",22,mute,center,true,2);
        }
        auto point=[&](int i,int dy,const QString& label,C color){
            double x=column(i,n+1,d);
            arrow(p,{x,405.+dy*96},{x,405.+dy*(dy<0?76:46)},color,4);
            tag(p,box(x,405.+dy*125,80,44),color,ink,label,20);
        };
        point(s.item,-1,"快",teal);point(s.cursor,1,"慢",gold);
        report(p,"指针位置",QString("快   %1       慢   %2       已走 %3 步").arg(s.item==n?"NIL":number(s.item+1),s.cursor==n?"NIL":number(s.cursor+1)).arg(s.work));
        return;
    }
    if(kind==P::Huffman||kind==P::Weighted){
        bool merge=kind==P::Huffman;
        int count=int(s.next.size());
        std::vector<Numbers> children(count);Numbers roots;
        for(int i=0;i<count;i++){
            if(s.next[i]<0||s.next[i]==i)roots.push_back(i);
            else children[s.next[i]].push_back(i);
        }
        int leaves=std::count_if(children.begin(),children.end(),[](const auto& v){return v.empty();});
        double dx=std::min(152.,757./leaves);
        int leaf=0,height=0;std::vector<V> pts(count);
        std::function<double(int,int)> place=[&](int k,int layer){
            height=std::max(height,layer);
            double x=0;
            if(children[k].empty())x=column(leaf++,leaves,dx);
            else{
                for(int j:children[k])x+=place(j,layer+1);
                x/=children[k].size();
            }
            pts[k]={x,double(layer)};return x;
        };
        for(int k:roots)place(k,0);
        double step=std::min(132.,284./std::max(1,height));
        for(auto& v:pts)v.ry()=v.y()*step+(merge?385.:380.)-height*step*.5;
        for(int i=0;i<count;i++)for(auto child:children[i]){
            if(merge)line(p,pts[i],pts[child],C("#88aca8"),4);
            else{
                QLineF l(pts[child],pts[i]);l.setLength(std::max(0.,l.length()-37));
                arrow(p,l.p1(),l.p2(),light);
            }
        }
        for(int i=0;i<count;i++){
            auto at=pts[i];bool root=s.next[i]<0||s.next[i]==i;
            bool chosen=merge?std::find(s.stack.begin(),s.stack.end(),i)!=s.stack.end():s.cursor==i||s.neighbour==i;
            bool focus=merge&&root&&(hot(A::Node,i)||selected==i);
            C fill=chosen?gold:focus?teal:root?patina:slate;
            double r=std::min(33.,step*.39);
            circle(p,at,r,fill,chosen?gold:focus?white:root?teal:light,number(merge?s.table[i]:i+1));
            if(merge){
                tag(p,box(at.x()+r,at.y()-r*.65,36,23),brown,cream,"#"+number(i+1),14);
                if(root)add(A::Node,box(at.x(),at.y(),2*r+12,2*r+12),i,QString("选择子树 %1，权值 %2").arg(i+1).arg(s.table[i]));
            }else if(root)tag(p,box(at.x()+r,at.y()-r*.7,48,25),green,cream,"× "+number(s.table[i]),16);
        }
        if(merge){
            txt(p,{73,576,789,44},"圆内是权值，角标是编号。金色表示已经拿起。",19,sky);
            report(p,"带权路径",QString("累计  %1      最优  %2      已合并  %3 次").arg(s.counter).arg(optimalMerge(t.a)).arg(s.work));
        }else{
            QStringList a;for(int i=s.item;i<n;i++)a<<QString("%1–%2").arg(t.a[i]).arg(t.b[i]);
            txt(p,{76,577,782,42},"剩余请求     "+(a.empty()?QString("空"):a.join("    ")),19,sky);
            report(p,"当前请求",QString("甲  %1       乙  %2         已合并  %3 次").arg(groupTxt(s.cursor),groupTxt(s.neighbour)).arg(s.work));
        }
        return;
    }
if(kind==P::Topo){
        V pts[]={{192,269},{480,225},{746,333},{576,512},{236,494}};
        p.save();p.setOpacity(.13);sprite(p,{45,174,844,463},art.map);p.restore();
        for(int i=0;i<n;i++){
            auto a=pts[s.a[i]-1],b=pts[s.b[i]-1];QLineF axis(a,b);axis.setLength(47);V d=axis.p2()-a;
            C c=s.links.count(i)?C("#3c5863"):s.chosen==i?gold:teal;
            if(s.links.count(i))line(p,a+d,b-d,c,3,true);
            else{line(p,a+d,b-d,slate,11);arrow(p,a+d,b-d,c,5);}
        }
        for(int i=0;i<5;i++){
            V x=pts[i];bool sent=s.tried.count(i);
            bool ready=s.table[i]==0&&!sent,focus=selected==i||hot(A::Node,i)||s.cursor==i;
            circle(p,x,35,focus?gold:sent?slate:ready?patina:deck,focus?gold:ready?teal:sent?mute:sky,number(i+1));
            auto tagRect=box(x.x()+41,x.y()+27,64,30);
            tag(p,tagRect,sent?slate:ready?green:brown,sent?sky:ready?teal:cream,sent?"已发":QString("入 %1").arg(s.table[i]),16);
            add(A::Node,box(x.x(),x.y(),84,84),i,QString("指定 %1 号站").arg(i+1));
        }
        txt(p,{68,575,799,47},"绿色可以发车     ·     虚线表示依赖已解除",20,sky);
        report(p,"发车次序",series(l,s.out,"    →    "));
        return;
    }
    if(kind==P::Partition){
        heading(p,199,"分界线左侧 ≤ 基准",QString("基准   %1          金色是扫描项").arg(s.held));
        double dx=std::min(137.,742./n),start=468.-n*dx/2;
        double x=start+dx*s.lo;
        plate(p,{start,304,dx*n,173},4,slate,lineInk,3);
        if(s.lo>0)cut(p,{start+3,307,x-start-5,167},2,alpha(patina,170));
        line(p,{x,269},{x,510},red,5);
        tag(p,box(x,263,78,38),brown,white,"界",20);
        for(int i=0;i<n;i++){
            auto cx=column(i,n,dx);
            C tone=i==(s.reported?s.lo:n-1)?orange:i==s.cursor?gold:i<s.lo?patina:C("#374d62");
            badge(p,{cx,385},number(s.a[i]),tone,dx-16,83);
            txt(p,box(cx,452,62,34),two(i+1),19,sky,center,true,2);
            if(i==s.cursor&&!s.reported)glyph(p,{cx,508},29,G::Up,gold);
        }
        txt(p,{68,550,790,62},s.reported?"基准已放到界右第一格。":"橙色是基准，交换发生在扫描项与界右第一格之间。",19,cream);
        report(p,"一趟分割",series(l,s.a,"    "));
        return;
    }
    if(kind==P::Selection){
        queueStrip(p,l,195,"输入卷",s.a);
        heading(p,306,"三格工作区",QString("正在写入第 %1 卷").arg(s.trail.size()));
        for(int i=0;i<3;i++){
            double x=column(i,3,241);
            bool frozen=s.tried.count(i),empty=s.table[i]<0;
            auto r=box(x,437,202,136);
            plate(p,r,7,frozen?C("#263a5a"):slate,i==s.cursor?gold:lineInk,3);
            for(int k=-2;k<=2;k++)p.fillRect(R(x+k*22-5,379,13,4),frozen?blue:lineInk);
            badge(p,{x,425},empty?"—":number(s.table[i]),frozen?blue:empty?deck:i==s.cursor?gold:patina,100,58);
            txt(p,box(x,480,170,34),empty?"空":frozen?"已冻结":"可用",18,frozen?blue:empty?mute:teal);
        }
        QStringList list;
        for(int i=0;i<int(s.out.size());i++){
            if(i&&std::find(s.trail.begin(),s.trail.end(),i)!=s.trail.end())list<<"│";
            list<<number(s.out[i]);
        }
        txt(p,{71,536,798,65},s.held<0?"开始新的一卷":QString("刚写出 %1，小于它的补项要封存。").arg(s.held),20,cream);
        report(p,"输出各卷",list.empty()?"空":list.join("   "));
        return;
    }
    if(kind==P::Postings){
        heading(p,212,"两张订户表","橙色为首项，只让必要的那张表前进");
        queueStrip(p,l,289,"甲表",s.a);
        queueStrip(p,l,449,"乙表",s.b);
        bool stop=s.a.empty()||s.b.empty();
        txt(p,{219,381,180,55},stop?"—":s.a.front()==s.b.front()?"=":s.a.front()<s.b.front()?"<":">",30,gold,center,true,2);
        txt(p,{117,555,711,56},stop?"至少一张表已读完。":"两张表内的编号都严格递增。",20,sky);
        report(p,"同时订阅",series(l,s.out,"     "));
        return;
    }
    if(kind==P::Fenwick){
        int k=s.cursor;bool valid=k>0&&k<=n;
        double dx=std::min(117.,682./n);
        auto x=[&](int i){return column(i-1,n,dx)+40;};
        heading(p,190,"树状数组",QString("位置 %1 改动 %2%3      查询前 %4 站").arg(s.b[0]).arg(s.b[1]<0?"":"+").arg(s.b[1]).arg(s.b[2]));
        for(int i=1;i<=n;i++){
            auto pos=x(i);
            line(p,{pos+dx*.5,238},{pos+dx*.5,534},lineInk,1,true);
            txt(p,box(pos,258,dx-10,31),number(i),18,sky,center,true,2);
            badge(p,{pos,303},number(s.a[i-1]),i==s.b[0]?brown:deck,dx-12,44);
        }
        txt(p,{68,279,92,51},"原数",19,sky);
        txt(p,{60,406,107,51},"区间和",19,sky);
        for(int i=1;i<=n;i++){
            int bit=i&-i,layer=bit==1?0:bit==2?1:bit==4?2:3;
            double start=x(i-bit+1)-dx*.5+5,end=x(i)+dx*.5-5;
            badge(p,{(start+end)*.5,365.+layer*48},number(s.table[i]),i==k?gold:patina,end-start,41);
        }
        txt(p,{68,552,805,59},valid?QString("i = %1      lowbit = %2      覆盖 [%3, %1]").arg(k).arg(k&-k).arg(k-(k&-k)+1):
            k<0?QString("先定位要改动的一站。"):k==0?QString("i = 0，已经到达最左边。"):QString("i = %1，已越过末站。").arg(k),20,cream);
        report(p,"查询小计",QString("%1        读写  %2 次").arg(s.counter).arg(s.work));
    }
}
} // namespace post
