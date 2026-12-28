#include "lessons.h"
#include <numeric>
#include <algorithm>

namespace post::practice {
namespace {
using P=Puzzle;
using O=Op;
bool live(const State& s,int i){
    return i>=0&&i<int(s.table.size())&&s.table[i]>=0&&!s.tried.count(i);
}
}
int optionCount(const Level& l,const Sample& t){
    if(l.puzzle==P::Huffman)return std::max(1,int(t.a.size())*2-1);
    if(l.puzzle==P::Topo)return 5;
    return int(t.a.size());
}
void prepare(const Level& l,const Sample& t,State& s){
    int n=int(t.a.size());
    switch(l.puzzle){
    case P::Runner:s.cursor=0;break;
    case P::Huffman:
        s.table=t.a;s.next.assign(n,-1);
        for(int i=0;i<n;i++)s.links.insert(i);
        break;
    case P::Weighted:s.next={0,1,2,3,4,5};s.table.assign(6,1);break;
    case P::Topo:
        s.table.assign(5,0);for(int v:s.b)++s.table.at(v-1);
        break;
    case P::Partition:s.cursor=0;s.held=s.a.back();break;
    case P::Selection:
        s.table.assign(3,-1);s.trail={0};
        for(int k=0;k<std::min(3,n);++k){s.table[k]=s.a.front();s.a.erase(s.a.begin());}
        break;
    case P::HashStride:s.table.assign(7,-1);break;
    case P::Fenwick:
        // Linear construction by sending each complete partial sum to its parent.
        s.table.assign(n+1,0);
        for(int i=1;i<=n;i++){
            s.table[i]+=s.a[i-1];int parent=i+(i&-i);
            if(parent<=n)s.table[parent]+=s.table[i];
        }
        break;
    default:break;
    }
}

bool applyOp(const Level& l,const Sample& t,Card c,State& s){
    auto n=int(t.a.size());
    auto fail=[&](QString why){s.error=why;s.ended=true;};
    auto cond=[&](bool take){
        if(take){s.pc=c.arg;s.message=QString("跳到第 %1 行").arg(c.arg+1);}
        else s.message="条件不成立，继续";
    };
    auto weight=[&](){
        if(!s.hand||*s.hand<=0){fail("正数才是一只新包裹。");return false;}
        return true;
    };
    auto roots=[&](){
        if(s.cursor<0||s.neighbour<0||s.next[s.cursor]!=s.cursor||s.next[s.neighbour]!=s.neighbour){
            fail("先找出甲乙两边的根。");return false;
        }
        return true;
    };
    auto arc=[&](){
        for(int j=0;j<n;j++)if(!s.links.count(j)&&s.a[j]==s.cursor+1)return j;
        return -1;
    };
    auto both=[&](){
        if(!s.a.empty()&&!s.b.empty())return true;
        fail("至少一张表已经读完，先检查是否还有首项。");return false;
    };
    auto block=[&](){
        if(s.cursor>0&&s.cursor<=n)return true;
        fail("下标不在 1 到站数之间，请检查更新或查询的停止条件。");return false;
    };
    switch(c.op){
    case O::Half:
        if(!s.hand||*s.hand<=0)fail("这里没有可对折的正数。");
        else{*s.hand/=2;++s.work;s.message=QString("余下 %1").arg(*s.hand);}
        break;
    case O::Tally:
        if(!s.hand)fail("先收信再记数。");else ++s.counter;
        break;
    case O::SendTally:
        if(!s.hand||*s.hand!=0)fail("一封信要折到 0 才能交出计数。");
        else{s.out.push_back(s.counter);s.counter=0;s.hand.reset();}
        break;
    case O::FastNear:cond(s.item+1>=n);break;
    case O::FastOne:
        if(s.item>=n)fail("快指针已是空指针。");
        else{++s.item;++s.work;}
        break;
    case O::SlowOne:
        if(s.cursor>=n)fail("慢指针已是空指针。");
        else{++s.cursor;++s.work;}
        break;
    case O::SendMiddle:
        if(s.cursor>=n)fail("慢指针已经越过表尾。");
        else{s.out={s.cursor+1};s.reported=true;s.ended=true;}
        break;
    case O::IsMin:
        if(s.stack.empty())fail("空栈没有可比较的最小值。");
        else if(weight())cond(*s.hand<s.stack.back());
        break;
    case O::KeepMin:case O::NewMin:
        if(weight()){
            if(c.op==O::KeepMin&&s.stack.empty()){fail("记录栈还是空的。");break;}
            int val=c.op==O::NewMin?*s.hand:s.stack.back();
            s.stack.push_back(val);s.trail.push_back(*s.hand);s.hand.reset();
            s.peak=std::max(s.peak,int(s.stack.size()));
        }
        break;
    case O::RemoveTop:
        if(!s.hand||*s.hand!=0)fail("收到了 0 才弹出一层。");
        else if(s.stack.empty())fail("两只栈已经空了。");
        else{s.stack.pop_back();s.trail.pop_back();s.hand.reset();}
        break;
    case O::SendMin:
        if(s.hand)fail("先处理完手里的操作，再报告最小值。");
        else if(s.out.size()+1!=t.a.size()-s.a.size())fail("每次操作后恰好报告一次。");
        else s.out.push_back(s.stack.empty()?0:s.stack.back());
        break;
    case O::IsB:case O::IsC:
        if(!s.hand)fail("还没拿到电码。");else cond(*s.hand==(c.op==O::IsB?'B':'C'));
        break;
    case O::AboveA:cond(!s.stack.empty()&&s.stack.back()=='A');break;
    case O::WipePair:
        if(s.stack.empty()||s.stack.back()!='A'||s.hand!='C')fail("只能擦去栈顶的 A 和手中的 C。");
        else{s.stack.pop_back();s.hand.reset();}
        break;
    case O::Drop:
        if(l.puzzle!=P::Cascade)return false;
        if(s.hand!='B')fail("只能单独丢弃 B。");else s.hand.reset();
        break;
    case O::LightTree:case O::ChooseTree:{
        if(s.stack.size()>=2){fail("先把选中的两棵树合成一棵。");break;}
        int id=c.arg;
        if(c.op==O::LightTree){
            if(s.links.size()==1&&s.stack.empty()){s.ended=true;s.message="已连成一棵树";break;}
            id=-1;for(int j:s.links)if(id<0||s.table[j]<s.table[id])id=j;
        }
        if(!s.links.erase(id))fail("这个编号不是一棵可选的独立子树。");
        else{s.stack.push_back(id);s.cursor=id;}
        break;
    }
    case O::Bind:{
        if(s.stack.size()!=2){fail("先选择两棵独立子树。");break;}
        int a=s.stack[0],b=s.stack[1],k=int(s.table.size());
        s.next[a]=s.next[b]=k;s.next.push_back(-1);s.links.insert(k);
        s.table.push_back(s.table[a]+s.table[b]);
        s.counter+=s.table.back();s.stack.clear();s.cursor=k;++s.work;break;
    }
    case O::Duo:
        if(s.item>=n){s.ended=true;break;}
        s.cursor=s.a[s.item]-1;s.neighbour=s.b[s.item]-1;++s.item;
        break;
    case O::UpA:case O::UpB:{
        int& k=c.op==O::UpA?s.cursor:s.neighbour;
        if(k<0)fail("先取一对站。");else while(s.next[k]!=k)k=s.next[k];
        break;
    }
    case O::Together:if(roots())cond(s.cursor==s.neighbour);break;
    case O::Heavier:if(roots())cond(s.table[s.cursor]>s.table[s.neighbour]);break;
    case O::MountA:case O::MountB:{
        if(!roots())break;
        if(s.cursor==s.neighbour){fail("甲乙已经在同一个集合，不用合并。");break;}
        int a=s.cursor,b=s.neighbour;if(c.op==O::MountB)std::swap(a,b);
        s.next[a]=b;s.table[b]+=s.table[a];s.table[a]=0;++s.work;
        break;
    }
    case O::Ready:case O::Assign:{
        if(s.reported&&arc()>=0){fail("本站还有出边未移除。");break;}
        s.reported=false;s.chosen=-1;
        int k=c.arg;
        if(c.op==O::Ready){
            k=-1;
            for(int j=0;j<5;j++)if(!s.tried.count(j)&&!s.table[j]){k=j;break;}
            if(k<0&&s.tried.size()==5){s.ended=true;s.message="全部发车";break;}
        }
        if(k<0||k>=5||s.tried.count(k))fail("这班车不存在或已经出发。");
        else s.cursor=k;
        break;
    }
    case O::Dispatch:
        if(s.cursor<0||s.tried.count(s.cursor))fail("先选择还没开的一班车。");
        else if(s.table[s.cursor])fail("这班车还有前置任务未完成。");
        else{s.tried.insert(s.cursor);s.out.push_back(s.cursor+1);s.reported=true;}
        break;
    case O::Arcs:
        if(!s.reported)fail("先让当前车站发车。");
        else{s.chosen=arc();cond(s.chosen<0);}
        break;
    case O::Reduce:
        if(s.chosen<0||s.links.count(s.chosen))fail("没有可移除的出边。");
        else{s.links.insert(s.chosen);--s.table[s.b[s.chosen]-1];s.chosen=-1;++s.work;}
        break;
case O::AtPivot:cond(s.cursor==n-1);break;
    case O::AtMost:
        if(s.cursor>=n-1)fail("最后一项是基准，不需要再比较。");
        else cond(s.a[s.cursor]<=s.held);
        break;
    case O::Exchange:
        if(s.reported)fail("基准已经归位。");
        else{
            std::swap(s.a[s.cursor],s.a[s.lo]);++s.work;
            if(s.cursor==n-1)s.reported=true;
        }
        break;
    case O::ShiftCut:
        if(s.lo>=n-1||s.lo>s.cursor||s.reported)fail("分界线不能越过已扫描的部分。");
        else ++s.lo;
        break;
    case O::Scan:
        if(s.cursor>=n-1)fail("游标不能越过基准。");
        else ++s.cursor;
        break;
    case O::Dry:cond(std::count(s.table.begin(),s.table.end(),-1)==3);break;
    case O::Frozen:cond(!live(s,0)&&!live(s,1)&&!live(s,2));break;
    case O::LightItem:
        s.cursor=-1;
        for(int i=0;i<3;i++)if(live(s,i)&&(s.cursor<0||s.table[i]<s.table[s.cursor]))s.cursor=i;
        if(s.cursor<0)fail("没有可以写出的项。检查是否需要换卷或结束。");
        else s.reported=false;
        break;
    case O::PutItem:
        if(!live(s,s.cursor)||s.reported)fail("先挑出最小的活项。");
        else{
            s.out.push_back(s.held=s.table[s.cursor]);s.reported=true;
            s.table[s.cursor]=s.a.empty()?-1:s.a.front();
            if(!s.a.empty())s.a.erase(s.a.begin());
        }
        break;
    case O::OutOfOrder:
        if(!s.reported||s.cursor<0)fail("先写出并补入一项。");
        else cond(s.table[s.cursor]>=0&&s.table[s.cursor]<s.held);
        break;
    case O::Freeze:
        if(!s.reported||!live(s,s.cursor))fail("还没有要封存的新记录。");
        else s.tried.insert(s.cursor);
        break;
    case O::Thaw:
        if(s.tried.empty()||live(s,0)||live(s,1)||live(s,2))fail("仍有可用项，或者已经全部写完。");
        else{s.tried.clear();s.cursor=-1;s.held=-1;s.reported=false;s.trail.push_back(int(s.out.size()));++s.work;}
        break;
    case O::Stride:
        if(!s.hand)fail("先收信再计算步长。");else s.held=5-*s.hand%5;
        break;
    case O::SkipBy:
        if(!s.hand||s.cursor<0||s.held<1)fail("先收信并计算起点和步长。");
        else{s.cursor=(s.cursor+s.held)%7;++s.work;}
        break;
    case O::Deposit:
        if(l.puzzle==P::HashStride)s.held=-1;
        return false;
    case O::AnyEnd:cond(s.a.empty()||s.b.empty());break;
    case O::SameHead:if(both())cond(s.a.front()==s.b.front());break;
    case O::LeftFirst:if(both())cond(s.a.front()<s.b.front());break;
    case O::SkipA:case O::SkipB:{
        auto &row=c.op==O::SkipA?s.a:s.b;
        if(row.empty())fail("这张表已经读完了。");else{row.erase(row.begin());++s.work;}
        break;
    }
    case O::LogA:
        if(s.a.empty())fail("甲表上没有可记录的编号。");else s.out.push_back(s.a.front());
        break;
    case O::UpdateHere:s.cursor=s.b[0];break;
    case O::Beyond:cond(s.cursor>n);break;
    case O::ChangeBlock:if(block()){s.table[s.cursor]+=s.b[1];++s.work;}break;
    case O::BitUp:if(block())s.cursor+=s.cursor&-s.cursor;break;
    case O::QueryHere:s.cursor=s.b[2];s.counter=0;break;
    case O::Reached:cond(s.cursor==0);break;
    case O::AddBlock:if(block()){s.counter+=s.table[s.cursor];++s.work;}break;
    case O::BitDown:if(block())s.cursor-=s.cursor&-s.cursor;break;
    case O::SendSum:s.out.push_back(s.counter);s.reported=true;s.ended=true;break;
    default:return false;
    }
    return true;
}
} // namespace post::practice
