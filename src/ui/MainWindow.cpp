#include "MainWindow.h"

#include <QApplication>
#include <QBrush>
#include <QCheckBox>
#include <QComboBox>
#include <QColor>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QMessageBox>
#include <QSpinBox>
#include <QSizePolicy>
#include <QStringList>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStyle>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>
#include <QMetaObject>

#include "core/MappingWorker.h"
#include "core/JoyToKeyImporter.h"
#include "CaptureDialog.h"
#include "BindingOptionsDialog.h"
#include "VkHelper.h"

namespace {

QString bindingLabel(const Binding& b)
{
    if (b.kind == BindingKind::Key) return VkHelper::name(b.key);
    if (b.kind == BindingKind::MouseButton) return VkHelper::mouseName(b.mouseButton);
    return QStringLiteral("—");
}

// 表格"绑定"列显示文本：连发时带一个标记，便于不展开"更多"也能识别
QString bindingDisplay(const Binding& b)
{
    QString text = bindingLabel(b);
    if (b.turbo) {
        text += QStringLiteral(" ⟳"); // U+27F3 循环箭头
    }
    return text;
}

void fillKindCombo(QComboBox* combo)
{
    combo->clear();
    combo->addItem(QStringLiteral("禁用"), static_cast<int>(BindingKind::None));
    combo->addItem(QStringLiteral("键盘按键"), static_cast<int>(BindingKind::Key));
    combo->addItem(QStringLiteral("鼠标按键"), static_cast<int>(BindingKind::MouseButton));
}

// Windows 任务栏在浅色主题下用深色剪影、深色主题下用白色剪影，保证任意主题都可辨。
// 读系统级 SystemUsesLightTheme 而非应用 palette：应用有固定 QSS 浅色背景，
// 用 palette 判断会恒为浅色，无法反映任务栏真实明暗。
QIcon trayIconForCurrentTheme()
{
#ifdef Q_OS_WIN
    QSettings settings(QStringLiteral(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
        QSettings::NativeFormat);
    const bool lightTaskbar = settings.value(QStringLiteral("SystemUsesLightTheme"), 1).toInt() != 0;
#else
    const bool lightTaskbar = true;
#endif
    // 三元必须放在 QStringLiteral 外：QStringLiteral 是编译期宏，参数只能是字符串字面量，
    // 传表达式会因 u"" 拼接展开而报 C2146。
    return QIcon(lightTaskbar ? QStringLiteral(":/icons/tray_light.png")
                              : QStringLiteral(":/icons/tray_dark.png"));
}

// 表格单元格里的 combo 若直接 setCellWidget，会被拉伸贴住行线（上下 0 间距）。
// 包一层带垂直内边距的容器，让选择框上下留白；combo 存入容器，取回时用 kindComboAt。
QWidget* makeComboCell(QTableWidget* table, QComboBox** outCombo)
{
    auto* host = new QWidget(table);
    auto* lay = new QVBoxLayout(host);
    lay->setContentsMargins(2, 4, 2, 4);   // 上下各 4px 留白
    lay->setSpacing(0);
    auto* combo = new QComboBox(host);
    // 垂直改为 Expanding：随容器（即行高）填满留白后的可用高度，
    // 否则 Fixed 策略下 combo 保持 sizeHint 高度，行高再大也会被压扁、文字裁切。
    combo->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    lay->addWidget(combo);
    *outCombo = combo;
    return host;
}

QComboBox* kindComboAt(QWidget* cell)
{
    return cell ? cell->findChild<QComboBox*>(Qt::FindDirectChildrenOnly) : nullptr;
}

// 表格显示顺序（按手柄物理布局分组：面键 → 十字盘 → 摇杆按下 → 肩键 → 功能键）。
// 数组下标=表格行号，值=GamepadButton 枚举索引。Profile.buttonBindings[] 与
// m_pressedButtons[] 仍按枚举索引存储，这样重排不影响已保存的配置与 JoyToKey 导入。
constexpr std::array<int, kButtonCount> kDisplayOrder = {
    static_cast<int>(GamepadButton::X),               // 面键：右上 X
    static_cast<int>(GamepadButton::Y),
    static_cast<int>(GamepadButton::B),
    static_cast<int>(GamepadButton::A),
    static_cast<int>(GamepadButton::DPadUp),          // 十字盘：上下左右
    static_cast<int>(GamepadButton::DPadDown),
    static_cast<int>(GamepadButton::DPadLeft),
    static_cast<int>(GamepadButton::DPadRight),
    static_cast<int>(GamepadButton::LeftThumb),       // 双摇杆按下
    static_cast<int>(GamepadButton::RightThumb),
    static_cast<int>(GamepadButton::LeftShoulder),    // 肩键
    static_cast<int>(GamepadButton::RightShoulder),
    static_cast<int>(GamepadButton::Back),            // 功能键
    static_cast<int>(GamepadButton::Start),
};

Binding bindingFromCapture(const CaptureDialog::Result& r)
{
    Binding b;
    if (!r.valid) return b;
    if (r.isMouse) {
        b.kind = BindingKind::MouseButton;
        b.mouseButton = r.mouseButton;
    } else {
        b.kind = BindingKind::Key;
        b.key = r.key;
    }
    return b;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_store(QApplication::applicationDirPath())
{
    m_store.ensureDefault();
    buildUi();
    populateProfileCombo();

    // 工作线程：worker 位于独立 QThread，通过队列信号通信
    m_thread = new QThread(this);
    m_worker = new MappingWorker(); // 无 parent，由 finished→deleteLater 管理
    m_worker->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &MappingWorker::stateUpdated, this, &MainWindow::onStateUpdated);
    connect(m_worker, &MappingWorker::runningChanged, this, &MainWindow::onRunningChanged);
    m_thread->start();

    // 载入选中的配置
    onProfileSelected(m_profileCombo->currentIndex());
}

MainWindow::~MainWindow()
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "stop", Qt::BlockingQueuedConnection);
    }
    if (m_thread) {
        m_thread->quit();
        m_thread->wait();
    }
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("JoyToKey - 手柄映射"));
    resize(720, 640);

    auto* root = new QWidget(this);
    setCentralWidget(root);
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(12);

    // 顶部：配置 + 控制区（QGroupBox 统一分组外观）
    auto* profileBox = new QGroupBox(QStringLiteral("配置"), root);
    auto* topLayout = new QHBoxLayout(profileBox);
    topLayout->setContentsMargins(12, 10, 12, 10);
    topLayout->setSpacing(8);
    topLayout->addWidget(new QLabel(QStringLiteral("当前配置:"), root));
    m_profileCombo = new QComboBox(root);
    topLayout->addWidget(m_profileCombo, 1);

    auto* saveButton = new QPushButton(QStringLiteral("保存"), root);
    auto* saveAsButton = new QPushButton(QStringLiteral("另存为"), root);
    auto* deleteButton = new QPushButton(QStringLiteral("删除"), root);
    auto* importButton = new QPushButton(QStringLiteral("导入 JoyToKey…"), root);
    importButton->setObjectName(QStringLiteral("importButton"));
    topLayout->addWidget(importButton);
    topLayout->addWidget(saveButton);
    topLayout->addWidget(saveAsButton);
    topLayout->addWidget(deleteButton);
    layout->addWidget(profileBox);

    auto* controlBox = new QGroupBox(QStringLiteral("运行"), root);
    auto* controlLayout = new QHBoxLayout(controlBox);
    controlLayout->setContentsMargins(12, 10, 12, 10);
    controlLayout->setSpacing(12);
    m_startButton = new QPushButton(QStringLiteral("启动映射"), root);
    m_startButton->setObjectName(QStringLiteral("startButton"));
    m_pauseCheck = new QCheckBox(QStringLiteral("暂停"), root);
    controlLayout->addWidget(m_startButton);
    controlLayout->addWidget(m_pauseCheck);
    controlLayout->addWidget(new QLabel(QStringLiteral("手柄索引:"), root));
    m_userIndexSpin = new QSpinBox(root);
    m_userIndexSpin->setRange(0, 3);
    controlLayout->addWidget(m_userIndexSpin);
    controlLayout->addStretch(1);
    m_keyPressLabel = new QLabel(QStringLiteral("按键: —"), root);
    m_keyPressLabel->setObjectName(QStringLiteral("keyPressLabel"));
    controlLayout->addWidget(m_keyPressLabel);
    layout->addWidget(controlBox);

    // 映射表：4 列，连发/间隔移入"更多…"对话框
    auto* tableBox = new QGroupBox(QStringLiteral("按键映射"), root);
    auto* tableBoxLayout = new QVBoxLayout(tableBox);
    tableBoxLayout->setContentsMargins(12, 10, 12, 10);
    tableBoxLayout->setSpacing(0);

    m_table = new QTableWidget(tableBox);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("手柄按钮"), QStringLiteral("动作类型"),
        QStringLiteral("绑定"), QStringLiteral("更多") });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_table->setColumnWidth(1, 132);   // 动作类型列加宽，容纳下拉框文字
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setRowCount(kButtonCount);
    for (int row = 0; row < kButtonCount; ++row) {
        const int buttonIndex = kDisplayOrder[row]; // 行号 → 真实按钮枚举索引
        m_table->setRowHeight(row, 46);   // 需在 combo 容器上下留白(各4px)之外留出完整显示高度
        m_table->setItem(row, 0, new QTableWidgetItem(buttonName(static_cast<GamepadButton>(buttonIndex))));

        QComboBox* kind = nullptr;
        QWidget* kindCell = makeComboCell(m_table, &kind);
        fillKindCombo(kind);
        kind->setProperty("buttonIndex", buttonIndex);
        m_table->setCellWidget(row, 1, kindCell);

        auto* bindButton = new QPushButton(QStringLiteral("—"), m_table);
        bindButton->setProperty("buttonIndex", buttonIndex);
        bindButton->setObjectName(QStringLiteral("bindButton"));
        m_table->setCellWidget(row, 2, bindButton);

        auto* moreButton = new QPushButton(QStringLiteral("⚙ "), m_table);
        moreButton->setProperty("buttonIndex", buttonIndex);
        moreButton->setObjectName(QStringLiteral("moreButton"));
        moreButton->setToolTip(QStringLiteral("设置连发与间隔"));
        m_table->setCellWidget(row, 3, moreButton);
    }
    tableBoxLayout->addWidget(m_table);
    layout->addWidget(tableBox, 1);

    // 扳机 + 右摇杆设置（统一样式）
    auto* advBox = new QGroupBox(QStringLiteral("扳机与摇杆"), root);
    auto* advLayout = new QVBoxLayout(advBox);
    advLayout->setContentsMargins(12, 10, 12, 10);
    advLayout->setSpacing(10);

    auto* trigLayout = new QHBoxLayout();
    trigLayout->setSpacing(8);
    m_leftTriggerKind = new QComboBox(root);
    fillKindCombo(m_leftTriggerKind);
    m_leftTriggerBind = new QPushButton(QStringLiteral("—"), root);
    m_rightTriggerKind = new QComboBox(root);
    fillKindCombo(m_rightTriggerKind);
    m_rightTriggerBind = new QPushButton(QStringLiteral("—"), root);

    trigLayout->addWidget(new QLabel(QStringLiteral("LT:"), root));
    trigLayout->addWidget(m_leftTriggerKind);
    trigLayout->addWidget(m_leftTriggerBind);
    trigLayout->addWidget(new QLabel(QStringLiteral("RT:"), root));
    trigLayout->addWidget(m_rightTriggerKind);
    trigLayout->addWidget(m_rightTriggerBind);
    trigLayout->addStretch(1);
    advLayout->addLayout(trigLayout);

    auto* stickLayout = new QHBoxLayout();
    stickLayout->setSpacing(8);
    stickLayout->addWidget(new QLabel(QStringLiteral("右摇杆模式:"), root));
    m_rightStickModeCombo = new QComboBox(root);
    m_rightStickModeCombo->addItem(QStringLiteral("控制鼠标"), static_cast<int>(RightStickMode::Mouse));
    m_rightStickModeCombo->addItem(QStringLiteral("方向按键"), static_cast<int>(RightStickMode::Keys));
    stickLayout->addWidget(m_rightStickModeCombo);
    stickLayout->addWidget(new QLabel(QStringLiteral("灵敏度:"), root));
    m_sensitivitySpin = new QSpinBox(root);
    m_sensitivitySpin->setRange(1, 100);
    stickLayout->addWidget(m_sensitivitySpin);
    stickLayout->addWidget(new QLabel(QStringLiteral("死区:"), root));
    m_deadzoneSpin = new QSpinBox(root);
    m_deadzoneSpin->setRange(0, 20000);
    stickLayout->addWidget(m_deadzoneSpin);
    stickLayout->addWidget(new QLabel(QStringLiteral("方向阈值:"), root));
    m_stickThresholdSpin = new QSpinBox(root);
    m_stickThresholdSpin->setRange(1000, 32767);
    m_stickThresholdSpin->setSingleStep(1000);
    stickLayout->addWidget(m_stickThresholdSpin);
    stickLayout->addWidget(new QLabel(QStringLiteral("扳机阈值:"), root));
    m_thresholdSpin = new QSpinBox(root);
    m_thresholdSpin->setRange(0, 255);
    stickLayout->addWidget(m_thresholdSpin);
    stickLayout->addStretch(1);
    advLayout->addLayout(stickLayout);

    // 摇杆方向绑定表：8 行（左右摇杆各上下左右），3 列 + 更多
    m_stickTable = new QTableWidget(advBox);
    m_stickTable->setColumnCount(4);
    m_stickTable->setHorizontalHeaderLabels({
        QStringLiteral("摇杆方向"), QStringLiteral("动作类型"),
        QStringLiteral("绑定"), QStringLiteral("更多") });
    m_stickTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_stickTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_stickTable->setColumnWidth(1, 132);   // 动作类型列加宽，与主表一致
    m_stickTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_stickTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_stickTable->verticalHeader()->setVisible(false);
    m_stickTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stickTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_stickTable->setAlternatingRowColors(true);
    m_stickTable->setRowCount(kStickDirectionCount);
    for (int row = 0; row < kStickDirectionCount; ++row) {
        m_stickTable->setRowHeight(row, 46);   // 与主表一致：combo(QSS min22+padding10+border2=34) + 容器留白8 需留余量，42 卡临界会裁字
        m_stickTable->setItem(row, 0, new QTableWidgetItem(
            stickDirectionName(static_cast<StickDirection>(row))));

        QComboBox* kind = nullptr;
        QWidget* kindCell = makeComboCell(m_stickTable, &kind);
        fillKindCombo(kind);
        kind->setProperty("stickIndex", row);
        m_stickTable->setCellWidget(row, 1, kindCell);

        auto* bindButton = new QPushButton(QStringLiteral("—"), m_stickTable);
        bindButton->setProperty("stickIndex", row);
        bindButton->setObjectName(QStringLiteral("bindButton"));
        m_stickTable->setCellWidget(row, 2, bindButton);

        auto* moreButton = new QPushButton(QStringLiteral("⚙ "), m_stickTable);
        moreButton->setProperty("stickIndex", row);
        moreButton->setObjectName(QStringLiteral("moreButton"));
        moreButton->setToolTip(QStringLiteral("设置连发与间隔"));
        m_stickTable->setCellWidget(row, 3, moreButton);
    }
    advLayout->addWidget(m_stickTable);
    layout->addWidget(advBox);

    // 状态栏
    m_statusLabel = new QLabel(QStringLiteral("状态: 未启动"), root);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_statusLabel->setContentsMargins(4, 2, 4, 2);
    layout->addWidget(m_statusLabel);

    // 信号连接
    connect(m_profileCombo, QOverload<int>::of(&QComboBox::activated),
            this, &MainWindow::onProfileSelected);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(saveAsButton, &QPushButton::clicked, this, &MainWindow::onSaveAs);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteProfile);
    connect(importButton, &QPushButton::clicked, this, &MainWindow::onImport);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartStop);
    connect(m_pauseCheck, &QCheckBox::toggled, this, &MainWindow::onPaused);
    connect(m_userIndexSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onUserIndexChanged);

    // 录制时的按钮高亮闪烁定时器（主线程）
    m_flashTimer = new QTimer(this);
    m_flashTimer->setInterval(280);
    connect(m_flashTimer, &QTimer::timeout, this, &MainWindow::onFlashTick);

    // 每行的动作类型变化 → 同步到配置
    for (int i = 0; i < kButtonCount; ++i) {
        auto* kind = kindComboAt(m_table->cellWidget(i, 1));
        connect(kind, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onCellChanged);
    }

    // 绑定按钮点击 → 录制
    for (int i = 0; i < kButtonCount; ++i) {
        auto* bindButton = qobject_cast<QPushButton*>(m_table->cellWidget(i, 2));
        connect(bindButton, &QPushButton::clicked, this, [this, i]() {
            // 进入录制：开启监听（只上报手柄状态，不输出按键），点亮当前行
            m_capturingRow = i;
            m_pressedButtons.fill(false);
            m_flashOn = false;
            m_keyPressLabel->setText(QStringLiteral("按键: 请按手柄按钮…"));
            if (m_worker) {
                QMetaObject::invokeMethod(m_worker, "startMonitor", Qt::QueuedConnection, Q_ARG(int, 8));
            }

            CaptureDialog dlg(this);
            if (dlg.exec() == QDialog::Accepted && dlg.result().valid) {
                Binding b = bindingFromCapture(dlg.result());
                // 保留该行原有的连发设置
                Binding old = bindingFromRow(i);
                b.turbo = old.turbo;
                b.turboIntervalMs = old.turboIntervalMs;
                applyBindingToRow(i, b);
                syncProfileFromUi();
            }

            // 退出录制：恢复映射输出（stopMonitor 内部按 running 状态决定是否停定时器）
            if (m_worker) {
                QMetaObject::invokeMethod(m_worker, "stopMonitor", Qt::QueuedConnection);
            }
            clearCaptureFeedback();
        });
    }

    // "更多"按钮点击 → 连发/间隔设置
    for (int i = 0; i < kButtonCount; ++i) {
        auto* moreButton = qobject_cast<QPushButton*>(m_table->cellWidget(i, 3));
        connect(moreButton, &QPushButton::clicked, this, [this, i]() {
            Binding b = bindingFromRow(i);
            BindingOptionsDialog::Options initial;
            initial.turbo = b.turbo;
            initial.intervalMs = b.turboIntervalMs;
            BindingOptionsDialog dlg(bindingLabel(b), initial, this);
            if (dlg.exec() == QDialog::Accepted) {
                const auto o = dlg.options();
                b.turbo = o.turbo;
                b.turboIntervalMs = o.intervalMs;
                applyBindingToRow(i, b);
                syncProfileFromUi();
            }
        });
    }

    connect(m_leftTriggerKind, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        syncProfileFromUi();
        m_leftTriggerBind->setText(bindingLabel(m_profile.leftTrigger));
    });
    connect(m_rightTriggerKind, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        syncProfileFromUi();
        m_rightTriggerBind->setText(bindingLabel(m_profile.rightTrigger));
    });
    connect(m_leftTriggerBind, &QPushButton::clicked, this, [this]() {
        CaptureDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted && dlg.result().valid) {
            m_profile.leftTrigger = bindingFromCapture(dlg.result());
            m_leftTriggerKind->setCurrentIndex(m_leftTriggerKind->findData(
                static_cast<int>(m_profile.leftTrigger.kind)));
            m_leftTriggerBind->setText(bindingLabel(m_profile.leftTrigger));
            syncProfileFromUi();
        }
    });
    connect(m_rightTriggerBind, &QPushButton::clicked, this, [this]() {
        CaptureDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted && dlg.result().valid) {
            m_profile.rightTrigger = bindingFromCapture(dlg.result());
            m_rightTriggerKind->setCurrentIndex(m_rightTriggerKind->findData(
                static_cast<int>(m_profile.rightTrigger.kind)));
            m_rightTriggerBind->setText(bindingLabel(m_profile.rightTrigger));
            syncProfileFromUi();
        }
    });
    connect(m_rightStickModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::syncProfileFromUi);
    connect(m_sensitivitySpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::syncProfileFromUi);
    connect(m_deadzoneSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::syncProfileFromUi);
    connect(m_stickThresholdSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::syncProfileFromUi);
    connect(m_thresholdSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::syncProfileFromUi);

    // 摇杆方向表：动作类型变化 → 同步配置
    for (int row = 0; row < kStickDirectionCount; ++row) {
        auto* kind = kindComboAt(m_stickTable->cellWidget(row, 1));
        connect(kind, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onCellChanged);
    }
    // 摇杆方向表：绑定按钮 → 录制（复用 CaptureDialog，不需手柄按钮高亮监听）
    for (int row = 0; row < kStickDirectionCount; ++row) {
        auto* bindButton = qobject_cast<QPushButton*>(m_stickTable->cellWidget(row, 2));
        connect(bindButton, &QPushButton::clicked, this, [this, row]() {
            CaptureDialog dlg(this);
            if (dlg.exec() == QDialog::Accepted && dlg.result().valid) {
                Binding b = bindingFromCapture(dlg.result());
                Binding old = stickBindingFromRow(row);
                b.turbo = old.turbo;
                b.turboIntervalMs = old.turboIntervalMs;
                applyStickBindingToRow(row, b);
                syncProfileFromUi();
            }
        });
    }
    // 摇杆方向表：更多 → 连发/间隔
    for (int row = 0; row < kStickDirectionCount; ++row) {
        auto* moreButton = qobject_cast<QPushButton*>(m_stickTable->cellWidget(row, 3));
        connect(moreButton, &QPushButton::clicked, this, [this, row]() {
            Binding b = stickBindingFromRow(row);
            BindingOptionsDialog::Options initial;
            initial.turbo = b.turbo;
            initial.intervalMs = b.turboIntervalMs;
            BindingOptionsDialog dlg(bindingLabel(b), initial, this);
            if (dlg.exec() == QDialog::Accepted) {
                const auto o = dlg.options();
                b.turbo = o.turbo;
                b.turboIntervalMs = o.intervalMs;
                applyStickBindingToRow(row, b);
                syncProfileFromUi();
            }
        });
    }

    // 托盘（按系统主题选择深/浅剪影，替换原来的系统默认电脑图标）
    m_tray = new QSystemTrayIcon(trayIconForCurrentTheme(), this);
    auto* trayMenu = new QMenu(this);
    trayMenu->addAction(QStringLiteral("显示/隐藏"), this, [this]() {
        setVisible(!isVisible());
    });
    trayMenu->addAction(QStringLiteral("退出"), qApp, &QApplication::quit);
    m_tray->setContextMenu(trayMenu);
    m_tray->setToolTip(QStringLiteral("JoyToKey"));
    m_tray->show();
    connect(m_tray, &QSystemTrayIcon::activated, this, &MainWindow::onTrayActivated);
}

