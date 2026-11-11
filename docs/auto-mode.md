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

## C++ 的可行方案（评估，未实现）

C++ 没有 `sys.settrace`。评估过三条路线：

### 1. 同名影子 STL（推荐）

思路：提供 `am::vector`、`am::queue`、`am::stack` 等接口相同的容器，内部包一层 `std::vector`，
在每次操作时按协议写事件；用户只需把 `#include <vector>` 换成 `#include "am/vector.hpp"`。

已验证的关键点（原型在本次评估中真实编译运行）：

- **行号可以无宏获得**：默认实参在调用点求值，
  `void push_back(const T&, int line = __builtin_LINE(), const char* file = __builtin_FILE())`
  就能拿到精确调用行。实测 `push_back`/`insert`/`erase` 分别落在 15/16/18 行，完全正确。
- **`v[i] = x` 也能拿到行号**：C++ 标准规定 `operator[]`、`operator=` 只能有一个参数，
  默认实参这条路走不通。做法是让非 const `operator[]` 返回代理对象，在代理的 `operator=`
  里用 `__builtin_return_address(0)` 记录返回地址（`noinline`），运行后用 MinGW 的 `addr2line`
  把「返回地址 − 1」解析成源码行（`-i` 取内联链最外层）。实测 `-O1` 与 `-O2` 下都得到 17 行。
- **性能接近原生**：只在实际容器操作处写事件，不像逐行断点那样有固定开销。
- **可见性参数**：用标签 `am::show` / `am::hide`，而不是 `bool`——`vector<int> v(true)` 这种
  写法会与 `vector(size_type)` 重载产生歧义，标签更安全也更好读。
- 用真实 `ReplayModel` 加载原型产出的 trace：`load_ok=1`，结构与行号全部正确。

代价：用户必须改用 `am::` 容器（和现在必须用 SDK 容器一样），`std::sort`、范围 for、
通过 `T&`/迭代器修改元素、把容器传给 `std::vector&` 参数等写法会失效或不可见；
树/图这类用户自定义 `struct Node` 需要另外提供带代理成员的 `am::Node` 才能覆盖。

### 2. GDB + DWARF（不推荐作为主方案）

在 gdb 内逐行断点，命中时用调试信息读局部变量并推断结构。原型同样能让真实 `ReplayModel`
接受，且**源码零改动**、能推断用户自定义节点。但实测：

| 指标 | 结果 |
| --- | --- |
| 每断点开销 | 约 0.7 ms |
| 200 次循环（约 600 次命中） | 923 ms（同程序原生 131 ms） |
| 2 万事件推算 | 约 14 s，超过现有「运行 10 s」超时 |
| 额外约束 | 必须 `-g -O0`，依赖本机 gdb |

结论：能作为「不改任何代码」的兜底模式，但不适合做默认方案。

### 3. 源码插桩 / LLVM 覆盖

正则插桩对 C++ 不可靠；`-fsanitize-coverage` 只能拿到 PC、没有变量值，等于自己重写调试器；
libclang AST 插桩可行但需要额外工具链。均不作为首选。

### 结论

C++ 自动模式的合理形态是：**影子 STL 容器覆盖顺序表/栈/队列/链表，`am::Node` 覆盖树和图**，
保持「换 include、不改逻辑」的体验，行号靠 `__builtin_LINE()` 与 `addr2line` 补齐；
GDB 模式作为「完全不想改代码」的可选后备。
