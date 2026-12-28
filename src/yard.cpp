#include "yard.h"
#include <QJsonArray>
#include <algorithm>

namespace post::yard {
using K=Kind;
using T=Tool;
namespace {
using Tools=std::vector<Button>;
}
const Button& button(Tool t){
    static const std::array<Button,int(T::Count)> all{{
        {T::Clear,"清空现场","清空当前结构，可以撤销。"},
        {T::Demo,"装入示例","换成一份可编辑的示例。原来的操作可以回退。"},
        {T::Put,"放入","把当前数字放入结构。"},
        {T::Take,"取出","从可取的一端拿走一件。"},
        {T::Look,"查看","查看下一件，不取走。"},
        {T::Duplicate,"复制栈顶","将栈顶的包裹再放一份。"},
        {T::Turn,"交换栈顶","交换最上面的两件包裹。"},
        {T::Shuffle,"队首转队尾","将第一位移到队尾，其他顺序不变。"},
        {T::InsertAfter,"后插一节","点选车厢后，在它后面插入新编号。"},
        {T::Cut,"摘下车厢","点车厢选择要取下的一节。"},
        {T::Reverse,"反转整列","逐个改写后继，让车头朝另一侧。"},
        {T::MoveFirst,"调到车头","把选中的车厢挂在最前面。"},
        {T::Text,"接入电报","把字母追加到上排电报，最多 10 个。"},
        {T::Pattern,"接入呼号","把字母追加到模式串，最多 7 个。"},
        {T::EraseText,"退一格电报","删去上排最后一个字母，回到匹配起点。"},
        {T::ErasePattern,"退一格呼号","删去模式串的最后一个字母，重建前缀表。"},
        {T::Tick,"比较一次","只做一次字符比较。失配时注意文本是否前进。"},
        {T::Run,"匹配到底","找出所有命中，包含重叠的起点。"},
        {T::Restart,"重置游标","保留两行字母，从头开始匹配。"},
        {T::Lift,"上浮","选一只邮袋，重于父节点时一路上浮。"},
        {T::Sink,"下沉","与较重的孩子交换，直到无需下沉。"},
        {T::Build,"建大根堆","从末个非叶子开始，自底向上调整为大根堆。"},
        {T::SwapUp,"与父交换","手动交换选中的邮袋及其父节点。"},
        {T::PopMax,"取最大件","取堆顶，用最后一项补位，再下沉。"},
        {T::Connect,"铺路或改价","点两个站，用当前数字作为里程。可重复选路改价。"},
        {T::Remove,"拆除线路","移除两站间的直接连线。"},
        {T::Roads,"最小生成树","按里程选边并跳过环。断开的图会显示最小生成森林。"},
        {T::Shortest,"最短路线","从起点用 Dijkstra 找到终点，高亮实际路线。"},
        {T::Breadth,"广度广播","从起点出发，按字母顺序将未到访的邻站入队。"},
        {T::Store,"插入编号","存入当前数字。重复编号不会重复登记。"},
        {T::Find,"查找编号","按当前规则查询，沿途亮起经过的位置。"},
        {T::Discard,"删除编号","删掉当前编号。可点击已有数字选中它。"},
        {T::Stride,"切换探测法","保留原有编号，用另一种探测法重新装柜。"},
        {T::Range,"范围查询","先点一个门牌，再拨数字。查询两个端点之间的所有门牌。"},
        {T::AddNode,"插入节点","按搜索树次序插入。根为黑，其他新灯为红，颜色由你修复。"},
        {T::DeleteNode,"删除节点","移走当前节点，用中序后继补位。随后可以手动修复。"},
        {T::RotateLeft,"左旋","让右孩子升到当前节点的位置，保持中序次序。"},
        {T::RotateRight,"右旋","让左孩子升到当前节点的位置，保持中序次序。"},
        {T::Paint,"切换颜色","将红灯改为黑灯，或将黑灯改为红灯。"},
        {T::Scan,"查看黑高","比较从根到每个黑色空叶所经过的黑点数。"}
    }};
    return all.at(int(t));
}
const Station& station(K kind){
    auto tools=[](std::initializer_list<T> ops){
        Tools list;for(auto op:ops)list.push_back(button(op));return list;
    };
    static const std::array<Station,count> all{{
        {"栈","货架仓库","试试 3、6、9 依次入栈，再取出两件。",3,tools({T::Put,T::Take,T::Look,T::Duplicate,T::Turn})},
        {"队列","月台候车室","把几封信排成一行，看看队首转到队尾后谁先离开。",8,tools({T::Put,T::Take,T::Look,T::Shuffle})},
        {"链表","换挂车场","先往尾部加一节车厢。点选车厢后可以插入、摘下或调到车头。",1,tools({T::Put,T::InsertAfter,T::Cut,T::MoveFirst,T::Reverse})},
        {"电报","雾港电报机","用 A 到 Z 键选字母，分别加入电报和呼号，再观察 KMP 回退。",0,tools({T::Text,T::Pattern,T::EraseText,T::ErasePattern,T::Tick,T::Run,T::Restart})},
        {"堆","山顶吊装机","新件先放在末尾。点选邮袋练习上浮、下沉，或一次建好大根堆。",7,tools({T::Put,T::Lift,T::Sink,T::SwapUp,T::Build,T::PopMax})},
        {"图","铁路调度台","依次点击两站，拨好里程再铺路。也可以点里程牌直接选路。",4,tools({T::Connect,T::Remove,T::Roads,T::Shortest,T::Breadth})},
        {"哈希表","七号储物柜","试着存入 0、7、14。点柜内数字可选中，切换探测法会重新装柜。",7,tools({T::Store,T::Find,T::Discard,T::Stride})},
        {"B+ 树","旧书楼档案室","每个叶页放两到三个门牌。写入第四个门牌时，观察右页首键。",4,tools({T::Store,T::Find,T::Discard,T::Range})},
        {"红黑树","黑印灯林","点灯笼选中节点，自由旋转、染色或删除。允许暂时失衡。",10,tools({T::AddNode,T::DeleteNode,T::RotateLeft,T::RotateRight,T::Paint,T::Find,T::Scan})}
    }};
    return all.at(int(kind));
}
bool allowed(K kind,T t){
    if(t==T::Demo||t==T::Clear)return true;
    const auto& tools=station(kind).tools;
    return std::any_of(tools.begin(),tools.end(),[&](auto& def){return def.op==t;});
}
bool usesValue(T t){
    switch(t){
    case T::Put:case T::InsertAfter:case T::Text:case T::Pattern:case T::Connect:
    case T::Store:case T::Find:case T::Discard:case T::Range:case T::AddNode:
    case T::DeleteNode:case T::RotateLeft:case T::RotateRight:case T::Paint:return true;
    default:return false;
    }
}
QString describe(K kind,Operation op){
    QString label=button(op.tool).title;
    if(kind==K::Rail&&op.tool!=T::Demo&&op.tool!=T::Clear&&op.tool!=T::Roads){
        label+="  "+QString(QChar('A'+op.at));
        if(op.tool!=T::Breadth)label+="–"+QString(QChar('A'+op.to));
    }
    if(kind==K::Telegraph&&usesValue(op.tool))return label+"   "+QChar('A'+op.value);
    if(op.tool==T::InsertAfter)return label+QString("   #%1  →  %2").arg(op.at+1).arg(op.value);
    if(op.tool==T::Range)return label+"  "+QString::number(op.at)+"–"+QString::number(op.value);
    if((kind==K::Chain||kind==K::Heap)&&op.at>=0&&!usesValue(op.tool)&&op.tool!=T::Build&&op.tool!=T::Reverse&&op.tool!=T::PopMax&&op.tool!=T::Clear&&op.tool!=T::Demo)
        label+=QString("   #%1").arg(op.at+1);
    return usesValue(op.tool)?label+"   "+QString::number(op.value):label;
}
QString Tape::append(K kind,Operation op){
    if(pos>=limit)return "这本记录已满。可以回退后改写，或另起一本。";
    auto err=apply(kind,op,board);
    if(err.isEmpty()){
        moves.resize(pos);moves.push_back(op);++pos;
    }
    return err;
}
bool Tape::seek(K kind,int n){
    if(n<0||n>int(moves.size()))return false;
    if(n==pos)return true;
    // Sequential replay advances the existing board once per click. Only a
    // backwards seek needs reconstruction from the beginning of the tape.
    int begin=n>pos?pos:0;
    Board next=begin?board:blank(kind);
    for(int i=begin;i<n;i++)if(!apply(kind,moves[i],next).isEmpty())return false;
    board=std::move(next);pos=n;return true;
}
Workbook::Workbook(){
    for(int i=0;i<count;++i)entries[i].board=blank(K(i));
}
QJsonObject Workbook::encode()const{
    QJsonArray all;
    for(const auto& tape:entries){
        QJsonArray moves;
        for(auto m:tape.moves)moves.append(QJsonArray{int(m.tool),m.value,m.at,m.to});
        all.append(QJsonObject{{"moves",moves},{"cursor",tape.pos}});
    }
    return {{"type",int(kind)},{"sheets",all}};
}
bool Workbook::decode(const QJsonObject& doc){
    auto list=doc["sheets"].toArray();int type=doc["type"].toInt(-1);
    if(list.size()!=count||type<0||type>=count)return false;
    Workbook verified;verified.kind=K(type);
    for(int i=0;i<count;i++){
        const auto item=list.at(i);
        if(!item["moves"].isArray())return false;
        auto actions=item["moves"].toArray();
        if(actions.size()>limit)return false;
        auto& tape=verified.entries[i];
        for(const QJsonValue value:actions){
            auto a=value.toArray();
            if(a.size()!=4)return false;
            int op=a[0].toInt(-1);
            if(op<0||op>=int(T::Count))return false;
            Operation action{T(op),a[1].toInt(-2),a[2].toInt(-2),a[3].toInt(-2)};
            if(!tape.append(K(i),action).isEmpty())return false;
        }
        if(!tape.seek(K(i),item["cursor"].toInt(-1)))return false;
    }
    *this=std::move(verified);return true;
}
} // namespace post::yard
