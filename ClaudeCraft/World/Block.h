#pragma once

#include <cstdint>

namespace World {
    enum class BlockType : uint8_t {
        Air = 0,
        Grass = 1,
        Dirt = 2,
        Stone = 3,
        Water = 4,
        Sand = 5,
        Bedrock = 6
    };

    struct Block {
        BlockType type;

        Block() : type(BlockType::Air) {}
        Block(BlockType t) : type(t) {}

        bool IsSolid() const {
            return type != BlockType::Air && type != BlockType::Water;
        }

        bool IsTransparent() const {
            return type == BlockType::Air || type == BlockType::Water;
        }

        bool IsOpaque() const {
            return !IsTransparent();
        }
    };
}