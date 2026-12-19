#ifndef FFTOCEAN_OCEANSCENE_H
#define FFTOCEAN_OCEANSCENE_H
#include "BaseScene.h"
#include "raylib.h"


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

    //=========== compute shader Spectra ===========
    void InitSpectra();
    void InitTimeSpectra();
    void InitInverseFFT();

    void UpdateTimeSpectra(float dt);
    void UpdateInverseFFT(float dt);


    //=========== compute shader Spectra ===========


private:

    //=========== variables in spectra ===========
    float m_WindSpeed                           { 10.0f };
    float m_Fetch                               { 10000.0f };
    Vector2 m_WindDir                           { -1.0f, 0.0f };
    float m_PatchSize                           { 250.0f };
    int   m_N                                   { m_Width };

    //=========== places of variables in memory ===========
    //int m_GroupNLoc                     {-1};
    //=========== places of variables in memory ===========

    //=========== Shader ===========
    Shader       m_SpectrumShader               { 0 };
    Shader       m_TimeSpectrumShader           { 0 };
    Shader       m_InverseFFT                   { 0 };
    //=========== Shader ===========
    Camera3D     m_Camera                       { 0 };
    unsigned int m_TextureId                    { 0 };
    unsigned int m_TextureTimeId                { 0 };
    unsigned int m_TextureFFtId                 { 0 };
    int          m_Width                        { 512 };
    int          m_Height                       { 512 };
    float m_ElapsedTime                         { 0.0f };
};


#endif //FFTOCEAN_OCEANSCENE_H