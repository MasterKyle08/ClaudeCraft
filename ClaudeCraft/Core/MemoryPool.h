#pragma once

#include <cstdint>
#include <cstdlib>
#include <vector>
#include <mutex>

namespace Engine {
    template<typename T, size_t BlockSize = 4096>
    class MemoryPool {
    private:
        struct Block {
            uint8_t data[sizeof(T) * BlockSize];
            Block* next;
        };

        Block* m_currentBlock;
        std::vector<Block*> m_blocks;
        T* m_freeList;
        size_t m_currentIndex;
        std::mutex m_mutex;

        void AllocateBlock() {
            Block* newBlock = new Block();
            newBlock->next = m_currentBlock;
            m_currentBlock = newBlock;
            m_blocks.push_back(newBlock);
            m_currentIndex = 0;
        }

    public:
        MemoryPool() : m_currentBlock(nullptr), m_freeList(nullptr), m_currentIndex(0) {
            AllocateBlock();
        }

        ~MemoryPool() {
            for (Block* block : m_blocks) {
                delete block;
            }
        }

        T* Allocate() {
            std::lock_guard<std::mutex> lock(m_mutex);

            if (m_freeList) {
                T* ptr = m_freeList;
                m_freeList = *reinterpret_cast<T**>(m_freeList);
                return ptr;
            }

            if (m_currentIndex >= BlockSize) {
                AllocateBlock();
            }

            T* ptr = reinterpret_cast<T*>(m_currentBlock->data + sizeof(T) * m_currentIndex);
            m_currentIndex++;
            return ptr;
        }

        void Deallocate(T* ptr) {
            std::lock_guard<std::mutex> lock(m_mutex);
            *reinterpret_cast<T**>(ptr) = m_freeList;
            m_freeList = ptr;
        }

        template<typename... Args>
        T* Construct(Args&&... args) {
            T* ptr = Allocate();
            new (ptr) T(std::forward<Args>(args)...);
            return ptr;
        }

        void Destroy(T* ptr) {
            ptr->~T();
            Deallocate(ptr);
        }
    };
}