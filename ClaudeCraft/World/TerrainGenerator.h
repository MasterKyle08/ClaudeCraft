#pragma once

#include <cstdint>

namespace World {
    class TerrainGenerator {
    private:
        uint32_t m_seed;

        float Noise2D(float x, float z) const;
        float PerlinNoise(float x, float z) const;
        float FractalNoise(float x, float z, int octaves, float persistence) const;

        uint32_t Hash(uint32_t x) const;
        float Lerp(float a, float b, float t) const;
        float Fade(float t) const;

    public:
        TerrainGenerator(uint32_t seed = 12345);

        int GetHeight(int x, int z) const;
        float GetDensity(int x, int y, int z) const;
    };
}