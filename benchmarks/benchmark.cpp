#include <iostream>
#include <chrono>
#include "../src/IterativeLRUCache.h"
#include "../src/RecursiveLRUCache.h"
#include "../src/IterativeLFUCache.h"
#include "../src/RecursiveLFUCache.h"
#include "../src/TestDataGenerator.h"

template<typename CacheType>
void benchmarkCache(const std::string& name, size_t capacity, const std::vector<int>& operations) {
    auto start = std::chrono::high_resolution_clock::now();
    
    CacheType cache(capacity);
    int value;
    int hits = 0;
    int misses = 0;
    
    for (int op : operations) {
        if (op >= 0) {
            cache.put(op, op * 10);
        } else {
            if (cache.get(-op, value)) {
                hits++;
            } else {
                misses++;
            }
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double hit_rate = (double)hits / (hits + misses) * 100.0;
    double ops_per_sec = operations.size() / (duration.count() / 1000.0);
    
    std::cout << name << " - Capacity: " << capacity
              << ", Time: " << duration.count() << "ms"
              << ", Ops/sec: " << ops_per_sec
              << ", Hit Rate: " << hit_rate << "%\n";
}

int main() {
    std::cout << "Cache Performance Benchmark\n";
    std::cout << "===========================\n\n";
    
    // Генерация тестовых данных
    auto operations = TestDataGenerator::generateOperations(
        100000, 1000, TestDataGenerator::MIXED_ACCESS, 0.4);
    
    std::vector<size_t> capacities = {10, 100, 1000};
    
    for (size_t cap : capacities) {
        std::cout << "\n--- Benchmark with capacity: " << cap << " ---\n";
        
        benchmarkCache<IterativeLRUCache<int, int>>("Iterative LRU", cap, operations);
        benchmarkCache<RecursiveLRUCache<int, int>>("Recursive LRU", cap, operations);
        benchmarkCache<IterativeLFUCache<int, int>>("Iterative LFU", cap, operations);
        benchmarkCache<RecursiveLFUCache<int, int>>("Recursive LFU", cap, operations);
    }
    
    return 0;
}