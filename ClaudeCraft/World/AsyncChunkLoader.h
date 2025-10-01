#pragma once

#include "Chunk.h"
#include "../Math/MathTypes.h"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <functional>

namespace World {
    struct ChunkLoadRequest {
        Math::IVec3 position;
        int priority;

        bool operator<(const ChunkLoadRequest& other) const {
            return priority < other.priority;
        }
    };

    class AsyncChunkLoader {
    private:
        std::priority_queue<ChunkLoadRequest> m_loadQueue;
        std::queue<Chunk*> m_generatedChunks;
        std::mutex m_loadMutex;
        std::mutex m_generatedMutex;
        std::condition_variable m_loadCV;
        std::vector<std::thread> m_workers;
        bool m_shutdown;

        std::function<void(Chunk*)> m_generateCallback;

        void WorkerFunction();
        int CalculatePriority(const Math::IVec3& chunkPos, const Math::IVec3& playerPos);

    public:
        AsyncChunkLoader(int numThreads = 4);
        ~AsyncChunkLoader();

        void SetGenerateCallback(std::function<void(Chunk*)> callback);
        void RequestChunk(const Math::IVec3& position, const Math::IVec3& playerPos);
        bool GetGeneratedChunk(Chunk*& chunk);
        void Clear();
        void Shutdown();
    };
}