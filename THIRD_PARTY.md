# 第三方组件与素材说明

本说明适用于《松果邮局 · 最后一班邮车》0.10.0 的 Windows x64 版本。运行时的许可原文随便携包中的 `licenses` 目录一同交付。它们各自适用于对应的组件。

## Qt 6.11.0

- 使用 The Qt Company Ltd. 及其他贡献者开发的 Qt。动态链接 Qt Core、Gui、Widgets 和 Windows 平台插件。随包提供可替换的原版 `Qt6Core.dll`、`Qt6Gui.dll`、`Qt6Widgets.dll` 与 `platforms/qwindows.dll`。
- 使用上述模块的开源许可选项 GNU LGPL v3。随包的 `licenses/Qt-LICENSE.txt` 包含 LGPL v3 与 GPL v3 文本。允许替换库，并为调试用户对这些库所作的修改而进行逆向工程。替换时应保持平台、ABI 与插件接口兼容。
- 对应的 Qt Base 源码见 [Qt 6.11.0 官方源代码归档](https://download.qt.io/archive/qt/6.11/6.11.0/submodules/) 及 [Qt Base 源码版本](https://code.qt.io/cgit/qt/qtbase.git/tree/?id=8ba7ea4b77a4b8f1948760221e264917ddc9e1c8)。随包提供该 Qt 构建的 SPDX 组件清单，范围包括构建中存在但本游戏未分发的其他部件。
- 第三方归属信息见 [Qt Core](https://doc.qt.io/qt-6/qtcore-attribution.html) 和 [Qt GUI](https://doc.qt.io/qt-6/qtgui-attribution.html)。公开分发前应按实际分发方式检查对应源代码提供义务、第三方声明与许可。

## MinGW-w64 与 GCC

使用 GCC 13.1.0、MinGW-w64 运行时及 POSIX 线程库。原版运行时 DLL 为 `libgcc_s_seh-1.dll`、`libstdc++-6.dll` 和 `libwinpthread-1.dll`。GCC 运行库适用相应的 GNU GPL 与 GCC Runtime Library Exception。随包附带工具链中 gcc、winpthreads、mingw-w64 目录下的许可文本。上游见 [GCC](https://gcc.gnu.org/releases.html) 和 [MinGW-w64](https://www.mingw-w64.org/)。

## 字体

- [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) © 2022 TakWolf。原文件为 `fusion-pixel-12px-proportional-zh_hans.ttf`，以 `art/fusion.ttf` 文件名嵌入游戏资源，没有修改字体内部名称和字形。
- 字体按 SIL Open Font License 1.1 授权。原文与 Ark Pixel、Cubic 11、Galmuri 的相关声明位于源代码的 `art/license` 和发行包的 `licenses/font`。
- 正文和数字可调用系统已有的 Microsoft YaHei UI、Microsoft YaHei、Consolas，不分发这些系统字体。
- 项目自制的 Pine Post Symbols 补充六个数学符号，独立于 Fusion Pixel。源码包的 `tools/make_symbols.py` 给出全部像素轮廓。仅重新生成符号字体时使用 [fontTools](https://github.com/fonttools/fonttools)，运行包没有包含该工具。

## 画面、声音和示例

夜邮车、山谷、车站、角色、邮戳、纪念物、九组实验场景和图标由项目中的 C++ 绘图代码生成。指令拼装、输入输出和步进调试的玩法参考了 Tomorrow Corporation 的[《Human Resource Machine》（程序员升职记）](https://tomorrowcorporation.com/humanresourcemachine)。没有使用参考游戏的源代码、人物、截图、场景、录音或音乐。所有交付截图与录像取自本项目运行画面。

四首背景音乐由 OpenAI Sound 为本项目生成。Windows WaveOut 用于播放，短音效和环境声由程序合成。可选录制工具调用 Windows Media Foundation，游戏本体不依赖录制工具。AI 参与范围及素材清单另见源代码文档。
