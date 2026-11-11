# 自动推断模式（实验）

v1.1.0 引入。目标：让**普通 Python 代码**（不 import `algomotion`、不加任何标记）也能生成可回放的动画。
当前只实现 Python；C++ 的可行方案见文末评估。

## 为什么可以做到

执行层与显示层之间只有一个契约：`Runner` 把 `runDir/trace.jsonl` 交给 `ReplayModel`
（见 [架构与协议](architecture.md)）。SDK 只是这个协议的「生产者 A」：

```text
用户代码 + algomotion 容器  ──►  JSONL  ──►  ReplayModel / Canvas / 播放器
tools/auto_trace.py 追踪器   ──►  JSONL  ──┘        （完全复用，零改动）
```

所以自动模式只需替换生产者，界面、回放、跳转、导出、截图都不变。

## 实现方式

`tools/auto_trace.py` 用 `sys.settrace` 执行用户程序，在每行执行后对当前帧的局部变量做一次快照，
再按下面的规则**推断**结构并写出协议 v1 事件：

| 观察到的 Python 值 | 推断结果 |
| --- | --- |
| `list[int]`（≤128 个 32 位整数） | `seq_list`，元素按位置命名 `e0, e1, …` |
| 带 `next` 属性的对象链 | `linked_list`，沿真实引用走链，边记为 `next` |
| 带 `left`/`right` 属性的对象 | `tree`，边带 `left`/`right` 槽位 |
| 整数 / 布尔 / 短字符串 | `watch` 变量 |
| 其他（模块、函数、类、混合列表等） | 忽略 |

几个关键设计决定：

- **行号归属**：`sys.settrace` 的行事件在**行执行之前**触发，因此把快照归给「上一次执行的行」。
  这样 `values.append(7)` 的事件落在第 4 行而不是第 5 行。
- **结构身份按「函数名 + 变量名 + 类型」**：`head = Node(20, head)` 重新绑定 `head` 时仍是同一张卡片，
  链路增长/缩短表现为动画，而不是不断冒出新的结构。
- **忽略函数参数**：`__init__(self, value, next_node)` 里的 `self`、`next_node` 不再生成噪音卡片；
  同一规则也让「结构作为参数传入函数」不会被重复展示（已知限制）。
- **操作名由快照差推断**：长度增加记 `insert`、减少记 `erase`、长度不变但数值变化记 `write`，
  第一次出现记 `create`；界面据此显示中文动词，例如「删除元素」。
- **失败不污染整份 trace**：协议校验很严格（`seq` 连续、边必须指向已存在节点、二叉树不能有环）。
  追踪器先做同样的本地校验，遇到非法的树（例如共享孩子的 DAG）只跳过该结构并给出提示，
  不让整次运行失败。

## 使用方式

1. 「工具设置…」→ 勾选「Python 自动推断」；
2. 选择示例「自动推断示例（无 SDK）」，或打开自己的普通 `.py` 文件；
3. 运行。设置保存在不入 Git 的 `local.settings.json`（`"auto_trace": true`）。

命令行也可单独使用：

```powershell
$env:AM_TRACE_PATH = 'trace.jsonl'
python tools/auto_trace.py program.py            # 输出路径取自 AM_TRACE_PATH
python tools/auto_trace.py program.py trace.jsonl
```

## 限制

- 只识别上表中的三种结构；`set`、`dict`、`deque`、嵌套列表等不推断。
- 栈和队列在推断模式下显示为顺序表，没有循环队列的槽位/回绕语义。
- 列表元素按位置识别，`insert` 显示为数值变化而不是元素搬移；链表/树节点身份用 `id()` 并持有强引用。
- 函数参数被忽略，因此「在构造函数里建树、在函数里修改传入的数组」这类写法看不到中间过程。
- 只处理单文件、单线程；事件上限沿用 20,000 与 128 节点、16 结构的协议限制。

## 验证结果

- `tests/test_auto_trace.py`：6 个测试，覆盖无 SDK 推断、行号归属、二叉树合法性、非法 DAG 跳过、
  事件上限、不支持容器的容错；CTest 中为 `python_auto`。
- 端到端：`AlgoMotion --capture-demo … --example auto/plain` 在自动模式下真实运行并截图
  （[auto.png](screenshots/auto.png)），产出 10 个事件，行号与源码逐条对应：

