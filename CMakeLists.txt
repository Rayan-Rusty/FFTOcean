cmake_minimum_required(VERSION 4.1)
project(FFTOcean)

set(CMAKE_CXX_STANDARD 20)

include(FetchContent)

set(OPENGL_VERSION "4.3" CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)



FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 6.0
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)



add_executable(FFTOcean main.cpp
        Src/Scenes/BaseScene.cpp
        Src/Scenes/BaseScene.h
        Src/Scenes/OceanScene.cpp
        Src/Scenes/OceanScene.h
        Src/Tools/Slider.cpp
        Src/Tools/Slider.h
        Src/Scenes/Cascade.cpp
        Src/Scenes/Cascade.h
        Src/Tools/Utils.cpp
        Src/Tools/Utils.h
        Src/Scenes/SceneManager.cpp
        Src/Scenes/SceneManager.h
        Src/Scenes/TextureScene.cpp
        Src/Scenes/TextureScene.h
        Src/Tools/BenchmarkStats.cpp
        Src/Tools/BenchmarkStats.h
        Src/Tools/GpuTimer.cpp
        Src/Tools/GpuTimer.h
        Src/Tools/BenchmarkRunner.cpp
        Src/Tools/BenchmarkRunner.h)

target_include_directories(FFTOcean PRIVATE
        Src
        Src/Tools
        Src/Scenes)


if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(FFTOcean PRIVATE RESOURCES_PATH="${CMAKE_SOURCE_DIR}/Resources/")
else()
    target_compile_definitions(FFTOcean PRIVATE RESOURCES_PATH="Resources/")
endif()

target_link_libraries(FFTOcean raylib)

add_custom_command(TARGET FFTOcean POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/Resources
        $<TARGET_FILE_DIR:FFTOcean>/Resources)

if (MINGW)
    target_link_options(${PROJECT_NAME} PRIVATE -static)
endif()