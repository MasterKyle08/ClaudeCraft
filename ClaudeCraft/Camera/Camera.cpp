#include "Camera.h"
#include <algorithm>

namespace Camera {
    Camera::Camera(const Math::Vec3& position)
        : m_position(position), m_worldUp(0, 1, 0), m_yaw(-90.0f), m_pitch(0.0f) {
        UpdateVectors();
        SetProjection(1.22f, 16.0f / 9.0f, 0.1f, 1000.0f);
    }

    void Camera::Update() {
        m_viewMatrix = Math::Mat4::LookAt(m_position, m_position + m_front, m_up);
    }

    void Camera::SetProjection(float fov, float aspect, float near, float far) {
        m_projectionMatrix = Math::Mat4::Perspective(fov, aspect, near, far);
    }

    void Camera::MoveForward(float distance) {
        m_position = m_position + m_front * distance;
    }

    void Camera::MoveRight(float distance) {
        m_position = m_position + m_right * distance;
    }

    void Camera::MoveUp(float distance) {
        m_position = m_position + m_worldUp * distance;
    }

    void Camera::Rotate(float yaw, float pitch) {
        m_yaw += yaw * 50.0f;
        m_pitch -= pitch * 50.0f;

        m_pitch = std::max(-89.0f, std::min(89.0f, m_pitch));

        UpdateVectors();
    }

    void Camera::UpdateVectors() {
        Math::Vec3 front;
        front.x = std::cos(m_yaw * 0.0174533f) * std::cos(m_pitch * 0.0174533f);
        front.y = std::sin(m_pitch * 0.0174533f);
        front.z = std::sin(m_yaw * 0.0174533f) * std::cos(m_pitch * 0.0174533f);
        m_front = front.Normalize();

        m_right = Math::Vec3::Cross(m_front, m_worldUp).Normalize();
        m_up = Math::Vec3::Cross(m_right, m_front).Normalize();
    }
}