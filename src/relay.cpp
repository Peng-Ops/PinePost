#include "dispatch.h"
#include "training.h"
#include <algorithm>
#include <numeric>
#include <functional>

namespace post {
using P=Puzzle;
using O=Op;
namespace {
const Graph flooded{{0,1,2},{0,2,4},{1,2,1},{1,3,5},{2,3,3},{2,4,4},{3,4,3}};
struct Cargo {
    std::array<State,legCount> finished;
    std::array<Sample,legCount> inputs;
};
Numbers letters(const char* text){return Numbers(text,text+std::char_traits<char>::length(text));}
Numbers runLengths(const State& s){
    Numbers sizes;
    for(size_t i=0;i<s.trail.size();++i){
        int end=i+1<s.trail.size()?s.trail[i+1]:int(s.out.size());
        sizes.push_back(end-s.trail[i]);
    }
    return sizes;
}
Tree codeTree(const State& s){
    Tree t;
    for(int i=0;i<int(s.next.size());i++){
        int key=i+1,parent=s.next[i]+1;
        t.nodes.try_emplace(key);
        if(!parent){t.root=key;continue;}
        auto& v=t.nodes[parent];
        if(v.left<0)v.left=key;else v.right=key;
    }
    return t;
}
Numbers numbered(const State& s){
    Numbers order;
    for(int k=s.next.at(0);k>=0;k=s.next.at(k))order.push_back(k);
    return order;
}
Level compose(int station,int k,const Cargo& bag){
    const auto& note=dispatch(station);
    const auto& order=note.tasks.at(k);
    const auto& original=levels().at(baseIndex(order.kind));
    auto l=original;
    l.title=order.title;l.brief=order.brief;l.story=note.letter;
    l.samples.clear();l.samples.emplace_back();
    auto& t=l.samples.front();
    const auto& first=bag.finished[0];
    const auto& second=bag.finished[1];
    switch(station){
    case 1:
        if(!k)t.a={0,13,7,0,9,0,2};
        if(k==1)t.a=first.out;
        if(k==2)t.a=second.out;
        break;
    case 2:
        if(!k)t.a={5,1,2,3,4,6};
        if(k==1){t.a=first.out;t.b={1,4,6,5,2,3};}
        if(k==2)t.a=numbered(second);
        break;
    case 3:
        if(!k)t.a={2,1,4,3,5,7,6,8};
        if(k==1)t.a=first.out;
        if(k==2){
            for(int v:second.out)t.a.push_back(v%2?')':'(');
            for(auto check:{"(()","()()",")("}){
                Sample test;test.a=letters(check);l.samples.push_back(test);
            }
        }
        break;
    case 4:
        if(!k)t.a=letters("XABACABA");
        if(k==1)t.a=first.out;
        if(k==2){t.a=second.stack;t.b=letters("AA");}
        break;
    case 5:
        if(!k)t.tree={6,{{6,{2,7}},{2,{-1,3}},{3,{}},{7,{5,-1}},{5,{}}}};
        if(k==1)t.a=first.out;
        if(k==2)t.tree=codeTree(second);
        break;
    case 6:
        if(!k)t.tree={1,{{1,{2,-1}},{2,{3,5}},{3,{-1,4}},{4,{}},{5,{6,-1}},{6,{}}}};
        if(k==1){
            const auto& a=first.out;
            t.a={a[0],a[2],a[1],a[4],a[5]};
            t.b={a[1],a[3],a[3],a[5],a[3]};
        }
        if(k==2){t.a=second.next;t.goal=first.out.front()-1;}
        break;
    case 7:
        if(!k)t.graph=flooded;
        if(k==1)for(int id:first.links)t.graph.push_back(flooded.at(id));
        if(k==2){
            t.graph=flooded;t.budget=weight(flooded,first.links)+1;
            t.deadline=second.table.at(4)-2;
            l.topic="救援铁路 · 预算与时限";
            l.hint="先找能把药箱送到 E 的近道，再把其余站接入。保留四段路，总里程和送药路程分开计算。";
            for(int id:first.links)l.starter.push_back({O::Add,id});
            l.example={{O::Add,0},{O::Add,2},{O::Add,5},{O::Add,4}};
        }
        break;
    case 8:
        if(!k)t.a={8,3,6,1,9,2,5};
        if(k==1)t.a=first.a;
        if(k==2)t.a=second.a;
        break;
    case 9:
        if(!k)t.a={8,7,6,5,4,3,2,1};
        if(k==1)t.a=runLengths(first);
        if(k==2){
            // The forecast accounts for two-way writes, then three readers
            // can stream the original physical tapes without copying them.
            auto it=first.out.begin();
            auto& lengths=bag.inputs[1].a;
            t.a.assign(it,it+lengths.at(0));it+=lengths[0];
            t.b.assign(it,it+lengths.at(1));it+=lengths[1];
            t.c.assign(it,first.out.end());
        }
        break;
    case 10:
        if(!k){t.a={0,5,7,7,14,21,35};t.goal=7;}
        if(k==1){
            t.a=bag.inputs[0].a;
            std::rotate(t.a.begin(),t.a.begin()+first.out.at(0)-1,t.a.end());
        }
        if(k==2)t.a=bag.inputs[1].a;
        break;
    case 11:
        if(!k){t.a={2,4,6};t.b={10,15,20};t.goal=5;}
        if(k==1){
            for(const auto& page:first.pages)t.a.insert(t.a.end(),page.begin(),page.end());
            t.goal=4;t.limit=15;
        }
        if(k==2){t.a=second.out;t.b={1,4,5,9,10,20};}
        break;
    case 12:
        if(!k){t.words={"AN","ANT","AX","B","BE","S","A","AN","B","S"};t.goal=6;}
        if(k==1){t.a=first.out;t.b={2,1,4};}
        if(k==2){
            t=original.samples.back();t.goal=second.out.at(0);
            for(int i=0;i<5;i++)l.samples.push_back(original.samples.at(training().groups[i].indices.front()));
        }
        break;
    }
    return l;
}
QString list(const Numbers& values,QString sep=" "){
    QStringList text;
    for(int v:values)text<<QString::number(v);
    return text.join(sep);
}
QString word(const Numbers& values){
    QString text;for(int v:values)text+=QChar(v);return text;
}
}
std::optional<Level> makeLeg(int station,int part,const Stamps& stamps){
    if(station<1||station>stationCount||part<0||part>=legCount||part>deliveredLegs(stamps))return {};
    Cargo cargo;
    for(int j=0;j<=part;j++){
        auto task=compose(station,j,cargo);
        if(j==part)return task;
        if(!verify(task,stamps[j]).passed)return {};
        cargo.inputs[j]=task.samples.front();
        cargo.finished[j]=simulate(task,cargo.inputs[j],stamps[j]);
    }
    return {};
}
bool validStamps(int ch,const Stamps& stamps){
    const int done=deliveredLegs(stamps);
    for(int k=done;k<legCount;++k)if(!stamps[k].empty())return false;
    if(!done)return true;
    auto task=makeLeg(ch,done-1,stamps);
    return task&&verify(*task,stamps[done-1]).passed;
}
QString handover(int ch,int part,const Sample& t,const State& s){
    if(part==2)return dispatch(ch).reply;
    switch(ch){
    case 1:return part?QString("核收 %1 枚。锅炉房等着你把总数折到零。").arg(s.out[0]):
        "空票收进废纸袋。送到下一台账机的票款为 "+list(s.out,"、")+"。";
    case 2:return "交接车序    "+list(part?numbered(s):s.out," → ")+(part?"。现在要让车尾掉头。":"。接下来换挂药车。");
    case 3:return part?"偶号在前，奇号在后。下一站把它们当成开封和合封的记号。":"扣子已经排成 "+list(s.out)+"，交给分拣机。";
    case 4:return part?"干净的字带为 "+word(s.stack)+"。在这盘带上找出每一次呼救。":"滤掉雨声后，电码为 "+word(s.out)+"。检查粘键。";
    case 5:return part?QString("树已经建好。带权路径长度为 %1。接下来按合并编号逐盏熄灯。").arg(s.counter):
        "巡林员收到的频次为 "+list(s.out)+"。把它们当成叶子的权重。";
    case 6:return part?"新邮区的父指针为 "+list(s.next)+"。站点从 0 开始编号。":
        "点名顺序为 "+list(s.out)+"。沿这个顺序组成三对搭档。";
    case 7:return part?QString("从 A 到 E 要走 %1 公里。医生回电，药箱最多只能走 %2 公里。再多给你一公里材料，重新铺路！").arg(s.table.at(4)).arg(s.table.at(4)-2):
        QString("总里程 %1 公里。司机将只沿你铺好的四段铁路试车。").arg(weight(t.graph,s.links));
    case 8:return "传送带接到 "+list(s.a," · ")+(part?"。从堆顶开始依次卸货。":"。用这个次序建堆。");
    case 9:return part?QString("两两归并最低要写 %1 项。三个读头修好了，这回直接读原来的三卷。").arg(s.work):
        "三卷长度分别为 "+list(runLengths(s),"、")+"。把真实卷长送去估算用纸。";
    case 10:return part?QString("第一把钥匙探测 %1 次。柜子归零，下一班照原顺序试第二把钥匙。").arg(s.work):
        QString("第一封在第 %1 位，从这里开始装柜，绕回第一封为止。").arg(s.out.at(0));
    case 11:return part?"范围内的门牌为 "+list(s.out)+"。与晚报的订户表核对。":
        QString("现有 %1 个叶页。沿这些叶页查找需要补寄的门牌。").arg(s.pages.size());
    case 12:return part?QString("共 %1 封。按总数找到应删的档案，再处理五份复核样例。").arg(s.out.at(0)):
        "四批数量依次为 "+list(s.out,"、")+"。装入树状数组，等候补登记。";
    default:return {};
    }
}
Numbers rescuePath(const Sample& t,const std::set<int>& built){
    // With only five towns we can enumerate simple paths for the animated
    // train. The acceptance check below independently uses all-pairs distances.
    Numbers path{0},best;
    int lowest=infinity;
    std::function<void(int,int)> go=[&](int at,int sum){
        if(sum>=lowest)return;
        if(at==4){best=path;lowest=sum;return;}
        for(int i:built){
            const auto& e=t.graph.at(i);
            int v=e.a==at?e.b:e.b==at?e.a:-1;
            if(v<0||std::find(path.begin(),path.end(),v)!=path.end())continue;
            path.push_back(v);go(v,sum+e.w);path.pop_back();
        }
    };
    go(0,0);return best;
}
QString routeCheck(const Sample& t,const std::set<int>& built){
    if(!t.budget)return edgeStatus(t.graph,built);
    if(built.size()!=towns-1)return "只保留四段铁路，五站都要能到达。";
    Graph g;for(int id:built)g.push_back(t.graph.at(id));
    auto d=distances(g);
    if(std::find(d.begin(),d.end(),infinity)!=d.end())return "有站点还未接入邮路，检查是否有环。";
    const int cost=weight(t.graph,built);
    if(cost>t.budget)return QString("建路用了 %1 公里，超出 %2 公里。").arg(cost).arg(cost-t.budget);
    if(d[4]>t.deadline)return QString("药箱要走 %1 公里，最多只能走 %2 公里。").arg(d[4]).arg(t.deadline);
    return {};
}
} // namespace post
