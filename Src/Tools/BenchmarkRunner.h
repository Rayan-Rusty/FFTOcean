#ifndef FFTOCEAN_BECNHMARKRUNNER_H
#define FFTOCEAN_BECNHMARKRUNNER_H
#include <vector>

struct BenchmarkConfig { int cascades; float wind; bool displacement, normals; };

class BenchmarkRunner {
public:

    enum class EventBench { None, Started, Finished };

    void Start(std::vector<BenchmarkConfig> configs);

    EventBench Update(float dt);

    bool  Running()   const { return m_running; }
    void Stop();
    int  Run()   const { return m_index + 1; }
    int  Total() const { return static_cast<int>(m_configs.size()); }
    bool  Measuring() const { return m_running && !m_next && m_time >= 5.0f; }
    float Time()      const { return m_time; }
    const BenchmarkConfig& Config() const { return m_configs[m_index]; }

private:
    std::vector<BenchmarkConfig> m_configs;
    int   m_index = -1;
    float m_time = 0.0f;
    bool  m_running = false;
    bool m_next = false;
};

#endif //FFTOCEAN_BECNHMARKRUNNER_H