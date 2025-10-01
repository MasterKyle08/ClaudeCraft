#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <cmath>
#include <algorithm>

#undef min
#undef max

namespace Math {
    struct Vec2 {
        float x, y;

        Vec2() : x(0), y(0) {}
        Vec2(float x, float y) : x(x), y(y) {}

        Vec2 operator+(const Vec2& other) const { return Vec2(x + other.x, y + other.y); }
        Vec2 operator-(const Vec2& other) const { return Vec2(x - other.x, y - other.y); }
        Vec2 operator*(float scalar) const { return Vec2(x * scalar, y * scalar); }
    };

    struct Vec3 {
        float x, y, z;

        Vec3() : x(0), y(0), z(0) {}
        Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

        Vec3 operator+(const Vec3& other) const { return Vec3(x + other.x, y + other.y, z + other.z); }
        Vec3 operator-(const Vec3& other) const { return Vec3(x - other.x, y - other.y, z - other.z); }
        Vec3 operator*(float scalar) const { return Vec3(x * scalar, y * scalar, z * scalar); }
        Vec3 operator/(float scalar) const { return Vec3(x / scalar, y / scalar, z / scalar); }

        float Length() const { return std::sqrt(x * x + y * y + z * z); }
        Vec3 Normalize() const {
            float len = Length();
            return len > 0 ? Vec3(x / len, y / len, z / len) : Vec3(0, 0, 0);
        }

        static Vec3 Cross(const Vec3& a, const Vec3& b) {
            return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
        }

        static float Dot(const Vec3& a, const Vec3& b) {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }
    };

    struct Vec4 {
        float x, y, z, w;

        Vec4() : x(0), y(0), z(0), w(0) {}
        Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    };

    struct Mat4 {
        float m[16];

        Mat4() {
            for (int i = 0; i < 16; i++) m[i] = 0;
        }

        static Mat4 Identity() {
            Mat4 mat;
            mat.m[0] = mat.m[5] = mat.m[10] = mat.m[15] = 1.0f;
            return mat;
        }

        static Mat4 Perspective(float fov, float aspect, float nearPlane, float farPlane) {
            Mat4 mat;
            float tanHalfFov = std::tan(fov / 2.0f);
            mat.m[0] = 1.0f / (aspect * tanHalfFov);
            mat.m[5] = 1.0f / tanHalfFov;
            mat.m[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
            mat.m[11] = -1.0f;
            mat.m[14] = -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);
            return mat;
        }

        static Mat4 LookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
            Vec3 f = (center - eye).Normalize();
            Vec3 s = Vec3::Cross(f, up).Normalize();
            Vec3 u = Vec3::Cross(s, f);

            Mat4 mat = Identity();
            mat.m[0] = s.x;
            mat.m[4] = s.y;
            mat.m[8] = s.z;
            mat.m[1] = u.x;
            mat.m[5] = u.y;
            mat.m[9] = u.z;
            mat.m[2] = -f.x;
            mat.m[6] = -f.y;
            mat.m[10] = -f.z;
            mat.m[12] = -Vec3::Dot(s, eye);
            mat.m[13] = -Vec3::Dot(u, eye);
            mat.m[14] = Vec3::Dot(f, eye);
            mat.m[15] = 1.0f;
            return mat;
        }

        Mat4 operator*(const Mat4& other) const {
            Mat4 result;
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    result.m[i * 4 + j] = 0;
                    for (int k = 0; k < 4; k++) {
                        result.m[i * 4 + j] += m[i * 4 + k] * other.m[k * 4 + j];
                    }
                }
            }
            return result;
        }
    };

    struct IVec3 {
        int x, y, z;

        IVec3() : x(0), y(0), z(0) {}
        IVec3(int x, int y, int z) : x(x), y(y), z(z) {}

        bool operator==(const IVec3& other) const {
            return x == other.x && y == other.y && z == other.z;
        }

        bool operator!=(const IVec3& other) const {
            return !(*this == other);
        }
    };

    inline int FloorToInt(float value) {
        return static_cast<int>(std::floor(value));
    }

    inline float Clamp(float value, float minVal, float maxVal) {
        return (std::max)(minVal, (std::min)(maxVal, value));
    }
}