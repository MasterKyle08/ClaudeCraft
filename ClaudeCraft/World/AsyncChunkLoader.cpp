#include "AsyncChunkLoader.h"
#include "SpatialHash.h"

namespace World {
    AsyncChunkLoader::AsyncChunkLoader(int numThreads) : m_shutdown(false) {
        for (int i = 0; i < numThreads; i++) {
            m_workers.emplace_back(&AsyncChunkLoader::WorkerFunction, this);
        }
    }

    AsyncChunkLoader::~AsyncChunkLoader() {
        Shutdown();
    }

    void AsyncChunkLoader::SetGenerateCallback(std::function<void(Chunk*)> callback) {
        m_generateCallback = callback;
    }

    int AsyncChunkLoader::CalculatePriority(const Math::IVec3& chunkPos, const Math::IVec3& playerPos) {
        float dist = SpatialHash::Distance2D(chunkPos, playerPos);
        return static_cast<int>(1000.0f - dist);
    }

    void AsyncChunkLoader::RequestChunk(const Math::IVec3& position, const Math::IVec3& playerPos) {
        ChunkLoadRequest request;
        request.position = position;
        request.priority = CalculatePriority(position, playerPos);

        {
            std::lock_guard<std::mutex> lock(m_loadMutex);
            m_loadQueue.push(request);
        }

        m_loadCV.notify_one();
    }

    bool AsyncChunkLoader::GetGeneratedChunk(Chunk*& chunk) {
        std::lock_guard<std::mutex> lock(m_generatedMutex);

        if (m_generatedChunks.empty()) {
            return false;
        }

        chunk = m_generatedChunks.front();
        m_generatedChunks.pop();
        return true;
    }

    void AsyncChunkLoader::WorkerFunction() {
        while (!m_shutdown) {
            ChunkLoadRequest request;

            {
                std::unique_lock<std::mutex> lock(m_loadMutex);
                m_loadCV.wait(lock, [this] {
                    return !m_loadQueue.empty() || m_shutdown;
                    });

                if (m_shutdown) break;

                if (!m_loadQueue.empty()) {
                    request = m_loadQueue.top();
                    m_loadQueue.pop();
                }
            }

            Chunk* chunk = new Chunk(request.position);

            if (m_generateCallback) {
                m_generateCallback(chunk);
            }

            {
                std::lock_guard<std::mutex> lock(m_generatedMutex);
                m_generatedChunks.push(chunk);
            }
        }
    }

    void AsyncChunkLoader::Clear() {
        {
            std::lock_guard<std::mutex> lock(m_loadMutex);
            while (!m_loadQueue.empty()) {
                m_loadQueue.pop();
            }
        }

        {
            std::lock_guard<std::mutex> lock(m_generatedMutex);
            while (!m_generatedChunks.empty()) {
                delete m_generatedChunks.front();
                m_generatedChunks.pop();
            }
        }
    }

    void AsyncChunkLoader::Shutdown() {
        m_shutdown = true;
        m_loadCV.notify_all();

        for (auto& worker : m_workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }

        Clear();
    }
}