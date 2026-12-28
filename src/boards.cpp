#include "atelier.h"
#include <QPainterPath>
#include <algorithm>
#include <functional>
#include <numeric>

namespace post {
using namespace paint;
using P=Puzzle;
using A=Action;
using G=Glyph;
namespace {
const C panel("#0f2431"),faint("#3b606b"),jade("#1f635e"),pale("#c7dedb"),rubber("#10202e");
QString num(int n){return QString::number(n);}
QString pointer(int n){return n<0?"NIL":num(n);}
void label(QPainter& p,double y,const QString& title,QString detail={}){
    p.fillRect(R(74,y+6,5,23),teal);
    pix(p,R(91,y,408,36),title,24,white,left);
    txt(p,R(465,y,389,36),detail,19,pale,right);
}
void ticket(QPainter& p,V mid,QString s,bool focus=false,bool muted=false,double w=78,double h=66){
    R r=box(mid.x(),mid.y(),w,h);
    C base=focus?gold:muted?C("#203b47"):C("#295c63");
    C edge=focus?brass:muted?panel:C("#123844");
    bevel(p,r,base,focus?white:muted?C("#325360"):C("#56989a"),edge,5,false);
    txt(p,r.adjusted(3,0,-3,-1),s,h<54?24:31,focus?ink:muted?C("#76959d"):white,center,true,2);
}
void track(QPainter& p,R r){
    plate(p,r,6,panel,faint,2);
    for(double x:{r.left()+11,r.right()-11})for(double y:{r.top()+10,r.bottom()-10})
        dot(p,{x,y},2,C("#73969a"));
}
void pointerTip(QPainter&p,V mid,C c,bool up=true){
    for(int i=0;i<6;i++)p.fillRect(R(mid.x()-2-2*i,mid.y()+(up?2:-2)*i,4+4*i,2),c);
}
void arrowHead(QPainter& p,V dest,V from,C c){
    V d=dest-from;double len=std::hypot(d.x(),d.y());if(len<1)return;
    d/=len;
    V side=-d*12,n(-d.y()*7,d.x()*7);
    line(p,dest,dest+side+n,c,3);
    line(p,dest,dest+side-n,c,3);
}
void tape(QPainter& p,double y,const QString& name,const QString& value,C color=teal){
    track(p,R(77,y,782,63));
    txt(p,R(94,y+1,136,60),name,20,color,left);
    line(p,{236,y+10},{236,y+53},faint,2);
    txt(p,R(260,y+1,577,60),value,23,white,left);
}
double midX(int index,int count,double pitch=98){return 468.+(index-(count-1)*.5)*pitch;}

}

void Window::rack(QPainter& p){
    const auto& s=state;const auto& a=s.a;const auto &l=level();
    int n=int(a.size());P kind=l.puzzle;
    if(kind==P::Hash||kind==P::HashStride){
        depot::scene(p,{41,173,854,464},yard::Kind::Hash,motion());
        cut(p,{72,188,792,52},5,alpha(deep,239));
        label(p,196,"待存信件",s.hand?"手上有一封信":"先收信，再算初始柜号");
        track(p,{77,251,564,91});
        for(int i=0;i<n;i++)letter(p,R(103+i*74,272,63,46),num(a[i]),i==0);
        if(!n)txt(p,{95,267,526,52},"收件已空",21,mute);
        glyph(p,{678,296},29,G::Arrow,pale);
        track(p,{718,251,139,91});
        if(s.hand)letter(p,{749,270,78,51},num(*s.hand),true);
        else txt(p,{727,262,120,68},"空手",20,mute);
        cut(p,{72,353,792,46},4,alpha(deep,237));
        label(p,357,"七格信柜",kind==P::HashStride?QString("起点 = 编号 mod 7      步长  %1").arg(s.held<0?"—":num(s.held)):"柜号  =  编号 mod 7");
        for(int i=0;i<7;i++){
            double x=midX(i,7,109);
            bool f=i==s.cursor;
            if(f)pointerTip(p,{x,416},gold,false);
            depot::cabinet(p,box(x,491,102,142),i,s.table[i],f);
        }
        line(p,{795,570},{795,597},faint,3);line(p,{795,597},{141,597},faint,3);
        line(p,{141,597},{141,572},faint,3);arrowHead(p,{141,572},{141,597},faint);
        cut(p,{344,577,248,38},4,deep);
        txt(p,{359,577,215,38},"越过 6 后回到 0",18,sky);
        report(p,"当前地址",QString("柜号  %1       探测  %2 次       已存  %3 / 7").arg(s.cursor<0?"—":num(s.cursor)).arg(s.work).arg(7-std::count(s.table.begin(),s.table.end(),-1)));
        return;
    }
    if(kind==P::Runs){
        label(p,199,"归并段仓库","点选一卷，再放入「选归并段」");
        track(p,{76,256,784,153});
        for(int i=0;i<n;i++){
            double x=midX(i,n,124);
            R r=box(x,331,109,125);bool f=selected==i||hot(A::Node,i);
            if(f)plate(p,r,6,jade,teal,2);
            if(a[i]){
                dot(p,{x,320},41,ink);dot(p,{x,320},36,f?gold:C("#d38c4e"));
                dot(p,{x,320},30,ink);dot(p,{x,320},27,cream);
                txt(p,box(x,320,60,52),num(a[i]),26,ink,center,true,2);
            }else{
                dot(p,{x,320},33,panel,faint,3);dot(p,{x,320},6,faint);
            }
            txt(p,box(x,379,94,29),QString("段 %1").arg(i+1),18,f?gold:pale);
            add(A::Node,r,i,"选择归并段 "+num(i+1));
        }
        label(p,435,"合并台",QString("写盘量下限  %1").arg(optimalMerge(sample().a)));
        for(int k=0;k<2;k++)ticket(p,{191.+k*174,551},k<int(s.stack.size())?num(s.stack[k]):"–",k<int(s.stack.size()),false,115,75);
        glyph(p,{278,551},26,G::Plus,pale);glyph(p,{493,551},35,G::Arrow,pale);
        track(p,{561,511,238,85});
        txt(p,{580,519,200,65},s.stack.size()==2?QString("将写入 %1").arg(s.stack[0]+s.stack[1]):"等待两卷",23,s.stack.size()==2?teal:mute);
        report(p,"累计写盘",QString("%1   /   最优 %2         剩余 %3 卷").arg(s.work).arg(optimalMerge(sample().a)).arg(std::count_if(a.begin(),a.end(),[](int k){return k>0;})));
        return;
    }
    if(kind==P::Search||kind==P::Lower){
        bool lower=kind==P::Lower;
        label(p,206,lower?"查找插入位置":"门牌查询",QString("目标门牌   %1").arg(sample().goal));
        track(p,{74,282,786,202});
        double dx=std::min(102.,707./std::max(n,1));
        for(int i=0;i<n;i++){
            double x=midX(i,n,dx);bool active=i==s.cursor;
            bool skip=i<s.lo||i>s.hi;
            ticket(p,{x,373},num(a[i]),active,skip,dx-9,79);
            txt(p,box(x,448,65,34),two(i+1),20,skip?mute:sky,center,true,2);
            if(active){
                pointerTip(p,{x,325},gold,false);
                txt(p,box(x,290,129,35),"mid",22,gold,center,true,2);
            }
        }
        if(!n)txt(p,{92,322,752,109},"空表",26,sky);
        if(s.lo<=s.hi){
            double x1=midX(s.lo,n,dx)-dx/2+6,x2=midX(s.hi,n,dx)+dx/2-6;
            line(p,{x1,505},{x2,505},teal,4);
            for(double x:{x1,x2})line(p,{x,505},{x,487},teal,4);
            txt(p,box((x1+x2)/2,542,212,39),QString("区间  [%1, %2]").arg(s.lo+1).arg(s.hi+1),21,teal);
        }else{
            double x=midX(s.lo,n,dx)-dx/2;
            pointerTip(p,{x,485},gold);
            txt(p,box(std::clamp(x,178.,758.),545,218,35),"区间已空",21,gold);
        }
        report(p,"查验次数",QString("%1 次       %2").arg(s.work).arg(s.reported?QString(lower?"报告位置   %1":"找到门牌   %1").arg(s.out.back()):"等待报告"));
        return;
    }
    if(kind==P::Heap){
        depot::scene(p,{41,173,854,464},yard::Kind::Heap,motion());
        const auto& prev=history.empty()?s:history.back();
        auto at=[](int i){
            int d=i==0?0:i<3?1:2;
            int start=(1<<d)-1;
            return V(midX(i-start,1<<d,747./(1<<d)),275.+96*d);
        };
        for(int i=1;i<n;i++){
            auto j=(i-1)/2;
            line(p,at(j),at(i),dark,9);line(p,at(j),at(i),i==s.chosen?teal:warm,4);
        }
        for(int i=0;i<n;i++){
            int j=i;
            if(s.work>prev.work&&prev.chosen>=0&&prev.cursor>=0){
                if(i==prev.chosen)j=prev.cursor;
                else if(i==prev.cursor)j=prev.chosen;
            }
            auto v=at(i)+(at(j)-at(i))*(reduceMotion?0.:1-ease(mix()));
            depot::bag(p,v,89,num(a[i]),i==s.cursor?1:i==s.chosen?2:0);
        }
        tag(p,{92,237,119,38},ink,gold,"当前父项");
        tag(p,{92,286,118,38},jade,white,"较大孩子");
        track(p,{83,522,768,92});
        for(int i=0;i<n;i++)ticket(p,{midX(i,n),566},num(a[i]),i==s.cursor,false,83,54);
        report(p,"堆序",QString("起始父项  %1      交换  %2 次       数组按层排列").arg(s.item<0?"完成":num(s.item+1)).arg(s.work));
        return;
    }
    bool pair=kind==P::Sort;
    label(p,201,pair?"邮袋重量":"待插入的邮袋",pair?"点选两个邮袋之间的交换标记":"绿色为已处理区，黄色为游标");
    const auto& prev=history.empty()?s:history.back();
    auto [mn,mx]=std::minmax_element(a.begin(),a.end());
    double dx=std::min(154.,770./std::max(1,n));
    int pivot=s.cursor;
    if(!pair&&s.item<=n){
        double x=midX(0,n,dx)-dx*.47;
        plate(p,R(x,270,dx*std::min(n,s.item)-6,262),5,alpha(jade,134),jade,3);
    }
    for(int i=0;i<n;i++){
        double x=midX(i,n,dx);
        bool f=i==pivot||(pair&&i==pivot+1);
        int j=i;
        if(s.a!=prev.a&&(i==pivot||i==pivot+1)&&pivot>=0)j=2*pivot+1-i;
        double z=reduceMotion?1:ease(mix());
        double cx=lerp(midX(j,n,dx),x,z);
        double h=104.+120.*(a[i]-*mn)/std::max(1,*mx-*mn);
        double y=503-h-(i<j?38:0)*std::sin(z*3.14159);
        R r(cx-dx*.35,y,dx*.7,h);
        bevel(p,r,f?C("#d58343"):C("#347878"),f?cream:teal,rubber,6,false);
        for(int k:{9,17})p.fillRect(R(r.x()+7,r.y()+k,r.width()-14,4),f?brown:panel);
        ticket(p,{cx,y+h*.57},num(a[i]),f,false,std::min(73.,dx*.63),50);
        txt(p,box(x,553,84,35),two(i+1),21,sky,center,true,2);
        if(pair&&i+1<n){
            R m=box(x+dx/2,580,73,54);
            bool active=hot(A::Pair,i)||selected==i;
            plate(p,m,5,active?gold:panel,active?cream:faint,2);
            glyph(p,m.center(),31,G::Swap,active?ink:teal);
            add(A::Pair,m,i,QString("选择第 %1、%2 个位置").arg(i+1).arg(i+2));
        }
    }
    if(!pair)txt(p,{119,574,695,45},s.item>=n?"全部插入":QString("第 %1 个邮袋    向左插入").arg(s.item+1),20,cream);
    report(p,pair?"排列":"当前顺序",series(l,a,"    "));
}
void Window::linkBoard(QPainter& p){
    const State& s=state;const auto& l=level();
    int n=int(s.next.size());
    if(l.puzzle==P::Compress){
        label(p,196,"各站的父指针",QString("起点 %1     自己指向自己的是根").arg(sample().goal));
        double pitch=std::min(132.,754./n);
        auto x=[&](int i){return midX(i,n,pitch);};
        for(int i=0;i<n;i++){
            int j=s.next[i];if(i==j)continue;
            bool active=s.cursor==i;
            double h=341.-14.*i;
            V v(x(i)-8,406),u(x(j)+8,406);
            C c=active?gold:(j!=s.a[i]?teal:faint);
            line(p,v,{v.x(),h},c,3);
            line(p,{v.x(),h},{u.x(),h},c,3);
            line(p,{u.x(),h},u,c,3);
            arrowHead(p,u,{u.x(),h},c);
        }
        for(int i=0;i<n;i++){
            ticket(p,{x(i),438},num(i),i==s.cursor,false,76,61);
            if(i==s.next[i])tag(p,box(x(i),373,60,29),jade,white,"根");
            txt(p,box(x(i),499,102,30),"父  "+num(s.next[i]),19,s.a[i]!=s.next[i]?teal:pale);
        }
        tape(p,549,"根的记录",QString("已记下  %1           当前站  %2").arg(pointer(s.held),pointer(s.cursor)));
        report(p,"父指针表",series(l,s.next,"      "));
        return;
    }
    if(l.puzzle==P::Splice){
        depot::scene(p,{41,173,854,464},yard::Kind::Chain,motion());
        cut(p,{72,185,792,47},4,alpha(deep,230));
        label(p,192,"调车场","选择将被改写后继的车厢");
        double dx=std::min(134.,784./n);
        auto pos=[&](const State& q,int i){
            int j=0;
            for(int k=0;k>=0&&j<n;k=q.next[k],j++)if(k==i)
                return V(midX(j,n,dx),391.);
            return V(468,532);
        };
        for(int y:{444,585}){
            int w=y==444?804:228;
            line(p,{468.-w*.5,double(y)},{468.+w*.5,double(y)},brass,4);
            for(int x=468-w/2+10;x<468+w/2-10;x+=24)p.fillRect(R(x,y+3,14,6),faint);
        }
        tag(p,{172,509,160,42},deep,cream,"暂存夹",22);
        if(s.held<0)txt(p,{362,481,212,78},"空",22,mute);
        const auto& prev=history.empty()?s:history.back();
        double t=reduceMotion?1:ease(mix());
        auto mid=[&](int i){return pos(prev,i)*(1-t)+pos(s,i)*t;};
        for(int i=0;i<n;i++)if(s.next[i]>=0)line(p,mid(i),mid(s.next[i]),sky,5);
        for(int i=0;i<n;i++){
            V v=mid(i);double x=v.x(),y=v.y();
            double width=std::min(120.,dx-4);
            R r=box(x,y,width-9,width*.84);
            bool focus=hot(A::Node,i)||selected==i;
            depot::coach(p,v,width,i?num(i):"车头",!i,focus);
            add(A::Node,pad(r,-5),i,QString("选择前驱  %1").arg(i));
            if(i!=s.held)tag(p,box(x,292,dx-11,36),deep,focus?gold:sky,"→ "+pointer(s.next[i]),19);
        }
        report(p,"目标车序",series(l,sample().b,"    →    "));
        return;
    }
    depot::scene(p,{41,173,854,464},yard::Kind::Chain,motion());
    cut(p,{72,194,792,54},4,alpha(deep,231));
    label(p,202,"原地调向","下方数字为节点地址，车窗内是载荷");
    double dx=std::min(149.,778./std::max(1,n));
    auto x=[&](int i){return midX(i,n,dx);};
    for(int i=0;i<n;i++){
        double cx=x(i);
        int j=s.next[i];
        bool focus=s.cursor==i;
        C c=focus?gold:s.prev==i?teal:sky;
        if(j<0)txt(p,box(cx,268,83,38),"NIL",19,c,center,true,2);
        else{
            V v(cx,324),w(x(j),324);
            double height=308-7*std::abs(i-j);
            line(p,v,{v.x(),height},c,3);line(p,{v.x(),height},{w.x(),height},c,3);
            line(p,{w.x(),height},w,c,3);arrowHead(p,w,{w.x(),height},c);
        }
        depot::coach(p,{cx,374},std::min(107.,dx-7),num(s.a[i]),!i,focus);
        tag(p,box(cx,442,dx-12,29),deep,sky,"@"+num(i),19);
        QStringList tags;
        if(i==s.prev)tags<<"P";
        if(i==s.cursor)tags<<"C";
        if(i==s.cached)tags<<"T";
        if(!tags.empty())tag(p,box(cx,483,dx-15,33),focus?gold:jade,focus?ink:white,tags.join(" · "));
    }
    if(!n)txt(p,{105,297,726,112},"空链表",24,pale);
    QStringList names{"前驱 P","当前 C","缓存 T"};
    for(int i=0;i<3;i++){
        double cx=midX(i,3,267);
        int k=i==0?s.prev:i==1?s.cursor:s.cached;
        track(p,box(cx,559,240,67));
        txt(p,box(cx-44,558,113,41),names[i],20,i==1?gold:teal);
        txt(p,box(cx+60,558,87,41),k<0?"NIL":"@"+num(k),24,white,center,true,2);
    }
    Numbers path;
    for(int k=s.prev;k>=0&&int(path.size())<=n;k=s.next[k])path.push_back(s.a[k]);
    report(p,"从 P 出发",int(path.size())>n?"检测到环，检查反转与移动的次序。":series(l,path,"   →   "));
}

void Window::patternBoard(QPainter& p){
    const auto& s=state;bool match=level().puzzle==P::Match;
    auto& pat=match?s.b:s.a;
    int n=int(s.a.size()),m=int(pat.size());
    depot::scene(p,{41,173,854,464},yard::Kind::Telegraph,motion());
    int k=s.cursor,j=s.border;
    // Grow consumes the comparison without advancing the text cursor. Looking
    // back to the last movement keeps jumps and MARK HIT visually stationary.
    auto grew=[&](int back){
        for(int i=int(history.size())-back;i>=0;i--){
            const auto& q=i==int(history.size())?s:history[i];
            if(q.last<0||q.last>=int(script().size()))continue;
            auto op=script()[q.last].op;
            if(op==Op::Grow)return true;
            if(op==Op::AdvanceChar||op==Op::SaveBorder)return false;
        }
        return false;
    };
    bool justGrew=grew(0);
    int read=std::min(n,k+int(justGrew));
    int start=std::clamp(read-j,0,n);
    const auto& old=history.empty()?s:history.back();
    int from=history.empty()?start:std::clamp(std::min(n,old.cursor+int(grew(1)))-old.border,0,n);
    double z=reduceMotion?1:ease(mix());
    double offset=lerp(from,start,z);
    double dx=std::min(76.,611./std::max(n+m,1));
    auto cellX=[&](double i){return 216.+dx*(i+.5);};
    tag(p,{217,191,502,74},deep,cream,QString("已匹配  j = %1      比较 %2 次").arg(j).arg(s.work),22);
    for(int row=0;row<3;++row){
        double y=353.+95*row;
        auto name=QStringList{match?"电报":"原串",match?"呼号":"前缀","π 表"}[row];
        pix(p,box(147,y,116,56),name,24,row==2?teal:cream);
        for(int i=0;i<(row?m:n);++i){
            bool exists=row!=2||i<int(s.table.size());
            bool focus=row==0?i==k:row==1?i==j-int(justGrew):j>0&&i==j-1;
            auto ch=row==2?(exists?num(s.table[i]):"·"):QString(QChar((row?pat:s.a)[i]));
            double x=cellX(i+(row?offset:0));
            bool consumed=row==0?i<read&&i>=read-j:row==1&&i<j;
            depot::telephone(p,box(x,y,dx-1,57),ch,focus,consumed);
            if(row==0)txt(p,box(x,305,dx,27),num(i+1),17,focus?gold:sky,center,true,2);
        }
    }
    int compare=j-int(justGrew);
    if(k<n&&compare>=0&&compare<m){
        double x=cellX(k),y=cellX(offset+compare);
        line(p,{x,384},{y,415},gold,3);
        dot(p,{x,384},4,gold);dot(p,{y,415},4,gold);
    }
    QString tip=j>0&&j<=int(s.table.size())?QString("若需回退，查询第 %1 格，令 j = %2").arg(j).arg(s.table[j-1]):
        "j 为 0 时，已经没有更短的前缀了。";
    tag(p,{145,584,646,36},deep,pale,tip,18);
    report(p,match?"匹配起点":"前缀表",series(level(),s.out,"     "));
}
void Window::indexBoard(QPainter& p){
    const State& s=state;const auto& t=sample();P kind=level().puzzle;
    bool directory=kind==P::Directory,plus=kind==P::BPlus;
    depot::scene(p,{41,173,854,464},yard::Kind::Archive,motion());
    cut(p,{72,178,792,44},4,alpha(deep,230));
    Numbers root;std::vector<Numbers> pages;
    if(directory){
        for(int i=0;i<int(s.a.size());i+=2){
            root.push_back(s.a[i]);pages.push_back({s.a[i]});
            if(i+1<int(s.a.size()))pages.back().push_back(s.a[i+1]);
        }
    }else if(plus){pages=s.pages;root=s.table;}
    else{root=s.pages[0];pages.assign(s.pages.begin()+1,s.pages.end());}
    int n=int(pages.size());
    int cur=directory?(s.cursor<int(s.a.size())?s.cursor/2:-1):plus?s.cursor:s.item-1;
    if(directory&&(s.cursor<0||s.cursor>=int(s.a.size())))cur=-1;
    double dx=std::min(318.,801./n);
    auto leafX=[&](int i){return midX(i,n,dx);};
    auto page=[&](V mid,const Numbers& nums,bool focus,int key,double width,QString name){
        int count=int(nums.size());double gap=std::min(76.,(width-18)/std::max(1,count));
        auto r=box(mid.x(),mid.y(),width,97);
        R tab(r.x(),r.y()-30,std::min(110.,width*.7),37);
        plate(p,tab,5,focus?gold:jade);
        txt(p,tab.adjusted(0,-4,0,0),name,17,focus?ink:white);
        depot::page(p,r,focus,mid.y()<400);
        for(int j=0;j<count;j++){
            double x=mid.x()+(j-(count-1)*.5)*gap;
            auto leaf=box(x,mid.y()-1,gap-6,56);
            if(focus&&j==key)cut(p,leaf,4,gold);
            if(j)line(p,{x-gap*.5,mid.y()-29},{x-gap*.5,mid.y()+26},brass,2);
            txt(p,leaf,num(nums[j]),26,ink,center,true,2);
        }
        if(focus&&key==count)pointerTip(p,{r.right()-12,r.bottom()-3},gold);
    };
    for(int i=0;i<n;i++){
        double x=leafX(i);
        double start=midX(i,n,directory?69:92);
        bool f=cur==i;
        C c=f?gold:C("#d4824b");
        bool pending=plus&&i==s.cached+1&&s.held>=0;
        line(p,{start,353},{x,435},pending?orange:c,3,pending);
        if(i+1<n&&(plus||directory))glyph(p,{x+dx*.5,491},24,G::Arrow,pale);
    }
    const auto title=directory?QString("查找区间  [%1, %2]").arg(t.goal).arg(t.limit):
        plus?QString("待插入  %1      每页 3 项").arg(t.goal):QString("查找目标   %1").arg(t.goal);
    label(p,181,directory?"页首索引":plus?"B+ 树 · 叶页":"B 树 · 键值",title);
    page({468,307},root,!plus&&!directory&&s.item==0,directory?cur:plus?-1:s.cursor,
         std::max(244.,root.size()*76.+28),directory?"页首":"根页");
    for(int i=0;i<n;i++){
        bool focus=cur==i;
        double w=std::min(dx-38,std::max(160.,pages[i].size()*71.+22));
        page({leafX(i),491},pages[i],focus,directory?s.cursor%2:plus?int(std::find(pages[i].begin(),pages[i].end(),t.goal)-pages[i].begin()):s.cursor,
             w,QString("页 %1").arg(i+1));
        if(plus&&pages[i].size()>3)tag(p,box(leafX(i),580,112,38),brown,cream,"已溢出");
    }
    if(plus&&s.held>=0){
        tag(p,{682,282,163,50},brown,cream,QString("待上推   %1").arg(s.held));
        glyph(p,{656,303},27,G::Up,gold);
    }
    if(directory)report(p,"已抄门牌",series(level(),s.out,"     "));
    else if(plus)report(p,"分隔键",series(level(),s.table,"     ")+(s.held<0?"":QString("          新页首键 %1 等待发布").arg(s.held)));
    else report(p,"查验进度",s.reported?QString("已确认门牌   %1").arg(s.out.back()):
                QString("%1       页内位置  %2       查验  %3 次").arg(s.item==0?"根页":"页 "+num(s.item)).arg(s.cursor+1).arg(s.work));
}

void Window::trieBoard(QPainter& p){
    const auto& t=sample();const auto& s=state;
    const auto& index=*s.addresses;
    const auto queries=t.words.mid(t.goal);
    int count=index.size();
    std::vector<Numbers> sons(count);int maxDepth=1;
    for(int i=0;i<count;i++){
        maxDepth=std::max(maxDepth,index.at(i).depth);
        for(int v:index.at(i).children)if(v>=0)sons[i].push_back(v);
    }
    int numLeaves=std::count_if(sons.begin(),sons.end(),[](const auto& a){return a.empty();});
    std::vector<V> points(count);
    int leaf=0;
    std::function<double(int)> place=[&](int id){
        double x=0;
        for(auto v:sons[id])x+=place(v);
        if(sons[id].empty())x=midX(leaf++,numLeaves,std::min(190.,755./numLeaves));
        else x/=sons[id].size();
        points[id]=V(x,222.+284.*index.at(id).depth/maxDepth);return x;
    };
    place(0);
    QString query=queries.value(s.item);
    std::set<int> trail{0};int pos=0;
    for(QChar c:query.left(s.border)){pos=index.child(pos,c);if(pos<0)break;trail.insert(pos);}
    auto onPath=[&](int id){return trail.count(id)>0;};
    auto under=[&](int id){
        for(int v=id;v>=0;v=index.at(v).parent)if(v==s.cursor)return true;
        return false;
    };
    for(int i=0;i<count;i++)for(int child:sons[i])
        line(p,points[i],points[child],onPath(child)?gold:faint,onPath(child)?5:3);
    for(int i=0;i<count;i++){
        auto at=points[i];bool terminal=index.at(i).terminal,active=i==s.cursor;
        bool matching=under(i)&&!query.isEmpty()&&s.border==query.size();
        C base=active?gold:terminal?jade:panel;
        if(terminal)dot(p,at,31,panel,matching?gold:teal,2);
        dot(p,at,25,base,onPath(i)?gold:terminal?teal:faint,3);
        txt(p,box(at.x(),at.y(),49,48),i?QString(index.at(i).letter):"根",i?26:19,active?ink:white,center,true,i?2:0);
    }
    tag(p,{67,198,166,39},jade,white,"双圈为完整地址");
    tag(p,{67,244,166,34},panel,gold,QString("当前分支  %1 户").arg(index.count(s.cursor)));
    tag(p,{704,198,161,39},s.cursor<0?brown:panel,s.cursor<0?cream:teal,s.cursor<0?"没有这条路径":QString("已读   %1 / %2").arg(s.border).arg(query.size()));
    track(p,{72,558,790,65});
    txt(p,{90,561,133,57},"查询队列",20,pale,left);
    for(int i=0;i<int(queries.size());i++)ticket(p,{274.+122*i,589},queries[i],s.item==i,s.item>i,110,41);
    report(p,"匹配户数",series(level(),s.out,"       "));
}
} // namespace post
