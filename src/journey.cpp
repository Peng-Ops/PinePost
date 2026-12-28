#include "lessons.h"
#include <algorithm>

namespace post {
using P=Puzzle;
const Stop& stop(int chapter){
    static const Stop list[]={
        {"松针镇","18:30","算法与复杂度",1,
         "小栗，接好钥匙。\n头一回让你独自押车，赶上的倒是夜邮的最后一趟。",
         "师傅，还有封信落在柜里。没写门牌，就写着『给最后一个来收信的人』。",
         "我问过售票员，那封信是十年前投进来的。沿途十二站各盖一个戳，收信人自己就会找上门来。你试试。","一把铜钥匙"},
        {"河岔站","19:30","线性表与链表",3,
         "先别开车！月台只够停三节。后面那两节得换个位置，我得把自行车抬上来。",
         "你好像认识这封信。信封背面画着一辆车，连你车筐上的缺口都画出来了。",
         "画车的是你师傅。他说哪天邮车停了，咱们就骑车接着跑。我这车十年没换，铃铛倒换了三个。","缺口车铃"},
        {"双桥里","20:30","栈与队列",3,
         "桥这头的门牌从东往西排，过了桥又反过来。我第一次送信，自己那封也送错了。",
         "我把信按两条街重新分了。桥那边的回信，你明天还能带回来吗？",
         "能。桥底下那家修车铺答应帮忙收信。老板还问，以后能不能继续收到外孙画的恐龙。你说呢？","桥下的纸船"},
        {"灯塔港","21:30","字符串与 KMP",2,
         "听，电报机又打了一遍呼号。雾大，看不见船，我得靠它数今晚还有几条船没回来。",
         "刚才那几声有个字母重在一起。我把整卷纸带摊开，重新数给你。",
         "船齐了。你那封老信的角上也有这串呼号。我翻了值班簿，那晚是我妈收的信。她说灯塔的信箱一直都在。","一格灯光"},
        {"冷杉坡","22:30","二叉树",4,
         "小声点，孩子刚睡。我去山上巡夜，你替我看看窗户。岔路口那盏灯永远最后熄。",
         "我还看见半山腰有一盏灯在晃。是有人在等车吗？",
         "在等你。林场的小家伙昨晚学会写自己的名字，怕你过去得太快，早早就守着了。信封上那棵小树是他画的。","一枝冷杉"},
        {"萤火谷","23:30","树与并查集",1,
         "电台还通着吗？听说谷里有些信要倒四次手。把那几户的回信地址抄给我。",
         "都记下了。师傅，这一站的戳跟我帽子上的图案一样。",
         "那枚帽徽是萤火谷的铜匠打的。当年我弄丢一枚，他又做了两枚。多出来的那枚，总算有人戴了。","小铜帽徽"},
        {"雁汀","00:30","图与最短路",2,
         "刚才下了一场大雨。两段路不通了，医生却等着把五只药箱送到各站。",
         "先让近处的站报平安。我把还能走的路和里程重新画一遍。",
         "最远那只也到了。我在地图角上补了一条细线，明天起，药船每周三替我们带一次信。","折过的地图"},
        {"雨棚站","01:30","内部排序",4,
         "你听棚顶上这个响动。雨一停，山上的吊车就来。最重那袋得放在最容易够到的位置。",
         "里面装了什么，连邮袋都压出四个角了？",
         "十二只新信箱的底座。小栗，你师傅没跟你说吗？抬到站台上去，每站留一只。","一把吊钩"},
        {"白鹿岭","02:30","外部排序",2,
         "山口的风把交接单吹散了。每卷纸带里面的次序还在，可我的桌子就这么一点儿大。",
         "把三卷都递过来，我一次只抽一张。你把炉子往窗边挪挪，纸边快烤卷了。",
         "新信箱都签收了，十二份回执缝在一起，刚好够绕一圈。炉上还搁着一壶姜茶，趁热。","一杯姜茶"},
        {"七号街","03:30","查找与哈希",3,
         "七只柜子，钥匙倒有二十多把。听说门牌要重排，我得先给来领信的人留张图。",
         "这里有张没写号码的领信条，上面怎么是我的爪印？",
         "你小时候够不着柜门，踩着我的车座，用爪子按了个章。那天你说长大以后要去每一站收信。","小爪印"},
        {"旧书楼","04:30","B 树与 B+ 树",4,
         "十年前的值班册在最里头。别一摞摞搬，照着页签找。找到你的名字，念给我听听。",
         "『今晚小栗投来一封信。约好由最后一个来收信的人拆开。』底下一行好像蹭花了。",
         "我认得那字。写的是『等我长高了，就换我来』。小栗，你现在够得着那只柜子了吧？","一张旧页签"},
        {"晨湾","05:30","高级树结构",1,
         "我在站台等你。十二站的更正单都在最后一袋里。要是忙不过来，我上车帮你。",
         "您就在那儿等着吧。这袋我自己来。还有一封信，等我亲手交给收信人。",
         "致小栗。你盖完了最后一枚戳。十年前你投下的信，现在请你自己拆开。","日出邮戳"}
    };
    return list[std::clamp(chapter,1,12)-1];
}
QString speaker(int n){return QStringList{"见习邮差  小栗","老站长  岑伯","报务员  阿沫","骑手  豆丁","守林人  乔姨"}.value(n);}
int firstOf(int chapter){
    int k=0;for(auto &l:levels()){if(l.chapter==chapter)return k;++k;}return -1;
}
int countIn(int chapter){
    return int(std::count_if(levels().begin(),levels().end(),[=](auto &l){return l.chapter==chapter;}));
}
QString where(int m){
    int chap=levels().at(m).chapter;
    return QString("%1-%2").arg(chap,2,10,QChar('0')).arg(m-firstOf(chap)+1,2,10,QChar('0'));
}
QString jobTitle(int m){return where(m)+"  "+levels().at(m).title;}
QString insight(P p){
    if(p>=P::Fold)return practice::insight(p);
    switch(p){
    case P::Delivery:return "每封信都要收、寄、跳转。最后再收一次空箱，n 封信一共走 3n + 1 步。";
    case P::NoZero:return "每封信只看一次，寄出和丢弃都腾出双手。信的数量翻倍，工作量也大致翻倍。";
    case P::Total:return "不必记住每一笔，计数器始终等于读过的票款之和。无论有几笔，只用一个额外格子。";
    case P::HeadToTail:return "把链表头接到尾部时只改少数几条链接。循环入口决定了这次调动会发生几回。";
    case P::Splice:return "已知前驱时，摘接一节只改常数个指针。节点的编号始终不变，变化的是下一节。";
    case P::ReverseLinks:return "P 后面是已经翻转的部分，C 后面是还没处理的部分。T 在改写时保住了余下的链。";
    case P::Pairs:return "第二封先寄时只有第一封需要暂存。无论有多少对，栈的峰值都可以保持在一。";
    case P::Reverse:return "最后入栈的信最先出来。倒序要暂存整袋，n 封信就需要 n 个位置。";
    case P::Weave:return "候车队按先进先出工作。奇数和偶数各自保持到达顺序，这叫稳定划分。";
    case P::Brackets:return "栈深就是还没配对的左括号数。空栈遇到右括号可以立刻判错，结尾还要检查栈是否为空。";
    case P::Filter:return "筛选只决定当前字符的去留，没有打乱其余字符的顺序。连续的 X 也要逐个处理。";
    case P::Prefix:return "失配时，已经匹配的前缀末尾可能还藏着更短的前缀。沿 π 退回去，主串位置不用倒退。";
    case P::Match:return "命中后沿 π 回退，保留可以重用的后缀。这样两个呼号共用一个字母时也不会漏报。";
    case P::Inorder:return "先遍历左树，再访问根，最后遍历右树。只有二叉搜索树的中序结果一定按键递增。";
    case P::Preorder:return "沿左链向下时先访问并记住节点，弹出后转向右树。额外栈的深度不会超过树高。";
    case P::Postorder:return "递归会替你保存来处。两个孩子都完成后再处理根，正好适合统计一整棵子树。";
    case P::ForestWalk:return "只给每个节点留两个指针，也能表示任意多的孩子。第一个通向孩子，第二个串起兄弟。";
    case P::Districts:return "合并的顺序可以不同。判定同一邮区只关心两个站沿父指针走到的根是否相同。";
    case P::Compress:return "一次查询顺便缩短了整条路径。下次从沿途任何一个点出发，一步就能找到根。";
    case P::Routes:return "五个站用四条边就能连成树。里程相同的边可能产生几棵不同的最优树。";
    case P::Kruskal:return "按权重从小到大考察边，跳过已经连通的两端。每次接纳都会让连通分量数减少一。";
    case P::Breadth:return "在入队时就登记，防止被另一条路重复发现。队列把离起点相同跳数的站排在一起。";
    case P::Shortest:return "边权非负时，每次确定的最小暂定距离都不会再缩短。再用它尝试更新相邻各站。";
    case P::Sort:return "一轮从左向右的比较能把最大值推到末尾。每排定一个位置，下一轮就能少比较一对。";
    case P::InsertSort:return "游标左边已有序。新票每跨过一张较大的票，就少一个逆序对。近乎有序时只需少量交换。";
    case P::Heap:return "从最后一个父项逆向处理，轮到每个节点时，两棵子树都已经是堆。自底向上建堆只需线性时间。";
    case P::Merge:return "各条纸带内部有序，所以未寄出的最小值一定在某个队首。不必把两卷同时装进内存。";
    case P::ThreeWay:return "三条带只比较队首。队首相等时先取靠前的带，就能保留同键记录的原次序。";
    case P::Runs:return "短段先合并，让长段少抄几次。总写盘量等于每段长度乘它在合并树中的深度，再求和。";
    case P::Search:return "看一眼中点，就能排除近一半的门牌。即使门牌数量翻一倍，最多也只需多查一次。";
    case P::Lower:return "相等仍向左缩。循环结束时，左界左边的元素全小于目标，左界正是需要的插入位置。";
    case P::Hash:return "发生冲突时，查找和插入必须按同一条路线探测。装得越满，连续占用的格子越可能拖慢查找。";
    case P::BTree:return "页内关键字把范围分成若干段。目标可以直接在内部页命中，不一定要走到叶子。";
    case P::Directory:return "B+ 树把完整记录留在叶页。先查一次下界，再顺着叶链走到上界，省下了重复查根的开销。";
    case P::BPlus:return "叶页分裂时，右页首键会复制到父页。记录本身留在叶页，范围扫描时才能读全。";
    case P::Trie:return "前缀相同的地址共用一段路径。在节点保存子树词数后，查询只要沿前缀走一遍。";
    case P::AVL:return "先旋孩子，再旋失衡点，能把折线拉直。旋转改变高度，却保持了中序排列。";
    case P::Splay:return "访问后把常用键转到根附近。伸展树允许某一次很慢，按标准伸展规则看一串访问，摊还代价才是对数级。";
    case P::Repair:return "检查三件事。根是黑的，红节点没有红孩子，从同一点到每个空叶的黑节点数相同。";
    case P::Erase:return "删去黑叶后，先数一数哪条路径缺黑。要让兄弟节点上升，就围绕父节点向缺黑的一侧旋转。";
    case P::Mirror:return "把左右位置换成亲属关系，就能把同一套判断用在镜像的树上，与节点编号无关。";
    case P::Balance:return "实际移走的可能是后继。把缺黑记在补位点上，先把红兄弟变成黑兄弟，再根据近侄和远侄的颜色处理。";
    default:return {};
    }
}
QString prompt(P p){
    switch(p){
    case P::Delivery:return "把「跳转」接在第 3 行，目标选 01。";
    case P::Total:return "别忘了空袋也要报总数。";
    case P::Topo:return "编号旁的小牌写着剩余入度。";
    case P::Huffman:return "点树根选编号，也能自动取最轻树。";
    case P::Splice:return "点车厢选前驱，再摘下或接回。";
    case P::ReverseLinks:return "先留住 T，再动 C 的箭头。";
    case P::Pairs:return "第一封先留在木盘里。";
    case P::Reverse:return "收齐以后再动栈。";
    case P::Weave:return "奇数先去候车队。";
    case P::Brackets:return "用栈记住还没配上的左括号。";
    case P::Match:return "整词命中后还要保留后缀。";
    case P::Prefix:return "从第二个字符开始比。";
    case P::Filter:return "手里是 X 就丢掉。";
    case P::Routes:case P::Districts:return "先点里程牌，再取指令。";
    case P::Kruskal:return "取最短边，绕开环路。";
    case P::Sort:return "点两格之间的箭头选择位置。";
    case P::Lower:return "相等的时候仍然向左找。";
    case P::Hash:return "格子占了就试下一格。";
    case P::BPlus:return "四项才需要拆页。";
    case P::Erase:case P::Repair:case P::Splay:case P::AVL:return "点节点，再添加指令。";
    case P::Mirror:return "游标指向待删的黑叶。";
    case P::Balance:return "先删目标，注意 X 两侧的颜色。";
    default:return {};
    }
}
QString workshopBrief(const Level& l,const Sample& s){
    switch(l.puzzle){
    case P::Erase:case P::Mirror:return QString("删除节点 %1，保留其他节点并恢复红黑树性质。中途可以暂时失衡。").arg(s.goal);
    case P::Balance:return QString("删除目标 %1 并修复这棵树。把补位点记为 X，按亲属关系旋转和染色。").arg(s.goal);
    case P::Splice:return "每次只摘下一节，接在指定前驱后面。0 号代表车头。让车序与下方目标一致。";
    case P::Splay:return QString("通过旋转把 %1 送到根，保持二叉搜索树次序。保留所有键。").arg(s.goal);
    case P::Sort:return QString("将 %1 只邮袋按重量从小到大排好。每次只能处理相邻位置。").arg(s.a.size());
    default:return l.brief;
    }
}
QString workshopHint(const Level& l,const Sample& s){
    switch(l.puzzle){
    case P::Erase:case P::Balance:case P::Mirror:
        return QString("删去 %1 时留意它的孩子。若有两个孩子，真正从原位置移走的是它的后继。比较补位点与另一侧的黑高。").arg(s.goal);
    case P::Sort:return "从左到右比较相邻两项，最大值会移到最右边。然后在剩下的部分重复。";
    case P::Repair:return "红节点下面不能再有红节点。先看根的颜色，再沿每条路一直数到黑色空叶。";
    case P::Splay:return "看目标在父节点的哪边。它在左侧，围绕父节点右旋可以让它升一层，右侧则左旋。";
    case P::AVL:return "角标显示左高减右高。左边过高就考虑右旋，若左孩子右侧更重，先左旋那个孩子。右边过高则对称处理。";
    case P::Splice:return "从车头开始对照目标车序。找到应当接入的下一节，把它从原前驱后面摘下，再接到已排好的一段后面。";
    case P::Inorder:return "先找最左的节点。记下它，再返回上一个没访问的父节点。先访问根，之后才进入右子树。";
    default:return l.hint;
    }
}
QString targetOf(const Level& l,const Sample& s){
    if(l.extended())return practice::objective(l,s);
    switch(l.puzzle){
    case P::Brackets:return goal(l,s)[0]?"验收   合格":"验收   退件";
    case P::Districts:return "邮区   A B C   /   D E";
    case P::Routes:case P::Kruskal:return s.budget?QString("建路 ≤ %1    送药 ≤ %2").arg(s.budget).arg(s.deadline):"连通五站   ·   总里程最短";
    case P::Shortest:return "起点 A   ·   五站最短距离";
    case P::Heap:return "每个父项 ≥ 左右孩子";
    case P::Runs:return QString("最少写入   %1").arg(optimalMerge(s.a));
    case P::Search:case P::BTree:return QString("目标门牌   %1").arg(s.goal);
    case P::Lower:return QString("查找   ≥ %1 的首个位置").arg(s.goal);
    case P::Directory:return QString("范围   %1 ≤ 门牌 ≤ %2").arg(s.goal).arg(s.limit);
    case P::Hash:return "地址   0 至 6   ·   取余后探测";
    case P::BPlus:return QString("插入   %1   ·   每页至多 3 项").arg(s.goal);
    case P::Splay:return QString("新根   %1   ·   保持键序").arg(s.goal);
    case P::AVL:return "各节点左右高度差 ≤ 1";
    case P::Repair:return "根黑   ·   无双红   ·   等黑高";
    case P::Erase:case P::Mirror:case P::Balance:return QString("删除 %1   ·   恢复红黑性质").arg(s.goal);
    case P::Inorder:return "左树   →   根   →   右树";
    case P::Preorder:return "根   →   左树   →   右树";
    case P::Postorder:return "左树   →   右树   →   根";
    case P::ForestWalk:return "本站   →   孩子   →   兄弟";
    case P::Compress:return QString("起点   %1   ·   沿途直连根").arg(s.goal);
    default:return "目标   "+series(l,goal(l,s),"  ");
    }
}
} // namespace post
