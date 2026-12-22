#ifndef FFTOCEAN_CASCADE_H
#define FFTOCEAN_CASCADE_H
#include "raylib.h"


class Cascade {
public:
    Cascade(float patchSize , unsigned int seed , float cutoffLow, float cutoffhigh,Vector2 windDir, unsigned int spectrumProgram);
    ~Cascade();

    void InitSpectra(unsigned int program);
    void UpdateTimeSpectra(float time , unsigned int program);
    void UpdateAssembleCompute(unsigned int program);
    void RunInverseFFT(unsigned int program);


    unsigned int GetHeightId()  const { return m_TextureTimeId; }
    unsigned int GetDispId()    const { return m_TextureDispId; }
    unsigned int GetSlopeId()   const { return m_TextureSlopeId; }
    float        GetPatchSize() const { return m_PatchSize; }


private:

    //=========== Ocean Control ===========
    float        m_WindSpeed                    { 10.0f };
    float        m_Fetch                        { 10000.0f };
    Vector2      m_WindDir                      { -1.0f, 0.0f };
    float        m_PatchSize                    { 250.0f };
    int          m_N                            { 512 };
    unsigned int m_Seed                         { 0 };
    float        m_Lambda                       { 0.5f };
    float        m_cutoffFlow                   { 0.0f };
    float        m_cutoffHigh                   { 9999.0f };
    //=========== Ocean Control ===========

    //=========== Textures ===========

    unsigned int m_TextureId                    { 0 };
    unsigned int m_TextureTimeId                { 0 };
    unsigned int m_TextureFFTId                 { 0 };
    unsigned int m_TextureDispId                { 0 };
    unsigned int m_TextureSlopeId               { 0 };
    //=========== Textures ===========



};


#endif //FFTOCEAN_CASCADE_H