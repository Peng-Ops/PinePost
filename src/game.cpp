#include "lessons.h"
#include "dispatch.h"
#include <algorithm>
#include <iterator>
#include <QDataStream>
#include <QIODevice>

namespace post {
using P = Puzzle;
using O = Op;
QString argumentIssue(const Level& l,const Sample& t,int lines,Card card){
    if(!l.allows(card.op))return "本关没有这条指令。";
    int k=card.arg;
    switch(def(card.op).arg){
    case Arg::None:break;
    case Arg::Node:
        if(k!=current&&(l.fixedCursor()||!t.tree.nodes.count(k)))return QString("这棵树上没有可选的节点 %1。").arg(k);
        break;
    case Arg::Line:
        if(k<0||k>=lines)return "跳转的目标行不存在。";
        break;
    case Arg::Edge:
        if(k<0||k>=int(t.graph.size()))return "这张地图上没有这条线路。";
        break;
    case Arg::Pair:
        if(k<0||k>=int(t.a.size())-1)return "当前邮袋数量不足，不能比较这一对。";
        break;
    case Arg::Link:
        if(k<0||k>int(t.a.size()))return "这列车没有这个编号的车厢。";
        break;
    case Arg::Role:
        if(k<Gap||k>Distant)return "请选择补位点、父节点、兄弟或侄节点。";
        break;
    case Arg::Run:
        if(k<0||k>=practice::optionCount(l,t)){
            if(l.puzzle==P::Huffman)return "子树编号超过这批叶子可以组成的范围。";
            if(l.puzzle==P::Topo)return "请指定一个现有的车站。";
            return "这批数据中没有这一段。";
        }
        break;
    }
    return {};
}
State start(const Level &l, const Sample &test) {
    State s;
    s.a = test.a; s.b = test.b; s.c=test.c; s.tree = test.tree;
    s.hi = int(s.a.size()) - 1;
    s.cursor = l.tree() ? (test.goal < 0 ? test.tree.root : test.goal) : -1;
    initAdvanced(l,test,s);
    if(l.extended())practice::prepare(l,test,s);
    return s;
}
QString value(const Level &l, int v) {
    if(l.puzzle==P::Breadth && v>=0 && v<towns)return QString(QChar('A'+v));
    if(l.puzzle==P::Shortest && v>=infinity)return "∞";
    return l.text() && v>=32 && v<=126 ? QString(QChar(v)) : QString::number(v);
}
QString series(const Level &l, const Numbers &a, const QString &sep) {
    QStringList list;
    for (int x : a) list << value(l,x);
    return list.isEmpty() ? QString("空") : list.join(sep);
}
Numbers goal(const Level &l, const Sample &test) {
    if(l.extended())return practice::expected(l,test);
    Numbers a = test.a;
    switch (l.puzzle) {
    case P::HeadToTail: if (!a.empty()) std::rotate(a.begin(),a.begin()+1,a.end()); break;
    case P::Pairs: for (size_t i=1; i<a.size(); i+=2) std::swap(a[i-1],a[i]); break;
    case P::Reverse: std::reverse(a.begin(),a.end()); break;
    case P::Filter: a.erase(std::remove(a.begin(),a.end(),'X'),a.end()); break;
    case P::Inorder: return test.tree.ordered();
    case P::ThreeWay: a.insert(a.end(),test.c.begin(),test.c.end()); [[fallthrough]];
    case P::Merge: a.insert(a.end(),test.b.begin(),test.b.end()); [[fallthrough]];
    case P::InsertSort:case P::Sort: std::sort(a.begin(),a.end()); break;
    case P::Search: return {test.goal};
    case P::Directory:
        a.erase(std::remove_if(a.begin(),a.end(),[&](int x){return x<test.goal || x>test.limit;}),a.end());
        break;
    default: return expectedAdvanced(l,test);
    }
    return a;
}

// Only backward jumps can form a loop. Compare state that affects the next
// instruction, excluding cosmetic text, score and write-only output values.
static QByteArray checkpoint(const Level& l,const State& s) {
    QByteArray b;
    QDataStream io(&b,QIODevice::WriteOnly);
    auto seq=[&](const auto &list){
        io<<int(list.size());
        for(const auto &i:list)io<<i;
    };
    io<<s.pc<<s.cursor<<s.lo<<s.hi<<s.chosen<<s.hand.has_value()<<s.hand.value_or(0);
    seq(s.a);seq(s.b);seq(s.c);seq(s.stack);seq(s.queue);seq(s.links);seq(s.tried);
    seq(s.next);seq(s.table);seq(s.trail);
    // Minimum reports validate their count. Replacement selection records it
    // when a new run starts. Other puzzles never read this register.
    if(l.puzzle==P::MinStack||l.puzzle==P::Selection)io<<int(s.out.size());
    io<<s.prev<<s.cached<<s.held<<s.border<<s.item<<s.counter<<s.neighbour
      <<s.reported<<s.gap<<s.gapParent<<s.gapLeft<<s.debt<<int(s.pages.size());
    for(auto &page:s.pages)seq(page);
    io<<s.tree.root;
    for(auto &[key,node]:s.tree.nodes)io<<key<<node.left<<node.right<<node.red;
    return b;
}

void advance(const Level &l, const Sample &test, const Script &p, State &s) {
    if (s.ended) return;
    auto fail = [&](const QString& msg) { s.error = msg; s.ended = true; };
    if(p.size()>maxLines){fail("程序超过行数上限。");return;}
    if (s.pc < 0 || s.pc >= int(p.size())) { fail("请先放入指令。"); return; }
    if (s.steps >= stepLimit) { fail("执行已达 512 步。检查循环有没有出口。"); return; }
    const Card c = p[s.pc];
    s.addedKey.clear();
    s.last = s.pc++;
    ++s.steps;
    if (auto problem=argumentIssue(l,test,int(p.size()),c);!problem.isEmpty()){
        fail(problem+"点卡片右端重新选择。");return;
    }
    const auto &info = def(c.op);
    const int k = c.arg == current ? s.cursor : c.arg;
    if (info.arg == Arg::Node && !s.tree.nodes.count(k)) {
        fail("节点不存在，请检查它是否已经被删除。"); return;
    }
    s.message = info.name;
    auto take = [&](Numbers &queue) {
        if (s.hand) { fail("手里还有信，处理完它再收下一封。"); return; }
        if (queue.empty()) {
            if (s.a.empty() && s.b.empty() && s.c.empty()) { s.ended = true; s.message = "收件已空"; }
            else fail("这队已经空了，请从另一队取信。");
            return;
        }
        s.hand = queue.front();
        queue.erase(queue.begin());
        s.message += "  " + value(l,*s.hand);
    };
    auto branch = [&](bool yes) {
        if (yes) {
            s.pc = c.arg;
            s.message = QString("跳到第 %1 行").arg(c.arg+1);
        } else s.message = "条件不成立，继续";
    };
    auto follow = [&](int key) {
        if (key < 0 || !s.tree.nodes.count(key)) fail("这个方向没有节点，无法继续移动。");
        else { s.cursor = key; s.message += "  " + QString::number(key); }
    };
    auto atMiddle = [&]() {
        const bool valid = s.cursor >= s.lo && s.cursor <= s.hi;
        if (!valid) fail("请先用「取中点」查验当前区间。");
        return valid;
    };
    switch(l.puzzle){
    case P::Delivery:case P::HeadToTail:case P::NoZero:case P::Total:case P::Reverse:
    case P::Filter:case P::Inorder:case P::Merge:case P::ThreeWay:case P::Directory:
    case P::Splice:case P::ReverseLinks:++s.work;break;
    default:break;
    }
    switch (c.op) {
    case O::In: case O::ReadA: take(s.a); break;
    case O::ReadB: take(s.b); break;
    case O::ReadC: take(s.c); break;
    case O::Out:
        if (!s.hand) fail("双手是空的。先收信或从栈中取出信件。");
        else { s.out.push_back(*s.hand); s.message += "  "+value(l,*s.hand); s.hand.reset(); }
        break;
    case O::Shift: if (!s.a.empty()) std::rotate(s.a.begin(), s.a.begin()+1, s.a.end()); break;
    case O::Push:
        if (!s.hand) fail("手里没有信，无法入栈。");
        else {
            s.stack.push_back(*s.hand); s.hand.reset();
            s.peak = std::max(s.peak, int(s.stack.size()));
        }
        break;
    case O::Pop: case O::Top:
        if (s.hand) fail("先把手里的信寄出，再取栈顶。");
        else if (s.stack.empty()) {
            if (l.puzzle == P::Reverse && s.a.empty() && c.op == O::Pop) {
                s.ended = true; s.message = "栈已清空";
            } else fail("栈还是空的，先用「入栈」暂存信件。");
        } else {
            s.hand = s.stack.back();
            if (c.op == O::Pop) s.stack.pop_back();
            s.message += "  "+value(l,*s.hand);
        }
        break;
    case O::Drop:
        if(!s.hand)fail("手里没有信可丢弃。");
        else if(l.puzzle==P::Cascade&&*s.hand!='B')fail("只能单独丢弃 B。栈顶为 A、手中为 C 时用「擦去一对」。");
        else s.hand.reset();
        break;
    case O::IsX: if (!s.hand) fail("先收信才能识别字符。"); else branch(*s.hand=='X'); break;
    case O::Empty: branch(l.puzzle==P::Lower?s.lo>s.hi:s.a.empty()); break;
    case O::Jump: branch(true); break;
    case O::End: s.ended = true; break;
    case O::Visit:
        if(s.cursor<0)fail("游标没有指向可访问的位置。");
        else s.out.push_back(s.cursor);
        break;
    case O::Home: follow(s.tree.root); break;
    case O::Pick: follow(k); break;
    case O::Left: case O::Right:
        if (!s.tree.nodes.count(s.cursor)) fail("当前游标没有指向节点。");
        else follow(c.op==O::Left ? s.tree.nodes.at(s.cursor).left : s.tree.nodes.at(s.cursor).right);
        break;
    case O::Parent: follow(s.tree.parent(s.cursor)); break;
    case O::Sibling: follow(s.tree.sibling(s.cursor)); break;
    case O::Erase:
        s.cursor = s.tree.erase(k);
        s.message = QString("已删除 %1").arg(k); break;
    case O::RotateL: case O::RotateR: {
        int up = s.tree.rotate(k,c.op==O::RotateL);
        if (up < 0) fail(c.op==O::RotateL ? "左旋需要右孩子。请检查旋转支点。" : "右旋需要左孩子。请检查旋转支点。");
        else { ++s.work; s.cursor = up; s.message += QString("  %1 ↑").arg(up); }
        break;
    }
    case O::Red: case O::Black:
        s.tree.nodes.at(k).red = c.op==O::Red; s.cursor = k;
        s.message = QString("%1  %2").arg(k).arg(info.name);
        break;
    case O::IsLeft: {
        int parent = s.tree.parent(s.cursor);
        branch(parent != -1 && s.tree.nodes.at(parent).left == s.cursor);
        break;
    }
    case O::Join: case O::Add: case O::AddPicked: {
        int id = c.op == O::AddPicked ? s.chosen : c.arg;
        if (id < 0) fail("先取一条候选边。");
        else {
            ++s.work; s.links.insert(id);
            s.message += "  " + edgeName(test.graph,id);
        }
        break;
    }
    case O::Remove: ++s.work; if (!s.links.erase(c.arg)) fail("这段邮路还没铺设。"); break;
    case O::Cheapest:
        s.chosen = -1;
        for (int i=0; i<int(test.graph.size()); ++i)
            if (!s.tried.count(i) && (s.chosen < 0 || test.graph[i].w < test.graph[s.chosen].w)) s.chosen = i;
        if (s.chosen < 0) { s.ended = true; s.message = "检查完所有路线"; }
        else {
            s.tried.insert(s.chosen);
            s.message = "候选  " + edgeName(test.graph,s.chosen);
        }
        break;
    case O::Linked:
        if (s.chosen < 0) fail("先用「取最短边」选择一条候选路线。");
        else {
            auto &e = test.graph.at(s.chosen);
            branch(connected(test.graph,s.links,e.a,e.b));
        }
        break;
    case O::Swap: case O::Compare: {
        ++s.work;
        s.cursor = c.arg;
        int &x = s.a[c.arg], &y = s.a[c.arg+1];
        if (c.op == O::Swap || x > y) { std::swap(x,y); s.message = "已交换"; }
        else s.message = "顺序正确，保持";
        break;
    }
    case O::Ordered: branch(std::is_sorted(s.a.begin(), s.a.end())); break;
    case O::FirstA: branch(s.b.empty() || (!s.a.empty() && s.a.front() <= s.b.front())); break;
    case O::Middle:
        if (s.lo > s.hi) fail("搜索区间已空，目标还没有找到。");
        else {
            s.cursor = (s.lo+s.hi)/2; ++s.work;
            s.message += "  " + QString::number(s.a[s.cursor]);
        }
        break;
    case O::Less: if (atMiddle()) branch(s.a[s.cursor] < test.goal); break;
    case O::More: if (atMiddle()) branch(s.a[s.cursor] > test.goal); break;
    case O::Low: if (atMiddle()) { s.lo = s.cursor+1; s.cursor = -1; } break;
    case O::High: if (atMiddle()) { s.hi = s.cursor-1; s.cursor = -1; } break;
    case O::Report:
        if(l.puzzle==P::BTree){advancedOp(l,test,c,s);break;}
        if (atMiddle()) { s.reported = true; s.out.push_back(s.a[s.cursor]); s.ended = true; }
        break;
    case O::Seek: {
        // Two consecutive records per leaf, with the first key of each leaf in the index.
        int page = 0;
        while (page+2 < int(s.a.size()) && s.a[page+2] <= test.goal) page += 2;
        s.cursor = page;
        while (s.cursor < int(s.a.size()) && s.a[s.cursor] < test.goal) ++s.cursor;
        break;
    }
    case O::Past:
        if (s.cursor < 0) fail("先查索引，定位第一个门牌。");
        else branch(s.cursor >= int(s.a.size()) || s.a[s.cursor] > test.limit);
        break;
    case O::Record: case O::Next:
        if (s.cursor < 0 || s.cursor >= int(s.a.size())) fail("游标不在有效记录上。请查索引或先判断越界。");
        else if (c.op == O::Record) s.out.push_back(s.a[s.cursor]);
        else ++s.cursor;
        break;
    default:if(!(l.extended()&&practice::applyOp(l,test,c,s))&&!advancedOp(l,test,c,s))fail("未知指令。");break;
    }
    if (s.pc >= int(p.size())) s.ended = true;
    if (!s.ended && s.pc<=s.last) {
        const auto key=checkpoint(l,s);
        if (s.loops.contains(key)) fail(QString("回到第 %1 行时状态重复，循环无法结束。").arg(s.pc+1));
        else {s.loops.insert(key);s.addedKey=key;}
    }
}
// A snapshot holds just the checkpoint it added. Copying the complete set into
// every frame would detach the hash table at each backward branch.
void recordStep(const Level& l,const Sample& input,const Script& code,State& s,std::vector<State>& history){
    if(s.ended)return;
    auto keys=std::move(s.loops);
    history.push_back(s);
    s.loops=std::move(keys);
    const int before=s.steps;
    advance(l,input,code,s);
    if(s.steps==before)history.pop_back();
}
bool rewindTo(int steps,State& s,std::vector<State>& history){
    if(steps<0||steps>=int(history.size()))return false;
    auto keys=std::move(s.loops);
    auto undo=[&](const State& step){if(!step.addedKey.isEmpty())keys.remove(step.addedKey);};
    undo(s);
    for(int i=int(history.size())-1;i>steps;--i)undo(history[i]);
    s=std::move(history[steps]);s.loops=std::move(keys);
    history.resize(steps);
    return true;
}
State simulate(const Level& l, const Sample& test, const Script &p) {
    State s = start(l,test);
    while (!s.ended) advance(l,test,p,s);
    return s;
}

QString judge(const Level &l, const Sample &test, const State &s) {
    if (!s.error.isEmpty()) return s.error;
    if (!s.ended) return "还没有执行到结尾。";
    if(l.extended())return practice::audit(l,test,s);
    if(auto verdict=auditAdvanced(l,test,s))return *verdict;
    if (l.rb()) {
        auto expected = test.tree.keys();
        if (test.goal >= 0) {
            if (s.tree.nodes.count(test.goal)) return QString("还没删掉目标节点 %1。").arg(test.goal);
            expected.erase(test.goal);
        }
        return s.tree.audit(expected);
    }
    if (l.puzzle==P::Districts) {
        for (int u=0; u<towns; ++u) for (int v=u+1; v<towns; ++v) {
            bool same = (u<3) == (v<3);
            if (same != connected(test.graph,s.links,u,v))
                return QString("邮站 %1 与 %2 %3。").arg(QChar('A'+u)).arg(QChar('A'+v))
                    .arg(same ? "还没合并" : "应该分属两个邮区");
        }
        return {};
    }
    if (l.graph()) return routeCheck(test,s.links);
    if (l.mail()) {
        if (s.hand) return "邮差手里还有一封信，别忘记处理。";
        if (!s.a.empty() || !s.b.empty() || !s.c.empty()) return QString("收件还有 %1 封。检查是否需要跳转回去。").arg(s.a.size()+s.b.size()+s.c.size());
        if (!s.stack.empty()) return "暂存栈里还有信没取出。";
        if (!s.queue.empty()) return "队列里还有信没取出。";
    }
    if (l.puzzle == P::Search && !s.reported) return "还没确认门牌，找到目标后请执行「确认门牌」。";
    auto target = goal(l,test);
    const auto &actual = l.sort() ? s.a : s.out;
    if (target != actual) {
        size_t i = 0;
        while (i<target.size() && i<actual.size() && target[i]==actual[i]) ++i;
        if (i == target.size()) return QString("从第 %1 项开始多出了数据。").arg(i+1);
        if (i == actual.size()) return QString("第 %1 项缺失，期待 %2。").arg(i+1).arg(value(l,target[i]));
        return QString("第 %1 项应为 %2，实际是 %3。").arg(i+1).arg(value(l,target[i]),value(l,actual[i]));
    }
    return {};
}

Verdict verify(const Level &l, const Script &p) {
    Verdict result;
    if (p.empty() || int(p.size()) > maxLines) { result.reason = "检查指令数量。"; return result; }
    for (int i=0; i<int(l.samples.size()); ++i) {
        const Sample &t = l.samples.at(i);
        auto state=simulate(l,t,p);
        result.maxWork=std::max(result.maxWork,workScore(l,state));result.maxSteps=std::max(result.maxSteps,state.steps);
        result.reason = judge(l,t,state);
        if (!result.reason.isEmpty()) { result.index = i; return result; }
        ++result.checked;
    }
    result.passed = true;
    return result;
}
} // namespace post
