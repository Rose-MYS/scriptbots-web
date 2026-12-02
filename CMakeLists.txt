cmake_minimum_required(VERSION 3.16)
project(scriptbots LANGUAGES C CXX)

file(GLOB DMATH_KERNELS CONFIGURE_DEPENDS musl/*.c)
add_library(scriptbots_core STATIC
    Agent.cpp World.cpp DWRAONBrain.cpp MLPBrain.cpp AssemblyBrain.cpp
    vmath.cpp rng.cpp dmath.cpp ${DMATH_KERNELS})
target_include_directories(scriptbots_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(scriptbots_core PUBLIC /fp:strict)
else()
    target_compile_options(scriptbots_core PUBLIC -fno-fast-math -ffp-contract=off)
endif()
target_compile_features(scriptbots_core PUBLIC cxx_std_17)

add_executable(headless tests/headless.cpp)
target_link_libraries(headless PRIVATE scriptbots_core)

option(SCRIPTBOTS_BUILD_DESKTOP "Build the desktop window if system GLUT is available" ON)
if(SCRIPTBOTS_BUILD_DESKTOP)
    find_package(OpenGL QUIET)
    find_package(GLUT QUIET)
    if(OpenGL_FOUND AND GLUT_FOUND)
        add_executable(scriptbots main.cpp GLView.cpp View.cpp)
        target_link_libraries(scriptbots PRIVATE scriptbots_core OpenGL::GL GLUT::GLUT)
    else()
        message(STATUS "Desktop target skipped: system OpenGL and GLUT are required")
    endif()
endif()
