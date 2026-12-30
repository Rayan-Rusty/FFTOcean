#include "Utils.h"

#include "raylib.h"
#include "external/glad.h"

void Utils::LogOpenGL() {

    TraceLog(LOG_INFO, "===== H0 implementation log =====");
    TraceLog(LOG_INFO, "raylib %s | OpenGL %s | %s", RAYLIB_VERSION,
             (const char*)glGetString(GL_VERSION), (const char*)glGetString(GL_RENDERER));

    TraceLog(LOG_INFO, "[1] Called: glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT)");
    TraceLog(LOG_INFO, "    Where: Cascade.cpp  UpdateTimeSpectra (line 54), UpdateAssembleCompute (75),");
    TraceLog(LOG_INFO, "           RunInverseFFT (94), GenerateSpectrum (137)");
    TraceLog(LOG_INFO, "    Why: each compute pass reads what the previous one wrote");
    TraceLog(LOG_INFO, "    Does: makes earlier image writes visible to later image reads and writes");
    TraceLog(LOG_INFO, "    Not raylib: rlgl has no memory barrier function");

    TraceLog(LOG_INFO, "[2] Called: glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT)");
    TraceLog(LOG_INFO, "    Where: Cascade.cpp  UpdateAssembleCompute (line 75)");
    TraceLog(LOG_INFO, "    Why : the ocean shaders sample textures written by compute");
    TraceLog(LOG_INFO, "    Does: makes image writes visible to later texture sampling");
    TraceLog(LOG_INFO, "    Not raylib: rlgl has no memory barrier function");

    TraceLog(LOG_INFO, "[3] Called: glMemoryBarrier(GL_TEXTURE_UPDATE_BARRIER_BIT)");
    TraceLog(LOG_INFO, "    Where: Cascade.cpp  UpdateAssembleCompute (line 76)");
    TraceLog(LOG_INFO, "    Why: mipmaps are built from the slope map compute just wrote");
    TraceLog(LOG_INFO, "    Does: makes image writes visible to later texture updates and copies");
    TraceLog(LOG_INFO, "    Not raylib: rlgl has no memory barrier function");
}