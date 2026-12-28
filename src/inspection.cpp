#include "inspection.h"
#include <functional>

namespace post {
TreeInspection::TreeInspection(const Tree& t){
    if(t.root<0){paths.emplace_back();ordered=t.nodes.empty();return;}
    BlackPath trace;
    int previous=-1;
    std::set<int> seen;
    std::function<void(int,bool,bool)> visit=[&](int key,bool right,bool red){
        if(key<0){
            trace.right=right;
            paths.push_back(trace);
            int i=int(paths.size())-1;
            if(trace.black<paths[shortest].black)shortest=i;
            if(trace.black>=paths[longest].black)longest=i;
            return;
        }
        if(!t.nodes.count(key)||!seen.insert(key).second){ordered=false;return;}
        const auto& node=t.nodes.at(key);
        if(trace.keys.empty())rootBlack=!node.red;
        if(red&&node.red&&redChild<0){redParent=trace.keys.back();redChild=key;}
        trace.black+=!node.red;
        trace.keys.push_back(key);
        visit(node.left,false,node.red);
        if(key<=previous)ordered=false;
        previous=key;
        visit(node.right,true,node.red);
        trace.keys.pop_back();
        trace.black-=!node.red;
    };
    visit(t.root,false,false);
    if(seen.size()!=t.nodes.size())ordered=false;
    if(paths.empty())paths.emplace_back();
}
} // namespace post
