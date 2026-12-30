#ifndef FFTOCEAN_CASCADE_H
#define FFTOCEAN_CASCADE_H
#include "raylib.h"


class Cascade {
public:
    Cascade(float patchSize , unsigned int seed , float cutoffLow, float cutoffhigh,Vector2 windDir, unsigned int spectrumProgram);
    ~Cascade();

    void InitSpectra(unsigned int program);
    void UpdateTimeSpectra(float time, unsigned int program, bool disp, bool normals);
    void UpdateAssembleCompute(unsigned int program, bool normals);
    void RunInverseFFT(unsigned int program, bool disp, bool normals);


    unsigned int GetHeightId()  const { return m_TextureTimeId; }
    unsigned int GetDispId()    const { return m_TextureDispId; }
    unsigned int GetSlopeId()   const { return m_TextureSlopeId; }
    unsigned int GetJacId()     const { return m_TextureJAcId; }
    unsigned int GetFoamId()    const { return m_TextureFoamId; }
    float        GetPatchSize() const { return m_PatchSize; }

    void GenerateSpectrum(unsigned int program);

    float* WindSpeed() { return &m_WindSpeed; }
    float* Fetch()     { return &m_Fetch; }
    float* WindAngle() { return &m_WindAngle; }
    float* PatchSize() { return &m_PatchSize; }
    float* Lambda()    { return &m_Lambda; }

    float*        FoamDecay() { return &m_FoamDecay; }
    float*        FoamBias()  { return &m_FoamBias; }
    float*        FoamThreshold()  { return &m_FoamThreshold; }
    float*        FoamAdd() { return &m_FoamAdd; }

    void SetCutOffs(float low , float high);


private:

    //=========== Ocean Control ===========
    float        m_WindSpeed                    { 10.0f };
    float        m_WindAngle                    { 10.0f };
    float        m_Fetch                        { 500000.0f };
    Vector2      m_WindDir                      { -1.0f, 0.0f };
    float        m_PatchSize                    { 250.0f };
    int          m_N                            { 256 };
    unsigned int m_Seed                         { 0 };
    float        m_Lambda                       { 1.0f };
    float        m_cutoffFlow                   { 0.0f };
    float        m_cutoffHigh                   { 9999.0f };

    float m_FoamDecay     { 0.05f };
    float m_FoamBias      { 0.0f };
    float m_FoamThreshold { 0.0f };
    float m_FoamAdd       { 2.0f };
    //=========== Ocean Control ===========

    //=========== Textures ===========

    unsigned int m_TextureId                    { 0 };
    unsigned int m_TextureTimeId                { 0 };
    unsigned int m_TextureFFTId                 { 0 };
    unsigned int m_TextureDispId                { 0 };
    unsigned int m_TextureSlopeId               { 0 };
    unsigned int m_TextureJAcId                 { 0 };
    unsigned int m_TextureFoamId                { 0 };
    //=========== Textures ===========



};


#endif //FFTOCEAN_CASCADE_H