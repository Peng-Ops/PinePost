#include "game.h"
#include <QCoreApplication>
#include <QDebug>
#include <cstdio>
#include <random>
#include <climits>
#include <cstdlib>
#include <numeric>
#include <algorithm>

using namespace post;
static int assertions = 0;
#define CHECK(expr) do{ ++assertions; if(!(expr)){qCritical().noquote()<<"FAIL"<<__FILE__<<__LINE__<<#expr;std::exit(1);} }while(0)
static const Level& level(Puzzle puzzle) {
    for (auto &l : levels()) if (l.puzzle==puzzle) return l;
    std::abort();
}
using O=Op;
using P=Puzzle;

static void editChecks(){
    Script p{{O::In},{O::Out},{O::Jump,0}};
    insertCard(p,0,{O::Shift});
    CHECK(p[3].arg==1);
    moveCard(p,1,2);CHECK(p[3].arg==2);
    moveCard(p,3,0);CHECK(p[0].arg==3);
    moveCard(p,0,3);CHECK(p[3].arg==2);
    removeCard(p,0);CHECK(p[2].arg==1);
    removeCard(p,1);CHECK(p[1].arg==-1);
    auto old=p;
    removeCard(p,-1);insertCard(p,99,{O::Out});moveCard(p,0,4);
    CHECK(p==old);
    Script full(maxLines,{O::Out});
    insertCard(full,1,{O::In});CHECK(full.size()==maxLines);
}

static void letterChecks(){
    auto &l=level(P::Delivery);
    auto &t=l.samples.front();
    CHECK(!simulate(l,t,{{O::Out}}).error.isEmpty());
    CHECK(!simulate(l,t,{{O::In},{O::In}}).error.isEmpty());
    CHECK(!simulate(l,t,{{O::Jump,-1}}).error.isEmpty());
    CHECK(!simulate(l,t,{{O::Jump,55}}).error.isEmpty());
    CHECK(!simulate(l,t,{{O::Pop}}).error.isEmpty());
    auto loop=simulate(l,t,{{O::Jump,0}});
    CHECK(loop.ended && !loop.error.isEmpty() && loop.steps<=3);
    // The second report sees a new output count even though the top is unchanged.
    auto& minimum=level(P::MinStack);
    auto duplicate=simulate(minimum,minimum.samples.front(),
        {{O::Jump,3},{O::SendMin},{O::Jump,1},{O::In},{O::NewMin},{O::Jump,1}});
    CHECK(duplicate.ended&&duplicate.steps==7&&duplicate.last==1&&duplicate.out==Numbers{6});
    CHECK(duplicate.error.contains("恰好报告一次"));
    CHECK(!verify(l,{{O::In},{O::Out}}).passed);
    auto &q=level(P::Pairs);
    CHECK(!simulate(q,t,{{O::Pop}}).error.isEmpty());
    auto state=simulate(q,t,{{O::In},{O::Push},{O::Top}});
    CHECK(state.hand==3 && state.stack==Numbers{3} && state.peak==1);
    Script fixed;
    for(int i=0;i<3;i++)fixed.insert(fixed.end(),q.example.begin(),q.example.end()-1);
    CHECK(judge(q,q.samples[0],simulate(q,q.samples[0],fixed)).isEmpty());
    CHECK(!verify(q,fixed).passed);
    // The script that is correct on the first case must be rejected on a longer bag.
    CHECK(verify(q,fixed).index>=1);
    auto grow=simulate(q,t,{{O::In},{O::Push},{O::Top},{O::Push},{O::Jump,2}});
    CHECK(!grow.error.isEmpty() && grow.steps==stepLimit);
    std::mt19937 rng(7319);
    for(int i=0;i<150;i++){
        Sample bag;
        for(int j=0;j<i%14;j++)bag.a.push_back(int(rng()%11)-5);
        for(auto p:{P::Delivery,P::HeadToTail,P::Reverse,P::Pairs}){
            auto &m=level(p);
            if((bag.a.size()%2) && p==P::Pairs)continue;
            State s=simulate(m,bag,m.example);
            CHECK(judge(m,bag,s).isEmpty());
            CHECK(!s.hand && s.a.empty() && s.stack.empty());
            if(p==P::Pairs){
                for(size_t j=0;j<s.out.size();j++) CHECK(s.out[j]==bag.a[j^1]);
                CHECK(s.peak<=1);
            }
        }
        Sample a;
        for(int j=0;j<i%16;j++)a.a.push_back("AXM"[rng()%3]);
        auto &m=level(P::Filter);
        CHECK(judge(m,a,simulate(m,a,m.example)).isEmpty());
        a.a.clear();
        for(size_t j=0;j<bag.a.size();j++)(j%2?a.a:a.b).push_back(bag.a[j]);
        std::sort(a.a.begin(),a.a.end());std::sort(a.b.begin(),a.b.end());
        auto &merge=level(P::Merge);
        CHECK(judge(merge,a,simulate(merge,a,merge.example)).isEmpty());
    }
}

