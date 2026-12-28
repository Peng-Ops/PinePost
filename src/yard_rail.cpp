#include "yard_detail.h"
#include <algorithm>
#include <numeric>
#include <queue>

namespace post::yard::detail {
namespace {
QString townsIn(const Numbers& v){
    QStringList text;for(int k:v)text<<QChar('A'+k);return text.join(" → ");
}
void cheapest(Board& s){
    Numbers parent(towns),ids(s.graph.size());
    std::iota(parent.begin(),parent.end(),0);std::iota(ids.begin(),ids.end(),0);
    auto root=[&](int x){while(parent[x]!=x)x=parent[x];return x;};
    std::stable_sort(ids.begin(),ids.end(),[&](int a,int b){return s.graph[a].w<s.graph[b].w;});
    for(int i:ids){
        const auto& e=s.graph[i];
        int a=root(e.a),b=root(e.b);
        if(a!=b){parent[a]=b;s.lit.insert(i);s.path.push_back(i);}
    }
    int sets=towns-int(s.lit.size());
    s.status=(sets==1?QString("最小生成树"):QString("图不连通，最小生成森林有 %1 个分量").arg(sets))
        +QString("，总长 %1 公里。").arg(weight(s.graph,s.lit));
}
void walk(Board& s,int source,int target,bool broadcast){
    // Sorted adjacency lists make equal-cost ties reproducible when replayed.
    std::array<std::vector<std::pair<int,int>>,towns> neighbours;
    for(int i=0;i<int(s.graph.size());i++){
        auto& e=s.graph[i];neighbours[e.a].emplace_back(e.b,i);neighbours[e.b].emplace_back(e.a,i);
    }
    for(auto& list:neighbours)std::sort(list.begin(),list.end());
    Numbers dist(towns,infinity),prev(towns,-1),road(towns,-1);
    dist[source]=0;
    if(broadcast){
        std::queue<int> q;q.push(source);
        while(!q.empty()){
            int v=q.front();q.pop();s.path.push_back(v);
            for(auto [w,i]:neighbours[v])if(dist[w]==infinity){
                dist[w]=dist[v]+1;s.lit.insert(i);q.push(w);
            }
        }
        s.status="广播顺序   "+townsIn(s.path)+QString("    共 %1 站。").arg(s.path.size());
    }else{
        using Ticket=std::pair<int,int>;
        std::priority_queue<Ticket,std::vector<Ticket>,std::greater<Ticket>> todo;
        todo.push({0,source});
        while(!todo.empty()){
            auto [cost,v]=todo.top();todo.pop();
            if(dist[v]!=cost)continue;
            for(auto [w,i]:neighbours[v]){
                int next=cost+s.graph[i].w;
                if(next>=dist[w])continue;
                dist[w]=next;prev[w]=v;road[w]=i;todo.push({next,w});
            }
        }
        if(dist[target]==infinity){s.status="起点和终点之间还没有路。";return;}
        for(int v=target;v>=0;v=prev[v]){
            s.path.push_back(v);if(road[v]>=0)s.lit.insert(road[v]);
        }
        std::reverse(s.path.begin(),s.path.end());
        s.status=townsIn(s.path)+QString("     最短 %1 公里。").arg(dist[target]);
    }
}
}
QString network(Board& s,Operation op){
    using T=Tool;
    if(op.tool==T::Roads){cheapest(s);return {};}
    if(op.at<0||op.at>=towns)return "先选一个起点。";
    if(op.tool==T::Breadth){walk(s,op.at,0,true);return {};}
    if(op.to<0||op.to>=towns||op.at==op.to)return "请依次点选两个不同的邮站。";
    if(op.tool==T::Shortest){walk(s,op.at,op.to,false);return {};}
    int a=std::min(op.at,op.to),b=std::max(op.at,op.to);
    auto& g=s.graph;
    auto it=std::find_if(g.begin(),g.end(),[&](const Edge& e){return e.a==a&&e.b==b;});
    if(op.tool==T::Remove){
        if(it==g.end())return "这里没有可拆除的线路。";
        g.erase(it);s.status="线路已拆除。";
    }else{
        if(op.value==0)return "里程必须在 1 到 99 之间。";
        if(it!=g.end()){it->w=op.value;s.lit.insert(int(it-g.begin()));}
        else{s.lit.insert(int(g.size()));g.push_back({a,b,op.value});}
        s.status=QString("%1 与 %2 之间的里程为 %3 公里。").arg(QChar('A'+a)).arg(QChar('A'+b)).arg(op.value);
    }
    return {};
}
} // namespace post::yard::detail
