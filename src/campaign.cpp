#include "lessons.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace post {
namespace {
using P=Puzzle;
using O=Op;
using Batch=std::vector<Sample>;
Sample pack(Numbers a,Numbers b={},Numbers c={}){
    Sample s;s.a=std::move(a);s.b=std::move(b);s.c=std::move(c);return s;
}
Batch bags(std::initializer_list<Numbers> list){
    Batch result;for(auto a:list)result.push_back(pack(a));return result;
}
Sample query(Numbers a,int g){Sample s=pack(a);s.goal=g;return s;}
Numbers letters(const char *str){Numbers a;while(*str)a.push_back(*str++);return a;}
Sample word(const char *s,const char *w=""){return pack(letters(s),letters(w));}
Sample tree(int root,std::map<int,Node> nodes,int goal=-1){Sample s;s.goal=goal;s.tree={root,std::move(nodes)};return s;}
Sample page(Numbers keys,Numbers values,int goal){Sample s=pack(keys,values);s.goal=goal;return s;}
Sample names(QStringList records,QStringList prefixes){
    Sample s;s.goal=records.size();s.words=records+prefixes;return s;
}
Batch mapCases(){
    Batch tests;
    for(auto w:std::vector<std::array<int,7>>{{2,4,1,5,3,6,3},{9,2,4,1,5,3,6},{3,3,3,3,3,3,3},{9,1,6,2,3,8,1},{5,4,1,6,3,2,7},{2,1,4,1,2,3,4}}){
        Sample s;s.graph={{0,1,w[0]},{0,2,w[1]},{1,2,w[2]},{1,3,w[3]},{2,3,w[4]},{2,4,w[5]},{3,4,w[6]}};
        tests.push_back(s);
    }
    return tests;
}
}
std::vector<Level> expandCampaign(std::vector<Level> old){
    std::vector<Level> out;
    auto keep=[&](P p){
        for(auto& l:old)if(l.puzzle==p){out.push_back(std::move(l));return;}
        throw std::logic_error("Unknown mission");
    };
    auto add=[&](Level l){out.push_back(std::move(l));};
    // 01  An infinite stream and a finite number of registers.
    keep(P::Delivery);
    add({P::NoZero,1,"空白票","线性扫描",
        "票号是 0 的信留在站里。其余信件原样寄出，不要漏掉负数。",
        "收信后判断手里是不是 0。两条路各自腾出双手，再回到收信处。",
        "有几封信连号码都没打上。岑伯说，先扔进废纸篓，明天他来补票。",
        {O::In,O::Out,O::Zero,O::Drop,O::Jump,O::End},
        {{O::In}},{{O::In},{O::Zero,4},{O::Out},{O::Jump,0},{O::Drop},{O::Jump,0}},
        bags({{2,0,5,0,-1},{0,0,0},{4},{-3,0,0,2,7},{},{1,2,3,4,5,6,7,8}}),6,21});
    add({P::Total,1,"夜班小计","常数空间",
        "累加整袋票款，只寄出一个总数。退款是负数，空袋也要寄出 0。",
        "先看箱子，再决定是收信还是报总数。空箱直接收信会结束，来不及报数。",
        "售票员要核对钱匣。把每笔退款也算上，收据别写满一张纸。",
        {O::In,O::Out,O::Sum,O::SendSum,O::Empty,O::Jump,O::End},
        {},{{O::Empty,4},{O::In},{O::Sum},{O::Jump,0},{O::SendSum}},
        bags({{4,-2,5,1,3},{},{0},{-5,-1,-8},{1,-1},{9,9,9,9,9,9,9,9}}),5,22});
    // 02  Link operations and an in-place reversal.
    keep(P::HeadToTail);
    add({P::Splice,2,"换挂车厢","单链表 · 摘接",
        "把 2、3 号车厢按原先次序挂到末尾。每次只允许摘下一节，0 号是车头。",
        "先摘下 1 后面的 2，挂到 5 后。再摘下 1 后面的 3，挂到 2 后。摘接时节点编号不变。",
        "河岔站的短站台容不下整列车。两节货厢得先调到尾部。",
        {O::Unlink,O::Stitch,O::End},{},{{O::Unlink,1},{O::Stitch,5},{O::Unlink,1},{O::Stitch,2}},
        {pack({1,2,3,4,5},{1,4,5,2,3})},4,4});
    add({P::ReverseLinks,2,"车头调向","原地反转链表",
        "不换车厢，只改后继指针。最终从 P 出发应能按相反顺序走完整列，C 为空。",
        "在改箭头前把原来的下一节存在 T 里。然后让 C 指向 P，更新 P 和 C。每轮都先检查 C 是否为空。",
        "调车场的转盘冻住了。岑伯递来三枚磁扣，让小栗自己把车头调过来。",
        {O::SaveNext,O::ReverseLink,O::MovePrev,O::MoveNext,O::Nil,O::Jump,O::End},
        {},{{O::Nil,6},{O::SaveNext},{O::ReverseLink},{O::MovePrev},{O::MoveNext},{O::Jump,0},{O::End}},
        bags({{5,2,8,1},{7},{},{3,3,2,2},{1,2,3,4,5,6},{-3,7}}),7,26});
    // 03  The order of arrival matters.
    keep(P::Pairs);keep(P::Reverse);
    add({P::Weave,3,"两条街","队列 · 稳定划分",
        "偶数先寄，奇数后寄。两组内部都要按原来的先后顺序投递。",
        "把奇数排进候车队，偶数当场寄出。确认收件箱空了，再反复从队首取信。",
        "沿河的是偶数门牌。桥对面的奇数门牌要等摆渡船，先来的先上船。",
        {O::In,O::Out,O::Enqueue,O::Dequeue,O::Odd,O::Empty,O::Jump,O::End},
        {},{{O::Empty,7},{O::In},{O::Odd,5},{O::Out},{O::Jump,0},{O::Enqueue},{O::Jump,0},{O::Dequeue},{O::Out},{O::Jump,7}},
        bags({{3,6,7,2,0,9},{},{7},{2,4,6},{1,3,5,7},{4,-3,2,-1,-4},{3,2,3,2}}),10,3});
    add({P::Brackets,3,"封条成对","括号匹配",
        "每个左括号都要有后来的右括号与它配对。整串合法盖合格章，否则盖退件章。",
        "遇到左括号就入栈。右括号先丢弃，若栈已空可立即拒绝，否则弹出并丢弃配对的左括号。末尾再查一次栈。",
        "码头的包裹拆一次就得封一次。要是先拆了个没封过的包，赶快拦下它。",
        {O::In,O::Push,O::Pop,O::Drop,O::Open,O::Empty,O::StackEmpty,O::Yes,O::No,O::Jump},
        {},{{O::Empty,10},{O::In},{O::Open,8},{O::Drop},{O::StackEmpty,11},{O::Pop},{O::Drop},{O::Jump,0},
            {O::Push},{O::Jump,0},{O::StackEmpty,12},{O::No},{O::Yes}},
        {word("(()())"),word("())"),word(")(()"),word(""),word("("),word("()()"),word("((()))"),word("(()"),word(")"),word("())(")},13,2});
    // 04  The prefix table is exposed, including the fallback on a full match.
    keep(P::Filter);
    add({P::Prefix,4,"回声电报","KMP · 前缀表",
        "写出每个前缀的最长相等真前后缀长度 π。首项已填 0，从第二个字母开始。",
        "若 a[i] 等于 a[j]，先把 j 加一再写表。失配且 j 大于 0 就沿表回退重试。j 已经是 0 才直接写 0。",
        "电报机总爱重打前面几个字。阿沫在纸带上圈出了第一处重影。",
        {O::EqualChar,O::Base,O::Fallback,O::Grow,O::SaveBorder,O::Jump,O::End},
        {{O::EqualChar,0}},{{O::EqualChar,4},{O::Base,5},{O::Fallback},{O::Jump,0},{O::Grow},{O::SaveBorder},{O::Jump,0}},
        {word("ABABACA"),word("AA"),word("ABCD"),word("AAAAAB"),word("AABAABAA"),word("AABAAA"),word("ABACABA")},7,10});
    add({P::Match,4,"重叠的呼号","KMP · 全部匹配",
        "找出呼号在电报中的每一次出现。位置从 1 开始，重叠的匹配也要记录。",
        "相同就延长前缀。整词命中后记下起点，沿前缀表回退一次再前进。失配时，只有 j 为 0 才能跳过当前字符。",
        "港口反复呼叫 ABA。阿沫说，最后一个 A 也许就是下一声的开头。",
        {O::EqualChar,O::Base,O::Fallback,O::Grow,O::Matched,O::EmitMatch,O::AdvanceChar,O::Jump,O::End},
        {},{{O::EqualChar,4},{O::Base,9},{O::Fallback},{O::Jump,0},{O::Grow},{O::Matched,7},
            {O::Jump,9},{O::EmitMatch},{O::Fallback},{O::AdvanceChar},{O::Jump,0}},
        {word("ABABABA","ABA"),word("AAAA","AA"),word("AAAAAB","AAB"),word("CABABC","ABC"),
         word("ABC","D"),word("A","A"),word("BAAA","BAAAA"),word("AABAABAA","AABAA")},11,7});
// 05  A fixed walking tour, a saved path and a real call stack.
    keep(P::Inorder);
    Batch woods{
        tree(8,{{8,{4,2}},{4,{1,7}},{2,{-1,3}},{1,{}},{7,{}},{3,{}}}),
        tree(3,{{3,{}}}),
        tree(6,{{6,{-1,4}},{4,{5,-1}},{5,{}}}),
        tree(1,{{1,{2,3}},{2,{4,-1}},{3,{5,6}},{4,{}},{5,{}},{6,{}}}),
        tree(7,{{7,{4,-1}},{4,{3,-1}},{3,{2,-1}},{2,{}}})};
    add({P::Preorder,5,"沿途留记","二叉树 · 非递归前序",
        "按根、左、右寻访每一棵树。只能用一个栈记下回来的路。",
        "遇到节点先访问并入栈，再一直向左走。遇到空指针就弹栈，改走弹出节点的右边。栈也空时结束。",
        "岔路太多。小栗把走过的门牌一张张夹在帽檐上。",
        {O::Visit,O::HoldNode,O::TakeNode,O::GoLeft,O::GoRight,O::Nil,O::StackEmpty,O::Jump,O::End},
        {},{{O::Nil,5},{O::Visit},{O::HoldNode},{O::GoLeft},{O::Jump,0},{O::StackEmpty,9},
            {O::TakeNode},{O::GoRight},{O::Jump,0},{O::End}},woods,10,3});
    add({P::Postorder,5,"最后熄灯","二叉树 · 递归后序",
        "让同一段程序在每棵子树上重跑。先拜访左树和右树，最后才到根。",
        "递归会替你跳过空孩子。把两次调用排在访问之前，每次访问后都要返回。",
        "山林里的看守要确认两边的小屋都熄了灯，才肯关自己的窗。",
        {O::Visit,O::CallLeft,O::CallRight,O::Return,O::End},{},
        {{O::CallLeft},{O::CallRight},{O::Visit},{O::Return}},woods,4,2});
    // 06  General trees and disjoint sets.
    add({P::ForestWalk,6,"一排小屋","树 · 孩子兄弟表示",
        "从总局出发，先访问本站，再递归走完孩子，最后处理同一排的下一站。",
        "实线通向第一个孩子，横向的线通往下一个兄弟。把访问放在两次递归前面，并记得返回。",
        "林务局画的图很省纸。每户只认得自家第一个孩子和隔壁的邻居。",
        {O::Child,O::Peer,O::Visit,O::Return,O::End},{},
        {{O::Visit},{O::Child},{O::Peer},{O::Return}},
        {tree(3,{{3,{1,-1}},{1,{6,2}},{2,{-1,5}},{5,{}},{6,{-1,4}},{4,{}}}),
         tree(1,{{1,{3,-1}},{3,{-1,2}},{2,{4,-1}},{4,{}}}),tree(2,{{2,{}}}),
         tree(4,{{4,{8,-1}},{8,{-1,5}},{5,{-1,3}},{3,{-1,2}},{2,{}}})},4,4});
    keep(P::Districts);
    add({P::Compress,6,"抄近路","并查集 · 路径压缩",
        "从标记处沿父指针找到根。把这条路径上每个节点直接连到根，其余指针保持不变。",
        "先沿父指针找到自指的根，记下它。回到起点，重复压缩一步，直到游标再次到根。",
        "一封问路信被来回转了好几手。下回再有人问，把能直达的地址写在信封上。",
        {O::Trace,O::RootTest,O::MarkRoot,O::Restart,O::Flatten,O::Jump,O::End},
        {},{{O::RootTest,3},{O::Trace},{O::Jump,0},{O::MarkRoot},{O::Restart},{O::RootTest,8},{O::Flatten},{O::Jump,5},{O::End}},
        {query({1,2,3,3,1,5},0),query({0,1,1,2,3,5},4),query({0,1,2},2),query({1,1,3,3},0),
         query({0,0,1,2,3,4,5},6)},9,3});
    // 07  Networks. The shortest-path oracle does not use the player's traversal.
    keep(P::Routes);keep(P::Kruskal);
    Batch paths=mapCases();
    std::rotate(paths[1].graph.begin(),paths[1].graph.begin()+3,paths[1].graph.end());
    paths[1].graph.erase(paths[1].graph.begin()+4);  // another adjacency pattern
    paths[2].graph={{0,2,3},{1,2,3},{1,3,3},{2,4,3},{3,4,3}};
    paths[3].graph={{0,1,9},{1,2,1},{2,3,4},{1,3,2},{3,4,5}};
    add({P::Breadth,7,"沿线报平安","图 · 广度优先",
        "从 A 广播，按广度优先顺序记录每个站。邻站按字母顺序处理。A 已登记入队。",
        "取出队首并访问。逐个扫描邻站，跳过已经见过的站，其余的登记入队。没有邻站时回到队首。",
        "暴雨冲走了几根电线。先问离得最近的车站，再请它们往远处捎话。",
        {O::TakeTown,O::Visit,O::NextTown,O::Seen,O::BookTown,O::Jump,O::End},
        {{O::TakeTown}},{{O::TakeTown},{O::Visit},{O::NextTown,0},{O::Seen,2},{O::BookTown},{O::Jump,2}},
        paths,6,5});
    add({P::Shortest,7,"救急药箱","图 · Dijkstra",
        "路程都是正数。算出从 A 到各站的最短里程，五个站的距离都要确定。",
        "取出暂定距离最短的站。逐个扫描它的邻站，若经本站转车更短才更新。邻站扫描完再取下一个站。",
        "医生在 A 站备好了药。沿路各站都在问，还要等多少公里。",
        {O::Lightest,O::NextTown,O::Shorter,O::Relax,O::Jump,O::End},
        {},{{O::Lightest},{O::NextTown,0},{O::Shorter,4},{O::Jump,1},{O::Relax},{O::Jump,1}},paths,6,6});
    // 08  Sorting networks, insertion and a max heap.
    keep(P::Sort);
    Batch longBags=bags({{4,1,5,2,3},{6,5,4,3,2,1},{2,4,1,1,4},{-2,0,-4,8,3},{7,7,7},{4,2},{0,2,4,6,8},{5,1,8,7,3,6,2}});
    add({P::InsertSort,8,"一张张插入","直接插入排序",
        "从第二项起，把每张票插入左侧排好的部分。长度会变，排完后整列从小到大。",
        "若已经就位，才取下一项。否则向左交换，继续检查。取下一项后也要回到检查处。",
        "车票是旅客一张一张递过来的。售票员只腾得出一只手来插票。",
        {O::InPlace,O::Slide,O::NextItem,O::Jump,O::End},
        {},{{O::InPlace,3},{O::Slide},{O::Jump,0},{O::NextItem},{O::Jump,0}},longBags,5,6});
    add({P::Heap,8,"重件在上","堆排序 · 建大根堆",
        "从最后一个非叶节点开始，整理成大根堆。每个父项都不能轻于任一个孩子。",
        "挑出较大的孩子。若它更大，就交换并继续下沉。否则换到上一个非叶节点，重复同样的检查。",
        "吊车每次只够得着顶上的包，最重的那件得先吊走。",
        {O::LargerChild,O::HasLarger,O::Sink,O::NextHeap,O::Jump,O::End},
        {},{{O::LargerChild},{O::HasLarger,4},{O::NextHeap},{O::Jump,0},{O::Sink},{O::Jump,0}},longBags,6,3});
    // 09  Only the head of each external run is visible to the machine.
    keep(P::Merge);
    add({P::ThreeWay,9,"第三条纸带","外部排序 · 三路归并",
        "甲乙丙三条纸带各自有序。每次只看队首，把全部记录从小到大寄出。",
        "先比甲乙。甲较小就让甲和丙比，否则让乙和丙比。选中最小的队首，取走并寄出后重新比较。",
        "临开车前，船上又卸下了一卷纸带。票号撞上也要照收。",
        {O::ReadA,O::ReadB,O::ReadC,O::Out,O::FirstA,O::FirstAC,O::FirstBC,O::Jump,O::End},
        {},{{O::FirstA,4},{O::FirstBC,6},{O::ReadC},{O::Jump,9},{O::FirstAC,8},{O::Jump,2},
            {O::ReadB},{O::Jump,9},{O::ReadA},{O::Out},{O::Jump,0}},
        {pack({1,6},{3,4},{2,5}),pack({},{1},{2,3}),pack({3,4},{},{}),pack({},{},{1,3}),pack({},{}),
         pack({1,2},{1,1},{1,2}),pack({-3,0,2},{-1,6},{0,3})},11,42});
    add({P::Runs,9,"少写一卷","外部排序 · 最优归并",
        "每次选两段合并。写盘量等于两段长度之和，把所有段合成一段，令总写盘量最少。",
        "先合并短的两段，合成的大段可以留到后面再写。用循环反复取两段，直到盘上只剩一段。",
        "备用纸带只剩半卷了。每重抄一次，都能听见阿沫在旁边倒吸凉气。",
        {O::SmallRun,O::SetRun,O::Fuse,O::Jump,O::End},
        {},{{O::SmallRun},{O::SmallRun},{O::Fuse},{O::Jump,0}},
        bags({{7,2,3,5},{1,1},{2,4,8,9,1},{1,3,5,1,2,3},{4,4,4,4},{6,2,1}}),4,32});
// 10  Exact match, insertion point and collision resolution.
    keep(P::Search);
    add({P::Lower,10,"没有的门牌","二分 · 查找下界",
        "从 1 编号，报告第一个不小于目标的位置。全都较小时报告末尾后一位。",
        "区间为空就报告左界。中点小于目标才抬高左界，否则降低右界。相等时也向左找，可能有重复门牌。",
        "新住户的门牌还没钉上墙。把留给它的位置圈出来就好。",
        {O::Middle,O::Less,O::Low,O::High,O::Boundary,O::Empty,O::Jump},
        {},{{O::Empty,7},{O::Middle},{O::Less,5},{O::High},{O::Jump,0},{O::Low},{O::Jump,0},{O::Boundary}},
        {query({1,4,4,4,7,8},4),query({1,3,6,9},0),query({1,2,3},6),query({2,4,5,6},3),query({},8),
         query({-5,-4,-1,5},-1),query({3},3),query({1,4,8,8,8,8,9},8)},8,3});
    add({P::Hash,10,"满格请绕行","哈希表 · 线性探测",
        "按来信顺序存入七格散列表。编号除以 7 取余，冲突时向后试，越过 6 回到 0。",
        "先收信并算散列地址。占用了就往后探一格，再次检查。找到空位才放入，并回到收信处。",
        "储物柜钥匙丢了一半。小栗拿粉笔给七只空柜重新编了号。",
        {O::In,O::HashStart,O::Used,O::Probe,O::Deposit,O::Jump,O::End},
        {},{{O::In},{O::HashStart},{O::Used,5},{O::Deposit},{O::Jump,0},{O::Probe},{O::Jump,2}},
        bags({{6,13,20,7,5},{0,7,14,21,28,35,42},{8},{},{2,9,3,17,4},{9,9,9,9},{1,0,4,2,3}}),7,10});
    // 11  B-tree pages, B+ leaf scans and an explicit leaf split.
    add({P::BTree,11,"索引间的门","B 树 · 多路查找",
        "从根页开始，逐个比较页内关键字。给定的门牌一定存在，找到后确认。",
        "相等就确认。比当前键小则走左边的指针，超过末尾走最右边。否则继续检查本页的下一个键。",
        "旧楼有好几层门，每扇门上都写着能从这儿过去的号码。",
        {O::IndexHit,O::KeyLess,O::PageNext,O::Descend,O::Report,O::Jump},
        {},{{O::IndexHit,6},{O::KeyLess,4},{O::PageNext},{O::Jump,0},{O::Descend},{O::Jump,0},{O::Report}},
        {page({7,15},{2,4,9,11,18,20},11),page({7,15},{2,4,9,11,18,20},15),
         page({7,15},{2,4,9,11,18,20},20),page({3,6},{1,2,4,5,7,9},1),
         page({4,7},{1,3,5,6,8,9},6),page({4,9},{1,3,6,7,12,18},4)},7,4});
    keep(P::Directory);
    add({P::BPlus,11,"满页的地址簿","B+ 树 · 叶页分裂",
        "把新门牌插进叶页。每页至多三个键，溢出就分为两页，右页首键复制到根。",
        "定位并写入。只有本页溢出才分裂、补分隔键。没溢出时直接结束。分隔键在叶子里仍留一份。",
        "最后一页上没有空白了。阿沫扯下两张新的活页，请小栗留好翻页的记号。",
        {O::Locate,O::LeafAdd,O::Overflow,O::SplitLeaf,O::Publish,O::End},
        {},{{O::Locate},{O::LeafAdd},{O::Overflow,4},{O::End},{O::SplitLeaf},{O::Publish}},
        {page({1,3,5},{8,9},4),page({2,4},{6,8,9},7),page({1,2},{5,6},3),
         page({3,4,6},{7,8,9},1),page({1,4},{5,7,8},9),page({1,2,3},{5,8},6)},6,2});
    // 12  From shared prefixes to symmetry-independent deletion.
    add({P::Trie,12,"同一个开头","Trie · 前缀查询",
        "逐条查询地址前缀。沿字母走到末尾，记录以它开头的完整地址数。没有就记 0。",
        "每次先看查询串有没有读完。没读完就沿字母走一步，读完就记下户数，换下一条。",
        "终点站的小巷都叫相近的名字。先把同一片街区的信扎成一捆。",
        {O::WordEnd,O::LetterDown,O::CountWord,O::NewWord,O::Jump,O::End},
        {},{{O::WordEnd,3},{O::LetterDown},{O::Jump,0},{O::CountWord},{O::NewWord},{O::Jump,0}},
        {names({"A","AN","ANT","AR","BAT"},{"A","AN","B","C"}),names({"DO","DOG","DOT","GO"},{"D","DO","DOG","GOD"}),
         names({"CAT","CAR","CAN","A"},{"CA","CAN","AA"}),names({"P","PI","PIN"},{"P","PIN","PINE"})},6,5});
    add({P::AVL,12,"弯了两次","AVL · 双旋",
        "所有键须保留，仍按搜索树排列。让每个节点两侧的高度差都不超过一。",
        "20 的右边偏重，右孩子的左边又偏重。可以先让 30 升到 40 上方，再让它升到 20 上方。",
        "山道在半山腰连拐两道弯。旧档案里也有棵一模一样的树。",
        {O::Pick,O::RotateL,O::RotateR,O::Home,O::Parent,O::End},
        {},{{O::RotateR,40},{O::RotateL,20}},{tree(20,{{20,{-1,40}},{40,{30,-1}},{30,{}}})},2,2});
    add({P::Splay,12,"常客先行","伸展树 · 访问",
        "通过旋转把刚查到的 7 送到根，保持二叉搜索树次序。其他键都要留下。",
        "7 先在 4 的右边，又在 10 的左边。先左旋 4，再右旋 10。也可以找出其他能让 7 升到根的方案。",
        "每天等在门前的常客总要多走两层。今天把他的门牌挂在最上头。",
        {O::Pick,O::RotateL,O::RotateR,O::Parent,O::Home,O::End},
        {},{{O::RotateL,4},{O::RotateR,10}},
        {tree(10,{{10,{4,15}},{4,{2,7}},{2,{}},{7,{6,8}},{6,{}},{8,{}},{15,{}}},7)},2,2});
    keep(P::Repair);keep(P::Erase);keep(P::Mirror);
    add({P::Balance,12,"最后一枚黑印","红黑树 · 通用删除修复",
        "按标记删除目标，修复所有样例。X 是补位点。旋转和染色都按它的亲属关系执行。",
        "先删目标。无缺黑、到根或 X 红时将 X 染黑结束。兄红先变黑，父染红并旋父。两侄都黑则兄染红，缺口上移重试。只有近侄红时先染黑近侄、染红兄、旋兄。远侄红时让兄承父色，父与远侄染黑，旋父结束。",
        "最后一袋是各站寄回的更正单。天亮前，要让任何一站都能照这张程序单自己改好档案。",
        {O::Extract,O::Enough,O::GapRed,O::BroRed,O::NearRed,O::FarRed,O::PaintDark,
         O::PaintLight,O::Inherit,O::TurnParent,O::TurnSibling,O::Bubble,O::Jump,O::End},
        {},
        {{O::Extract},{O::Enough,21},{O::GapRed,21},{O::BroRed,17},{O::FarRed,12},{O::NearRed,9},
         {O::PaintLight,Brother},{O::Bubble},{O::Jump,1},{O::PaintDark,Nephew},{O::PaintLight,Brother},{O::TurnSibling},
         {O::Inherit},{O::PaintDark,Ancestor},{O::PaintDark,Distant},{O::TurnParent},{O::End},
         {O::PaintDark,Brother},{O::PaintLight,Ancestor},{O::TurnParent},{O::Jump,4},{O::PaintDark,Gap}},
        rbCases(7),22,3});
    practice::addLevels(out);
    return out;
}
} // namespace post
