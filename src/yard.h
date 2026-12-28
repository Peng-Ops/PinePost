#pragma once
#include "game.h"
#include <QJsonObject>
#include <forward_list>

namespace post::yard {
enum class Kind { Stack,Queue,Chain,Telegraph,Heap,Rail,Hash,Archive,Tree,Count };
constexpr int count=int(Kind::Count),limit=256;
enum class Tool {
    Clear,Demo,Put,Take,Look,Duplicate,Turn,Shuffle,InsertAfter,Cut,Reverse,MoveFirst,
    Text,Pattern,EraseText,ErasePattern,Tick,Run,Restart,
    Lift,Sink,Build,SwapUp,PopMax,
    Connect,Remove,Roads,Shortest,Breadth,
    Store,Find,Discard,Stride,Range,
    AddNode,DeleteNode,RotateLeft,RotateRight,Paint,Scan,Count
};
struct Operation {
    Tool tool=Tool::Clear;
    int value=0,at=-1,to=-1;
};
struct Button {Tool op;QString title,help;};
struct Station {
    QString title,scene,hint;
    int initial;
    std::vector<Button> tools;
};
const Station& station(Kind);
const Button& button(Tool);
bool usesValue(Tool);
bool allowed(Kind,Tool);
QString describe(Kind,Operation);
struct Board {
    Numbers values,pattern,pi,path,hits;
    // Stable node links drive the shunting yard. values is its display order.
    std::forward_list<int> chain;
    Tree tree;
    Graph graph;
    std::set<int> lit;
    std::vector<Numbers> leaves;
    int cursor=0,matched=0,comparisons=0;
    bool stride=false;
    QString status;
};
Board blank(Kind);
// A rejected operation leaves the entire board unchanged.
QString apply(Kind,Operation,Board&);
bool validPages(const std::vector<Numbers>&);
struct Tape {
    Board board;
    std::vector<Operation> moves;
    int pos=0;
    QString append(Kind,Operation);
    bool seek(Kind,int);
};
struct Workbook {
    Kind kind=Kind::Stack;
    std::array<Tape,count> entries;
    Workbook();
    Tape& current(){return entries.at(int(kind));}
    const Tape& current()const{return entries.at(int(kind));}
    QJsonObject encode()const;
    bool decode(const QJsonObject&);
};
} // namespace post::yard
