#pragma once

#include <QMainWindow>
#include <QCloseEvent>
#include <QSystemTrayIcon>
#include <QTimer>
#include <array>
#include <memory>
#include <vector>

#include "core/InputTypes.h"
#include "core/Profile.h"
#include "core/ProfileStore.h"

class QTableWidget;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;
class QLabel;
class QThread;
class MappingWorker;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onStartStop();
    void onRunningChanged(bool running);
    void onStateUpdated(const InputState& state);
    void onProfileSelected(int index);
    void onSave();
    void onSaveAs();
    void onDeleteProfile();
    void onImport();
    void onUserIndexChanged(int index);
    void onCellChanged();
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void onPaused(bool paused);
    void onFlashTick();

private:
    void buildUi();
    void populateProfileCombo();
    void refreshTableFromProfile();
    void syncProfileFromUi();
    Binding bindingFromRow(int row) const;
    void applyBindingToRow(int row, const Binding& binding);
    Binding stickBindingFromRow(int row) const;          // 摇杆方向表指定行
    void applyStickBindingToRow(int row, const Binding& binding);
    void refreshStickTableFromProfile();
    void syncStickProfileFromUi();
    QString pressedButtonNames() const;   // 当前按下按钮的名称列表，供"正在按键"显示
    void clearFlashHighlight();           // 清除表格第 0 列的闪动底色
    void clearCaptureFeedback();

    ProfileStore m_store;
    Profile m_profile;
    QString m_currentProfileName;

    QThread* m_thread = nullptr;
    MappingWorker* m_worker = nullptr;

    QTableWidget* m_table = nullptr;
    QComboBox* m_profileCombo = nullptr;
    QSpinBox* m_userIndexSpin = nullptr;
    QSpinBox* m_sensitivitySpin = nullptr;
    QSpinBox* m_deadzoneSpin = nullptr;
    QSpinBox* m_thresholdSpin = nullptr;
    QSpinBox* m_stickThresholdSpin = nullptr;       // 摇杆方向判定阈值
    QComboBox* m_rightStickModeCombo = nullptr;     // 右摇杆 鼠标/按键 模式
    QTableWidget* m_stickTable = nullptr;           // 摇杆方向绑定表（8 行）
    QComboBox* m_leftTriggerKind = nullptr;
    QPushButton* m_leftTriggerBind = nullptr;
    QComboBox* m_rightTriggerKind = nullptr;
    QPushButton* m_rightTriggerBind = nullptr;
    QCheckBox* m_pauseCheck = nullptr;
    QPushButton* m_startButton = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_keyPressLabel = nullptr; // 运行区实时显示"正在按键"
    QSystemTrayIcon* m_tray = nullptr;

    QTimer* m_flashTimer = nullptr;   // 按钮高亮闪烁（运行 / 录制共用）
    bool m_flashOn = false;
    int m_capturingRow = -1;          // 正在录制的行，-1 表示未录制
    std::array<bool, kButtonCount> m_pressedButtons{}; // 各按钮实时按下状态

    bool m_running = false;
    bool m_syncingUi = false;
};
