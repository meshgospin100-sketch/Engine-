cmake_minimum_required(VERSION 3.22.1)
project(engine LANGUAGES CXX)
add_library(engine SHARED
    native_engine.cpp
    core/Engine.cpp
    core/Logger.cpp
    renderer/Camera.cpp
    renderer/Mesh.cpp
    renderer/Texture2D.cpp
    renderer/Renderer.cpp
    scene/Scene.cpp
)
target_compile_features(engine PRIVATE cxx_std_17)
target_compile_options(engine PRIVATE -Wall -Wextra -Wpedantic)
find_library(android-lib android)
find_library(log-lib log)
find_library(gles-lib GLESv2)
target_link_libraries(engine ${android-lib} ${log-lib} ${gles-lib})
