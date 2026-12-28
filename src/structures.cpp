#include "game.h"
#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <numeric>

namespace post {
int Tree::parent(int k) const {
    if (k != -1)
        for (auto &[id, n] : nodes)
            if (n.left == k || n.right == k) return id;
    return -1;
}
int Tree::sibling(int k) const {
    const int p = parent(k);
    if (p == -1) return -1;
    const Node& n = nodes.at(p);
    return n.left == k ? n.right : n.left;
}
std::set<int> Tree::keys() const {
    std::set<int> result;
    for (auto &entry : nodes) result.insert(entry.first);
    return result;
}
Numbers Tree::ordered() const {
    Numbers order;
    std::function<void(int)> visit = [&](int id) {
        if (id == -1) return;
        visit(nodes.at(id).left);
        order.push_back(id);
        visit(nodes.at(id).right);
    };
    visit(root);
    return order;
}
static void splice(Tree& t, int old, int other) {
    const int p = t.parent(old);
    if (p == -1) t.root = other;
    else {
        auto& up = t.nodes.at(p);
        (up.left == old ? up.left : up.right) = other;
    }
}
int Tree::rotate(int k, bool left) {
    if (!nodes.count(k)) return -1;
    Node &n = nodes.at(k);
    int &branch = left ? n.right : n.left;
    int promoted = branch;
    if (promoted == -1) return -1;
    Node &child = nodes.at(promoted);
    int &inside = left ? child.left : child.right;
    splice(*this, k, promoted);
    branch = inside;
    inside = k;
    return promoted;
}
int Tree::erase(int k) {
    if (!nodes.count(k)) return -1;
    Node n = nodes.at(k);
    const int p = parent(k);
    int sub = n.left == -1 ? n.right : n.left;
    if (n.left != -1 && n.right != -1) {
        sub = n.right;
        while (nodes.at(sub).left != -1) sub = nodes.at(sub).left;
        Node &next = nodes.at(sub);
        if (sub != n.right) {
            splice(*this, sub, next.right);
            next.right = n.right;
        }
        next.left = n.left;
        next.red = n.red;
    }
    splice(*this, k, sub);
    nodes.erase(k);
    return sub == -1 ? p : sub;
}
QString Tree::audit(const std::set<int> &expected) const {
    if (keys() != expected) return "节点集合发生了变化，请保留所有非目标节点。";
    if (root == -1) return nodes.empty() ? QString{} : QString("根与档案树分离了。");
    if (!nodes.count(root)) return "根节点不存在。";
    if (nodes.at(root).red) return QString("根节点 %1 还是红色。根必须为黑色。").arg(root);
    std::set<int> seen;
    QString error;
    std::function<int(int,qint64,qint64,bool)> dfs = [&](int id, qint64 low, qint64 high, bool redParent) {
        if (id == -1) return 1; // Every implicit NIL leaf contributes one black node.
        if (!error.isEmpty()) return 0;
        if (!nodes.count(id) || !seen.insert(id).second) {
            error = "存在断开的节点、环或重复父节点。"; return 0;
        }
        if (id <= low || id >= high) {
            error = QString("节点 %1 违反二叉搜索树的次序。").arg(id); return 0;
        }
        const Node &n = nodes.at(id);
        if (redParent && n.red) {
            error = QString("节点 %1 和父节点都是红色。").arg(id); return 0;
        }
        int l = dfs(n.left, low, id, n.red);
        int r = dfs(n.right, id, high, n.red);
        if (l != r && error.isEmpty())
            error = QString("节点 %1 两侧黑高不同，左 %2、右 %3（含空叶）。").arg(id).arg(l).arg(r);
        return l + int(!n.red);
    };
    dfs(root, std::numeric_limits<qint64>::min(), std::numeric_limits<qint64>::max(), false);
    if (error.isEmpty() && seen != expected) return "有些节点无法从根到达。";
    return error;
}

namespace {
struct Forest {
    std::array<int,towns> parent, size;
    int count = towns;
    bool cycle = false;
    int find(int k) {
        while (k != parent[k]) {
            parent[k] = parent[parent[k]];
            k = parent[k];
        }
        return k;
    }
    Forest(const Graph& g, const std::set<int>& links) {
        std::iota(parent.begin(), parent.end(), 0);
        size.fill(1);
        for (int i : links) {
            int u = find(g.at(i).a), v = find(g.at(i).b);
            if (u == v) { cycle = true; continue; }
            if (size[u] < size[v]) std::swap(u,v);
            parent[v] = u;
            size[u] += size[v];
            --count;
        }
    }
};
}
bool connected(const Graph& g, const std::set<int>& links, int u, int v) {
    Forest d(g,links);
    return d.find(u) == d.find(v);
}
QString edgeName(const Graph& g, int i) {
    if (i < 0 || i >= int(g.size())) return "?";
    return QString(QChar('A'+g[i].a)) + "–" + QChar('A'+g[i].b);
}
int weight(const Graph& g, const std::set<int>& links) {
    int sum = 0;
    for (int i : links) sum += g.at(i).w;
    return sum;
}
// Verify cost by Prim cut expansion, independently of the player's sorted-edge routine.
int optimum(const Graph& g) {
    std::set<int> reached{0};
    int sum = 0;
    while (reached.size() < towns) {
        const Edge* best = nullptr;
        for (auto &e : g)
            if (reached.count(e.a) != reached.count(e.b) && (!best || e.w < best->w)) best = &e;
        if (!best) return -1;
        sum += best->w;
        reached.insert(best->a); reached.insert(best->b);
    }
    return sum;
}
QString edgeStatus(const Graph& g, const std::set<int>& links) {
    Forest f(g,links);
    if (f.cycle) return "邮路中有环，撤掉多余的路线再试。";
    if (f.count != 1) return QString("还有 %1 个独立区域，五站要互相连通。").arg(f.count);
    const int sum = weight(g,links), best = optimum(g);
    if (sum != best) return QString("邮路已连通，还能节省 %1 公里。").arg(sum-best);
    return {};
}

// Jumps refer to cards, not transient visual rows. Deleting the target leaves a
// visible unresolved argument until the player explicitly selects a new line.
void insertCard(Script &p, int at, Card c) {
    if (at < 0 || at > int(p.size()) || int(p.size()) >= maxLines) return;
    for (auto &old : p) if (def(old.op).arg == Arg::Line && old.arg >= at) ++old.arg;
    p.insert(p.begin()+at,c);
}
void removeCard(Script &p, int at) {
    if (at < 0 || at >= int(p.size())) return;
    p.erase(p.begin()+at);
    for (auto &c : p) if (def(c.op).arg == Arg::Line) {
        if (c.arg == at) c.arg = -1;
        else if (c.arg > at) --c.arg;
    }
}
void moveCard(Script &p, int from, int to) {
    if (from == to || from < 0 || to < 0 || from >= int(p.size()) || to >= int(p.size())) return;
    auto c = p[from];
    p.erase(p.begin()+from);
    p.insert(p.begin()+to,c);
    for (auto &line : p) if (def(line.op).arg == Arg::Line) {
        if (line.arg == from) line.arg = to;
        else if (from < line.arg && line.arg <= to) --line.arg;
        else if (to <= line.arg && line.arg < from) ++line.arg;
    }
}
} // namespace post