void MainWindow::populateProfileCombo()
{
    m_syncingUi = true;
    m_profileCombo->clear();
    const auto names = m_store.listNames();
    for (const QString& n : names) {
        m_profileCombo->addItem(n);
    }
    if (m_profileCombo->count() == 0) {
        m_profileCombo->addItem(QStringLiteral("Default"));
    }
    // 另存为到 profiles/ 之外的完整路径时，把当前配置补进下拉框，避免切换后丢失
    if (!m_currentProfileName.isEmpty() && m_profileCombo->findText(m_currentProfileName) < 0) {
        m_profileCombo->addItem(m_currentProfileName);
    }
    const int idx = m_profileCombo->findText(m_currentProfileName);
    m_profileCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_syncingUi = false;
}

void MainWindow::onProfileSelected(int index)
{
    if (index < 0 || m_syncingUi) return;
    const QString name = m_profileCombo->itemText(index);
    QString error;
    if (!m_store.load(name, &m_profile, &error)) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), error);
        return;
    }
    m_currentProfileName = name;
    refreshTableFromProfile();

    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "applyProfile", Qt::QueuedConnection,
                                  Q_ARG(Profile, m_profile));
    }
}

Binding MainWindow::bindingFromRow(int row) const
{
    Binding b;
    auto* kind = kindComboAt(m_table->cellWidget(row, 1));
    auto* bindButton = qobject_cast<QPushButton*>(m_table->cellWidget(row, 2));
    if (!kind || !bindButton) return b;

    b.kind = static_cast<BindingKind>(kind->currentData().toInt());
    b.key = bindButton->property("bindingKey").toInt();
    b.mouseButton = bindButton->property("bindingMouse").toInt();
    b.turbo = bindButton->property("bindingTurbo").toBool();
    b.turboIntervalMs = bindButton->property("bindingInterval").toInt();
    if (b.kind == BindingKind::None) b.turbo = false;
    return b;
}

