#pragma once

#include "Chunk.h"
#include "TerrainGenerator.h"
#include "../Math/MathTypes.h"
#include "../Rendering/Renderer.h"
#include "../Camera/Camera.h"
#include <unordered_map>
#include <memory>
#include <vector>
#include <mutex>
#include <thread>
#include <queue>
#include <condition_variable>

namespace World {
    struct ChunkCoordHash {
        size_t operator()(const Math::IVec3& coord) const {
            size_t h1 = std::hash<int>()(coord.x);
            size_t h2 = std::hash<int>()(coord.y);
            size_t h3 = std::hash<int>()(coord.z);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };

    class World {
    private:
        std::unordered_map<Math::IVec3, std::unique_ptr<Chunk>, ChunkCoordHash> m_chunks;
        std::unique_ptr<TerrainGenerator> m_generator;
        Rendering::Renderer* m_renderer;

        std::vector<std::thread> m_workerThreads;
        std::queue<Chunk*> m_meshBuildQueue;
        std::queue<Chunk*> m_uploadQueue;
        std::mutex m_buildQueueMutex;
        std::mutex m_uploadQueueMutex;
        std::condition_variable m_buildQueueCV;
        bool m_shutdown;

        int m_renderDistance;
        Math::IVec3 m_lastPlayerChunk;

        void WorkerThread();
        void UpdateChunks(const Math::Vec3& playerPosition);
        void ProcessUploadQueue();
        Math::IVec3 WorldToChunkCoord(const Math::Vec3& worldPos);

    public:
        World(Rendering::Renderer* renderer);
        ~World();

        void Initialize();
        void Update(const Math::Vec3& playerPosition, float deltaTime);
        void Render(Camera::Camera* camera);
        void Shutdown();

        Chunk* GetChunk(const Math::IVec3& coord);
        Chunk* GetOrCreateChunk(const Math::IVec3& coord);
        Block GetBlock(int x, int y, int z);
        void SetBlock(int x, int y, int z, BlockType type);
    };
}