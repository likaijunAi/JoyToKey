# 🎮 JoyToKey (Open Source Edition)

> **Windows 平台下的现代手柄映射工具**
>
> 将 XInput 游戏手柄的按键、摇杆和扳机映射为键盘按键与鼠标操作。基于 C++17 和 Qt 6 构建，完全开源、免费，且完美兼容原版 JoyToKey 配置文件。

<div align="center">

[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows-lightgrey)]()
[![Build](https://img.shields.io/badge/build-CMake-green)]()
[![Qt Version](https://img.shields.io/badge/Qt-6.8.3-41CD52)]()

</div>

---

## ✨ 为什么选择这个版本？

| 特性 | 原版 JoyToKey | **本开源版本** |
| :--- | :---: | :---: |
| **价格** | 共享软件 (需购买 License) | ✅ **完全免费** |
| **代码** | 闭源 | ✅ **开源透明 (C++17)** |
| **UI 框架** | 传统 Win32/MFC | ✅ **现代化 Qt 6 Widgets** |
| **配置兼容** | - | ✅ **支持导入原版 `.cfg`** |
| **视觉反馈** | 弱 | ✅ **实时高亮当前按键** |
| **主题适配** | 有限 | ✅ **自适应系统深浅色模式** |

---

## 📸 界面预览

![JoyToKey 主界面](ScreenShot_1.png)

---

## 🚀 快速开始

### 1. 下载与运行
前往 [Releases 页面](https://github.com/likaijunAi/JoyToKey/releases) 下载最新的 `JoyToKey-v0.1.0-win-x64-setup.exe`。
*   ⚠️ **重要提示**：由于需要模拟全局键鼠输入以绕过 Windows UIPI 保护，**必须以管理员身份运行**。

### 2. 基础使用
1.  **连接手柄**：确保你的 XInput 手柄（如 Xbox 系列）已连接。
2.  **新建/加载配置**：首次启动会自动创建默认配置（左摇杆已预设 WASD）。
3.  **绑定按键**：
    *   在表格中点击“动作类型”选择键盘或鼠标。
    *   点击 **“绑定”** 按钮，然后按下你想映射的物理按键或移动摇杆。
    *   观察界面右侧的 **实时反馈区**，确认映射成功。
4.  **启动映射**：点击主界面的 **“启动映射”** 按钮，图标变绿即表示正在运行。

### 3. 从原版迁移
如果你之前使用过原版 JoyToKey：
1.  点击配置区右侧的 **“导入 JoyToKey...”** 按钮。
2.  选择原有的 `.cfg` 文件。
3.  程序会自动解析并转换为新格式，你可以直接保存为新 Profile。

---

## 🛠️ 核心功能

*   **全按键映射**：支持 A/B/X/Y、LB/RB、Back/Start、L3/R3 及十字键。
*   **摇杆精细化控制**：
    *   左右摇杆 8 个方向独立绑定。
    *   可调节 **死区 (Deadzone)** 和 **触发阈值**。
    *   **右摇杆双模式**：可在“模拟鼠标相对移动”和“方向按键”之间切换。
*   **线性扳机映射**：LT/RT 支持设置触发阈值，实现半按效果。
*   **连发宏 (Turbo)**：任意按键可开启连发，自定义间隔时间。
*   **多配置管理**：支持无限个 Profile，随时切换，支持“另存为”。
*   **系统托盘集成**：关闭窗口后最小化至托盘，支持右键菜单快速启停。

---

## 💻 技术栈与构建

本项目采用现代化的 C++ 开发流程，适合对底层输入处理和 Qt 开发感兴趣的开发者参考。

*   **语言标准**: C++17
*   **UI 框架**: Qt 6.8.3 (Widgets)
*   **构建系统**: CMake 3.16+ (Presets v4)
*   **编译器**: MSVC (Visual Studio 2022)
*   **核心 API**:
    *   `XInput.h`: 用于低延迟手柄状态采集。
    *   `SendInput()`: 用于模拟全局键盘和鼠标事件。
*   **线程模型**: `QThread` + `QTimer` (125Hz 轮询)，通过信号槽跨线程传递 `InputState`。

### 本地构建指南

```bash
# 克隆仓库
git clone https://github.com/likaijunAi/JoyToKey.git
cd JoyToKey

# 使用 CMake Presets 构建 (推荐，Release)
cmake --preset msvc-release
cmake --build --preset msvc-release

# 或者手动构建
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
``` 

## ❓ 常见问题 (FAQ)
- Q: 为什么必须用管理员权限运行？
- A: Windows 的 UIPI (User Interface Privilege Isolation) 机制阻止低权限进程向高权限窗口（如任务管理器、某些反作弊游戏）发送键鼠消息。SendInput 需要提升权限才能全局生效。
- Q: 支持 PS4/PS5 手柄吗？
- A: 目前仅原生支持 XInput 协议的手柄（如 Xbox One/Series 手柄）。如果你使用 PS 手柄，建议配合 DS4Windows 等工具将其模拟为 XInput 设备后使用。
- Q: 映射有延迟吗？
- A: 程序内部采用 125Hz (8ms) 的高频轮询，配合 Qt 的信号槽机制，日常使用中几乎感觉不到延迟。

## 🤝 贡献指南
- 欢迎提交 Issue 和 Pull Request！
- 如果你发现了 Bug，请提供复现步骤和日志。
- 如果你想增加新功能（如支持 DirectInput），请先开 Issue 讨论设计思路。
## 📄 许可证 

本项目基于 **Apache License 2.0** 开源，详见 [LICENSE](LICENSE)。

Qt 运行库及第三方依赖（随发布包分发）各自遵循其原始许可证，见对应发行方说明。
