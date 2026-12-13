#pragma once

#include <QDialog>

class QCheckBox;
class QSpinBox;
class QLabel;

// 单条绑定的"更多设置"：连发开关 + 连发间隔。
// 从表格隐藏这些列后，通过的此对话框编辑，数据仍存回 Binding。
class BindingOptionsDialog : public QDialog
{
    Q_OBJECT
public:
    struct Options {
        bool turbo = false;
        int intervalMs = 80;
    };

    explicit BindingOptionsDialog(const QString& bindingName,
                                  const Options& initial,
                                  QWidget* parent = nullptr);

    Options options() const;

private:
    QCheckBox* m_turbo = nullptr;
    QSpinBox* m_interval = nullptr;
    QLabel* m_hint = nullptr;
};
