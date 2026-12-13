#include "ProfileStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {

QString bindingKindToString(BindingKind kind)
{
    switch (kind) {
    case BindingKind::Key: return QStringLiteral("key");
    case BindingKind::MouseButton: return QStringLiteral("mouse");
    case BindingKind::None:
    default: return QStringLiteral("none");
    }
}

BindingKind stringToBindingKind(const QString& s)
{
    if (s == QStringLiteral("key")) return BindingKind::Key;
    if (s == QStringLiteral("mouse")) return BindingKind::MouseButton;
    return BindingKind::None;
}

QJsonObject bindingToJson(const Binding& b)
{
    QJsonObject o;
    o.insert(QStringLiteral("kind"), bindingKindToString(b.kind));
    o.insert(QStringLiteral("key"), b.key);
    o.insert(QStringLiteral("mouseButton"), b.mouseButton);
    o.insert(QStringLiteral("turbo"), b.turbo);
    o.insert(QStringLiteral("turboIntervalMs"), b.turboIntervalMs);
    return o;
}

Binding jsonToBinding(const QJsonObject& o)
{
    Binding b;
    b.kind = stringToBindingKind(o.value(QStringLiteral("kind")).toString());
    b.key = o.value(QStringLiteral("key")).toInt();
    b.mouseButton = o.value(QStringLiteral("mouseButton")).toInt();
    b.turbo = o.value(QStringLiteral("turbo")).toBool(false);
    b.turboIntervalMs = o.value(QStringLiteral("turboIntervalMs")).toInt(80);
    return b;
}

QJsonObject profileToJson(const Profile& p)
{
    QJsonObject o;
    o.insert(QStringLiteral("name"), p.name);
    o.insert(QStringLiteral("description"), p.description);
    o.insert(QStringLiteral("triggerThreshold"), p.triggerThreshold);
    o.insert(QStringLiteral("rightStickAsMouse"), p.rightStickAsMouse);
    o.insert(QStringLiteral("rightStickMode"), static_cast<int>(p.rightStickMode));
    o.insert(QStringLiteral("mouseSensitivity"), p.mouseSensitivity);
    o.insert(QStringLiteral("deadzone"), p.deadzone);
    o.insert(QStringLiteral("stickThreshold"), p.stickThreshold);
    o.insert(QStringLiteral("leftTrigger"), bindingToJson(p.leftTrigger));
    o.insert(QStringLiteral("rightTrigger"), bindingToJson(p.rightTrigger));

    QJsonArray buttons;
    for (int i = 0; i < kButtonCount; ++i) {
        buttons.append(bindingToJson(p.buttonBindings[i]));
    }
    o.insert(QStringLiteral("buttons"), buttons);

    QJsonArray stickDirs;
    for (int i = 0; i < kStickDirectionCount; ++i) {
        stickDirs.append(bindingToJson(p.stickBindings[i]));
    }
    o.insert(QStringLiteral("stickBindings"), stickDirs);
    return o;
}

Profile jsonToProfile(const QJsonObject& o)
{
    Profile p = Profile::defaultProfile();
    p.name = o.value(QStringLiteral("name")).toString(p.name);
    p.description = o.value(QStringLiteral("description")).toString(p.description);
    p.triggerThreshold = o.value(QStringLiteral("triggerThreshold")).toInt(p.triggerThreshold);
    p.rightStickAsMouse = o.value(QStringLiteral("rightStickAsMouse")).toBool(p.rightStickAsMouse);
    p.rightStickMode = static_cast<RightStickMode>(
        o.value(QStringLiteral("rightStickMode")).toInt(static_cast<int>(p.rightStickMode)));
    p.mouseSensitivity = o.value(QStringLiteral("mouseSensitivity")).toInt(p.mouseSensitivity);
    p.deadzone = o.value(QStringLiteral("deadzone")).toInt(p.deadzone);
    p.stickThreshold = o.value(QStringLiteral("stickThreshold")).toInt(p.stickThreshold);
    p.leftTrigger = jsonToBinding(o.value(QStringLiteral("leftTrigger")).toObject());
    p.rightTrigger = jsonToBinding(o.value(QStringLiteral("rightTrigger")).toObject());

    const QJsonArray buttons = o.value(QStringLiteral("buttons")).toArray();
    for (int i = 0; i < kButtonCount && i < buttons.size(); ++i) {
        p.buttonBindings[i] = jsonToBinding(buttons.at(i).toObject());
    }
    const QJsonArray stickDirs = o.value(QStringLiteral("stickBindings")).toArray();
    for (int i = 0; i < kStickDirectionCount && i < stickDirs.size(); ++i) {
        p.stickBindings[i] = jsonToBinding(stickDirs.at(i).toObject());
    }
    return p;
}

} // namespace

ProfileStore::ProfileStore(const QString& baseDir)
    : m_dir(QDir(baseDir).filePath(QStringLiteral("profiles")))
{
    QDir().mkpath(m_dir);
}

QString ProfileStore::pathFor(const QString& name) const
{
    // 另存为允许指定完整路径：绝对路径原样使用（缺省后缀时补 .json），
    // 相对名字仍落到程序目录的 profiles/ 下，保持原有行为不变。
    const QFileInfo fi(name);
    if (fi.isAbsolute()) {
        return fi.suffix().isEmpty() ? name + QStringLiteral(".json") : name;
    }
    return QDir(m_dir).filePath(name + QStringLiteral(".json"));
}

std::vector<QString> ProfileStore::listNames() const
{
    std::vector<QString> result;
    const QDir dir(m_dir);
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString& f : files) {
        result.push_back(QFileInfo(f).completeBaseName());
    }
    return result;
}

bool ProfileStore::load(const QString& name, Profile* out, QString* error) const
{
    if (!out) return false;
    QFile file(pathFor(name));
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) *error = parseError.errorString();
        return false;
    }
    if (!doc.isObject()) {
        if (error) *error = QStringLiteral("配置文件根节点不是对象");
        return false;
    }
    *out = jsonToProfile(doc.object());
    return true;
}

bool ProfileStore::save(const QString& name, const Profile& profile, QString* error) const
{
    QSaveFile file(pathFor(name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = file.errorString();
        return false;
    }
    Profile p = profile;
    if (p.name.isEmpty()) p.name = name;
    const QJsonDocument doc(profileToJson(p));
    file.write(doc.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool ProfileStore::remove(const QString& name, QString* error) const
{
    QFile file(pathFor(name));
    if (!file.remove()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

void ProfileStore::ensureDefault()
{
    const QString defaultPath = pathFor(QStringLiteral("Default"));
    if (!QFile::exists(defaultPath)) {
        QString err;
        save(QStringLiteral("Default"), Profile::defaultProfile(), &err);
    }
}
