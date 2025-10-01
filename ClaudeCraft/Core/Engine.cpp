#include "Engine.h"
#include <chrono>

namespace Engine {
    Engine* g_engineInstance = nullptr;

    Engine::Engine() : m_hwnd(nullptr), m_hInstance(nullptr), m_width(0), m_height(0),
        m_running(false), m_lastFrameTime(0.0), m_deltaTime(0.0) {
        g_engineInstance = this;
    }

    Engine::~Engine() {
        g_engineInstance = nullptr;
    }

    LRESULT CALLBACK Engine::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        if (g_engineInstance && g_engineInstance->m_inputManager) {
            g_engineInstance->m_inputManager->ProcessMessage(uMsg, wParam, lParam);
        }

        switch (uMsg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (g_engineInstance && g_engineInstance->m_renderer) {
                g_engineInstance->m_width = LOWORD(lParam);
                g_engineInstance->m_height = HIWORD(lParam);
                g_engineInstance->m_renderer->OnResize(LOWORD(lParam), HIWORD(lParam));
            }
            return 0;
        }

        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    bool Engine::Initialize(HINSTANCE hInstance, int width, int height, const std::string& title) {
        m_hInstance = hInstance;
        m_width = width;
        m_height = height;

        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = hInstance;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"VoxelEngineClass";

        if (!RegisterClassEx(&wc)) {
            return false;
        }

        RECT rect = { 0, 0, width, height };
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

        std::wstring wtitle(title.begin(), title.end());

        m_hwnd = CreateWindowEx(0, L"VoxelEngineClass", wtitle.c_str(), WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
            rect.bottom - rect.top, nullptr, nullptr, hInstance, nullptr);

        if (!m_hwnd) {
            return false;
        }

        ShowWindow(m_hwnd, SW_SHOW);

        m_inputManager = std::make_unique<Input::InputManager>();
        m_camera = std::make_unique<Camera::Camera>(Math::Vec3(0.0f, 100.0f, 0.0f));
        m_renderer = std::make_unique<Rendering::Renderer>();

        if (!m_renderer->Initialize(m_hwnd, width, height)) {
            return false;
        }

        m_world = std::make_unique<World::World>(m_renderer.get());
        m_world->Initialize();

        m_running = true;
        m_lastFrameTime = GetTime();

        return true;
    }

    void Engine::Run() {
        MSG msg = {};

        while (m_running) {
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    m_running = false;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            if (m_running) {
                double currentTime = GetTime();
                m_deltaTime = currentTime - m_lastFrameTime;
                m_lastFrameTime = currentTime;

                ProcessInput();
                Update();
                Render();
            }
        }
    }

    void Engine::ProcessInput() {
        m_inputManager->Update();

        float speed = 20.0f * static_cast<float>(m_deltaTime);

        if (m_inputManager->IsKeyDown('W')) {
            m_camera->MoveForward(speed);
        }
        if (m_inputManager->IsKeyDown('S')) {
            m_camera->MoveForward(-speed);
        }
        if (m_inputManager->IsKeyDown('A')) {
            m_camera->MoveRight(-speed);
        }
        if (m_inputManager->IsKeyDown('D')) {
            m_camera->MoveRight(speed);
        }
        if (m_inputManager->IsKeyDown(VK_SPACE)) {
            m_camera->MoveUp(speed);
        }
        if (m_inputManager->IsKeyDown(VK_SHIFT)) {
            m_camera->MoveUp(-speed);
        }

        auto mouseDelta = m_inputManager->GetMouseDelta();
        if (mouseDelta.x != 0 || mouseDelta.y != 0) {
            m_camera->Rotate(mouseDelta.x * 0.002f, mouseDelta.y * 0.002f);
        }
    }

    void Engine::Update() {
        m_camera->Update();
        m_world->Update(m_camera->GetPosition(), static_cast<float>(m_deltaTime));
    }

    void Engine::Render() {
        m_renderer->BeginFrame();
        m_world->Render(m_camera.get());
        m_renderer->EndFrame();
    }

    void Engine::Shutdown() {
        if (m_world) {
            m_world->Shutdown();
        }
        if (m_renderer) {
            m_renderer->Shutdown();
        }
        if (m_hwnd) {
            DestroyWindow(m_hwnd);
        }
    }

    double Engine::GetTime() {
        static auto start = std::chrono::high_resolution_clock::now();
        auto now = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double>(now - start).count();
    }
}