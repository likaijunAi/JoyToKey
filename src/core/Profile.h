#pragma once

#include <QMetaType>
#include <QString>
#include <array>

#include "InputTypes.h"

// 一个输入通道可绑定的动作类型
enum class BindingKind : int {
    None = 0,   // 不映射
    Key,        // 键盘单键
    MouseButton // 鼠标按键
};

// 右摇杆工作模式：与"方向按键"互斥，避免推摇杆时既动鼠标又触发按键
enum class RightStickMode : int {
    Mouse = 0,  // 模拟鼠标相对移动（原有行为）
    Keys        // 方向绑定模拟按键
};

// 单个绑定：按下手柄按钮时触发的动作
struct Binding {
    BindingKind kind = BindingKind::None;
    int key = 0;        // VK code，kind == Key 时有效
    int mouseButton = 0; // 0=左 1=右 2=中，kind == MouseButton 时有效
    bool turbo = false;  // 连发
    int turboIntervalMs = 80;
};

// 一套配置方案
struct Profile {
    QString name = QStringLiteral("Default");
    QString description;

    std::array<Binding, kButtonCount> buttonBindings{};
    std::array<Binding, kStickDirectionCount> stickBindings{}; // 摇杆方向绑定（左/右各上下左右）
    Binding leftTrigger;
    Binding rightTrigger;
    int triggerThreshold = 128;      // 0..255

    bool rightStickAsMouse = true;   // 向后兼容字段：等价于 rightStickMode == Mouse
    RightStickMode rightStickMode = RightStickMode::Mouse;
    int mouseSensitivity = 12;       // 满偏时每帧像素数基准
    int deadzone = 7849;             // XInput 默认右摇杆死区
    int stickThreshold = 20000;      // 摇杆方向判定阈值（0..32767），超过视为按下

    static Profile defaultProfile();
};
Q_DECLARE_METATYPE(Profile)
