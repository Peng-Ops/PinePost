#include "express.h"
#include "journey.h"
#include <algorithm>
#include <functional>
#include <numeric>
#include <random>
namespace post {
namespace {
using O=Op;
using P=Puzzle;
struct Draw {
    std::mt19937 state;
    Draw(P puzzle,int code):state(12345217u+unsigned(puzzle)*65537u+unsigned(code)){}
    int pick(int low,int high){return low+int(state()%unsigned(high-low+1));}
    bool coin(){return pick(0,1)!=0;}
    template<typename T> void shuffle(std::vector<T>& a){
        for(int i=int(a.size())-1;i>=1;--i)std::swap(a[i],a[pick(0,i)]);
    }
    Numbers many(int n,int low=-9,int high=24){
        Numbers a;while(n--)a.push_back(pick(low,high));return a;
    }
    Numbers sorted(int n,int start=0,int end=99){
        Numbers a(end-start+1);std::iota(a.begin(),a.end(),start);
        shuffle(a);a.resize(n);std::sort(a.begin(),a.end());return a;
    }
};
const Level& rule(P puzzle){
    return *std::find_if(levels().begin(),levels().end(),[&](const Level& item){return item.puzzle==puzzle;});
}
void spliceTrain(Draw& d,Sample& t,Script& result){
    int n=d.pick(4,7);t.a=d.sorted(n,1,n);t.b=t.a;
    d.shuffle(t.a);d.shuffle(t.b);
    if(t.a==t.b)std::swap(t.b.front(),t.b.back());
    auto work=t.a;
    result.clear();
    for(int i=0;i<n;i++){
        if(work[i]==t.b[i])continue;
        int pos=int(std::find(work.begin()+i,work.end(),t.b[i])-work.begin());
        result.push_back({O::Unlink,work[pos-1]});
        result.push_back({O::Stitch,i?work[i-1]:0});
        std::rotate(work.begin()+i,work.begin()+pos,work.begin()+pos+1);
    }
}
void newShape(Draw& d,Sample& t,P p,Script& path){
    auto keys=d.sorted(d.pick(4,8),1,98);d.shuffle(keys);
    int next=0;
    std::function<int(int)> grow=[&](int n){
        if(!n)return -1;
        int k=keys[next++],left=n>=7?d.pick(2,n-2):d.pick(0,n-1);
        if(next==1&&p==P::ForestWalk)left=n-1;
        t.tree.nodes[k]={grow(left),grow(n-1-left)};return k;
    };
    t.tree.root=grow(int(keys.size()));
    if(p!=P::Inorder)return;
    path.clear();
    std::function<void(int)> walk=[&](int k){
        auto node=t.tree.nodes.at(k);
        if(node.left>=0){path.push_back({O::Left});walk(node.left);path.push_back({O::Parent});}
        path.push_back({O::Visit});
        if(node.right>=0){path.push_back({O::Right});walk(node.right);path.push_back({O::Parent});}
    };
    walk(t.tree.root);
    while(path.back().op==O::Parent)path.pop_back();
}
// Execute the relative red-black solution on an isolated tree. Convert only the
// executed primitive edits to concrete cards usable by the manual deletion puzzle.
Script physicalDeletion(const Sample& t){
    const auto& task=rule(P::Balance);
    auto& path=task.example;
    State s=start(task,t);
    Script result;
    while(!s.ended){
        auto c=path.at(s.pc);
        if(c.op==O::Extract)result.push_back({O::Erase,t.goal});
        if(c.op==O::TurnParent||c.op==O::TurnSibling){
            bool parent=c.op==O::TurnParent;
            int pivot=relative(s,parent?Ancestor:Brother);
            result.push_back({parent==s.gapLeft?O::RotateL:O::RotateR,pivot});
        }
        if(c.op==O::Inherit||c.op==O::PaintLight||c.op==O::PaintDark){
            int key=relative(s,c.op==O::Inherit?Brother:c.arg);
            bool red=c.op==O::Inherit?s.tree.nodes.at(relative(s,Ancestor)).red:c.op==O::PaintLight;
            if(key>=0&&s.tree.nodes.at(key).red!=red)result.push_back({red?O::Red:O::Black,key});
        }
        advance(task,t,path,s);
    }
    return result;
}
void shapedTree(const Level& l,Draw& d,Sample& t,Script& answer){
    P p=l.puzzle;
    if(l.chapter!=12){newShape(d,t,p,answer);return;}
    const Sample* original=&l.samples.front();
    bool reflect=d.coin();
    if(p==P::Erase||p==P::Balance){
        const auto& cases=rule(P::Balance).samples;
        int max=int(cases.size())-16;
        int index=d.pick(80,max);
        if(p==P::Erase){
            // Keep a mix of immediate red removals and repairs that need rotations.
            if(d.pick(1,4)!=1)for(int k=0;k<40;k++){
                auto& item=cases[index];
                if(item.tree.ordered().size()>3&&physicalDeletion(item).size()>1)break;
                index=d.pick(80,max);
            }
        }
        original=&cases[index];
    }
    auto keys=d.sorted(int(original->tree.nodes.size()),1,98);
    if(reflect)std::reverse(keys.begin(),keys.end());
    std::map<int,int> map{{-1,-1}};int j=0;
    for(int key:original->tree.ordered())map[key]=keys.at(j++);
    t.tree.root=map.at(original->tree.root);t.goal=map.at(original->goal);
    for(auto [key,node]:original->tree.nodes){
        if(reflect)std::swap(node.left,node.right);
        t.tree.nodes[map.at(key)]={map.at(node.left),map.at(node.right),node.red};
    }
    if(p==P::Erase)answer=physicalDeletion(t);
    else if(!l.fixedCursor())for(auto& c:answer){
        if(def(c.op).arg==Arg::Node)c.arg=map.at(c.arg);
        if(reflect&&(c.op==O::RotateL||c.op==O::RotateR))c.op=c.op==O::RotateL?O::RotateR:O::RotateL;
    }
}
void routeMap(Draw& d,Sample& t,P p,Script& path){
    // Keep the geographical positions readable. Pick a spanning backbone
    // then optionally add cross-links, with ties in the fares allowed.
    std::vector<std::pair<int,int>> links{{0,1},{0,2},{1,2},{1,3},{2,3},{2,4},{3,4}};
    if(p==P::Districts){
        int i=d.pick(0,2);
        if(d.coin())links.erase(links.begin()+i);
    }else{
        if(d.coin())links.erase(links.begin()+d.pick(0,2));
        if(d.coin())links.erase(links.end()-1-d.pick(0,1));
    }
    d.shuffle(links);
    if(p==P::Districts)path.clear();
    for(auto [a,b]:links){
        t.graph.push_back({a,b,d.pick(1,18)});
        if(p==P::Districts&&((a<3)==(b<3)))path.push_back({O::Join,int(t.graph.size())-1});
    }
    if(p==P::Routes)path=rule(P::Kruskal).example;
}
void messages(Draw& d,Sample& t,P p){
    int n=d.pick(5,8);
    if(p==P::Brackets){
        if(d.coin()){
            while(n>1){
                auto where=t.a.begin()+d.pick(0,int(t.a.size()));
                t.a.insert(where,{'(',')'});n-=2;
            }
        }else{
            while(n--)t.a.push_back(d.coin()?'(':')');
        }
    }else if(p==P::Filter||p==P::Cascade){
        auto target=p==P::Filter?'X':'B';
        t.a=d.many(n,'A',p==P::Filter?'L':'D');
        for(int j=d.pick(1,4);j>0;--j)t.a[d.pick(0,n-1)]=target;
    }else{
        int length=d.pick(1,3);
        auto riff=d.many(length,'A','D');
        for(int i=0;i<n;i++)t.a.push_back(riff[i%length]);
        if(d.coin())t.a[d.pick(1,n-1)]=d.pick('A','C');
        if(p==P::Match){
            int m=d.pick(1,std::min(4,n-1));
            int pos=d.pick(0,n-m);t.b=Numbers(t.a.begin()+pos,t.a.begin()+pos+m);
        }
    }
}
void makeNumbers(Draw& d,Sample& t,const Level& l,Script& answer){
    auto p=l.puzzle;int n=d.pick(4,8);
    switch(p){
    case P::Fold:t.a=d.many(n,0,99);break;
    case P::Pairs:t.a=d.many(2*d.pick(2,4));break;
    case P::NoZero:
        t.a=d.many(n);t.a[d.pick(0,n/2-1)]=0;t.a[d.pick(n/2,n-1)]=0;break;
    case P::Weave:
        t.a=d.many(n);t.a[0]=d.pick(1,9)*2;t.a.back()=1+2*d.pick(0,9);break;
    case P::Splice:spliceTrain(d,t,answer);break;
    case P::MinStack:{
        int depth=0;
        for(int i=0;i<n;i++)if(depth&&(i==n-1||d.pick(0,2)==0)){
            t.a.push_back(0);--depth;
        }else{t.a.push_back(d.pick(1,12));++depth;}
        break;
    }
    case P::Runs:case P::Huffman:t.a=d.many(d.pick(4,6),1,18);break;
    case P::Weighted:
        for(int i=0;i<n;i++){t.a.push_back(d.pick(1,6));t.b.push_back(d.pick(1,6));}break;
    case P::Topo:{
        auto order=d.sorted(5,1,5);d.shuffle(order);std::vector<std::pair<int,int>> pairs;
        for(int i=0;i<4;i++)for(int j=i+1;j<5;j++)pairs.emplace_back(order[i],order[j]);
        d.shuffle(pairs);
        for(int i=0;i<n;i++){t.a.push_back(pairs[i].first);t.b.push_back(pairs[i].second);}
        break;
    }
    case P::Compress:{
        n=d.pick(4,7);auto order=d.sorted(n,0,n-1);d.shuffle(order);
        t.a.resize(n);
        for(int i=0;i<n;i++)t.a[order[i]]=order[i==0?0:i<4?i-1:d.pick(0,i-1)];
        t.goal=order[3];break;
    }
    case P::Sort:t.a=d.many(4);break;
    case P::InsertSort:case P::Heap:t.a=d.many(d.pick(4,7));break;
    case P::Merge:case P::ThreeWay:{
        auto& a=t.a;auto& b=t.b;auto& c=t.c;
        int k=p==P::Merge?0:d.pick(1,3);
        int j=d.pick(1,7-k);
        a=d.many(8-k-j);b=d.many(j);c=d.many(k);
        for(auto item:{&a,&b,&c})std::sort(item->begin(),item->end());
        break;
    }
    case P::Selection:t.a=d.many(8,0,29);break;
    case P::Hash:case P::HashStride:{
        int base=d.pick(0,25);
        t.a=d.many(d.pick(4,7),0,88);t.a[0]=base;t.a[2]=base+7*d.pick(1,8);break;
    }
    case P::Search:t.a=d.sorted(d.pick(5,7));t.goal=t.a[d.pick(0,int(t.a.size())-1)];break;
    case P::Lower:{
        t.a=d.many(n,1,17);t.a[0]=t.a[1];t.goal=d.coin()?t.a[0]:d.pick(1,18);
        std::sort(t.a.begin(),t.a.end());break;
    }
    case P::Postings:{
        t.a=d.sorted(d.pick(3,7),0,12);t.b=d.sorted(d.pick(3,7),0,12);break;
    }
    case P::Directory:{
        t.a=d.sorted(n);t.goal=t.a[d.pick(0,n/2-1)];t.limit=t.a[d.pick(n/2,n-1)];break;
    }
    case P::BTree:{
        auto keys=d.sorted(8);
        t.goal=keys[d.pick(0,7)];t.a={keys[2],keys[5]};
        for(int i:{0,1,3,4,6,7})t.b.push_back(keys[i]);
        break;
    }
    case P::BPlus:{
        auto keys=d.sorted(7);auto it=keys.begin()+d.pick(0,6);t.goal=*it;keys.erase(it);
        t.a={keys[0],keys[1],keys[2]};t.b={keys[3],keys[4],keys[5]};break;
    }
    case P::Trie:{
        auto keys=d.sorted(5,'A','S');d.shuffle(keys);
        auto letter=[&](int k){return QString(QChar(keys[k]));};
        auto a=letter(0),b=letter(1),c=letter(2);
        t.words={a,a+b,a+b+c,a+c,b+c,b+a,a,b,a+b,letter(4)};t.goal=6;break;
    }
    case P::Fenwick:
        t.a=d.many(n);t.b={d.pick(1,n/2),d.pick(1,16)*(d.coin()?1:-1),d.pick(n/2+1,n)};break;
    default:t.a=d.many(n);break;
    }
}
} // namespace
Express makeExpress(const Level& l,int code){
    Express bag;
    if(code<1||code>9999)return bag;
    Draw draw(l.puzzle,code);bag.code=code;bag.solution=l.example;
    Sample t;
    if(l.tree())shapedTree(l,draw,t,bag.solution);
    else if(l.graph())routeMap(draw,t,l.puzzle,bag.solution);
    else if(l.text())messages(draw,t,l.puzzle);
    else makeNumbers(draw,t,l,bag.solution);
    // Generated challenges must also be editable as ordinary workshop inputs.
    if(!decodeSample(l,sampleText(l,t),bag.input).isEmpty())return {};
    if(!judge(l,bag.input,simulate(l,bag.input,bag.solution)).isEmpty())return {};
    return bag;
}
QString expressName(int code){
    return QString("加急 %1").arg(code,4,10,QChar('0'));
}
} // namespace post
