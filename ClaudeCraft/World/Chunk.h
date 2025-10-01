#pragma once

#include "Block.h"
#include "../Math/MathTypes.h"
#include "../Rendering/Renderer.h"
#include <vector>
#include <memory>
#include <atomic>

namespace World {
    constexpr int CHUNK_SIZE = 32;
    constexpr int CHUNK_HEIGHT = 256;
    constexpr int CHUNK_VOLUME = CHUNK_SIZE * CHUNK_HEIGHT * CHUNK_SIZE;

    class Chunk {
    private:
        Block m_blocks[CHUNK_VOLUME];
        Math::IVec3 m_position;

        std::vector<Rendering::Vertex> m_vertices;
        std::vector<uint32_t> m_indices;

        ComPtr<ID3D11Buffer> m_vertexBuffer;
        ComPtr<ID3D11Buffer> m_indexBuffer;
        uint32_t m_indexCount;

        std::atomic<bool> m_meshDirty;
        std::atomic<bool> m_meshBuilding;
        std::atomic<bool> m_meshReady;

        void BuildGreedyMesh();
        float CalculateAO(int side, int corner1, int corner2);

    public:
        Chunk(const Math::IVec3& position);

        void SetBlock(int x, int y, int z, BlockType type);
        Block GetBlock(int x, int y, int z) const;
        Block GetBlockSafe(int x, int y, int z) const;

        void GenerateTerrain(class TerrainGenerator* generator);
        void BuildMesh();
        void UploadMesh(Rendering::Renderer* renderer);
        void Render(Rendering::Renderer* renderer);

        const Math::IVec3& GetPosition() const { return m_position; }
        bool IsMeshDirty() const { return m_meshDirty; }
        bool IsMeshBuilding() const { return m_meshBuilding; }
        bool IsMeshReady() const { return m_meshReady; }
        void SetMeshDirty() { m_meshDirty = true; }

        static int GetBlockIndex(int x, int y, int z);
    };
}