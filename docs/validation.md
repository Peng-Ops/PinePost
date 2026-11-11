# 实际验证记录

日期：2026-10-20。执行者：Codex，使用本机工具真实构建和运行；未进行学生学习效果实验。

## 环境

- Windows 11，64 位。
- Qt / Qt Test 6.11.0，MinGW GCC 13.1.0。
- Python 3.9.18。
- CMake / Ninja：使用本机 Qt Tools 提供的工具。

## 命令和结果

执行 `./build.ps1` 完成常规构建及检查。另从新建的 `build-clean` 目录完成配置和编译，并执行 `./build.ps1 -BuildDirectory build-clean` 验证完整部署及测试。首次新链接 EXE 曾遇到短暂读取失败，稍后部署成功；构建脚本已增加最多三次的有界部署重试，不忽略持续失败。

最终 `build-clean` 的 CTest 输出：

```text
1/6 core                 Passed   3.86 sec
2/6 python_sdk           Passed   0.32 sec
3/6 language_parity      Passed  12.98 sec
4/6 gui_smoke            Passed   0.51 sec
5/6 gui_interaction      Passed   4.72 sec
6/6 cpp_sdk              Passed   0.22 sec
100% tests passed, 0 tests failed out of 6
Total Test time (real) = 22.63 sec
```

这些是六个 CTest 检查组，不把它们误写成只有六个测试用例：

| 组 | 实际覆盖 |
| --- | --- |
| Python SDK | 15 个 unittest，用固定随机种子与参考列表对照，并测链表链接、身份、扩容、栈、队列、树图、变量与限额 |
| C++ SDK | 六类结构的边界与不变量场景；覆盖满／空、越界、循环队列回绕、树成环／多父节点、子树删除、图重复边和节点清理 |
| 模型与执行 | 11 个测试函数；Qt 报告另包含初始化与清理，共 13 passed |
| 双语对照 | 6 组真实编译运行示例，共 118 个事件；完整语义事件和标准输出一致，代码位置均有效 |
| GUI 启动 | 构造并显示窗口，验证初始示例及组件可用 |
| GUI 交互 | 2 个交互测试函数，外加字体初始化检查；Qt 报告共 4 passed |

Qt 的详细日志在忽略的 `build-clean/core-results.txt`、`build-clean/gui-results.txt`，CTest 日志在 `build-clean/Testing/Temporary/LastTest.log`。这些运行产物不提交仓库，可以本地重建。

另以 `QT_QPA_PLATFORM=windows` 启动最终程序的 `--smoke-test`，原生 Windows 平台启动检查退出码为 0。

## 代表性结果

| 示例 | 事件数 | 输出 / 检查结果 |
| --- | ---: | --- |
| linear | 22 | `Result: 36`；两个 24 保持不同身份；数组搬移与链表重接可分别查看 |
| stack | 13 | 依次弹出 30、20、10，最后重新入栈 40 |
| queue | 17 | 队首两次移除后复用槽 0/1，后续输出 30、40、50、60 |
| tree | 16 | 访问叶子及父节点，修改右节点，断开并重新连接子树，再删除子树 |
| graph | 20 | 有向双向边同时存在；删除节点清理关联边；无向图重复值保留不同身份 |
| flow | 30 | 顺序表 → 显式变量 → 队列 → 栈，最终输出 33、22、11 |

模型在 150 个事件中跨检查点前后跳转，变量值与对应事件一致；截断 JSONL 保留此前完整事件；未知版本、非连续序号和悬空边被拒绝。

执行验证包含 Python 标准输入、C++ 真正编译运行、编译错误、异常后事件保留、执行超时、取消、缺失工具、输出超限。GUI 测试真实触发运行和播放按钮、拖动进度值，验证前后跳转画面一致、代码修改清空回放，并从窗口运行树图、队列、多结构和 C++ 示例。

## 图像检查

三张截图由程序的 `--capture-demo` 模式真实执行示例后保存完整窗口，使用 Qt offscreen 绘制，未通过图像生成工具制作。

- `screenshots/linear.png`：Python，两种线性结构及第 13 行操作高亮。
- `screenshots/tree.png`：C++，左右孩子、叶节点、访问颜色及对应循环行。
- `screenshots/graph.png`：Python，有向双向边、访问记录及当前节点。

已逐张查看，确认中文和代码可读、结构与连线存在、节点数值和身份一致。offscreen 插件不能自行发现 Windows 字体，程序使用本机 Windows 字体做无界面检查，不复制字体文件进仓库。

配置时提示缺少可选 Vulkan 头，部署时提示缺少可选 DX 编译器；本程序使用 Widgets / Graphics View 的普通绘制，上述构建、执行和图像检查均通过。Qt offscreen 的窗口尺寸提示仍可能出现在测试日志中，不影响这些已验证的场景。

## 未验证事项

未做不同机器的安装实验、超大图性能保证、多人／不可信代码隔离、学习效果实验或公网部署。未生成最终提交 PDF，也未创建或推送 GitHub 仓库。最终提交前仍需学生独立复现、填写个人信息、核对截图与提交 SHA。

## v1.0.1：深色系统主题下代码不可见

用户截图显示普通标识符、符号和标签继承了深色系统的白色文字，而编辑器背景固定为白色；高亮关键词仍可见。新增测试用深色 QApplication 调色板复现，修复前对比度断言失败。

修复将应用配色提取为主程序与测试共用的主题模块，同时指定浅色背景和文字色，覆盖 Active / Inactive / Disabled 调色板角色、编辑器、输出、标签、下拉框、菜单、表头与标签页。支持的 Qt 版本中同时请求应用级浅色主题，不修改 Windows 系统设置。

本次重新构建，并执行：

```powershell
ctest --test-dir build -R 'gui_' --output-on-failure
```

