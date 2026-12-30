#ifndef FFTOCEAN_BECHMARK_H
#define FFTOCEAN_BECHMARK_H
#include "GpuTimer.h"


class BenchmarkStats {
public:

    void Reset();
    void Add(const FrameSample& s, double frameMs);


    double Average(Stage s) const { return Mean(m_stageSum[static_cast<int>(s)]); }
    double AverageGpu()     const { return Mean(m_gpuSum); }
    double AverageFrame()   const { return Mean(m_frameSum); }
    double WorstGpu()       const { return m_gpuWorst; }
    double WorstFrame()     const { return m_frameWorst; }

private:
    static constexpr int kStages = static_cast<int>(Stage::Count);
    double Mean(double sum) const { return m_count ? sum / m_count : 0.0; }

    double m_stageSum[kStages] {};
    double m_gpuSum = 0, m_frameSum = 0, m_gpuWorst = 0, m_frameWorst = 0;
    int    m_count = 0;
};


#endif //FFTOCEAN_BECHMARK_H