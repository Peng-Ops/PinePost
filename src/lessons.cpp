#include "lessons.h"
#include <algorithm>
#include <stdexcept>

namespace post::practice {
namespace {
using P=Puzzle;
using O=Op;
using Cases=std::vector<Sample>;
Sample bag(Numbers a,Numbers b={}){
    Sample t;t.a=std::move(a);t.b=std::move(b);return t;
}
Cases inputs(std::initializer_list<Numbers> nums){
    Cases c;for(auto& row:nums)c.push_back(bag(row));return c;
}
Cases words(std::initializer_list<const char*> list){
    Cases c;for(auto w:list){Numbers a;while(*w)a.push_back(*w++);c.push_back(bag(a));}return c;
}
}
void addLevels(std::vector<Level>& all){
    auto add=[&](Level l,P before=P::PuzzleCount){
        auto it=std::find_if(all.begin(),all.end(),[&](const Level& other){
            return other.chapter>l.chapter||other.puzzle==before;
        });
        all.insert(it,std::move(l));
    };
    add({P::Fold,1,"半价的车票","对数增长 · 对半缩减",
        "每次把票数除以 2，向下取整。对每封信，寄出降到 0 所需的次数。0 不用折。",
        "先收信。在票数为零时交出计数并读下一封，否则折一次、记一次，回去判断手上的数。",
        "岑伯给了一小叠旧车票。小栗把它们折到和钥匙一样宽，塞进贴身的口袋。",
        {O::In,O::Zero,O::Half,O::Tally,O::SendTally,O::Jump,O::End},
        {{O::In}},{{O::In},{O::Zero,5},{O::Half},{O::Tally},{O::Jump,1},{O::SendTally},{O::Jump,0}},
        inputs({{8,7,0,1},{},{2,3,4},{15,16,17},{0,0,0},{63,64,65},{99,98,50,49,25,24,12,6}}),7,8});
    add({P::Runner,2,"会合点","链表 · 快慢指针",
        "两个指针都从首节出发。报告中间节点的序号。序号从 1 开始，偶数节取靠后的一个。",
        "只要快指针和它的下一节都存在，就让快指针走两步，慢指针走一步。最后报慢指针的序号。",
        "豆丁骑车比小栗走路快一倍。两人约好，车到下一站时，小栗在半路的亭子里等。",
        {O::FastNear,O::FastOne,O::SlowOne,O::SendMiddle,O::Jump,O::End},
        {},{{O::FastNear,5},{O::FastOne},{O::FastOne},{O::SlowOne},{O::Jump,0},{O::SendMiddle}},
        inputs({{8,2,1,7,3,6},{7},{5,5},{1,2,3},{4,3,2,1},{8,1,3,3,7},{5,3,9,2,7,7,6},{8,7,6,5,4,3,2,1}}),6,9},P::ReverseLinks);
    add({P::MinStack,3,"最轻的包裹","最小栈 · 同步记录",
        "正数表示压入重量，0 表示弹出。每次操作后报栈内最轻重量。空栈报 0。",
        "记录栈要和原栈一样高。空栈或新包裹更轻时更新最小值，其余情况沿用。弹出要让两栈一起退。",
        "桥头的秤坏了。豆丁要从袋顶逐个收回包裹，想随时知道袋里还藏着多轻的东西。",
        {O::In,O::Zero,O::StackEmpty,O::IsMin,O::NewMin,O::KeepMin,O::RemoveTop,O::SendMin,O::Jump,O::End},
        {},{{O::In},{O::Zero,8},{O::StackEmpty,6},{O::IsMin,6},{O::KeepMin},{O::Jump,9},{O::NewMin},{O::Jump,9},
            {O::RemoveTop},{O::SendMin},{O::Jump,0}},
        inputs({{6,3,5,0,0,8},{},{5,0},{2,2,0,0},{9,7,5,0,0,0},{4,8,0,2,3,0,0,0},{1,2,3,4,5,6,7,8}}),11,3});
    add({P::Cascade,4,"消失的电码","栈 · 连锁消去",
        "从左向右处理电码。删除所有 B，遇到相邻 AC 也删去。反复消去后，把剩余字符留在栈里。",
        "把栈当作已经处理好的前半段。B 直接丢弃，C 遇到栈顶的 A 就擦掉一对，其他字母入栈。",
        "打字机的 B 键粘住了。阿沫撕开修理单，又看见师傅写的老规矩，『AC 两个一起划掉』。",
        {O::In,O::IsB,O::IsC,O::AboveA,O::Push,O::WipePair,O::Drop,O::Jump,O::End},
        {},{{O::In},{O::IsB,5},{O::IsC,7},{O::Push},{O::Jump,0},{O::Drop},{O::Jump,0},
            {O::AboveA,9},{O::Jump,3},{O::WipePair},{O::Jump,0}},
        words({"DAABCCBE","ABC","BCC","AAACCC","CABAC","XBACACX","BBBB",""}),11,3});
    add({P::Huffman,5,"短促的哨音","哈夫曼树 · 带权路径长度",
        "将所有叶子合成一棵二叉树，让各叶权值乘深度的总和最小。每次选两棵树再合并。",
        "每次合并，所选两棵子树的全部叶子都深了一层。把最轻的两棵放在一起，重复到只剩一棵。",
        "山里听不清电报。乔姨用长短哨音报平安，最常用的那几个信号得尽量短。",
        {O::LightTree,O::ChooseTree,O::Bind,O::Jump,O::End},
        {},{{O::LightTree},{O::LightTree},{O::Bind},{O::Jump,0}},
        inputs({{2,3,7,9,11},{1,1},{4,4,4,4},{7,1,2},{3,5,8,13,21,34},{9,6,1,3,7}}),4,4});
    add({P::Weighted,6,"换一块牌子","并查集 · 按规模合并",
        "依次合并六站收到的请求。小集合挂到大集合，规模相等时甲挂到乙。已相连就跳过。",
        "取下一对站，分别找根。同根直接看下一对。甲大时让乙挂到甲，其余情况都让甲挂到乙。",
        "山谷里的门牌是木头刻的。师傅只带来一把小刀，能少改一块是一块。",
        {O::Duo,O::UpA,O::UpB,O::Together,O::Heavier,O::MountA,O::MountB,O::Jump,O::End},
        {},{{O::Duo},{O::UpA},{O::UpB},{O::Together,0},{O::Heavier,7},{O::MountA},{O::Jump,0},{O::MountB},{O::Jump,0}},
        {bag({1,3,1,5,2},{2,4,3,6,6}),bag({1,1,1},{2,3,4}),bag({3,2,1},{3,1,2}),
         bag({5,4,3,2,1},{6,5,4,3,2}),bag({2,5,4,2},{1,6,5,6}),bag({6},{6})},9,5},P::Compress);
    add({P::Topo,7,"先开哪一班","有向无环图 · 拓扑排序",
        "箭头表示前车要先发。让五班车依次出发，满足所有先后约束。任意合法顺序均可。",
        "挑一班入度为 0 的车发车。逐条扫描它的出边，把每个终点的入度减一。没有出边时再挑下一班。",
        "药箱到了，可装车单写着『先卸空瓶，再转冰袋』。站长让我排一个不会互相等着的次序。",
        {O::Ready,O::Assign,O::Dispatch,O::Arcs,O::Reduce,O::Jump,O::End},
        {},{{O::Ready},{O::Dispatch},{O::Arcs,0},{O::Reduce},{O::Jump,2}},
        {bag({1,2,2,3,4},{3,3,4,5,5}),bag({5,4,3,2},{4,3,2,1}),bag({5},{1}),
         bag({3,3,3,1,2},{1,2,4,5,5}),bag({4,2,4,1,1,5},{2,1,1,3,5,3}),
         bag({2,2,2,2},{5,1,4,3})},5,5},P::Shortest);
add({P::Partition,8,"最后一只邮袋","快速排序 · 一趟分割",
        "末项作基准。把不大于它的值移到左侧，其余移到右侧，让基准落在分界处。无需全排好。",
        "分界线起初在最左。逐项扫描，遇到不大于基准的值就和界右首项交换，界右移。最后交换基准和界右首项。",
        "吊车司机指着最后一只袋子。『照这个重量分两车就行。轻的走索道，重的我来扛。』",
        {O::AtPivot,O::AtMost,O::Exchange,O::ShiftCut,O::Scan,O::Jump,O::End},
        {},{{O::AtPivot,7},{O::AtMost,4},{O::Scan},{O::Jump,0},{O::Exchange},{O::ShiftCut},{O::Jump,2},{O::Exchange}},
        inputs({{7,2,6,3,8,4},{1,1},{3,2,1},{1,2,3},{-4,-3,-8,2,0},{5,3,5,1,5},{4,7,9,3,1,6,2,5}}),8,3},P::Heap);
    add({P::Selection,9,"不肯落卷的纸条","外部排序 · 置换选择",
        "内存只放三项。每次写出可用最小项。补项若小于刚写出的数，冻结到下一卷。输出所有顺串。",
        "全空就结束。没有活项才换卷解冻。取最小项写出并补货，检查补项，太小就先封存，再回开头。",
        "一沓编号更早的纸条忽然从窗缝里飘回来。阿沫说，写到一半的卷子可不能倒着卷。",
        {O::Dry,O::Frozen,O::LightItem,O::PutItem,O::OutOfOrder,O::Freeze,O::Thaw,O::Jump,O::End},
        {},{{O::Dry,10},{O::Frozen,8},{O::LightItem},{O::PutItem},{O::OutOfOrder,6},{O::Jump,0},
            {O::Freeze},{O::Jump,0},{O::Thaw},{O::Jump,0},{O::End}},
        inputs({{4,7,6,2,8,1,3,5},{1},{8,7,6,5,4,3,2,1},{1,2,3,4,5,6,7,8},{8,8,7,1,7,3},{0,4,3,2,1,0}}),11,1},P::Runs);
    add({P::HashStride,10,"第二把钥匙","双散列 · 冲突探测",
        "起点为编号 mod 7。冲突时每次前进 5 − 编号 mod 5 格，超过 6 就绕回。依次存入全部编号。",
        "每封先算好地址和步长。当前位置有信就按步长前进，再检查。找到第一个空位后存入，接着收信。",
        "豆丁把钥匙叮叮当当地摆成一排。同一个起点，换把钥匙，下一格就去不一样的地方。",
        {O::In,O::HashStart,O::Stride,O::Used,O::SkipBy,O::Deposit,O::Jump,O::End},
        {},{{O::In},{O::HashStart},{O::Stride},{O::Used,6},{O::Deposit},{O::Jump,0},{O::SkipBy},{O::Jump,3}},
        inputs({{6,13,20,27,34},{},{0,7,14,21,28,35,42},{1,1,1,1},{9,18,27},{3,5,10,12,19,17,24}}),8,9});
    add({P::Postings,11,"同时订阅","倒排索引 · 取交集",
        "两张按序排列的订户表，抄下同时订阅两份报纸的编号。每个编号只抄一次。",
        "一张表空了就可以收笔。相同就记下，两个表各划掉一项。不同就只划掉较小的一项。",
        "旧书楼收到了两份同名的征订册。有人两份都订了，一张收据就够。",
        {O::AnyEnd,O::SameHead,O::LeftFirst,O::LogA,O::SkipA,O::SkipB,O::Jump,O::End},
        {},{{O::AnyEnd,11},{O::SameHead,7},{O::LeftFirst,5},{O::SkipB},{O::Jump,0},{O::SkipA},{O::Jump,0},
            {O::LogA},{O::SkipA},{O::SkipB},{O::Jump,0},{O::End}},
        {bag({1,3,5,8,11},{2,3,5,7,11}),bag({},{1}),bag({1,2},{3,4}),bag({1,2,3},{1,2,3}),
         bag({3},{}),bag({3,7,9},{1,2,3,4,5,6}),bag({0,10,20,40,60},{0,40,50,60})},12,10},P::BTree);
    add({P::Fenwick,12,"晨报小计","树状数组 · 更新与前缀和",
        "按指定位置增减一笔，再报告从第 1 站到查询站的总数。先更新树状数组，保留所有正确的区间和。",
        "更新从改动处出发，每次给 T[i] 加量，i 加 lowbit(i)，越界就停。查询从右端出发，累加 T[i]，i 减 lowbit(i)，直到 0。",
        "天快亮了。晨报还没封版，师傅在第几站又补订了几份。只改几个小计，来得及赶上排印。",
        {O::UpdateHere,O::Beyond,O::ChangeBlock,O::BitUp,O::QueryHere,O::Reached,O::AddBlock,O::BitDown,O::SendSum,O::Jump,O::End},
        {},{{O::UpdateHere},{O::Beyond,5},{O::ChangeBlock},{O::BitUp},{O::Jump,1},{O::QueryHere},{O::Reached,10},
            {O::AddBlock},{O::BitDown},{O::Jump,6},{O::SendSum}},
        {bag({3,1,4,1,5,9,2,6},{3,2,7}),bag({7},{1,-3,1}),bag({1,2,3,4},{4,1,1}),
         bag({3,2,8,4,1},{1,5,5}),bag({0,0,0,0,0,0},{5,9,6}),bag({3,5,2,1,9,4,8,3},{8,-1,8})},11,6},P::AVL);
    if(all.size()!=size_t(P::PuzzleCount))throw std::logic_error("Incomplete night route");
}
QString metric(P p){
    switch(p){
    case P::Fold:return "对折";
    case P::Runner:return "移动";
    case P::MinStack:case P::Cascade:return "栈峰值";
    case P::Weighted:case P::Huffman:return "合并";
    case P::Topo:return "移除边";
    case P::Partition:return "交换";
    case P::Selection:return "换卷";
    case P::HashStride:return "探测";
    case P::Postings:return "划去";
    case P::Fenwick:return "读写";
    default:return {};
    }
}
QString insight(P p){
    switch(p){
    case P::Fold:return "票数翻倍，只多折一次。对正整数 n，恰好要折 ⌊log₂ n⌋ + 1 次。";
    case P::Runner:return "快指针走到末尾时，慢指针刚好走了一半。偶数长度时快指针走到空，慢指针停在靠后的中点。";
    case P::MinStack:return "每层都存下当时的最小值，弹出后上一层的记录就恢复了。每次查询只看栈顶。";
    case P::Cascade:return "清理过的前缀内部没有 AC。新字符只可能和栈顶组成新的一对，所以只需比较一次。";
    case P::Huffman:return "每次合并都给这两棵子树中的叶子增加一层。所有合并的权值之和正好等于带权路径长度。";
    case P::Weighted:return "较小的一棵树挂上去时，其中每个节点所在集合至少扩大一倍。这样树高不会超过对数级。";
    case P::Topo:return "入度记录还没完成的前置任务。每次只发零入度的车，就不会把后续车排在前车之前。";
    case P::Partition:return "扫描中，左段都不大于基准，界右到游标前都更大。最后一步把基准换到它的最终位置。";
    case P::Selection:return "补项越大，越可能接在当前卷后面。冻结暂时放不下的项，用三格内存也能写出更长的顺串。";
    case P::HashStride:return "步长在 1 至 5 之间，都与表长 7 互质。每次跨出相同步长，重复前能经过全部七格。";
    case P::Postings:return "两张表都递增。较小的首项不会在另一张表的剩余部分出现，直接移走就好。";
    case P::Fenwick:return "lowbit(i) 是 i 的最低位 1 代表的数值。加上它找到覆盖当前格的上层区间，减去它跳到左侧未统计的部分。";
    default:return {};
    }
}
} // namespace post::practice
