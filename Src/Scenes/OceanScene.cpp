#include "OceanScene.h"

#include "rlgl.h"
#include "external/glad.h"

OceanScene::OceanScene() {

    OceanScene::Initialize();
}

OceanScene::~OceanScene() {
    UnloadShader(m_SpectrumShader);
    UnloadShader(m_TimeSpectrumShader);
    rlUnloadTexture(m_TextureId);
    rlUnloadTexture(m_TextureTimeId);

}

void OceanScene::Run(float dt) {
    Update(dt);
    Draw();
}

void OceanScene::Initialize() {
    m_Camera.position   = { 20.0f, 12.0f, 20.0f };
    m_Camera.target     = { 0.0f, 0.0f, 0.0f };
    m_Camera.up         = { 0.0f, 1.0f, 0.0f };
    m_Camera.fovy       = 60.0f;
    m_Camera.projection = CAMERA_PERSPECTIVE;

    InitSpectra();
    InitTimeSpectra();
    InitInverseFFT();
}

void OceanScene::Update(float dt) {

    UpdateCamera(&m_Camera , CAMERA_FREE);
    UpdateTimeSpectra(dt);
    UpdateInverseFFT(dt);

}

void OceanScene::Draw() const {

    BeginDrawing();
    ClearBackground(DARKBLUE);

    Texture2D textureTime = {m_TextureTimeId , m_Width , m_Height, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};
    Texture2D texture = {m_TextureId , m_Width , m_Height, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};


    DrawTexturePro(textureTime,
        { 0, 0, static_cast<float>(m_Width), -static_cast<float>(m_Height) },
        { 0, 0, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()) },
        { 0, 0 }, 0.0f, WHITE);

    DrawFPS(10, 10);
    EndDrawing();

}

void OceanScene::InitSpectra() {
    char* ComputeSpectrum = LoadFileText(RESOURCES_PATH "Spectrum.comp");
    unsigned int shaderId = rlLoadShader(ComputeSpectrum , RL_COMPUTE_SHADER);
    UnloadFileText(ComputeSpectrum);

    m_SpectrumShader.id = rlLoadShaderProgramCompute(shaderId);
    rlUnloadShader(shaderId);

    m_TextureId = rlLoadTexture(nullptr , m_Width, m_Height,
        RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , 1);


    m_N = m_Width;

    rlEnableShader(m_SpectrumShader.id);
    rlBindImageTexture(m_TextureId, 0, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , false);

    rlSetUniform(rlGetLocationUniform(m_SpectrumShader.id, "u_windSpeed"), &m_WindSpeed, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(m_SpectrumShader.id, "u_fetch"), &m_Fetch, RL_SHADER_UNIFORM_FLOAT, 1);

    rlSetUniform(rlGetLocationUniform(m_SpectrumShader.id, "u_windDirection"), &m_WindDir, RL_SHADER_UNIFORM_VEC2, 1);

    rlSetUniform(rlGetLocationUniform(m_SpectrumShader.id, "u_patchSize"), &m_PatchSize, RL_SHADER_UNIFORM_FLOAT, 1);

    rlSetUniform(rlGetLocationUniform(m_SpectrumShader.id, "u_N"),   &m_N,      RL_SHADER_UNIFORM_INT,   1);
    rlComputeShaderDispatch(m_N / 16, m_N / 16, 1);
    rlDisableShader();
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

}

void OceanScene::InitTimeSpectra() {
    char* ComputeTimeSpectrum = LoadFileText(RESOURCES_PATH "TimeSpectrum.comp");
    unsigned int shaderId = rlLoadShader(ComputeTimeSpectrum , RL_COMPUTE_SHADER);
    UnloadFileText(ComputeTimeSpectrum);

    m_TimeSpectrumShader.id = rlLoadShaderProgramCompute(shaderId);
    rlUnloadShader(shaderId);

    m_TextureTimeId = rlLoadTexture(nullptr , m_Width, m_Height,
        RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , 1);


    m_N = m_Width;


}

void OceanScene::InitInverseFFT() {
    char* InverseFFT = LoadFileText(RESOURCES_PATH "FFT.comp");
    unsigned int shaderId = rlLoadShader(InverseFFT , RL_COMPUTE_SHADER);
    UnloadFileText(InverseFFT);

    m_InverseFFT.id = rlLoadShaderProgramCompute(shaderId);
    rlUnloadShader(shaderId);

}

void OceanScene::UpdateTimeSpectra(float dt) {
    m_ElapsedTime += dt;


    rlEnableShader(m_TimeSpectrumShader.id);
    rlBindImageTexture(m_TextureTimeId, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , false);

    rlBindImageTexture(m_TextureId, 0,  RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , true );
    rlSetUniform(rlGetLocationUniform(m_TimeSpectrumShader.id, "u_time"), &m_ElapsedTime, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(m_TimeSpectrumShader.id, "u_patchSize"), &m_PatchSize, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(m_TimeSpectrumShader.id, "u_N"),   &m_N,      RL_SHADER_UNIFORM_INT,   1);
    rlComputeShaderDispatch(m_N / 16, m_N / 16, 1);
    rlDisableShader();
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

}

void OceanScene::UpdateInverseFFT(float dt) {
    m_ElapsedTime += dt;


    rlEnableShader(m_InverseFFT.id);
    rlBindImageTexture(m_TextureTimeId, 0, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 , false);

    int dirLoc = rlGetLocationUniform(m_InverseFFT.id, "u_Direction");

    int horizontal = 0;
    rlSetUniform(dirLoc, &horizontal, RL_SHADER_UNIFORM_INT, 1);
    rlComputeShaderDispatch(1, m_N, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);   // vertical pass needs the finished rows

    int vertical = 1;
    rlSetUniform(dirLoc, &vertical, RL_SHADER_UNIFORM_INT, 1);
    rlComputeShaderDispatch(1, m_N, 1);

    rlDisableShader();
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
}