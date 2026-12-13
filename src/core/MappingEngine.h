#pragma once

#include <array>
#include <cstdint>

#include "InputTypes.h"
#include "Profile.h"

// 纯逻辑映射层：把统一的输入状态按配置翻译成期望的键鼠状态。
// 有状态（保存连发计时），但不依赖任何平台 API。
class MappingEngine
{
public:
    MappingEngine();

    // 核心转换。每次调用都重新计算全部输出（非累加）。
    DesiredState map(const InputState& input, const Profile& profile);

    void reset();

private:
    // nextTurboMs 以引用传入，每个输入通道各用自己的计时器，避免串扰
    bool applyBinding(DesiredState& out, const Binding& binding, bool pressed,
                      std::uint64_t& nextTurboMs, std::uint64_t nowMs);

    std::array<std::uint64_t, kButtonCount> m_buttonTurboMs{};
    std::array<std::uint64_t, kStickDirectionCount> m_stickTurboMs{};
    std::uint64_t m_leftTriggerTurboMs = 0;
    std::uint64_t m_rightTriggerTurboMs = 0;
};
