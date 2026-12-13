#include "JoyToKeyImporter.h"

#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace {

// 读取 cfg 文本并去掉 UTF-8 BOM（JoyToKey 保存的 .cfg 通常带 BOM，
// 若交给 QSettings 解析，BOM 会污染首个 [General] 段名）。
bool readCfgText(const QString& path, QString* out, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    QByteArray data = file.readAll();
    if (data.size() >= 3 &&
        static_cast<unsigned char>(data[0]) == 0xEF &&
        static_cast<unsigned char>(data[1]) == 0xBB &&
        static_cast<unsigned char>(data[2]) == 0xBF) {
        data.remove(0, 3);
    }
    *out = QString::fromUtf8(data);
    return true;
}

struct Entry {
    QString key;
    QString value;
};

struct SectionData {
    QString name;
    QVector<Entry> entries;
};

// 极简 INI 解析：只认 [Section] 与 key=value，忽略 ; # 注释与空行。
QVector<SectionData> parseSections(const QString& text)
{
    QVector<SectionData> sections;
    SectionData* current = nullptr;
    const QStringList lines = text.split('\n');
    for (const QString& raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char(';')) || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            SectionData s;
            s.name = line.mid(1, line.size() - 2).trimmed();
            sections.push_back(s);
            current = &sections.back();
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq < 0 || !current) continue;
        Entry e;
        e.key = line.left(eq).trimmed();
        e.value = line.mid(eq + 1).trimmed();
        current->entries.push_back(e);
    }
    return sections;
}

// 解析 JoyToKey 绑定值： "1, 53:00:00:00, 0.000, 0, 0"
// field0=启用标志  field1=VK 序列(hex,冒号分隔)  field2=连发间隔(ms)
struct ParsedValue {
    bool enabled = false;
    int vk = 0;
    int turboIntervalMs = 0; // 0 = 不连发
};

ParsedValue parseValue(const QString& value)
{
    ParsedValue pv;
    const QStringList fields = value.split(QLatin1Char(','));
    if (fields.isEmpty()) return pv;

    pv.enabled = fields.at(0).trimmed() != QStringLiteral("0");

    if (fields.size() >= 2) {
        // VK 序列：取第一个非 00 的 hex token 作为主键（本项目单键绑定）
        const QStringList tokens = fields.at(1).split(QLatin1Char(':'));
        for (const QString& t : tokens) {
            bool ok = false;
            const int v = t.trimmed().toInt(&ok, 16);
            if (ok && v > 0 && v < 256) {
                pv.vk = v;
                break;
            }
        }
    }

    if (fields.size() >= 3) {
        bool ok = false;
        const double ms = fields.at(2).trimmed().toDouble(&ok);
        if (ok && ms > 0.0) {
            int interval = static_cast<int>(std::lround(ms));
            pv.turboIntervalMs = std::clamp(interval, 20, 2000);
        }
    }
    return pv;
}

void makeBinding(Binding* b, const ParsedValue& pv)
{
    if (!pv.enabled || pv.vk <= 0) {
        *b = Binding{};
        return;
    }
    b->kind = BindingKind::Key;
    b->key = pv.vk;
    b->mouseButton = 0;
    b->turbo = pv.turboIntervalMs > 0;
    b->turboIntervalMs = b->turbo ? pv.turboIntervalMs : 80;
}

// JoyToKey Button 编号（1-based, DirectInput 排布）→ 本项目按钮槽。
// LT/RT 落到独立的 trigger Binding；其余落到 buttonBindings 数组。
// StickDir 落到 stickBindings 数组（摇杆方向）。
enum class ButtonTarget { None, Index, LeftTrigger, RightTrigger, StickDir };

ButtonTarget mapButtonNumber(int n, int* index)
{
    switch (n) {
    case 1:  *index = static_cast<int>(GamepadButton::A); return ButtonTarget::Index;
    case 2:  *index = static_cast<int>(GamepadButton::B); return ButtonTarget::Index;
    case 3:  *index = static_cast<int>(GamepadButton::X); return ButtonTarget::Index;
    case 4:  *index = static_cast<int>(GamepadButton::Y); return ButtonTarget::Index;
    case 5:  *index = static_cast<int>(GamepadButton::LeftShoulder); return ButtonTarget::Index;
    case 6:  *index = static_cast<int>(GamepadButton::RightShoulder); return ButtonTarget::Index;
    case 7:  return ButtonTarget::LeftTrigger;
    case 8:  return ButtonTarget::RightTrigger;
    case 9:  *index = static_cast<int>(GamepadButton::Back); return ButtonTarget::Index;
    case 10: *index = static_cast<int>(GamepadButton::Start); return ButtonTarget::Index;
    case 11: *index = static_cast<int>(GamepadButton::LeftThumb); return ButtonTarget::Index;
    case 12: *index = static_cast<int>(GamepadButton::RightThumb); return ButtonTarget::Index;
    default: return ButtonTarget::None;
    }
}

