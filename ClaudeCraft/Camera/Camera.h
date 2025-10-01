#pragma once

#include "../Math/MathTypes.h"

namespace Camera {
    class Camera {
    private:
        Math::Vec3 m_position;
        Math::Vec3 m_front;
        Math::Vec3 m_up;
        Math::Vec3 m_right;
        Math::Vec3 m_worldUp;

        float m_yaw;
        float m_pitch;

        Math::Mat4 m_viewMatrix;
        Math::Mat4 m_projectionMatrix;

        void UpdateVectors();

    public:
        Camera(const Math::Vec3& position);

        void Update();
        void SetProjection(float fov, float aspect, float near, float far);

        void MoveForward(float distance);
        void MoveRight(float distance);
        void MoveUp(float distance);
        void Rotate(float yaw, float pitch);

        const Math::Vec3& GetPosition() const { return m_position; }
        const Math::Vec3& GetFront() const { return m_front; }
        const Math::Mat4& GetViewMatrix() const { return m_viewMatrix; }
        const Math::Mat4& GetProjectionMatrix() const { return m_projectionMatrix; }
    };
}