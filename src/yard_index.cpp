#include "yard_detail.h"
#include "inspection.h"
#include <algorithm>
#include <set>

namespace post::yard {
using T=Tool;
bool validPages(const std::vector<Numbers>& pages){
    if(pages.empty()||pages.size()>5)return false;
    int last=-1;
    for(auto& page:pages){
        if(page.size()>pageSize||(pages.size()>1&&page.size()<2))return false;
        for(int x:page){if(x<=last||x>99)return false;last=x;}
    }
    return true;
}
namespace detail {
namespace {
// The displayed B+ tree has exactly one index level. Rebuilding its separator
// vector after a write is a bounded pass over at most five leaves.
void reindex(Board& s){
    s.values.clear();for(size_t i=1;i<s.leaves.size();++i)s.values.push_back(s.leaves[i].front());
}
int locate(const Board& s,int key){
    return int(std::upper_bound(s.values.begin(),s.values.end(),key)-s.values.begin());
}
QString rebalance(Board& s,int page){
    auto& leaves=s.leaves;
    if(leaves.size()==1||leaves[page].size()>=2)return "叶页仍有足够门牌。";
    auto& current=leaves[page];
    if(page>0&&leaves[page-1].size()>2){
        auto& left=leaves[page-1];
        current.insert(current.begin(),left.back());left.pop_back();return "从左页借一项，更新分隔键。";
    }
    if(page+1<int(leaves.size())&&leaves[page+1].size()>2){
        auto& right=leaves[page+1];
        current.push_back(right.front());right.erase(right.begin());return "从右页借一项，更新分隔键。";
    }
    int left=std::max(0,page-1);
    auto& a=leaves[left];auto& b=leaves[left+1];
    a.insert(a.end(),b.begin(),b.end());leaves.erase(leaves.begin()+left+1);
    return "相邻两页已合并，撤掉一枚分隔键。";
}
}
QString archive(Board& s,Operation m){
    s.hits.clear();
    auto& leaves=s.leaves;
    if(m.tool==T::Range){
        if(m.at<0)return "点击一个已有门牌作为起点，再拨另一端的号码。";
        int lo=std::min(m.value,m.at),hi=std::max(m.value,m.at);
        for(int i=locate(s,lo);i<int(leaves.size());++i){
            s.path.push_back(i);
            for(int key:leaves[i])if(key>=lo&&key<=hi)s.hits.push_back(key);
            if(i==int(leaves.size())-1||s.values[i]>hi)break;
        }
        s.status=QString("查找 [%1, %2]，经过 %3 个叶页，找到 %4 项。").arg(lo).arg(hi).arg(s.path.size()).arg(s.hits.size());
        return {};
    }
    int key=m.value,page=locate(s,key);auto& leaf=leaves[page];
    auto it=std::lower_bound(leaf.begin(),leaf.end(),key);
    bool found=it!=leaf.end()&&*it==key;
    if(m.tool==T::Store){
        if(found)return "该门牌已经登记。";
        leaf.insert(it,key);s.hits.push_back(key);
        if(leaf.size()>pageSize){
            if(leaves.size()>=5)return "本桌最多五个叶页。请先删去一些门牌。";
            Numbers extra(leaf.begin()+2,leaf.end());leaf.resize(2);
            leaves.insert(leaves.begin()+page+1,extra);
            s.status=QString("叶页溢出并平分。把新右页的首键 %1 复制到根页。").arg(extra.front());
        }else s.status=QString("门牌 %1 已插入第 %2 页。").arg(key).arg(page+1);
    }else if(m.tool==T::Discard){
        if(!found)return "找不到这个门牌。";
        leaf.erase(it);s.status=QString("删去 %1。").arg(key)+rebalance(s,page);
    }else{
        if(found)s.hits.push_back(key);
        s.status=QString("查到第 %1 页，").arg(page+1)+(found?"找到该门牌。":"没有这个门牌。");
    }
    if(!validPages(leaves))return "页内次序或容量异常，已保留原件。";
    reindex(s);s.path.push_back(locate(s,key));return {};
}
namespace {
constexpr int removed=-2;
int locateSlot(Board& s,int key,bool insert){
    int step=s.stride?5-key%5:1,open=-1;
    for(int p=0;p<7;p++){
        int i=(key%7+step*p)%7;s.path.push_back(i);
        if(s.values[i]==key)return i;
        if(open<0&&s.values[i]<0)open=i;
        if(s.values[i]==-1)break;
    }
    return insert?open:-1;
}
}
QString locker(Board& s,Operation m){
    int key=m.value;
    if(m.tool==T::Stride){
        s.stride=!s.stride;s.values.assign(7,-1);
        int cost=0;
        for(int x:s.pattern){
            s.path.clear();int pos=locateSlot(s,x,true);s.values.at(pos)=x;cost+=int(s.path.size());
        }
        s.path.clear();s.comparisons=cost;
        s.status=QString("按原插入顺序重装 %1 件，共探测 %2 次。").arg(s.pattern.size()).arg(cost);return {};
    }
    s.path.clear();
    int i=locateSlot(s,key,m.tool==T::Store);
    s.comparisons=int(s.path.size());
    if(m.tool==T::Store){
        if(i<0)return "七格已满。可以删除旧编号再试。";
        if(s.values[i]==key)return "这个编号已经有柜子了。";
        s.values[i]=key;s.pattern.push_back(key);
        s.status=QString("探测 %1 次，存入柜 %2。").arg(s.path.size()).arg(i);
    }else if(m.tool==T::Discard){
        if(i<0)return "没有找到这个编号。";
        s.values[i]=removed;s.pattern.erase(std::find(s.pattern.begin(),s.pattern.end(),key));
        s.status="已保留删除标记。后来的查找仍可以继续探测。";
    }else s.status=QString("探测 %1 次，").arg(s.path.size())+(i<0?"没有这个编号。":QString("在柜 %1 找到。").arg(i));
    return {};
}
QString lanterns(Board& s,Operation m){
    int key=m.value;auto& t=s.tree;bool exists=t.nodes.count(key);
    if(m.tool==T::Scan){
        TreeInspection report(t);
        s.status=QString("从根到空叶共 %1 条路径，最少 %2 个黑点，最多 %3 个。").arg(report.paths.size())
            .arg(report.paths[report.shortest].black).arg(report.paths[report.longest].black);
        s.path=report.paths[report.shortest].keys;
        return {};
    }
    if(m.tool==T::Find||m.tool==T::AddNode){
        int* edge=&t.root;
        while(*edge>=0){
            s.path.push_back(*edge);
            if(*edge==key)break;
            auto& node=t.nodes.at(*edge);
            edge=key<*edge?&node.left:&node.right;
        }
        if(m.tool==T::Find){
            s.status=QString("比较 %1 次，").arg(s.path.size())+(exists?"找到了这盏灯。":"搜索在空叶结束。");return {};
        }
        if(exists)return "树上已有该编号。";
        if(t.nodes.size()>=15)return "这棵树最多挂 15 盏灯。";
        bool red=t.root>=0;*edge=key;
        t.nodes.emplace(key,Node{-1,-1,red});s.path.push_back(key);
        s.status=red?"新灯初始为红。看一看它与父节点的颜色。":"已经挂好黑色根灯。";
        return {};
    }
    if(!exists)return "请点选树上的节点，或拨到一个已有编号。";
    if(m.tool==T::DeleteNode){
        t.erase(key);s.status=QString("已摘下 %1，其他键保持原次序。").arg(key);
    }else if(m.tool==T::Paint){
        auto& node=t.nodes.at(key);node.red=!node.red;
        s.status=QString("%1 号灯已换为").arg(key)+(node.red?"红色。":"黑色。");s.path={key};
    }else{
        bool left=m.tool==T::RotateLeft;int top=t.rotate(key,left);
        if(top<0)return left?"左旋需要一个右孩子。":"右旋需要一个左孩子。";
        s.path={top,key};s.status=QString("%1 成为局部根。中序次序不变。").arg(top);
    }
    return {};
}
} // namespace detail
} // namespace post::yard
