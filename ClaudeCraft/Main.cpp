#define NOMINMAX
#include "Core/Engine.h"
#include <Windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    Engine::Engine engine;

    if (!engine.Initialize(hInstance, 1920, 1080, "VoxelCraft")) {
        return -1;
    }

    engine.Run();
    engine.Shutdown();

    return 0;
}