static void treeChecks() {
    const auto &l=level(P::Erase);
    const auto &t=l.samples.front();
    auto tree=t.tree;
    CHECK(tree.audit(tree.keys()).isEmpty());
    CHECK(tree.sibling(5)==15 && tree.parent(18)==15);
    CHECK(tree.rotate(5,false)==-1);
    CHECK(tree.erase(5)==10);
    CHECK(!tree.audit(tree.keys()).isEmpty());
    CHECK(tree.rotate(10,true)==15);
    CHECK(tree.root==15 && tree.parent(10)==15);
    CHECK(!tree.audit(tree.keys()).isEmpty());
    tree.nodes[18].red=false;
    CHECK(tree.audit({10,15,18}).isEmpty());
    tree.nodes[10].red=true;tree.nodes[18].red=true;
    CHECK(tree.audit({10,15,18}).isEmpty());
    CHECK(!tree.audit({10,15,18,19}).isEmpty());
    CHECK(verify(l,{{O::Erase,5},{O::RotateL,10},{O::Red,10}}).passed);
    CHECK(verify(l,{{O::RotateL,10},{O::Erase,5},{O::Black,18}}).passed);
    CHECK(!verify(l,{{O::Erase,5}}).passed);
    CHECK(!verify(l,{{O::Erase,5},{O::Erase,18},{O::Red,15}}).passed);
    CHECK(!verify(l,{{O::Erase,10}}).passed);
    CHECK(!verify(l,{{O::Erase,5},{O::RotateL,5}}).passed);
    CHECK(!verify(l,{{O::Red,10}}).passed);
    auto wrong=tree;
    wrong.nodes[15].red=true;CHECK(!wrong.audit(wrong.keys()).isEmpty());
    wrong=tree;wrong.nodes[10].left=15;CHECK(!wrong.audit(wrong.keys()).isEmpty());
    wrong=tree;wrong.nodes[18].left=17;wrong.nodes[17].red=true;
    CHECK(wrong.audit(wrong.keys()).contains("红"));
    wrong=tree;wrong.nodes[15].right=-1;CHECK(!wrong.audit(wrong.keys()).isEmpty());
    wrong=tree;wrong.nodes[15].left=18;wrong.nodes[15].right=10;CHECK(!wrong.audit(wrong.keys()).isEmpty());
    wrong=tree;wrong.nodes[10].left=2;CHECK(!wrong.audit(wrong.keys()).isEmpty());
    // Every single deletion and the inverse of every feasible rotation on this
    // larger tree are checked against independent, sorted sequences.
    Tree full{40,{{40,{20,70}},{20,{10,30}},{70,{50,90}},{10,{}},{30,{}},{50,{-1,60}},{60,{}},{90,{}}}};
    auto original=full.ordered();
    for(int k:original){
        auto tmp=full;
        tmp.erase(k);
        auto sorted=original;
        sorted.erase(std::find(sorted.begin(),sorted.end(),k));
        CHECK(tmp.ordered()==sorted && tmp.nodes.size()==sorted.size());
        for(bool direction:{false,true}){
            tmp=full;
            int up=tmp.rotate(k,direction);
            if(up<0)continue;
            CHECK(tmp.ordered()==original);
            CHECK(tmp.rotate(up,!direction)==k);
            CHECK(tmp.ordered()==original && tmp.root==full.root);
        }
    }
    auto &mirror=level(P::Mirror);
    CHECK(!verify(mirror,l.example).passed);
    CHECK(verify(mirror,mirror.example).passed);
}
static void graphChecks(){
    const auto &l=level(P::Kruskal);
    for(const auto &test:l.samples){
        const auto &g=test.graph;
        int minimum=INT_MAX;
        std::vector<std::set<int>> spanning;
        for(unsigned mask=0;mask<(1u<<g.size());++mask) {
            std::set<int> links;
            bool reach[towns][towns]={};
            int sum=0;
            for(int i=0;i<int(g.size());i++)if(mask&(1u<<i)){
                links.insert(i);sum+=g[i].w;
                reach[g[i].a][g[i].b]=reach[g[i].b][g[i].a]=true;
            }
            for(int k=0;k<towns;k++)for(int u=0;u<towns;u++)for(int v=0;v<towns;v++)
                reach[u][v]|=reach[u][k] && reach[k][v];
            bool all=true;
            for(int i=1;i<towns;i++){all &= reach[0][i];CHECK(connected(g,links,0,i)==reach[0][i]);}
            if(!all || links.size()!=towns-1) CHECK(!edgeStatus(g,links).isEmpty());
            else{spanning.push_back(links);minimum=std::min(minimum,sum);}
        }
        CHECK(minimum==optimum(g));
        for(auto &links:spanning)CHECK(edgeStatus(g,links).isEmpty()==(weight(g,links)==minimum));
        CHECK(weight(g,simulate(l,test,l.example).links)==minimum);
    }
    auto &routes=level(P::Routes);
    CHECK(!verify(routes,{{O::Add,9}}).passed);
    CHECK(!verify(routes,{{O::Remove,1}}).passed);
    CHECK(!verify(routes,{{O::Add,0},{O::Add,1},{O::Add,2},{O::Add,6}}).passed);
    CHECK(verify(routes,l.example).passed);
}
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    editChecks();letterChecks();treeChecks();graphChecks();
    int cases=0,prev=0;
    for (auto &l : levels()) {
        CHECK(l.chapter>=prev && l.chapter<=prev+1);prev=l.chapter;
        auto verdict=verify(l,l.example);
        auto s=simulate(l,l.samples.front(),l.example);
        qInfo().noquote()<<l.chapter<<l.title<<l.samples.size()<<"cases"<<l.example.size()<<"cards"<<s.steps<<"steps"<<s.work<<"work"<<verdict.reason;
        CHECK(verdict.passed);
        CHECK(workScore(l,s)<=l.parWork);
        CHECK(int(l.example.size())<=l.parLines);
        CHECK(!verify(l,{}).passed);
        CHECK(!verify(l,l.starter).passed);
        cases+=int(l.samples.size());
    }
    CHECK(prev==12);
    std::printf("Playable levels: %d  Cases: %d  Checks: %d\n",int(levels().size()),cases,assertions);
}
