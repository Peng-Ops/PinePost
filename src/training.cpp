#include "training.h"
#include <algorithm>

namespace post {
int repairFamily(const State& s){
    auto red=[&](int role){
        int k=relative(s,role);
        return k>=0&&s.tree.nodes.at(k).red;
    };
    if(!s.debt||s.gapParent<0||red(Gap))return 0;
    if(red(Brother))return 1;
    if(red(Distant))return 4;
    if(red(Nephew))return 3;
    // A black parent below the root needs another round after the first push.
    if(!red(Ancestor)&&s.gapParent!=s.tree.root)return 5;
    return 2;
}
TrainingSet::TrainingSet(const Level& l):groups{{
    {"起点与收尾","无缺黑、补位在根或补位为红","先判断是否还需要修复。补位为红时把它染黑。",{}},
    {"红兄弟","兄弟为红，两个侄节点都是黑色","改变兄弟与父的颜色，旋转父节点，再看新的兄弟。",{}},
    {"两侄皆黑","兄弟与两侄都黑，上移一次即可收尾","把兄弟染红，缺口交给父节点，再检查是否到了根或红点。",{}},
    {"近侄为红","兄弟黑，近侄红，远侄黑","交换近侄和兄弟的颜色，旋转兄弟。新的远侄是什么颜色？",{}},
    {"远侄为红","兄弟黑，远侄红，近侄颜色不限","让兄弟承接父色，父和远侄染黑，旋转父节点。",{}},
    {"缺黑上移","父也为黑且不在根，至少再检查一层","缺口上移后要回到判断处，不能假定新的兄弟和上次一样。",{}}
}}{
    const Script erase{{Op::Extract}};
    for(int i=0;i<int(l.samples.size());++i){
        auto s=simulate(l,l.samples[i],erase);
        int family=repairFamily(s);
        groups.at(family).indices.push_back(i);
        labels.push_back(family);
    }
}
const TrainingSet& training(){
    static const auto data=[](){
        const auto& all=levels();
        auto last=std::find_if(all.begin(),all.end(),[](auto& l){return l.puzzle==Puzzle::Balance;});
        return TrainingSet(*last);
    }();
    return data;
}
} // namespace post
