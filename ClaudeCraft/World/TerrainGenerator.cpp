#include "TerrainGenerator.h"
#include <cmath>
#include <algorithm>
#include "Chunk.h"

namespace World {
    TerrainGenerator::TerrainGenerator(uint32_t seed) : m_seed(seed) {}

    uint32_t TerrainGenerator::Hash(uint32_t x) const {
        x = ((x >> 16) ^ x) * 0x45d9f3b;
        x = ((x >> 16) ^ x) * 0x45d9f3b;
        x = (x >> 16) ^ x;
        return x;
    }

    float TerrainGenerator::Lerp(float a, float b, float t) const {
        return a + t * (b - a);
    }

    float TerrainGenerator::Fade(float t) const {
        return t * t * t * (t * (t * 6 - 15) + 10);
    }

    float TerrainGenerator::Noise2D(float x, float z) const {
        int x0 = static_cast<int>(std::floor(x));
        int z0 = static_cast<int>(std::floor(z));
        int x1 = x0 + 1;
        int z1 = z0 + 1;

        float fx = x - x0;
        float fz = z - z0;

        uint32_t h00 = Hash(m_seed + x0 + Hash(z0));
        uint32_t h10 = Hash(m_seed + x1 + Hash(z0));
        uint32_t h01 = Hash(m_seed + x0 + Hash(z1));
        uint32_t h11 = Hash(m_seed + x1 + Hash(z1));

        float v00 = (h00 % 1000) / 1000.0f;
        float v10 = (h10 % 1000) / 1000.0f;
        float v01 = (h01 % 1000) / 1000.0f;
        float v11 = (h11 % 1000) / 1000.0f;

        float u = Fade(fx);
        float v = Fade(fz);

        float x0z0 = Lerp(v00, v10, u);
        float x1z0 = Lerp(v01, v11, u);

        return Lerp(x0z0, x1z0, v);
    }

    float TerrainGenerator::PerlinNoise(float x, float z) const {
        return Noise2D(x, z) * 2.0f - 1.0f;
    }

    float TerrainGenerator::FractalNoise(float x, float z, int octaves, float persistence) const {
        float total = 0.0f;
        float frequency = 1.0f;
        float amplitude = 1.0f;
        float maxValue = 0.0f;

        for (int i = 0; i < octaves; i++) {
            total += PerlinNoise(x * frequency, z * frequency) * amplitude;
            maxValue += amplitude;
            amplitude *= persistence;
            frequency *= 2.0f;
        }

        return total / maxValue;
    }

    int TerrainGenerator::GetHeight(int x, int z) const {
        float scale = 0.003f;
        float continentalness = FractalNoise(x * scale * 0.5f, z * scale * 0.5f, 4, 0.5f);
        float erosion = FractalNoise(x * scale, z * scale, 6, 0.5f);
        float peaks = FractalNoise(x * scale * 2.0f, z * scale * 2.0f, 4, 0.6f);

        float baseHeight = 64.0f;
        float height = baseHeight;

        height += continentalness * 40.0f;
        height += erosion * 20.0f;
        height += peaks * 15.0f;

        return static_cast<int>(std::max(1.0f, std::min(height, static_cast<float>(CHUNK_HEIGHT - 10))));
    }

    float TerrainGenerator::GetDensity(int x, int y, int z) const {
        int surfaceHeight = GetHeight(x, z);
        return static_cast<float>(surfaceHeight - y);
    }
}