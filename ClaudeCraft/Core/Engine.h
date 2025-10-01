#pragma once

#define NOMINMAX
#include <Windows.h>
#include <memory>
#include <string>
#include "../Rendering/Renderer.h"
#include "../World/World.h"
#include "../Input/InputManager.h"
#include "../Camera/Camera.h"

namespace Engine {
    class Engine {
    private:
        HWND m_hwnd;
        HINSTANCE m_hInstance;
        int m_width;
        int m_height;
        bool m_running;

        std::unique_ptr<Rendering::Renderer> m_renderer;
        std::unique_ptr<World::World> m_world;
        std::unique_ptr<Input::InputManager> m_inputManager;
        std::unique_ptr<Camera::Camera> m_camera;

        double m_lastFrameTime;
        double m_deltaTime;

        static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
        void ProcessInput();
        void Update();
        void Render();
        double GetTime();

    public:
        Engine();
        ~Engine();

        bool Initialize(HINSTANCE hInstance, int width, int height, const std::string& title);
        void Run();
        void Shutdown();
    };
}