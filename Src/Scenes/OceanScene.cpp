#include "OceanScene.h"

#include <cmath>

#include "Cascade.h"
#include "rlgl.h"
#include "Utils.h"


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
    Utils::LogOpenGL();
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
    m_Camera.position   = { 150.0f, 50.0f, 20.0f };
    m_Camera.target     = { 0.0f, 0.0f, 0.0f };
    m_Camera.up         = { 0.0f, 1.0f, 0.0f };
    m_Camera.fovy       = 60.0f;
    m_Camera.projection = CAMERA_PERSPECTIVE;

    InitComputeShaders();

    constexpr float split1 = 0.074f;
    constexpr float split2 = 0.147f;
    //                                                          size     seed           low            high                 Direction                     Shader id
    // m_Cascades.push_back(std::make_unique<Cascade>( 256.0f, 0, split2, 9999.0f, Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));
    // m_Cascades.push_back(std::make_unique<Cascade>( 512.0f, 1, split1, split2,  Vector2{1.0f, 1.0f}, m_SpectrumShader.id));
    // m_Cascades.push_back(std::make_unique<Cascade>(1024.0f, 2,  0.0f, split1,  Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));

    m_Cascades.push_back(std::make_unique<Cascade>(250.0f, 0, 0.0f, 0.56f,   Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));
    m_Cascades.push_back(std::make_unique<Cascade>( 67.0f, 1, 0.56f, 2.22f,  Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));
    m_Cascades.push_back(std::make_unique<Cascade>( 17.0f, 2, 2.22f, 9999.0f, Vector2{-1.0f, 0.0f}, m_SpectrumShader.id));

    InitMesh();
    InitSliders();
}

void OceanScene::Update(float dt) {

    if (m_Runner.Running()) {
        UpdateBenchmark(dt);
    }
    else
    {
        HandleInput();
        if (m_menu) UpdateMenu(dt);
        else UpdateCamera(&m_Camera , CAMERA_FREE);
        m_ElapsedTime += dt;
    }
    SimulateOcean();
    UploadUniforms();


}

void OceanScene::Draw() const {
    BeginDrawing();
    ClearBackground(DARKBLUE);

    BeginMode3D(m_Camera);
    BindOceanTextures();
    DrawModel(m_Model, Vector3{ 0.0f, 0.0f, 0.0f }, 1, PURPLE);
    DrawSun();
    EndMode3D();

    DrawHud();
    if (m_menu) DrawMenu();

    rlDrawRenderBatchActive();
    m_Timer.Mark(Stage::Render);
    m_Timer.EndFrame();
    EndDrawing();
}
void OceanScene::InitMesh() {

    m_OceanShader = LoadShader(RESOURCES_PATH "Ocean.vert" , RESOURCES_PATH "Ocean.frag");
    m_HeightScaleLoc = GetShaderLocation(m_OceanShader , "u_heightScale");
    m_viewPosLoc     = GetShaderLocation(m_OceanShader, "u_viewPosition");
    m_debugLoc    = GetShaderLocation(m_OceanShader, "u_debug");
    m_exposureLoc = GetShaderLocation(m_OceanShader, "u_exposure");
    m_OceanShader.locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(m_OceanShader , "dispTex");
    m_OceanShader.locs[SHADER_LOC_MAP_NORMAL]    = GetShaderLocation(m_OceanShader , "slopeTex");


    float patchSizes[3];
    for (int i = 0; i < 3; ++i) {
        patchSizes[i] = m_Cascades[i]->GetPatchSize();

        int heightSlot = 1 + i;   // 1, 2, 3
        int dispSlot   = 4 + i;   // 4, 5, 6
        int slopeSlot  = 7 + i;   // 7, 8, 9
        int foamSlot = 10 + i;   // 10, 11, 12
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("heightMaps[%i]", i)), &heightSlot, SHADER_UNIFORM_INT);
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("dispMaps[%i]", i)),   &dispSlot,   SHADER_UNIFORM_INT);
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("slopeMaps[%i]", i)),  &slopeSlot,  SHADER_UNIFORM_INT);
        SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, TextFormat("foamMaps[%i]", i)), &foamSlot, SHADER_UNIFORM_INT);
    }

    SetShaderValueV(m_OceanShader, GetShaderLocation(m_OceanShader, "u_patchSizes"),
                    patchSizes, SHADER_UNIFORM_FLOAT, 3);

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


