cmake_minimum_required(VERSION 3.20)
project(rgr_oop)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(rgr_oop WIN32
    main.cpp
    Math3D.h
    MathParser.h
    MathParser.cpp
    Camera3D.h
    Camera3D.cpp
    Canvas3D.h
    Canvas3D.cpp
    SurfacePlot.h
    SurfacePlot.cpp
    Scene.h
    Scene.cpp
    AppWindow.h
    AppWindow.cpp
)

target_compile_definitions(rgr_oop PRIVATE UNICODE _UNICODE NOMINMAX)
