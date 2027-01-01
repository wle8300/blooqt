<div align="center">

# ![blooqt](../blooqt.svg)

**用 Blood 构建 Qt Quick 界面，无需编写 QML。**

[体验示例应用](#showcase) · [构建应用](#first-app) · [本地验证](#checks) · [许可证](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [**简体中文**](README.md)

</div>

---

用 [Blood](https://blood-lang.org/) 构建支持触控、键盘和鼠标操作的界面，通过 Qt Quick 渲染。状态、视图、布局、输入和过渡效果都由 Blood 定义。C++17 宿主程序将绘制指令传递给 Qt 场景图。

**第 11 阶段开发者预览版** · Apple 芯片 · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

在 Ubuntu 24.04 x86-64 和 macOS 上，请参阅 [CMake 构建指南](../phase11.md)。下文介绍的启动器和示例集适用于 macOS。

[浏览全部 20 款应用](../../showcase/README.md) · [观看演示视频](../../showcase/media/tour.mp4) · [阅读框架指南](../../GUIDE.md) · [查看基准测试](../../bench/README.md) · [路线图（英文）](../../ROADMAP.md) · [语言](../languages.md)

[![20 款应用的界面，包括车内空调控制面板、示波器、像素画编辑器、照明控制面板和自助售票机](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## 体验示例应用

请先安装 Apple 命令行工具。初始化脚本会将 Blood 和 Qt 工具链下载到本地缓存并进行验证。首次运行所选应用时，启动脚本会自动构建该应用。

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

选择一款应用，轻点 **Present**。从屏幕顶部边缘向下轻扫即可显示控制栏，按 Escape 键可返回应用库。要直接打开 Room lighting，请运行 `./Run.command --present 12`。

这些应用使用本地数据。你可以在平面图上调节厨房照明、在咖啡馆按喜好定制订单，或在电影院预订座位。硬件交互和交易均为模拟操作。目前的测试均在配备 Apple 芯片、运行 macOS 的 Mac 上进行。

<a name="first-app"></a>

## 构建第一个应用

请从仓库根目录开始。框架和示例应用集分别使用不同的 Blood 工作区和构建缓存。根目录下的工作区现已使用第 11 阶段的版本。仓库附带的测试数据对比了 Cabin 在第 7 和第 8 阶段的性能。示例应用集还支持矢量图形、手势处理和会话存储。

```sh
./bootstrap.sh
./build.sh counter --dev
```

编辑[计数器示例](../../examples/counter/app.blood)并保存，即可体验热重载。要了解如何联动旋钮、复用布局和实现过渡效果，请参阅 [Cabin](../../cabin/app.blood)。要了解交互式波形，请参阅 [Signal Studio](../../examples/gallery/app.blood)。

运行 `./build.sh preferences --dev` 启动独立示例 [Preferences](../../examples/preferences/app.blood)。滚动浏览配置文件列表，或搜索 **Studio**。选中该配置文件，点击音量滑块，再用方向键调节音量。右键点击滑块，选择 **Restore defaults**。按 Tab 和 Shift+Tab 可在控件之间切换。

离屏测试通过 Qt 无障碍接口检查控件的名称、值和操作。使用 VoiceOver 等系统内置屏幕阅读器的验证工作仍有待完成。

<a name="checks"></a>

## 在本地验证

在仓库根目录运行 Cabin 和 Preferences 的 Blood 原生测试和 Qt 离屏检查，然后用仓库附带的样本重新生成报告。

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

[第 7 阶段与第 8 阶段的对比](../benchmark/pooled.md)汇总了在 Apple M1 上进行的两轮测试，每个构建版本共测量了 39,168 帧动画。[测试方法与局限性](../../bench/README.md)介绍了 GPU 尾延迟、像素对比以及不同轮次之间的差异。要测试示例应用的所有操作流程，请先完成示例应用集的初始化，再运行 `./tests/rehearse.sh`。该脚本需在 `showcase/` 目录下运行，且需要访问 Metal。

<a name="licensing"></a>

## 许可证

blooqt 的原创代码和文档采用 [MIT 许可证](../../LICENSE)。Blood、Qt 及其他第三方组件仍遵循各自的许可证。详见[第三方声明](../../notices/)。

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
