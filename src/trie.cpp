#include "trie.h"
#include <algorithm>
namespace post {
AddressTrie::AddressTrie(const QStringList& words,int count){
    nodes.emplace_back(-1,0,QChar());
    for(int i=0;i<std::min(count,int(words.size()));++i){
        const QString& word=words.at(i);
        if(!std::all_of(word.begin(),word.end(),[](QChar c){return c>='A'&&c<='Z';}))continue;
        int v=0;
        for(auto c:word){
            const int k=c.unicode()-'A';
            int next=nodes[v].children[k];
            if(next<0){
                next=size();
                nodes[v].children[k]=next;
                int depth=nodes[v].depth+1;
                nodes.emplace_back(v,depth,c);
            }
            v=next;
        }
        if(nodes[v].terminal)continue;
        nodes[v].terminal=true;
        for(;v>=0;v=nodes[v].parent)++nodes[v].words;
    }
}
int AddressTrie::child(int id,QChar c)const{
    if(id<0||id>=size()||c<'A'||c>'Z')return -1;
    return at(id).children[c.unicode()-'A'];
}
} // namespace post
