#include "InputManager.h"

namespace Input {
    InputManager::InputManager() : m_mousePosition(0, 0), m_prevMousePosition(0, 0),
        m_mouseDelta(0, 0), m_firstMouse(true) {
        for (int i = 0; i < 256; i++) {
            m_keys[i] = false;
            m_prevKeys[i] = false;
        }
    }

    void InputManager::Update() {
        for (int i = 0; i < 256; i++) {
            m_prevKeys[i] = m_keys[i];
        }

        m_prevMousePosition = m_mousePosition;

        POINT cursorPos;
        if (GetCursorPos(&cursorPos)) {
            if (m_firstMouse) {
                m_prevMousePosition = Math::Vec2(static_cast<float>(cursorPos.x),
                    static_cast<float>(cursorPos.y));
                m_firstMouse = false;
            }
            m_mousePosition = Math::Vec2(static_cast<float>(cursorPos.x),
                static_cast<float>(cursorPos.y));
        }

        m_mouseDelta = m_mousePosition - m_prevMousePosition;
    }

    void InputManager::ProcessMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
        switch (uMsg) {
        case WM_KEYDOWN:
            if (wParam < 256) {
                m_keys[wParam] = true;
            }
            break;
        case WM_KEYUP:
            if (wParam < 256) {
                m_keys[wParam] = false;
            }
            break;
        }
    }

    bool InputManager::IsKeyDown(int key) const {
        if (key < 0 || key >= 256) return false;
        return m_keys[key];
    }

    bool InputManager::IsKeyPressed(int key) const {
        if (key < 0 || key >= 256) return false;
        return m_keys[key] && !m_prevKeys[key];
    }

    bool InputManager::IsKeyReleased(int key) const {
        if (key < 0 || key >= 256) return false;
        return !m_keys[key] && m_prevKeys[key];
    }

    Math::Vec2 InputManager::GetMousePosition() const {
        return m_mousePosition;
    }

    Math::Vec2 InputManager::GetMouseDelta() const {
        return m_mouseDelta;
    }
}