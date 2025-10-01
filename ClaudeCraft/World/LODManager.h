#pragma once

#include "../Math/MathTypes.h"
#include <vector>

namespace World {
    enum class LODLevel {
        High = 0,
        Medium = 1,
        Low = 2,
        VeryLow = 3
    };

    struct LODSettings {
        float highDistance;
        float mediumDistance;
        float lowDistance;
        float veryLowDistance;

        LODSettings()
            : highDistance(128.0f), mediumDistance(256.0f),
            lowDistance(384.0f), veryLowDistance(512.0f) {}
    };

    class LODManager {
    private:
        LODSettings m_settings;

    public:
        LODManager();

        LODLevel DetermineLOD(float distance) const;
        int GetLODSubdivision(LODLevel level) const;
        bool ShouldRenderChunk(float distance, LODLevel currentLOD) const;

        void SetSettings(const LODSettings& settings);
        const LODSettings& GetSettings() const { return m_settings; }
    };
}