void MainWindow::applyBindingToRow(int row, const Binding& binding)
{
    auto* kind = kindComboAt(m_table->cellWidget(row, 1));
    auto* bindButton = qobject_cast<QPushButton*>(m_table->cellWidget(row, 2));
    if (!kind || !bindButton) return;

    const int idx = kind->findData(static_cast<int>(binding.kind));
    if (idx >= 0) {
        // 程序化切换类型时不触发 onCellChanged→syncProfileFromUi：
        // 此刻 bindButton 的 property 尚未更新，提前同步会读到旧绑定。
        const QSignalBlocker blocker(kind);
        kind->setCurrentIndex(idx);
    }

    bindButton->setText(bindingDisplay(binding));
    bindButton->setProperty("bindingKey", binding.key);
    bindButton->setProperty("bindingMouse", binding.mouseButton);
    bindButton->setProperty("bindingKind", static_cast<int>(binding.kind));
    bindButton->setProperty("bindingTurbo", binding.turbo);
    bindButton->setProperty("bindingInterval", binding.turboIntervalMs);
}

Binding MainWindow::stickBindingFromRow(int row) const
{
    Binding b;
    if (!m_stickTable) return b;
    auto* kind = kindComboAt(m_stickTable->cellWidget(row, 1));
    auto* bindButton = qobject_cast<QPushButton*>(m_stickTable->cellWidget(row, 2));
    if (!kind || !bindButton) return b;

    b.kind = static_cast<BindingKind>(kind->currentData().toInt());
    b.key = bindButton->property("bindingKey").toInt();
    b.mouseButton = bindButton->property("bindingMouse").toInt();
    b.turbo = bindButton->property("bindingTurbo").toBool();
    b.turboIntervalMs = bindButton->property("bindingInterval").toInt();
    if (b.kind == BindingKind::None) b.turbo = false;
    return b;
}

