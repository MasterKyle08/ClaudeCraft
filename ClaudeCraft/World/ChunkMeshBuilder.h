#pragma once

#include "Chunk.h"
#include "../Rendering/Renderer.h"
#include <vector>

namespace World {
    class ChunkMeshBuilder {
    private:
        struct MergedQuad {
            int x, y, z;
            int width, height;
            int direction;
            BlockType type;
        };

        static void BuildFace(
            std::vector<Rendering::Vertex>& vertices,
            std::vector<uint32_t>& indices,
            const MergedQuad& quad,
            const Math::IVec3& chunkPos
        );

        static float CalculateAO(
            const Chunk* chunk,
            int x, int y, int z,
            int direction,
            int corner
        );

        static bool IsFaceVisible(
            const Chunk* chunk,
            const Chunk* neighbors[6],
            int x, int y, int z,
            int direction
        );

    public:
        static void BuildMesh(
            Chunk* chunk,
            const Chunk* neighbors[6],
            std::vector<Rendering::Vertex>& vertices,
            std::vector<uint32_t>& indices
        );

        static void BuildGreedyMesh(
            Chunk* chunk,
            const Chunk* neighbors[6],
            std::vector<Rendering::Vertex>& vertices,
            std::vector<uint32_t>& indices
        );
    };
}