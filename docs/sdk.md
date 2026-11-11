# 双语 SDK 接口

Python：`import algomotion as am`。C++ 有两种头文件：

- `#include "algomotion.hpp"`：语义 SDK，类型位于 `am::`，用 `AM_STEP` 标记 C++ 代码位置，覆盖顺序表／链表／栈／队列／二叉树／图（本文其余部分）。
- `#include <algomotion>`：STL 同名容器，类型位于 `algomotion::`，不需要任何标记，覆盖 `vector` / `list` / `stack` / `queue`（见文末章节）。

在 GUI 运行时自动配置 SDK 路径。命令行运行 Python 时先设置 `PYTHONPATH` 指向 `sdk/python`，C++ 编译增加 `-I sdk/cpp -std=c++17`；`AM_TRACE_PATH` 指定输出 JSONL 路径，未指定时写当前目录 `algomotion.jsonl`。正常输出仍使用 print / cout。

## 公共约定

- 索引从 0 开始，不接受 Python 的负索引。结构元素是 32 位有符号整数。
- 构造函数第一个参数是展示名称，图节点由 `add_node` 返回字符串 ID。
- 最多 16 个结构，每结构最多 128 个节点。新建节点的 ID 不复用。
- C++ 操作以 `AM_STEP(expression)` 包裹；构造使用 `auto s = AM_STEP(am::Stack("S"));`。
- C++ 容器不可复制。SDK 记录为单线程设计。
- 空结构、越界、重复连接等非法操作抛出异常，不产生成功事件，也不修改结构。未捕获的异常结束运行，GUI 保留此前事件。
- 每次成功的读取也产生事件，可查看对应节点。`len` / `size` 不产生事件。

## 接口对照

| 结构 | Python | C++ | 说明 |
| --- | --- | --- | --- |
| 顺序表 | `am.SeqList(name)` | `am::SeqList(name)` | 初始教学容量 1，按倍增扩容 |
| 单链表 | `am.LinkedList(name)` | `am::LinkedList(name)` | 真实链式节点，操作按索引定位 |
| 表操作 | `append(v), insert(i,v), erase(i), get(i), set(i,v)` | 同名方法 | erase/get 返回数值；insert 允许 i == size |
| 栈 | `am.Stack(name)` | `am::Stack(name)` | `push(v), pop(), top()` |
| 循环队列 | `am.Queue(name, capacity=8)` | `am::Queue(name, capacity=8)` | `enqueue(v), dequeue(), front()`；容量 1..128 |
| 二叉树 | `am.BinaryTree(name)` | `am::BinaryTree(name)` | 节点操作见下文 |
| 图 | `am.Graph(name, directed=False)` | `am::Graph(name, directed=false)` | 无权简单图；创建后方向不变 |
| 表／栈／队列大小 | `len(s)` | `s.size()` | 无动画事件 |

树的方法：

```text
add_node(value) -> node_id
link(parent_id, "left" / "right", child_id)
unlink(parent_id, "left" / "right")
delete_subtree(node_id)
visit(node_id)
set(node_id, value)
```

`link` 要求槽为空、孩子没有父节点、连接不成环。`unlink` 只断开连接，子树仍存在；需要移除时调用 `delete_subtree`。尚未连接的节点按森林展示。`visit` 是显式的访问标记，不会自动执行遍历算法。

图的方法：

```text
add_node(value) -> node_id
add_edge(from_id, to_id)
remove_edge(from_id, to_id)
remove_node(node_id)
visit(node_id)
set(node_id, value)
```

有向图允许 a→b 和 b→a 同时存在；无向图将两者视为同一条边。拒绝自环和重边。删除节点自动移除关联边。相同数值可以属于不同节点。

## 变量观察

```python
current = queue.dequeue()
am.watch("current", current)
am.watch("ready", True)
am.watch("message", "finished")
```

```cpp
int current = AM_STEP(queue.dequeue());
AM_WATCH(current);                         // 名称为 current
AM_STEP(am::watch("ready", true));
AM_STEP(am::watch("message", "finished"));
```

变量观察不是赋值监控，只在显式调用时更新。支持整数、bool 和短字符串；结构名／变量名限制 80，字符串限制 256；C++ 按 UTF-8 字节计数。避免超长非 ASCII 名称以保持两种语言边界一致。

## 自己编写算法

控制流仍由真正的 Python / C++ 执行。可用循环、条件、函数组织算法，但只有 SDK 操作和 watch 被记录。比较表达式本身不会自动高亮；需要教学解释时可增加 watch 记录比较结果。

示例中的 `flow` 把值从顺序表取出，经显式变量送入循环队列，再送入栈。每个结构的节点身份独立，不能把跨结构的同类数值当成同一个对象。

## `<algomotion>`：STL 同名容器（C++）

只 include 一个头文件，容器名字与标准库相同，不需要 `AM_STEP`、不需要任何标记：

```cpp
#include <algomotion>
using namespace algomotion;

int main() {
    vector<int> values = {12, 24, 24, 48};
    values.push_back(7);
    values.insert(values.begin() + 1, 99);
    values[2] = 36;
    values.erase(values.begin());

    queue<int> q(3, show);        // 固定容量 3
    q.enqueue(1); q.enqueue(2);
    int first = q.dequeue();
    watch("first", first);
}
```

| 容器 | 对应结构 | 说明 |
| --- | --- | --- |
| `algomotion::vector<T>` | 顺序表 | 包装 `std::vector`，`begin/end` 是真实的 `std::vector` 迭代器；`operator[]` 返回代理以便记录 `v[i] = x` |
| `algomotion::list<T>` | 单链表 | 真实 `next` 链；`push_front/push_back/insert(i,v)/erase(i)/get(i)/set(i,v)/clear`，按索引定位 |
| `algomotion::stack<T>` | 栈 | `push/pop/top` |
| `algomotion::queue<T>` | 循环队列 | 固定槽位数组 + `head/size`，`enqueue/dequeue/front`，容量 1..128 |
| `algomotion::watch(name, value)` | 变量观察 | 支持整数、bool、字符串 |

约定与限制：

- 可见性用标签 `algomotion::show` / `algomotion::hide`，不是 `bool`：`vector<int> v(true)` 会与 `vector(size_type)` 重载歧义。默认可见，`hide` 的容器完全不产生事件。
- 元素是整数类型（`static_assert` 限制），每结构 128 个节点、每次最多 16 个结构、20,000 个事件。
- 命名操作（`push_back`、`insert`、`enqueue` 等）通过默认实参 `line = __builtin_LINE()` 取得调用行，无需调试信息、无需宏。
- `v[i] = x` 在 C++ 中无法给 `operator[]`/`operator=` 加参数，因此代理记录调用者返回地址，程序退出后由桌面端用 `addr2line` 解析成源码行（编译自动加 `-g -no-pie`）。命令行单独编译运行时，该事件的 `line` 为 0，需要自己跑一次 `addr2line`。
- 通过迭代器、范围 for、`std::sort` 修改元素不会被记录；`v[i]` 的读取也不产生事件。树和图仍然使用语义 SDK（`algomotion.hpp`），因为它们是用户自定义节点而不是 STL 容器。