void MainWindow::applyStickBindingToRow(int row, const Binding& binding)
{
    if (!m_stickTable) return;
    auto* kind = kindComboAt(m_stickTable->cellWidget(row, 1));
    auto* bindButton = qobject_cast<QPushButton*>(m_stickTable->cellWidget(row, 2));
    if (!kind || !bindButton) return;

    const int idx = kind->findData(static_cast<int>(binding.kind));
    if (idx >= 0) {
        const QSignalBlocker blocker(kind);
        kind->setCurrentIndex(idx);
    }
    bindButton->setText(bindingDisplay(binding));
    bindButton->setProperty("bindingKey", binding.key);
    bindButton->setProperty("bindingMouse", binding.mouseButton);
    bindButton->setProperty("bindingKind", static_cast<int>(binding.kind));
    bindButton->setProperty("bindingTurbo", binding.turbo);
    bindButton->setProperty("bindingInterval", binding.turboIntervalMs);
}

void MainWindow::refreshTableFromProfile()
{
    m_syncingUi = true;
    for (int row = 0; row < kButtonCount; ++row) {
        applyBindingToRow(row, m_profile.buttonBindings[kDisplayOrder[row]]);
    }
    refreshStickTableFromProfile();

    m_leftTriggerKind->setCurrentIndex(m_leftTriggerKind->findData(
        static_cast<int>(m_profile.leftTrigger.kind)));
    m_leftTriggerBind->setText(bindingLabel(m_profile.leftTrigger));
    m_rightTriggerKind->setCurrentIndex(m_rightTriggerKind->findData(
        static_cast<int>(m_profile.rightTrigger.kind)));
    m_rightTriggerBind->setText(bindingLabel(m_profile.rightTrigger));

    const int modeIndex = m_rightStickModeCombo->findData(static_cast<int>(m_profile.rightStickMode));
    if (modeIndex >= 0) m_rightStickModeCombo->setCurrentIndex(modeIndex);
    m_sensitivitySpin->setValue(m_profile.mouseSensitivity);
    m_deadzoneSpin->setValue(m_profile.deadzone);
    m_stickThresholdSpin->setValue(m_profile.stickThreshold);
    m_thresholdSpin->setValue(m_profile.triggerThreshold);
    m_syncingUi = false;
}