结果：gui_smoke、gui_interaction 两组全部通过，总计 5.49 秒。GUI 详细报告为 5 passed（初始化、3 个测试函数、清理），0 failed。回归检查包含 Python / C++ 普通文字、活动／非活动状态、输出、选择文字、下拉框及启动后的调色板变化，前景／背景对比度至少 4.5:1。此次仅改变显示配色，未重复执行无关 SDK 算法测试。

已查看在模拟深色系统配色下生成的 Python / C++ 窗口截图，普通变量和括号完整可见；Python 截图保存为 `screenshots/code-readability.png`。

## v1.1.0：自动推断模式（Python）

日期：2026-11-11。环境同上（Windows 11、Qt 6.11.0 MinGW、GCC 13.1.0、Python 3.10）。

`.\build.ps1` 完整执行（配置、编译、Qt 部署、测试），最终结果：

```text
1/7 core               Passed   3.17 sec
2/7 python_sdk         Passed   0.31 sec
3/7 python_auto        Passed   0.88 sec
4/7 language_parity    Passed  12.02 sec
5/7 gui_smoke          Passed   0.43 sec
6/7 gui_interaction    Passed   4.80 sec
7/7 cpp_sdk            Passed   0.12 sec
100% tests passed, 0 tests failed out of 7
Total Test time (real) = 21.77 sec
Ready: D:\code\shusuan\DAZUOYE\build\bin\AlgoMotion.exe
```

`python_auto` 是 `tests/test_auto_trace.py` 的 6 个测试：无 SDK 推断、行号归属、二叉树合法性、
非法 DAG 跳过、事件上限、不支持容器的容错。

端到端验证：使用 `--capture-demo` 在自动推断模式下真实运行 `examples/auto/plain.py`
（被测代码零 import、零标记），进程退出码 0，产出 10 个事件，行号与源码逐条对应，
窗口截图保存为 [screenshots/auto.png](screenshots/auto.png)：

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

本次同时修复三个实际遇到的问题：

1. `local.settings.json` 若带 UTF-8 BOM（Windows PowerShell 5 默认写法），`QJsonDocument`
   会解析失败并静默丢弃设置；现读取时先去掉 BOM。
2. GUI 测试会读取开发者本机的 `local.settings.json`，开启自动模式后与测试用例冲突；
   新增 `AM_IGNORE_LOCAL_SETTINGS=1`，由 CTest 为 gui_smoke / gui_interaction 设置。
3. `build.ps1` 的 `$ErrorActionPreference = 'Stop'` 会在 stderr 被重定向时把 windeployqt
   的既有警告变成终止错误；部署阶段临时放宽，重新按退出码判断，完整脚本退出码恢复为 0。

C++ 自动模式尚未实现。影子 STL 原型（`am::vector`，默认实参取行号 + 代理 `operator=` 取返回地址 +
`addr2line` 解析）已真实编译运行并通过 `ReplayModel` 校验：`-O1`/`-O2` 下五次操作分别落在
13/15/16/17/18 行，与源码一致。GDB 方案实测约 0.7 ms/断点（2 万事件约 14 s）。评估与取舍见
[自动推断模式](auto-mode.md)。仍**未**进行学生学习效果实验。

### `<algomotion>` STL 同名容器（C++）

用户确认「所有 STL 放进 `algomotion`，include 一个头文件即可」后实现，头文件为
`sdk/cpp/algomotion`（无扩展名），命名空间 `algomotion`，包含 `vector`、`list`、`stack`、`queue`
与 `watch`。本轮构建与测试：

```text
1/8 core               Passed   3.48 sec
2/8 python_sdk         Passed   0.38 sec
3/8 python_auto        Passed   0.88 sec
4/8 language_parity    Passed  11.88 sec
5/8 gui_smoke          Passed   0.45 sec
6/8 gui_interaction    Passed   4.55 sec
7/8 cpp_sdk            Passed   0.16 sec
8/8 stl_sdk            Passed   0.24 sec
100% tests passed, 0 tests failed out of 8
Total Test time (real) = 22.07 sec
```

`stl_sdk` 检查四种容器的不变量与异常路径（空容器 pop、越界、容量 0/129、队列满与回绕、
`hide` 容器不产生事件），并校验 trace 的 `seq` 连续、`write` 事件携带调用地址。

端到端：`--capture-demo --example stl/containers --language cpp` 退出码 0，22 个事件，
行号与示例源码逐条一致（10/12/13/14/15、18/20/21/22/23/24、27/29/30/31、34/36/37/38/39/40、42），
trace 中不再残留 `pc` 字段，说明 `Runner::resolveWriteLines` 已全部解析。
截图保存为 [screenshots/stl.png](screenshots/stl.png)。

实现要点与坑（均已解决）：

1. 命名操作的行号来自默认实参 `__builtin_LINE()`：默认实参在调用点求值，不需要 `AM_STEP`，也不需要调试信息。
2. `v[i] = x` 无法用默认实参（标准要求 `operator[]`/`operator=` 只能有一个参数），改为代理对象在
   `noinline operator=` 中记录 `__builtin_return_address(0)`，程序退出后由桌面端用
   `addr2line -a -f -C -i` 解析「返回地址 − 1」并取内联链最外层。
3. 为保证运行地址等于链接地址，C++ 编译参数加入 `-no-pie -fno-pie`；`addr2line` 取编译器同目录的工具，
   找不到时静默跳过（事件保留、行号为 0），不让整次运行失败。
4. 输出 JSON 需要自行拼装数组与转义（`nodes`/`edges`/`watch` 字符串），首版原型漏掉数组方括号，
   由本地 `ReplayModel` 校验发现并修正；这也是保留「生成后必须过真实校验器」流程的原因。
