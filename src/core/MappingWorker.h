#pragma once

#include <QObject>
#include <QThread>
#include <QTimer>
#include <memory>

#include "InputTypes.h"
#include "Profile.h"

class XInputSource;
class MappingEngine;
class OutputSimulator;

// 运行在独立 QThread 中的轮询控制器：采集 → 映射 → 输出。
class MappingWorker : public QObject
{
    Q_OBJECT
public:
    explicit MappingWorker(QObject* parent = nullptr);
    ~MappingWorker() override;

public slots:
    void start(int intervalMs = 8);   // 约 125Hz
    void stop();
    void startMonitor(int intervalMs = 8); // 仅轮询上报手柄状态，不映射/不输出（录制绑定时用）
    void stopMonitor();
    void applyProfile(const Profile& profile);
    void setUserIndex(int index);
    void setPaused(bool paused);

signals:
    void stateUpdated(const InputState& state);
    void runningChanged(bool running);

private slots:
    void tick();

private:
    void ensureTimer(int intervalMs);

    std::unique_ptr<XInputSource> m_source;
    std::unique_ptr<MappingEngine> m_engine;
    std::unique_ptr<OutputSimulator> m_output;
    std::unique_ptr<QTimer> m_timer;
    Profile m_profile;
    bool m_wasConnected = false;
    bool m_running = false;     // 映射是否处于运行状态
    bool m_monitorOnly = false; // true: 录制绑定期间只上报状态，不产生键鼠输出
};
