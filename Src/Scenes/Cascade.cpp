#include "Cascade.h"
#include <initializer_list>
#include "rlgl.h"
#include "external/glad.h"

static constexpr int FORMAT { RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};



Cascade::Cascade(float patchSize, unsigned int seed, float cutoffLow, float cutoffhigh, Vector2 windDir, unsigned int spectrumProgram)
    : m_PatchSize(patchSize) , m_Seed(seed) , m_cutoffFlow(cutoffLow), m_cutoffHigh(cutoffhigh) , m_WindDir(windDir)
{
    InitSpectra(spectrumProgram);
}

Cascade::~Cascade()
{
    rlUnloadTexture(m_TextureId);
    rlUnloadTexture(m_TextureTimeId);
    rlUnloadTexture(m_TextureDispId);
    rlUnloadTexture(m_TextureSlopeId);
}

void Cascade::InitSpectra(unsigned int program)
{


    m_TextureId      = rlLoadTexture(nullptr , m_N , m_N , FORMAT , 1);
    m_TextureTimeId  = rlLoadTexture(nullptr , m_N , m_N , FORMAT , 1);
    m_TextureDispId  = rlLoadTexture(nullptr , m_N , m_N , FORMAT , 1);
    m_TextureSlopeId = rlLoadTexture(nullptr , m_N , m_N , FORMAT , 1);

    for (unsigned int id : { m_TextureTimeId, m_TextureDispId, m_TextureSlopeId })
    {
        Texture2D texture = { id, m_N, m_N, 1, FORMAT };
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
    }

    rlEnableShader(program);
    rlBindImageTexture(m_TextureId , 0, FORMAT , false);

    rlSetUniform(rlGetLocationUniform(program, "u_windSpeed"),     &m_WindSpeed,  RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_fetch"),         &m_Fetch,      RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_windDirection"), &m_WindDir,    RL_SHADER_UNIFORM_VEC2,  1);
    rlSetUniform(rlGetLocationUniform(program, "u_patchSize"),     &m_PatchSize,  RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_N"),             &m_N,          RL_SHADER_UNIFORM_INT,   1);
    rlSetUniform(rlGetLocationUniform(program, "u_cutoffLow"),     &m_cutoffFlow, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_cutoffHigh"),    &m_cutoffHigh, RL_SHADER_UNIFORM_FLOAT, 1);

    glUniform1ui(rlGetLocationUniform(program, "u_seed"), m_Seed);
    rlComputeShaderDispatch(m_N / 16 , m_N / 16, 1);
    rlDisableShader();
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

}

void Cascade::UpdateTimeSpectra(float time, unsigned int program)
{

    rlEnableShader(program);
    rlBindImageTexture(m_TextureId,          0, FORMAT , true);
    rlBindImageTexture(m_TextureTimeId,      1, FORMAT , false);
    rlBindImageTexture(m_TextureDispId,      2, FORMAT , false);
    rlBindImageTexture(m_TextureSlopeId,     3, FORMAT , false);

    rlSetUniform(rlGetLocationUniform(program, "u_time"),      &time,        RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_patchSize"), &m_PatchSize, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(rlGetLocationUniform(program, "u_N"),         &m_N,         RL_SHADER_UNIFORM_INT,   1);

    rlComputeShaderDispatch(m_N / 16, m_N / 16, 1);
    rlDisableShader();
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);


}

void Cascade::UpdateAssembleCompute(unsigned int program)
{
    rlEnableShader(program);
    rlBindImageTexture(m_TextureTimeId,  0, FORMAT, false);
    rlBindImageTexture(m_TextureDispId,  1, FORMAT, false);
    rlBindImageTexture(m_TextureSlopeId, 2, FORMAT, false);
    rlSetUniform(rlGetLocationUniform(program, "u_lambda"), &m_Lambda, RL_SHADER_UNIFORM_FLOAT, 1);
    rlComputeShaderDispatch(m_N / 16, m_N / 16, 1);
    rlDisableShader();

    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glMemoryBarrier(GL_TEXTURE_UPDATE_BARRIER_BIT);
    glBindTexture(GL_TEXTURE_2D, m_TextureSlopeId);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Cascade::RunInverseFFT(unsigned int program)
{
    rlEnableShader(program);
    const int dirLoc = rlGetLocationUniform(program, "u_Direction");

    for (unsigned int id : { m_TextureTimeId, m_TextureDispId, m_TextureSlopeId })
    {
        rlBindImageTexture(id, 0, FORMAT, false);
        for (int direction = 0; direction < 2; ++direction)   // rows, then columns
        {
            rlSetUniform(dirLoc, &direction, RL_SHADER_UNIFORM_INT, 1);
            rlComputeShaderDispatch(1, m_N, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        }
    }
    rlDisableShader();
}
