#include "ChunkMeshBuilder.h"

namespace World {
    bool ChunkMeshBuilder::IsFaceVisible(
        const Chunk* chunk,
        const Chunk* neighbors[6],
        int x, int y, int z,
        int direction
    ) {
        int nx = x, ny = y, nz = z;
        const Chunk* targetChunk = chunk;

        if (direction == 0) ny++;
        else if (direction == 1) ny--;
        else if (direction == 2) nz++;
        else if (direction == 3) nz--;
        else if (direction == 4) nx++;
        else if (direction == 5) nx--;

        if (nx < 0 || nx >= CHUNK_SIZE || ny < 0 || ny >= CHUNK_HEIGHT || nz < 0 || nz >= CHUNK_SIZE) {
            if (neighbors[direction]) {
                int lx = nx, ly = ny, lz = nz;
                if (nx < 0) lx = CHUNK_SIZE - 1;
                if (nx >= CHUNK_SIZE) lx = 0;
                if (nz < 0) lz = CHUNK_SIZE - 1;
                if (nz >= CHUNK_SIZE) lz = 0;

                if (ly >= 0 && ly < CHUNK_HEIGHT) {
                    Block neighborBlock = neighbors[direction]->GetBlock(lx, ly, lz);
                    return neighborBlock.IsTransparent();
                }
            }
            return true;
        }

        Block neighborBlock = chunk->GetBlock(nx, ny, nz);
        return neighborBlock.IsTransparent();
    }

    float ChunkMeshBuilder::CalculateAO(
        const Chunk* chunk,
        int x, int y, int z,
        int direction,
        int corner
    ) {
        int side1 = 0, side2 = 0, corner_val = 0;

        int dx1 = 0, dy1 = 0, dz1 = 0;
        int dx2 = 0, dy2 = 0, dz2 = 0;

        if (direction == 0 || direction == 1) {
            int dy = (direction == 0) ? 1 : -1;
            if (corner == 0) { dx1 = -1; dz1 = 0; dx2 = 0; dz2 = -1; }
            else if (corner == 1) { dx1 = 1; dz1 = 0; dx2 = 0; dz2 = -1; }
            else if (corner == 2) { dx1 = 1; dz1 = 0; dx2 = 0; dz2 = 1; }
            else if (corner == 3) { dx1 = -1; dz1 = 0; dx2 = 0; dz2 = 1; }

            Block b1 = chunk->GetBlockSafe(x + dx1, y + dy, z + dz1);
            Block b2 = chunk->GetBlockSafe(x + dx2, y + dy, z + dz2);
            Block bc = chunk->GetBlockSafe(x + dx1, y + dy, z + dz2);

            side1 = b1.IsOpaque() ? 1 : 0;
            side2 = b2.IsOpaque() ? 1 : 0;
            corner_val = bc.IsOpaque() ? 1 : 0;
        }

        if (side1 && side2) return 0.2f;
        return 1.0f - (side1 + side2 + corner_val) * 0.2f;
    }