void OceanScene::InitSliders() {
    auto add = [&](int page, const char* label, const char* uniform, float* target,
                   float lo, float hi, float start)
    {
        const float y = 120.0f + 52.0f * m_Pages[page].size();
        m_Pages[page].push_back({ uniform, target, Slider(label, { 24, y, 260, 8 }, lo, hi, start) });
    };

    for (int i = 0; i < 3; ++i)
    {
        Cascade& c = *m_Cascades[i];
        auto bind = [&](const char* label, float* v, float lo, float hi) { add(i, label, nullptr, v, lo, hi, *v); };
        bind("Wind speed", c.WindSpeed(), 1, 40);
        bind("Fetch (m)",  c.Fetch(),     1000, 1000000);
        bind("Wind angle", c.WindAngle(), -180, 180);
        bind("Patch size", c.PatchSize(), 16, 2048);
        bind("Choppiness", c.Lambda(),    0, 2);

        bind("Foam decay",     c.FoamDecay(),     0.0f, 0.5f);
        bind("Foam bias",      c.FoamBias(),     -1.0f, 1.0f);
        bind("Foam threshold", c.FoamThreshold(), 0.0f, 2.0f);
        bind("Foam add",       c.FoamAdd(),       0.0f, 10.0f);
    }

    add(3, "Height scale",    nullptr, &m_HeightScaleModel, 0, 3, m_HeightScaleModel);
    add(3, "Normal strength", "normalStrength",        nullptr, 0, 2, 1);
    add(3, "Roughness",       "roughness",             nullptr, 0.05f, 0.6f, 0.2f);
    add(3, "Fresnel strength","fresnelStrength",       nullptr, 0, 2, 1);
    add(3, "Fresnel bias",    "fresnelBias",           nullptr, 0, 0.3f, 0.02f);
    add(3, "Fresnel power",   "fresnelPower",          nullptr, 0.5f, 10, 5);
    add(3, "Fresnel normal",  "fresnelNormalStrength", nullptr, 0, 2, 1);

    add(4, "Specular strength", "specularStrength",       nullptr, 0, 5, 1);
    add(4, "Specular normal",   "specularNormalStrength", nullptr, 0, 2, 1);
    add(4, "Peak scatter",      "peakScatterStrength",    nullptr, 0, 20, 4);
    add(4, "View scatter",      "scatterStrength",        nullptr, 0, 3, 0.5f);
    add(4, "Tip attenuation",   "tipAttenuation",         nullptr, 0, 8, 0);
    add(4, "Sky reflection",    "skyStrength",            nullptr, 0, 1, 0.2f);
    add(4, "Sun azimuth",   nullptr, &m_SunAngle,   -180, 180, m_SunAngle);
    add(4, "Sun elevation", nullptr, &m_sunElevation, 2, 90, m_sunElevation);
}

void OceanScene::HandleInput() {
    if (IsKeyPressed(KEY_F5)) SetCascadeCount(1);
    if (IsKeyPressed(KEY_F6)) SetCascadeCount(2);
    if (IsKeyPressed(KEY_F7)) SetCascadeCount(3);

    if (IsKeyPressed(KEY_F8)) SetWindSpeed(5.0f);
    if (IsKeyPressed(KEY_F9)) SetWindSpeed(15.0f);

    if (IsKeyPressed(KEY_TAB))  m_debugMode = (m_debugMode + 1) % 19;
    if (IsKeyPressed(KEY_UP))   m_exposure += 0.1f;
    if (IsKeyPressed(KEY_DOWN)) m_exposure = fmaxf(0.1f, m_exposure - 0.1f);
    if (IsKeyPressed(KEY_B)) StartBenchmark();
    if (IsKeyPressed(KEY_M)) {
        m_menu = !m_menu;
        if (m_menu) EnableCursor(); else DisableCursor();
    }
}

void OceanScene::UpdateMenu(float dt) {
    for (int i = 0; i < 5; ++i)
        if (IsKeyPressed(KEY_ONE + i)) m_page = i;

    bool changed = false;
    for (Control& c : m_Pages[m_page])
        if (c.slider.Update(dt)) {
            if (c.target) *c.target = c.slider.GetValue();
            changed = true;
        }

    // pages 0-2 belong to the cascades
    if (changed && m_page < 3) m_Cascades[m_page]->GenerateSpectrum(m_SpectrumShader.id);
}

