#include "Frustum.h"

namespace Rendering {
    Frustum::Frustum() {}

    void Frustum::Extract(const Math::Mat4& viewProjection) {
        const float* m = viewProjection.m;

        m_planes[0].normal.x = m[3] + m[0];
        m_planes[0].normal.y = m[7] + m[4];
        m_planes[0].normal.z = m[11] + m[8];
        m_planes[0].distance = m[15] + m[12];

        m_planes[1].normal.x = m[3] - m[0];
        m_planes[1].normal.y = m[7] - m[4];
        m_planes[1].normal.z = m[11] - m[8];
        m_planes[1].distance = m[15] - m[12];

        m_planes[2].normal.x = m[3] - m[1];
        m_planes[2].normal.y = m[7] - m[5];
        m_planes[2].normal.z = m[11] - m[9];
        m_planes[2].distance = m[15] - m[13];

        m_planes[3].normal.x = m[3] + m[1];
        m_planes[3].normal.y = m[7] + m[5];
        m_planes[3].normal.z = m[11] + m[9];
        m_planes[3].distance = m[15] + m[13];

        m_planes[4].normal.x = m[3] + m[2];
        m_planes[4].normal.y = m[7] + m[6];
        m_planes[4].normal.z = m[11] + m[10];
        m_planes[4].distance = m[15] + m[14];

        m_planes[5].normal.x = m[3] - m[2];
        m_planes[5].normal.y = m[7] - m[6];
        m_planes[5].normal.z = m[11] - m[10];
        m_planes[5].distance = m[15] - m[14];

        for (int i = 0; i < 6; i++) {
            float length = m_planes[i].normal.Length();
            if (length > 0.0f) {
                m_planes[i].normal = m_planes[i].normal / length;
                m_planes[i].distance /= length;
            }
        }
    }

    bool Frustum::IsAABBVisible(const AABB& aabb) const {
        for (int i = 0; i < 6; i++) {
            Math::Vec3 positive(
                m_planes[i].normal.x > 0 ? aabb.max.x : aabb.min.x,
                m_planes[i].normal.y > 0 ? aabb.max.y : aabb.min.y,
                m_planes[i].normal.z > 0 ? aabb.max.z : aabb.min.z
            );

            if (m_planes[i].DistanceToPoint(positive) < 0) {
                return false;
            }
        }
        return true;
    }

    bool Frustum::IsSphereVisible(const Math::Vec3& center, float radius) const {
        for (int i = 0; i < 6; i++) {
            if (m_planes[i].DistanceToPoint(center) < -radius) {
                return false;
            }
        }
        return true;
    }
}