void MainWindow::refreshStickTableFromProfile()
{
    if (!m_stickTable) return;
    for (int row = 0; row < kStickDirectionCount; ++row) {
        applyStickBindingToRow(row, m_profile.stickBindings[row]);
    }
}

void MainWindow::syncProfileFromUi()
{
    if (m_syncingUi) return;
    for (int row = 0; row < kButtonCount; ++row) {
        m_profile.buttonBindings[kDisplayOrder[row]] = bindingFromRow(row);
    }
    syncStickProfileFromUi();

    m_profile.leftTrigger.kind = static_cast<BindingKind>(m_leftTriggerKind->currentData().toInt());
    m_profile.rightTrigger.kind = static_cast<BindingKind>(m_rightTriggerKind->currentData().toInt());
    m_profile.rightStickMode = static_cast<RightStickMode>(m_rightStickModeCombo->currentData().toInt());
    m_profile.rightStickAsMouse = m_profile.rightStickMode == RightStickMode::Mouse;
    m_profile.mouseSensitivity = m_sensitivitySpin->value();
    m_profile.deadzone = m_deadzoneSpin->value();
    m_profile.stickThreshold = m_stickThresholdSpin->value();
    m_profile.triggerThreshold = m_thresholdSpin->value();

    if (m_running && m_worker) {
        QMetaObject::invokeMethod(m_worker, "applyProfile", Qt::QueuedConnection,
                                  Q_ARG(Profile, m_profile));
    }
}