void OceanScene::UploadUniforms() {
    SetShaderValue(m_OceanShader, m_debugLoc,       &m_debugMode,        SHADER_UNIFORM_INT);
    SetShaderValue(m_OceanShader, m_exposureLoc,    &m_exposure,         SHADER_UNIFORM_FLOAT);
    SetShaderValue(m_OceanShader, m_viewPosLoc,     &m_Camera.position,  SHADER_UNIFORM_VEC3);
    SetShaderValue(m_OceanShader, m_HeightScaleLoc, &m_HeightScaleModel, SHADER_UNIFORM_FLOAT);

    const Vector3 sun = SunDirection();
    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_sunDir"), &sun, SHADER_UNIFORM_VEC3);

    for (auto& page : m_Pages)
        for (Control& c : page)
            if (c.uniform) {
                const float v = c.slider.GetValue();
                SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, c.uniform), &v, SHADER_UNIFORM_FLOAT);
            }

    float sizes[3];
    for (int i = 0; i < 3; ++i) sizes[i] = m_Cascades[i]->GetPatchSize();
    SetShaderValueV(m_OceanShader, GetShaderLocation(m_OceanShader, "u_patchSizes"), sizes, SHADER_UNIFORM_FLOAT, 3);
    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_cascadeCount"), &m_ActiveCascades, SHADER_UNIFORM_INT);
    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_useDisp"),    &m_UseDisp,    SHADER_UNIFORM_INT);
    SetShaderValue(m_OceanShader, GetShaderLocation(m_OceanShader, "u_useNormals"), &m_UseNormals, SHADER_UNIFORM_INT);
}

void OceanScene::SimulateOcean() {

    m_Timer.BeginFrame();
    FrameSample sample;
    if (m_Timer.TryGetSample(sample) && m_Runner.Measuring()) {
        m_Stats.Add(sample, GetFrameTime() * 1000.0);
    }

    for (int i = 0; i < m_ActiveCascades; ++i) {
        m_Cascades[i]->UpdateTimeSpectra(m_ElapsedTime, m_TimeSpectrumShader.id, m_UseDisp, m_UseNormals);
        m_Timer.Mark(Stage::Spectrum);
        m_Cascades[i]->RunInverseFFT(m_InverseFFT.id, m_UseDisp, m_UseNormals);
        m_Timer.Mark(Stage::FFT);
        m_Cascades[i]->UpdateAssembleCompute(m_AssembleCompute.id, m_UseNormals);
        m_Timer.Mark(Stage::Assembly);
    }
}

void OceanScene::BindOceanTextures() const {
    for (int i = 0; i < 3; ++i) {
        rlActiveTextureSlot(1 + i);  rlEnableTexture(m_Cascades[i]->GetHeightId());
        rlActiveTextureSlot(4 + i);  rlEnableTexture(m_Cascades[i]->GetDispId());
        rlActiveTextureSlot(7 + i);  rlEnableTexture(m_Cascades[i]->GetSlopeId());
        rlActiveTextureSlot(10 + i); rlEnableTexture(m_Cascades[i]->GetFoamId());
    }
    rlActiveTextureSlot(0);
}

void OceanScene::DrawSun() const {
    const Vector3 dir = SunDirection();
    const Vector3 sunPos {
        m_Camera.position.x + dir.x * 800.0f,
        m_Camera.position.y + dir.y * 800.0f,
        m_Camera.position.z + dir.z * 800.0f
    };
    DrawSphere(sunPos, 20.0f, Color{ 255, 220, 150, 255 });
}


void OceanScene::DrawHud() const {
    DrawFPS(10, 10);
    if (m_Runner.Running() && m_Runner.Run() > 0) {
        const BenchmarkConfig& c = m_Runner.Config();
        DrawText(TextFormat("BENCHMARK %d/%d  cascades %d  wind %.0f  disp %d  normals %d",
                            m_Runner.Run(), m_Runner.Total(), c.cascades, c.wind,
                            c.displacement, c.normals), 10, 35, 20, YELLOW);
        DrawText("B: cancel   ESC: quit", 10, 60, 20, YELLOW);
        return;
    }
    DrawText(TextFormat("M: menu (keys 1-5: pages)   TAB: debug %d   UP/DOWN: exposure %.1f",
                        m_debugMode, m_exposure), 10, 35, 20, WHITE);
    if (!m_menu)
        DrawText("F5/F6/F7: 1/2/3 cascades   F8/F9: wind 5/15   B: benchmark   ESC: quit",
                 10, 60, 20, WHITE);
}

