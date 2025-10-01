#include "Chunk.h"
#include "TerrainGenerator.h"
#include "ChunkMeshBuilder.h"
#include <algorithm>

namespace World {
    Chunk::Chunk(const Math::IVec3& position)
        : m_position(position), m_indexCount(0), m_meshDirty(true),
        m_meshBuilding(false), m_meshReady(false) {
        for (int i = 0; i < CHUNK_VOLUME; i++) {
            m_blocks[i] = Block(BlockType::Air);
        }
    }

    int Chunk::GetBlockIndex(int x, int y, int z) {
        return y * (CHUNK_SIZE * CHUNK_SIZE) + z * CHUNK_SIZE + x;
    }

    void Chunk::SetBlock(int x, int y, int z, BlockType type) {
        if (x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE) {
            m_blocks[GetBlockIndex(x, y, z)] = Block(type);
        }
    }

    Block Chunk::GetBlock(int x, int y, int z) const {
        if (x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE) {
            return m_blocks[GetBlockIndex(x, y, z)];
        }
        return Block(BlockType::Air);
    }

    Block Chunk::GetBlockSafe(int x, int y, int z) const {
        return GetBlock(x, y, z);
    }

    void Chunk::GenerateTerrain(TerrainGenerator* generator) {
        for (int x = 0; x < CHUNK_SIZE; x++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                int worldX = m_position.x * CHUNK_SIZE + x;
                int worldZ = m_position.z * CHUNK_SIZE + z;

                int height = generator->GetHeight(worldX, worldZ);

                for (int y = 0; y < CHUNK_HEIGHT; y++) {
                    BlockType type = BlockType::Air;

                    if (y == 0) {
                        type = BlockType::Bedrock;
                    }
                    else if (y < height - 3) {
                        type = BlockType::Stone;
                    }
                    else if (y < height - 1) {
                        type = BlockType::Dirt;
                    }
                    else if (y < height) {
                        type = BlockType::Grass;
                    }
                    else if (y < 64) {
                        type = BlockType::Water;
                    }

                    SetBlock(x, y, z, type);
                }
            }
        }
        m_meshDirty = true;
    }

    float Chunk::CalculateAO(int side, int corner1, int corner2) {
        if (side && corner1 && corner2) return 0.2f;
        if ((side && corner1) || (side && corner2) || (corner1 && corner2)) return 0.5f;
        if (side || corner1 || corner2) return 0.75f;
        return 1.0f;
    }

    void Chunk::BuildMesh() {
        m_meshBuilding = true;
        m_vertices.clear();
        m_indices.clear();

        struct Face {
            int x, y, z, w, h;
            int dir;
            BlockType type;
        };

        bool visited[CHUNK_HEIGHT][CHUNK_SIZE][CHUNK_SIZE] = {};

        for (int dir = 0; dir < 6; dir++) {
            for (int d1 = 0; d1 < (dir < 2 ? CHUNK_HEIGHT : CHUNK_SIZE); d1++) {
                for (int d2 = 0; d2 < CHUNK_SIZE; d2++) {
                    for (int d3 = 0; d3 < (dir < 2 ? CHUNK_SIZE : (dir < 4 ? CHUNK_HEIGHT : CHUNK_SIZE)); d3++) {

                        int x = (dir == 0 || dir == 1) ? d3 : (dir == 2 || dir == 3) ? d2 : d1;
                        int y = (dir == 0 || dir == 1) ? d1 : (dir == 2 || dir == 3) ? d3 : d2;
                        int z = (dir == 0 || dir == 1) ? d2 : (dir == 2 || dir == 3) ? d1 : d3;

                        if (visited[y][z][x]) continue;

                        Block block = GetBlock(x, y, z);
                        if (!block.IsSolid()) continue;

                        int nx = x, ny = y, nz = z;
                        if (dir == 0) ny++;
                        else if (dir == 1) ny--;
                        else if (dir == 2) nz++;
                        else if (dir == 3) nz--;
                        else if (dir == 4) nx++;
                        else if (dir == 5) nx--;

                        Block neighbor = GetBlockSafe(nx, ny, nz);
                        if (neighbor.IsOpaque()) continue;

                        int width = 1;
                        int height = 1;

                        if (dir == 0 || dir == 1) {
                            while (d3 + width < CHUNK_SIZE) {
                                int tx = (dir == 0 || dir == 1) ? d3 + width : d2;
                                int tz = (dir == 0 || dir == 1) ? d2 : d3 + width;
                                Block tb = GetBlock(tx, d1, tz);
                                if (visited[d1][tz][tx] || tb.type != block.type) break;
                                int tnx = tx, tny = d1, tnz = tz;
                                if (dir == 0) tny++; else tny--;
                                Block tn = GetBlockSafe(tnx, tny, tnz);
                                if (tn.IsOpaque()) break;
                                width++;
                            }

                            bool canExtend = true;
                            while (d2 + height < CHUNK_SIZE && canExtend) {
                                for (int w = 0; w < width; w++) {
                                    int tx = (dir == 0 || dir == 1) ? d3 + w : d2 + height;
                                    int tz = (dir == 0 || dir == 1) ? d2 + height : d3 + w;
                                    Block tb = GetBlock(tx, d1, tz);
                                    if (visited[d1][tz][tx] || tb.type != block.type) {
                                        canExtend = false;
                                        break;
                                    }
                                    int tnx = tx, tny = d1, tnz = tz;
                                    if (dir == 0) tny++; else tny--;
                                    Block tn = GetBlockSafe(tnx, tny, tnz);
                                    if (tn.IsOpaque()) {
                                        canExtend = false;
                                        break;
                                    }
                                }
                                if (canExtend) height++;
                            }
                        }
                        else if (dir == 2 || dir == 3) {
                            while (d2 + width < CHUNK_SIZE) {
                                Block tb = GetBlock(d2 + width, d3, d1);
                                if (visited[d3][d1][d2 + width] || tb.type != block.type) break;
                                int tnx = d2 + width, tny = d3, tnz = d1;
                                if (dir == 2) tnz++; else tnz--;
                                Block tn = GetBlockSafe(tnx, tny, tnz);
                                if (tn.IsOpaque()) break;
                                width++;
                            }

                            bool canExtend = true;
                            while (d3 + height < CHUNK_HEIGHT && canExtend) {
                                for (int w = 0; w < width; w++) {
                                    Block tb = GetBlock(d2 + w, d3 + height, d1);
                                    if (visited[d3 + height][d1][d2 + w] || tb.type != block.type) {
                                        canExtend = false;
                                        break;
                                    }
                                    int tnx = d2 + w, tny = d3 + height, tnz = d1;
                                    if (dir == 2) tnz++; else tnz--;
                                    Block tn = GetBlockSafe(tnx, tny, tnz);
                                    if (tn.IsOpaque()) {
                                        canExtend = false;
                                        break;
                                    }
                                }
                                if (canExtend) height++;
                            }
                        }
                        else {
                            while (d1 + width < CHUNK_SIZE) {
                                Block tb = GetBlock(d1 + width, d2, d3);
                                if (visited[d2][d3][d1 + width] || tb.type != block.type) break;
                                int tnx = d1 + width, tny = d2, tnz = d3;
                                if (dir == 4) tnx++; else tnx--;
                                Block tn = GetBlockSafe(tnx, tny, tnz);
                                if (tn.IsOpaque()) break;
                                width++;
                            }

                            bool canExtend = true;
                            while (d2 + height < CHUNK_HEIGHT && canExtend) {
                                for (int w = 0; w < width; w++) {
                                    Block tb = GetBlock(d1 + w, d2 + height, d3);
                                    if (visited[d2 + height][d3][d1 + w] || tb.type != block.type) {
                                        canExtend = false;
                                        break;
                                    }
                                    int tnx = d1 + w, tny = d2 + height, tnz = d3;
                                    if (dir == 4) tnx++; else tnx--;
                                    Block tn = GetBlockSafe(tnx, tny, tnz);
                                    if (tn.IsOpaque()) {
                                        canExtend = false;
                                        break;
                                    }
                                }
                                if (canExtend) height++;
                            }
                        }

                        for (int h = 0; h < height; h++) {
                            for (int w = 0; w < width; w++) {
                                int mx = x, my = y, mz = z;
                                if (dir == 0 || dir == 1) {
                                    mx = (dir == 0 || dir == 1) ? d3 + w : d2 + h;
                                    mz = (dir == 0 || dir == 1) ? d2 + h : d3 + w;
                                }
                                else if (dir == 2 || dir == 3) {
                                    mx = d2 + w;
                                    my = d3 + h;
                                }
                                else {
                                    mx = d1 + w;
                                    my = d2 + h;
                                }
                                visited[my][mz][mx] = true;
                            }
                        }

                        float baseX = static_cast<float>(m_position.x * CHUNK_SIZE + x);
                        float baseY = static_cast<float>(y);
                        float baseZ = static_cast<float>(m_position.z * CHUNK_SIZE + z);

                        uint32_t baseIndex = static_cast<uint32_t>(m_vertices.size());

                        float vertices[12];
                        float normals[3];
                        float texCoord = block.type == BlockType::Grass && dir == 0 ? 0.0f : 1.0f;

                        if (dir == 0) {
                            vertices[0] = baseX; vertices[1] = baseY + 1; vertices[2] = baseZ;
                            vertices[3] = baseX + width; vertices[4] = baseY + 1; vertices[5] = baseZ;
                            vertices[6] = baseX + width; vertices[7] = baseY + 1; vertices[8] = baseZ + height;
                            vertices[9] = baseX; vertices[10] = baseY + 1; vertices[11] = baseZ + height;
                            normals[0] = 0; normals[1] = 1; normals[2] = 0;
                        }
                        else if (dir == 1) {
                            vertices[0] = baseX; vertices[1] = baseY; vertices[2] = baseZ;
                            vertices[3] = baseX; vertices[4] = baseY; vertices[5] = baseZ + height;
                            vertices[6] = baseX + width; vertices[7] = baseY; vertices[8] = baseZ + height;
                            vertices[9] = baseX + width; vertices[10] = baseY; vertices[11] = baseZ;
                            normals[0] = 0; normals[1] = -1; normals[2] = 0;
                        }
                        else if (dir == 2) {
                            vertices[0] = baseX; vertices[1] = baseY; vertices[2] = baseZ + 1;
                            vertices[3] = baseX + width; vertices[4] = baseY; vertices[5] = baseZ + 1;
                            vertices[6] = baseX + width; vertices[7] = baseY + height; vertices[8] = baseZ + 1;
                            vertices[9] = baseX; vertices[10] = baseY + height; vertices[11] = baseZ + 1;
                            normals[0] = 0; normals[1] = 0; normals[2] = 1;
                        }
                        else if (dir == 3) {
                            vertices[0] = baseX; vertices[1] = baseY; vertices[2] = baseZ;
                            vertices[3] = baseX; vertices[4] = baseY + height; vertices[5] = baseZ;
                            vertices[6] = baseX + width; vertices[7] = baseY + height; vertices[8] = baseZ;
                            vertices[9] = baseX + width; vertices[10] = baseY; vertices[11] = baseZ;
                            normals[0] = 0; normals[1] = 0; normals[2] = -1;
                        }
                        else if (dir == 4) {
                            vertices[0] = baseX + 1; vertices[1] = baseY; vertices[2] = baseZ;
                            vertices[3] = baseX + 1; vertices[4] = baseY + height; vertices[5] = baseZ;
                            vertices[6] = baseX + 1; vertices[7] = baseY + height; vertices[8] = baseZ + width;
                            vertices[9] = baseX + 1; vertices[10] = baseY; vertices[11] = baseZ + width;
                            normals[0] = 1; normals[1] = 0; normals[2] = 0;
                        }
                        else {
                            vertices[0] = baseX; vertices[1] = baseY; vertices[2] = baseZ;
                            vertices[3] = baseX; vertices[4] = baseY; vertices[5] = baseZ + width;
                            vertices[6] = baseX; vertices[7] = baseY + height; vertices[8] = baseZ + width;
                            vertices[9] = baseX; vertices[10] = baseY + height; vertices[11] = baseZ;
                            normals[0] = -1; normals[1] = 0; normals[2] = 0;
                        }

                        float ao[4] = { 0.85f, 0.85f, 0.85f, 0.85f };

                        for (int i = 0; i < 4; i++) {
                            Rendering::Vertex v;
                            v.position[0] = vertices[i * 3];
                            v.position[1] = vertices[i * 3 + 1];
                            v.position[2] = vertices[i * 3 + 2];
                            v.normal[0] = normals[0];
                            v.normal[1] = normals[1];
                            v.normal[2] = normals[2];
                            v.texCoord[0] = texCoord;
                            v.texCoord[1] = 0.0f;
                            v.ao = ao[i];
                            m_vertices.push_back(v);
                        }

                        m_indices.push_back(baseIndex);
                        m_indices.push_back(baseIndex + 1);
                        m_indices.push_back(baseIndex + 2);
                        m_indices.push_back(baseIndex);
                        m_indices.push_back(baseIndex + 2);
                        m_indices.push_back(baseIndex + 3);
                    }
                }
            }
        }

        m_meshBuilding = false;
        m_meshReady = true;
        m_meshDirty = false;
    }

    void Chunk::UploadMesh(Rendering::Renderer* renderer) {
        if (!m_meshReady) return;

        if (!m_vertices.empty() && !m_indices.empty()) {
            m_vertexBuffer = renderer->CreateVertexBuffer(m_vertices.data(), m_vertices.size());
            m_indexBuffer = renderer->CreateIndexBuffer(m_indices.data(), m_indices.size());
            m_indexCount = static_cast<uint32_t>(m_indices.size());
        }

        m_meshReady = false;
    }

    void Chunk::Render(Rendering::Renderer* renderer) {
        if (m_vertexBuffer && m_indexBuffer && m_indexCount > 0) {
            renderer->DrawIndexed(m_vertexBuffer.Get(), m_indexBuffer.Get(), m_indexCount);
        }
    }
}