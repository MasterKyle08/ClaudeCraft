#include "LODManager.h"

namespace World {
    LODManager::LODManager() {}

    LODLevel LODManager::DetermineLOD(float distance) const {
        if (distance < m_settings.highDistance) {
            return LODLevel::High;
        }
        else if (distance < m_settings.mediumDistance) {
            return LODLevel::Medium;
        }
        else if (distance < m_settings.lowDistance) {
            return LODLevel::Low;
        }
        else {
            return LODLevel::VeryLow;
        }
    }

    int LODManager::GetLODSubdivision(LODLevel level) const {
        switch (level) {
        case LODLevel::High: return 1;
        case LODLevel::Medium: return 2;
        case LODLevel::Low: return 4;
        case LODLevel::VeryLow: return 8;
        default: return 1;
        }
    }

    bool LODManager::ShouldRenderChunk(float distance, LODLevel currentLOD) const {
        LODLevel requiredLOD = DetermineLOD(distance);
        return static_cast<int>(currentLOD) >= static_cast<int>(requiredLOD);
    }

    void LODManager::SetSettings(const LODSettings& settings) {
        m_settings = settings;
    }
}