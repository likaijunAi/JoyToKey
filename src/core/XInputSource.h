#pragma once

#include "InputTypes.h"

// XInput 采集器：轮询指定玩家索引的手柄状态，输出统一的 InputState。
// 只依赖 xinput.h，不依赖 Qt，便于以后替换/扩展 DirectInput 后端。
class XInputSource
{
public:
    explicit XInputSource(int userIndex = 0);

    // 读取一次状态。未连接时返回的 InputState.connected == false。
    InputState poll();

    void setUserIndex(int index);
    int userIndex() const;

private:
    int m_userIndex;
};
