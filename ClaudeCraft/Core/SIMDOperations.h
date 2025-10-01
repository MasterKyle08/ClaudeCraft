#pragma once

#include <immintrin.h>
#include <cstdint>
#include <intrin0.inl.h>

namespace Engine {
    class SIMDOperations {
    public:
        static inline void ZeroMemory256(void* dest, size_t size) {
            uint8_t* ptr = static_cast<uint8_t*>(dest);
            size_t i = 0;

            __m256i zero = _mm256_setzero_si256();

            for (; i + 32 <= size; i += 32) {
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(ptr + i), zero);
            }

            for (; i < size; i++) {
                ptr[i] = 0;
            }
        }

        static inline void CopyMemory256(void* dest, const void* src, size_t size) {
            uint8_t* d = static_cast<uint8_t*>(dest);
            const uint8_t* s = static_cast<const uint8_t*>(src);
            size_t i = 0;

            for (; i + 32 <= size; i += 32) {
                __m256i data = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s + i));
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(d + i), data);
            }

            for (; i < size; i++) {
                d[i] = s[i];
            }
        }

        static inline int CountNonZero256(const uint32_t* data, size_t count) {
            int result = 0;
            size_t i = 0;

            __m256i zero = _mm256_setzero_si256();

            for (; i + 8 <= count; i += 8) {
                __m256i values = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + i));
                __m256i cmp = _mm256_cmpeq_epi32(values, zero);
                int mask = _mm256_movemask_epi8(cmp);
                result += __popcnt(~mask) / 4;
            }

            for (; i < count; i++) {
                if (data[i] != 0) result++;
            }

            return result;
        }

        static inline void AddVectors(float* result, const float* a, const float* b, size_t count) {
            size_t i = 0;

            for (; i + 8 <= count; i += 8) {
                __m256 va = _mm256_loadu_ps(a + i);
                __m256 vb = _mm256_loadu_ps(b + i);
                __m256 vr = _mm256_add_ps(va, vb);
                _mm256_storeu_ps(result + i, vr);
            }

            for (; i < count; i++) {
                result[i] = a[i] + b[i];
            }
        }

        static inline void MultiplyScalar(float* result, const float* data, float scalar, size_t count) {
            size_t i = 0;

            __m256 vs = _mm256_set1_ps(scalar);

            for (; i + 8 <= count; i += 8) {
                __m256 vd = _mm256_loadu_ps(data + i);
                __m256 vr = _mm256_mul_ps(vd, vs);
                _mm256_storeu_ps(result + i, vr);
            }

            for (; i < count; i++) {
                result[i] = data[i] * scalar;
            }
        }

        static inline float DotProduct(const float* a, const float* b, size_t count) {
            float result = 0.0f;
            size_t i = 0;

            __m256 sum = _mm256_setzero_ps();

            for (; i + 8 <= count; i += 8) {
                __m256 va = _mm256_loadu_ps(a + i);
                __m256 vb = _mm256_loadu_ps(b + i);
                __m256 prod = _mm256_mul_ps(va, vb);
                sum = _mm256_add_ps(sum, prod);
            }

            float temp[8];
            _mm256_storeu_ps(temp, sum);
            for (int j = 0; j < 8; j++) {
                result += temp[j];
            }

            for (; i < count; i++) {
                result += a[i] * b[i];
            }

            return result;
        }

        static inline void TransformVertices(
            float* output,
            const float* input,
            const float* matrix,
            size_t vertexCount
        ) {
            for (size_t i = 0; i < vertexCount; i++) {
                size_t inOffset = i * 3;
                size_t outOffset = i * 4;

                float x = input[inOffset];
                float y = input[inOffset + 1];
                float z = input[inOffset + 2];

                output[outOffset] = matrix[0] * x + matrix[4] * y + matrix[8] * z + matrix[12];
                output[outOffset + 1] = matrix[1] * x + matrix[5] * y + matrix[9] * z + matrix[13];
                output[outOffset + 2] = matrix[2] * x + matrix[6] * y + matrix[10] * z + matrix[14];
                output[outOffset + 3] = matrix[3] * x + matrix[7] * y + matrix[11] * z + matrix[15];
            }
        }
    };
}