#include "World.h"
#include <algorithm>

namespace World {
    World::World(Rendering::Renderer* renderer)
        : m_renderer(renderer), m_shutdown(false), m_renderDistance(8),
        m_lastPlayerChunk(0, 0, 0) {
        m_generator = std::make_unique<TerrainGenerator>(12345);
    }

    World::~World() {
        Shutdown();
    }

    void World::Initialize() {
        int numThreads = std::max(1u, std::thread::hardware_concurrency() - 1);

        for (int i = 0; i < numThreads; i++) {
            m_workerThreads.emplace_back(&World::WorkerThread, this);
        }

        for (int x = -4; x <= 4; x++) {
            for (int z = -4; z <= 4; z++) {
                Math::IVec3 coord(x, 0, z);
                Chunk* chunk = GetOrCreateChunk(coord);
                chunk->GenerateTerrain(m_generator.get());

                std::lock_guard<std::mutex> lock(m_buildQueueMutex);
                m_meshBuildQueue.push(chunk);
            }
        }
        m_buildQueueCV.notify_all();
    }

    void World::WorkerThread() {
        while (!m_shutdown) {
            Chunk* chunk = nullptr;

            {
                std::unique_lock<std::mutex> lock(m_buildQueueMutex);
                m_buildQueueCV.wait(lock, [this] {
                    return !m_meshBuildQueue.empty() || m_shutdown;
                    });

                if (m_shutdown) break;

                if (!m_meshBuildQueue.empty()) {
                    chunk = m_meshBuildQueue.front();
                    m_meshBuildQueue.pop();
                }
            }

            if (chunk) {
                chunk->BuildMesh();

                std::lock_guard<std::mutex> lock(m_uploadQueueMutex);
                m_uploadQueue.push(chunk);
            }
        }
    }

    void World::Update(const Math::Vec3& playerPosition, float deltaTime) {
        UpdateChunks(playerPosition);
        ProcessUploadQueue();
    }

    Math::IVec3 World::WorldToChunkCoord(const Math::Vec3& worldPos) {
        return Math::IVec3(
            Math::FloorToInt(worldPos.x / CHUNK_SIZE),
            0,
            Math::FloorToInt(worldPos.z / CHUNK_SIZE)
        );
    }

    void World::UpdateChunks(const Math::Vec3& playerPosition) {
        Math::IVec3 playerChunk = WorldToChunkCoord(playerPosition);

        if (playerChunk == m_lastPlayerChunk) {
            return;
        }

        m_lastPlayerChunk = playerChunk;

        std::vector<Math::IVec3> chunksToLoad;

        for (int x = -m_renderDistance; x <= m_renderDistance; x++) {
            for (int z = -m_renderDistance; z <= m_renderDistance; z++) {
                float dist = std::sqrt(static_cast<float>(x * x + z * z));
                if (dist <= m_renderDistance) {
                    Math::IVec3 coord(playerChunk.x + x, 0, playerChunk.z + z);

                    if (m_chunks.find(coord) == m_chunks.end()) {
                        chunksToLoad.push_back(coord);
                    }
                }
            }
        }

        for (const auto& coord : chunksToLoad) {
            Chunk* chunk = GetOrCreateChunk(coord);
            chunk->GenerateTerrain(m_generator.get());

            std::lock_guard<std::mutex> lock(m_buildQueueMutex);
            m_meshBuildQueue.push(chunk);
        }

        if (!chunksToLoad.empty()) {
            m_buildQueueCV.notify_all();
        }

        std::vector<Math::IVec3> chunksToUnload;
        for (const auto& pair : m_chunks) {
            const Math::IVec3& coord = pair.first;
            float dx = static_cast<float>(coord.x - playerChunk.x);
            float dz = static_cast<float>(coord.z - playerChunk.z);
            float dist = std::sqrt(dx * dx + dz * dz);

            if (dist > m_renderDistance + 2) {
                chunksToUnload.push_back(coord);
            }
        }

        for (const auto& coord : chunksToUnload) {
            m_chunks.erase(coord);
        }
    }

