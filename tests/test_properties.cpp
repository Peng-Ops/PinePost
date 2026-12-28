#include "lessons.h"
#include <QCoreApplication>
#include <QDebug>
#include <algorithm>
#include "inspection.h"
#include <array>
#include <functional>
#include <numeric>
#include <random>
#include <stdexcept>
#include <set>
#include <cstdio>
using namespace post;
using P=Puzzle;
using O=Op;
static int checks=0,batches=0,mutations=0;
#define ENSURE(expr) do { ++checks; if(!(expr))qFatal("Property check failed, line %d: %s",__LINE__,#expr); } while(0)
static const Level& lookup(P p){
    for(auto& l:levels())if(l.puzzle==p)return l;
    qFatal("No mission %d",int(p));
}
static int indexOf(const Level& l){return int(&l-levels().data());}
static void roundTrip(const Level& l,const Sample& t){
    auto text=sampleText(l,t);
    Sample copy;auto err=decodeSample(l,text,copy);
    if(!err.isEmpty()||sampleText(l,copy)!=text)qFatal("Roundtrip failed: %d %s [%s]\n%s\n%s",indexOf(l),qPrintable(l.title),qPrintable(err),qPrintable(text),qPrintable(sampleText(l,copy)));
    ENSURE(err.isEmpty());
    ENSURE(goal(l,copy)==goal(l,t));
    ENSURE(!targetOf(l,t).isEmpty());
}
static void solved(P p,const Sample& t,bool checkFormat=true){
    const auto& l=lookup(p);
    if(checkFormat)roundTrip(l,t);
    auto s=simulate(l,t,l.example);auto result=judge(l,t,s);
    if(!result.isEmpty())qFatal("Example failed: %d %s [%s]\n%s",indexOf(l),qPrintable(l.title),qPrintable(result),qPrintable(sampleText(l,t)));
    ENSURE(s.ended&&s.steps<=stepLimit);
    ENSURE(0<=s.peak&&0<=s.work);
    batches++;
}
static void allMissions(){
    int count=0;
    std::set<P> coverage;
    for(auto& l:levels()){
        ENSURE(coverage.insert(l.puzzle).second);
        ENSURE(l.editable()&&l.chapter>0&&l.chapter<=12);
        ENSURE(!l.brief.isEmpty()&&!l.hint.isEmpty()&&!l.story.isEmpty()&&!insight(l.puzzle).isEmpty());
        ENSURE(!sampleGuide(l).isEmpty()&&!l.samples.empty()&&l.palette.size()<=15);
        ENSURE(std::set<O>(l.palette.begin(),l.palette.end()).size()==l.palette.size());
        for(auto c:l.example)ENSURE(l.allows(c.op));
        for(auto c:l.starter)ENSURE(l.allows(c.op));
        for(auto op:l.palette)ENSURE(op>=O::In&&op<O::Count&&*def(op).help&&*def(op).name&&*def(op).code);
        for(auto& t:l.samples){solved(l.puzzle,t);++count;}
        auto &t=l.samples.front();
        for(int k:{-1,int(O::Count),int(O::Count)+1}){
            ENSURE(!simulate(l,t,{{O(k)}}).error.isEmpty());
            ENSURE(*def(O(k)).help);
        }
        ENSURE(!simulate(l,t,Script(maxLines+1,l.example[0])).error.isEmpty());
        Sample dummy;dummy.a={42};
        for(auto broken:{QString(),QString("  "),QString("? / !"),QString(2501,'A')})
            ENSURE(!decodeSample(l,broken,dummy).isEmpty()&&dummy.a==Numbers{42});
    }
    ENSURE(coverage.size()==size_t(P::PuzzleCount)&&count>=700);
    for(int chapter=1;chapter<=12;chapter++)ENSURE(firstOf(chapter)>=0&&countIn(chapter)>=4&&countIn(chapter)<=8);
    for(auto item:std::vector<std::pair<P,QString>>{
        {P::Runner,"."},{P::Pairs,"1 2 3"},{P::Reverse,"1 2 3 4 5 6 7 8 9"},{P::Fold,"-2"},
        {P::Splice,"1 2 3\n3 1 1"},{P::MinStack,"3 0 0"},{P::Brackets,"abc"},{P::Filter,"汉字"},
        {P::Prefix,"Q"},{P::Match,"ABC\n."},{P::Cascade,"1DA"},{P::Huffman,"3 0"},
        {P::Inorder,"1\n1 2 . B\n2 . 1 R"},{P::Inorder,"1\n1 3 3 B\n3 . . B"},
        {P::ForestWalk,"1\n1 . 2 B\n2 . . R"},{P::Compress,"1 0\n0"},{P::Weighted,"2 7"},
        {P::Routes,"A B 2\nA C 1\nB D 4\nA D 9"},{P::Topo,"1 2\n3 1\n2 3"},{P::Topo,"1 1"},
        {P::Partition,"6"},{P::Heap,"."},{P::InsertSort,"999 1"},{P::Selection,"-3"},
        {P::Merge,"3 2\n1"},{P::ThreeWay,"2\n1"},{P::Runs,"4 -1 2"},{P::Lower,"1 0\n0"},
        {P::Search,"1 3 5\n4"},{P::Hash,"-1"},{P::HashStride,"1 2 3 4 5 6 7 8"},
        {P::Postings,"2 2\n2"},{P::BTree,"3 6\n1 2 3 4 8 9\n3"},{P::BPlus,"1 2\n4 5\n2"},
        {P::Trie,"a a\nb"},{P::Fenwick,"1 2\n0 5 1"},{P::AVL,"2\n2 3 . B\n3 . . B"},
        {P::Balance,"0 0\n0 . . R"},{P::Balance,"1 3\n1 . . B"}}){
        Sample s;ENSURE(!decodeSample(lookup(item.first),item.second,s).isEmpty());
    }
}
static int pick(std::mt19937& g,int limit){return int(g()%unsigned(limit));}
static void queues(){
    std::mt19937 rng(99182);
    for(int j=0;j<250;j++){
        int n=1+pick(rng,8);
        Sample pos,stream,signedSeq,pattern,commands;
        int depth=0;
        for(int i=0;i<n;i++){
            pos.a.push_back(pick(rng,100));signedSeq.a.push_back(pick(rng,199)-99);
            stream.a.push_back(pick(rng,5)+'A');pattern.a.push_back(pick(rng,3)+'A');
            if(depth>0&&pick(rng,3)==0){commands.a.push_back(0);--depth;}
            else{commands.a.push_back(1+pick(rng,9));++depth;}
        }
        for(auto p:{P::Fold,P::Runner,P::Selection})solved(p,pos);
        for(auto p:{P::NoZero,P::Total,P::ReverseLinks,P::Weave})solved(p,signedSeq);
        solved(P::Cascade,stream);solved(P::MinStack,commands);
        if(n>=2){solved(P::Prefix,pattern);solved(P::Partition,signedSeq);}
        if(n>=2&&n<=7){solved(P::Heap,signedSeq);solved(P::InsertSort,signedSeq);}
        if(n<=7){solved(P::Hash,pos);solved(P::HashStride,pos);}
        for(int k=0,len=1+pick(rng,8);k<len;k++)pattern.b.push_back(pick(rng,3)+'A');
        solved(P::Match,pattern);
        Sample a;for(int i=0;i<n;i++)(i%3==0?a.a:i%3==1?a.b:a.c).push_back(signedSeq.a[i]);
        for(auto list:{&a.a,&a.b,&a.c})std::sort(list->begin(),list->end());
        solved(P::ThreeWay,a);a.c.clear();solved(P::Merge,a);
        std::sort(signedSeq.a.begin(),signedSeq.a.end());signedSeq.goal=pick(rng,199)-99;
        solved(P::Lower,signedSeq);auto& row=signedSeq.a;
        row.erase(std::unique(row.begin(),row.end()),row.end());
        signedSeq.goal=row[pick(rng,int(row.size()))];solved(P::Search,signedSeq);
        if(row.size()>=2){signedSeq.limit=signedSeq.goal+pick(rng,100-signedSeq.goal);solved(P::Directory,signedSeq);}
        pos.b={pick(rng,n)+1,pick(rng,199)-99,pick(rng,n)+1};
        solved(P::Fenwick,pos);pos.b.clear();
        if(n>=2&&n<=6){
            for(auto& v:pos.a)v=std::max(1,v);
            solved(P::Huffman,pos);solved(P::Runs,pos);
        }
        auto list=[&](){
            std::set<int> ids;for(int j=0,k=pick(rng,9);j<k;j++)ids.insert(pick(rng,12));
            return Numbers(ids.begin(),ids.end());
        };
        Sample ab;ab.a=list();ab.b=list();solved(P::Postings,ab);
    }
}
static void graphAndTree(){
    std::mt19937 rng(30831);
    for(int j=0;j<220;j++){
        Sample t;
        for(int u=0;u<5;u++)for(int v=u+1;v<5;v++)
            if(u+1==v||pick(rng,2))t.graph.push_back({u,v,1+pick(rng,99)});
        std::shuffle(t.graph.begin(),t.graph.end(),rng);
        for(P p:{P::Kruskal,P::Breadth,P::Shortest})solved(p,t);
        std::array<int,5> order{1,2,3,4,5};
        std::shuffle(order.begin(),order.end(),rng);
        Sample dag;
        for(int i=0;i<4;i++)for(int k=i+1;k<5;k++)
            if((!dag.a.size()||pick(rng,2))&&dag.a.size()<8){dag.a.push_back(order[i]);dag.b.push_back(order[k]);}
        solved(P::Topo,dag);
        const auto& l=lookup(P::Topo);
        Script other;for(int k:order)other.insert(other.end(),{{O::Assign,k-1},{O::Dispatch},{O::Arcs,int(other.size())+5},{O::Reduce},{O::Jump,int(other.size())+2}});
        other.push_back({O::End});
        ENSURE(judge(l,dag,simulate(l,dag,other)).isEmpty());
        Sample uf;
        for(int i=0;i<6;i++){uf.a.push_back(1+pick(rng,6));uf.b.push_back(1+pick(rng,6));}
        solved(P::Weighted,uf);
        Sample forest;
        for(int i=0;i<7;i++)forest.a.push_back(pick(rng,i+1));
        forest.goal=pick(rng,7);solved(P::Compress,forest);
        Sample tree;
        int n=1+pick(rng,7);
        tree.tree.root=0;
        for(int key=0;key<n;key++){
            tree.tree.nodes[key]={};
            if(!key)continue;
            while(true){
                int k=pick(rng,key);
                auto& node=tree.tree.nodes[k];
                int& link=pick(rng,2)?node.left:node.right;
                if(link<0){link=key;break;}
            }
        }
        solved(P::Preorder,tree);solved(P::Postorder,tree);
        if(tree.tree.nodes[0].right<0)solved(P::ForestWalk,tree);
        Sample index;index.a={27,53};index.b={4,17,31,39,61,79};
        for(int k:{4,17,27,31,39,53,61,79}){index.goal=k;solved(P::BTree,index);}
        index.a={1,5};index.b={11,16};
        if(j%2)index.a.push_back(7);
        if(j%3)index.b.push_back(19);
        index.goal=pick(rng,2)?6:14;solved(P::BPlus,index);
        Sample prefixes;prefixes.words={"AB","B","ABC","AC","CA"};prefixes.goal=5;
        for(int i=0;i<5;i++){
            QString word;for(int k=0,m=1+pick(rng,4);k<m;k++)word+=QChar('A'+pick(rng,4));
            prefixes.words.append(word);
        }
        solved(P::Trie,prefixes);
    }
    // Validate invariant preservation separately from the game's black-height walk.
    const auto& l=lookup(P::Balance);
    int count=0;
    for(auto& sample:rbCases(10)){
        auto s=simulate(l,sample,l.example);
        ENSURE(s.ended&&s.error.isEmpty()&&s.work<=3);
        ENSURE(s.tree.nodes.size()+1==sample.tree.nodes.size());
        auto keys=sample.tree.keys();keys.erase(sample.goal);
        ENSURE(s.tree.ordered()==Numbers(keys.begin(),keys.end()));
        std::set<int> heights;
        std::function<void(int,int,bool)> paths=[&](int k,int h,bool forbidRed){
            if(k==-1){heights.insert(h);return;}
            auto& nd=s.tree.nodes.at(k);ENSURE(!forbidRed||!nd.red);
            paths(nd.left,h+!nd.red,nd.red);paths(nd.right,h+!nd.red,nd.red);
        };
        paths(s.tree.root,0,true);ENSURE(heights.size()==1);count++;
        TreeInspection proof(s.tree);
        ENSURE(proof.paths.size()==s.tree.nodes.size()+1&&proof.equal());
        ENSURE(proof.ordered&&proof.rootBlack&&proof.redChild<0);
        for(auto& route:proof.paths)ENSURE(route.black==*heights.begin()+1);
    }
    std::printf("Independent red-black deletions: %d\n",count);
}
static void regressionChecks(){
    const auto& codes=lookup(P::Cascade);
    const Script discard{{O::In},{O::Drop},{O::Jump,0}};
    for(QString text:{"B","AC","AAACCC","C","A","ABC","DAABCCBE"}){
        Sample input;ENSURE(decodeSample(codes,text,input).isEmpty());
        auto s=simulate(codes,input,discard);
        if(text=="B")ENSURE(judge(codes,input,s).isEmpty());
        else ENSURE(s.steps==2&&s.error.contains("只能单独丢弃 B"));
        ENSURE(judge(codes,input,simulate(codes,input,codes.example)).isEmpty());
    }
    const auto& addresses=lookup(P::Trie);
    Sample input;ENSURE(decodeSample(addresses,"A AN ANT AX B\nA AN ANTZ B Z",input).isEmpty());
    auto s=start(addresses,input);const auto& trie=*s.addresses;
    int a=trie.child(0,'A'),an=trie.child(a,'N');
    ENSURE(trie.count(0)==5&&trie.at(a).terminal&&trie.count(a)==4&&trie.count(an)==2);
    ENSURE(trie.child(a,'Z')==-1&&trie.child(-1,'A')==-1&&trie.count(-1)==0);
    while(!s.ended)advance(addresses,input,addresses.example,s);
    ENSURE(s.out==Numbers({4,2,0,1,0})&&s.work==9 && &trie==s.addresses.get());
    // Replaying from an earlier snapshot must not keep keys from the abandoned future.
    for(auto& l:levels()){
        const auto& sample=l.samples.front();
        auto live=start(l,sample);std::vector<State> timeline;
        while(!live.ended)recordStep(l,sample,l.example,live,timeline);
        const auto keys=live.loops;const int total=live.steps;
        ENSURE(judge(l,sample,live).isEmpty());
        for(auto& frame:timeline)ENSURE(frame.loops.isEmpty());
        for(int target:{total/2,0}){
            ENSURE(rewindTo(target,live,timeline)&&live.steps==target);
            while(!live.ended)recordStep(l,sample,l.example,live,timeline);
            ENSURE(live.steps==total&&live.loops==keys&&judge(l,sample,live).isEmpty());
        }
    }
    auto& mail=lookup(P::Delivery);auto t=mail.samples[0];
    Script loop{{O::Jump,0}};auto stuck=start(mail,t);std::vector<State> steps;
    while(!stuck.ended)recordStep(mail,t,loop,stuck,steps);
    ENSURE(stuck.error.contains("重复")&&rewindTo(1,stuck,steps));
    recordStep(mail,t,loop,stuck,steps);
    ENSURE(stuck.error.contains("重复")&&stuck.steps==2);
}
static void creativePlay(){
    std::mt19937 rng(82607);
    // Arbitrary player experiments must halt, including missing targets,
    // cards moved across jumps, and parameters from a different workshop input.
    for(auto& l:levels())for(int i=0;i<210;i++){
        const auto& t=l.samples[pick(rng,int(l.samples.size()))];
        Script p=l.example;int n=int(p.size());
        auto randomOp=[&](){return l.palette[pick(rng,int(l.palette.size()))];};
        if(i%3==0){
            p.clear();for(int j=0;j<n;j++)p.push_back({randomOp(),pick(rng,n+4)-2});
        }else{
            for(int j=0,changes=1+pick(rng,3);j<changes;j++){
                auto& item=p[pick(rng,n)];
                if(pick(rng,2))item.op=randomOp();
                else item.arg=pick(rng,n+9)-4;
            }
        }
        auto result=simulate(l,t,p);
        ENSURE(result.steps>=1&&result.steps<=stepLimit&&result.ended);
        auto feedback=judge(l,t,result);
        ENSURE(feedback.size()<400);
        ++mutations;
    }
}
static void staleParameters(){
    for(const auto& l:levels()){
        const auto& t=l.samples.front();
        for(auto c:l.example)ENSURE(argumentIssue(l,t,int(l.example.size()),c).isEmpty());
        for(auto op:l.palette){
            if(def(op).arg==Arg::None)continue;
            for(int n:{-2,999}){
                Card c{op,n};auto msg=argumentIssue(l,t,1,c);
                ENSURE(!msg.isEmpty());
                auto s=simulate(l,t,{c});ENSURE(s.ended&&s.error.startsWith(msg));
            }
        }
    }
}
int main(int argc,char**argv){
    QCoreApplication app(argc,argv);
    regressionChecks();allMissions();queues();graphAndTree();creativePlay();staleParameters();
    std::printf("Solution runs: %d   script mutations: %d   assertions: %d\n",batches,mutations,checks);
}
