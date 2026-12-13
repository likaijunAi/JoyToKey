#include "Profile.h"

namespace {
Binding keyBinding(int vk)
{
    Binding b;
    b.kind = BindingKind::Key;
    b.key = vk;
    return b;
}
}

Profile Profile::defaultProfile()
{
    Profile p;
    p.name = QStringLiteral("Default");
    p.description = QStringLiteral("默认配置");

    p.buttonBindings[static_cast<int>(GamepadButton::A)] = keyBinding(0x20);            // Space
    p.buttonBindings[static_cast<int>(GamepadButton::B)] = keyBinding(0x1B);            // Esc
    p.buttonBindings[static_cast<int>(GamepadButton::X)] = keyBinding(0x52);            // R
    p.buttonBindings[static_cast<int>(GamepadButton::Y)] = keyBinding(0x45);            // E
    p.buttonBindings[static_cast<int>(GamepadButton::LeftShoulder)] = keyBinding(0x10); // Shift
    p.buttonBindings[static_cast<int>(GamepadButton::RightShoulder)] = keyBinding(0x11);// Ctrl
    p.buttonBindings[static_cast<int>(GamepadButton::Back)] = keyBinding(0x09);         // Tab
    p.buttonBindings[static_cast<int>(GamepadButton::Start)] = keyBinding(0x0D);        // Enter
    p.buttonBindings[static_cast<int>(GamepadButton::DPadUp)] = keyBinding(0x26);       // Up
    p.buttonBindings[static_cast<int>(GamepadButton::DPadDown)] = keyBinding(0x28);     // Down
    p.buttonBindings[static_cast<int>(GamepadButton::DPadLeft)] = keyBinding(0x37);     // Left
    p.buttonBindings[static_cast<int>(GamepadButton::DPadRight)] = keyBinding(0x27);    // Right

    // 左摇杆方向默认 WASD，方便开箱即用；右摇杆保持鼠标模式，方向绑定留空。
    p.stickBindings[static_cast<int>(StickDirection::LeftUp)] = keyBinding(0x57);    // W
    p.stickBindings[static_cast<int>(StickDirection::LeftDown)] = keyBinding(0x53);  // S
    p.stickBindings[static_cast<int>(StickDirection::LeftLeft)] = keyBinding(0x41);  // A
    p.stickBindings[static_cast<int>(StickDirection::LeftRight)] = keyBinding(0x44); // D

    p.leftTrigger.kind = BindingKind::None;
    p.rightTrigger.kind = BindingKind::None;
    p.rightStickMode = RightStickMode::Mouse;
    return p;
}
