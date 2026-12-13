#include <QApplication>
#include <QIcon>

#include "core/InputTypes.h"
#include "core/Profile.h"
#include "ui/MainWindow.h"

namespace {

// 统一控件样式：QSS 集中管理配色/边距/圆角/交互态，避免散落在各控件。
const char* kStyleSheet = R"qss(
QWidget {
    font-family: "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI";
    font-size: 13px;
    color: #2b2b2b;
    background: #f7f8fa;
}
QGroupBox {
    background: #ffffff;
    border: 1px solid #dfe3e8;
    border-radius: 8px;
    margin-top: 8px;
    padding: 6px 8px 8px 8px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    top: 0px;
    padding: 0 6px;
    color: #3a3f47;
    font-weight: 600;
}
QLabel {
    background: transparent;
}
QPushButton {
    background: #ffffff;
    border: 1px solid #cfd4da;
    border-radius: 6px;
    padding: 5px 12px;
    min-height: 20px;
}
QPushButton:hover { background: #eef3f9; border-color: #9db8d6; }
QPushButton:pressed { background: #dfe9f4; }
QPushButton#startButton {
    background: #2f6fb5;
    color: #ffffff;
    border: 1px solid #2f6fb5;
    font-weight: 600;
    padding: 6px 18px;
}
QPushButton#startButton:hover { background: #3a7fc9; }
QPushButton#startButton:pressed { background: #286199; }
QPushButton#importButton { color: #2f6fb5; border-color: #9db8d6; }
QPushButton#moreButton, QPushButton#bindButton {
    text-align: left;
    padding: 4px 10px;
}
QComboBox, QSpinBox {
    background: #ffffff;
    border: 1px solid #cfd4da;
    border-radius: 6px;
    padding: 5px 8px;
    min-height: 22px;
    selection-background-color: #2f6fb5;
}
QSpinBox { padding-right: 26px; }              /* 给右侧上下箭头留空间 */
QComboBox:hover, QSpinBox:hover { border-color: #9db8d6; }
QComboBox:focus, QSpinBox:focus { border-color: #2f6fb5; }
/* 下拉箭头：加宽下拉区，箭头用 qrc 中的抗锯齿 chevron PNG。
   给 subcontrol 定义 hover/pressed 背景，恢复原生控件缺失的点击反馈。 */
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 26px;
    border: none;
}
QComboBox::drop-down:hover { background: #eef3f9; }
QComboBox::drop-down:pressed { background: #dfe9f4; }
QComboBox::down-arrow {
    image: url(:/icons/arrow_down.png);
    width: 16px; height: 10px;
}
/* SpinBox 上下箭头：保留默认 subcontrol 定位，放大按钮宽度、加点击反馈 */
QSpinBox::up-button, QSpinBox::down-button {
    width: 20px;
    border: none;
    background: transparent;
}
QSpinBox::up-button:hover, QSpinBox::down-button:hover { background: #eef3f9; }
QSpinBox::up-button:pressed, QSpinBox::down-button:pressed { background: #dfe9f4; }
QSpinBox::up-arrow {
    image: url(:/icons/arrow_up.png);
    width: 16px; height: 10px;
}
QSpinBox::down-arrow {
    image: url(:/icons/arrow_down.png);
    width: 16px; height: 10px;
}
QComboBox QAbstractItemView {
    border: 1px solid #cfd4da;
    border-radius: 6px;
    background: #ffffff;
    selection-background-color: #dce9f7;
    selection-color: #1f1f1f;
}
QCheckBox { spacing: 6px; background: transparent; }
QCheckBox::indicator {
    width: 15px; height: 15px;
    border: 1px solid #b9c0c8;
    border-radius: 4px;
    background: #ffffff;
}
QCheckBox::indicator:hover { border-color: #2f6fb5; }
QCheckBox::indicator:checked {
    background: #2f6fb5;
    border: 1px solid #2f6fb5;
}
QTableWidget {
    background: #ffffff;
    alternate-background-color: #f4f7fb;
    border: 1px solid #dfe3e8;
    border-radius: 6px;
    gridline-color: #eceff3;
    selection-background-color: #dce9f7;
    selection-color: #1f1f1f;
}
QHeaderView::section {
    background: #eef1f5;
    color: #3a3f47;
    font-weight: 600;
    border: none;
    border-bottom: 1px solid #d5dae0;
    padding: 6px 8px;
}
QHeaderView::section:first { border-top-left-radius: 6px; }
QHeaderView::section:last { border-top-right-radius: 6px; }
QTableWidget::item { padding: 3px 6px; border: none; }
QLabel#statusLabel {
    background: #eef1f5;
    border: 1px solid #dfe3e8;
    border-radius: 6px;
    padding: 6px 10px;
    color: #444a52;
}
QLabel#keyPressLabel {
    background: #eaf3fc;
    border: 1px solid #bcd6f0;
    border-radius: 6px;
    padding: 5px 12px;
    color: #2f6fb5;
    font-weight: 600;
    min-width: 170px;
}
QLabel#dialogTitle { font-size: 15px; font-weight: 600; color: #2b2b2b; }
QLabel#hintLabel { color: #6b7280; font-size: 12px; }
QPushButton#primaryButton {
    background: #2f6fb5;
    color: #ffffff;
    border: 1px solid #2f6fb5;
    font-weight: 600;
}
QPushButton#primaryButton:hover { background: #3a7fc9; }
/* 弹出对话框：加宽内容区避免文字挤成窄条，并统一按钮尺寸 */
QMessageBox, QInputDialog { min-width: 430px; }
QMessageBox QLabel, QInputDialog QLabel { min-width: 360px; }
QDialog QPushButton {
    min-width: 88px;
    min-height: 24px;
}
QDialogButtonBox QPushButton { padding: 6px 16px; }
)qss";

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("JoyToKey"));
    QApplication::setOrganizationName(QStringLiteral("JoyToKey"));
    // 全局窗口图标：标题栏、Alt+Tab、任务栏均取此图标（资源来自 icons.qrc）
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app.png")));
    app.setStyleSheet(QString::fromUtf8(kStyleSheet));

    // 注册跨线程信号槽所需的元类型（worker 线程 → UI 主线程）
    qRegisterMetaType<InputState>("InputState");
    qRegisterMetaType<Profile>("Profile");

    MainWindow window;
    window.showMaximized();   // 默认占满屏幕启动（保留标题栏/任务栏，托盘退出仍可用）

    return app.exec();
}
