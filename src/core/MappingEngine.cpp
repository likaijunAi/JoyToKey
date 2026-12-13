#include "MappingEngine.h"

#include <algorithm>
#include <chrono>

namespace {

std::uint64_t nowMs()
{
    using clock = std::chrono::steady_clock;
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            clock::now().time_since_epoch()).count());
}

// 死区重映射：死区内归零，死区外线性重新缩放到满量程
int applyDeadzone(int value, int deadzone)
{
    const int dz = std::clamp(deadzone, 0, 32766);
    const double span = static_cast<double>(32767 - dz);
    if (value > dz) {
        return static_cast<int>(static_cast<double>(value - dz) * 32767.0 / span);
    }
    if (value < -dz) {
        return static_cast<int>(static_cast<double>(value + dz) * 32767.0 / span);
    }
    return 0;
}

} // namespace

MappingEngine::MappingEngine()
{
    reset();
}

void MappingEngine::reset()
{
    m_buttonTurboMs.fill(0);
    m_stickTurboMs.fill(0);
    m_leftTriggerTurboMs = 0;
    m_rightTriggerTurboMs = 0;
}

bool MappingEngine::applyBinding(DesiredState& out, const Binding& binding, bool pressed,
                                 std::uint64_t& nextTurboMs, std::uint64_t currentMs)
{
    if (!pressed || binding.kind == BindingKind::None) {
        return false;
    }

    bool active = true;
    if (binding.turbo) {
        // 连发：按下瞬间立即触发一次，之后按间隔脉冲
        if (currentMs >= nextTurboMs) {
            active = true;
            nextTurboMs = currentMs + static_cast<std::uint64_t>(std::max(20, binding.turboIntervalMs));
        } else {
            active = false;
        }
    }

    if (!active) return false;

    switch (binding.kind) {
    case BindingKind::Key:
        if (binding.key > 0 && binding.key < 256) {
            out.keys[binding.key] = true;
        }
        break;
    case BindingKind::MouseButton:
        if (binding.mouseButton >= 0 && binding.mouseButton < kMouseButtonCount) {
            out.mouseButtons[binding.mouseButton] = true;
        }
        break;
    case BindingKind::None:
        break;
    }
    return true;
}

DesiredState MappingEngine::map(const InputState& input, const Profile& profile)
{
    DesiredState out;
    if (!input.connected) {
        reset();
        return out;
    }

    const std::uint64_t currentMs = nowMs();

    // 1) 按钮映射
    for (int i = 0; i < kButtonCount; ++i) {
        applyBinding(out, profile.buttonBindings[i], input.buttons[i],
                     m_buttonTurboMs[i], currentMs);
    }

    // 2) 扳机映射（模拟量阈值 → 布尔），各自的连发计时器
    const bool leftDown = input.axes[static_cast<int>(Axis::LeftTrigger)] >= profile.triggerThreshold;
    const bool rightDown = input.axes[static_cast<int>(Axis::RightTrigger)] >= profile.triggerThreshold;
    applyBinding(out, profile.leftTrigger, leftDown, m_leftTriggerTurboMs, currentMs);
    applyBinding(out, profile.rightTrigger, rightDown, m_rightTriggerTurboMs, currentMs);

    // 3) 摇杆方向 → 按键。轴值超过阈值视为该方向按下，走与按钮同一套 Binding/连发逻辑。
    //    兼容旧字段：rightStickAsMouse=false 等价于 Keys 模式。
    const bool rightIsMouse = profile.rightStickMode == RightStickMode::Mouse && profile.rightStickAsMouse;
    const int threshold = std::clamp(profile.stickThreshold, 1000, 32767);
    const int lx = input.axes[static_cast<int>(Axis::LeftX)];
    const int ly = input.axes[static_cast<int>(Axis::LeftY)]; // XInput Y 向上为正

    const bool dirPressed[kStickDirectionCount] = {
        ly > threshold,   // LeftUp
        ly < -threshold,  // LeftDown
        lx < -threshold,  // LeftLeft
        lx > threshold,   // LeftRight
        !rightIsMouse && input.axes[static_cast<int>(Axis::RightY)] > threshold,   // RightUp
        !rightIsMouse && input.axes[static_cast<int>(Axis::RightY)] < -threshold,  // RightDown
        !rightIsMouse && input.axes[static_cast<int>(Axis::RightX)] < -threshold,  // RightLeft
        !rightIsMouse && input.axes[static_cast<int>(Axis::RightX)] > threshold,   // RightRight
    };
    for (int i = 0; i < kStickDirectionCount; ++i) {
        applyBinding(out, profile.stickBindings[i], dirPressed[i], m_stickTurboMs[i], currentMs);
    }

    // 4) 右摇杆鼠标模式 → 相对移动（带死区与灵敏度）；Keys 模式下不输出鼠标
    if (rightIsMouse) {
        const int rx = applyDeadzone(input.axes[static_cast<int>(Axis::RightX)], profile.deadzone);
        const int ry = applyDeadzone(input.axes[static_cast<int>(Axis::RightY)], profile.deadzone);
        const double scale = static_cast<double>(std::max(1, profile.mouseSensitivity)) / 32767.0;
        out.mouseDx = static_cast<int>(static_cast<double>(rx) * scale);
        // 摇杆 Y 向上为正，屏幕坐标向下为正，故取负
        out.mouseDy = -static_cast<int>(static_cast<double>(ry) * scale);
    }

    return out;
}
