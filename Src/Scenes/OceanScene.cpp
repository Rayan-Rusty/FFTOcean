#include "OceanScene.h"

#include "Cascade.h"
#include "rlgl.h"
#include "external/glad.h"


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

    m_Cascades.push_back(std::make_unique<Cascade>(250.0f, 0, 0.0f, 9999.0f,
                                               Vector2{ -1.0f, 0.0f }, m_SpectrumShader.id));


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


    //pointer to my first cascade
    const Cascade& cascade = *m_Cascades[0];
    const float patchSize = cascade.GetPatchSize();

    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_patchSize"), &patchSize, SHADER_UNIFORM_FLOAT);

    Mesh planeMesh { 0 };
    planeMesh = GenMeshPlane(m_MeshSize,m_MeshSize,255,255);
    m_Model = LoadModelFromMesh(planeMesh);

    m_Model.materials[0].shader  = m_OceanShader;
    m_Model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture     = {cascade.GetHeightId()};
    m_Model.materials[0].maps[MATERIAL_MAP_METALNESS].texture   = {cascade.GetDispId()};
    m_Model.materials[0].maps[MATERIAL_MAP_NORMAL].texture      = {cascade.GetSlopeId()};
}

void OceanScene::InitComputeShaders() {

    m_SpectrumShader.id     = LoadComputeShader(RESOURCES_PATH "Spectrum.comp");
    m_TimeSpectrumShader.id = LoadComputeShader(RESOURCES_PATH "TimeSpectrum.comp");
    m_InverseFFT.id         = LoadComputeShader(RESOURCES_PATH "FFT.comp");
    m_AssembleCompute.id    = LoadComputeShader(RESOURCES_PATH "Assemble.comp");

}






