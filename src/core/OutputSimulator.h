#pragma once

#include <array>

#include "InputTypes.h"

// 输出模拟层：把期望状态差分后合成键鼠事件。
// 维护“当前已按下”集合，只发送状态变化，避免持续重复 keydown。
class OutputSimulator
{
public:
    OutputSimulator();

    // 应用一帧期望状态
    void apply(const DesiredState& desired);

    // 全部抬起（暂停/退出/失焦时调用，防止卡键）
    void releaseAll();

    bool isKeyDown(int vk) const;

private:
    void sendKey(int vk, bool down);
    void sendMouseButton(int index, bool down);

    std::array<bool, 256> m_keysDown{};
    std::array<bool, kMouseButtonCount> m_mouseDown{};
};
