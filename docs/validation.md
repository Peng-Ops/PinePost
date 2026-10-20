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