    void World::ProcessUploadQueue() {
        std::lock_guard<std::mutex> lock(m_uploadQueueMutex);

        int uploadCount = 0;
        while (!m_uploadQueue.empty() && uploadCount < 4) {
            Chunk* chunk = m_uploadQueue.front();
            m_uploadQueue.pop();

            chunk->UploadMesh(m_renderer);
            uploadCount++;
        }
    }

    void World::Render(Camera::Camera* camera) {
        Math::Mat4 viewProjection = camera->GetProjectionMatrix() * camera->GetViewMatrix();
        m_renderer->UpdateConstantBuffer(viewProjection, camera->GetPosition());

        Math::IVec3 playerChunk = WorldToChunkCoord(camera->GetPosition());

        std::vector<std::pair<float, Chunk*>> sortedChunks;

        for (auto& pair : m_chunks) {
            Chunk* chunk = pair.second.get();

            Math::Vec3 chunkCenter(
                chunk->GetPosition().x * CHUNK_SIZE + CHUNK_SIZE / 2.0f,
                CHUNK_HEIGHT / 2.0f,
                chunk->GetPosition().z * CHUNK_SIZE + CHUNK_SIZE / 2.0f
            );

            Math::Vec3 toChunk = chunkCenter - camera->GetPosition();
            float dist = toChunk.Length();

            sortedChunks.push_back({ dist, chunk });
        }

        std::sort(sortedChunks.begin(), sortedChunks.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });

        for (const auto& pair : sortedChunks) {
            pair.second->Render(m_renderer);
        }
    }

    void World::Shutdown() {
        m_shutdown = true;
        m_buildQueueCV.notify_all();

        for (auto& thread : m_workerThreads) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        m_chunks.clear();
    }

    Chunk* World::GetChunk(const Math::IVec3& coord) {
        auto it = m_chunks.find(coord);
        if (it != m_chunks.end()) {
            return it->second.get();
        }
        return nullptr;
    }

    Chunk* World::GetOrCreateChunk(const Math::IVec3& coord) {
        auto it = m_chunks.find(coord);
        if (it != m_chunks.end()) {
            return it->second.get();
        }

        auto chunk = std::make_unique<Chunk>(coord);
        Chunk* chunkPtr = chunk.get();
        m_chunks[coord] = std::move(chunk);
        return chunkPtr;
    }

    Block World::GetBlock(int x, int y, int z) {
        int chunkX = Math::FloorToInt(static_cast<float>(x) / CHUNK_SIZE);
        int chunkZ = Math::FloorToInt(static_cast<float>(z) / CHUNK_SIZE);

        int localX = x - chunkX * CHUNK_SIZE;
        int localZ = z - chunkZ * CHUNK_SIZE;

        if (localX < 0) localX += CHUNK_SIZE;
        if (localZ < 0) localZ += CHUNK_SIZE;

        Chunk* chunk = GetChunk(Math::IVec3(chunkX, 0, chunkZ));
        if (chunk) {
            return chunk->GetBlock(localX, y, localZ);
        }

        return Block(BlockType::Air);
    }

    void World::SetBlock(int x, int y, int z, BlockType type) {
        int chunkX = Math::FloorToInt(static_cast<float>(x) / CHUNK_SIZE);
        int chunkZ = Math::FloorToInt(static_cast<float>(z) / CHUNK_SIZE);

        int localX = x - chunkX * CHUNK_SIZE;
        int localZ = z - chunkZ * CHUNK_SIZE;

        if (localX < 0) localX += CHUNK_SIZE;
        if (localZ < 0) localZ += CHUNK_SIZE;

        Chunk* chunk = GetChunk(Math::IVec3(chunkX, 0, chunkZ));
        if (chunk) {
            chunk->SetBlock(localX, y, localZ, type);
            chunk->SetMeshDirty();

            std::lock_guard<std::mutex> lock(m_buildQueueMutex);
            m_meshBuildQueue.push(chunk);
            m_buildQueueCV.notify_one();
        }
    }
}