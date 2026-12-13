#pragma once

#include <QMetaType>
#include <QString>
#include <array>

// XInput 标准按钮索引，与 XINPUT_GAMEPAD_* 位一一对应
enum class GamepadButton : int {
    A = 0,
    B,
    X,
    Y,
    LeftShoulder,
    RightShoulder,
    Back,
    Start,
    LeftThumb,
    RightThumb,
    DPadUp,
    DPadDown,
    DPadLeft,
    DPadRight,
    Count
};

enum class Axis : int {
    LeftX = 0,
    LeftY,
    RightX,
    RightY,
    LeftTrigger,
    RightTrigger,
    Count
};

// 摇杆方向：每个摇杆的上下左右各一个可绑定槽。
// 由模拟轴经死区阈值判定为"按下"，与普通按钮走同一套 Binding 逻辑。
enum class StickDirection : int {
    LeftUp = 0,
    LeftDown,
    LeftLeft,
    LeftRight,
    RightUp,
    RightDown,
    RightLeft,
    RightRight,
    Count
};

constexpr int kButtonCount = static_cast<int>(GamepadButton::Count);
constexpr int kAxisCount = static_cast<int>(Axis::Count);
constexpr int kStickDirectionCount = static_cast<int>(StickDirection::Count);
constexpr int kMouseButtonCount = 3;

// 采集层统一输出，屏蔽 XInput / DirectInput 差异
struct InputState {
    std::array<bool, kButtonCount> buttons{};
    std::array<int, kAxisCount> axes{};  // 摇杆 -32768..32767，扳机 0..255
    bool connected = false;
    int packetNumber = 0;
};
Q_DECLARE_METATYPE(InputState)

// 映射引擎输出，供输出层做差分
struct DesiredState {
    std::array<bool, 256> keys{};                  // 以 VK code 索引
    std::array<bool, kMouseButtonCount> mouseButtons{};  // 0=左 1=右 2=中
    int mouseDx = 0;
    int mouseDy = 0;
    int wheelDelta = 0;
};

QString buttonName(GamepadButton button);
QString axisName(Axis axis);
QString stickDirectionName(StickDirection direction);
