#ifndef FFTOCEAN_OCEANSCENE_H
#define FFTOCEAN_OCEANSCENE_H
#include "BaseScene.h"
#include "raylib.h"


class OceanScene : public BaseScene
{
public:
    //main
    void Run(float dt) override;
    void Initialize() override;
    void Update(float dt) override;
    void Draw() const override;

    //=========== compute shader Spectra ===========
    void InitSpectra();
    void updateSpectra(float dt);
    //=========== compute shader Spectra ===========


private:

    //=========== variables in spectra ===========


    //=========== places of variables in memory ===========
    int m_TimeLoc       {-1};
    int m_GroupNLoc       {-1};
    //=========== places of variables in memory ===========

    //=========== Shader ===========
    Shader       m_Shader       { 0 };
    //=========== Shader ===========
    Camera3D     m_Camera       { 0 };
    unsigned int m_TextureId    { 0 };
    int          m_Width        { 512 };
    int          m_Height       { 512 };
    float m_ElapsedTime         { 0.0f };
    int m_N                     { 0 };
};


#endif //FFTOCEAN_OCEANSCENE_H