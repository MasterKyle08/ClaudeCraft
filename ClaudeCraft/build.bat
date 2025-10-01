@echo off
echo Building VoxelCraft...

if not exist "build" mkdir build
cd build

cmake .. -G "Visual Studio 17 2022" -A x64

if %errorlevel% neq 0 (
    echo CMake configuration failed!
    cd ..
    pause
    exit /b %errorlevel%
)

cmake --build . --config Release

if %errorlevel% neq 0 (
    echo Build failed!
    cd ..
    pause
    exit /b %errorlevel%
)

echo Build successful!
echo Executable location: build\Release\VoxelCraft.exe

cd ..
pause