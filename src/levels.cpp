#include "game.h"
#include <algorithm>
#include <array>

namespace post {
std::vector<Level> expandCampaign(std::vector<Level>);
const Definition &def(Op op) {
    using A = Arg;
    using I = Ink;
    static const Definition items[] = {
        {"收信", "INBOX", "取走最左一封信。收件箱为空时，程序自然结束。", A::None, I::Teal},
        {"寄出", "OUTBOX", "把手里的信放在寄件队尾，腾出双手。", A::None, I::Teal},
        {"首移至尾", "SHIFT", "把链表的第一封信移到最后，其他信顺序不变。", A::None, I::Orange},
        {"入栈", "PUSH", "把手里的信压在栈顶，双手空出。", A::None, I::Orange},
        {"出栈", "POP", "把最近放进去的信拿到手里，栈顶随之移除。", A::None, I::Orange},
        {"看栈顶", "TOP", "把栈顶的值复制到手中，栈内原件保留。", A::None, I::Orange},
        {"丢弃", "DROP", "把手里的信放进废纸篓。", A::None, I::Rose},
        {"跳转", "JUMP", "下一步从指定行执行。点击程序里的行号参数可改目标。", A::Line, I::Blue},
        {"收件空则跳", "IF EMPTY", "如果收件箱空了就跳到指定行，否则继续往下。", A::Line, I::Blue},
        {"是 X 则跳", "IF X", "手中是字符 X 就跳到指定行。", A::Line, I::Blue},
        {"结束", "END", "结束程序并验收本关。执行到最后一行后也会自动验收。", A::None, I::Rose},
        {"访问", "VISIT", "把当前节点的编号写入访问记录。", A::None, I::Teal},
        {"回到根", "ROOT", "把游标移回这棵树的根。", A::None, I::Teal},
        {"选择", "SELECT", "把游标放在指定节点。可以先点黑板上的节点，再加指令。", A::Node, I::Teal},
        {"左孩子", "LEFT", "移到游标的左孩子。空孩子不能访问。", A::None, I::Orange},
        {"右孩子", "RIGHT", "移到游标的右孩子。空孩子不能访问。", A::None, I::Orange},
        {"父节点", "PARENT", "把游标移到父节点。", A::None, I::Orange},
        {"兄弟节点", "SIBLING", "移到当前节点的兄弟。空节点不能访问。", A::None, I::Orange},
        {"删除", "DELETE", "按二叉搜索树规则移除节点，不自动平衡。删叶后游标回到父节点。", A::Node, I::Rose},
        {"左旋", "ROTATE L", "右孩子上升，原节点转到它左下。游标跟随上升的节点。", A::Node, I::Blue},
        {"右旋", "ROTATE R", "左孩子上升，原节点转到它右下。游标跟随上升的节点。", A::Node, I::Blue},
        {"染红", "RED", "把指定节点染红。红色节点不能有红色孩子。", A::Node, I::Rose},
        {"染黑", "BLACK", "把指定节点染黑。每条到空叶的路径应有相同数量的黑节点。", A::Node, I::Plum},
        {"在左则跳", "IF LEFT", "如果游标是父节点的左孩子，跳到指定行。", A::Line, I::Blue},
        {"合并", "UNION", "把指定路线两端的邮站归入同一集合。", A::Edge, I::Teal},
        {"铺路", "ADD", "选一条边铺设邮路。先点地图上的里程，再加指令。", A::Edge, I::Teal},
        {"撤路", "REMOVE", "移除已铺设的一段路。", A::Edge, I::Rose},
        {"取最短边", "MIN EDGE", "选取尚未检查的最短边。所有边都检查过就结束。", A::None, I::Orange},
        {"已连通则跳", "IF LINKED", "当前候选边两端已通过邮路连通时，跳到指定行。", A::Line, I::Blue},
        {"铺候选边", "LINK", "铺设当前候选边，与手动选择的边无关。", A::None, I::Teal},
        {"比较交换", "CMP", "比较相邻两格。左边大于右边时交换。", A::Pair, I::Orange},
        {"直接交换", "SWAP", "无条件交换相邻两格。", A::Pair, I::Teal},
        {"有序则跳", "IF SORTED", "整排已经从小到大时，跳到指定行。", A::Line, I::Blue},
        {"甲不大于乙", "IF A ≤ B", "甲队首不大于乙队首就跳。空队列视作正无穷。", A::Line, I::Blue},
        {"读甲队", "READ A", "取出甲队第一封。两队都空时结束。", A::None, I::Teal},
        {"读乙队", "READ B", "取出乙队第一封。两队都空时结束。", A::None, I::Teal},
        {"取中点", "MID", "检查当前闭区间的中间格，偶数格取靠左一个。", A::None, I::Teal},
        {"偏小则跳", "IF LESS", "中间值小于目标时，跳到指定行。", A::Line, I::Blue},
        {"偏大则跳", "IF MORE", "中间值大于目标时，跳到指定行。", A::Line, I::Blue},
        {"收紧左界", "LOW", "把搜索范围的左界移到中点右边一格。", A::None, I::Orange},
        {"收紧右界", "HIGH", "把搜索范围的右界移到中点左边一格。", A::None, I::Orange},
        {"确认门牌", "FOUND", "交出本次查询的中间值，结束并核对门牌。", A::None, I::Teal},
        {"查索引", "SEEK", "用页首索引找到下界所在页，再定位首个不小于下界的记录。", A::None, I::Teal},
        {"下一条", "NEXT", "沿叶页向后移一条，翻页时沿相邻指针移动。", A::None, I::Orange},
        {"抄录", "COPY", "抄下游标处的门牌号码，游标不动。", A::None, I::Teal},
        {"越界则跳", "IF PAST", "当前值超出上界或到达末尾时跳转。", A::Line, I::Blue},
        {"手中是零", "IF ZERO", "手里是 0 时跳到指定行，其他数字继续往下。", A::Line, I::Blue}, // Zero
        {"累加", "ACC", "把这封信的数字加到计数器上，腾出双手。", A::None, I::Orange}, // Sum
        {"寄总数", "TOTAL", "把计数器的值抄到寄件栏。空袋的总数也是 0。", A::None, I::Teal}, // SendSum
        {"摘下后继", "CUT", "摘下选中节点的下一封。原来的前后两封相接，摘下的信留在夹子上。", A::Link, I::Rose}, // Unlink
        {"接在后面", "SPLICE", "把夹子上的信插到指定节点之后。0 是哨兵头，接在它后面就是插到最前。", A::Link, I::Teal}, // Stitch
        {"记住下家", "SAVE NEXT", "将当前节点的后继存入临时指针 T。", A::None, I::Teal}, // SaveNext
        {"反转指针", "LINK PREV", "把当前节点的后继改为前驱 P。若 P 为空，这里就成了新表尾。", A::None, I::Orange}, // ReverseLink
        {"记录前驱", "PREV = C", "将前驱 P 改为当前节点 C。", A::None, I::Orange}, // MovePrev
        {"移到暂存", "C = T", "将当前节点 C 移到临时指针 T。它可以是空指针。", A::None, I::Teal}, // MoveNext
        {"空指针则跳", "IF NIL", "游标指向空节点时跳转。", A::Line, I::Blue}, // Nil
        {"入队", "ENQUEUE", "把手中的信放进候车队的末尾。", A::None, I::Orange}, // Enqueue
        {"出队", "DEQUEUE", "从候车队头取一封。收件和候车队都空时自动结束。", A::None, I::Orange}, // Dequeue
        {"奇数则跳", "IF ODD", "手中是奇数时跳到目标行，负奇数也一样。", A::Line, I::Blue}, // Odd
        {"左括号则跳", "IF OPEN", "手中的字符是左括号时跳转。", A::Line, I::Blue}, // Open
        {"空栈则跳", "IF STACK Ø", "栈里没有元素时跳到指定行。", A::Line, I::Blue}, // StackEmpty
        {"盖合格章", "ACCEPT", "交出“合格”的判断并结束。", A::None, I::Teal}, // Yes
        {"盖退件章", "REJECT", "交出“不合格”的判断并结束，可以提前拒绝。", A::None, I::Rose}, // No
        {"相同则跳", "IF MATCH", "用当前字符与前缀后面的第一个字符比较。相同才跳转。", A::Line, I::Blue}, // EqualChar
        {"零前缀则跳", "IF J = 0", "当前匹配长度 j 为零时跳转。", A::Line, I::Blue}, // Base
        {"回退前缀", "FAIL LINK", "让 j 回到前缀表中的 π[j−1]。不移动主串游标。", A::None, I::Orange}, // Fallback
        {"延长前缀", "J + 1", "让已经匹配的前缀长度 j 增加一。", A::None, I::Orange}, // Grow
        {"写表并前进", "WRITE π", "把 j 写到 π[i]，再将 i 右移一格。写完末位就结束。", A::None, I::Teal}, // SaveBorder
        {"整词则跳", "IF FULL", "若 j 等于模式串长度，跳到指定行。", A::Line, I::Blue}, // Matched
        {"记下起点", "MARK HIT", "按从 1 开始的编号，在记录中写下以当前字符结尾的匹配起点。", A::None, I::Teal}, // EmitMatch
        {"移到下个字", "NEXT CHAR", "主串游标前进一格，越过串尾自动结束。", A::None, I::Teal}, // AdvanceChar
        {"节点入栈", "PUSH NODE", "保存当前节点的位置，可以先去处理它的子树。", A::None, I::Orange}, // HoldNode
        {"取回节点", "POP NODE", "把游标移到栈顶节点，并从栈中移除它。", A::None, I::Orange}, // TakeNode
        {"向左走", "GO LEFT", "移到左孩子。左孩子不存在时游标变为空。", A::None, I::Teal}, // GoLeft
        {"向右走", "GO RIGHT", "移到右孩子。右孩子不存在时游标变为空。", A::None, I::Teal}, // GoRight
        {"递归左树", "CALL LEFT", "若有左孩子，保存位置，从第 1 行处理左树。返回后继续下一行。", A::None, I::Orange}, // CallLeft
        {"递归右树", "CALL RIGHT", "若有右孩子，保存位置，从第 1 行处理右树。返回后继续下一行。", A::None, I::Orange}, // CallRight
        {"返回", "RETURN", "回到调用时的节点，继续执行。没有上层时结束。", A::None, I::Plum}, // Return
        {"递归孩子", "FIRST CHILD", "递归处理第一个孩子。孩子之间靠兄弟指针串起来。", A::None, I::Orange}, // Child
        {"递归兄弟", "NEXT SIB", "递归处理下一个兄弟。没有兄弟就继续往下走。", A::None, I::Orange}, // Peer
        {"在根则跳", "IF ROOT", "当前节点的父指针指向自身时，跳到指定行。", A::Line, I::Blue}, // RootTest
        {"沿父指针", "FIND", "顺着父指针向根走一步。", A::None, I::Teal}, // Trace
        {"记下根", "KEEP ROOT", "把当前节点记作根，供稍后改写指针时使用。", A::None, I::Plum}, // MarkRoot
        {"回到起点", "ORIGIN", "把游标移回查询起点。已记录的根不会丢失。", A::None, I::Teal}, // Restart
        {"压缩一步", "SHORTCUT", "保存当前节点的原父节点，让它直连记下的根，再移到原父节点。", A::None, I::Orange}, // Flatten
        {"取队首站", "DEQUEUE", "从探访队列取一个站，准备扫描邻站。队列空则结束。", A::None, I::Teal}, // TakeTown
        {"无邻则跳", "SCAN", "按字母顺序取下一个邻站。若已检查完全部邻站，就跳到指定行。", A::Line, I::Blue}, // NextTown
        {"见过则跳", "IF SEEN", "当前邻站已经登记过就跳转，避免重复入队。", A::Line, I::Blue}, // Seen
        {"登记入队", "ENQUEUE", "标记当前邻站为已发现，并追加到队尾。", A::None, I::Orange}, // BookTown
        {"取最近站", "EXTRACT", "从未确定的站中选暂定距离最小的一个，确定它。取完即结束。", A::None, I::Teal}, // Lightest
        {"更短则跳", "IF BETTER", "经由当前站到邻站的距离更短时跳转。", A::Line, I::Blue}, // Shorter
        {"更新距离", "RELAX", "把邻站距离改成当前站距离加连接边的权值。", A::None, I::Orange}, // Relax
        {"就位则跳", "IF IN PLACE", "到达最左边，或左边的数小于等于当前数时，就可以结束本轮插入。", A::Line, I::Blue}, // InPlace
        {"向左交换", "SHIFT LEFT", "与左边的数交换，游标跟着向左。", A::None, I::Orange}, // Slide
        {"取下一项", "NEXT ITEM", "扩大有序前缀，然后准备插入下一项。全部处理过就结束。", A::None, I::Teal}, // NextItem
        {"挑较大孩子", "MAX CHILD", "在两个孩子中选出较大者。只有一个就选它，没有则清空候选。", A::None, I::Teal}, // LargerChild
        {"孩子大则跳", "IF GREATER", "候选孩子比当前节点大时跳转。", A::Line, I::Blue}, // HasLarger
        {"交换下沉", "SINK", "交换当前节点和候选孩子，游标跟随下沉。", A::None, I::Orange}, // Sink
        {"上一个父项", "PREV ROOT", "回到本轮的起点，再转到前一个非叶节点。处理过根就结束。", A::None, I::Teal}, // NextHeap
        {"甲不大于丙", "IF A ≤ C", "甲队首不大于丙队首时跳转。空队首视为正无穷。", A::Line, I::Blue}, // FirstAC
        {"乙不大于丙", "IF B ≤ C", "乙队首不大于丙队首时跳转。空队首视为正无穷。", A::Line, I::Blue}, // FirstBC
        {"读丙队", "READ C", "取丙队第一封。三队都空时结束。", A::None, I::Teal}, // ReadC
        {"取最短段", "MIN RUN", "选出尚未取走的最短归并段。只剩一段时自动结束。", A::None, I::Teal}, // SmallRun
        {"选归并段", "PICK RUN", "拿起该位置的归并段。已取走的位置会空出来。", A::Run, I::Teal}, // SetRun
        {"合并两段", "MERGE", "合并手中两段，写到第一个空位。本次写盘量等于两段长度之和。", A::None, I::Orange}, // Fuse
        {"报左界", "LOW INDEX", "报告当前左边界的编号并结束。从 1 编号，末尾后再加一。", A::None, I::Teal}, // Boundary
        {"算散列值", "HASH", "将手中编号对表长取非负余数，从这个地址开始探测。", A::None, I::Teal}, // HashStart
        {"占用则跳", "IF BUSY", "检查当前格。被占用才跳转，空格继续。", A::Line, I::Blue}, // Used
        {"向后探一格", "PROBE", "往后移一格。越过表尾就绕回 0 号格。", A::None, I::Orange}, // Probe
        {"放进空格", "STORE", "把手中信件放入当前空格。非空格不能覆盖。", A::None, I::Teal}, // Deposit
        {"相等则跳", "IF FOUND", "当前页的游标指向目标关键字时跳转。", A::Line, I::Blue}, // IndexHit
        {"向下则跳", "IF SMALLER", "目标比当前关键字小，或已越过本页最后一个关键字时，跳转去选择子页。", A::Line, I::Blue}, // KeyLess
        {"下一关键字", "NEXT KEY", "游标移到本页下一个关键字，也可以移到末尾之后。", A::None, I::Teal}, // PageNext
        {"下降一层", "CHILD PAGE", "从当前关键字左边的指针进入子页。越过末项时走最右指针。", A::None, I::Orange}, // Descend
        {"定位叶页", "FIND LEAF", "根据根页的分隔键定位新记录应当插入的叶页，等于分隔键时走右边。", A::None, I::Teal}, // Locate
        {"写入叶页", "INSERT", "把待插入的记录按序放入当前叶页。", A::None, I::Orange}, // LeafAdd
        {"溢出则跳", "IF OVER", "本页超过三个关键字时跳转。", A::Line, I::Blue}, // Overflow
        {"分裂叶页", "SPLIT", "把溢出的四个关键字分成左右两页，保留右页首键准备向上复制。", A::None, I::Orange}, // SplitLeaf
        {"补分隔键", "PROMOTE", "把分裂后右页首键复制进根页。叶子中的原件保留。", A::None, I::Teal}, // Publish
        {"沿字母走", "FOLLOW", "按地址中的下一个字母走向相应的 Trie 孩子。缺少分支时转入空节点。", A::None, I::Orange}, // LetterDown
        {"到词尾则跳", "IF END", "当前查询串的字母已经全部处理就跳转。", A::Line, I::Blue}, // WordEnd
        {"记下户数", "SUBTREE", "记录当前前缀下的完整地址数，空节点记 0。", A::None, I::Teal}, // CountWord
        {"下个前缀", "NEXT WORD", "切换到下一条查询并回到根。全部查完就结束。", A::None, I::Teal}, // NewWord
        {"删除目标", "EXTRACT", "做普通 BST 删除。若实际移除的是黑色节点，标出少一个黑色的补位点 X。", A::None, I::Rose}, // Extract
        {"无需修则跳", "IF DONE", "没有缺黑，或 X 已经位于根时跳转。空树也算到根。", A::Line, I::Blue}, // Enough
        {"补位红则跳", "IF X RED", "补位点 X 是红色时跳转。空叶一律视作黑色。", A::Line, I::Blue}, // GapRed
        {"兄弟红则跳", "IF S RED", "X 的兄弟为红色时跳转。", A::Line, I::Blue}, // BroRed
        {"近侄红则跳", "IF N RED", "兄弟的两个孩子中，靠近 X 的那个为红色时跳转。", A::Line, I::Blue}, // NearRed
        {"远侄红则跳", "IF F RED", "兄弟的两个孩子中，远离 X 的那个为红色时跳转。", A::Line, I::Blue}, // FarRed
        {"按关系染黑", "BLACK", "将所选角色染黑。对空叶执行不改变它的颜色。", A::Role, I::Plum}, // PaintDark
        {"按关系染红", "RED", "将所选角色染红。空叶不能被染红。", A::Role, I::Rose}, // PaintLight
        {"兄承父色", "S ← P", "兄弟继承父节点当前的颜色，父节点颜色保持不变。", A::None, I::Orange}, // Inherit
        {"旋转父节点", "TURN P", "围绕父节点向缺口方向旋转。X 在左边时左旋，反之右旋。", A::None, I::Orange}, // TurnParent
        {"旋转兄弟", "TURN S", "围绕兄弟向远离缺口的方向旋转，让近侄上升。", A::None, I::Orange}, // TurnSibling
        {"缺口上移", "X ← P", "把 X 移到父节点，重新计算亲属关系。", A::None, I::Teal}, // Bubble
        {"对半折", "HALVE", "票数向下取整除以 2。", A::None, I::Orange}, // Half
        {"计数加一", "COUNT", "在本封的折叠计数上加一。", A::None, I::Orange}, // Tally
        {"交出计数", "SEND", "寄出本封信的计数并清零，腾出双手。", A::None, I::Teal}, // SendTally
        {"快到尾则跳", "IF TAIL", "快指针已空，或它的下一节为空时跳转。", A::Line, I::Blue}, // FastNear
        {"快走一步", "FAST", "快指针沿后继走一步，可走到空。", A::None, I::Teal}, // FastOne
        {"慢走一步", "SLOW", "慢指针沿后继走一步。", A::None, I::Orange}, // SlowOne
        {"报慢指针", "MIDDLE", "报告慢指针所处的节点序号，从 1 开始。", A::None, I::Teal}, // SendMiddle
        {"更小则跳", "IF LESS", "当前重量小于记录栈顶时跳转。空栈请先判断。", A::Line, I::Blue}, // IsMin
        {"沿用最小", "COPY MIN", "原栈压入新重量，记录栈再压一份先前的最小值。", A::None, I::Orange}, // KeepMin
        {"更新最小", "NEW MIN", "两个栈都压入手里这个重量。", A::None, I::Orange}, // NewMin
        {"双栈弹出", "POP BOTH", "收到 0 时，同时弹出两个栈的栈顶。", A::None, I::Rose}, // RemoveTop
        {"报最小值", "MIN", "寄出记录栈的栈顶值。空栈寄出 0。", A::None, I::Teal}, // SendMin
        {"是 B 则跳", "IF B", "手中为 B 就跳转。", A::Line, I::Blue}, // IsB
        {"是 C 则跳", "IF C", "手中为 C 就跳转。", A::Line, I::Blue}, // IsC
        {"栈顶 A 则跳", "IF TOP A", "栈非空且栈顶为 A 时跳转。", A::Line, I::Blue}, // AboveA
        {"擦去一对", "ERASE AC", "同时移除栈顶的 A 与手上的 C。", A::None, I::Rose}, // WipePair
        {"选子树", "PICK", "选取编号对应的独立子树。新生成的节点按顺序编号。", A::Run, I::Teal}, // ChooseTree
        {"取最轻树", "MIN TREE", "从未选子树中拿出一棵权值最小的树。只剩一棵且未选时结束。", A::None, I::Teal}, // LightTree
        {"结成父树", "COMBINE", "把选出的两棵子树挂到新根下，根权为两权之和。", A::None, I::Orange}, // Bind
        {"下一对站", "PAIR", "取出下一对收到合并请求的车站。全部处理完后停止。", A::None, I::Teal}, // Duo
        {"甲找根", "FIND A", "沿父指针找到甲站所在集合的根。", A::None, I::Orange}, // UpA
        {"乙找根", "FIND B", "沿父指针找到乙站所在集合的根。", A::None, I::Orange}, // UpB
        {"同根则跳", "IF SAME", "甲、乙指向同一个根时跳转。", A::Line, I::Blue}, // Together
        {"甲大则跳", "IF A > B", "甲集合站数严格大于乙集合时跳转。", A::Line, I::Blue}, // Heavier
        {"甲挂到乙", "A → B", "甲的根指向乙的根，合计规模写到乙。", A::None, I::Plum}, // MountA
        {"乙挂到甲", "B → A", "乙的根指向甲的根，合计规模写到甲。", A::None, I::Plum}, // MountB
        {"取零入度", "READY", "选出编号最小的未排零入度站。全部排完后停止。", A::None, I::Teal}, // Ready
        {"指定站点", "PICK", "手动选择一站准备发车。", A::Run, I::Teal}, // Assign
        {"发车", "GO", "记录当前零入度站，准备扫描出边。", A::None, I::Orange}, // Dispatch
        {"出边尽则跳", "NEXT ARC", "扫描一条尚未处理的出边。没有余边时跳转。", A::Line, I::Blue}, // Arcs
        {"入度减一", "DEC", "移除当前出边。终点入度随之减一。", A::None, I::Rose}, // Reduce
        {"到基准则跳", "IF LAST", "扫描指针到达末位基准时跳转。", A::Line, I::Blue}, // AtPivot
        {"不大则跳", "IF ≤ P", "当前值不大于基准时跳转。", A::Line, I::Blue}, // AtMost
        {"与界交换", "SWAP", "交换游标和分界线右侧第一项，不移动指针。", A::None, I::Orange}, // Exchange
        {"界右移", "CUT + 1", "把分界线向右移一位，扩大左段。", A::None, I::Teal}, // ShiftCut
        {"继续扫描", "SCAN", "扫描指针向右移一位。", A::None, I::Teal}, // Scan
        {"全空则跳", "IF DRY", "三格工作区都为空时跳转。", A::Line, I::Blue}, // Dry
        {"无活项则跳", "IF FROZEN", "没有未冻结的记录时跳转。", A::Line, I::Blue}, // Frozen
        {"选最小项", "MIN LIVE", "选出未冻结记录中最小的一项。", A::None, I::Teal}, // LightItem
        {"写出并补", "WRITE", "把选中的记录写到本卷末尾，从输入流补一个到原位。", A::None, I::Orange}, // PutItem
        {"补项小则跳", "IF SMALL", "新补项小于刚写出的记录时跳转。没有补项时不跳。", A::Line, I::Blue}, // OutOfOrder
        {"封存此格", "FREEZE", "冻结新补入的项，下卷再处理。", A::None, I::Plum}, // Freeze
        {"换卷解冻", "NEW RUN", "结束这一卷，在新卷重新启用所有冻结项。", A::None, I::Teal}, // Thaw
        {"计算步长", "STEP SIZE", "用 5 − 编号 mod 5 算出本封信的步长。", A::None, I::Orange}, // Stride
        {"跨步探测", "PROBE + D", "从当前柜号起前进一个步长，越过 6 则绕回。", A::None, I::Orange}, // SkipBy
        {"一表空则跳", "IF END", "任意一张倒排表读完就跳转。", A::Line, I::Blue}, // AnyEnd
        {"首项同则跳", "IF SAME", "两张表的首项相同时跳转。", A::Line, I::Blue}, // SameHead
        {"甲小则跳", "IF A < B", "甲表首项较小时跳转。", A::Line, I::Blue}, // LeftFirst
        {"甲下一项", "SKIP A", "划掉甲表最前面的一项。", A::None, I::Teal}, // SkipA
        {"乙下一项", "SKIP B", "划掉乙表最前面的一项。", A::None, I::Teal}, // SkipB
        {"记下甲项", "RECORD", "抄录甲表首项，不移动。", A::None, I::Orange}, // LogA
        {"定位改动", "UPDATE", "让 i 指向需要加量的站，从 1 开始。", A::None, I::Teal}, // UpdateHere
        {"越界则跳", "IF PAST", "当 i 大于站数时跳转。", A::Line, I::Blue}, // Beyond
        {"区间加量", "ADD Δ", "只给树状数组的第 i 格加上改变量。", A::None, I::Orange}, // ChangeBlock
        {"向上更新", "i + LOWBIT", "把 i 加上它的最低位权值。", A::None, I::Plum}, // BitUp
        {"定位查询", "QUERY", "清空小计，让 i 指向查询右端。", A::None, I::Teal}, // QueryHere
        {"到零则跳", "IF ZERO", "索引 i 为零时跳转。", A::Line, I::Blue}, // Reached
        {"累加区间", "SUM += T", "把树状数组第 i 格存的区间和累加到小计。", A::None, I::Orange}, // AddBlock
        {"向下查询", "i − LOWBIT", "把 i 减去它的最低位权值。", A::None, I::Plum}, // BitDown
    };
    static_assert(sizeof(items)/sizeof(*items) == int(Op::Count));
    static const Definition unknown{"无效指令","?","这张指令没有定义。",A::None,I::Rose};
    return int(op)>=0&&op<Op::Count?items[int(op)]:unknown;
}
bool Level::allows(Op op) const { return std::find(palette.begin(), palette.end(), op) != palette.end(); }
using P=Puzzle;
bool Level::tree() const { return !extended() && (chapter==5 || puzzle==P::ForestWalk || (chapter==12 && puzzle!=P::Trie)); }
bool Level::graph() const { return !extended()&&(puzzle==P::Districts || chapter==7); }
bool Level::usesStack() const { return puzzle==P::Pairs||puzzle==P::Reverse||puzzle==P::Brackets; }
bool Level::mail() const { return !extended()&&(chapter==1 || puzzle==P::HeadToTail || chapter==3 || puzzle==P::Filter || merge()); }
bool Level::text() const {return puzzle==P::Cascade||puzzle==P::Filter||puzzle==P::Brackets||puzzle==P::Prefix||puzzle==P::Match;}
bool Level::sort() const {return chapter==8&&!extended();}
bool Level::rb() const {return puzzle==P::Repair||puzzle==P::Erase||puzzle==P::Mirror||puzzle==P::Balance;}
bool Level::fixedCursor() const {return puzzle==P::Mirror||puzzle==P::Balance;}
bool Level::network() const {return puzzle==P::Breadth||puzzle==P::Shortest;}
bool Level::merge() const {return puzzle==P::Merge||puzzle==P::ThreeWay;}
bool Level::recursive() const {return puzzle==P::Postorder||puzzle==P::ForestWalk;}
bool Level::editable() const {return extended()||mail()||graph()||tree()||sort()||text()||chapter==10||chapter==11||puzzle==P::Runs||puzzle==P::ReverseLinks||puzzle==P::Compress||puzzle==P::Trie||puzzle==P::Splice;}

namespace {
std::vector<Sample> letters(std::initializer_list<Numbers> list) {
    std::vector<Sample> batch;
    for (auto a : list) { Sample s; s.a = a; batch.push_back(s); }
    return batch;
}
Sample merge(Numbers a, Numbers b) { Sample s; s.a = a; s.b = b; return s; }
Sample range(Numbers a, int from, int to = -1) {
    Sample s; s.a = a; s.goal = from; s.limit = to; return s;
}
Sample board(int root, std::map<int, Node> nodes, int goal = -1) {
    Sample s; s.tree = Tree{root, std::move(nodes)}; s.goal = goal; return s;
}
Sample mirror(int r, bool left) {
    int d = left ? 1 : -1, target = r-5*d, near = r+5*d, far = r+8*d;
    return board(r,{{r, Node{r-5,r+5}}, {target,{}},
        {near,Node{left?-1:far, left?far:-1}}, {far,Node{-1,-1,true}}}, target);
}
// Noncrossing edges on the five-town map. Weight ties are intentional.
Sample routes(std::array<int, 7> w) {
    Sample s;
    s.graph = {{0,1,w[0]},{0,2,w[1]},{1,2,w[2]},{1,3,w[3]},
               {2,3,w[4]},{2,4,w[5]},{3,4,w[6]}};
    return s;
}
std::vector<Sample> sorts() {
    auto list = letters({{4,1,3,2},{3,1,3,1},{0,-1,4,-2}});
    Numbers p{1,2,3,4};
    do {
        if (p == list.front().a) continue;
        Sample s; s.a = p; list.push_back(s);
    } while (std::next_permutation(p.begin(), p.end()));
    return list;
}

std::vector<Level> makeLevels() {
    using P = Puzzle;
    using O = Op;
    const auto morning = letters({{3,1,4,1,5,9},{8},{0,-3,9},{},{2,2,2,2},{7,4,6,3,0,5,8,9}});
    const auto graph = routes({2,4,1,5,3,6,3});
    const auto rb = mirror(10, true);
    const Script kruskal{{O::Cheapest},{O::Linked,0},{O::AddPicked},{O::Jump,0}};
    const std::vector<Op> treeOps{O::Pick,O::Erase,O::RotateL,O::RotateR,O::Red,O::Black,O::Parent,O::Sibling};
    std::vector<Level> classic{
    {P::Delivery,1,"第一袋信","算法与步数",
        "按原顺序寄出所有信件。无论来了几封信，同一份程序都要管用。",
        "前两行只能寄一封信。把「跳转」放在第 3 行，目标设为 01，就能反复收信。空箱再收信会自动结束。",
        "今晚是小栗第一次独自押车。站长把头两步写在了票上，第三步留了个空。",
        {O::In,O::Out,O::Jump,O::Empty,O::End},
        {{O::In},{O::Out}},{{O::In},{O::Out},{O::Jump,0}},morning,3,19},
    {P::HeadToTail,2,"迟到的头封","线性表",
        "把第一封信挪到队尾一次，再依次寄出所有信。空队列也要能处理。",
        "「首移至尾」只执行一次。循环要从收信那一行开始，点击跳转卡右边的行号修改。",
        "头一封的收件人要晚点才到。让它排到队尾，别打乱其他人的顺序。",
        {O::In,O::Out,O::Shift,O::Jump,O::Empty,O::End},
        {{O::Shift}},{{O::Shift},{O::In},{O::Out},{O::Jump,1}},morning,4,20},
    {P::Pairs,3,"双封换位","栈 · 暂存",
        "每两封信交换顺序后寄出。来信总数为偶数，组与组之间顺序不变。",
        "第一封先入栈，寄出第二封后再取出第一封。寄完这一对，跳回第 1 行。入栈和寄出都会腾出双手。",
        "两户邻居的邮箱挂反了。借用木托盘，把每一对信按相反次序寄出去。",
        {O::In,O::Out,O::Push,O::Pop,O::Top,O::Jump,O::Empty,O::End},
        {{O::In},{O::Push},{O::In}},
        {{O::In},{O::Push},{O::In},{O::Out},{O::Pop},{O::Out},{O::Jump,0}},
        letters({{1,2,3,4,5,6},{4,9},{0,-2,7,7},{},{8,4,1,2,0,0,3,5},{9,9}}),7,1},
    {P::Reverse,3,"末班倒序","栈 · 后进先出",
        "整袋信倒过来寄。全部读完再开始寄出，最后一封应该最先送到。",
        "收信之前判断收件箱是否为空，空了就转入出栈循环。空栈取信时若收件箱也空了，程序自然结束。",
        "夜班车从山顶往下开，今天的投递路线整个儿倒过来了。",
        {O::In,O::Out,O::Push,O::Pop,O::Top,O::Empty,O::Jump,O::End},
        {},{{O::Empty,4},{O::In},{O::Push},{O::Jump,0},{O::Pop},{O::Out},{O::Jump,4}},
        letters({{8,2,5,1},{},{3},{2,5,-4,9,1},{4,4,4},{9,0,5,8,4,7}}),7,30},
    {P::Filter,4,"模糊的邮戳","字符串筛选",
        "删除每个字符 X。其余字符保持原顺序，连续的 X 也别漏掉。",
        "收信后分成两条路。遇到 X 就丢弃，其余字符照常寄。两条路的末尾都要回到收信处。",
        "雨水洇开了一串地址，认不清的字都盖上了 X。帮小栗抄出剩下的字母。",
        {O::In,O::Out,O::Drop,O::IsX,O::Jump,O::End},
        {{O::In}},{{O::In},{O::IsX,4},{O::Out},{O::Jump,0},{O::Drop},{O::Jump,0}},
        letters({{'P','X','I','N','X','E'},{'X','X','A','X'},{'X'},{'A','B'},{},{'X','M','X','X','O','X'}}),6,25},
    {P::Inorder,5,"松林寻访","二叉树 · 中序遍历",
        "从根出发，按左子树、根、右子树的顺序访问每个节点一次。",
        "先去最左边。在父节点左边的所有节点访问过后，再访问它。不同批次树形相同，编号会变。",
        "山林的门牌乱了。沿着每根树枝找到住户，把拜访次序记下来。",
        {O::Visit,O::Left,O::Right,O::Parent,O::Home,O::End},
        {{O::Left},{O::Visit}},{{O::Left},{O::Visit},{O::Right},{O::Visit},{O::Home},{O::Visit},{O::Right},{O::Visit}},
        {board(8,{{8,{3,6}},{3,{-1,9}},{9,{}},{6,{}}}),
         board(2,{{2,{5,7}},{5,{-1,1}},{1,{}},{7,{}}})},8,8},
    {P::Districts,6,"划分邮区","并查集",
        "用线路合并邮站。把 A、B、C 归为一区，D、E 归为另一区。两区独立。",
        "先点地图的线路或标牌，再添加「合并」。同一区的邮站只需间接相连，合并过的集合不能直接拆开。",
        "两位邮差要分片送信。只要互相能换班，就算同一邮区。",
        {O::Join,O::End}, {},{{O::Join,0},{O::Join,2},{O::Join,6}},{graph},3,3},
    {P::Routes,7,"山间邮路","最小生成树",
        "连通五座邮站，不留环路。让总里程最短。点地图上的里程来选边。",
        "从短到长挑边。如果两端已经连通，就跳过这条边。五个站只需要四条边。验收会独立计算最短总里程。",
        "铺路的碎石只够一车。所有邮站都要通车，重复的路线就省下来吧。",
        {O::Add,O::Remove,O::Cheapest,O::Linked,O::AddPicked,O::Jump,O::End},
        {},{{O::Add,2},{O::Add,0},{O::Add,4},{O::Add,6}},{graph},4,4},
    {P::Kruskal,7,"雨季改道","Kruskal 算法",
        "雨季改变了里程。只用候选边和条件跳转，为每张地图修出最短邮路。",
        "取出未检查的最短边，若两端已连通就回到开头，否则铺设它再循环。取不到候选边时自动结束。",
        "山路被雨水冲断，里程每天都会变。邮局需要一份能反复使用的规划。",
        {O::Cheapest,O::Linked,O::AddPicked,O::Jump,O::End},
        {{O::Cheapest}},kruskal,{graph,routes({8,2,4,1,5,3,6}),routes({3,3,3,3,3,3,3}),
         routes({9,1,6,2,3,8,1}),routes({5,4,1,6,3,2,7})},4,4},
    {P::Sort,8,"邮袋排班","内部排序",
        "把四只邮袋从小到大排好。每次只许处理相邻两格。所有排列都会测试。",
        "依次比较 1–2、2–3、3–4，最大值就会沉到最右。再对前面三格、两格重复。点击格子之间的标记选位置。",
        "出发前要按重量把邮袋挂上滑索，小袋先到，大袋压阵。",
        {O::Compare,O::Swap,O::Ordered,O::Jump,O::End},
        {},{{O::Compare,0},{O::Compare,1},{O::Compare,2},{O::Compare,0},{O::Compare,1},{O::Compare,0}},sorts(),6,6},
    {P::Merge,9,"两路汇流","外部排序 · 归并",
        "合并甲、乙两队已排序的信件。每次只看两个队首，按升序寄出。",
        "空队列视为正无穷。用「甲不大于乙」选择较小的队首，分别读入、寄出、跳回比较。两队都空再读就结束。",
        "南北两辆邮车同时到站。别把信全倒出来，只看每队最前面的一封。",
        {O::ReadA,O::ReadB,O::Out,O::FirstA,O::Jump,O::End},
        {},{{O::FirstA,4},{O::ReadB},{O::Out},{O::Jump,0},{O::ReadA},{O::Out},{O::Jump,0}},
        {merge({1,4,6},{2,3,7}),merge({},{-1,0,3}),merge({8},{}),merge({1,1,3},{1,2}),merge({},{}),merge({4,5},{0,2})},7,26},
    {P::Search,10,"门牌侦探","二分检索",
        "在有序门牌中找出指定号码。每次检查中点，再决定保留左半或右半。",
        "先取中点。偏小就抬高左界，偏大就降低右界，然后重新取中点。两者都不满足时才确认门牌。",
        "山腰街的门牌排得整整齐齐，小栗想在三次查验内找到收件人。",
        {O::Middle,O::Less,O::More,O::Report,O::Low,O::High,O::Jump},
        {{O::Middle}},{{O::Middle},{O::Less,4},{O::More,6},{O::Report},{O::Low},{O::Jump,0},{O::High},{O::Jump,0}},
        {range({3,7,9,12,15,19,25},19),range({1,3,5,8,9,11,14},1),range({1,4,6,7,9},7),
         range({4,6,8,10,11,12},12),range({-3},-3),range({1,2,3},2)},8,3},
    {P::Directory,11,"翻页寻址","索引 · 范围查询",
        "从页首索引定位起点，再沿叶页逐条抄录指定闭区间内的所有门牌。",
        "先查一次索引。只要没有越过上界，就抄录并前进，跳回越界判断。到末尾或超出范围再结束。",
        "邮册分成了几页。这次的收件人横跨两页，记得沿着页脚的箭头走。",
        {O::Seek,O::Record,O::Next,O::Past,O::Jump,O::End},
        {{O::Seek}},{{O::Seek},{O::Past,5},{O::Record},{O::Next},{O::Jump,1},{O::End}},
        {range({2,4,6,9,11,15},4,11),range({1,3,6,10,12,13},4,10),range({2,3,5,8,9,11},0,2),
         range({1,2,3,5,6,7},8,12),range({1,2,5,7,9,11},7,11)},6,19},
    {P::Repair,12,"树冠扶正","红黑树 · 修复",
        "树冠失衡了。保留所有节点，通过旋转或染色，让它成为合法的红黑树。",
        "黑色的 10 右边有两个连续的红节点。试着让 15 上升，检查根的颜色和两侧黑高。最终树形可以不同。",
        "档案树被风刮歪了。黑板允许试错，所有印章在程序结束时才会接受检查。",
        {O::Pick,O::RotateL,O::RotateR,O::Red,O::Black,O::Parent,O::Sibling},
        {},{{O::RotateL,10},{O::Black,15},{O::Black,18}},
        {board(10,{{10,{-1,15}},{15,{-1,18,true}},{18,{-1,-1,true}}})},3,1},
    {P::Erase,12,"少一枚黑印","红黑树 · 删除",
        "删除节点 5，保留其他节点，并恢复红黑树性质。中途可以暂时失衡。",
        "先删除黑叶 5，左边的黑高会少一层。把 10 左旋，让 15 成为根，再看看 18 应该是什么颜色。",
        "五号住户搬走了。取下那枚黑印，再让每条通往空叶的路径重新平衡。",
        treeOps,{},{{O::Erase,5},{O::RotateL,10},{O::Black,18}},{rb},3,1},
    {P::Mirror,12,"镜像来信","红黑树 · 条件修复",
        "游标起点就是待删黑叶。只用游标，处理左右镜像、编号不同的四棵树。",
        "先判断目标在哪一侧。删除后游标在父节点，朝缺口方向旋转，游标会到新根。走向远侧的红孩子，再染黑。",
        "总部寄来四份镜像档案。编号会变，这次只能靠亲属关系识别节点。",
        {O::IsLeft,O::Erase,O::RotateL,O::RotateR,O::Left,O::Right,O::Black,O::End},
        {},{{O::IsLeft,6},{O::Erase},{O::RotateR},{O::Left},{O::Black},{O::End},{O::Erase},{O::RotateL},{O::Right},{O::Black}},
        {rb,mirror(20,false),mirror(30,true),mirror(54,false)},10,1}
    };
    return expandCampaign(std::move(classic));
}
} // namespace

const std::vector<Level> &levels() {
    static const auto all = makeLevels();
    return all;
}
} // namespace post
