# AlgoMotion

把 Python / C++ 中的数据结构操作变成可以前进、倒退和跳转的动画。C++17 + Qt 6 Widgets 桌面程序，真实调用本地 Python 和 C++ 编译器，不需要网站或服务器。

v1.1.0 新增两种「不用写 `AM_STEP` 标记」的用法：Python 的**自动推断模式**（不 import、不加标记）和 C++ 的 **`<algomotion>` STL 同名容器**（只换 include）。它们与配套 SDK 产出同一份 JSONL 协议，界面与回放完全复用。

## 背景与目标

面向学过基础编程、正在学习数据结构的同学。只看代码和最终输出时，数组搬移、链表重接、队列回绕和树图连接常常不容易追踪。AlgoMotion 用配套容器记录语义事件，把代码位置、结构状态和显式变量观察放在一起查看。

首版是代码驱动的结构实验台，不是通用调试器。默认的配套 SDK 模式需要使用 `algomotion` 容器，不会自动识别任意 `std::vector` 或 Python `list`；v1.1.0 提供两条实验性捷径：Python 自动推断模式识别 `list[int]`、`.next` 链表和 `.left/.right` 二叉树，C++ 的 `<algomotion>` 提供与标准库同名的 `vector`/`list`/`stack`/`queue`。范围与限制见 [自动推断模式](docs/auto-mode.md) 与 [SDK 接口](docs/sdk.md)。

v1.0.1 修复 Windows 深色主题下普通代码和标签变成白字的问题。应用采用统一浅色配色，Python / C++ 的普通标识符、符号、选中文字和输出均有明确前景色；详见 [配色回归截图](docs/screenshots/code-readability.png)。

## 已完成功能

- 顺序表、真实单链表、栈、循环队列、二叉树、无权简单有向／无向图。
- Python / C++ 真实执行，6 组对应示例，支持文件打开、保存和预填标准输入。
- 独立显示标准输出与编译／运行诊断；可取消、限时、限制输出和事件数量。
- 元素移动、节点链接、访问记录、标记变量、执行代码行高亮。
- 播放／暂停、前后单步、进度跳转、调速、缩放、平移、结构图 PNG 和事件 JSONL 导出。
- 修改代码后清空旧回放，避免把旧结果与新代码混淆。
- 自动推断模式（实验，仅 Python）：追踪器执行原程序，用 `sys.settrace` 观察每行执行后的对象图，从 `list[int]`、`.next` 链和 `.left/.right` 推断顺序表、单链表和二叉树，标量进入变量面板；代码无需改动。设计、限制和实测记录见 [自动推断模式](docs/auto-mode.md)。
- STL 同名容器（实验，仅 C++）：只 include 一个 `<algomotion>` 就能用 `algomotion::vector` / `list` / `stack` / `queue`，名字与标准库一致、不需要任何标记；命名操作的行号来自编译器内建，`v[i] = x` 的行号由桌面端调用 `addr2line` 解析。树和图仍使用语义 SDK。

## 构建与启动

验证环境：Windows 64 位，Qt 6.11.0 MinGW 版、配套 GCC 13.1.0、CMake 3.21+、Ninja、Python 3.9.18。不要混用其他 MinGW 的 Qt 二进制库。

从项目根目录打开 PowerShell：

```powershell
.\build.ps1
.\build\bin\AlgoMotion.exe
```

脚本完成配置、编译、Qt 运行库部署及测试。默认工具位置：

```text
C:\Qt\6.11.0\mingw_64
C:\Qt\Tools\mingw1310_64
C:\Qt\Tools\CMake_64\bin\cmake.exe
C:\Qt\Tools\Ninja\ninja.exe
```

Qt 和编译器可以覆盖：

```powershell
.\build.ps1 -QtRoot 'C:\Qt\6.11.0\mingw_64' -CompilerRoot 'C:\Qt\Tools\mingw1310_64'
```

