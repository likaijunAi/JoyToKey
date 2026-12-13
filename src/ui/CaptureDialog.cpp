#include "CaptureDialog.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>

CaptureDialog::CaptureDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("录制按键"));
    setModal(true);
    setFixedSize(320, 140);

    auto* layout = new QVBoxLayout(this);
    auto* label = new QLabel(QStringLiteral("请按下要绑定的键盘按键或鼠标按键…\n（按 Esc 取消）"), this);
    label->setAlignment(Qt::AlignCenter);
    auto* cancelButton = new QPushButton(QStringLiteral("取消"), this);
    cancelButton->setObjectName(QStringLiteral("cancelButton"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    layout->addWidget(label);
    layout->addWidget(cancelButton);
}

CaptureDialog::Result CaptureDialog::result() const
{
    return m_result;
}

void CaptureDialog::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        QDialog::keyPressEvent(event);
        return;
    }

    m_result.valid = true;
    m_result.isMouse = false;
    m_result.key = static_cast<int>(event->nativeVirtualKey());
    accept();
}

void CaptureDialog::mousePressEvent(QMouseEvent* event)
{
    // 点在“取消”按钮上时不捕获
    if (childAt(event->pos()) && childAt(event->pos())->objectName() == QStringLiteral("cancelButton")) {
        QDialog::mousePressEvent(event);
        return;
    }

    m_result.valid = true;
    m_result.isMouse = true;
    switch (event->button()) {
    case Qt::LeftButton: m_result.mouseButton = 0; break;
    case Qt::RightButton: m_result.mouseButton = 1; break;
    case Qt::MiddleButton: m_result.mouseButton = 2; break;
    default:
        QDialog::mousePressEvent(event);
        return;
    }
    accept();
}