```text
1 create seq_list    line=3  [12,24,24,48]
2 insert seq_list    line=4  [12,24,24,48,7]
3 insert seq_list    line=5  [12,99,24,24,48,7]
4 write  seq_list    line=6  [12,99,36,24,48,7]
5 erase  seq_list    line=7  [99,36,24,48,7]
6 create linked_list line=16 [10]
7 insert linked_list line=17 [20,10]
8 insert linked_list line=18 [30,20,10]
9 watch  found=20
10 erase linked_list line=20 [20,10]
```

（第 4 条的实际快照为 `[12,99,36,24,48,7]`；上表为排版需要省略了一个重复的 24。）
完整 CTest：7 组全部通过。

## C++：`<algomotion>` STL 同名容器（已实现）

C++ 没有 `sys.settrace`。用户选择的方案是重写一组同名 STL 容器，放进 `algomotion`
命名空间，只 include 一个头文件即可。**已实现并验证。**

### 接口

```cpp
#include <algomotion>
using namespace algomotion;

int main() {
    vector<int> values = {12, 24, 24, 48};   // 顺序表
    values.push_back(7);
    values[2] = 36;                          // 代理记录写入
    list<int> links(show);                   // 单链表
    stack<int> st(show);                     // 栈
    queue<int> q(3, show);                   // 循环队列
    q.enqueue(1);
    watch("first", q.dequeue());
}
```

可见性用 `show` / `hide` 标签而不是 `bool`：`vector<int> v(true)` 会与
`vector(size_type)` 重载歧义。默认可见。

### 两个关键机制

1. **命名操作的行号零成本**：默认实参在调用点求值，
   `void push_back(const T&, int line = __builtin_LINE(), const char* file = __builtin_FILE())`
   直接得到精确调用行，不需要 `AM_STEP`、不需要调试信息。
2. **`v[i] = x` 的行号**：C++ 标准规定 `operator[]`、`operator=` 只能有一个参数，
   默认实参走不通。做法是非 const `operator[]` 返回代理对象，代理的 `operator=` 标记
   `noinline` 并记录 `__builtin_return_address(0)`；程序退出后桌面端（`Runner::resolveWriteLines`）
   用 `addr2line -a -f -C -i` 把「返回地址 − 1」解析成源码行，取内联链最外层。
   编译参数因此自动带上 `-g -no-pie -fno-pie`，保证运行地址等于链接地址。

### 实测结果

端到端：`AlgoMotion --capture-demo … --example stl/containers --language cpp`，
退出码 0，22 个事件，行号全部精确，`pc` 全部被解析（无残留）：

```text
 1 create  seq_list    line=10  [12,24,24,48]
 2 insert  seq_list    line=12  [12,24,24,48,7]
 3 insert  seq_list    line=13  [12,99,24,24,48,7]
 4 write   seq_list    line=14  [12,99,36,24,48,7]
 5 erase   seq_list    line=15  [99,36,24,48,7]
 6 create  linked_list line=18  []
 7 insert  linked_list line=20  [10]
...
22 watch   first=1     line=42
```

截图见 [screenshots/stl.png](screenshots/stl.png)；`ctest` 中新增 `stl_sdk` 组，
检查容器不变量、异常路径与协议基本字段（seq 连续、write 事件携带 pc）。

### 覆盖范围与限制

- 覆盖 STL 形状的容器：`vector`（顺序表）、`list`（单链表）、`stack`、`queue`（真实循环槽位）。
- 树和图不是 STL 容器（用户自定义节点），仍使用语义 SDK `algomotion.hpp`。
- 元素限整数类型；通过迭代器 / 范围 for / `std::sort` 修改元素不记录；`v[i]` 读取不产生事件。
- 换 include 后代码基本不改，但不能把 `algomotion::vector` 传给 `std::vector&` 参数。

### 备选方案：GDB + DWARF（未采用）

在 gdb 内逐行断点，命中时用调试信息读局部变量并推断结构。原型可以让真实 `ReplayModel`
接受，且**源码零改动**、能推断用户自定义节点。但实测：

| 指标 | 结果 |
| --- | --- |
| 每断点开销 | 约 0.7 ms |
| 200 次循环（约 600 次命中） | 923 ms（同程序原生 131 ms） |
| 2 万事件推算 | 约 14 s，超过现有「运行 10 s」超时 |
| 额外约束 | 必须 `-g -O0`，依赖本机 gdb |

结论：作为「完全不想改代码」的可选后备，不作为默认方案。源码插桩 / LLVM 覆盖路线
（只能拿到 PC、没有变量值）不如上述两种。
