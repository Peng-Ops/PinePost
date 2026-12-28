#include "yard_detail.h"
#include <algorithm>
#include <array>

namespace post::yard {
using K=Kind;
using T=Tool;
Board blank(Kind k){
    Board s;
    if(k==K::Hash)s.values.assign(7,-1);
    if(k==K::Archive)s.leaves.emplace_back();
    return s;
}
namespace {
void restart(Board& b){
    b.matched=b.cursor=b.comparisons=0;b.hits.clear();
    auto& p=b.pattern;b.pi.assign(p.size(),0);
    for(int i=1;i<int(p.size());i++){
        int j=b.pi[i-1];
        while(j>0&&p[j]!=p[i])j=b.pi[j-1];
        if(p[i]==p[j])++j;
        b.pi[i]=j;
    }
}
void demo(K k,Board& s){
    s=blank(k);
    switch(k){
    case K::Stack:s.values={8,5,3,1};break;
    case K::Queue:s.values={7,2,4,9,5};break;
    case K::Chain:s.chain={1,2,3,4,5};s.values.assign(s.chain.begin(),s.chain.end());break;
    case K::Heap:s.values={5,8,2,7,4,3,6};break;
    case K::Telegraph:s.values={0,1,0,1,0,1,0};s.pattern={0,1,0};restart(s);break;
    case K::Tree:s.tree={10,{{10,{5,15}},{5,{}},{15,{-1,18}},{18,{-1,-1,true}}}};break;
    case K::Hash:
        for(int v:{0,7,14,21,28})detail::locker(s,{T::Store,v});
        s.path.clear();break;
    case K::Rail:s.graph={{0,1,2},{0,2,4},{1,2,1},{1,3,5},{2,3,3},{2,4,4},{3,4,3}};break;
    case K::Archive:s.leaves={{2,4,6},{10,15,20}};break;
    default:break;
    }
    s.status="已装入示例。"+station(k).hint;
}
QString telegraph(Board& s,Operation op){
    auto& input=s.values;auto& pattern=s.pattern;
    if(op.tool==T::Text||op.tool==T::Pattern||op.tool==T::EraseText||op.tool==T::ErasePattern){
        bool top=op.tool==T::Text||op.tool==T::EraseText;
        auto& target=top?input:pattern;
        if(op.tool==T::Text||op.tool==T::Pattern){
            if(target.size()>=(top?10u:7u))return top?"一段电报最多 10 个字母。":"一段呼号最多 7 个字母。";
            target.push_back(op.value);
        }else{
            if(target.empty())return "这一行已经空了。";
            target.pop_back();
        }
        restart(s);s.status="已更新电码。按「比较一次」观察游标移动，或匹配到底。";return {};
    }
    if(op.tool==T::Restart){restart(s);s.status="游标回到开头，比较次数已清零。";return {};}
    if(input.empty()||pattern.empty())return "先给电报和呼号各加一段字母。";
    if(s.cursor>=int(input.size()))return "已经读完。点「重置游标」再试一次。";
    do{
        ++s.comparisons;
        if(input[s.cursor]==pattern[s.matched]){
            ++s.cursor;++s.matched;
            if(s.matched==int(pattern.size())){
                int found=s.cursor-s.matched+1;s.hits.push_back(found);
                s.matched=s.pi.back();
                s.status=QString("命中起点 %1，沿前缀表回到 j = %2，保留重叠。").arg(found).arg(s.matched);
            }else s.status=QString("字母相同，已匹配 %1 个。").arg(s.matched);
        }else if(s.matched){
            int prev=s.matched;s.matched=s.pi[prev-1];
            s.status=QString("失配。电报不动，j 从 %1 回退到 %2。").arg(prev).arg(s.matched);
        }else{++s.cursor;s.status="失配且没有可用前缀，移到下一个字母。";}
    }while(op.tool==T::Run&&s.cursor<int(input.size()));
    if(s.cursor==int(input.size()))s.status=QString("读完电报，共比较 %1 次，命中 %2 次。").arg(s.comparisons).arg(s.hits.size());
    return {};
}
QString heap(Board& s,Operation op){
    auto& a=s.values;
    if(a.empty())return "吊架上还没有邮袋。";
    auto pos=op.at;
    auto swap=[&](int i,int j){
        std::swap(a[i],a[j]);s.path.push_back(i);s.path.push_back(j);
    };
    auto sink=[&](int i){
        int n=int(a.size());
        while(2*i+1<n){
            int j=2*i+1;
            if(j+1<n&&a[j+1]>a[j])++j;
            if(a[i]>=a[j])break;
            swap(i,j);i=j;
        }
    };
    if(op.tool==T::Build){
        for(int i=int(a.size())/2-1;i>=0;--i)sink(i);
    }else if(op.tool==T::PopMax){
        if(!std::is_heap(a.begin(),a.end()))return "先整理出大根堆，确保最重的邮袋在顶部。";
        int max=a.front();a.front()=a.back();a.pop_back();sink(0);
        s.status=QString("取出最大件 %1，已让末件补位并下沉。").arg(max);return {};
    }else{
        if(pos<0||pos>=int(a.size()))return "先点选要调整的邮袋。";
        if(op.tool==T::SwapUp){
            if(pos==0)return "堆顶没有父节点。";
            swap(pos,(pos-1)/2);
        }
        if(op.tool==T::Lift){
            while(pos>0&&a[pos]>a[(pos-1)/2]){swap(pos,(pos-1)/2);pos=(pos-1)/2;}
        }
        if(op.tool==T::Sink)sink(pos);
    }
    s.status=QString("交换 %1 次。").arg(s.path.size()/2)+(std::is_heap(a.begin(),a.end())?"已满足大根堆性质。":"还有孩子重于父节点。");
    return {};
}
QString shunt(Board& s,Operation op){
    auto& cars=s.chain;
    const int n=int(s.values.size()),at=op.at;
    if(op.tool==T::Put||op.tool==T::InsertAfter){
        if(n>=8)return "最多八节车厢。请先摘下一节。";
        if(std::find(cars.begin(),cars.end(),op.value)!=cars.end())return "车号重复，请换个编号。";
        if(op.tool==T::InsertAfter&&(at<0||at>=n))return "请点选前一节车厢。";
        int i=op.tool==T::Put?n:at+1;
        cars.insert_after(std::next(cars.before_begin(),i),op.value);
        s.path={i};
        s.status=QString("%1 号车厢接在第 %2 位。").arg(op.value).arg(i+1);
    }else if(!n)return "车场是空的，请先挂一节车厢。";
    else if(op.tool==T::Reverse){
        cars.reverse();s.status="所有后继都已反转，尾车成为头车。";
    }else{
        if(at<0||at>=n)return "先点一节车厢。";
        auto prev=std::next(cars.before_begin(),at);int id=*std::next(prev);
        if(op.tool==T::MoveFirst){
            if(at)cars.splice_after(cars.before_begin(),cars,prev);
            s.path={0};s.status=QString("已将 %1 号车厢调到最前。").arg(id);
        }else{
            cars.erase_after(prev);s.status=QString("已摘下 %1 号，前后车厢重新接好。").arg(id);
        }
    }
    s.values.assign(cars.begin(),cars.end());
    return {};
}
QString line(Kind k,Board& s,Operation op){
    auto& a=s.values;
    const int n=int(a.size());
    if(op.tool==T::Put||op.tool==T::Duplicate){
        if(n>=8)return "最多容纳 8 件。可以先取走一件。";
        if(op.tool==T::Duplicate&&a.empty())return "栈为空，无法复制。";
        int item=op.tool==T::Duplicate?a.back():op.value;
        a.push_back(item);s.path={n};
        s.status=QString("放入 %1，现有 %2 件。").arg(item).arg(a.size());
        return {};
    }
    if(k==K::Heap)return heap(s,op);
    if(a.empty())return "这里还是空的，请先放入一件。";
    if(op.tool==T::Turn){
        if(n<2)return "需要两件包裹才能交换。";
        std::swap(a[n-1],a[n-2]);s.path={n-1,n-2};s.status="最上面的两件已交换。";
    }else if(op.tool==T::Shuffle){
        std::rotate(a.begin(),a.begin()+1,a.end());s.path={n-1};s.status=QString("队首已转到队尾。现在排第一的是 %1。").arg(a.front());
    }else{
        int i=k==K::Stack?n-1:0;
        s.status=QString(k==K::Stack?"栈顶为 %1":"队首为 %1").arg(a[i]);
        if(op.tool==T::Take){a.erase(a.begin()+i);s.status+=QString("，取出后还剩 %1 件。").arg(a.size());}
        else{s.path={i};s.status+="，没有取走。";}
    }
    return {};
}
QString operate(K k,Board& s,Operation op){
    s.path.clear();s.lit.clear();s.status.clear();
    if(op.tool==T::Clear){s=blank(k);s.status="已清空现场。可以撤销这一步。";return {};}
    if(op.tool==T::Demo){demo(k,s);return {};}
    switch(k){
    case K::Chain:return shunt(s,op);
    case K::Telegraph:return telegraph(s,op);
    case K::Hash:return detail::locker(s,op);
    case K::Rail:return detail::network(s,op);
    case K::Tree:return detail::lanterns(s,op);
    case K::Archive:return detail::archive(s,op);
    default:return line(k,s,op);
    }
}
}
QString apply(Kind k,Operation op,Board& s){
    if(int(k)<0||int(k)>=count||!allowed(k,op.tool))return "当前结构没有这个操作。";
    if(op.value<0||op.value>(k==K::Telegraph?25:99)||op.at< -1||op.at>99||op.to< -1||op.to>99)return "参数超出范围。";
    Board next=s;
    auto error=operate(k,next,op);
    if(error.isEmpty())s=std::move(next);
    return error;
}
} // namespace post::yard
