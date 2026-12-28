#include "lessons.h"
#include <algorithm>
#include <array>
#include <functional>
#include <numeric>
#include <queue>

namespace post {
using P=Puzzle;
int workScore(const Level& l,const State& s){
    switch(l.puzzle){
    case P::MinStack:case P::Cascade:
    case P::Pairs:case P::Weave:case P::Brackets:case P::Preorder:
    case P::Postorder:case P::ForestWalk:return s.peak;
    default:return s.work;
    }
}
QString metric(const Level& l){
    if(l.extended())return practice::metric(l.puzzle);
    if(l.rb()||l.puzzle==P::AVL||l.puzzle==P::Splay)return "旋转";
    switch(l.puzzle){
    case P::Pairs:case P::Brackets:case P::Preorder:case P::Postorder:
    case P::ForestWalk:return "栈峰值";
    case P::Weave:return "队列峰值";
    case P::Prefix:case P::Match:return "比较";
    case P::Districts:return "合并";
    case P::Compress:return "改写";
    case P::Breadth:return "出队";
    case P::Shortest:return "更新";
    case P::Kruskal:case P::Routes:return "铺撤";
    case P::Sort:return "处理";
    case P::InsertSort:case P::Heap:return "交换";
    case P::Runs:return "写盘量";
    case P::Hash:return "探测";
    case P::Lower:case P::Search:case P::BTree:return "查验";
    case P::BPlus:return "写叶页";
    case P::Trie:return "读字母";
    default:return "执行步数";
    }
}
QStringList trieNodes(const Sample& t){
    QStringList nodes{QString()};
    for(int k=0;k<t.goal;k++)for(int len=1;len<=t.words[k].size();len++){
        auto prefix=t.words[k].left(len);if(!nodes.contains(prefix))nodes.push_back(prefix);
    }
    std::sort(nodes.begin(),nodes.end(),[](const QString& a,const QString& b){
        return a.size()==b.size()?a<b:a.size()<b.size();
    });
    return nodes;
}
Numbers traversal(const Tree& tree,Puzzle puzzle){
    Numbers result;
    std::function<void(int)> go=[&](int k){
        if(k<0)return;
        auto& n=tree.nodes.at(k);
        if(puzzle==P::Preorder||puzzle==P::ForestWalk)result.push_back(k);
        go(n.left);
        if(puzzle==P::Inorder)result.push_back(k);
        go(n.right);
        if(puzzle==P::Postorder)result.push_back(k);
    };
    go(tree.root);return result;
}
int heightOf(const Tree& tree,int id){
    if(id<0)return 0;
    auto &n=tree.nodes.at(id);
    return 1+std::max(heightOf(tree,n.left),heightOf(tree,n.right));
}
QString avlAudit(const Tree& tree,const std::set<int>& expected){
    if(tree.ordered()!=Numbers(expected.begin(),expected.end()))return "键的数量或搜索树顺序不对。";
    for(auto& [key,n]:tree.nodes){
        int diff=heightOf(tree,n.left)-heightOf(tree,n.right);
        if(std::abs(diff)>1)return QString("%1 的左右高度差为 %2，允许范围是 −1 到 1。").arg(key).arg(diff);
    }
    return {};
}
Numbers sortedNeighbours(const Graph& g,int u){
    Numbers ids;
    for(int i=0;i<int(g.size());i++)if(g[i].a==u||g[i].b==u)ids.push_back(i);
    std::sort(ids.begin(),ids.end(),[&](int i,int j){return g[i].a+g[i].b<g[j].a+g[j].b;});
    return ids;
}
Numbers bfsOrder(const Graph& graph){
    // Use an adjacency matrix, independent of the machine's edge iterator.
    bool roads[towns][towns]={};for(auto& e:graph)roads[e.a][e.b]=roads[e.b][e.a]=true;
    Numbers order{0};
    for(size_t i=0;i<order.size();i++)
        for(int v=0;v<towns;v++)if(roads[order[i]][v]&&std::find(order.begin(),order.end(),v)==order.end())order.push_back(v);
    return order;
}
Numbers distances(const Graph& graph){
    int d[towns][towns];
    for(int u=0;u<towns;u++)for(int v=0;v<towns;v++)d[u][v]=u==v?0:infinity;
    for(auto& e:graph)d[e.a][e.b]=d[e.b][e.a]=std::min(d[e.a][e.b],e.w);
    for(int k=0;k<towns;k++)for(int i=0;i<towns;i++)for(int j=0;j<towns;j++)
        d[i][j]=std::min(d[i][j],d[i][k]+d[k][j]);
    return Numbers(d[0],d[0]+towns);
}
int optimalMerge(Numbers runs){
    // Exhaustive subset DP instead of copying the greedy instruction sequence.
    int n=int(runs.size());
    if(n>12)return -1;
    Numbers sums(1<<n),cost(1<<n);
    for(int set=1;set<(1<<n);set++){
        for(int j=0;j<n;j++)if(set&(1<<j))sums[set]+=runs[j];
        if(!(set&(set-1)))continue;
        int best=infinity*10;
        for(int a=(set-1)&set;a;a=(a-1)&set)best=std::min(best,cost[a]+cost[set^a]);
        cost[set]=best+sums[set];
    }
    return cost.back();
}
Numbers expectedAdvanced(const Level& l,const Sample& t){
    Numbers a=t.a;
    switch(l.puzzle){
    case P::NoZero:a.erase(std::remove(a.begin(),a.end(),0),a.end());return a;
    case P::Total:return {std::accumulate(a.begin(),a.end(),0)};
    case P::Splice:return t.b;
    case P::ReverseLinks:std::reverse(a.begin(),a.end());return a;
    case P::Weave:std::stable_partition(a.begin(),a.end(),[](int v){return v%2==0;});return a;
    case P::Brackets:{
        int depth=0;for(int v:a){depth+=(v=='('?1:-1);if(depth<0)return {0};}
        return {depth==0?1:0};
    }
    case P::Prefix:{
        // Direct prefix/suffix comparison is affordable on a telegram.
        Numbers pi(a.size());
        for(size_t length=2;length<=a.size();length++)for(size_t j=1;j<length;j++)
            if(std::equal(a.begin(),a.begin()+j,a.begin()+length-j))pi[length-1]=int(j);
        return pi;
    }
    case P::Match:{
        Numbers positions;
        for(size_t i=0;i+t.b.size()<=a.size();i++)if(std::equal(t.b.begin(),t.b.end(),a.begin()+i))positions.push_back(int(i)+1);
        return positions;
    }
    case P::Preorder:case P::Postorder:case P::ForestWalk:return traversal(t.tree,l.puzzle);
    case P::Compress:{
        int root=t.goal;
        while(a[root]!=root)root=a[root];
        for(int k=t.goal;k!=root;k=t.a[k])a[k]=root;
        return a;
    }
    case P::Breadth:return bfsOrder(t.graph);
    case P::Shortest:return distances(t.graph);
    case P::Runs:return {optimalMerge(a)};
    case P::Lower:return {1+int(std::lower_bound(a.begin(),a.end(),t.goal)-a.begin())};
    case P::Hash:{
        Numbers slotsMap(7,-1);
        for(int v:a)for(int k=0;k<7;k++){
            int at=((v%7+7)%7+k)%7;
            if(slotsMap[at]==-1){slotsMap[at]=v;break;}
        }
        return slotsMap;
    }
    case P::BTree:return {t.goal};
    case P::BPlus:a.insert(a.end(),t.b.begin(),t.b.end());a.push_back(t.goal);std::sort(a.begin(),a.end());return a;
    case P::Trie:{
        Numbers out;auto words=t.words.mid(0,t.goal);words.sort();
        for(auto& prefix:t.words.mid(t.goal)){
            auto it=std::lower_bound(words.begin(),words.end(),prefix);
            auto last=std::lower_bound(words.begin(),words.end(),prefix+"[");
            out.push_back(int(last-it));
        }
        return out;
    }
    default:return a;
    }
}
std::optional<QString> auditAdvanced(const Level& l,const Sample& t,const State& s){
    const QString ok;
    switch(l.puzzle){
    case P::Splice:{
        if(s.held!=-1)return "还有一节车厢在夹子上。";
        int p=0;
        for(int v:t.b){
            if(s.next.at(p)!=v)return QString("第 %1 节后面应该接 %2 号车厢。").arg(p).arg(v);
            p=v;
        }
        return s.next.at(p)==-1?ok:QString("最后一节应指向空。");
    }
    case P::ReverseLinks:{
        if(s.cursor!=-1)return "尚未走到原来的表尾，C 应为空。";
        int k=s.prev;
        for(int i=int(t.a.size())-1;i>=0;--i){
            if(k!=i)return "从 P 沿箭头不能逆序走完整条链。请检查更新指针的顺序。";
            k=s.next.at(k);
        }
        return k==-1?ok:QString("反转后形成了环。");
    }
    case P::Brackets:
        if(!s.reported)return "请在整串判断完后盖合格章或退件章。";
        if(goal(l,t)!=s.out)return s.out.front()?QString("这串括号无法正确配对，应当退件。"):QString("括号全部配对，不应退件。");
        return ok;
    case P::Prefix:case P::Match:
        if(s.cursor<int(t.a.size()))return "电报还没有读完。";
        break;
    case P::Preorder:case P::Postorder:case P::ForestWalk:
        if(!s.stack.empty())return "还没有从所有的分支返回。";
        break;
    case P::Compress:
        if(s.next!=goal(l,t))return "从起点到根的每个节点都要直连根，路径之外的指针应保持不变。";
        return ok;
    case P::Breadth:
        if(s.tried.size()!=towns||!s.queue.empty())return "还有邮站没登记或没有出队。";
        if(s.out!=goal(l,t))return "广播次序不对。每次取队首时访问，按字母顺序登记邻站。";
        return ok;
    case P::Shortest:{
        if(s.tried.size()!=towns)return "五个站的距离还没有全部确定。";
        auto best=distances(t.graph);
        for(int i=0;i<towns;i++)if(s.table[i]!=best[i])return QString("到 %1 站的最短距离应为 %2。").arg(QChar('A'+i)).arg(best[i]);
        return ok;
    }
    case P::Heap:
        for(size_t i=1;i<s.a.size();i++)if(s.a[(i-1)/2]<s.a[i])return QString("父项 %1 还小于孩子 %2。").arg(s.a[(i-1)/2]).arg(s.a[i]);
        if(!std::is_permutation(t.a.begin(),t.a.end(),s.a.begin(),s.a.end()))return "邮袋数目或重量有变化。";
        return ok;
    case P::Runs:{
        if(!s.stack.empty()||std::count_if(s.a.begin(),s.a.end(),[](int v){return v>0;})!=1)return "尚未把所有归并段合成一段。";
        int best=optimalMerge(t.a);
        if(s.work!=best)return QString("写盘量是 %1，还能省下 %2。").arg(s.work).arg(s.work-best);
        return ok;
    }
    case P::Lower:case P::BTree:if(!s.reported)return "还没有报告查询结果。";break;
    case P::Hash:
        if(!s.a.empty()||s.hand)return "还有未存入的信件。";
        if(s.table!=goal(l,t))return "放错了柜子。冲突时应选择后面第一个空位。";
        return ok;
    case P::BPlus:{
        if(!s.reported)return "新门牌还没有写入。";
        if(s.held>=0||s.pages.size()!=s.table.size()+1)return "分裂后还要把右页首键补进根页。";
        Numbers contents;
        for(size_t i=0;i<s.pages.size();i++){
            auto& page=s.pages[i];
            if(page.size()<2||page.size()>pageSize)return "叶页只能放两到三个门牌。溢出时请平分。";
            if(i&&page.front()!=s.table[i-1])return "根页的分隔键应该等于右侧叶页的第一项。";
            contents.insert(contents.end(),page.begin(),page.end());
        }
        if(contents!=goal(l,t))return "从左到右的记录不完整或顺序有误。";
        return ok;
    }
    case P::AVL:return avlAudit(s.tree,t.tree.keys());
    case P::Splay:
        if(s.tree.root!=t.goal)return QString("还没有把 %1 调整到根。").arg(t.goal);
        if(s.tree.ordered()!=t.tree.ordered())return "搜索树次序变了。";
        return ok;
    default:break;
    }
    return std::nullopt;
}
} // namespace post
