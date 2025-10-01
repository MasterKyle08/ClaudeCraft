#pragma once

#include "../Math/MathTypes.h"

namespace Rendering {
    struct Plane {
        Math::Vec3 normal;
        float distance;

        Plane() : normal(0, 0, 0), distance(0) {}

        float DistanceToPoint(const Math::Vec3& point) const {
            return Math::Vec3::Dot(normal, point) + distance;
        }
    };

    struct AABB {
        Math::Vec3 min;
        Math::Vec3 max;

        AABB() : min(0, 0, 0), max(0, 0, 0) {}
        AABB(const Math::Vec3& min, const Math::Vec3& max) : min(min), max(max) {}

        Math::Vec3 GetCenter() const {
            return (min + max) * 0.5f;
        }

        Math::Vec3 GetExtents() const {
            return (max - min) * 0.5f;
        }
    };

    class Frustum {
    private:
        Plane m_planes[6];

    public:
        Frustum();

        void Extract(const Math::Mat4& viewProjection);
        bool IsAABBVisible(const AABB& aabb) const;
        bool IsSphereVisible(const Math::Vec3& center, float radius) const;
    };
}