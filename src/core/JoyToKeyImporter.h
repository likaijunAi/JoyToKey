#pragma once

#include <QString>
#include <QVector>

#include "core/Profile.h"

// JoyToKey *.cfg 兼容导入。
// cfg 是 Windows INI（可能带 UTF-8 BOM），这里自行解析以避开 QSettings 对 BOM 的处理差异。
//
// 绑定项格式：ButtonN=1, 41:00:00:00, 0.000, 0, 0
//   字段0 启用标志；字段1 十六进制 VK 序列（最多 4 键，本项目取第一个主键）；字段2 连发间隔（秒）。
//
// 映射约定（1-based JoyToKey / DirectInput → 本项目 XInput 槽位）：
//   Button1..12 → A,B,X,Y,LB,RB,LT,RT,Back,Start,L3,R3
//   Axis1n/p、Axis2n/p（左摇杆方向）→ 十字键 左/右/上/下
//     说明：本项目左摇杆没有独立键位槽，方向轴近似映射到十字键绑定。
//   其余轴（右摇杆/扳机轴）与 Button13+ 无对应槽位，计入 skipped。
class JoyToKeyImporter
{
public:
    struct Section {
        QString name;          // 段名，如 "Joystick 1"
        int bindingCount = 0;  // 段内键=值条目数
    };

    // 列出 cfg 中所有 [Joystick N] 段
    static bool listSections(const QString& path,
                             QVector<Section>* sections,
                             QString* error = nullptr);

    // 将指定段整体导入 profile（清空并重建所有绑定，保留非绑定设置如灵敏度/死区）。
    // imported/skipped 分别统计已映射与跳过的绑定项数。
    static bool importSection(const QString& path,
                              const QString& section,
                              Profile* out,
                              int* imported = nullptr,
                              int* skipped = nullptr,
                              QString* error = nullptr);
};
