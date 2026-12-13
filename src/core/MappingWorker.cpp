#include "MappingWorker.h"

#include <algorithm>

#include "XInputSource.h"
#include "MappingEngine.h"
#include "OutputSimulator.h"

MappingWorker::MappingWorker(QObject* parent)
    : QObject(parent)
    , m_source(std::make_unique<XInputSource>())
    , m_engine(std::make_unique<MappingEngine>())
    , m_output(std::make_unique<OutputSimulator>())
    , m_profile(Profile::defaultProfile())
{
}

MappingWorker::~MappingWorker()
{
    // 析构发生在工作线程，确保释放所有按键，避免卡键
    if (m_output) m_output->releaseAll();
}

void MappingWorker::ensureTimer(int intervalMs)
{
    // 经队列在工作线程执行；定时器必须在此创建，保证线程亲和性正确
    if (!m_timer) {
        m_timer = std::make_unique<QTimer>(); // 无 parent，由 unique_ptr 独占，避免与 Qt 子对象重复析构
        m_timer->setTimerType(Qt::PreciseTimer);
        connect(m_timer.get(), &QTimer::timeout, this, &MappingWorker::tick);
    }
    if (!m_timer->isActive()) {
        m_timer->start(std::max(1, intervalMs));
    }
}

void MappingWorker::start(int intervalMs)
{
    m_running = true;
    m_monitorOnly = false;
    ensureTimer(intervalMs);
    emit runningChanged(true);
}

void MappingWorker::stop()
{
    m_running = false;
    m_monitorOnly = false;
    if (m_timer && m_timer->isActive()) {
        m_timer->stop();
    }
    m_output->releaseAll();
    m_engine->reset();
    emit runningChanged(false);
}

void MappingWorker::startMonitor(int intervalMs)
{
    // 录制绑定：让定时器轮询并上报 stateUpdated，但不映射、不输出、不改 running 状态
    m_monitorOnly = true;
    ensureTimer(intervalMs);
}

void MappingWorker::stopMonitor()
{
    m_monitorOnly = false;
    // 映射未运行时，监听是定时器的唯一持有者，需要一并停止并清理输出
    if (!m_running) {
        if (m_timer && m_timer->isActive()) {
            m_timer->stop();
        }
        m_output->releaseAll();
        m_engine->reset();
    }
}

void MappingWorker::applyProfile(const Profile& profile)
{
    m_output->releaseAll(); // 切换配置时先释放旧按键
    m_engine->reset();
    m_profile = profile;
}

void MappingWorker::setUserIndex(int index)
{
    m_source->setUserIndex(index);
    m_output->releaseAll();
}

void MappingWorker::setPaused(bool paused)
{
    if (paused) {
        m_output->releaseAll();
        m_engine->reset();
    }
}

void MappingWorker::tick()
{
    const InputState state = m_source->poll();

    if (!state.connected) {
        if (m_wasConnected) {
            m_output->releaseAll();
            m_engine->reset();
        }
        m_wasConnected = false;
        emit stateUpdated(state);
        return;
    }
    m_wasConnected = true;

    // 录制绑定的监听模式：只上报手柄状态，不映射、不输出按键
    if (!m_monitorOnly) {
        const DesiredState desired = m_engine->map(state, m_profile);
        m_output->apply(desired);
    }
    emit stateUpdated(state);
}