用全新目录验证构建：`.\build.ps1 -BuildDirectory build-clean`。构建目录必须位于项目内。

CMake/Ninja 路径在构建脚本开头修改。Python 使用当前 PowerShell 的 `python`。程序内“工具设置”可更改执行工具和限时，保存于忽略的 `local.settings.json`。不需要安装 Python 第三方包。

Qt DLL、平台插件、`sdk` 和 `examples` 会放到 `build/bin`。启动 GUI 不需要 Qt Creator；运行代码仍需要 Python／C++ 编译器。不要只复制一个 EXE 而遗漏旁边依赖。直接修改 SDK 后应重新构建，以更新程序旁的副本。

## 最小使用示例

选择 Python，输入：

```python
import algomotion as am

queue = am.Queue("Buffer", 3)
queue.enqueue(10)
queue.enqueue(20)
current = queue.dequeue()
am.watch("current", current)
queue.enqueue(30)
queue.enqueue(40)
print(current)
```

运行后输出 `10`。队列 head 和 tail 都为 1，但 size 为 3，表示已满。逐步回放可以看到下标回绕，`current` 在变量面板显示为 10。

C++ 对应写法：

```cpp
#include "algomotion.hpp"
#include <iostream>
int main() {
    am::Queue queue = AM_STEP(am::Queue("Buffer", 3));
    AM_STEP(queue.enqueue(10));
    AM_STEP(queue.enqueue(20));
    int current = AM_STEP(queue.dequeue());
    AM_WATCH(current);
    AM_STEP(queue.enqueue(30));
    AM_STEP(queue.enqueue(40));
    std::cout << current << '\n';
}
```

`AM_STEP` 捕获代码位置，表达式只执行一次，并保留返回值。C++ 容器不可复制；用 C++17 的上述初始化形式。Python 自动取得调用行。未包裹 `AM_STEP` 的 C++ 操作仍可记录结构，但没有准确的触发代码行。变量必须显式 `watch`，不自动捕获所有局部变量。

标准输出和诊断显示整次真实执行的结果，不会随动画倒退；结构、变量和代码高亮随事件回放。

### 自动推断模式（实验，仅 Python）

打开「工具设置…」，勾选「Python 自动推断」，再选择示例「自动推断示例（无 SDK）」或打开自己的普通 `.py` 文件，点运行即可。被测代码里没有任何 SDK 调用：

```python
values = [12, 24, 24, 48]
values.append(7)
values.insert(1, 99)
values[2] = 36

class Node:
    def __init__(self, value, next_node=None):
        self.value = value
        self.next = next_node

head = Node(10)
head = Node(20, head)
head = Node(30, head)
head = head.next
```

运行后得到 10 个事件：`values` 依次显示为 `[12,24,24,48]`、加 7、插入 99、把下标 2 改成 36、删除队首，`head` 显示为 `30→20→10` 后缩短为 `20→10`，与源码行逐行对应。该模式与 SDK 模式使用同一事件协议，回放、跳转、导出和截图功能一致；限制见下文与 [docs/auto-mode.md](docs/auto-mode.md)。

### C++：`<algomotion>` 同名 STL 容器（实验）

C++ 语言下选择示例「STL 容器（仅 C++）」，代码只 include 一个头文件，容器名与标准库相同：

```cpp
#include <algomotion>
using namespace algomotion;

int main() {
    vector<int> values = {12, 24, 24, 48};
    values.push_back(7);
    values.insert(values.begin() + 1, 99);
    values[2] = 36;
    values.erase(values.begin());

    queue<int> q(3, show);          // 固定容量循环队列
    q.enqueue(1);
    q.enqueue(2);
    int first = q.dequeue();
    watch("first", first);
}
```

