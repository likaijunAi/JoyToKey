#include "VkHelper.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

QString VkHelper::name(int vk)
{
    if (vk <= 0 || vk >= 256) {
        return QStringLiteral("—");
    }

    // 数字与字母
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        return QString(QChar(static_cast<ushort>(vk)));
    }

    // 常用控制键：用 GetKeyNameText 取系统本地化名称
    const UINT scan = MapVirtualKeyW(static_cast<UINT>(vk), MAPVK_VK_TO_VSC);
    wchar_t buffer[64] = {0};
    const int len = GetKeyNameTextW(static_cast<LONG>(scan << 16), buffer, 64);
    if (len > 0) {
        const QString result = QString::fromWCharArray(buffer, len);
        if (!result.isEmpty()) return result;
    }

    // 兜底名称表
    switch (vk) {
    case VK_SPACE: return QStringLiteral("Space");
    case VK_RETURN: return QStringLiteral("Enter");
    case VK_TAB: return QStringLiteral("Tab");
    case VK_ESCAPE: return QStringLiteral("Esc");
    case VK_BACK: return QStringLiteral("Backspace");
    case VK_SHIFT: return QStringLiteral("Shift");
    case VK_CONTROL: return QStringLiteral("Ctrl");
    case VK_MENU: return QStringLiteral("Alt");
    case VK_UP: return QStringLiteral("↑");
    case VK_DOWN: return QStringLiteral("↓");
    case VK_LEFT: return QStringLiteral("←");
    case VK_RIGHT: return QStringLiteral("→");
    default: break;
    }
    return QStringLiteral("VK_%1").arg(vk);
}

QString VkHelper::mouseName(int index)
{
    switch (index) {
    case 0: return QStringLiteral("鼠标左键");
    case 1: return QStringLiteral("鼠标右键");
    case 2: return QStringLiteral("鼠标中键");
    default: return QStringLiteral("—");
    }
}
