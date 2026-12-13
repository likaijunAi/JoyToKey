# JoyToKey

Windows 平台手柄映射工具：把 XInput 游戏手柄的按键、扳机、摇杆映射为键盘按键与鼠标操作。C++17 + Qt 6 Widgets，MSVC x64 构建。

## 功能

- **按钮映射**：14 个标准 XInput 按钮（A/B/X/Y、LB/RB、Back/Start、L3/R3、十字键）各自绑定键盘按键或鼠标按键。
- **摇杆方向模拟按键**：左右摇杆各 4 个方向（共 8 槽）可独立绑定按键，用死区阈值判定按下/回中。
- **右摇杆双模式**：`控制鼠标`（模拟鼠标相对移动，可调灵敏度/死区）与 `方向按键` 二选一，互斥不冲突。
- **扳机映射**：LT/RT 独立绑定，可调触发阈值。
- **连发**：任意绑定可开启连发并设置间隔，集中在"更多"里配置。
- **按键录制**：点"绑定"后按下键盘/鼠标即自动录入；录制时手柄按键实时高亮闪动、运行区显示当前按键。
- **配置管理**：多 profile 保存/切换/删除，支持"另存为"到任意路径，兼容导入原版 JoyToKey 的 `.cfg`（UTF-8 BOM、十六进制 VK 序列、Button/Axis 映射）。
- **托盘运行**：关闭窗口缩到系统托盘；托盘图标随时深浅色主题自适应。
- **可视化反馈**：运行时表格实时高亮当前按下的手柄按钮。

## 技术栈

| 项 | 选型 |
|---|---|
| 语言 / 标准 | C++17 |
| UI | Qt 6.8.3 Widgets |
| 编译器 | MSVC（Visual Studio 2022 Build Tools，x64） |
| 构建 | CMake 3.16+ + CMakePresets v4，AUTOMOC/AUTORCC/AUTOUIC |
| 系统 API | XInput（手柄采集）、SendInput（键鼠模拟） |
| 线程模型 | `QThread` + `QTimer`，约 125Hz 轮询；跨线程信号传 `InputState`/`Profile` |

## 目录结构

```
src/
  core/   输入类型、配置模型、XInput 采集、映射引擎、输出模拟、工作线程、cfg 导入
  ui/     主窗口、按键录制对话框、连发设置对话框、VK 名称工具
resources/
  icons.qrc              资源清单
  arrow_*.png            下拉/上下箭头（抗锯齿 chevron）
  icons/                 窗口图标、托盘图标（深/浅色）
app.rc / app.manifest    Windows 资源、管理员权限声明
CMakeLists.txt / CMakePresets.json / build.bat
```

## 构建

前提：Qt 6.8.3（MSVC 2022 64bit，默认装在 `D:/Qt/6.8.3/msvc2022_64`）、CMake 3.16+、VS 2022 Build Tools（含 MSVC x64）。

### CLion（推荐）

1. 设置 → Build, Execution, Deployment → Toolchains：添加 MSVC 工具链，调试器用 `Bundled LLDB`。
2. CMake profile 选 `msvc-debug`（产物在 `build-debug/Debug/`）或 `msvc-release`（产物在 `build/Release/`）。
3. 以**管理员身份运行 CLion**（manifest 声明了 `requireAdministrator`，标准权限下 Debug 启动子进程会报 error 740）。
4. 选 `JoyToKey` target，Build / Debug 即可。构建后 `windeployqt` 自动把 Qt 运行库拷到 exe 目录。

### 命令行

```bat
:: 用预设（Debug）
cmake --preset msvc-debug
cmake --build --preset msvc-debug

:: 或直接跑脚本（Release，输出 build/Release/JoyToKey.exe）
build.bat
```

产物：`build/Release/JoyToKey.exe` 或 `build-debug/Debug/JoyToKey.exe`，Qt 运行库已随 exe 部署，可直接双击运行。

## 安装包（Inno Setup）

发布用的安装版（带安装向导、开始菜单/桌面快捷方式、控制面板卸载）由 `installer/JoyToKey.iss` 生成：

1. 先用上面任一方式构建 **Release**（确保 `build/Release/JoyToKey.exe` 是最新代码，Debug 产物不能用于发布）。
2. 安装 [Inno Setup 6](https://jrsoftware.org/isinfo.php)（若尚未安装）。
3. 双击运行 `installer/build-installer.bat`，或用 ISCC 编译：
   ```bat
   ISCC.exe installer\JoyToKey.iss
   ```
4. 输出：`release/JoyToKey-v0.1.0-win-x64-setup.exe`（默认装到 `Program Files\JoyToKey`，安装过程需管理员权限）。

> 安装包内含简体中文/英文安装界面；`installer/ChineseSimplified.isl` 为官方语言包，随仓库提供以便开箱即用。每次升级版本记得同步更新 `JoyToKey.iss` 顶部的 `AppVersion` 默认值与 `app.rc` 的版本号。

## 使用

1. 首次启动选/新建配置，默认配置已给左摇杆方向预设 WASD。
2. 表格中"动作类型"选键盘/鼠标键，点"绑定"录制；"更多"设置连发。
3. 扳机与摇杆区设置 LT/RT、右摇杆模式、灵敏度、死区、方向阈值。
4. 点"启动映射"开始映射；"导入 JoyToKey…"可从原版 cfg 导入并按文件名另存为新配置。

## 权限与限制

- **必须管理员权限运行**：manifest 声明 `requireAdministrator`。映射键鼠需绕过 UIPI 才能作用于高权限窗口；因此 CLion 调试也要以管理员身份启动，否则子进程报 error 740。
- **反作弊游戏**：带反作弊的游戏可能拦截 `SendInput` 注入，属平台侧限制。
- **推摇杆 ≠ 按钮**：推摇杆是轴运动，需绑定"摇杆方向"槽才触发；把摇杆竖直按下去才是 L3/R3 按钮。
- **cfg 导入**：轴方向按左摇杆上下左右近似映射（原版 Axis2 的 Y 正负方向与 XInput 相反，导入时已做翻转）。

## 许可证

本项目基于 **Apache License 2.0** 开源，详见 [LICENSE](LICENSE)。

Qt 运行库及第三方依赖（随发布包分发）各自遵循其原始许可证，见对应发行方说明。
