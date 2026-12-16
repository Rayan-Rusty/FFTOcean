
#include "OceanScene.h"
#include "raylib.h"
#include "rlgl.h"
#include "external/glad.h"



//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------


int main()
{


    // Initialization
    //--------------------------------------------------------------------------------------
    constexpr int screenWidth = 512;
    constexpr int screenHeight = 512;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    SetTraceLogLevel(LOG_ALL);


    InitWindow(screenWidth, screenHeight, "raylib Ocean Simulations Exercises");

    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    //--------------------------------------------------------------------------------------



    {
        OceanScene scene;
        while (!WindowShouldClose())
        {
            scene.Run(GetFrameTime());
        }
    }   // scene destructs before CloseWindow, so GPU resources unload with a live context

    CloseWindow();
    return 0;

}