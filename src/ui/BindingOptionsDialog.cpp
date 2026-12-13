#include "BindingOptionsDialog.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

BindingOptionsDialog::BindingOptionsDialog(const QString& bindingName,
                                           const Options& initial,
                                           QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("更多设置 - ") + bindingName);
    setModal(true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("绑定：") + bindingName, this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    m_hint = new QLabel(QStringLiteral("连发：按住手柄按钮时按间隔重复触发按键。"), this);
    m_hint->setWordWrap(true);
    m_hint->setObjectName(QStringLiteral("hintLabel"));
    root->addWidget(m_hint);

    auto* form = new QFormLayout();
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    m_turbo = new QCheckBox(QStringLiteral("启用连发"), this);
    m_turbo->setChecked(initial.turbo);
    form->addRow(QStringLiteral("模式"), m_turbo);

    m_interval = new QSpinBox(this);
    m_interval->setRange(20, 2000);
    m_interval->setSingleStep(10);
    m_interval->setSuffix(QStringLiteral(" ms"));
    m_interval->setValue(initial.intervalMs);
    m_interval->setEnabled(initial.turbo);
    form->addRow(QStringLiteral("间隔"), m_interval);

    connect(m_turbo, &QCheckBox::toggled, m_interval, &QSpinBox::setEnabled);
    root->addLayout(form);

    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* ok = new QPushButton(QStringLiteral("确定"), this);
    auto* cancel = new QPushButton(QStringLiteral("取消"), this);
    ok->setObjectName(QStringLiteral("primaryButton"));
    ok->setDefault(true);
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    root->addLayout(buttons);

    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

BindingOptionsDialog::Options BindingOptionsDialog::options() const
{
    Options o;
    o.turbo = m_turbo->isChecked();
    o.intervalMs = m_interval->value();
    return o;
}