// JoyToKey 轴方向 → 本项目摇杆方向绑定槽。
// Axis1n/p = 左摇杆 X 负/正 → 左/右；Axis2n/p = 左摇杆 Y 负/正 → 下/上。
// 注意 JoyToKey 的 Y 轴"正"方向与 XInput 相反（JoyToKey 向下为正）。
ButtonTarget mapAxisKey(const QString& key, int* index)
{
    const QString k = key.toLower();
    if (k == QStringLiteral("axis1n")) { *index = static_cast<int>(StickDirection::LeftLeft); return ButtonTarget::StickDir; }
    if (k == QStringLiteral("axis1p")) { *index = static_cast<int>(StickDirection::LeftRight); return ButtonTarget::StickDir; }
    if (k == QStringLiteral("axis2n")) { *index = static_cast<int>(StickDirection::LeftDown); return ButtonTarget::StickDir; }
    if (k == QStringLiteral("axis2p")) { *index = static_cast<int>(StickDirection::LeftUp); return ButtonTarget::StickDir; }
    return ButtonTarget::None;
}

} // namespace

bool JoyToKeyImporter::listSections(const QString& path, QVector<Section>* sections, QString* error)
{
    if (!sections) return false;
    sections->clear();
    QString text;
    if (!readCfgText(path, &text, error)) return false;

    const QVector<SectionData> parsed = parseSections(text);
    for (const SectionData& s : parsed) {
        if (s.name.startsWith(QStringLiteral("Joystick"), Qt::CaseInsensitive)) {
            Section item;
            item.name = s.name;
            item.bindingCount = s.entries.size();
            sections->push_back(item);
        }
    }
    return true;
}

bool JoyToKeyImporter::importSection(const QString& path, const QString& section,
                                     Profile* out, int* imported, int* skipped, QString* error)
{
    if (!out) {
        if (error) *error = QStringLiteral("无效的输出配置对象");
        return false;
    }
    int imp = 0;
    int skip = 0;

    QString text;
    if (!readCfgText(path, &text, error)) return false;
    const QVector<SectionData> parsed = parseSections(text);

    const SectionData* target = nullptr;
    for (const SectionData& s : parsed) {
        if (s.name.compare(section, Qt::CaseInsensitive) == 0) {
            target = &s;
            break;
        }
    }
    if (!target) {
        if (error) *error = QStringLiteral("未找到配置段 [%1]").arg(section);
        return false;
    }

    // 先清空所有按钮、摇杆方向与扳机绑定，再用 cfg 内容重建（保留鼠标等非绑定设置）。
    for (int i = 0; i < kButtonCount; ++i) {
        out->buttonBindings[i] = Binding{};
    }
    for (int i = 0; i < kStickDirectionCount; ++i) {
        out->stickBindings[i] = Binding{};
    }
    out->leftTrigger = Binding{};
    out->rightTrigger = Binding{};

    for (const Entry& e : target->entries) {
        const ParsedValue pv = parseValue(e.value);

        Binding* slot = nullptr;
        int index = -1;
        ButtonTarget kind = ButtonTarget::None;

        if (e.key.startsWith(QStringLiteral("Button"), Qt::CaseInsensitive)) {
            bool ok = false;
            const int n = e.key.mid(6).toInt(&ok);
            if (ok) kind = mapButtonNumber(n, &index);
        } else {
            kind = mapAxisKey(e.key, &index);
        }

        switch (kind) {
        case ButtonTarget::Index:
            if (index >= 0 && index < kButtonCount) {
                makeBinding(&out->buttonBindings[index], pv);
                ++imp;
            } else {
                ++skip;
            }
            break;
        case ButtonTarget::LeftTrigger:
            makeBinding(&out->leftTrigger, pv);
            ++imp;
            break;
        case ButtonTarget::RightTrigger:
            makeBinding(&out->rightTrigger, pv);
            ++imp;
            break;
        case ButtonTarget::StickDir:
            if (index >= 0 && index < kStickDirectionCount) {
                makeBinding(&out->stickBindings[index], pv);
                ++imp;
            } else {
                ++skip;
            }
            break;
        case ButtonTarget::None:
        default:
            ++skip; // POV/未识别轴/元数据
            break;
        }
    }

    if (imported) *imported = imp;
    if (skipped) *skipped = skip;
    return true;
}