void MainWindow::syncStickProfileFromUi()
{
    if (!m_stickTable) return;
    for (int row = 0; row < kStickDirectionCount; ++row) {
        m_profile.stickBindings[row] = stickBindingFromRow(row);
    }
}

void MainWindow::onStartStop()
{
    if (!m_worker) return;

    if (!m_running) {
        syncProfileFromUi();
        QMetaObject::invokeMethod(m_worker, "applyProfile", Qt::QueuedConnection,
                                  Q_ARG(Profile, m_profile));
        QMetaObject::invokeMethod(m_worker, "start", Qt::QueuedConnection,
                                  Q_ARG(int, 8));
    } else {
        QMetaObject::invokeMethod(m_worker, "stop", Qt::QueuedConnection);
    }
}

void MainWindow::onRunningChanged(bool running)
{
    m_running = running;
    m_startButton->setText(running ? QStringLiteral("停止映射") : QStringLiteral("启动映射"));
    if (!running) {
        m_statusLabel->setText(QStringLiteral("状态: 已停止"));
        // 停止后 worker 不再上报，清掉可能残留的高亮底色（录制期间点不到停止，不会冲突）
        if (m_flashTimer) m_flashTimer->stop();
        m_pressedButtons.fill(false);
        clearFlashHighlight();
        m_keyPressLabel->setText(QStringLiteral("按键: —"));
    }
}

