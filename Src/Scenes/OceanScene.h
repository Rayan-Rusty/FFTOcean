#ifndef FFTOCEAN_OCEANSCENE_H
#define FFTOCEAN_OCEANSCENE_H
#include <memory>
#include <vector>

#include "BaseScene.h"
#include "raylib.h"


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


    void InitMesh();
    void InitComputeShaders();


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

    float m_MeshSize                { 250.0f };
    float m_ElapsedTime             { 0.0f };
    float m_HeightScaleModel        { 1.0f };

};


#endif //FFTOCEAN_OCEANSCENE_H