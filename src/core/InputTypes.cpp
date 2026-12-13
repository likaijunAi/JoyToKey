#include "InputTypes.h"

QString buttonName(GamepadButton button)
{
    switch (button) {
    case GamepadButton::A: return QStringLiteral("A");
    case GamepadButton::B: return QStringLiteral("B");
    case GamepadButton::X: return QStringLiteral("X");
    case GamepadButton::Y: return QStringLiteral("Y");
    case GamepadButton::LeftShoulder: return QStringLiteral("LB");
    case GamepadButton::RightShoulder: return QStringLiteral("RB");
    case GamepadButton::Back: return QStringLiteral("Back");
    case GamepadButton::Start: return QStringLiteral("Start");
    case GamepadButton::LeftThumb: return QStringLiteral("L3");
    case GamepadButton::RightThumb: return QStringLiteral("R3");
    case GamepadButton::DPadUp: return QStringLiteral("↑");
    case GamepadButton::DPadDown: return QStringLiteral("↓");
    case GamepadButton::DPadLeft: return QStringLiteral("←");
    case GamepadButton::DPadRight: return QStringLiteral("→");
    case GamepadButton::Count: return QString();
    }
    return QString();
}

QString axisName(Axis axis)
{
    switch (axis) {
    case Axis::LeftX: return QStringLiteral("左摇杆 X");
    case Axis::LeftY: return QStringLiteral("左摇杆 Y");
    case Axis::RightX: return QStringLiteral("右摇杆 X");
    case Axis::RightY: return QStringLiteral("右摇杆 Y");
    case Axis::LeftTrigger: return QStringLiteral("LT");
    case Axis::RightTrigger: return QStringLiteral("RT");
    case Axis::Count: return QString();
    }
    return QString();
}

QString stickDirectionName(StickDirection direction)
{
    switch (direction) {
    case StickDirection::LeftUp: return QStringLiteral("左摇杆 ↑");
    case StickDirection::LeftDown: return QStringLiteral("左摇杆 ↓");
    case StickDirection::LeftLeft: return QStringLiteral("左摇杆 ←");
    case StickDirection::LeftRight: return QStringLiteral("左摇杆 →");
    case StickDirection::RightUp: return QStringLiteral("右摇杆 ↑");
    case StickDirection::RightDown: return QStringLiteral("右摇杆 ↓");
    case StickDirection::RightLeft: return QStringLiteral("右摇杆 ←");
    case StickDirection::RightRight: return QStringLiteral("右摇杆 →");
    case StickDirection::Count: return QString();
    }
    return QString();
}
