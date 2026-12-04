#include "../VersionControl.h"
#include "../VersionControlHashTab.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>

namespace MemoryCounter {
struct alignas(std::max_align_t) Header {
    void* raw;
    std::size_t size;
};

std::atomic<std::size_t> currentBytes{0};

void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {
    if (size == 0) size = 1;

    std::size_t extra = sizeof(Header) + alignment - 1;

    if (size > static_cast<std::size_t>(-1) - extra) {
        throw std::bad_alloc();
    }

    void* raw = std::malloc(size + extra);
    if (!raw) throw std::bad_alloc();

    std::uintptr_t start = reinterpret_cast<std::uintptr_t>(raw) + sizeof(Header);
    std::uintptr_t aligned = (start + alignment - 1) & ~(static_cast<std::uintptr_t>(alignment) - 1);

    Header* header = reinterpret_cast<Header*>(aligned - sizeof(Header));
    header->raw = raw;
    header->size = size;

    currentBytes.fetch_add(size, std::memory_order_relaxed);

    return reinterpret_cast<void*>(aligned);
}

void deallocate(void* pointer) noexcept {
    if (!pointer) return;

    Header* header = reinterpret_cast<Header*>(
        reinterpret_cast<std::uintptr_t>(pointer) - sizeof(Header)
    );

    currentBytes.fetch_sub(header->size, std::memory_order_relaxed);
    std::free(header->raw);
}
}

void* operator new(std::size_t size) {
    return MemoryCounter::allocate(size);
}

void* operator new[](std::size_t size) {
    return MemoryCounter::allocate(size);
}

void* operator new(std::size_t size, std::align_val_t alignment) {
    return MemoryCounter::allocate(size, static_cast<std::size_t>(alignment));
}

void* operator new[](std::size_t size, std::align_val_t alignment) {
    return MemoryCounter::allocate(size, static_cast<std::size_t>(alignment));
}

void operator delete(void* pointer) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete[](void* pointer) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete(void* pointer, std::size_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete[](void* pointer, std::size_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete(void* pointer, std::align_val_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete[](void* pointer, std::align_val_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete(void* pointer, std::size_t, std::align_val_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

void operator delete[](void* pointer, std::size_t, std::align_val_t) noexcept {
    MemoryCounter::deallocate(pointer);
}

std::string makeKey(std::size_t i) {
    return "key_" + std::to_string(i);
}

std::string makeValue(std::size_t i, std::size_t version) {
    return "value_" + std::to_string(i) + "_version_" + std::to_string(version);
}

void measure(std::string implementation, std::size_t n, std::size_t commitsCreated,
             std::size_t baseline, std::ofstream& output) {
    std::size_t current = MemoryCounter::currentBytes.load(std::memory_order_relaxed);
    std::size_t used = current - baseline;

    output << implementation << ',' << n << ',' << commitsCreated << ',' << used << '\n';

    std::cout << implementation << ": N=" << n
              << ", commits=" << commitsCreated
              << ", memory=" << used / 1024.0 << " KiB\n";
}

template <typename VersionControlType>
void runExperiment(std::string implementation, std::size_t n,
                   std::size_t commitCount, std::ofstream& output) {
    std::size_t baseline = MemoryCounter::currentBytes.load(std::memory_order_relaxed);

    VersionControlType vc;

    for (std::size_t i = 0; i < n; i++) {
        vc.put(makeKey(i), makeValue(i, 0));
    }

    if (!vc.commit("commit_0")) {
        throw std::runtime_error("Failed to create commit_0");
    }

    measure(implementation, n, 1, baseline, output);

    for (std::size_t c = 1; c < commitCount; c++) {
        std::size_t index = (c - 1) % n;

        vc.put(makeKey(index), makeValue(index, c));

        std::string commitId = "commit_" + std::to_string(c);

        if (!vc.commit(commitId)) {
            throw std::runtime_error("Failed to create " + commitId);
        }

        measure(implementation, n, c + 1, baseline, output);
    }
}

int main() {
    std::ofstream output("memory_comparison.csv");
    if (!output.is_open())
        throw std::runtime_error("Cannot open output file");

    output << "implementation,n,commits,memory_bytes\n";

    std::size_t sizes[] = {1000, 5000, 10000, 50000};
    std::size_t commitCounts[] = {1, 10, 50, 100};

    for (std::size_t n : sizes) {
        for (std::size_t count : commitCounts) {
            std::cout << "\nN=" << n << ", commits=" << count << '\n';
            runExperiment<VersionControl>("AVL", n, count, output);
            runExperiment<VersionControlHashTable>("HashTable", n, count, output);
        }
    }

    std::cout << "\nMemory benchmark completed.\n";
    return 0;
}
