#include "game.h"
#include <algorithm>

// Enumerate ordered, colored trees by combining equal-black-height subtrees.
// This generator does not invoke Tree::audit or the deletion interpreter.
namespace post {
namespace {
struct Shape {Tree tree;int blackHeight=1;};
std::vector<std::vector<Shape>> generate(int n){
    std::vector<std::vector<Shape>> shapes(n+1);shapes[0].push_back({});
    for(int total=1;total<=n;++total){
        for(int left=0;left<total;++left){
            int key=left+1;
            for(auto& a:shapes[left])for(auto& b:shapes[total-left-1]){
                if(a.blackHeight!=b.blackHeight)continue;
                for(bool red:{false,true}){
                    if(red&&((a.tree.root>=0&&a.tree.nodes.at(a.tree.root).red)||(b.tree.root>=0&&b.tree.nodes.at(b.tree.root).red)))continue;
                    Tree t=a.tree;
                    auto offset=[&](int id){return id<0?-1:key+id;};
                    for(auto& [k,v]:b.tree.nodes)t.nodes.emplace(k+key,Node{offset(v.left),offset(v.right),v.red});
                    t.nodes[key]={a.tree.root,offset(b.tree.root),red};
                    t.root=key;
                    shapes[total].push_back({std::move(t),a.blackHeight+int(!red)});
                }
            }
        }
    }
    return shapes;
}
}
std::vector<Sample> rbCases(int maxNodes){
    std::vector<Sample> tests;
    // A near-red nephew makes the first inspection require both rotations.
    Sample example;example.goal=5;example.tree={10,{{10,{5,15}},{5,{}},{15,{12,-1}},{12,{-1,-1,true}}}};
    tests.push_back(example);
    auto shapes=generate(std::clamp(maxNodes,1,10));
    for(size_t size=1;size<shapes.size();size++)for(const Shape& shape:shapes[size]){
        auto& t=shape.tree;
        if(t.nodes.at(t.root).red)continue;
        for(auto& entry:t.nodes){
            Sample sample;sample.tree=t;sample.goal=entry.first;tests.push_back(std::move(sample));
        }
    }
    // Propagating a deficit through three black levels cannot occur at n <= 7.
    Tree tall{8,{{8,{4,12}},{4,{2,6}},{12,{10,14}},{2,{1,3}},{6,{5,7}},{10,{9,11}},
        {14,{13,15}},{1,{}},{3,{}},{5,{}},{7,{}},{9,{}},{11,{}},{13,{}},{15,{}}}};
    for(int target=1;target<=15;target++){
        Sample s;s.tree=tall;s.goal=target;tests.push_back(s);
    }
    return tests;
}
} // namespace post
