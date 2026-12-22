#include "OceanScene.h"

#include "Cascade.h"
#include "rlgl.h"



static unsigned int LoadComputeShader(const char* path) {
    char* source = LoadFileText(path);
    unsigned int shader = rlLoadShader(source , RL_COMPUTE_SHADER);
    UnloadFileText(source);


    unsigned int program = rlLoadShaderProgramCompute(shader);
    rlUnloadShader(shader);
    return program;

}

OceanScene::OceanScene() {

    DisableCursor();
    OceanScene::Initialize();
}

OceanScene::~OceanScene() {
    UnloadShader(m_SpectrumShader);
    UnloadShader(m_TimeSpectrumShader);
    UnloadShader(m_InverseFFT);
    UnloadShader(m_AssembleCompute);
    UnloadModel(m_Model);
    UnloadShader(m_OceanShader);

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

    InitComputeShaders();
    constexpr Vector2 wind { 0.7f, 0.7f };
    constexpr float split1 = 0.074f;
    constexpr float split2 = 0.147f;
    //                                                          size     seed           low            high                 Direction                     Shader id
    m_Cascades.push_back(std::make_unique<Cascade>( 256.0f, 0, split2, 9999.0f, Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));
    m_Cascades.push_back(std::make_unique<Cascade>( 512.0f, 1, split1, split2,  Vector2{1.0f, 1.0f}, m_SpectrumShader.id));
    m_Cascades.push_back(std::make_unique<Cascade>(1024.0f, 2, 0.0f, split2,  Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));

    InitMesh();
}

void OceanScene::Update(float dt) {

    UpdateCamera(&m_Camera , CAMERA_FREE);

    m_ElapsedTime += dt;

    for (auto& cascade : m_Cascades) {
        cascade->UpdateTimeSpectra(m_ElapsedTime , m_TimeSpectrumShader.id);
        cascade->RunInverseFFT(m_InverseFFT.id);
        cascade->UpdateAssembleCompute(m_AssembleCompute.id);
    }

    SetShaderValue(m_OceanShader, m_viewPosLoc, &m_Camera.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(m_OceanShader, m_HeightScaleLoc, &m_HeightScaleModel, SHADER_UNIFORM_FLOAT);
}

void OceanScene::Draw() const {

    BeginDrawing();
    ClearBackground(DARKBLUE);
    BeginMode3D(m_Camera);
    //DrawGrid(20, 5.0f);

    // Texture2D textureTime = {m_TextureTimeId , m_Width , m_Height, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};
    // //Texture2D texture = {m_TextureId , m_Width , m_Height, 1, RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};
    //
    //
    // DrawTexturePro(textureTime,
    //     { 0, 0, static_cast<float>(m_Width), -static_cast<float>(m_Height) },
    //     { 0, 0, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()) },
    //     { 0, 0 }, 0.0f, WHITE);

    for (int i = 0; i < 3; ++i) {
        rlActiveTextureSlot(1 + i); rlEnableTexture(m_Cascades[i]->GetHeightId());
        rlActiveTextureSlot(4 + i); rlEnableTexture(m_Cascades[i]->GetDispId());
        rlActiveTextureSlot(7 + i); rlEnableTexture(m_Cascades[i]->GetSlopeId());
    }
    rlActiveTextureSlot(0);

    DrawModel(m_Model , Vector3(0.0f, 0.0f, 0.0f), 1, PURPLE);
    //DrawModelWires(m_Model , Vector3(0.0f, 0.0f, 0.0f), 1, BLACK);


    EndMode3D();
    DrawFPS(10, 10);
    EndDrawing();

}

void OceanScene::InitMesh() {

    m_OceanShader = LoadShader(RESOURCES_PATH "Ocean.vert" , RESOURCES_PATH "OceanShading.frag");
    m_HeightScaleLoc = GetShaderLocation(m_OceanShader , "u_heightScale");
    m_viewPosLoc     = GetShaderLocation(m_OceanShader, "u_viewPosition");

    m_OceanShader.locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(m_OceanShader , "dispTex");
    m_OceanShader.locs[SHADER_LOC_MAP_NORMAL]    = GetShaderLocation(m_OceanShader , "slopeTex");


    float patchSizes[3];
    for (int i = 0; i < 3; ++i) {
        patchSizes[i] = m_Cascades[i]->GetPatchSize();

        int heightSlot = 1 + i;   // 1, 2, 3
        int dispSlot   = 4 + i;   // 4, 5, 6
        int slopeSlot  = 7 + i;   // 7, 8, 9

        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("heightMaps[%i]", i)), &heightSlot, SHADER_UNIFORM_INT);
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("dispMaps[%i]", i)),   &dispSlot,   SHADER_UNIFORM_INT);
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("slopeMaps[%i]", i)),  &slopeSlot,  SHADER_UNIFORM_INT);
    }

    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_patchSizes"), &patchSizes, SHADER_UNIFORM_FLOAT);

    Mesh planeMesh { 0 };
    planeMesh = GenMeshPlane(m_MeshSize,m_MeshSize,255,255);
    m_Model = LoadModelFromMesh(planeMesh);

    m_Model.materials[0].shader  = m_OceanShader;
}

void OceanScene::InitComputeShaders() {

    m_SpectrumShader.id     = LoadComputeShader(RESOURCES_PATH "Spectrum.comp");
    m_TimeSpectrumShader.id = LoadComputeShader(RESOURCES_PATH "TimeSpectrum.comp");
    m_InverseFFT.id         = LoadComputeShader(RESOURCES_PATH "FFT.comp");
    m_AssembleCompute.id    = LoadComputeShader(RESOURCES_PATH "Assemble.comp");

}






