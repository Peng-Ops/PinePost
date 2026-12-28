#pragma once

#include "trie.h"
#include <memory>
#include <QByteArray>
#include <QSet>
#include <QString>
#include <QStringList>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace post {
using Numbers = std::vector<int>;
constexpr int maxLines = 48;
constexpr int stepLimit = 512;
constexpr int pageSize = 3;
constexpr int infinity = 9999;
constexpr int current = -1;
enum class Puzzle {
    Delivery, HeadToTail, Pairs, Reverse, Filter, Inorder, Districts,
    Routes, Kruskal, Sort, Merge, Search, Directory, Repair, Erase, Mirror,
    NoZero, Total, Splice, ReverseLinks, Weave, Brackets, Prefix, Match,
    Preorder, Postorder, ForestWalk, Compress, Breadth, Shortest, InsertSort, Heap,
    ThreeWay, Runs, Lower, Hash, BTree, BPlus, Trie, AVL, Splay, Balance,
    Fold,Runner,MinStack,Cascade,Huffman,Weighted,
    Topo,Partition,Selection,HashStride,Postings,Fenwick, PuzzleCount
};
enum class Op {
    In, Out, Shift, Push, Pop, Top, Drop, Jump, Empty, IsX, End,
    Visit, Home, Pick, Left, Right, Parent, Sibling, Erase, RotateL,
    RotateR, Red, Black, IsLeft, Join, Add, Remove, Cheapest, Linked, AddPicked,
    Compare, Swap, Ordered, FirstA, ReadA, ReadB, Middle, Less, More,
    Low, High, Report, Seek, Next, Record, Past,
    Zero, Sum, SendSum, Unlink, Stitch, SaveNext, ReverseLink, MovePrev, MoveNext, Nil,
    Enqueue, Dequeue, Odd, Open, StackEmpty, Yes, No,
    EqualChar, Base, Fallback, Grow, SaveBorder, Matched, EmitMatch, AdvanceChar,
    HoldNode, TakeNode, GoLeft, GoRight, CallLeft, CallRight, Return, Child, Peer,
    RootTest, Trace, MarkRoot, Restart, Flatten,
    TakeTown, NextTown, Seen, BookTown, Lightest, Shorter, Relax,
    InPlace, Slide, NextItem, LargerChild, HasLarger, Sink, NextHeap,
    FirstAC, FirstBC, ReadC, SmallRun, SetRun, Fuse,
    Boundary, HashStart, Used, Probe, Deposit, IndexHit, KeyLess, PageNext, Descend,
    Locate, LeafAdd, Overflow, SplitLeaf, Publish,
    LetterDown, WordEnd, CountWord, NewWord,
    Extract, Enough, GapRed, BroRed, NearRed, FarRed, PaintDark, PaintLight,
    Inherit, TurnParent, TurnSibling, Bubble,
    Half,Tally,SendTally,FastNear,FastOne,SlowOne,SendMiddle,
    IsMin,KeepMin,NewMin,RemoveTop,SendMin,IsB,IsC,
    AboveA,WipePair,ChooseTree,LightTree,Bind,Duo,UpA,
    UpB,Together,Heavier,MountA,MountB,Ready,Assign,
    Dispatch,Arcs,Reduce,AtPivot,AtMost,Exchange,ShiftCut,
    Scan,Dry,Frozen,LightItem,PutItem,OutOfOrder,Freeze,
    Thaw,Stride,SkipBy,AnyEnd,SameHead,LeftFirst,SkipA,
    SkipB,LogA,UpdateHere,Beyond,ChangeBlock,BitUp,QueryHere,
    Reached,AddBlock,BitDown, Count
};
enum class Arg { None, Line, Node, Edge, Pair, Link, Run, Role };
enum class Ink { Teal, Orange, Blue, Rose, Plum };
struct Definition {
    const char *name, *code, *help;
    Arg arg;
    Ink ink;
};
const Definition &def(Op op);
struct Card {
    Op op;
    int arg = current;  // Zero-based jump line / edge / adjacent pair, or actual key.
    bool operator==(const Card &b) const { return op == b.op && arg == b.arg; }
};
using Script = std::vector<Card>;
struct Node {
    int left = -1, right = -1;
    bool red = false;
};
struct Tree {
    int root = -1;
    std::map<int, Node> nodes;
    int parent(int key) const;
    int sibling(int key) const;
    std::set<int> keys() const;
    Numbers ordered() const;
    int rotate(int key, bool left); // Returns new local root or -1.
    int erase(int key); // Ordinary BST removal, no hidden balancing.
    QString audit(const std::set<int>& expected) const;
};
struct Edge { int a, b, w; };
using Graph = std::vector<Edge>;
constexpr int towns = 5;
struct Sample {
    Numbers a, b;
    Tree tree;
    Graph graph;
    int goal = -1;
    int limit = -1;
    Numbers c;
    QStringList words;
    int budget=0,deadline=0; // Dual constraints for the rescue line only.
};
struct Level {
    Puzzle puzzle;
    int chapter;
    QString title, topic, brief, hint, story;
    std::vector<Op> palette;
    Script starter, example;
    std::vector<Sample> samples;
    int parLines, parWork;
    bool allows(Op op) const;
    bool tree() const;
    bool graph() const;
    bool mail() const;
    bool usesStack() const;
    bool text() const;
    bool sort() const;
    bool rb() const;
    bool fixedCursor() const;
    bool network() const;
    bool merge() const;
    bool editable() const;
    bool extended() const {return puzzle>=Puzzle::Fold&&puzzle<Puzzle::PuzzleCount;}
    bool recursive() const;
};
const std::vector<Level> &levels();
// Check whether a saved argument refers to an object in the *initial* data.
// Runtime preconditions (e.g. a node was already removed) are checked separately.
QString argumentIssue(const Level&,const Sample&,int lines,Card);
struct State {
    int pc = 0, last = -1, steps = 0, work = 0, peak = 0;
    bool ended = false;
    QString error, message;
    Numbers a, b, c, out, stack, queue;
    // List node 0 is the sentinel. KMP and search keep their own progress.
    Numbers next, table, trail;
    int prev = -1, cached = -1, held = -1, border = 0, item = 0;
    int counter = 0, neighbour = -1;
    std::vector<Numbers> pages;
    // The extra black is a location, even when the replacement is NIL.
    int gap = -1, gapParent = -1;
    bool gapLeft = false, debt = false;
    std::optional<int> hand;
    int cursor = -1, lo = 0, hi = -1;
    Tree tree;
    std::set<int> links, tried;
    int chosen = -1;
    bool reported = false;
    std::shared_ptr<const AddressTrie> addresses;
    QSet<QByteArray> loops; // Owned only by the live machine during playback.
    QByteArray addedKey; // At most one new checkpoint per instruction.
};
enum Role { Gap, Ancestor, Brother, Nephew, Distant };
int relative(const State&,int role);
QString roleName(int role);
Numbers traversal(const Tree&,Puzzle);
Numbers sortedNeighbours(const Graph&,int town);
Numbers bfsOrder(const Graph&);
Numbers distances(const Graph&);
int optimalMerge(Numbers runs);
int heightOf(const Tree&,int id);
QString avlAudit(const Tree&,const std::set<int>& expected);
std::vector<Sample> rbCases(int maxNodes);
int workScore(const Level&,const State&);
QString metric(const Level&);
void initAdvanced(const Level&,const Sample&,State&);
bool advancedOp(const Level&,const Sample&,Card,State&);
Numbers expectedAdvanced(const Level&,const Sample&);
std::optional<QString> auditAdvanced(const Level&,const Sample&,const State&);
State start(const Level&, const Sample&);
Numbers goal(const Level&, const Sample&);
QString value(const Level&, int number);
QString series(const Level&, const Numbers&, const QString &sep = "  ");
QString edgeName(const Graph&, int id);
int weight(const Graph&, const std::set<int>&);
int optimum(const Graph&);
bool connected(const Graph&, const std::set<int>&, int u, int v);
QString edgeStatus(const Graph&, const std::set<int>&);
void advance(const Level&, const Sample&, const Script&, State&);
void recordStep(const Level&,const Sample&,const Script&,State&,std::vector<State>& history);
bool rewindTo(int steps,State&,std::vector<State>& history);
State simulate(const Level&, const Sample&, const Script&);
QString judge(const Level&, const Sample&, const State&);
struct Verdict {
    bool passed = false;
    int maxWork=0, maxSteps=0;
    int checked = 0, index = -1;
    QString reason;
};
Verdict verify(const Level&, const Script&);
void insertCard(Script&, int at, Card);
void removeCard(Script&, int at);
void moveCard(Script&, int from, int to);
} // namespace post
