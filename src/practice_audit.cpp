#include "lessons.h"
#include <algorithm>
#include <iterator>
#include <numeric>
#include <queue>

namespace post::practice {
namespace {
using P=Puzzle;
std::pair<Numbers,Numbers> runs(const Numbers& input){
    std::priority_queue<int,Numbers,std::greater<int>> a,b;
    Numbers written,starts{0};
    size_t index=0;
    while(index<input.size()&&index<3)a.push(input[index++]);
    while(!a.empty()){
        int k=a.top();a.pop();written.push_back(k);
        if(index<input.size()){
            int next=input[index++];
            if(next<k)b.push(next);else a.push(next);
        }
        if(a.empty()&&!b.empty()){a.swap(b);starts.push_back(int(written.size()));}
    }
    return {written,starts};
}
Numbers finalParents(const Sample& t){
    Numbers group{0,1,2,3,4,5},parent=group;
    for(size_t i=0;i<t.a.size();++i){
        int a=group[t.a[i]-1],b=group[t.b[i]-1];
        if(a==b)continue;
        if(std::count(group.begin(),group.end(),a)>std::count(group.begin(),group.end(),b))std::swap(a,b);
        parent[a]=b;std::replace(group.begin(),group.end(),a,b);
    }
    return parent;
}
QString compact(const Level& l,const Numbers& n){
    return series(l,n,l.text()?"":"  ");
}
}
Numbers expected(const Level& l,const Sample& t){
    Numbers out;
    switch(l.puzzle){
    case P::Fold:
        for(int k:t.a){
            int n=0;for(int p=1;p<=k;p*=2)++n;
            out.push_back(n);
        }
        return out;
    case P::Runner:return {int(t.a.size()/2)+1};
    case P::MinStack:{
        Numbers weights;
        for(int k:t.a){
            if(k==0)weights.pop_back();else weights.push_back(k);
            out.push_back(weights.empty()?0:*std::min_element(weights.begin(),weights.end()));
        }
        return out;
    }
    case P::Cascade:{
        QString line;for(int c:t.a)if(c!='B')line+=QChar(c);
        while(line.contains("AC"))line.replace("AC","");
        for(auto x:line)out.push_back(x.unicode());
        return out;
    }
    case P::Huffman:return {optimalMerge(t.a)};
    case P::Weighted:return finalParents(t);
    case P::Partition:return {int(std::count_if(t.a.begin(),t.a.end(),[&](int k){return k<=t.a.back();}))};
    case P::Selection:return runs(t.a).first;
    case P::HashStride:{
        out.assign(7,-1);
        for(int k:t.a)for(int j=0;j<7;j++){
            int at=(k+j*(5-k%5))%7;
            if(out[at]<0){out[at]=k;break;}
        }
        return out;
    }
    case P::Postings:
        std::set_intersection(t.a.begin(),t.a.end(),t.b.begin(),t.b.end(),std::back_inserter(out));
        return out;
    case P::Fenwick:return {std::accumulate(t.a.begin(),t.a.begin()+t.b[2],t.b[0]<=t.b[2]?t.b[1]:0)};
    default:return {};
    }
}
QString audit(const Level& l,const Sample& t,const State& s){
    auto expect=expected(l,t);
    switch(l.puzzle){
    case P::Fold:case P::MinStack:
        if(!s.a.empty()||s.hand)return "尚有没处理完的来信。";
        if(l.puzzle==P::MinStack){
            for(int i=0;i<int(s.stack.size());++i)
                if(s.stack[i]!=*std::min_element(s.trail.begin(),s.trail.begin()+i+1))return "记录栈中有一层没有保存当时的最小重量。";
        }
        break;
    case P::Runner:
        if(!s.reported)return "最后还要报出慢指针的位置。";
        if(s.out!=expect)return "没有停在靠后的中间节点。检查两个指针每一轮各走几步。";
        break;
    case P::Cascade:
        if(!s.a.empty()||s.hand)return "电码没有全部处理完。";
        if(s.stack!=expect)return "从栈底往上读应该是 "+compact(l,expect)+"。";
        return {};
    case P::Huffman:{
        if(s.links.size()!=1||!s.stack.empty()||s.next.size()!=t.a.size()*2-1)return "叶子还没有全部连成一棵树。";
        int cost=0;
        for(int i=0;i<int(t.a.size());i++){
            for(int j=i;s.next[j]>=0;j=s.next[j])cost+=t.a[i];
        }
        if(cost!=expect[0])return QString("带权路径长度为 %1。换个合并顺序，还能省 %2。").arg(cost).arg(cost-expect[0]);
        return {};
    }
    case P::Weighted:
        if(s.item!=int(t.a.size()))return "还没有读完所有请求。";
        if(s.next!=expect)return "父指针不符合按规模合并的结果。相等时要让甲挂到乙。";
        return {};
    case P::Topo:{
        if(s.out.size()!=5)return "还有车没出发。请依次发出五班车。";
        for(int i=0;i<int(t.a.size());i++){
            if(std::find(s.out.begin(),s.out.end(),t.a[i])>=std::find(s.out.begin(),s.out.end(),t.b[i]))
                return QString("%1 必须在 %2 前出发。").arg(t.a[i]).arg(t.b[i]);
        }
        return {};
    }
    case P::Partition:{
        int k=expect[0]-1;
        if(!s.reported)return "还没有把末项基准换到分界处。";
        if(k!=s.lo||s.a[k]!=t.a.back())return QString("基准应落在第 %1 项。").arg(k+1);
        for(int i=0;i<int(t.a.size());++i){
            if((i<k&&s.a[i]>s.a[k])||(i>k&&s.a[i]<=s.a[k]))return QString("第 %1 项在分界线的另一侧。").arg(i+1);
        }
        return {};
    }
    case P::Selection:
        if(!s.a.empty()||std::count(s.table.begin(),s.table.end(),-1)!=3)return "内存或输入卷里还有剩余记录。";
        if(s.trail!=runs(t.a).second)return "换卷的时机不对。补项小于刚写出的记录才需要冻结。";
        break;
    case P::HashStride:
        if(!s.a.empty()||s.hand)return "还有没存进去的信。";
        if(s.table!=expect)return "柜号不对。冲突时按本封信的步长寻找第一个空位。";
        return {};
    case P::Postings:
        if(!s.a.empty()&&!s.b.empty())return "两张表都还有编号，请继续比较。";
        break;
    case P::Fenwick:{
        auto a=t.a;a[t.b[0]-1]+=t.b[1];
        for(int i=1;i<=int(a.size());i++){
            auto sum=std::accumulate(a.begin()+i-(i&-i),a.begin()+i,0);
            if(s.table[i]!=sum)return QString("树状数组第 %1 格应存 %2。检查改动传到了哪些格。").arg(i).arg(sum);
        }
        if(!s.reported)return "更新完还需报告指定站点的前缀和。";
        break;
    }
    default:return "暂时无法验收。";
    }
    if(s.out!=expect){
        size_t i=0;while(i<s.out.size()&&i<expect.size()&&s.out[i]==expect[i])++i;
        return i>=expect.size()?QString("多寄了第 %1 项。").arg(i+1):QString("第 %1 项应该是 %2。").arg(i+1).arg(expect[i]);
    }
    return {};
}
QString objective(const Level& l,const Sample& t){
    switch(l.puzzle){
    case P::Runner:return "偶数个节点取后一个中点";
    case P::Huffman:return QString("最短带权路径长   %1").arg(optimalMerge(t.a));
    case P::Weighted:return "小树挂大树    ·    同大甲挂乙";
    case P::Topo:return "五班车均按先后约束发出";
    case P::Partition:return QString("左段 ≤ %1    右段 > %1").arg(t.a.back());
    case P::Selection:return "三格内存   ·   置换选择";
    case P::HashStride:return "首址 mod 7    ·    步长 1 至 5";
    case P::Fenwick:return QString("第 %1 站 %2%3    查前 %4 站").arg(t.b[0]).arg(t.b[1]<0?"":"+").arg(t.b[1]).arg(t.b[2]);
    default:return "目标   "+compact(l,expected(l,t));
    }
}
} // namespace post::practice