void MainWindow::onStateUpdated(const InputState& state)
{
    // 采集按钮实时状态并驱动高亮闪烁——运行映射与录制绑定两种模式共用。
    // 之前只在录制分支里更新，导致运行模式下按手柄状态栏包号在动但表格无高亮。
    bool anyPressed = false;
    if (state.connected) {
        for (int i = 0; i < kButtonCount; ++i) {
            const bool down = state.buttons[i];
            m_pressedButtons[i] = down;
            if (down) anyPressed = true;
        }
    } else {
        m_pressedButtons.fill(false);
    }

    if (anyPressed) {
        if (m_flashTimer && !m_flashTimer->isActive()) {
            m_flashOn = true;
            m_flashTimer->start();
        }
    } else if (m_flashTimer && m_flashTimer->isActive()) {
        m_flashTimer->stop();
        clearFlashHighlight(); // 松开最后一枚按钮后清掉残留底色
    }

    // 录制绑定中：运行区显示"正在按键"，文案与映射是否运行无关
    if (m_capturingRow >= 0) {
        if (!state.connected) {
            m_keyPressLabel->setText(QStringLiteral("按键: 未检测到手柄"));
        } else if (anyPressed) {
            m_keyPressLabel->setText(QStringLiteral("按键: %1").arg(pressedButtonNames()));
        } else {
            m_keyPressLabel->setText(QStringLiteral("按键: 请按手柄按钮…"));
        }
        return;
    }

    if (!m_running) return;
    if (!state.connected) {
        m_statusLabel->setText(QStringLiteral("状态: 运行中 · 未检测到手柄（索引 %1）")
                                   .arg(m_userIndexSpin->value()));
        m_keyPressLabel->setText(QStringLiteral("按键: —"));
        return;
    }
    int pressed = 0;
    for (bool b : state.buttons) if (b) ++pressed;
    m_statusLabel->setText(QStringLiteral("状态: 运行中 · 手柄已连接 · 按下按钮 %1 · 包号 %2")
                               .arg(pressed).arg(state.packetNumber));
    // 运行模式也实时显示当前按下的按钮名
    m_keyPressLabel->setText(anyPressed
                                 ? QStringLiteral("按键: %1").arg(pressedButtonNames())
                                 : QStringLiteral("按键: —"));
}

QString MainWindow::pressedButtonNames() const
{
    QStringList names;
    for (int i = 0; i < kButtonCount; ++i) {
        if (m_pressedButtons[i]) names << buttonName(static_cast<GamepadButton>(i));
    }
    return names.join(QStringLiteral(" + "));
}

void MainWindow::clearFlashHighlight()
{
    if (!m_table) return;
    for (int i = 0; i < kButtonCount; ++i) {
        QTableWidgetItem* item = m_table->item(i, 0);
        if (!item) continue;
        item->setBackground(QBrush());
        item->setForeground(QBrush());
    }
}