运行后得到 22 个事件：顺序表五次变化、单链表增删改、栈出入栈、循环队列回绕，以及 `first` 变量，全部带精确行号。可见性用 `algomotion::show` / `hide` 标签而不是 `bool`（`vector<int> v(true)` 会与容量构造歧义）。接口与限制见 [SDK 接口](docs/sdk.md#algomotionstl-同名容器c)。

全部方法和异常条件见 [SDK 接口](docs/sdk.md)。底部“标准输入”在运行前填写，启动时一次性送入并关闭输入流。

## 运行截图

截图由桌面程序真实执行示例后，通过 Qt 无界面绘制导出；不是设计稿或人工编造的结果。

![顺序表与链表](docs/screenshots/linear.png)

![二叉树](docs/screenshots/tree.png)

![图](docs/screenshots/graph.png)

![自动推断模式：普通 Python 代码，无 import、无标记](docs/screenshots/auto.png)

![C++ STL 同名容器：只 include 一个头文件](docs/screenshots/stl.png)

## 课程知识与核心设计

算法 SDK 不依赖 Qt，GUI 不执行结构算法；Python / C++ 将结构操作写成统一 JSONL，桌面端验证后重建状态，再生成动画。结构 ID 和节点 ID 分开维护，相同数值的节点不会合并。节点 ID 是逻辑身份，不是实际内存地址。

| 课程知识 | 本项目的实现与取舍 |
| --- | --- |
| 顺序存储 | 顺序表使用连续容器，按索引插删需要移动后续元素；显示按倍增策略计算的教学容量 |
| 链式存储 | 单链表使用真实 next 链接；按索引定位 O(n)，定位后的重接 O(1)，记录中展示重接结果 |
| 栈 | 仅公开 push/pop/top，LIFO；利用顺序容器实现 |
| 循环队列 | 固定槽数组、head 和 size；tail = (head + size) % capacity，size 区分空／满 |
| 二叉树 | 边带 left/right 标签；检查孩子唯一父节点、槽占用和环；断开不等于删除子树 |
| 图 | 记录节点和边，维护删除节点时的关联边；有向边与无向边的重复判定不同 |
| 状态重建 | 每个操作记录被影响结构的完整快照；每 64 个事件建立世界状态检查点，跳转最多重放 63 个后续事件 |

**复杂度口径：** 单次底层操作和记录动画的开销分开计算。顺序表读取 O(1)、插删 O(n)；链表按索引操作 O(n)；栈 push 摊还 O(1)、pop/top O(1)；固定循环队列入出队 O(1)。图使用节点／边集合或列表，检查边通常 O(E)，节点查找在 C++ 中 O(V)。树的环检查和删除子树采用易读的边扫描实现，最坏 O(VE)，适合首版的小规模演示。

为可靠倒退，每次记录都序列化完整的被影响结构，额外时间和数据量为 O(V+E)，不把这个开销算作数据结构本身的理论复杂度。顺序表的 `capacity` 是统一的教学槽位模型，不声称等于 Python 解释器或标准库分配器实际预留的内存。

设计细节及协议见 [架构说明](docs/architecture.md)。

## 测试与结果

完整验证：

```powershell
.\build.ps1
```

单独验证 Python：

```powershell
python tests/test_sdk.py
python tests/test_auto_trace.py
python tests/test_parity.py 'C:\Qt\Tools\mingw1310_64\bin\g++.exe'
```

测试包括参考列表对照的随机插删、重复数值身份、队列回绕和空满、非法树连接、边清理、真实编译运行、标准输入、错误／超时／取消、输出限额、回放跳转，以及界面操作。双语示例共 118 个事件，逐事件比较协议字段、完整状态与标准输出；代码位置因语言不同单独检查。自动推断模式另有 6 个测试：无 SDK 推断、行号归属、二叉树合法性与非法 DAG 跳过、事件上限、不支持容器的容错；STL 容器另有 1 组不变量与协议测试。CTest 共 8 组。

实际执行结果见 [验证记录](docs/validation.md)。不将自动测试通过等同于已经证明学习效果：目前没有进行学生使用实验。

## 范围与已知局限

- 首版仅针对 Windows 本地使用，不提供联网服务或不可信代码安全沙箱。限时和终止进程用于控制正常使用中的失控程序，不隔离文件、网络或系统调用。
- 仅支持单文件、单线程的配套 SDK 使用方式。普通变量、用户自定义对象、函数栈及真实内存分配不会自动显示。
- 自动推断模式（实验）只识别 `list[int]`、`.next` 链表、`.left/.right` 二叉树；忽略函数参数，因此构造函数和“把结构作为参数传入”的写法不会被单独展示；列表元素按位置识别，插入显示为数值变化而不是元素移动；栈和队列在推断模式下显示为顺序表。
- STL 同名容器（实验）只覆盖 `vector`/`list`/`stack`/`queue` 四种形状，元素限整数；通过迭代器、范围 for 或 `std::sort` 修改元素不会被记录，读取也不产生事件；不能把 `algomotion::vector` 传给 `std::vector&` 参数。树和图仍使用语义 SDK。`v[i] = x` 的行号依赖 `addr2line`，命令行单独编译运行时该事件行号为 0。
- 结构元素为有符号 32 位整数；每结构最多 128 个节点，每次最多 16 个结构。树允许多个尚未连接的根；图无权，不支持重边和自环。
- 默认编译 30 秒、运行 10 秒；最多 20,000 个事件、1 MiB 标准输出与错误输出合计、32 MiB 事件文件。失败时保留此前完整事件。
- 每次容器操作是一个回放步骤，动画平滑展示该操作前后的变化；不会把所有底层元素复制或 CPU 指令逐条记录。删除动画会淡出节点。
- 多结构示例通过显式变量观察串联数值的传递，不推断任意变量的因果关系或数据来源。
- 为保证可读性，大结构需要缩放和平移；极长链或退化树的布局较宽／高。
- `.runs` 保留源码、事件和本次程序，方便复查，也避免 Windows 扫描器临时占用 EXE 导致清理失败。关闭相关程序后可按需清理，目录不入 Git。
- 后续可增加邻接索引、更多值类型、更细粒度操作事件、平衡树和真实教学评估。

## 文档、来源与 AI 使用

- [SDK 接口](docs/sdk.md)、[架构与协议](docs/architecture.md)、[自动推断模式](docs/auto-mode.md)、[验证记录](docs/validation.md)。
- [GitHub 上传操作](docs/github.md)、[提交报告模板](docs/report-template.md)、[代表性协作记录](docs/ai-collaboration.md)。
- 教师作业要求保留于 `assignmentP.md`，编写者 Hongfei Yan，不属于本项目原创成果。
- 参考：[Qt Widgets 文档](https://doc.qt.io/qt-6/qtwidgets-index.html)、[Qt Graphics View](https://doc.qt.io/qt-6/graphicsview.html)、[Python 标准库](https://docs.python.org/3/library/)、[C++ 容器参考](https://en.cppreference.com/w/cpp/container.html)。依赖 Qt、GCC、CMake、Ninja 和 Python；未复制外部项目的业务源码。Qt 运行库由本机工具部署，不提交仓库，发布二进制时需另外核对依赖许可。

```text
使用工具：OpenAI Codex。
参与环节：需求讨论、方案取舍、源码、示例、测试、调试和文档。
用户实际完成：确定桌面程序方向、双语支持、首版结构范围、代码驱动和 GitHub 手动上传方式。
AI 实际完成：本仓库首版代码、自动验证及上述文档；实际结果见验证记录。
v1.1.0 两种无标记用法（Python 自动推断与 C++ `<algomotion>` STL 容器）的代码、测试与文档同样由 AI 协作完成，取舍与限制见 docs/auto-mode.md。
本人后续需要完成：审查关键实现、独立运行和解释算法、如实补充自己的修改与学习结果。
代表性记录：docs/ai-collaboration.md。
```

提交 Canvas 时仍需补充姓名、院系、真实 GitHub 地址、最终提交 SHA，生成报告 PDF 并附对应原文。本仓库不虚构这些信息。
