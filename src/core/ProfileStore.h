#pragma once

#include <QString>
#include <vector>

#include "Profile.h"

// 配置持久化：把 Profile 存为 JSON 文件，放在程序目录下的 profiles/ 中。
class ProfileStore
{
public:
    explicit ProfileStore(const QString& baseDir);

    // 列出所有 .json 配置名（不含扩展名）
    std::vector<QString> listNames() const;

    bool load(const QString& name, Profile* out, QString* error = nullptr) const;
    bool save(const QString& name, const Profile& profile, QString* error = nullptr) const;
    bool remove(const QString& name, QString* error = nullptr) const;

    // 首次启动若无配置，写入默认配置
    void ensureDefault();

    QString pathFor(const QString& name) const;

private:
    QString m_dir;
};
