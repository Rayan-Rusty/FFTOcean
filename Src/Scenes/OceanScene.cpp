#include "OceanScene.h"

#include "rlgl.h"

OceanScene::OceanScene() {

    OceanScene::Initialize();
}

OceanScene::~OceanScene() {
    UnloadShader(m_SpectrumShader);
    rlUnloadTexture(m_TextureId);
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
}

void OceanScene::Update(float dt) {

    UpdateCamera(&m_Camera , CAMERA_FREE);

    updateSpectra(dt);

}

void OceanScene::Draw() const {

    BeginDrawing();
    ClearBackground(DARKBLUE);

    Texture2D texture = {m_TextureId , m_Width , m_Height, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};

    DrawTexturePro(texture,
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
}

void OceanScene::updateSpectra(float dt) {
    m_ElapsedTime += dt;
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
}
