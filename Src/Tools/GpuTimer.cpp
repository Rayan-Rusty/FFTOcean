#include "GpuTimer.h"

GpuTimer::GpuTimer() {
    for (Frame& f : m_frames) glGenQueries(kMaxMarks + 1, f.queries);
}

GpuTimer::~GpuTimer() {
    for (Frame& f : m_frames) glDeleteQueries(kMaxMarks + 1, f.queries);
}

void GpuTimer::BeginFrame() {
    Frame& f = m_frames[m_current];
    if (f.pending) Read(f);               // 4 frames old so normally ready
    f.count = 0;
    glQueryCounter(f.queries[0], GL_TIMESTAMP);
}

void GpuTimer::Mark(Stage stage) {
    Frame& f = m_frames[m_current];
    if (f.count >= kMaxMarks) return;
    f.stages[f.count] = stage;
    glQueryCounter(f.queries[++f.count], GL_TIMESTAMP);
}

void GpuTimer::EndFrame() {
    m_frames[m_current].pending = true;
    m_current = (m_current + 1) % kFrames;
}

void GpuTimer::Read(Frame& f) {
    m_sample = {};
    GLuint64 previous = 0, now = 0;
    glGetQueryObjectui64v(f.queries[0], GL_QUERY_RESULT, &previous);

    for (int i = 0; i < f.count; ++i) {
        glGetQueryObjectui64v(f.queries[i + 1], GL_QUERY_RESULT, &now);
        m_sample.ms[static_cast<int>(f.stages[i])] += (now - previous) / 1.0e6;
        previous = now;
    }
    f.pending = false;
    m_hasSample = true;
}

bool GpuTimer::TryGetSample(FrameSample& out) {
    if (!m_hasSample) return false;
    out = m_sample;
    m_hasSample = false;
    return true;
}