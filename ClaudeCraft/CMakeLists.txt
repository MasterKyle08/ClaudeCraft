cmake_minimum_required(VERSION 3.20)
project(VoxelCraft)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /O2 /arch:AVX2)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -O3 -march=native)
endif()

file(GLOB_RECURSE SOURCES 
    "*.cpp"
    "Core/*.cpp"
    "Math/*.cpp"
    "Input/*.cpp"
    "Camera/*.cpp"
    "Rendering/*.cpp"
    "World/*.cpp"
)

file(GLOB_RECURSE HEADERS 
    "*.h"
    "Core/*.h"
    "Math/*.h"
    "Input/*.h"
    "Camera/*.h"
    "Rendering/*.h"
    "World/*.h"
)

add_executable(VoxelCraft ${SOURCES} ${HEADERS})

if(WIN32)
    target_link_libraries(VoxelCraft 
        d3d11
        dxgi
        d3dcompiler
    )
    set_target_properties(VoxelCraft PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT VoxelCraft)