    void ChunkMeshBuilder::BuildFace(
        std::vector<Rendering::Vertex>& vertices,
        std::vector<uint32_t>& indices,
        const MergedQuad& quad,
        const Math::IVec3& chunkPos
    ) {
        float baseX = static_cast<float>(chunkPos.x * CHUNK_SIZE + quad.x);
        float baseY = static_cast<float>(quad.y);
        float baseZ = static_cast<float>(chunkPos.z * CHUNK_SIZE + quad.z);

        uint32_t baseIndex = static_cast<uint32_t>(vertices.size());

        float positions[12];
        float normals[3];
        float uvs[8];

        float tileSize = 0.25f;
        int tileX = 0, tileY = 0;

        switch (quad.type) {
        case BlockType::Grass:
            if (quad.direction == 0) { tileX = 0; tileY = 0; }
            else if (quad.direction == 1) { tileX = 1; tileY = 0; }
            else { tileX = 1; tileY = 1; }
            break;
        case BlockType::Dirt: tileX = 1; tileY = 0; break;
        case BlockType::Stone: tileX = 2; tileY = 0; break;
        case BlockType::Sand: tileX = 3; tileY = 0; break;
        case BlockType::Water: tileX = 0; tileY = 2; break;
        case BlockType::Bedrock: tileX = 3; tileY = 3; break;
        default: tileX = 0; tileY = 0; break;
        }

        float u0 = tileX * tileSize;
        float v0 = tileY * tileSize;
        float u1 = (tileX + 1) * tileSize;
        float v1 = (tileY + 1) * tileSize;

        if (quad.direction == 0) {
            positions[0] = baseX; positions[1] = baseY + 1; positions[2] = baseZ;
            positions[3] = baseX + quad.width; positions[4] = baseY + 1; positions[5] = baseZ;
            positions[6] = baseX + quad.width; positions[7] = baseY + 1; positions[8] = baseZ + quad.height;
            positions[9] = baseX; positions[10] = baseY + 1; positions[11] = baseZ + quad.height;
            normals[0] = 0; normals[1] = 1; normals[2] = 0;
            uvs[0] = u0; uvs[1] = v0;
            uvs[2] = u1; uvs[3] = v0;
            uvs[4] = u1; uvs[5] = v1;
            uvs[6] = u0; uvs[7] = v1;
        }
        else if (quad.direction == 1) {
            positions[0] = baseX; positions[1] = baseY; positions[2] = baseZ;
            positions[3] = baseX; positions[4] = baseY; positions[5] = baseZ + quad.height;
            positions[6] = baseX + quad.width; positions[7] = baseY; positions[8] = baseZ + quad.height;
            positions[9] = baseX + quad.width; positions[10] = baseY; positions[11] = baseZ;
            normals[0] = 0; normals[1] = -1; normals[2] = 0;
            uvs[0] = u0; uvs[1] = v0;
            uvs[2] = u0; uvs[3] = v1;
            uvs[4] = u1; uvs[5] = v1;
            uvs[6] = u1; uvs[7] = v0;
        }
        else if (quad.direction == 2) {
            positions[0] = baseX; positions[1] = baseY; positions[2] = baseZ + 1;
            positions[3] = baseX + quad.width; positions[4] = baseY; positions[5] = baseZ + 1;
            positions[6] = baseX + quad.width; positions[7] = baseY + quad.height; positions[8] = baseZ + 1;
            positions[9] = baseX; positions[10] = baseY + quad.height; positions[11] = baseZ + 1;
            normals[0] = 0; normals[1] = 0; normals[2] = 1;
            uvs[0] = u0; uvs[1] = v1;
            uvs[2] = u1; uvs[3] = v1;
            uvs[4] = u1; uvs[5] = v0;
            uvs[6] = u0; uvs[7] = v0;
        }
        else if (quad.direction == 3) {
            positions[0] = baseX; positions[1] = baseY; positions[2] = baseZ;
            positions[3] = baseX; positions[4] = baseY + quad.height; positions[5] = baseZ;
            positions[6] = baseX + quad.width; positions[7] = baseY + quad.height; positions[8] = baseZ;
            positions[9] = baseX + quad.width; positions[10] = baseY; positions[11] = baseZ;
            normals[0] = 0; normals[1] = 0; normals[2] = -1;
            uvs[0] = u0; uvs[1] = v1;
            uvs[2] = u0; uvs[3] = v0;
            uvs[4] = u1; uvs[5] = v0;
            uvs[6] = u1; uvs[7] = v1;
        }
        else if (quad.direction == 4) {
            positions[0] = baseX + 1; positions[1] = baseY; positions[2] = baseZ;
            positions[3] = baseX + 1; positions[4] = baseY + quad.height; positions[5] = baseZ;
            positions[6] = baseX + 1; positions[7] = baseY + quad.height; positions[8] = baseZ + quad.width;
            positions[9] = baseX + 1; positions[10] = baseY; positions[11] = baseZ + quad.width;
            normals[0] = 1; normals[1] = 0; normals[2] = 0;
            uvs[0] = u0; uvs[1] = v1;
            uvs[2] = u0; uvs[3] = v0;
            uvs[4] = u1; uvs[5] = v0;
            uvs[6] = u1; uvs[7] = v1;
        }
        else {
            positions[0] = baseX; positions[1] = baseY; positions[2] = baseZ;
            positions[3] = baseX; positions[4] = baseY; positions[5] = baseZ + quad.width;
            positions[6] = baseX; positions[7] = baseY + quad.height; positions[8] = baseZ + quad.width;
            positions[9] = baseX; positions[10] = baseY + quad.height; positions[11] = baseZ;
            normals[0] = -1; normals[1] = 0; normals[2] = 0;
            uvs[0] = u1; uvs[1] = v1;
            uvs[2] = u0; uvs[3] = v1;
            uvs[4] = u0; uvs[5] = v0;
            uvs[6] = u1; uvs[7] = v0;
        }

        for (int i = 0; i < 4; i++) {
            Rendering::Vertex v;
            v.position[0] = positions[i * 3];
            v.position[1] = positions[i * 3 + 1];
            v.position[2] = positions[i * 3 + 2];
            v.normal[0] = normals[0];
            v.normal[1] = normals[1];
            v.normal[2] = normals[2];
            v.texCoord[0] = uvs[i * 2];
            v.texCoord[1] = uvs[i * 2 + 1];
            v.ao = 0.85f;
            vertices.push_back(v);
        }0; normals[2] = 0;
    }


void ChunkMeshBuilder::BuildGreedyMesh(
    Chunk* chunk,
    const Chunk* neighbors[6],
    std::vector<Rendering::Vertex>& vertices,
    std::vector<uint32_t>& indices
) {
    bool visited[CHUNK_HEIGHT][CHUNK_SIZE][CHUNK_SIZE];

    for (int dir = 0; dir < 6; dir++) {
        for (int y = 0; y < CHUNK_HEIGHT; y++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                for (int x = 0; x < CHUNK_SIZE; x++) {
                    visited[y][z][x] = false;
                }
            }
        }

        for (int d1 = 0; d1 < (dir < 2 ? CHUNK_HEIGHT : CHUNK_SIZE); d1++) {
            for (int d2 = 0; d2 < CHUNK_SIZE; d2++) {
                for (int d3 = 0; d3 < (dir < 2 ? CHUNK_SIZE : (dir < 4 ? CHUNK_HEIGHT : CHUNK_SIZE)); d3++) {

                    int x = (dir == 0 || dir == 1) ? d3 : (dir == 2 || dir == 3) ? d2 : d1;
                    int y = (dir == 0 || dir == 1) ? d1 : (dir == 2 || dir == 3) ? d3 : d2;
                    int z = (dir == 0 || dir == 1) ? d2 : (dir == 2 || dir == 3) ? d1 : d3;

                    if (visited[y][z][x]) continue;

                    Block block = chunk->GetBlock(x, y, z);
                    if (!block.IsSolid()) continue;

                    if (!IsFaceVisible(chunk, neighbors, x, y, z, dir)) continue;

                    int width = 1;
                    while (true) {
                        int nx = x, ny = y, nz = z;
                        if (dir == 0 || dir == 1) nx += width;
                        else if (dir == 2 || dir == 3) nx += width;
                        else nz += width;

                        if ((dir == 0 || dir == 1) && nx >= CHUNK_SIZE) break;
                        if ((dir == 2 || dir == 3) && nx >= CHUNK_SIZE) break;
                        if (dir >= 4 && nz >= CHUNK_SIZE) break;

                        Block nb = chunk->GetBlock(nx, ny, nz);
                        if (visited[ny][nz][nx] || nb.type != block.type) break;
                        if (!IsFaceVisible(chunk, neighbors, nx, ny, nz, dir)) break;

                        width++;
                    }

                    int height = 1;
                    bool canExtend = true;
                    while (canExtend) {
                        int testY = y, testZ = z;
                        if (dir == 0 || dir == 1) testZ += height;
                        else if (dir == 2 || dir == 3) testY += height;
                        else testY += height;

                        if ((dir == 0 || dir == 1) && testZ >= CHUNK_SIZE) break;
                        if ((dir == 2 || dir == 3) && testY >= CHUNK_HEIGHT) break;
                        if (dir >= 4 && testY >= CHUNK_HEIGHT) break;

                        for (int w = 0; w < width; w++) {
                            int tx = x, ty = testY, tz = testZ;
                            if (dir == 0 || dir == 1) tx += w;
                            else if (dir == 2 || dir == 3) tx += w;
                            else tz += w;

                            Block tb = chunk->GetBlock(tx, ty, tz);
                            if (visited[ty][tz][tx] || tb.type != block.type) {
                                canExtend = false;
                                break;
                            }
                            if (!IsFaceVisible(chunk, neighbors, tx, ty, tz, dir)) {
                                canExtend = false;
                                break;
                            }
                        }
                        if (canExtend) height++;
                    }

                    for (int h = 0; h < height; h++) {
                        for (int w = 0; w < width; w++) {
                            int mx = x, my = y, mz = z;
                            if (dir == 0 || dir == 1) { mx += w; mz += h; }
                            else if (dir == 2 || dir == 3) { mx += w; my += h; }
                            else { mz += w; my += h; }
                            visited[my][mz][mx] = true;
                        }
                    }

                    MergedQuad quad;
                    quad.x = x;
                    quad.y = y;
                    quad.z = z;
                    quad.width = width;
                    quad.height = height;
                    quad.direction = dir;
                    quad.type = block.type;

                    BuildFace(vertices, indices, quad, chunk->GetPosition());
                }
            }
        }
    }
}

void ChunkMeshBuilder::BuildMesh(
    Chunk* chunk,
    const Chunk* neighbors[6],
    std::vector<Rendering::Vertex>& vertices,
    std::vector<uint32_t>& indices
) {
    BuildGreedyMesh(chunk, neighbors, vertices, indices);
}
}