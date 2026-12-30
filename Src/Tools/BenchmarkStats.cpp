#include "BenchmarkStats.h"
#include <algorithm>

void BenchmarkStats::Reset() {
    for (double& sum : m_stageSum) sum = 0.0;
    m_gpuSum = m_frameSum = 0.0;
    m_gpuWorst = m_frameWorst = 0.0;
    m_count = 0;
}

void BenchmarkStats::Add(const FrameSample& s, double frameMs) {
    double gpu = 0.0;
    for (int i = 0; i < kStages; ++i) {
        m_stageSum[i] += s.ms[i];
        gpu += s.ms[i];
    }
    m_gpuSum += gpu;
    m_frameSum += frameMs;
    m_gpuWorst = std::max(m_gpuWorst, gpu);
    m_frameWorst = std::max(m_frameWorst, frameMs);
    ++m_count;
}
