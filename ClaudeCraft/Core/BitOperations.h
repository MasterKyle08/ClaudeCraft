#pragma once

#include <cstdint>
#include <cstring>

namespace Engine {
    class BitOperations {
    public:
        static inline uint32_t PackBlockData(uint8_t type, uint8_t metadata, uint8_t light, uint8_t skylight) {
            return (static_cast<uint32_t>(type) << 24) |
                (static_cast<uint32_t>(metadata) << 16) |
                (static_cast<uint32_t>(light) << 8) |
                static_cast<uint32_t>(skylight);
        }

        static inline void UnpackBlockData(uint32_t packed, uint8_t& type, uint8_t& metadata, uint8_t& light, uint8_t& skylight) {
            type = static_cast<uint8_t>((packed >> 24) & 0xFF);
            metadata = static_cast<uint8_t>((packed >> 16) & 0xFF);
            light = static_cast<uint8_t>((packed >> 8) & 0xFF);
            skylight = static_cast<uint8_t>(packed & 0xFF);
        }

        static inline uint32_t SetBit(uint32_t value, int bit) {
            return value | (1u << bit);
        }

        static inline uint32_t ClearBit(uint32_t value, int bit) {
            return value & ~(1u << bit);
        }

        static inline bool TestBit(uint32_t value, int bit) {
            return (value & (1u << bit)) != 0;
        }

        static inline uint32_t ToggleBit(uint32_t value, int bit) {
            return value ^ (1u << bit);
        }

        static inline int CountSetBits(uint32_t value) {
            int count = 0;
            while (value) {
                count += value & 1;
                value >>= 1;
            }
            return count;
        }

        static inline int FindFirstSetBit(uint32_t value) {
            if (value == 0) return -1;
            int pos = 0;
            while ((value & 1) == 0) {
                value >>= 1;
                pos++;
            }
            return pos;
        }

        static inline uint64_t MortonEncode3D(uint32_t x, uint32_t y, uint32_t z) {
            auto Part1By2 = [](uint64_t n) -> uint64_t {
                n = (n ^ (n << 16)) & 0x030000ff;
                n = (n ^ (n << 8)) & 0x0300f00f;
                n = (n ^ (n << 4)) & 0x030c30c3;
                n = (n ^ (n << 2)) & 0x09249249;
                return n;
                };

            return Part1By2(x) | (Part1By2(y) << 1) | (Part1By2(z) << 2);
        }

        static inline void MortonDecode3D(uint64_t code, uint32_t& x, uint32_t& y, uint32_t& z) {
            auto Compact1By2 = [](uint64_t n) -> uint32_t {
                n &= 0x09249249;
                n = (n ^ (n >> 2)) & 0x030c30c3;
                n = (n ^ (n >> 4)) & 0x0300f00f;
                n = (n ^ (n >> 8)) & 0x030000ff;
                n = (n ^ (n >> 16)) & 0x000003ff;
                return static_cast<uint32_t>(n);
                };

            x = Compact1By2(code);
            y = Compact1By2(code >> 1);
            z = Compact1By2(code >> 2);
        }
    };
}