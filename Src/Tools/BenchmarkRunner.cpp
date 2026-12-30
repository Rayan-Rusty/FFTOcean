#include "BenchmarkRunner.h"

void BenchmarkRunner::Start(std::vector<BenchmarkConfig> configs){
    m_configs = std::move(configs);
    m_index = -1;
    m_running = m_next = true;
}

BenchmarkRunner::EventBench BenchmarkRunner::Update(float dt) {
    if (!m_running) return EventBench::None;
    if (m_next) {
        m_next = false;
        m_time = 0.0f;
        if (++m_index == static_cast<int>(m_configs.size())) {
            m_running = false;
            return EventBench::None;
        }
        return EventBench::Started;
    }
    m_time += dt;
    if (m_time < 35.0f) return EventBench::None;
    m_next = true;
    return EventBench::Finished;
}

void BenchmarkRunner::Stop() {
    m_running = false;
    m_next = false;
}
