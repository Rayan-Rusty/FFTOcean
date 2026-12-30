#ifndef FFTOCEAN_OCEANSCENE_H
#define FFTOCEAN_OCEANSCENE_H
#include <memory>
#include <vector>

#include "BaseScene.h"
#include "BenchmarkRunner.h"
#include "BenchmarkStats.h"
#include "GpuTimer.h"
#include "raylib.h"
#include "Slider.h"

class Cascade;

class OceanScene : public BaseScene
{
public:

    OceanScene();
    ~OceanScene() override;

    //main
    void Run(float dt) override;
    void Initialize() override;
    void Update(float dt) override;
    void Draw() const override;


private:

    void InitSkyBox();
    void InitMesh();
    void InitComputeShaders();
    void InitSliders();


    //=========== Update ===========
    void HandleInput();
    void UpdateMenu(float dt);
    void UploadUniforms();
    void SimulateOcean();


    //=========== Draw ===========
    void BindOceanTextures() const;
    void DrawSun() const;
    void DrawHud() const;
    void DrawMenu() const;

    //=========== Benchmark ===========
    void StartBenchmark();
    void UpdateBenchmark(float dt);
    void ApplyConfig(const BenchmarkConfig& config);
    void PrintResult() const;


    void SetCascadeCount(int count);
    void SetWindSpeed(float speed);

    Vector3 SunDirection() const;

    std::vector<std::unique_ptr<Cascade>> m_Cascades;

    Shader m_SpectrumShader         { 0 };
    Shader m_TimeSpectrumShader     { 0 };
    Shader m_InverseFFT             { 0 };
    Shader m_AssembleCompute        { 0 };
    Shader m_OceanShader            { 0 };

    Camera3D m_Camera               { 0 };
    Model    m_Model                { 0 };

    int m_HeightScaleLoc            { -1 };
    int m_viewPosLoc                { -1 };
    int   m_debugLoc                { -1 };
    int   m_exposureLoc             { -1 };
    int   m_debugMode               {  0 };
    float m_exposure    = 1.0f;
    float m_SunAngle   = -80.0f;
    float m_sunElevation = 5.0f;

    float m_MeshSize                { 250.0f };
    float m_ElapsedTime             { 0.0f };
    float m_HeightScaleModel        { 1.0f };
    int   m_ActiveCascades          { 3};
    int m_Shot                      {-1};
    int m_UseDisp    { 1 };
    int m_UseNormals { 1 };
    struct Control {
        const char* uniform;
        float* target;
        Slider slider;
    };
    std::vector<Control> m_Pages[5];
    int  m_page = 0;
    bool m_menu = false;

    mutable GpuTimer m_Timer;
    BenchmarkStats m_Stats;
    BenchmarkRunner m_Runner;

};


#endif //FFTOCEAN_OCEANSCENE_H