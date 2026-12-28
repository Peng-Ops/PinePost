#pragma once
#include <QStringList>
#include <array>
#include <vector>

namespace post {
// Uppercase A–Z is a fixed alphabet in the address book. Node 0 is the root.
// The table is immutable after construction, so the debugger can share it.
class AddressTrie {
public:
    struct Entry {
        std::array<int,26> children;
        int parent,depth,words=0;
        QChar letter;
        bool terminal=false;
        Entry(int up,int d,QChar ch):parent(up),depth(d),letter(ch){children.fill(-1);}
    };
    AddressTrie(const QStringList& words,int count);
    int size()const{return int(nodes.size());}
    const Entry& at(int id)const{return nodes.at(id);}
    int child(int id,QChar letter)const;
    int count(int id)const{return id<0?0:at(id).words;}
private:
    std::vector<Entry> nodes;
};
} // namespace post
