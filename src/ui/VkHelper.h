#pragma once

#include <QString>

// Windows 虚拟键码显示辅助
class VkHelper
{
public:
    static QString name(int vk);        // 可读名称，如 "Space" / "A" / "左 Ctrl"
    static QString mouseName(int index); // 0=左键 1=右键 2=中键
};
