#include "OutputSimulator.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>

namespace {

// 扩展键需要 KEYEVENTF_EXTENDEDKEY，否则游戏识别为小键盘方向键
bool isExtendedKey(int vk)
{
    switch (vk) {
    case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
    case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
    case VK_INSERT: case VK_DELETE:
    case VK_LWIN: case VK_RWIN: case VK_APPS:
        return true;
    default:
        return false;
    }
}

} // namespace

OutputSimulator::OutputSimulator()
{
    m_keysDown.fill(false);
    m_mouseDown.fill(false);
}

bool OutputSimulator::isKeyDown(int vk) const
{
    if (vk < 0 || vk >= 256) return false;
    return m_keysDown[vk];
}

void OutputSimulator::sendKey(int vk, bool down)
{
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = 0; // 使用扫描码，游戏（DirectInput/原始输入）才可正确识别
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(static_cast<UINT>(vk), MAPVK_VK_TO_VSC));
    DWORD flags = KEYEVENTF_SCANCODE;
    if (isExtendedKey(vk)) flags |= KEYEVENTF_EXTENDEDKEY;
    if (!down) flags |= KEYEVENTF_KEYUP;
    in.ki.dwFlags = flags;
    SendInput(1, &in, sizeof(INPUT));
}

void OutputSimulator::sendMouseButton(int index, bool down)
{
    INPUT in{};
    in.type = INPUT_MOUSE;
    switch (index) {
    case 0: in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; break;
    case 1: in.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; break;
    case 2: in.mi.dwFlags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
    default: return;
    }
    SendInput(1, &in, sizeof(INPUT));
}

void OutputSimulator::apply(const DesiredState& desired)
{
    // 1) 键盘差分：先抬起不再按住的，再按下新按住的
    for (int vk = 0; vk < 256; ++vk) {
        if (m_keysDown[vk] && !desired.keys[vk]) {
            sendKey(vk, false);
            m_keysDown[vk] = false;
        }
    }
    for (int vk = 0; vk < 256; ++vk) {
        if (!m_keysDown[vk] && desired.keys[vk]) {
            sendKey(vk, true);
            m_keysDown[vk] = true;
        }
    }

    // 2) 鼠标按键差分
    for (int i = 0; i < kMouseButtonCount; ++i) {
        if (m_mouseDown[i] && !desired.mouseButtons[i]) {
            sendMouseButton(i, false);
            m_mouseDown[i] = false;
        }
    }
    for (int i = 0; i < kMouseButtonCount; ++i) {
        if (!m_mouseDown[i] && desired.mouseButtons[i]) {
            sendMouseButton(i, true);
            m_mouseDown[i] = true;
        }
    }

    // 3) 鼠标相对移动（每帧瞬时量，无需差分）
    if (desired.mouseDx != 0 || desired.mouseDy != 0) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dwFlags = MOUSEEVENTF_MOVE;
        in.mi.dx = desired.mouseDx;
        in.mi.dy = desired.mouseDy;
        SendInput(1, &in, sizeof(INPUT));
    }

    // 4) 滚轮
    if (desired.wheelDelta != 0) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dwFlags = MOUSEEVENTF_WHEEL;
        in.mi.mouseData = static_cast<DWORD>(desired.wheelDelta);
        SendInput(1, &in, sizeof(INPUT));
    }
}

void OutputSimulator::releaseAll()
{
    for (int vk = 0; vk < 256; ++vk) {
        if (m_keysDown[vk]) {
            sendKey(vk, false);
            m_keysDown[vk] = false;
        }
    }
    for (int i = 0; i < kMouseButtonCount; ++i) {
        if (m_mouseDown[i]) {
            sendMouseButton(i, false);
            m_mouseDown[i] = false;
        }
    }
}
