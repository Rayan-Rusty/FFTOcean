#ifndef FFTOCEAN_GPUTIMER_H
#define FFTOCEAN_GPUTIMER_H
#include "external/glad.h"

enum class Stage { Spectrum, FFT, Assembly, Render, Count };

struct FrameSample {
    double ms[static_cast<int>(Stage::Count)] {};
};

class GpuTimer {
public:
    GpuTimer();
    ~GpuTimer();
    GpuTimer(const GpuTimer&) = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;

    void BeginFrame();
    void Mark(Stage stage);              // call AFTER the stage
    void EndFrame();
    bool TryGetSample(FrameSample& out);

private:
    static constexpr int kFrames = 4;
    static constexpr int kMaxMarks = 16;

    struct Frame {
        GLuint queries[kMaxMarks + 1] {};   // +1 for the start time
        Stage  stages[kMaxMarks] {};
        int    count = 0;
        bool   pending = false;
    };

    void Read(Frame& frame);

    Frame       m_frames[kFrames];
    int         m_current = 0;
    FrameSample m_sample;
    bool        m_hasSample = false;
};

#endif //FFTOCEAN_GPUTIMER_H