void MainWindow::onSave()
{
    syncProfileFromUi();
    QString error;
    if (!m_store.save(m_currentProfileName, m_profile, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }
    m_statusLabel->setText(QStringLiteral("已保存配置: %1").arg(m_currentProfileName));
}

void MainWindow::onSaveAs()
{
    syncProfileFromUi();
    // 允许选择完整保存路径；默认落在当前配置所在位置
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("另存为"),
        m_store.pathFor(m_currentProfileName),
        QStringLiteral("JoyToKey 配置 (*.json);;所有文件 (*.*)"));
    if (path.isEmpty()) return;

    QString error;
    if (!m_store.save(path, m_profile, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }
    m_currentProfileName = path;
    populateProfileCombo();
    m_statusLabel->setText(QStringLiteral("已另存为: %1").arg(path));
}

void MainWindow::onDeleteProfile()
{
    const QString name = m_currentProfileName;
    const auto ret = QMessageBox::question(
        this, QStringLiteral("删除配置"),
        QStringLiteral("确定删除配置 \"%1\"？").arg(name));
    if (ret != QMessageBox::Yes) return;

    QString error;
    if (!m_store.remove(name, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }
    populateProfileCombo();
    onProfileSelected(m_profileCombo->currentIndex());
}

void MainWindow::onImport()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入 JoyToKey 配置"),
        QString(), QStringLiteral("JoyToKey 配置 (*.cfg);;所有文件 (*.*)"));
    if (path.isEmpty()) return;

    // 列出可选的 [Joystick N] 段
    QVector<JoyToKeyImporter::Section> sections;
    QString error;
    if (!JoyToKeyImporter::listSections(path, &sections, &error)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), error);
        return;
    }
    if (sections.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("导入失败"),
                             QStringLiteral("未在文件中找到 [Joystick N] 配置段。"));
        return;
    }

    QString chosen = sections.first().name;
    if (sections.size() > 1) {
        QStringList items;
        for (const auto& s : sections) {
            items << QStringLiteral("%1（%2 项）").arg(s.name).arg(s.bindingCount);
        }
        bool ok = false;
        const QString picked = QInputDialog::getItem(
            this, QStringLiteral("选择手柄"),
            QStringLiteral("该配置包含多个手柄，请选择要导入的手柄段："),
            items, 0, false, &ok);
        if (!ok || picked.isEmpty()) return;
        for (const auto& s : sections) {
            if (picked.startsWith(s.name)) { chosen = s.name; break; }
        }
    }

    // 以当前配置为基底导入（保留鼠标/摇杆等非绑定设置）
    Profile imported = m_profile;
    int importedCount = 0;
    int skippedCount = 0;
    if (!JoyToKeyImporter::importSection(path, chosen, &imported,
                                         &importedCount, &skippedCount, &error)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), error);
        return;
    }

    // 用文件名作为新配置名保存，便于追溯与撤销（不覆盖当前配置）
    const QString cfgName = QFileInfo(path).completeBaseName();
    QString name = cfgName.isEmpty() ? QStringLiteral("Imported") : cfgName;
    QString unique = name;
    int suffix = 2;
    while (m_store.pathFor(unique).length() > 0 && QFileInfo(m_store.pathFor(unique)).exists()) {
        unique = QStringLiteral("%1 (%2)").arg(name).arg(suffix++);
    }
    name = unique;

    if (!m_store.save(name, imported, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }

    m_currentProfileName = name;
    m_profile = imported;
    populateProfileCombo();
    refreshTableFromProfile();

    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "applyProfile", Qt::QueuedConnection,
                                  Q_ARG(Profile, m_profile));
    }

    m_statusLabel->setText(
        QStringLiteral("已从 %1 导入 %2 项绑定（跳过 %3 项），保存为配置 \"%4\"")
            .arg(chosen).arg(importedCount).arg(skippedCount).arg(name));
}

void MainWindow::onUserIndexChanged(int index)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "setUserIndex", Qt::QueuedConnection, Q_ARG(int, index));
    }
}

void MainWindow::onCellChanged()
{
    syncProfileFromUi();
}

void MainWindow::onFlashTick()
{
    if (!m_table) return;
    m_flashOn = !m_flashOn;

    // 高亮所有"正被按下"的手柄按钮单元格（第 0 列）。行号经 kDisplayOrder
    // 映射到真实枚举索引，m_pressedButtons 始终按枚举索引存储，不受显示重排影响。
    for (int row = 0; row < kButtonCount; ++row) {
        QTableWidgetItem* item = m_table->item(row, 0);
        if (!item) continue;
        const int buttonIndex = kDisplayOrder[row];
        if (m_pressedButtons[buttonIndex] && m_flashOn) {
            item->setBackground(QBrush(QColor(0x2f, 0x6f, 0xb5)));
            item->setForeground(QBrush(QColor(0xff, 0xff, 0xff)));
        } else {
            item->setBackground(QBrush());
            item->setForeground(QBrush());
        }
    }
}

void MainWindow::clearCaptureFeedback()
{
    m_capturingRow = -1;
    m_pressedButtons.fill(false);
    m_flashOn = false;
    if (m_flashTimer) m_flashTimer->stop();
    m_keyPressLabel->setText(QStringLiteral("按键: —"));
    clearFlashHighlight();
}

void MainWindow::onPaused(bool paused)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "setPaused", Qt::QueuedConnection, Q_ARG(bool, paused));
    }
}

void MainWindow::onTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick) {
        setVisible(!isVisible());
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_tray && m_tray->isVisible()) {
        hide();
        event->ignore();
        m_tray->showMessage(QStringLiteral("JoyToKey"),
                            QStringLiteral("程序已最小化到托盘，右键可退出。"));
    } else {
        event->accept();
    }
}
