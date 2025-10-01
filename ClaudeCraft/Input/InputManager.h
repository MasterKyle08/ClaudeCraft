#pragma once

#include <Windows.h>
#include "../Math/MathTypes.h"

namespace Input {
    class InputManager {
    private:
        bool m_keys[256];
        bool m_prevKeys[256];
        Math::Vec2 m_mousePosition;
        Math::Vec2 m_prevMousePosition;
        Math::Vec2 m_mouseDelta;
        bool m_firstMouse;

    public:
        InputManager();

        void Update();
        void ProcessMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);

        bool IsKeyDown(int key) const;
        bool IsKeyPressed(int key) const;
        bool IsKeyReleased(int key) const;

        Math::Vec2 GetMousePosition() const;
        Math::Vec2 GetMouseDelta() const;
    };
}