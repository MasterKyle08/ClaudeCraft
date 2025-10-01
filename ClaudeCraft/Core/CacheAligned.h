#pragma once

#include <cstddef>
#include <cstdlib>
#include <new>
#include <atomic>
#include <intrin.h>

namespace Engine {
    constexpr size_t CACHE_LINE_SIZE = 64;

    template<typename T>
    class CacheAlignedAllocator {
    public:
        using value_type = T;

        CacheAlignedAllocator() noexcept = default;

        template<typename U>
        CacheAlignedAllocator(const CacheAlignedAllocator<U>&) noexcept {}

        T* allocate(size_t n) {
            size_t size = n * sizeof(T);
            void* ptr = _aligned_malloc(size, CACHE_LINE_SIZE);
            if (!ptr) {
                throw std::bad_alloc();
            }
            return static_cast<T*>(ptr);
        }

        void deallocate(T* ptr, size_t) noexcept {
            _aligned_free(ptr);
        }
    };

    template<typename T, typename U>
    bool operator==(const CacheAlignedAllocator<T>&, const CacheAlignedAllocator<U>&) {
        return true;
    }

    template<typename T, typename U>
    bool operator!=(const CacheAlignedAllocator<T>&, const CacheAlignedAllocator<U>&) {
        return false;
    }

    template<typename T>
    struct alignas(CACHE_LINE_SIZE) CacheAligned {
        T value;

        CacheAligned() : value() {}
        CacheAligned(const T& v) : value(v) {}

        operator T& () { return value; }
        operator const T& () const { return value; }

        T& operator=(const T& v) {
            value = v;
            return value;
        }
    };

    class PaddedSpinLock {
    private:
        alignas(CACHE_LINE_SIZE) std::atomic_flag lock_flag;
        char padding[CACHE_LINE_SIZE - sizeof(std::atomic_flag)];

    public:
        PaddedSpinLock() {
            lock_flag.clear();
        }

        void lock() {
            while (lock_flag.test_and_set(std::memory_order_acquire)) {
                while (lock_flag.test(std::memory_order_relaxed)) {
                    _mm_pause();
                }
            }
        }

        void unlock() {
            lock_flag.clear(std::memory_order_release);
        }

        bool try_lock() {
            return !lock_flag.test_and_set(std::memory_order_acquire);
        }
    };
}