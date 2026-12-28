#include "yard.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <random>
using namespace post;
using namespace post::yard;
using K=Kind;
using T=Tool;
static int checks=0;
#define CHECK(expr) do{++checks;if(!(expr))qFatal("Yard line %d: %s",__LINE__,#expr);}while(0)
static void graphChecks(){
    Graph complete;
    for(int i=0;i<towns;i++)for(int j=i+1;j<towns;j++)complete.push_back({i,j,(i+2)*(j+1)%6+1});
    for(int mask=0;mask<1024;++mask){
        Board b=blank(K::Rail);
        for(int i=0;i<10;i++)if(mask&(1<<i)){
            auto e=complete[i];CHECK(apply(K::Rail,{T::Connect,e.w,e.a,e.b},b).isEmpty());
        }
        CHECK(apply(K::Rail,{T::Roads},b).isEmpty());
        int best=optimum(b.graph);
        if(best<0)CHECK(b.lit.size()<4);else CHECK(weight(b.graph,b.lit)==best&&b.lit.size()==4);
        for(int v=1;v<5;v++){
            CHECK(apply(K::Rail,{T::Shortest,0,0,v},b).isEmpty());
            int exact=distances(b.graph).at(v);
            if(exact==infinity)CHECK(b.path.empty()&&b.lit.empty());
            else CHECK(b.path.front()==0&&b.path.back()==v&&weight(b.graph,b.lit)==exact);
        }
        CHECK(apply(K::Rail,{T::Breadth,0,0},b).isEmpty());CHECK(b.path==bfsOrder(b.graph));
    }
}
static void trees(std::mt19937& rng){
    Board b=blank(K::Archive);std::set<int> keys;
    for(int test=0;test<10000;test++){
        int x=int(rng()%22);bool insert=rng()%2;
        auto error=apply(K::Archive,{insert?T::Store:T::Discard,x},b);
        if(error.isEmpty()){
            if(insert)CHECK(keys.insert(x).second);else CHECK(keys.erase(x));
        }else if(!insert)CHECK(!keys.count(x));
        else CHECK(keys.count(x)||b.leaves.size()==5);
        Numbers all;
        CHECK(validPages(b.leaves)&&b.values.size()+1==b.leaves.size());
        for(size_t i=0;i<b.leaves.size();i++){
            if(i)CHECK(b.leaves[i].front()==b.values[i-1]);
            all.insert(all.end(),b.leaves[i].begin(),b.leaves[i].end());
        }
        CHECK(all==Numbers(keys.begin(),keys.end()));
        int hi=int(rng()%22),lo=x;if(hi<lo)std::swap(hi,lo);
        CHECK(apply(K::Archive,{T::Range,hi,lo},b).isEmpty());
        CHECK(b.hits==Numbers(keys.lower_bound(lo),keys.upper_bound(hi)));
    }
    b=blank(K::Tree);
    for(auto op:{Operation{T::Demo},Operation{T::DeleteNode,5},Operation{T::RotateLeft,10},Operation{T::Paint,18}})
        CHECK(apply(K::Tree,op,b).isEmpty());
    CHECK(b.tree.audit({10,15,18}).isEmpty());
    CHECK(apply(K::Tree,{T::Scan},b).isEmpty()&&!b.status.isEmpty());
    keys=b.tree.keys();
    for(int i=0;i<5000;i++){
        int x=int(rng()%19);T op=std::array{T::AddNode,T::DeleteNode,T::RotateLeft,T::RotateRight,T::Paint,T::Find}[rng()%6];
        if(apply(K::Tree,{op,x},b).isEmpty()){
            if(op==T::AddNode)CHECK(keys.insert(x).second);
            if(op==T::DeleteNode)CHECK(keys.erase(x));
        }
        CHECK(b.tree.ordered()==Numbers(keys.begin(),keys.end()));
    }
}
static void texts(std::mt19937& rng){
    for(int j=0;j<1000;++j){
        Board b=blank(K::Telegraph);
        int n=int(rng()%10)+1,m=int(rng()%7)+1;
        for(int i=0;i<n;i++)CHECK(apply(K::Telegraph,{T::Text,int(rng()%3)},b).isEmpty());
        for(int i=0;i<m;i++)CHECK(apply(K::Telegraph,{T::Pattern,int(rng()%3)},b).isEmpty());
        Numbers all;
        for(int i=0;i<=n-m;i++)if(std::equal(b.pattern.begin(),b.pattern.end(),b.values.begin()+i))all.push_back(i+1);
        CHECK(apply(K::Telegraph,{T::Run},b).isEmpty()&&b.hits==all);
        int cost=b.comparisons;
        CHECK(apply(K::Telegraph,{T::Restart},b).isEmpty());
        for(int i=0;i<cost;i++)CHECK(apply(K::Telegraph,{T::Tick},b).isEmpty());
        CHECK(b.cursor==n&&b.hits==all&&cost<=2*n);
    }
}
static void storage(){
    for(int i=0;i<count;++i){
        K k=K(i);Workbook a;a.kind=k;auto& tape=a.current();
        CHECK(tape.append(k,{T::Demo}).isEmpty());
        CHECK(tape.append(k,{T::Clear}).isEmpty());
        CHECK(tape.seek(k,1));
        Workbook again;CHECK(again.decode(a.encode())&&again.encode()==a.encode());
        CHECK(again.current().board.status==tape.board.status);
        auto bad=a.encode();auto sheets=bad["sheets"].toArray();
        auto one=sheets.at(i).toObject();one["cursor"]=3;sheets[i]=one;bad["sheets"]=sheets;
        CHECK(!again.decode(bad)&&again.encode()==a.encode());
        one["cursor"]=0;one["moves"]=QJsonArray{QJsonArray{485,0,-1,-1}};sheets[i]=one;bad["sheets"]=sheets;
        CHECK(!again.decode(bad));
        CHECK(!tape.append(k,{T::Put,-1}).isEmpty()&&tape.moves.size()==2);
        CHECK(tape.append(k,{T::Demo}).isEmpty()&&tape.moves.size()==2&&tape.board.status==again.current().board.status);
    }
    Workbook book;auto& tape=book.current();
    for(int i=0;i<limit;i++)CHECK(tape.append(K::Stack,{T::Clear}).isEmpty());
    CHECK(!tape.append(K::Stack,{T::Clear}).isEmpty());
}
int main(int argc,char**argv){
    QCoreApplication app(argc,argv);
    std::mt19937 rng(39307);
    graphChecks();trees(rng);texts(rng);storage();
    auto b=blank(K::Hash);std::set<int> table;
    for(int i=0;i<4000;i++){
        int key=int(rng()%15);
        T op=std::array{T::Store,T::Find,T::Discard,T::Stride}[rng()%4];
        bool hit=table.count(key)>0;
        auto err=apply(K::Hash,{op,key},b);
        if(op==T::Store){CHECK(err.isEmpty()==(!hit&&table.size()<7));if(err.isEmpty())table.insert(key);}
        if(op==T::Discard){CHECK(err.isEmpty()==hit);if(err.isEmpty())table.erase(key);}
        if(op==T::Find)CHECK(!b.path.empty()&&(b.values[b.path.back()]==key)==hit);
        std::set<int> actual;for(int v:b.values)if(v>=0)actual.insert(v);
        CHECK(actual==table&&b.pattern.size()==table.size());
    }
    for(K k:{K::Stack,K::Queue,K::Heap,K::Chain}){
        b=blank(k);
        for(int x=1;x<=8;x++)CHECK(apply(k,{T::Put,x},b).isEmpty());
        CHECK(!apply(k,{T::Put,9},b).isEmpty()&&b.values.size()==8);
        if(k==K::Heap){
            CHECK(apply(k,{T::Build},b).isEmpty());
            while(!b.values.empty()){
                CHECK(std::is_heap(b.values.begin(),b.values.end()));
                CHECK(apply(k,{T::PopMax},b).isEmpty());
            }
        }else if(k==K::Chain){
            CHECK(apply(k,{T::Reverse},b).isEmpty()&&b.values.front()==8);
            CHECK(apply(k,{T::Cut,0,4},b).isEmpty()&&b.values.size()==7);
            CHECK(apply(k,{T::InsertAfter,9,2},b).isEmpty()&&b.values.at(3)==9);
        }else CHECK(apply(k,{T::Take},b).isEmpty()&&b.values.front()==(k==K::Stack?1:2));
    }
    b=blank(K::Chain);Numbers order;
    for(int i=0;i<5000;i++){
        int n=int(order.size()),at=n?int(rng()%n):-1,value=int(rng()%12);
        T tool=std::array{T::InsertAfter,T::Put,T::MoveFirst,T::Reverse,T::Cut}[rng()%5];
        const bool insert=tool==T::Put||tool==T::InsertAfter;
        const bool ok=(n||tool==T::Put)&&(!insert||(n<8&&!std::count(order.begin(),order.end(),value)));
        CHECK(apply(K::Chain,{tool,value,at},b).isEmpty()==ok);
        if(ok){
            if(insert)order.insert(order.begin()+(tool==T::Put?n:at+1),value);
            else if(tool==T::Cut)order.erase(order.begin()+at);
            else if(tool==T::Reverse)std::reverse(order.begin(),order.end());
            else std::rotate(order.begin(),order.begin()+at,order.begin()+at+1);
        }
        CHECK(order==b.values&&Numbers(b.chain.begin(),b.chain.end())==order);
    }
    std::printf("9 sandbox boards, all 1024 five-station graphs, %d checks.\n",checks);
}
