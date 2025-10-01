# Build Instructions for VoxelCraft

## Quick Start (Visual Studio 2022)

1. Open `VoxelCraft.sln` in Visual Studio 2022
2. Select `Release|x64` configuration
3. Press `F7` or Build > Build Solution
4. Press `F5` to run

## Alternative Build Methods

### Method 1: Using build.bat

```bash
build.bat
```

This will automatically configure and build the project using CMake.

### Method 2: Manual CMake Build

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

### Method 3: Direct Visual Studio Project

Simply open `VoxelCraft.vcxproj` directly in Visual Studio 2022.

## Project Structure

```
VoxelCraft/
├── main.cpp
├── Core/
│   ├── Engine.h
│   ├── Engine.cpp
│   ├── ThreadPool.h
│   ├── ThreadPool.cpp
│   ├── MemoryPool.h
│   ├── BitOperations.h
│   ├── Profiler.h
│   ├── Profiler.cpp
│   ├── Config.h
│   └── Config.cpp
├── Math/
│   └── MathTypes.h
├── Input/
│   ├── InputManager.h
│   └── InputManager.cpp
├── Camera/
│   ├── Camera.h
│   └── Camera.cpp
├── Rendering/
│   ├── Renderer.h
│   ├── Renderer.cpp
│   ├── Frustum.h
│   ├── Frustum.cpp
│   ├── TextureAtlas.h
│   └── TextureAtlas.cpp
└── World/
    ├── Block.h
    ├── Chunk.h
    ├── Chunk.cpp
    ├── ChunkMeshBuilder.h
    ├── ChunkMeshBuilder.cpp
    ├── TerrainGenerator.h
    ├── TerrainGenerator.cpp
    ├── World.h
    ├── World.cpp
    ├── LODManager.h
    ├── LODManager.cpp
    ├── Octree.h
    └── SpatialHash.h
```

## Dependencies

All dependencies are included with Windows SDK:
- DirectX 11 (d3d11.lib)
- DXGI (dxgi.lib)
- D3D Compiler (d3dcompiler.lib)

## Build Configurations

### Debug Configuration
- Full debug information
- No optimizations
- Useful for development

### Release Configuration
- Maximum optimizations (`/O2`)
- AVX2 instruction set enabled
- Recommended for gameplay

## Compiler Requirements

- **Minimum**: Visual Studio 2019 with C++17 support
- **Recommended**: Visual Studio 2022
- **C++ Standard**: C++17
- **Platform**: x64 only

## Build Flags

### Release Optimizations
- `/O2` - Maximum speed optimization
- `/arch:AVX2` - AVX2 SIMD instructions
- `/GL` - Whole program optimization
- `/fp:fast` - Fast floating point

### Multi-threaded Compilation
- `/MP` - Multi-processor compilation enabled

## Troubleshooting

### Issue: Missing DirectX SDK
**Solution**: Install Windows SDK 10 from Visual Studio Installer

### Issue: Cannot find d3d11.lib
**Solution**: Ensure Windows SDK is installed and x64 platform is selected

### Issue: CMake not found
**Solution**: Install CMake from https://cmake.org or use Visual Studio Installer

### Issue: Build fails with C++17 errors
**Solution**: Ensure Visual Studio 2019 or later is installed

## Performance Testing

After building, you can test performance with different settings:

1. Edit `config.ini`
2. Change `render_distance` value
3. Enable/disable profiling with `enable_profiling = true`
4. Restart the application

## Optimization Verification

To verify optimizations are working:

1. Build in Release mode
2. Check output window for optimization messages
3. Run Task Manager to verify multi-core CPU usage
4. Use PIX or RenderDoc for GPU profiling

## Output Directory

Executables are built to:
- Visual Studio: `bin/Release/VoxelCraft.exe`
- CMake: `build/Release/VoxelCraft.exe`

## Clean Build

To perform a clean build:

```bash
# Visual Studio
Build > Clean Solution
Build > Rebuild Solution

# CMake
rmdir /s /q build
build.bat
```