void OceanScene::DrawMenu() const {
    constexpr int top = 65;   // below the debug line, which ends around y = 55
    DrawRectangle(8, top, 300, 55 + 52 * static_cast<int>(m_Pages[m_page].size()), Fade(BLACK, 0.7f));
    DrawText(TextFormat("page %d/5  (keys 1-5)", m_page + 1), 24, top + 8, 18, YELLOW);
    for (const Control& c : m_Pages[m_page]) c.slider.Draw();
}

void OceanScene::StartBenchmark() {
    std::vector<BenchmarkConfig> configs;
    for (float wind : { 5.0f, 15.0f }) {          // Test 3
        configs.push_back({ 3, wind, false, false });
        configs.push_back({ 3, wind, true,  false });
        configs.push_back({ 3, wind, false, true  });
    }
    for (float wind : { 5.0f, 15.0f })            // Test 2
        for (int count : { 1, 2, 3 })
            configs.push_back({ count, wind, true, true });
    m_menu = false;
    DisableCursor();
    m_Runner.Start(std::move(configs));
}

void OceanScene::UpdateBenchmark(float dt) {
    if (IsKeyPressed(KEY_B)) {
        m_Runner.Stop();
        m_UseDisp = m_UseNormals = 1;
        return;
    }
    const auto event = m_Runner.Update(dt);
    if (event == BenchmarkRunner::EventBench::Started) {
        ApplyConfig(m_Runner.Config());
        m_Stats.Reset();
    }
    if (event == BenchmarkRunner::EventBench::Finished) PrintResult();

    m_ElapsedTime = m_Runner.Time();
    const float angle = m_ElapsedTime * 2.0f * PI / 35.0f;
    m_Camera.position = { 150.0f * cosf(angle), 50.0f, 150.0f * sinf(angle) };
    m_Camera.target   = { 0.0f, 0.0f, 0.0f };
}

void OceanScene::ApplyConfig(const BenchmarkConfig& config) {
    m_debugMode = 0;
    SetCascadeCount(config.cascades);
    SetWindSpeed(config.wind);
    m_UseDisp    = config.displacement;
    m_UseNormals = config.normals;
}

void OceanScene::PrintResult() const {
    const BenchmarkConfig& c = m_Runner.Config();
    TraceLog(LOG_INFO, "BENCH %d/%d: cascades=%d wind=%.0f m/s disp=%d normals=%d",
             m_Runner.Run(), m_Runner.Total(), c.cascades, c.wind, c.displacement, c.normals);
    TraceLog(LOG_INFO, "  ms: GPU avg=%.3f worst=%.3f | frame avg=%.3f worst=%.3f",
             m_Stats.AverageGpu(), m_Stats.WorstGpu(), m_Stats.AverageFrame(), m_Stats.WorstFrame());
    TraceLog(LOG_INFO, "  ms: spectrum=%.3f FFT=%.3f assembly=%.3f render=%.3f",
             m_Stats.Average(Stage::Spectrum), m_Stats.Average(Stage::FFT),
             m_Stats.Average(Stage::Assembly), m_Stats.Average(Stage::Render));
}

void OceanScene::SetCascadeCount(int count) {
    m_ActiveCascades = count;
    const float cuts[4] = { 0.0f, 0.56f, 2.22f, 9999.0f };

    for (int i = 0; i < count; ++i) {
        // the last active cascade takes all the remaining short waves
        const float high = (i == count - 1) ? cuts[3] : cuts[i + 1];
        m_Cascades[i]->SetCutOffs(cuts[i], high);
        m_Cascades[i]->GenerateSpectrum(m_SpectrumShader.id);
    }
}

void OceanScene::SetWindSpeed(float speed) {
    for (auto& c : m_Cascades) *c->WindSpeed() = speed;
    SetCascadeCount(m_ActiveCascades);   // regenerates the spectra
}

Vector3 OceanScene::SunDirection() const {
    const float az = m_SunAngle * DEG2RAD, el = m_sunElevation * DEG2RAD;
    return { cosf(el) * sinf(az), sinf(el), -cosf(el) * cosf(az) };
}
