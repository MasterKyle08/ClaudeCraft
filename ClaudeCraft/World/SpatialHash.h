#pragma once

#include "../Math/MathTypes.h"
#include <cstdint>

namespace World {
    class SpatialHash {
    public:
        static inline size_t HashCoord(const Math::IVec3& coord) {
            const uint32_t p1 = 73856093;
            const uint32_t p2 = 19349663;
            const uint32_t p3 = 83492791;

            uint32_t x = static_cast<uint32_t>(coord.x) * p1;
            uint32_t y = static_cast<uint32_t>(coord.y) * p2;
            uint32_t z = static_cast<uint32_t>(coord.z) * p3;

            return static_cast<size_t>(x ^ y ^ z);
        }

        static inline size_t HashCoord2D(int x, int z) {
            const uint32_t p1 = 73856093;
            const uint32_t p3 = 83492791;

            uint32_t hx = static_cast<uint32_t>(x) * p1;
            uint32_t hz = static_cast<uint32_t>(z) * p3;

            return static_cast<size_t>(hx ^ hz);
        }

        static inline Math::IVec3 WorldToChunk(float x, float y, float z, int chunkSize) {
            return Math::IVec3(
                Math::FloorToInt(x / chunkSize),
                Math::FloorToInt(y / chunkSize),
                Math::FloorToInt(z / chunkSize)
            );
        }

        static inline Math::IVec3 WorldToLocal(float x, float y, float z, int chunkSize) {
            int cx = Math::FloorToInt(x / chunkSize);
            int cy = Math::FloorToInt(y / chunkSize);
            int cz = Math::FloorToInt(z / chunkSize);

            int lx = static_cast<int>(x) - cx * chunkSize;
            int ly = static_cast<int>(y) - cy * chunkSize;
            int lz = static_cast<int>(z) - cz * chunkSize;

            if (lx < 0) lx += chunkSize;
            if (ly < 0) ly += chunkSize;
            if (lz < 0) lz += chunkSize;

            return Math::IVec3(lx, ly, lz);
        }

        static inline float Distance2D(const Math::IVec3& a, const Math::IVec3& b) {
            float dx = static_cast<float>(a.x - b.x);
            float dz = static_cast<float>(a.z - b.z);
            return std::sqrt(dx * dx + dz * dz);
        }

        static inline float Distance3D(const Math::IVec3& a, const Math::IVec3& b) {
            float dx = static_cast<float>(a.x - b.x);
            float dy = static_cast<float>(a.y - b.y);
            float dz = static_cast<float>(a.z - b.z);
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    };
}